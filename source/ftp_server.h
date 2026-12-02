// Servidor FTP mínimo para recibir juegos (.jar/.jad) desde otro dispositivo (PC, móvil...) en la carpeta games.
//
//  - Solo modo pasivo (PASV/EPSV), que es el que usan FileZilla, WinSCP, el Explorador de Windows, Android/iOS, curl, lftp...
//  - Acceso anónimo: cualquier usuario/contraseña vale. Por eso el servidor SOLO existe mientras el usuario lo enciende y
//    está "enjaulado" en la carpeta indicada (no se puede salir de ella con "..", rutas absolutas, etc.).
//  - Las subidas se escriben en "<nombre>.ftppart" y solo se renombran al nombre final cuando terminan bien: la biblioteca
//    nunca ve un .jar a medias.
//  - Un hilo acepta conexiones y cada sesión (máx. 4) tiene su propio hilo; todos revisan la bandera de parada cada <1 s.
#pragma once
#include <string>

// Arranca el servidor sobre `rootDir`. `preferredPort` > 0 fuerza ese puerto; 0 = prueba 21, 2121 y 5000.
// Devuelve false y rellena `err` si no se pudo (sin red, puerto ocupado...).
bool ftpStart(const std::string &rootDir, std::string &err, int preferredPort = 0);
void ftpStop();                 // para el servidor y espera a que terminen todos los hilos (puede tardar ~0,5 s)

bool ftpRunning();
int ftpPort();                  // puerto en el que escucha (0 si está apagado)
std::string ftpAddress();       // IPv4 de la consola ("192.168.1.50") o "" si no se pudo averiguar
int ftpClients();               // sesiones abiertas ahora mismo
int ftpReceived();              // archivos recibidos desde que se encendió
int ftpChanges();               // contador que solo sube (subidas, borrados, renombrados, carpetas): sirve para saber si hay que recargar la biblioteca
std::string ftpLastFile();      // nombre del último archivo recibido ("" si ninguno)
