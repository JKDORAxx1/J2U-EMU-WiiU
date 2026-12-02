# Cambios para que funcione Minecraft J2ME PE 0.6.1

Probado en PC con el runtime real del emulador (`tests/midprun`): arranca, menús, creación de mundo y juego en 3D a ~30 fps, sin errores en el log.
No se ha podido compilar ni probar en una Wii U real.

Archivos nuevos en `jre/src/` (Java, se compilan dentro de `data/cldc.bin`):
- `java/lang/ref/Reference`, `WeakReference`: era el error que impedía arrancar (`NoClassDefFoundError`).
- `java/util/Calendar`, `TimeZone`: la pantalla de elegir mundo muestra la fecha.
- `javax/microedition/lcdui/Screen`, `TextBox`, `TextField`: entrada de texto (nombre del mundo).
- `javax/microedition/m3g/Group`, `Mesh`: el renderizador de chunks usa estas clases.
- `javax/microedition/io/file/FileSystemRegistry`, `FileConnection`: sin sistema de archivos; el juego guarda con RMS.

Archivos modificados:
- `m3g/Node.java`: `getParent()` ahora devuelve el padre real.
- `m3g/Graphics3D.java`: `render(Node, Transform)` ahora recorre `Group`/`Mesh`/`Sprite3D`.
- `data/cldc.bin`: reconstruido con todo lo anterior (`jre/build_jre.sh`).

Para compilar para Wii U, usa tu `build.bat` / `Makefile` como siempre: `data/cldc.bin` va embebido en el ejecutable.

Notas:
- Generar el mundo tarda (la VM va al 100%): en PC unos 60 s; en Wii U será más. Usa resolución baja (240x320).
- Multijugador (Bluetooth/UDP) no existe en el emulador; el juego lo ignora sin fallar.
- Multitáctil Nokia no existe; usa teclado/mando o el mapeo virtual.

## Asphalt Urban GT 3D (añadido después)
- Faltaban `javax.microedition.m3g.Light` y `Loader` (el juego carga sus coches desde `Cars/*.m3g`): implementados (`Loader` lee archivos .m3g, con descompresión).
- `new String(bytes, ..., "ISO8859-1")` fallaba por el nombre de la codificación y dejaba los textos en `null`: ahora se aceptan los alias habituales.
- Resultado en PC: menús, carrera y coches en 3D funcionan. Hay un `NullPointerException` que el propio juego captura al parar sonidos (normal).
