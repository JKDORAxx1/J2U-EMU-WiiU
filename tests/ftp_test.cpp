// Arranca el servidor FTP en el PC para probarlo con ftp_test.py.  uso: ftp_test <carpeta> <puerto>
// Órdenes por la entrada estándar: "status" (imprime contadores) y "stop" (para el servidor y sale).
#include "../source/ftp_server.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <string>
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    std::string err;
    if (!ftpStart(argv[1], err, atoi(argv[2]))) { printf("ERROR %s\n", err.c_str()); return 1; }
    printf("READY %d\n", ftpPort()); fflush(stdout);
    std::string line;
    while (std::getline(std::cin, line)) {
        if (line == "status") { printf("STATUS clients=%d received=%d changes=%d last=%s ip=%s\n", ftpClients(), ftpReceived(), ftpChanges(), ftpLastFile().c_str(), ftpAddress().c_str()); fflush(stdout); }
        else if (line == "stop") {
            auto t0 = std::chrono::steady_clock::now();
            ftpStop();
            printf("STOPPED %lld ms running=%d\n", (long long)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count(), (int)ftpRunning()); fflush(stdout);
            return 0;
        }
    }
    ftpStop();
    return 0;
}
