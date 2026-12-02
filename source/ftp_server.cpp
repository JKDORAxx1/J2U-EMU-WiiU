// Servidor FTP mínimo (ver ftp_server.h). Sockets BSD bloqueantes + select() con tiempo límite, un hilo por sesión.
#include "ftp_server.h"
#include "sync.h"
#include <algorithm>
#include <atomic>
#include <cctype>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <string>
#include <vector>
#include <arpa/inet.h>
#include <dirent.h>
#include <netinet/in.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

// --- Lo único específico de Wii U: averiguar la IP de la consola (nn::ac). Si el encabezado no existe se compila sin él
// (el servidor funciona igual; solo que no puede mostrar la IP y la anuncia como 0.0.0.0, que los clientes sustituyen por la de la conexión).
#ifdef __WIIU__
#if __has_include(<nn/ac/c_interface.h>)
#include <nn/ac/c_interface.h>
#define J2U_HAVE_AC 1
#endif
#endif

namespace {

const int kMaxSessions = 4;
const unsigned kSessionStack = 192u << 10;
const int kIdleSeconds = 300;              // una sesión sin actividad se cierra
const int kStallSeconds = 30;              // una transferencia sin avanzar se aborta

std::atomic<bool> gRun{false};
int gListen = -1, gPort = 0;
std::atomic<uint32_t> gIp{0};              // IPv4 de la consola (orden de host); 0 = desconocida
std::string gRoot;                         // carpeta raíz del servidor, sin "/" final
std::atomic<int> gClients{0}, gReceived{0}, gChanges{0}, gPasvNext{0};
Mtx gLastMu;
std::string gLast;
Thr gAcceptThr;
#ifdef J2U_HAVE_AC
bool gAcUp = false;
#endif

#ifdef MSG_NOSIGNAL
const int kSendFlags = MSG_NOSIGNAL;
#else
const int kSendFlags = 0;
#endif

void closeSock(int &fd) { if (fd >= 0) { close(fd); fd = -1; } }

// Dirección local (orden de host) de un socket ya conectado; 0 si no se pudo saber.
uint32_t localIpOf(int fd) {
    sockaddr_in b; socklen_t l = sizeof b; memset(&b, 0, sizeof b);
    if (getsockname(fd, (sockaddr *)&b, &l) != 0 || b.sin_family != AF_INET) return 0;
    return ntohl(b.sin_addr.s_addr);
}

// ----------------------------------------------------------------------------- entrada/salida con tiempo límite
// >0 bytes leídos; 0 = el otro lado cerró; -1 error; -2 nada que leer en `ms` milisegundos
int recvSome(int fd, char *buf, int n, int ms) {
    fd_set rf; FD_ZERO(&rf); FD_SET(fd, &rf);
    timeval tv; tv.tv_sec = ms / 1000; tv.tv_usec = (ms % 1000) * 1000;
    int r = select(fd + 1, &rf, nullptr, nullptr, &tv);
    if (r < 0) return errno == EINTR ? -2 : -1;
    if (r == 0) return -2;
    int k = (int)recv(fd, buf, (size_t)n, 0);
    if (k < 0) return (errno == EINTR || errno == EAGAIN) ? -2 : -1;
    return k;
}

bool sendAll(int fd, const char *p, size_t n) {
    int stalled = 0;
    while (n > 0) {
        if (!gRun) return false;
        fd_set wf; FD_ZERO(&wf); FD_SET(fd, &wf);
        timeval tv; tv.tv_sec = 1; tv.tv_usec = 0;
        int r = select(fd + 1, nullptr, &wf, nullptr, &tv);
        if (r < 0) { if (errno == EINTR) continue; return false; }
        if (r == 0) { if (++stalled >= kStallSeconds) return false; continue; }
        stalled = 0;
        int w = (int)send(fd, p, n > 16384 ? 16384 : n, kSendFlags);
        if (w < 0) { if (errno == EINTR || errno == EAGAIN) continue; return false; }
        p += w; n -= (size_t)w;
    }
    return true;
}

// ----------------------------------------------------------------------------- sesión
struct Session {
    int fd = -1;
    uint32_t peerIp = 0;                   // IP del cliente (orden de host): la conexión de datos debe venir de la misma
    uint32_t localIp = 0;                  // IP de la consola a la que SE CONECTÓ este cliente (la que hay que anunciar en PASV)
    Thr thr;
    std::atomic<bool> done{false};
    std::string cwd = "/";                 // directorio actual (virtual, relativo a la raíz)
    std::string inbuf;
    int pasvFd = -1;                       // socket de escucha del modo pasivo
    std::string renameFrom;                // ruta virtual guardada por RNFR
};

bool reply(Session &s, const std::string &line) {
    std::string l = line + "\r\n";
    return sendAll(s.fd, l.data(), l.size());
}

// Lee una línea de comando. false si hay que cerrar la sesión (cierre del cliente, error, inactividad o parada).
bool readLine(Session &s, std::string &line) {
    int idle = 0;
    for (;;) {
        size_t nl = s.inbuf.find('\n');
        if (nl != std::string::npos) {
            line = s.inbuf.substr(0, nl);
            s.inbuf.erase(0, nl + 1);
            while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back();
            return true;
        }
        if (s.inbuf.size() > 4096) return false;
        if (!gRun) return false;
        char buf[512];
        int k = recvSome(s.fd, buf, sizeof buf, 500);
        if (k > 0) { s.inbuf.append(buf, (size_t)k); idle = 0; }
        else if (k == -2) { if (++idle >= kIdleSeconds * 2) return false; }
        else return false;
    }
}

// ----------------------------------------------------------------------------- rutas (la "jaula")
// Convierte lo que manda el cliente en una ruta virtual normalizada ("/a/b"). Nunca sale de la raíz: un ".." en la raíz se queda en la raíz.
std::string vpath(const Session &s, const std::string &arg, bool &ok) {
    ok = true;
    std::string full = (!arg.empty() && arg[0] == '/') ? arg : s.cwd + "/" + arg;
    std::vector<std::string> parts;
    size_t i = 0;
    while (i <= full.size()) {
        size_t j = full.find('/', i);
        if (j == std::string::npos) j = full.size();
        std::string c = full.substr(i, j - i);
        i = j + 1;
        if (c.empty() || c == ".") continue;
        if (c == "..") { if (!parts.empty()) parts.pop_back(); continue; }
        if (c.size() > 200) { ok = false; continue; }
        for (unsigned char ch : c) if (ch < 32 || ch == '\\' || ch == ':' || ch == '*' || ch == '?' || ch == '"' || ch == '<' || ch == '>' || ch == '|') ok = false;
        parts.push_back(c);
    }
    std::string v;
    for (auto &p : parts) v += "/" + p;
    return v.empty() ? "/" : v;
}
std::string realPath(const std::string &v) { return v == "/" ? gRoot : gRoot + v; }

// ----------------------------------------------------------------------------- conexión de datos (solo pasivo)
int openPasv(Session &s, int &portOut) {
    closeSock(s.pasvFd);
    for (int tries = 0; tries < 40; ++tries) {
        int port = 50000 + (gPasvNext++ % 100);
        int fd = socket(AF_INET, SOCK_STREAM, 0);
        if (fd < 0) return -1;
        int one = 1;
        setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, (const char *)&one, sizeof one);
        sockaddr_in a; memset(&a, 0, sizeof a);
        a.sin_family = AF_INET; a.sin_port = htons((uint16_t)port); a.sin_addr.s_addr = htonl(INADDR_ANY);
        if (bind(fd, (sockaddr *)&a, sizeof a) == 0 && listen(fd, 1) == 0) { s.pasvFd = fd; portOut = port; return 0; }
        close(fd);
    }
    return -1;
}

// Espera (hasta 20 s) a que el cliente se conecte al puerto pasivo. Devuelve el socket de datos o -1.
int openData(Session &s) {
    if (s.pasvFd < 0) return -1;
    int c = -1;
    for (int waited = 0; waited < 20 && gRun; ++waited) {
        fd_set rf; FD_ZERO(&rf); FD_SET(s.pasvFd, &rf);
        timeval tv; tv.tv_sec = 1; tv.tv_usec = 0;
        int r = select(s.pasvFd + 1, &rf, nullptr, nullptr, &tv);
        if (r > 0) {
            sockaddr_in a; socklen_t l = sizeof a; memset(&a, 0, sizeof a);
            c = accept(s.pasvFd, (sockaddr *)&a, &l);
            if (c >= 0 && ntohl(a.sin_addr.s_addr) != s.peerIp) closeSock(c);   // solo el mismo dispositivo que abrió la sesión
            break;
        }
        if (r < 0 && errno != EINTR) break;
    }
    closeSock(s.pasvFd);
    return c;
}

// ----------------------------------------------------------------------------- listados
std::string lsLine(const std::string &name, const struct stat &st) {
    char date[32] = "Jan  1 00:00";
    time_t t = st.st_mtime;
    struct tm tmv;
    if (localtime_r(&t, &tmv)) strftime(date, sizeof date, "%b %e %H:%M", &tmv);
    bool dir = S_ISDIR(st.st_mode);
    char head[128];
    snprintf(head, sizeof head, "%s 1 wiiu wiiu %10lld %s ", dir ? "drwxr-xr-x" : "-rw-r--r--", (long long)(dir ? 0 : st.st_size), date);
    return std::string(head) + name + "\r\n";
}

bool buildListing(const std::string &real, bool namesOnly, std::string &out) {
    struct stat st;
    if (stat(real.c_str(), &st) != 0) return false;
    if (!S_ISDIR(st.st_mode)) {
        size_t sl = real.find_last_of('/');
        std::string n = sl == std::string::npos ? real : real.substr(sl + 1);
        out = namesOnly ? n + "\r\n" : lsLine(n, st);
        return true;
    }
    DIR *d = opendir(real.c_str());
    if (!d) return false;
    std::vector<std::pair<std::string, struct stat>> ents;
    while (dirent *e = readdir(d)) {
        std::string n = e->d_name;
        if (n == "." || n == "..") continue;
        struct stat es;
        if (stat((real + "/" + n).c_str(), &es) != 0) continue;
        ents.emplace_back(n, es);
    }
    closedir(d);
    std::sort(ents.begin(), ents.end(), [](const std::pair<std::string, struct stat> &a, const std::pair<std::string, struct stat> &b) { return a.first < b.first; });
    out.clear();
    for (auto &e : ents) out += namesOnly ? e.first + "\r\n" : lsLine(e.first, e.second);
    return true;
}

void noteChange() { ++gChanges; }

// ----------------------------------------------------------------------------- transferencias
void doList(Session &s, const std::string &argIn, bool namesOnly) {
    std::string arg = argIn;
    while (!arg.empty() && arg[0] == '-') {                // "LIST -a": se ignoran las opciones de ls
        size_t sp = arg.find(' ');
        arg = sp == std::string::npos ? std::string() : arg.substr(sp + 1);
    }
    bool ok; std::string v = vpath(s, arg, ok);
    std::string text;
    if (!ok || !buildListing(realPath(v), namesOnly, text)) { reply(s, "550 No existe"); closeSock(s.pasvFd); return; }
    if (s.pasvFd < 0) { reply(s, "425 Usa PASV primero"); return; }
    reply(s, "150 Enviando listado");
    int d = openData(s);
    if (d < 0) { reply(s, "425 No se pudo abrir la conexion de datos"); return; }
    bool sent = sendAll(d, text.data(), text.size());
    closeSock(d);
    reply(s, sent ? "226 Listado enviado" : "426 Transferencia interrumpida");
}

void doRetr(Session &s, const std::string &arg) {
    bool ok; std::string v = vpath(s, arg, ok);
    struct stat st;
    std::string real = realPath(v);
    if (!ok || v == "/" || stat(real.c_str(), &st) != 0 || !S_ISREG(st.st_mode)) { reply(s, "550 Archivo no disponible"); closeSock(s.pasvFd); return; }
    if (s.pasvFd < 0) { reply(s, "425 Usa PASV primero"); return; }
    FILE *f = fopen(real.c_str(), "rb");
    if (!f) { reply(s, "550 No se pudo abrir"); closeSock(s.pasvFd); return; }
    reply(s, "150 Enviando archivo");
    int d = openData(s);
    if (d < 0) { fclose(f); reply(s, "425 No se pudo abrir la conexion de datos"); return; }
    std::vector<char> buf(32768);
    bool good = true;
    size_t n;
    while (good && (n = fread(buf.data(), 1, buf.size(), f)) > 0) good = sendAll(d, buf.data(), n);
    fclose(f);
    closeSock(d);
    reply(s, good ? "226 Archivo enviado" : "426 Transferencia interrumpida");
}

void doStor(Session &s, const std::string &arg) {
    bool ok; std::string v = vpath(s, arg, ok);
    std::string real = realPath(v), part = real + ".ftppart";
    struct stat st;
    if (!ok || v == "/" || (stat(real.c_str(), &st) == 0 && S_ISDIR(st.st_mode))) { reply(s, "553 Nombre no permitido"); closeSock(s.pasvFd); return; }
    if (s.pasvFd < 0) { reply(s, "425 Usa PASV primero"); return; }
    FILE *f = fopen(part.c_str(), "wb");
    if (!f) { reply(s, "550 No se pudo crear el archivo (carpeta inexistente o tarjeta protegida)"); closeSock(s.pasvFd); return; }
    reply(s, "150 Listo para recibir");
    int d = openData(s);
    if (d < 0) { fclose(f); remove(part.c_str()); reply(s, "425 No se pudo abrir la conexion de datos"); return; }
    std::vector<char> buf(65536);
    bool complete = false, failed = false;
    int idle = 0;
    while (!complete && !failed) {
        if (!gRun) { failed = true; break; }
        int k = recvSome(d, buf.data(), (int)buf.size(), 1000);
        if (k > 0) { idle = 0; if (fwrite(buf.data(), 1, (size_t)k, f) != (size_t)k) failed = true; }
        else if (k == 0) complete = true;                  // el cliente cerró la conexión de datos = fin del archivo
        else if (k == -2) { if (++idle >= kStallSeconds) failed = true; }
        else failed = true;
    }
    closeSock(d);
    if (fclose(f) != 0) failed = true;
    if (complete && !failed) {
        remove(real.c_str());                              // en FAT rename() falla si el destino ya existe
        if (rename(part.c_str(), real.c_str()) != 0) failed = true;
    }
    if (failed || !complete) {
        remove(part.c_str());
        reply(s, "451 Error al recibir el archivo (tarjeta llena o conexion perdida)");
        return;
    }
    size_t sl = v.find_last_of('/');
    gLastMu.lock(); gLast = v.substr(sl + 1); gLastMu.unlock();
    ++gReceived; noteChange();
    reply(s, "226 Archivo recibido");
}

// ----------------------------------------------------------------------------- bucle de comandos
void handleCommand(Session &s, const std::string &cmd, const std::string &arg, bool &quit) {
    bool ok; std::string v, real;
    struct stat st;
    if (cmd == "USER") reply(s, "331 Cualquier contrasena sirve");
    else if (cmd == "PASS") reply(s, "230 Sesion iniciada");
    else if (cmd == "SYST") reply(s, "215 UNIX Type: L8");
    else if (cmd == "FEAT") { std::string f = "211-Extensiones:\r\n UTF8\r\n SIZE\r\n MDTM\r\n211 Fin"; reply(s, f); }
    else if (cmd == "OPTS") reply(s, "200 Vale");
    else if (cmd == "NOOP" || cmd == "ALLO") reply(s, "200 Vale");
    else if (cmd == "TYPE" || cmd == "MODE" || cmd == "STRU") reply(s, "200 Vale");
    else if (cmd == "PWD" || cmd == "XPWD") { std::string q; for (char c : s.cwd) { q += c; if (c == '"') q += '"'; } reply(s, "257 \"" + q + "\" es el directorio actual"); }
    else if (cmd == "CWD" || cmd == "XCWD" || cmd == "CDUP" || cmd == "XCUP") {
        v = vpath(s, (cmd == "CDUP" || cmd == "XCUP") ? ".." : arg, ok);
        if (ok && stat(realPath(v).c_str(), &st) == 0 && S_ISDIR(st.st_mode)) { s.cwd = v; reply(s, "250 Directorio cambiado"); }
        else reply(s, "550 No existe esa carpeta");
    }
    else if (cmd == "PASV") {
        int port = 0;
        if (openPasv(s, port) != 0) { reply(s, "425 No hay puertos libres"); return; }
        uint32_t ip = s.localIp ? s.localIp : (uint32_t)gIp;   // la IP a la que se conectó el cliente (si no se pudo saber, la de la consola)
        if (!ip) { closeSock(s.pasvFd); reply(s, "425 La consola no conoce su propia IP: revisa la conexion a Internet"); return; }
        char b[96];
        snprintf(b, sizeof b, "227 Modo pasivo (%u,%u,%u,%u,%d,%d)", (ip >> 24) & 255, (ip >> 16) & 255, (ip >> 8) & 255, ip & 255, port / 256, port % 256);
        reply(s, b);
    }
    else if (cmd == "EPSV") {
        if (arg == "ALL") { reply(s, "200 Vale"); return; }
        int port = 0;
        if (openPasv(s, port) != 0) { reply(s, "425 No hay puertos libres"); return; }
        reply(s, "229 Modo pasivo extendido (|||" + std::to_string(port) + "|)");
    }
    else if (cmd == "PORT" || cmd == "EPRT") reply(s, "502 Solo modo pasivo: configura el cliente en modo pasivo");
    else if (cmd == "LIST") doList(s, arg, false);
    else if (cmd == "NLST") doList(s, arg, true);
    else if (cmd == "RETR") doRetr(s, arg);
    else if (cmd == "STOR") doStor(s, arg);
    else if (cmd == "SIZE") {
        v = vpath(s, arg, ok);
        if (ok && stat(realPath(v).c_str(), &st) == 0 && S_ISREG(st.st_mode)) reply(s, "213 " + std::to_string((long long)st.st_size));
        else reply(s, "550 No es un archivo");
    }
    else if (cmd == "MDTM") {
        v = vpath(s, arg, ok);
        struct tm tmv;
        if (ok && stat(realPath(v).c_str(), &st) == 0 && S_ISREG(st.st_mode) && (gmtime_r(&st.st_mtime, &tmv) != nullptr)) {
            char b[40]; strftime(b, sizeof b, "213 %Y%m%d%H%M%S", &tmv); reply(s, b);
        } else reply(s, "550 No es un archivo");
    }
    else if (cmd == "DELE") {
        v = vpath(s, arg, ok); real = realPath(v);
        if (ok && v != "/" && stat(real.c_str(), &st) == 0 && S_ISREG(st.st_mode) && remove(real.c_str()) == 0) { noteChange(); reply(s, "250 Archivo borrado"); }
        else reply(s, "550 No se pudo borrar");
    }
    else if (cmd == "MKD" || cmd == "XMKD") {
        v = vpath(s, arg, ok);
        if (ok && v != "/" && mkdir(realPath(v).c_str(), 0777) == 0) { noteChange(); reply(s, "257 \"" + v + "\" creada"); }
        else reply(s, "550 No se pudo crear la carpeta");
    }
    else if (cmd == "RMD" || cmd == "XRMD") {
        v = vpath(s, arg, ok);
        if (ok && v != "/" && rmdir(realPath(v).c_str()) == 0) { noteChange(); reply(s, "250 Carpeta borrada"); }
        else reply(s, "550 No se pudo borrar (debe estar vacia)");
    }
    else if (cmd == "RNFR") {
        v = vpath(s, arg, ok);
        if (ok && v != "/" && stat(realPath(v).c_str(), &st) == 0) { s.renameFrom = v; reply(s, "350 Indica el nombre nuevo (RNTO)"); }
        else { s.renameFrom.clear(); reply(s, "550 No existe"); }
    }
    else if (cmd == "RNTO") {
        v = vpath(s, arg, ok);
        std::string from = s.renameFrom; s.renameFrom.clear();
        if (!from.empty() && ok && v != "/" && rename(realPath(from).c_str(), realPath(v).c_str()) == 0) { noteChange(); reply(s, "250 Renombrado"); }
        else reply(s, "550 No se pudo renombrar");
    }
    else if (cmd == "HELP") reply(s, "214 Servidor FTP de J2U Emulator: sube tus .jar a la carpeta games");
    else if (cmd == "QUIT") { reply(s, "221 Hasta luego"); quit = true; }
    else reply(s, "502 Comando no disponible");
}

int sessionMain(void *p) {
    Session *s = (Session *)p;
    if (reply(*s, "220 J2U Emulator FTP - carpeta games")) {
        std::string line;
        bool quit = false;
        while (!quit && readLine(*s, line)) {
            size_t b = 0;
            while (b < line.size() && !isalpha((unsigned char)line[b])) ++b;      // ignora bytes basura delante (p. ej. secuencias telnet)
            size_t sp = line.find(' ', b);
            std::string cmd = line.substr(b, sp == std::string::npos ? std::string::npos : sp - b);
            std::string arg = sp == std::string::npos ? std::string() : line.substr(sp + 1);
            for (char &c : cmd) c = (char)toupper((unsigned char)c);
            if (cmd.empty()) continue;
            handleCommand(*s, cmd, arg, quit);
        }
    }
    closeSock(s->pasvFd);
    closeSock(s->fd);
    s->done = true;                                       // lo último: después el hilo de aceptación puede liberar la sesión
    return 0;
}

// ----------------------------------------------------------------------------- aceptar conexiones
int acceptMain(void *) {
    std::vector<Session *> sess;
    while (gRun) {
        fd_set rf; FD_ZERO(&rf); FD_SET(gListen, &rf);
        timeval tv; tv.tv_sec = 0; tv.tv_usec = 300000;
        int r = select(gListen + 1, &rf, nullptr, nullptr, &tv);
        for (size_t i = 0; i < sess.size();) {            // liberar las sesiones que ya terminaron
            if (sess[i]->done) { sess[i]->thr.join(); delete sess[i]; sess.erase(sess.begin() + (long)i); --gClients; }
            else ++i;
        }
        if (r <= 0 || !FD_ISSET(gListen, &rf)) continue;
        sockaddr_in a; socklen_t l = sizeof a; memset(&a, 0, sizeof a);
        int c = accept(gListen, (sockaddr *)&a, &l);
        if (c < 0) continue;
        if ((int)sess.size() >= kMaxSessions) {
            static const char m[] = "421 Demasiadas conexiones\r\n";
            send(c, m, sizeof m - 1, kSendFlags);
            close(c);
            continue;
        }
        Session *s = new Session;
        s->fd = c; s->peerIp = ntohl(a.sin_addr.s_addr);
        s->localIp = localIpOf(c);
        if (!gIp && s->localIp) gIp = s->localIp;           // así la pantalla del FTP puede mostrar la IP aunque nn::ac no la diera
        ++gClients;
        if (!s->thr.start(sessionMain, s, kSessionStack, "J2U-FTP-S")) { close(c); delete s; --gClients; continue; }
        sess.push_back(s);
    }
    closeSock(gListen);                                   // parada: se avisa por gRun y se espera a cada sesión
    for (Session *s : sess) { s->thr.join(); delete s; }
    gClients = 0;
    return 0;
}

// ----------------------------------------------------------------------------- IP de la consola
// IP local con la que se saldría hacia la red (conectar un socket UDP no envía nada). 0 si no hay ruta.
uint32_t ipViaUdp() {
    uint32_t ip = 0;
    int u = socket(AF_INET, SOCK_DGRAM, 0);
    if (u >= 0) {
        sockaddr_in a; memset(&a, 0, sizeof a);
        a.sin_family = AF_INET; a.sin_port = htons(53); a.sin_addr.s_addr = htonl(0x08080808u);
        if (connect(u, (sockaddr *)&a, sizeof a) == 0) ip = localIpOf(u);
        close(u);
    }
    return ip;
}

uint32_t detectIp() {
    uint32_t ip = 0;
#ifdef J2U_HAVE_AC
    ACInitialize(); gAcUp = true;
    ACGetAssignedAddress(&ip);
    if (!ip) {                                            // aún no conectada: se usa la conexión configurada en la consola
        ACConfigId id = 0;
        ACGetStartupId(&id);
        ACConnectWithConfigId(id);
        ACGetAssignedAddress(&ip);
    }
#endif
    if (!ip) ip = ipViaUdp();
#ifndef __WIIU__
    if (!ip) ip = 0x7F000001u;                            // PC sin red (solo pruebas)
#endif
    return ip;
}

} // namespace

// ----------------------------------------------------------------------------- API pública
bool ftpStart(const std::string &rootDir, std::string &err, int preferredPort) {
    if (gRun) return true;
    gRoot = rootDir;
    while (gRoot.size() > 1 && gRoot.back() == '/') gRoot.pop_back();
    mkdir(gRoot.c_str(), 0777);
    gIp = detectIp();

    static const int kDefaultPorts[] = {21, 2121, 5000};
    std::vector<int> ports;
    if (preferredPort > 0) ports.push_back(preferredPort);
    else ports.assign(kDefaultPorts, kDefaultPorts + 3);
    int fd = -1, used = 0;
    for (int port : ports) {
        fd = socket(AF_INET, SOCK_STREAM, 0);
        if (fd < 0) { err = "no hay red disponible (socket)"; break; }
        int one = 1;
        setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, (const char *)&one, sizeof one);
        sockaddr_in a; memset(&a, 0, sizeof a);
        a.sin_family = AF_INET; a.sin_port = htons((uint16_t)port); a.sin_addr.s_addr = htonl(INADDR_ANY);
        if (bind(fd, (sockaddr *)&a, sizeof a) == 0 && listen(fd, 4) == 0) { used = port; break; }
        close(fd); fd = -1;
        err = "no se pudo abrir el puerto " + std::to_string(port);
    }
    if (fd < 0) {
#ifdef J2U_HAVE_AC
        if (gAcUp) { ACFinalize(); gAcUp = false; }
#endif
        return false;
    }
    gListen = fd; gPort = used;
    gReceived = 0; gClients = 0;
    gLastMu.lock(); gLast.clear(); gLastMu.unlock();
    gRun = true;
    if (!gAcceptThr.start(acceptMain, nullptr, kSessionStack, "J2U-FTP")) {
        gRun = false; closeSock(gListen); gPort = 0;
        err = "no se pudo crear el hilo del servidor";
        return false;
    }
    err.clear();
    return true;
}

void ftpStop() {
    if (!gRun) return;
    gRun = false;
    gAcceptThr.join();                                    // el hilo de aceptación cierra el puerto y espera a las sesiones
    gPort = 0;
#ifdef J2U_HAVE_AC
    if (gAcUp) { ACFinalize(); gAcUp = false; }
#endif
}

bool ftpRunning() { return gRun; }
int ftpPort() { return gRun ? gPort : 0; }
std::string ftpAddress() {
#ifdef J2U_HAVE_AC
    if (gRun && !gIp && gAcUp) { uint32_t ip = 0; ACGetAssignedAddress(&ip); if (ip) gIp = ip; }   // la red tardó en conectar: se reintenta
#endif
    uint32_t ip = gIp;
    if (!ip) return std::string();
    char b[24];
    snprintf(b, sizeof b, "%u.%u.%u.%u", (ip >> 24) & 255, (ip >> 16) & 255, (ip >> 8) & 255, ip & 255);
    return b;
}
int ftpClients() { return gClients; }
int ftpReceived() { return gReceived; }
int ftpChanges() { return gChanges; }
std::string ftpLastFile() { gLastMu.lock(); std::string s = gLast; gLastMu.unlock(); return s; }
