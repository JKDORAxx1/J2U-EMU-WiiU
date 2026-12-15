// Runtime real: VM Java + librería CLDC/MIDP incrustada. Ejecuta el MIDlet del JAR.
#include <cstdio>
#include <cstdlib>
#include <algorithm>
#include <cstring>
#include <memory>
#include <string>
#include <unordered_map>
#include <sys/stat.h>
#include <atomic>
#include <chrono>
#include <array>
#include "audio.h"
#include "sync.h"
#include "runtime.h"
#include "vm/midp.h"
#include "vm/png.h"
#include "vm/vm.h"
#include "vm/patches.h"
#ifdef __WIIU__
#include <coreinit/thread.h>
#endif

extern const uint8_t *g_cldcData;
extern size_t g_cldcSize;
static ImageDecodeFn g_extra = nullptr;
void setExtraImageDecoder(ImageDecodeFn fn) { g_extra = fn; }

extern bool g_profOn;
extern std::unordered_map<std::string, long> g_prof;

class J2meRuntime : public Runtime {
    std::unique_ptr<VM> vm;
    MidpHost host;
    std::shared_ptr<Jar> gameJar;
    std::string msg, midlet;
    std::atomic<bool> done{false}, paused{false}, notifyPause{false};
    bool ptrDown = false;
    // --- VM en su propio hilo (la Wii U tiene 3 núcleos; antes la VM solo tenía ~11 ms de cada 16,6 ms) ---
    bool threaded = false;
    mutable Mtx mu;                           // protege VM, host, msg y logf
    Thr thr;
    std::atomic<int> wantLock{0};             // el hilo principal espera el mutex: la VM debe soltarlo ya
    std::atomic<bool> quitReq{false};
    std::atomic<bool> threadDone{false};      // el hilo de la VM salió de threadEntry (stop() lo usa para no esperar para siempre)
    bool zombie = false;                      // el hilo no terminó a tiempo: no se puede liberar nada que use todavía
    std::vector<uint32_t> present;            // último fotograma entregado al hilo principal
    int presW = 0, presH = 0;
    uint64_t serialBase = 0, presSerial = 0, lastFlushSeen = ~0ull;
    int budgetT = 15000;                      // instrucciones por hilo y pasada (pasadas cortas = el mutex se libera a menudo)
    void lockMain() const { const_cast<std::atomic<int> &>(wantLock)++; mu.lock(); const_cast<std::atomic<int> &>(wantLock)--; }
    FILE *logf = nullptr;
    mutable std::string lastMsg;
    // Buzón de fotogramas: la VM publica aquí (con `mu` tomado) y el hilo principal lo recoge con un mutex propio de nanosegundos,
    // sin esperar nunca a `mu`. (El tryLock directo sobre `mu` fallaba casi siempre con la VM ocupada y los juegos se quedaban sin imagen.)
    Mtx frMu;
    std::vector<uint32_t> pub;
    int pubW = 0, pubH = 0;
    uint64_t pubSeq = 0, pubSeen = 0, pubFlush = ~0ull;
    void publishFrame() {                      // con `mu` tomado
        if (host.flushCount == pubFlush || host.frame.empty()) return;
        frMu.lock();
        std::swap(pub, host.frame); pubW = host.width; pubH = host.height; ++pubSeq;
        frMu.unlock();
        pubFlush = host.flushCount;
    }
    void takePublished() {                     // hilo principal
        frMu.lock();
        if (pubSeq != pubSeen && !pub.empty()) { std::swap(present, pub); presW = pubW; presH = pubH; pubSeen = pubSeq; ++presSerial; }
        frMu.unlock();
    }
    int budget = 60000;                       // instrucciones por hilo y pasada del planificador
    int sliceMs = 11;                         // tiempo máximo de CPU de la VM por fotograma
    std::unordered_map<std::string, std::vector<uint8_t>> resCache;
    size_t resCacheBytes = 0;

    // Entrada desde el hilo principal: va a una cola propia con un mutex que solo se toma unos nanosegundos.
    // Así pulsar un botón / pausar NUNCA espera a que la VM suelte `mu` (antes podía bloquear la interfaz durante un GC o una carga).
    mutable Mtx evMu;
    std::vector<std::array<int, 4>> pending;
    void push(int type, int a = 0, int b = 0, int c = 0) {
        if (!threaded) { host.events.push_back({type, a, b, c}); return; }
        evMu.lock(); pending.push_back({type, a, b, c}); evMu.unlock();
    }
    void drainPending() {                      // con `mu` tomado (hilo de la VM)
        evMu.lock();
        for (auto &e : pending) host.events.push_back(e);
        pending.clear();
        evMu.unlock();
    }

public:
    ~J2meRuntime() override { stop(); }

    GameInfo curGame;
    std::atomic<bool> isLoading{false};

    bool start(const GameInfo &g, const GameConfig &cfg) override {
        apReset(); setFpsCap(cfg.fpsLimit); fpsLimitCfg = cfg.fpsLimit;
        audioEngine().closeAll();
        vm.reset(new VM());
        curGame = g;
        host.width = cfg.screenWidth; host.height = cfg.screenHeight;
        host.frame.assign((size_t)host.width * host.height, 0xFF000000u);
        static uint64_t sBase = 0; serialBase = (sBase += (1ull << 32)); presSerial = serialBase;
        present.assign((size_t)host.width * host.height, 0xFF000000u); presW = host.width; presH = host.height;
        pub.clear(); pubW = pubH = 0; pubSeq = pubSeen = 0; pubFlush = ~0ull;
        done = false; paused = false; quitReq = false; threadDone = false; notifyPause = cfg.notifyPause; midletIdx = cfg.midletIndex;
        threaded = !getenv("J2ME_NOTHREAD");
        if (threaded) {
            // La carga pesada (leer el JAR de la SD, arrancar la VM) ocurre en el hilo de la VM: la interfaz sigue viva y muestra "Cargando...".
            isLoading = true;
            if (thr.start(&J2meRuntime::threadEntry, this)) return true;
            threaded = false; isLoading = false;
        }
        return loadGame();
    }

    int midletIdx = 0;                      // MIDlet del JAR que se ejecuta (0 = MIDlet-1)
    int fpsLimitCfg = -1;                   // tope de fps elegido en el menú (lo usan los parches por juego)
    GamePatches patches;                    // parches por juego que aplican a este JAR (patches.h)

    // Carga del juego (con `mu` tomado si corre en el hilo de la VM).
    bool loadGame() {
        auto lib = std::make_shared<Jar>();
        if (!lib->openRef(g_cldcData, g_cldcSize)) { msg = "librería CLDC dañada"; return false; }
        gameJar = std::make_shared<Jar>();
        if (!gameJar->open(curGame.path)) { msg = "no se pudo abrir el JAR"; return false; }
        if (quitReq) { msg = "cancelado"; return false; }
        vm->jars.push_back(lib);
        vm->jars.push_back(gameJar);

        // Propiedades de la aplicación (manifiesto + .jad opcional)
        std::vector<uint8_t> mf;
        if (gameJar->read("META-INF/MANIFEST.MF", mf)) host.appProps = parseManifest(mf);
        std::string jad = curGame.path.substr(0, curGame.path.size() >= 4 ? curGame.path.size() - 4 : 0) + ".jad";
        if (FILE *f = fopen(jad.c_str(), "rb")) {
            std::vector<uint8_t> raw; uint8_t buf[4096]; size_t n;
            while ((n = fread(buf, 1, sizeof buf, f)) > 0) raw.insert(raw.end(), buf, buf + n);
            fclose(f);
            for (auto &kv : parseManifest(raw)) host.appProps[kv.first] = kv.second;
        }
        // Parches por juego: solo si el manifest coincide con una versión conocida (patches.cpp)
        {
            std::string mfs;
            for (const char *k : {"MIDlet-Name", "MIDlet-Vendor", "MIDlet-Version"}) { auto it = host.appProps.find(k); if (it != host.appProps.end()) mfs += std::string(k) + ": " + it->second + "\n"; }
            if (!getenv("J2ME_NO_PATCH") && detectGamePatches(mfs, fpsLimitCfg, patches)) {
                vm->classPatcher = [this](const std::string &cn, std::vector<uint8_t> &b) {
                    std::string lg; if (patchClassBytes(patches, cn, b, lg) || !lg.empty()) { if (vm->output) vm->output(lg, false); }
                };
            }
        }
        midlet = curGame.midletClass;
        if (midletIdx > 0 && midletIdx < (int)curGame.midlets.size()) midlet = curGame.midlets[midletIdx].cls;   // otro MIDlet del paquete
        if (midlet.empty() && host.appProps.count("MIDlet-1")) {
            const std::string &v = host.appProps["MIDlet-1"];
            size_t b = v.rfind(',');
            if (b != std::string::npos) { midlet = v.substr(b + 1); while (!midlet.empty() && midlet[0] == ' ') midlet.erase(0, 1); }
        }
        if (midlet.empty()) { msg = "el JAR no declara MIDlet-1"; return false; }
        for (char &c : midlet) if (c == '.') c = '/';

        host.saveDir = cfgBaseDir() + "/saves/" + curGame.id;
        mkdir((cfgBaseDir() + "/saves").c_str(), 0777);
        mkdir(host.saveDir.c_str(), 0777);
        host.decoder = [](const uint8_t *d, size_t n, int &w, int &h, std::vector<uint32_t> &px) {
            return decodePng(d, n, w, h, px) || (g_extra && g_extra(d, n, w, h, px));
        };
        vm->host = &host;
        logf = fopen((cfgBaseDir() + "/cache/" + curGame.id + ".log").c_str(), "w");
        if (logf) setvbuf(logf, nullptr, _IOFBF, 32 * 1024);
        vm->output = [this](const std::string &s, bool err) {
            if (logf) { fwrite(s.data(), 1, s.size(), logf); if (err) fflush(logf); }
            if (err && s.find("Exception") != std::string::npos) msg = s.substr(0, s.find('\n'));
        };
        Jar *gj = gameJar.get();
        // Los juegos piden una y otra vez los mismos recursos (niveles, mapas, sprites): se infla cada uno una sola vez.
        resCache.clear(); resCacheBytes = 0;
        vm->resourceLoader = [this, gj](const std::string &name, std::vector<uint8_t> &out) {
            auto it = resCache.find(name);
            if (it != resCache.end()) { out = it->second; return true; }
            if (!gj->has(name) || !gj->read(name, out)) return false;
            if (out.size() <= (2u << 20) && resCacheBytes + out.size() <= (32u << 20)) { resCacheBytes += out.size(); resCache[name] = out; }
            return true;
        };
        vm->stackSlots = 32 * 1024;
        if (quitReq) { msg = "cancelado"; return false; }
        if (!vm->boot()) { msg = "boot: " + vm->lastError; return false; }
        if (!vm->spawnObjectCall(midlet, "startApp")) { msg = vm->lastError; return false; }
        msg = "ejecutando " + curGame.name;
        return true;
    }
    bool loading_() const { return isLoading; }
    static int threadEntry(void *p) {
        J2meRuntime *r = (J2meRuntime *)p;
#ifdef __WIIU__
        // 1.4.3: la VM se fija al núcleo 2. El hilo principal (interfaz + GX2 + subida de la textura 480x800) vive en el núcleo 1;
        // con afinidad "cualquiera" la VM podía acabar compartiendo núcleo con él y perder la mitad de la CPU en las escenas pesadas.
        if (!getenv("J2ME_ANYCORE") && OSSetThreadAffinity(OSGetCurrentThread(), OS_THREAD_ATTRIB_AFFINITY_CPU2)) { r->pinned = true; sleepMs(1); }
#endif
        r->mu.lock();
        bool ok = r->loadGame();
        r->isLoading = false;
        if (!ok) r->done = true;
        r->mu.unlock();
        r->vmLoop();
        r->threadDone = true;
        return 0;
    }

    // Bucle del hilo de la VM: ejecuta pasadas cortas con el mutex tomado y duerme cuando todos los hilos Java duermen.
    void vmLoop() {
        while (!quitReq) {
            bool idle = false; int64_t waitMs = 2;
            mu.lock();
            drainPending();
            if (vm) publishFrame();
            // EXPERIMENTO: durante los primeros 20 s del juego se pide un repintado cada segundo (EV_REPAINT: solo repinta, no llama a
            // hideNotify/showNotify). Si la textura que "no carga" aparece sola, el problema es un repintado que el juego nunca pide.
            if (paused) kickLast = 0;                    // al reanudar no se dispara un repintado inmediato
            if (vm && !done && !paused) {
                int64_t kn = vm->nowMs();
                if (kickLast == 0) kickLast = kn;
                if (kn < 20000 && kn - kickLast >= 1000) { host.events.push_back({EV_REPAINT, 0, 0, 0}); kickLast = kn; }
            }
            if (vm && !done && !paused) {
                debugHooks();
                int64_t t0 = vm->nowMs();
                for (;;) {
                    if (!vm->tick(budgetT) || vm->exitRequested || host.exitRequested) { done = true; break; }
                    if (!vm->anyRunnable() || vm->nowMs() - t0 >= 3 || wantLock > 0) break;
                }
                diagnostics((double)(vm->nowMs() - t0));
                autoPace();
                publishFrame();
                idle = !vm->anyRunnable();
                if (idle) { int64_t nw = vm->nextWakeMs(); if (nw >= 0) waitMs = std::max<int64_t>(1, std::min<int64_t>(4, nw - vm->nowMs())); }
            } else idle = true;
            mu.unlock();
            if (done) break;
            if (paused) { sleepMs(5); busySince = 0; }
            else if (idle) { sleepMs((int)waitMs); busySince = 0; }
            else if (wantLock > 0) { int n = 0; while (wantLock > 0 && n++ < 20) sleepMs(1); busySince = 0; }   // sleep real: SDL_Delay(0) no cede el mutex en Wii U
            else {
                // Un juego que no duerme nunca (bucle de carga, espera activa...) dejaba este hilo girando al 100 %. En la Wii U los hilos de
                // igual prioridad no se turnan solos: si comparte núcleo con la interfaz, la interfaz se queda sin CPU y TODO parece congelado.
                // Cada ~25 ms de trabajo seguido se duerme 1 ms de verdad (≈4 % de coste) para que cualquier otro hilo pueda ejecutarse.
                const int64_t nw = steadyNs() / 1000000;
                if (busySince == 0) busySince = nw;
                else if (nw - busySince >= (pinned ? 100 : 25)) { sleepMs(1); busySince = 0; }
            }
        }
    }
    int64_t busySince = 0;
    bool pinned = false;                      // la VM tiene un núcleo propio (Wii U): basta con ceder la CPU muy de vez en cuando

    bool stuck() const override { return zombie; }
    void stop() override {
        if (zombie) return;                       // ya se intentó y el hilo no terminó: no volver a esperar
        quitReq = true;
        if (thr.joinable()) {
            // Antes: join() sin límite. Si el juego (o una función nativa) no devolvía el control, "Cerrar juego" congelaba la consola
            // para siempre. Ahora se espera como máximo ~4 s; si el hilo sigue atascado se abandona y el llamador no libera este objeto.
            for (int i = 0; i < 800 && !threadDone; ++i) sleepMs(5);
            if (threadDone) thr.join();
            else { zombie = true; return; }
        }
        threaded = false;
        audioEngine().closeAll();
        audioEngine().setPaused(false);
        if (logf) { fclose(logf); logf = nullptr; }
        vm.reset();
    }
    int64_t pauseStartNs = 0, kickLast = 0;
    static int64_t steadyNs() { return std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
    void pause(bool p) override {
        if (p == paused) return;
        // El tiempo en pausa NO cuenta para el juego (System.currentTimeMillis/nanoTime/Thread.sleep): sin esto, al volver del menú
        // el juego veía que habían pasado varios segundos de golpe y se quedaba "congelado" ejecutando todos los pasos atrasados.
        if (p) pauseStartNs = steadyNs();
        else if (vm && pauseStartNs) { vm->pausedMs.fetch_add((int)((steadyNs() - pauseStartNs) / 1000000)); pauseStartNs = 0; }
        paused = p; audioEngine().setPaused(p);
        // Antes se enviaba siempre hideNotify() al abrir el menú y showNotify() al cerrarlo. Como la VM está congelada mientras el
        // menú está abierto, el hilo de eventos del juego no llegaba a procesar el "hide" y, al continuar, recibía hide+show SEGUIDOS.
        // Muchos juegos (Gameloft...) lo interpretan como "vuelvo de segundo plano": recargan texturas y repintan (parpadeos / gráficos
        // rotos durante unos segundos). Ahora el menú solo congela la VM; los eventos solo se envían si el juego lo pide (opción).
        if (notifyPause) push(p ? EV_HIDE : EV_SHOW);
    }
    void setNotifyPause(bool on) override { notifyPause = on; }
    void resize(int w, int h) override {
        if (threaded) lockMain();
        host.width = w; host.height = h;
        host.frame.assign((size_t)w * h, 0xFF000000u);
        host.flushCount++;
        push(EV_REPAINT);
        if (threaded) mu.unlock();
    }
    void keyEvent(int k, bool down) override {
        push(down ? EV_KEY_DOWN : EV_KEY_UP, k);
    }
    void pointerEvent(int x, int y, bool down) override {
        if (down) push(ptrDown ? EV_PTR_DRAG : EV_PTR_DOWN, x, y);
        else if (ptrDown) push(EV_PTR_UP, x, y);
        ptrDown = down;
    }
    int dbgCount = 0;
    int64_t diagNext = 5000, diagLast = 0, diagUpd = 0; uint64_t diagFlush = 0; double diagVmMs = 0;
    // Cada ~5 s escribe en el .log: fotogramas/s del juego, ms de VM por actualización y estado de los hilos.
    void diagnostics(double vmMs) {
        diagUpd++; diagVmMs += vmMs;
        int64_t now = vm->nowMs();
        if (now < diagNext) return;
        if (logf) {
            static const char *st[] = {"RUN", "SLEEP", "WAIT", "BLK_MON", "BLK_INIT", "DEAD"};
            double secs = (now - diagLast) / 1000.0; if (secs < 0.1) secs = 0.1;
            fprintf(logf, "[diag t=%llds] juego %.1f fps, VM ocupada %.0f%%, %dx%d, limite=%d, sleeps/fot=%.2f reloj/fot=%.2f, hilos:", (long long)(now / 1000),
                    (host.flushCount - diagFlush) / secs, diagVmMs / (secs * 10.0), host.width, host.height, host.fpsCap.load(),
                    host.flushCount ? (double)vm->statSleep / host.flushCount : 0.0, host.flushCount ? (double)vm->statClock / host.flushCount : 0.0);
            for (Thread *t : vm->threads) {
                fprintf(logf, " T%d=%s", t->id, st[t->state]);
                if (!t->frames.empty()) { Frame &f = t->frames.back(); fprintf(logf, "(%s.%s)", f.m->owner->name.c_str(), f.m->name.c_str()); }
            }
            fprintf(logf, " GC=%llu(%.1fms)\n", (unsigned long long)vm->gcCount, vm->gcMs); fflush(logf);
        }
        diagNext = now + 5000; diagLast = now; diagUpd = 0; diagVmMs = 0; diagFlush = host.flushCount;
    }
    void dumpThreads() {
        static const char *st[] = {"RUN","SLEEP","WAIT","BLK_MON","BLK_INIT","DEAD"};
        fprintf(stderr, "---- hilos ----\n");
        for (Thread *t : vm->threads) {
            fprintf(stderr, "T%d %s wakeAt=%lld frames=%zu\n", t->id, st[t->state], (long long)t->wakeAt, t->frames.size());
            int n = 0;
            for (int i = (int)t->frames.size() - 1; i >= 0 && n < 8; --i, ++n) {
                Frame &f = t->frames[i];
                fprintf(stderr, "   %s.%s%s pc=%u\n", f.m->owner->name.c_str(), f.m->name.c_str(), f.m->desc.c_str(), f.pc);
            }
            if (t->waitObj && t->waitObj->cls) fprintf(stderr, "   esperando objeto de clase %s\n", t->waitObj->cls->name.c_str());
        }
    }
    void debugHooks() {
        static const char *e_prof = getenv("J2ME_PROF"), *e_dump = getenv("J2ME_DUMP");
        if (!e_prof && !e_dump) return;
        if (e_prof) g_profOn = true;
        if (e_prof && dbgCount > 0 && dbgCount % atoi(e_prof) == 0) {
            std::vector<std::pair<long, std::string>> v;
            for (auto &kv : g_prof) v.push_back({kv.second, kv.first});
            std::sort(v.rbegin(), v.rend());
            fprintf(stderr, "---- nativos más llamados ----\n");
            for (size_t i = 0; i < v.size() && i < 40; ++i) fprintf(stderr, "%8ld %s\n", v[i].first, v[i].second.c_str());
            g_prof.clear();
        }
        if (e_prof && !e_dump) ++dbgCount;
        if (e_dump && ++dbgCount % atoi(e_dump) == 0) dumpThreads();
    }
    void syncFrame() {
        if (host.flushCount != lastFlushSeen && !host.frame.empty()) {
            std::swap(present, host.frame);
            presW = host.width; presH = host.height;
            lastFlushSeen = host.flushCount; ++presSerial;
        }
    }
    void update() override {
        if (!vm) return;
        if (threaded) {
            // La VM va por su cuenta: aquí solo se recoge el último fotograma (intercambio de búferes, sin copiar).
            takePublished();                          // nunca espera a la VM: si no hay fotograma nuevo se repite el anterior
            return;
        }
        if (done || paused) return;
        debugHooks();
        // Modo sin hilo (J2ME_NOTHREAD): la VM ejecuta pasadas mientras haya hilos listos y quede tiempo en la franja del fotograma.
        int64_t t0 = vm->nowMs();
        for (;;) {
            if (!vm->tick(budget) || vm->exitRequested || host.exitRequested) { done = true; break; }
            if (!vm->anyRunnable() || vm->nowMs() - t0 >= sliceMs) break;
        }
        diagnostics((double)(vm->nowMs() - t0));
        autoPace();
        syncFrame();
    }
    const uint32_t *pixels() const override { return present.data(); }
    int width() const override { return presW; }
    int height() const override { return presH; }
    // --- Ritmo automático ---
    // Mide cada segundo cómo se comporta el juego: si duerme (Thread.sleep) casi una vez por fotograma se frena solo y se le deja
    // en paz; si dibuja sin freno y llega al tope de 60 fps, iba a correr mucho más rápido de lo que ningún móvil de la época
    // podía, así que se le pone un tope de 30 fps. Se decide tras 2 ventanas seguidas para no oscilar.
    std::atomic<bool> autoMode{false};
    int64_t apNext = 0, apLast = 0; uint64_t apF = 0, apS = 0; int apVotes = 0;
    void apReset() { apNext = 0; apLast = 0; apF = apS = 0; apVotes = 0; }
    void autoPace() {
        if (!autoMode || !vm) return;
        int64_t now = vm->nowMs();
        if (apNext == 0) { apNext = now + 1000; apLast = now; apF = host.flushCount; apS = vm->statSleep; return; }
        if (now < apNext) return;
        double secs = (now - apLast) / 1000.0;
        uint64_t F = host.flushCount - apF, S = vm->statSleep - apS;
        apNext = now + 1000; apLast = now; apF = host.flushCount; apS = vm->statSleep;
        if (secs < 0.2 || F < 5) return;                       // cargando o sin dibujar: no se decide nada
        double rate = F / secs; bool self = S >= 0.5 * F;
        int cur = host.fpsCap, want = cur;
        if (self) want = 60;
        else if (cur >= 60 && rate >= 55) want = 30;
        if (want != cur) {
            if (++apVotes >= 2) {
                host.fpsCap = want; apVotes = 0;
                if (logf) { fprintf(logf, "[auto] t=%llds ritmo: %.1f fps, sleeps/fot=%.2f -> %s, tope %d fps\n", (long long)(now / 1000), rate, (double)S / F, self ? "se frena solo" : "sin freno propio", want); fflush(logf); }
            }
        } else apVotes = 0;
    }
    int currentFpsCap() const override { return host.fpsCap; }
    void setFpsCap(int c) override {
        if (c < 0) { if (!autoMode) { autoMode = true; host.fpsCap = 60; } }
        else { autoMode = false; host.fpsCap = c; }
    }
    uint64_t frameSerial() const override { return presSerial; }
    bool isReal() const override { return true; }
    std::string status() const override {
        if (!threaded) return msg;
        if (!mu.tryLock()) return lastMsg;
        lastMsg = msg; std::string s = msg; mu.unlock(); return s;
    }
    std::string notice() const override {
        if (!threaded || !vm) return host.lastNotice;
        if (!mu.tryLock()) return std::string();
        std::string s = host.lastNotice; mu.unlock(); return s;
    }
    bool finished() const override { return done; }
    bool loading() const override { return loading_(); }
};

Runtime *createJ2meRuntime() { return new J2meRuntime(); }
