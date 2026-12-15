// Métodos nativos de la librería base (java.lang.*). Los de lcdui/rms/media van en otros archivos.
// Convención: args[i] son SLOTS; long/double ocupan 2 (el valor está en el primero).
#include "vm.h"
#include "midp.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <unordered_map>
extern bool g_profOn;
extern std::unordered_map<std::string, long> g_prof;

#define NAT(sig) vm.natives[sig] = [](VM &vm, Thread &t, Value *a, Value *r) -> void
#define UNUSED (void)vm; (void)t; (void)a; (void)r

static void retI(Value *r, int32_t v) { r->l = 0; r->i = v; }
static void retL(Value *r, int64_t v) { r->l = v; }
static void retD(Value *r, double v) { r->l = 0; r->d = v; }
static void retF(Value *r, float v) { r->l = 0; r->f = v; }
static void retRef(Value *r, Object *o) { r->l = 0; r->ref = o; }

// ----------------------------------------------------------------------------- números -> texto (formato de Java)
static std::string javaNumString(double v, bool isFloat) {
    if (v != v) return "NaN";
    if (std::isinf(v)) return v > 0 ? "Infinity" : "-Infinity";
    if (v == 0) return std::signbit(v) ? "-0.0" : "0.0";
    bool neg = v < 0;
    double av = std::fabs(v);
    char buf[64];
    int maxp = isFloat ? 9 : 17;
    for (int prec = 1; prec <= maxp; ++prec) {
        snprintf(buf, sizeof buf, "%.*e", prec - 1, av);
        if (isFloat ? (strtof(buf, nullptr) == (float)av) : (strtod(buf, nullptr) == av)) break;
    }
    std::string s = buf;
    size_t e = s.find('e');
    int exp10 = atoi(s.c_str() + e + 1);
    std::string digits;
    for (size_t i = 0; i < e; ++i) if (s[i] >= '0' && s[i] <= '9') digits += s[i];
    while (digits.size() > 1 && digits.back() == '0') digits.pop_back();
    std::string out;
    if (av >= 1e-3 && av < 1e7) {
        if (exp10 >= 0) {
            std::string ip = digits.substr(0, std::min<size_t>(digits.size(), exp10 + 1));
            while ((int)ip.size() < exp10 + 1) ip += '0';
            std::string fp = (int)digits.size() > exp10 + 1 ? digits.substr(exp10 + 1) : "0";
            out = ip + "." + fp;
        } else out = "0." + std::string(-exp10 - 1, '0') + digits;
    } else {
        out = digits.substr(0, 1) + "." + (digits.size() > 1 ? digits.substr(1) : "0") + "E" + std::to_string(exp10);
    }
    return neg ? "-" + out : out;
}

static bool parseNumber(const std::string &in, double &out) {
    size_t b = 0, e = in.size();
    while (b < e && (unsigned char)in[b] <= ' ') b++;
    while (e > b && (unsigned char)in[e - 1] <= ' ') e--;
    std::string s = in.substr(b, e - b);
    if (s.empty()) return false;
    if (s == "NaN") { out = NAN; return true; }
    if (s == "Infinity" || s == "+Infinity") { out = INFINITY; return true; }
    if (s == "-Infinity") { out = -INFINITY; return true; }
    if (!s.empty() && (s.back() == 'f' || s.back() == 'F' || s.back() == 'd' || s.back() == 'D')) s.pop_back();
    if (s.empty() || s.find_first_of("xXpP") != std::string::npos) return false;
    char *end = nullptr;
    out = strtod(s.c_str(), &end);
    return end && *end == 0;
}

// ----------------------------------------------------------------------------- hilos: ayudas
static int slotOf(VM &vm, const char *name) { Field *f = vm.fieldByName(vm.clsThread, name); return f ? f->slot : -1; }

static Thread *threadById(VM &vm, int id) {
    for (Thread *x : vm.threads) if (x->id == id) return x;
    return nullptr;
}

static Object *javaThreadOf(VM &vm, Thread &t) {
    if (!t.javaObj) {
        Object *o = vm.newInstance(vm.clsThread);
        ifields(o)[slotOf(vm, "tid")].i = t.id;
        ifields(o)[vm.threadAliveSlot].i = 1;
        t.javaObj = o;
    }
    return t.javaObj;
}

void registerNatives(VM &vm) {
    registerMidpNatives(vm);
    // ---------------- java.lang.Object
    NAT("java/lang/Object.hashCode()I") {
        UNUSED; Object *o = a[0].ref;
        if (!o->hash) { vm.hashCounter = (int32_t)((uint32_t)vm.hashCounter * 1103515245u + 12345u); o->hash = (vm.hashCounter & 0x7fffffff) | 1; }
        retI(r, o->hash);
    };
    NAT("java/lang/Object.getClass()Ljava/lang/Class;") { UNUSED; retRef(r, vm.classMirror(a[0].ref->cls)); };
    NAT("java/lang/Object.clone()Ljava/lang/Object;") {
        UNUSED; Object *o = a[0].ref;
        if (isArrayObj(o)) {
            Array *src = (Array *)o;
            Array *dst = vm.newArray(o->cls, src->length);
            if (!dst) { vm.throwNew(t, "java/lang/OutOfMemoryError"); return; }
            size_t es = src->etype == 'Z' || src->etype == 'B' ? 1 : src->etype == 'C' || src->etype == 'S' ? 2 : src->etype == 'I' || src->etype == 'F' ? 4 : src->etype == 'L' ? sizeof(void *) : 8;
            memcpy(adata(dst), adata(src), es * src->length);
            retRef(r, dst);
        } else {
            Object *c = vm.newInstance(o->cls);
            if (!c) { vm.throwNew(t, "java/lang/OutOfMemoryError"); return; }
            memcpy(ifields(c), ifields(o), (size_t)o->cls->instSlots * sizeof(Value));
            retRef(r, c);
        }
    };
    NAT("java/lang/Object.wait(J)V") {
        UNUSED; Object *o = a[0].ref; int64_t ms = a[1].l;
        auto it = vm.monitors.find(o);
        if (it == vm.monitors.end() || it->second.owner != &t) { vm.throwNew(t, "java/lang/IllegalMonitorStateException", "current thread not owner"); return; }
        int cnt = it->second.count;
        vm.monitors.erase(it);
        t.state = T_WAITING; t.waitObj = o; t.monCount = cnt;
        t.wakeAt = ms > 0 ? vm.nowMs() + ms : 0;
        t.waitSeq = ++vm.waitCounter;
    };
    NAT("java/lang/Object.notify()V") {
        UNUSED; Object *o = a[0].ref;
        auto it = vm.monitors.find(o);
        if (it == vm.monitors.end() || it->second.owner != &t) { vm.throwNew(t, "java/lang/IllegalMonitorStateException", "current thread not owner"); return; }
        Thread *best = nullptr;
        for (Thread *w : vm.threads) if (w->state == T_WAITING && w->waitObj == o && (!best || w->waitSeq < best->waitSeq)) best = w;
        if (best) { best->state = T_BLOCKED_MON; best->wakeAt = 0; }
    };
    NAT("java/lang/Object.notifyAll()V") {
        UNUSED; Object *o = a[0].ref;
        auto it = vm.monitors.find(o);
        if (it == vm.monitors.end() || it->second.owner != &t) { vm.throwNew(t, "java/lang/IllegalMonitorStateException", "current thread not owner"); return; }
        for (Thread *w : vm.threads) if (w->state == T_WAITING && w->waitObj == o) { w->state = T_BLOCKED_MON; w->wakeAt = 0; }
    };

    // ---------------- java.lang.Class
    NAT("java/lang/Class.getName()Ljava/lang/String;") {
        UNUSED; std::string n = vm.classFromMirror(a[0].ref)->name;
        for (char &c : n) if (c == '/') c = '.';
        retRef(r, vm.newStringUtf8(n));
    };
    NAT("java/lang/Class.forName(Ljava/lang/String;)Ljava/lang/Class;") {
        UNUSED;
        if (!a[0].ref) { vm.throwNew(t, "java/lang/NullPointerException"); return; }
        std::string n = vm.toUtf8(a[0].ref);
        for (char &c : n) if (c == '.') c = '/';
        Class *c = vm.loadClass(n);
        if (!c) { vm.throwNew(t, "java/lang/ClassNotFoundException", n); return; }
        retRef(r, vm.classMirror(c));
    };
    NAT("java/lang/Class.initialize0()V") { UNUSED; vm.ensureInit(&t, vm.classFromMirror(a[0].ref)); };
    NAT("java/lang/Class.newInstance0()Ljava/lang/Object;") {
        UNUSED; Class *c = vm.classFromMirror(a[0].ref);
        auto it = c->mmap.find("<init>()V");
        if ((c->flags & (ACC_INTERFACE | ACC_ABSTRACT)) || it == c->mmap.end()) { vm.throwNew(t, "java/lang/InstantiationException", c->name); return; }
        Object *o = vm.newInstance(c);
        if (!o) { vm.throwNew(t, "java/lang/OutOfMemoryError"); return; }
        retRef(r, o);
        t.pendM = it->second; t.pendArgs[0].l = 0; t.pendArgs[0].ref = o;     // se ejecuta el constructor tras devolver
    };
    NAT("java/lang/Class.isInterface()Z") { UNUSED; retI(r, vm.classFromMirror(a[0].ref)->isInterface()); };
    NAT("java/lang/Class.isArray()Z") { UNUSED; retI(r, vm.classFromMirror(a[0].ref)->isArray); };
    NAT("java/lang/Class.isInstance(Ljava/lang/Object;)Z") {
        UNUSED; Object *o = a[1].ref; retI(r, o && vm.isAssignable(o->cls, vm.classFromMirror(a[0].ref)));
    };
    NAT("java/lang/Class.isAssignableFrom(Ljava/lang/Class;)Z") {
        UNUSED; if (!a[1].ref) { vm.throwNew(t, "java/lang/NullPointerException"); return; }
        retI(r, vm.isAssignable(vm.classFromMirror(a[1].ref), vm.classFromMirror(a[0].ref)));
    };
    NAT("java/lang/Class.getResource0(Ljava/lang/String;)[B") {
        UNUSED; std::string n = vm.toUtf8(a[1].ref);        // a[0] = this (Class)
        while (!n.empty() && n[0] == '/') n.erase(0, 1);      // algunos juegos piden "//ruta" (doble barra): los móviles lo toleran
        std::vector<uint8_t> data;
        bool ok = vm.resourceLoader && vm.resourceLoader(n, data);
        if (getenv("J2ME_RES")) fprintf(stderr, "[res] '%s' -> %s (%zu bytes)\n", n.c_str(), ok ? "OK" : "NO ENCONTRADO", data.size());
        if (!ok) { retRef(r, nullptr); return; }
        Array *arr = vm.newPrimArray('B', (int)data.size());
        if (!arr) { vm.throwNew(t, "java/lang/OutOfMemoryError"); return; }
        if (!data.empty()) memcpy(adata(arr), data.data(), data.size());
        retRef(r, arr);
    };

    // ---------------- java.lang.System / Runtime
    NAT("java/lang/System.currentTimeMillis()J") {
        UNUSED; vm.statClock++;
        int64_t now = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count() - (int64_t)vm.pausedMs.load();
        retL(r, now);
        // Espera activa: muchos juegos limitan sus fps con "while (currentTimeMillis() < objetivo);", lo que ocupa el 100 % de la CPU sin hacer nada
        // (en Dino Crisis eran 213 millones de llamadas por minuto). Si se lee el reloj muchas veces seguidas sin que cambie el milisegundo, se
        // duerme el hilo 1 ms: el juego espera lo mismo, pero deja libre la CPU. Sin thread_local (el enlazador de Wii U no soporta TLS).
        static int64_t lastMs = -1; static int sameCount = 0;
        if (now == lastMs) {
            if (++sameCount >= 50) { sameCount = 0; t.state = T_SLEEPING; t.wakeAt = vm.nowMs() + 1; }
        } else { lastMs = now; sameCount = 0; }
    };
    NAT("java/lang/System.nanoTime()J") {
        UNUSED; vm.statClock++; retL(r, std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count() - (int64_t)vm.pausedMs.load() * 1000000);
    };
    NAT("java/lang/System.identityHashCode(Ljava/lang/Object;)I") {
        UNUSED; Object *o = a[0].ref;
        if (!o) { retI(r, 0); return; }
        if (!o->hash) { vm.hashCounter = (int32_t)((uint32_t)vm.hashCounter * 1103515245u + 12345u); o->hash = (vm.hashCounter & 0x7fffffff) | 1; }
        retI(r, o->hash);
    };
    NAT("java/lang/System.gc()V") { UNUSED; vm.gcHint(); };
    NAT("java/lang/System.writeOut(Ljava/lang/String;Z)V") {
        UNUSED; if (vm.output) vm.output(vm.toUtf8(a[0].ref), a[1].i != 0);
    };
    NAT("java/lang/System.getProperty(Ljava/lang/String;)Ljava/lang/String;") {
        UNUSED;
        if (!a[0].ref) { vm.throwNew(t, "java/lang/NullPointerException"); return; }
        auto it = vm.props.find(vm.toUtf8(a[0].ref));
        retRef(r, it == vm.props.end() ? nullptr : vm.newStringUtf8(it->second));
    };
    NAT("java/lang/System.arraycopy(Ljava/lang/Object;ILjava/lang/Object;II)V") {
        UNUSED;
        Array *src = (Array *)a[0].ref, *dst = (Array *)a[2].ref;
        int sp = a[1].i, dp = a[3].i, n = a[4].i;
        if (!src || !dst) { vm.throwNew(t, "java/lang/NullPointerException"); return; }
        if (!isArrayObj(src) || !isArrayObj(dst) || src->etype != dst->etype) { vm.throwNew(t, "java/lang/ArrayStoreException"); return; }
        if (sp < 0 || dp < 0 || n < 0 || (int64_t)sp + n > src->length || (int64_t)dp + n > dst->length) {
            vm.throwNew(t, "java/lang/ArrayIndexOutOfBoundsException"); return; }
        size_t es = src->etype == 'Z' || src->etype == 'B' ? 1 : src->etype == 'C' || src->etype == 'S' ? 2 : src->etype == 'I' || src->etype == 'F' ? 4 : src->etype == 'L' ? sizeof(void *) : 8;
        memmove(adata(dst) + (size_t)dp * es, adata(src) + (size_t)sp * es, (size_t)n * es);
    };
    NAT("java/lang/Runtime.freeMemory()J") { UNUSED; retL(r, vm.gcThreshold > vm.allocBytes ? (int64_t)(vm.gcThreshold - vm.allocBytes) : 0); };
    NAT("java/lang/Runtime.totalMemory()J") { UNUSED; retL(r, (int64_t)vm.gcThreshold); };
    NAT("java/lang/Runtime.gc()V") { UNUSED; vm.gcHint(); };
    NAT("java/lang/Runtime.exit(I)V") { UNUSED; vm.exitRequested = true; vm.exitCode = a[1].i; };

    // ---------------- java.lang.Math
#define MATH1(n, expr) NAT("java/lang/Math." n "(D)D") { UNUSED; double x = a[0].d; retD(r, expr); };
    MATH1("sin", std::sin(x)) MATH1("cos", std::cos(x)) MATH1("tan", std::tan(x)) MATH1("sqrt", std::sqrt(x))
    MATH1("asin", std::asin(x)) MATH1("acos", std::acos(x)) MATH1("atan", std::atan(x)) MATH1("exp", std::exp(x))
    MATH1("log", std::log(x)) MATH1("floor", std::floor(x)) MATH1("ceil", std::ceil(x)) MATH1("rint", std::nearbyint(x))
    NAT("java/lang/Math.atan2(DD)D") { UNUSED; retD(r, std::atan2(a[0].d, a[2].d)); };
    NAT("java/lang/Math.pow(DD)D") { UNUSED; retD(r, std::pow(a[0].d, a[2].d)); };

    // ---------------- Float / Double
    NAT("java/lang/Float.floatToIntBits(F)I") { UNUSED; float f = a[0].f; int32_t i; memcpy(&i, &f, 4); retI(r, i); };
    NAT("java/lang/Float.intBitsToFloat(I)F") { UNUSED; int32_t i = a[0].i; float f; memcpy(&f, &i, 4); retF(r, f); };
    NAT("java/lang/Double.doubleToLongBits(D)J") { UNUSED; double d = a[0].d; int64_t l; memcpy(&l, &d, 8); retL(r, l); };
    NAT("java/lang/Double.longBitsToDouble(J)D") { UNUSED; int64_t l = a[0].l; double d; memcpy(&d, &l, 8); retD(r, d); };
    NAT("java/lang/Float.toString0(F)Ljava/lang/String;") { UNUSED; retRef(r, vm.newStringUtf8(javaNumString((double)a[0].f, true))); };
    NAT("java/lang/Double.toString0(D)Ljava/lang/String;") { UNUSED; retRef(r, vm.newStringUtf8(javaNumString(a[0].d, false))); };
    NAT("java/lang/Double.parse0(Ljava/lang/String;)D") {
        UNUSED;
        if (!a[0].ref) { vm.throwNew(t, "java/lang/NullPointerException"); return; }
        std::string s = vm.toUtf8(a[0].ref); double d;
        if (!parseNumber(s, d)) { vm.throwNew(t, "java/lang/NumberFormatException", s); return; }
        retD(r, d);
    };

    // ---------------- String
    NAT("java/lang/String.intern()Ljava/lang/String;") { UNUSED; retRef(r, vm.intern(vm.toU16(a[0].ref))); };

    // ---------------- Thread
    NAT("java/lang/Thread.currentThread()Ljava/lang/Thread;") { UNUSED; retRef(r, javaThreadOf(vm, t)); };
    NAT("java/lang/Thread.start0()V") {
        UNUSED; Object *o = a[0].ref;
        Thread *nt = vm.newThread(o);
        ifields(o)[slotOf(vm, "tid")].i = nt->id;
        Method *run = vm.findVirtual(o->cls, vm.findMethod(vm.clsThread, "run", "()V"));
        if (!run || !vm.pushFrame(nt, run, a, true)) { nt->state = T_DEAD; vm.throwNew(t, "java/lang/OutOfMemoryError"); }
    };
    NAT("java/lang/Thread.sleep(J)V") {
        UNUSED; int64_t ms = a[0].l;
        if (ms < 0) { vm.throwNew(t, "java/lang/IllegalArgumentException", "timeout value is negative"); return; }
        if (g_profOn) g_prof["Thread.sleep(" + std::to_string(ms) + ")"]++;
        if (ms == 0) { t.yieldReq = true; return; }
        if (ms >= 8) vm.statSleep++;
        t.state = T_SLEEPING; t.wakeAt = vm.nowMs() + ms;
    };
    NAT("java/lang/Throwable.trace0()Ljava/lang/String;") {
        UNUSED; static const bool tr = getenv("J2ME_THROWTRACE") != nullptr;
        if (!tr) { retRef(r, nullptr); return; }
        std::string s; int n = 0;
        for (size_t i = t.frames.size(); i-- > 0 && n < 14; ++n) s += "    at " + t.frames[i].m->owner->name + "." + t.frames[i].m->name + t.frames[i].m->desc + " pc=" + std::to_string(t.frames[i].pc) + "\n";
        retRef(r, vm.newStringUtf8(s));
    };
    NAT("java/lang/Thread.yield()V") { UNUSED; t.yieldReq = true; };
    NAT("java/lang/Thread.interrupt0()V") {
        UNUSED; Thread *x = threadById(vm, ifields(a[0].ref)[slotOf(vm, "tid")].i);
        if (!x) return;
        if (x->state == T_SLEEPING) { x->state = T_RUNNABLE; vm.throwNew(*x, "java/lang/InterruptedException"); }
        else if (x->state == T_WAITING) { x->state = T_BLOCKED_MON; x->wakeAt = 0; vm.throwNew(*x, "java/lang/InterruptedException"); }
    };
}
