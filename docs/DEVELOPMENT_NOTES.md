# J2U Emulator

Emulador J2ME para Wii U (homebrew, Aroma/`.wuhb`) con máquina virtual Java propia.

## Estado real (léelo antes de compilar)

| Parte | Estado |
|---|---|
| Interfaz: biblioteca con icono + nombre, menús, ajustes por juego, menú en juego (`+` y `-`) | Hecho |
| **Máquina virtual Java** (`source/vm/`): todo el juego de instrucciones JVM, excepciones, hilos, `synchronized`/`wait`/`notify`, GC | **Hecho y verificado en PC** |
| Librería base en Java (`jre/`, incrustada como `data/cldc.bin`): `java.lang`, `java.io`, `java.util` (Vector, Hashtable, Random, Timer...) | Hecho |
| MIDP: `MIDlet`, `Display`, `Canvas`, `GameCanvas`, `Graphics`, `Image` (PNG), `Font`, `Sprite`, `TiledLayer`, `LayerManager`, `Command` | Hecho (ver límites) |
| Guardado de partidas (`RecordStore`/RMS) | Hecho |
| **3D: M3G (JSR-184) modo inmediato** (`javax.microedition.m3g`) + **Nokia UI** (`DirectGraphics`, `DirectUtils`) | **Hecho (probado en PC con Asphalt 3 3D)**: `Graphics3D`, `VertexBuffer/Array`, `TriangleStripArray`, `Appearance`, `Texture2D`, `Image2D`, `CompositingMode`, `PolygonMode`, `Fog`, `Camera`, `Transform`, `Sprite3D`, `Background`. Rasterizador por software nativo en `source/vm/m3g.cpp` (z-buffer, textura con perspectiva correcta, niebla, mezcla ALPHA/ADD/MODULATE) |
| Audio (`javax.microedition.media`) | **Hecho (probado en PC, no en consola)**: WAV (PCM 8/16/24/32 bits, ADPCM, A-law/µ-law), MIDI con sintetizador propio, `Manager.playTone`, `ToneControl`, `VolumeControl`, bucles, `END_OF_MEDIA`. MP3/AMR/OGG: el juego sigue, sin sonido |
| Mapeo de botones (GamePad y Mando Pro por separado) | Hecho (lógica probada en PC) |
| Mapeo táctil virtual flotante (juegos que solo usan la pantalla táctil) | Hecho (lógica y editor probados en PC; el dibujo no se ha visto en una Wii U real) |
| Nokia UI antigua: `FullCanvas`, `DeviceControl` (luces/vibración: se aceptan y no hacen nada) | Hecho (probado en PC con Tower Bloxx NY) |
| `Form`, `List`, `TextBox`, `Item`... (UI de alto nivel), red (`Connector`), `Calendar`, SMS, Bluetooth | **No existen todavía** (un juego que los use lanzará `NoClassDefFoundError`) |
| Compilación para Wii U / ejecución en consola | **No probada** (no tuve devkitPro ni consola) |
| `build.bat` | Escrito, **no probado en Windows** |

### Qué se verificó (en PC, `tests/run_tests.sh`)
- Un programa Java de ~200 líneas (aritmética, flotantes, cadenas, `switch`, arreglos, excepciones, herencia, interfaces,
  `Vector`/`Hashtable`/`Random`, hilos con `wait/notify/interrupt`, GC) produce una salida **idéntica a la de una JVM real**
  (también con el GC forzado cada 1 MB y bajo AddressSanitizer/UBSan).
- Un MIDlet de prueba (`GameCanvas` + `Sprite` + `TiledLayer` + PNG con transparencia + RMS + teclado) se ejecuta con el runtime completo,
  dibuja correctamente y conserva el guardado entre ejecuciones.
- Velocidad en PC (-O2): ~30 M llamadas/s. La CPU de la Wii U es bastante más lenta; no hay medidas reales todavía.

### Límites conocidos / lo que probablemente falle con juegos reales
- **M3G**: no hay modo retenido (`World`, `Group`, `Mesh`, `Loader`, animaciones) ni iluminación (`Light`; `Material` se acepta pero se ignora: se pinta con el color de vértice),
  ni mipmaps ni filtrado bilineal (siempre *nearest*), ni antialiasing. Un juego que use `Loader.load()` o `World` lanzará excepción: dímelo y se añade.
  El rasterizador es por software y la Wii U es lenta: **no se midió el rendimiento en consola**. En PC, Asphalt 3 va con holgura, pero en la Wii U conviene probar con resolución baja (240x320).
- `DirectGraphics.getPixels(...)` no está implementado (lanza `UnsupportedOperationException`).
- Cada juego real usa algún trozo de API que aún no está (UI de alto nivel, `Calendar`, `Connector`...). Se irán viendo al probar juegos;
  el registro de cada partida queda en `SD:\wiiu\apps\J2MEWiiU\cache\<juego>.log` (incluye la excepción y la traza de métodos).
- Audio: el MIDI se sintetiza con ondas simples (sin soundfont), así que suena a "consola retro", no a instrumentos reales. Los formatos
  comprimidos (MP3, AMR, OGG, AAC) no se decodifican: el juego recibe un reproductor que no suena. Si tu juego usa alguno, dímelo y se añade.
- Texto: fuente bitmap propia 6x12 (derivada de DejaVu Sans Mono); no hay fuentes proporcionales ni cursiva.
- `drawArc` y `drawRoundRect` son aproximaciones.
- No se verifica bytecode (los JARs preverificados de J2ME no lo necesitan) y no se controla el acceso entre clases.
- La colisión de `Sprite` a nivel de píxel funciona pero es lenta.
- La Wii U es big-endian (PowerPC): el código evita depender del orden de bytes, pero no se pudo comprobar en esa plataforma.

### Limitación TV vs GamePad
Con SDL2 en Wii U la misma imagen se muestra en TV y GamePad. Por eso "Zoom TV" y "Zoom GamePad"
se guardan por separado, pero hoy se aplica el de TV (o el de GamePad si eliges "Solo GamePad").
Para imágenes distintas por pantalla hay que cambiar a un backend GX2/WHB propio.

## Versión 1.4.7: iconos tras recargar la biblioteca y puerto del FTP

- Iconos: `reloadLibrary` borraba `gIcons` antes de `scanGames`; durante el escaneo `showBusy` redibujaba la lista vieja (con `iconPng` ya liberado) y `iconFor` cacheaba `nullptr` por id, así que los juegos nuevos salían con letra hasta la segunda recarga. Ahora `gIcons` se limpia después del escaneo.
- FTP: nuevo ajuste `ftpPort` (0 = automático 21/2121/5000) editable en `+ > Servidor FTP > Puerto`, para convivir con FTPiiU (Aroma), que ocupa el 21.

## Versión 1.4.6: compatibilidad con 15 juegos más (Gameloft y otros)

Probados en PC con `tests/midprun` (240x320): arrancan y se juega en todos. Lo que no funcionaba y se corrigió (arreglos generales, valen para más juegos):
- **DJ Mix Tour**: `NoClassDefFoundError: javax/microedition/sensor/DataListener`. Nuevo paquete `javax.microedition.sensor` (JSR-256) que informa de
  "sin sensores" (`SensorManager.findSensors` devuelve vacío): el juego sigue con el teclado.
- **Atrapapalabra, Real Football 2006 3D**: faltaba `com.nokia.mid.sound.Sound` (+`SoundListener`). Implementado sobre MMAPI (WAV/MIDI; los tonos de timbre Nokia no suenan).
- **H.A.W.X.**: faltaba `javax.microedition.media.control.VideoControl` (y `GUIControl`, `MIDIControl`); `getControl("VideoControl")` sigue devolviendo null.
- **Atrapapalabra**: `DirectGraphics.getPixels` (int/short/byte) ya no lanza `UnsupportedOperationException`. Además `String.getBytes()` sin argumentos
  usaba UTF-8: con tildes el array era más largo que el texto y el juego se salía de `charAt()`; ahora es ISO-8859-1 (1 byte por carácter, como los móviles).
- **Real Football 2006 3D**: `Loader.load()` ahora admite imágenes PNG/JPEG/GIF sueltas (devuelve un `Image2D`, como pide JSR-184) y se añade `SkinnedMesh`
  (tipo 16 del .m3g: se carga el esqueleto y los pesos, pero se dibuja en reposo, sin deformar). Los mensajes de `Not an M3G file` ahora indican el inicio del fichero.
  **Pendiente**: en el partido parte de las losetas del césped no se dibujan (negro); no son triángulos descartados por culling/profundidad/plano lejano (probado) y
  `Transform` da los valores esperados (`tests/t11`); no se encontró la causa.
- **Esperas activas (Atrapapalabra: el 97 % de la CPU)**: un hilo que da vueltas leyendo variables sin escribir en el heap ni invocar nada durante dos turnos
  seguidos duerme 2 ms (`VM::tick`, `Thread::lastFx`). Con la VM de la Wii U esto devuelve media CPU al juego. No afecta a los hilos que escriben o llaman a métodos.
- Depuración: `J2ME_THROWTRACE=1` ahora también imprime la pila de las excepciones creadas desde Java (`Throwable.trace0`), y los `NoClassDefFoundError`
  incluyen el motivo entre corchetes.
- `tests/g`-style: `tests/midprun` usa `stb_image` para JPEG (solo pruebas).

## Versión 1.4.5: parche específico de Plants vs Zombies 4.6.0 (EA, 320x480 táctil)

Sistema de **parches por juego** (`source/vm/patches.cpp/.h`). Se activa solo si el manifest es exactamente `Plants vs Zombies` / `Electronic Arts Inc.` / `4.6.0`
y, además, solo modifica una clase si encuentra en ella el patrón de bytes exacto (si no, lo omite y lo deja anotado en `cache/<juego>.log` con `[parche]`).
`J2ME_NO_PATCH=1` desactiva todos los parches. Gancho: `VM::classPatcher` (se llama con los bytes de cada clase antes de analizarla).

Dos problemas del juego, ninguno era "falta de potencia" en el sentido habitual:
- **Giro de pantalla en Java (94 % de la CPU)**: `cc.paint()` dibuja el juego en una imagen horizontal y en CADA fotograma la gira 90° con `getRGB` por filas y un bucle
  por píxel (153 600 píxeles = ~3 millones de bytecodes por fotograma). Ese bucle (88 bytes) se sustituye por la operación propia `0xcf` del intérprete
  (`pvzRotate`, con la misma lógica `dst[(e-1-j) + i*e] = src[j*w + i]`, por bloques de 32x32): ~0,25 ms por fotograma en PC. La imagen resultante es idéntica.
  Medido en PC en el jardín: 8,3 s de CPU -> 1,3 s en la misma partida; muestras de bytecode 446 000 -> 24 000.
- **El juego se limita a sí mismo a 6 fps**: `Game.run()` espera 166 ms por tick y toda la lógica (zombis, soles, recargas, animaciones) avanza POR TICK; no usa el reloj.
  Se cambia la constante long 166 de la clase `Game` por el periodo pedido. El tope de fps del menú manda: N fps -> tick de 1000/N ms (6 a 60 fps);
  en Auto o sin límite se usa 43 ms (~23 fps). **La velocidad de juego sube en la misma proporción** (a 23 fps todo va ~4 veces más rápido que el original):
  para la velocidad original poner el tope en 6 fps (el giro nativo sigue ayudando).
- Medido en PC: 24 fps estables en el jardín y con soles/plantas, VM ocupada ~5 %.
- `tests/stb_image.h` (dominio público) solo lo usa `tests/midprun` para decodificar el JPEG del fondo (en la Wii U lo hace SDL_image).

## Versión 1.4.4: más rendimiento general (2D y 480x800)

- **Accesos a campos acelerados (`vm/interp.cpp`)**: la primera vez que se ejecuta un `getstatic`/`putstatic`/`getfield`/`putfield` de 1 palabra
  ya resuelto, se reescribe en el bytecode como 0xcb/0xcc/0xcd/0xce. La variante rápida lee la dirección del static o el slot del campo de
  `Class::qc` sin buscar el `Field`, sin comprobar la inicialización de la clase y sin mirar si es long/double. `getstatic` era el 6-9 % de
  las instrucciones ejecutadas en los juegos de prueba.
- **Métodos triviales sin marco**: getters (`aload_0; getfield; ireturn`), getters static, setters (`aload_0; iload_1; putfield; return`) y
  métodos vacíos se ejecutan dentro del `invoke`, sin `pushFrame` (`Method::trivial`, `classifyTrivial`). No se aplica a `synchronized`.
  `J2ME_NO_QUICK=1` desactiva este punto y el anterior.
- **Despacho repetido** (`NEXT`) también al final de los casos con bloque (`iinc`, `iastore`/`bastore`..., comparaciones, conversiones...).
- **Dibujo de imágenes (`Graphics.blit0`)**: las imágenes inmutables se clasifican una sola vez (banderas `OF_ALPHA_*` en su `int[]`):
  opaca -> `memcpy` por fila; alfa binaria 0/255 (lo normal en los PNG de J2ME) -> una comparación por píxel; alfa parcial -> mezcla.
  Las mutables (siempre opacas en MIDP) se copian sin mezclar. Las 8 transformaciones (espejo/giros de `drawRegion`, muy usadas por
  `Sprite` y `TiledLayer`) recorren el origen con punteros y pasos precalculados, sin `switch` ni comprobaciones de límites por píxel.
  `Display.flush0` usa `memcpy` (lo que se vuelca siempre es una imagen mutable).
- Pruebas nuevas: `tests/t9/B.java` (2000 `drawImage`/`drawRegion` aleatorios con las 8 transformaciones, imágenes opacas, binarias,
  con alfa parcial y mutables: mismo hash que la 1.3.8) y `tests/t10/Q.java` (getters/setters/vacíos, herencia, `<clinit>`, NPE: igual que la JVM real).
- Medido en PC (CPU total, misma partida de Avatar 480x800): 1.3.8 5,6 s -> 1.4.3 3,2 s -> 1.4.4 2,7 s. Prueba de píxeles (`t7`): 263 -> 185 -> ~157 ms.
  `Graphics.blit0` bajó de 0,98 s a 0,58 s en el perfil de Avatar. **No probado en una Wii U.**

## Versión 1.4.3: rendimiento en juegos 480x800 con muchos elementos y efectos

Perfil en PC (Alien Quarantine 480x800, intro con muchas naves): el 83 % del tiempo era el **intérprete** ejecutando el código del juego
(sprites de Gameloft escalados píxel a píxel en Java y su descompresor LZMA); el dibujo nativo solo un 8 %. Los cambios valen para todos los juegos.

- **Intérprete (`vm/interp.cpp`)**: despacho por tabla de saltos de GCC (`kDisp`, etiquetas `L_xx` dentro del `switch`) y despacho repetido
  (`NEXT`) al final de las 85 instrucciones simples. Con 32 bits (Wii U) no se pone a cero la mitad sobrante del slot al apilar un int/float/referencia (`ZHI`).
  `-DJ2ME_NO_GOTO` vuelve al `switch` clásico. Prueba de píxeles tipo Gameloft (`tests/t7/Pix.java`): 263 ms -> ~185 ms en PC. `Test1` sigue idéntico a la JVM real (también con GC cada 1 MB).
- **Núcleo propio para la VM (`j2me_runtime.cpp`)**: en la Wii U el hilo de la VM se fija al núcleo 2 (`OSSetThreadAffinity`); la interfaz y GX2 siguen en el
  núcleo 1. Como ya no comparte núcleo, la pausa forzada de 1 ms pasa de cada 25 ms a cada 100 ms. `J2ME_ANYCORE=1` desactiva el anclaje.
- **`System.gc()` / `Runtime.gc()` son una sugerencia (`VM::gcHint`)**: solo recolectan si se asignó al menos 1 MB (o 1/8 de lo vivo) desde la última vez.
  Alien Quarantine pasó de 207 a 39 recolecciones en 15 s; Revelations de 72 a 16. Menos tirones al disparar / cambiar de escena.
- **Dibujo**: `Graphics.drawRGB` nativo (`rgb0`, sin matriz temporal ni bucle Java por píxel), `copyArea` nativo (`copy0`), `Image.createRGBImage` sin
  alfa con `opaque0`. `GameCanvas.flushGraphics` vuelca su búfer directamente (`Display.flushImage`): una copia de 480x800 menos por fotograma.
  Prueba `tests/t8/G.java`: 300 casos aleatorios de `drawRGB` (clip, offset, scanlength, alfa) y `copyArea` contra una implementación de referencia.
- Medido en PC con `tests/midprun` a 480x800 (VM ocupada en el peor tramo, 1.3.8 -> 1.4.3): Asphalt 6 65 % -> 46 %, Avatar 49 % -> 24 %,
  Alien Quarantine 38 % -> 28 %, Asphalt Nitro 30 % -> 28 %. Los 11 JAR de prueba arrancan igual que antes (mismos errores previos: `ArrayIndexOutOfBounds` en un
  evento de Asphalt Nitro y `InvalidRecordIDException` de Avalanche, que el juego captura). **No probado en una Wii U.**
- Versión 1.4.3 (`kAppVersion`, `assets/meta.xml`). `data/cldc.bin` reconstruido.

## Versión 1.3.8: compatibilidad con los Need for Speed de EA (Carbon, Hot Pursuit, Most Wanted, The Run, Velocity, Shift)

Probados con 6 JAR reales (Carbon N5800, Hot Pursuit Bonus Edition, Pack Shift + Hot Pursuit, Most Wanted, The Run, Velocity N97). Todos llegan a carrera en PC con las
cabeceras SDL de prueba (`tests/midprun`); **no se han probado en una Wii U**.

- **`Display.loop` (jre/src/.../lcdui/Display.java)**: atiende primero el repintado y después `callSerially` (MIDP lo exige). Los juegos de EA se vuelven a encolar a sí mismos con
  `callSerially` y, con el orden anterior, el bucle no volvía a mirar el repintado: Hot Pursuit Bonus Edition se quedaba en blanco para siempre.
- **Rutas de recursos con varias barras iniciales** (`//hotpursuit/charmap`): `natives.cpp` y `midp.cpp` quitan todas, no solo la primera (el Pack no arrancaba).
- **PNG entrelazados (Adam7)**: `vm/png.cpp` reescrito para decodificarlos (antes los rechazaba y, p. ej., Most Wanted reintentaba cargar `cars.png` sin fin). Comparado píxel a
  píxel con Pillow en 497 PNG reales (16 entrelazados).
- **M3G (3D)**: `AnimationController`, `AnimationTrack`, `KeyframeSequence` (STEP, LINEAR, SLERP; SPLINE y SQUAD se aproximan con LINEAR y SLERP), `Object3D.animate/duplicate/
  addAnimationTrack...`, `Node.getTransformTo` y carga de nodos `World` en `Loader`. Sin esto Most Wanted y The Run morían con un `NullPointerException` al cargar los modelos.
  Siguen sin existir `SkinnedMesh` ni `MorphingMesh`. `duplicate()` duplica nodos y comparte componentes (como pide JSR-184).
- **Resolución por defecto** (solo la primera vez, sin ajustes guardados): resolución escrita en el nombre del archivo > tabla `kKnownRes` de `config.cpp` por clase del MIDlet
  (Velocity, `com.ea.nfsmw2.MonkeyApp` -> 640x360 horizontal) > "n97" suelto en el nombre -> 640x360. Velocity solo se maneja con la pantalla táctil (ignora las teclas).
- **Varios MIDlets en un JAR** (el Pack trae Hot Pursuit + Shift): `GameInfo::midlets` lee `MIDlet-1..16`; ajuste por juego `midlet=N` (`GameConfig::midletIndex`) y fila
  "Juego del paquete (MIDlet)" en los ajustes del juego (no en los de en juego; se aplica al reiniciar). La caché de la biblioteca pasa a la versión 3 (se reescanea una vez).
- Herramientas de prueba: `midprun` acepta `TOUCH="x,y@fotograma:1 ..."` y `MIDLET=n`; `tests/compat_test.cpp` (PNG Adam7 y MIDlets) y casos nuevos en `config_test`/`run_tests.sh`.
- Versión 1.3.8 (`kAppVersion`, `assets/meta.xml`). `data/cldc.bin` reconstruido con `jre/build_jre.sh`. `input_test` sigue con los 7 fallos antiguos de la 1.3.5.
- Rendimiento: Carbon deja la VM ocupada al 82-97 % en PC (30 fps); en la consola podría ir justo.

## Versión 1.3.7: idioma Español / English y menú en juego translúcido

- **Idioma**: menú del emulador (`+`) > **Language** (la etiqueta se llama siempre "Language", en cualquier idioma, para encontrarla aunque la interfaz esté en otro).
  Cambia entre *Español* e *English* con izquierda/derecha o `A`; se guarda en `config/global.cfg` (`lang=0|1`) y por defecto es español.
  - Nuevo `source/i18n.h/.cpp`: el texto del código sigue escrito en español y es la clave; `T("Jugar")` devuelve "Play" en inglés. Una frase que no esté en la tabla se muestra
    en español (nunca sale vacía). Para añadir otro idioma: un valor en `enum Lang`, una columna en la tabla y su nombre en `languageName()`.
  - Se traducen menús, ajustes, mapeo de botones y virtual, FTP, avisos, biblioteca, ayudas de la barra inferior y los mensajes de error que salen en pantalla.
    Siguen en español los registros (`cache/*.log`, `boot.log`) y las respuestas del protocolo FTP.
  - Al cambiar de idioma se vuelven a preparar los textos de todos los menús (como al arrancar), para que abrirlos después no cause tirones.
  - El nombre "Español" lleva ñ: si en la consola se viera como un cuadrado, cambiar esa cadena en `languageName()` por "Espanol".
- **Menú en juego translúcido**: el panel del menú en juego (y sus ajustes, mapeo de botones y mapeo virtual abiertos desde él) se dibuja con opacidad 200/255 (~78 %),
  la fila marcada con 225. Los demás menús siguen opacos. Se ajusta con `kInGamePanelAlpha` / `kInGameTileAlpha` en `main.cpp` (más bajo = más transparente).
- Versión 1.3.7 (`kAppVersion`, `assets/meta.xml`). Prueba nueva `tests/i18n_test.cpp`. `tests/run_tests.sh` enlaza `i18n.cpp`.
- **No probado en una Wii U** (compilado y ejecutado en PC con las cabeceras SDL de prueba). `input_test` sigue con los 7 fallos antiguos de la 1.3.5.

## Versión 1.3.6: congelamientos (primer arranque, Guardar ajustes, Jugar) y limpieza de la interfaz

**Quitado**: la *Vista pequeña* (iconos pequeños) y el tema *Nintendo Switch*. La biblioteca solo tiene la lista (se fue también el botón `Y` y la opción
*Vista de la biblioteca*). Los ajustes antiguos se migran: el tema guardado se renumera una vez (`themeV=2` en `global.cfg`) y `libraryView` se ignora.

**Causa más probable de los congelamientos (revisada en el código; sin consola para confirmarla)**: en la Wii U todo acceso a la SD pasa por la misma cola. En el
primer arranque `scanGames` escribía `cache/library.idx` (todos los iconos, cientos de KB) en el hilo de segundo plano y, mientras tanto, la interfaz hacía lecturas
de la SD: `writeIfChanged` leía el archivo de ajustes la primera vez que se guardaba, `loadGameConfig` leía el `.cfg` al pulsar Jugar y `bootLog` abría y cerraba
un archivo por cada línea. Todas esas lecturas esperaban a que terminara la escritura grande y la pantalla parecía colgada.
- `config.cpp`: guardar ya no lee la SD (lo leído en `readKV` se recuerda en `gLastWritten`); el hilo de escritura se crea al arrancar (`startConfigWriter`) con pila de
  256 KB en vez de al primer guardado; si el hilo ya se detuvo se escribe en el acto; `waitWrites` espera 3 s como máximo (antes 10 s).
- `library.cpp`: `scanGames` hace primero una pasada rápida (nombres/tamaños/fechas) para saber cuántos JAR hay que abrir y avisa del avance; `library.idx` se escribe
  de forma síncrona, mientras se ve el aviso de espera, y no en segundo plano.
- `main.cpp`: aviso *Buscando juegos...* antes de leer la SD (antes pantalla negra), *Leyendo juegos nuevos... N / M* con el avance, `SDL_PumpEvents` en los avisos,
  `boot.log` se apaga al entrar al bucle y `startGame` ya no escribe en él, y al salir se guardan los ajustes del juego en marcha antes de vaciar la cola.
- `j2me_runtime.cpp`: (1) el hilo de la VM duerme 1 ms cada ~25 ms de trabajo seguido, para que un juego que nunca duerme no deje sin CPU a la interfaz si comparten
  núcleo; (2) `stop()` espera como máximo ~4 s al hilo de la VM y, si no responde, lo abandona (`stuck()`): antes un `join()` sin límite congelaba la consola al cerrar
  un juego atascado.
- Pruebas nuevas: `tests/config_test.cpp` (primer arranque, migración del tema, guardar sin leer la SD, progreso del escaneo; también limpio con ThreadSanitizer).
  `tests/run_tests.sh` ahora enlaza `axout.cpp` (antes `input_test` no enlazaba). `input_test` sigue con 7 fallos que ya existían en la 1.3.5 (menús en juego antiguos).
- **No probado en una Wii U.** Si algún juego concreto sigue congelándose, el motivo estará en `cache/<juego>.log` (línea `[diag ...]` cada 5 s con el estado de los hilos).

## Versión 1.3.5

- Ajustes de la pantalla principal (botón A sobre un juego): se ocultan "Rotar imagen", "Mostrar en", "Zoom en TV", "Zoom en GamePad" y "Mapeo virtual".
  Siguen disponibles en Ajustes del "Menu en juego" (`addDisplayItems(live)` y `buildSettings(fromInGame)`), donde sí tienen efecto.
- Al cerrar un juego se muestra el aviso "Juego cerrado".
- Guardar ajustes desde el "Menu en juego": el aviso "Ajustes guardados" dura 1 segundo (`toast(texto, ms)`).
- La versión del emulador pasa a 1.3.5 (`kAppVersion` en `main.cpp` y `assets/meta.xml`).

## Versión 1.3.1 (compatibilidad: Minecraft PE 0.6.1 y Asphalt Urban GT 3D)
- **Librería Java (`jre/src`)**: `java.lang.ref.WeakReference/Reference`, `java.util.Calendar/TimeZone`, `lcdui.Screen/TextBox/TextField`,
  `io.file.FileSystemRegistry/FileConnection` (sin raíces: el juego usa RMS), alias de codificación (`ISO8859-1`, `ISO-8859-1`, `Latin1`...) en `String` e `InputStreamReader`.
- **M3G**: `Group`, `Mesh`, `Light` (se guarda, no ilumina), `Object3D.find(id)`, `Graphics3D.render(Node, Transform)` recorre el grafo,
  y **`Loader.load(...)` para archivos `.m3g`** (`Loader.java` + `Inflate.java` para secciones comprimidas). No soporta `World`, animaciones ni `SkinnedMesh`.
- **Depuración**: la variable de entorno `J2ME_THROWTRACE=1` imprime la pila Java cada vez que la VM crea una excepción (útil para ver de dónde sale un `NullPointerException` que el juego captura).
- Probado en PC con `tests/midprun`; no en una Wii U.

## Versión 1.3.0
- Base: la 1.2.8 (ayuda legible de la biblioteca, menú en juego con *Continuar / Ajustes / Cerrar juego*, versión en `kAppVersion` y `assets/meta.xml`).
- **Solo se añadió el audio por pantalla de la 1.2.6** (`source/axout.cpp/.h`): con "Solo TV" o "Solo GamePad" el sonido va solo a ese dispositivo mediante dos voces AX; SDL se pausa mientras tanto. Opción *Sonido segun la pantalla* en el menú del emulador (`audioFollow`).
  Se reemplaza el intento de la 1.2.8 con `AXRegisterDeviceFinalMixCallback`, que no compilaba.
- No se incluyó nada más de la 1.2.6 (vista *Iconos grandes* con fuente negrita cursiva, otro sonido de navegación, cambios de tipografía, "v" junto al título): la biblioteca sigue con *Lista* y *Vista pequeña*.

## Versión 1.2.1: táctil del GamePad
- **Arreglo**: con el mapeo virtual apagado (el valor por defecto) `TouchMapper::tick()` soltaba el toque del dedo en cada fotograma, así que el juego recibía
  "pulsar" y "soltar" casi a la vez: tocar funcionaba, pero arrastrar o mantener pulsado no (y por eso "volvía a funcionar" al activar el mapeo). Ahora, con el
  mapeo apagado, solo se sueltan los toques del propio mapeo. Además, al levantar el dedo el "soltar" se envía siempre (aunque ya no se esté en el juego), para que
  el puntero no se quede pulsado. Pruebas nuevas 15g2–15g4 en `tests/input_test.cpp`.
- Al borrar un juego se espera a las escrituras de ajustes pendientes (`waitConfigWrites`), para contar y borrar bien su `.cfg`.

## Versión 1.2.0: logo y vistas
- **Logo**: `data/logo.bin` (PNG 256x256 embebido en el ejecutable) se ve en la barra superior de la biblioteca y en *Acerca de*.
  El icono de la app (`assets/icon.png`, 128x128) y las pantallas de arranque (`assets/tv.png`, `assets/drc.png`) usan el mismo logo.
  - **Aroma**: el icono va dentro del `.wuhb` (el Makefile ya lo usa).
  - **Tiramisú (Homebrew Launcher)**: `build.bat` copia `assets/meta.xml` y `assets/icon.png` a `dist\wiiu\apps\J2MEWiiU\`, junto al `.rpx`.
- **Biblioteca**: se eliminó la cuadrícula; quedan **Lista** (por defecto) y **Vista pequeña**. Y alterna entre ellas. El ajuste se guarda como `libraryView=` en `config/global.cfg`
  (la clave antigua `viewMode`/`gridColumns` se ignora).

## Versión y autoría
- Menú del emulador (`+`) > **Versión del emulador** muestra la versión (constante `kAppVersion` en `source/main.cpp`).
- **Acerca de** muestra solo el autor (JK DORA/Luis Rojas) y que se hizo en colaboración con Claude AI.

## Novedades: vistas de la biblioteca y menos congelamientos
- **Tres vistas de la biblioteca**: *Cuadrícula* (la de siempre), *Lista* (icono + nombre + desarrollador/versión, una fila por juego) y
  *Vista pequeña* (iconos pequeños; busca el tamaño más grande, entre 76 y 36 px, con el que caben **todos** los juegos en pantalla; el nombre del
  seleccionado sale en una franja inferior). Se cambia con **Y** en la biblioteca o en `+` > *Vista de la biblioteca*; se guarda (`viewMode=` en `config/global.cfg`).
  En lista, izquierda/derecha y L/R avanzan por páginas.
- **Escaneo de la biblioteca**: antes cada recarga leía TODOS los `.jar` completos de la SD solo para sacar nombre e icono (con 60 JAR de 2 MB: 120 MB leídos).
  Ahora solo se lee el índice de cada JAR (`Jar::openLazy`) y además se guarda `cache/library.idx` con nombre/icono/tamaño/fecha: los JAR que no cambian no se abren.
  Los iconos se suben a la GPU al verse por primera vez (máx. 8 por fotograma).
- **Leer ajustes ya no espera a la SD**: `loadGameConfig` esperaba a que terminara la escritura en segundo plano (hasta 10 s). Ahora lee lo último guardado desde memoria.
- **Al pulsar Jugar** sale "Iniciando juego..." al instante y, mientras la VM carga el JAR, un aviso "Cargando juego..." con indicador giratorio (antes: pantalla negra).
  El CLDC embebido ya no se copia en cada arranque.
- **Caché de texto**: al llenarse ya no se destruyen y recrean los 700 textos de golpe (era un fotograma congelado); se descartan los menos usados de 48 en 48.
  Los nombres recortados con "..." se calculan una vez (antes, cientos de mediciones por fotograma).
- **Registro de rendimiento** (`cache/ui_perf.log` y aviso en pantalla) solo con el archivo `SD:\wiiu\apps\J2MEWiiU\debug.txt`: escribir y vaciar un archivo en la SD
  desde el hilo de dibujo era en sí mismo una causa de tirones.
- Sin probar en consola: compilado y verificado en PC (sintaxis de `main.cpp` con cabeceras SDL de prueba; `jar/library/config` ejecutados bajo ASan/UBSan).

## Novedades: eliminar juegos, servidor FTP y menú en juego
- **Eliminar juegos** (biblioteca > `A` sobre el juego > *Eliminar juego...*): pide confirmación (la opción marcada es *Cancelar*) y borra el `.jar`
  (y su `.jad`), `config/<juego>.cfg`, `cache/<juego>.log` y toda la carpeta `saves/<juego>/` (partidas/RMS). Si el `.jar` no se puede borrar, no se toca nada más.
  No afecta a los demás juegos.
- **Servidor FTP** (`+` > *Servidor FTP (recibir juegos)...*): enciende un servidor FTP en la consola y muestra en filas separadas la **IP de la consola**, el **puerto** y la dirección completa (`ftp://IP:puerto`) que debes escribir en el PC/móvil (tienen que estar en la misma red). La IP también aparece en la barra superior de la biblioteca mientras el servidor está encendido. Desde el PC/móvil
  (FileZilla, WinSCP, Explorador de Windows, aplicaciones de FTP de Android/iOS...) conéctate con cualquier usuario/clave y copia los `.jar`/`.jad` a la carpeta `games`.
  - Solo modo **pasivo** (el normal en clientes modernos). Puerto 21 (si está ocupado, 2121 o 5000). El acceso es libre: enciéndelo solo en tu red de confianza y apágalo al terminar.
  - Está encerrado en la carpeta `games` (no se puede salir con `..`). Las subidas se escriben como `.ftppart` y solo pasan a `.jar` al terminar bien.
  - Al salir de la pantalla del FTP la biblioteca se actualiza sola. Al iniciar un juego el servidor se apaga (para no quitar CPU al emulador).
- **Menú en juego sin parpadeos**: antes, abrir el menú enviaba `hideNotify()` y cerrarlo `showNotify()`. Como la VM está congelada con el menú abierto, el juego recibía
  ambos **seguidos** al continuar, lo tomaba como "vuelvo de segundo plano" y recargaba/repintaba texturas (parpadeos y gráficos rotos unos segundos).
  Ahora el menú solo congela la VM. Si algún juego necesitara el aviso, está la opción por juego **Ajustes > Avisar pausa al juego** (por defecto *No*).
- Pruebas nuevas: `tests/run_ftp_test.sh` (cliente FTP real), pruebas 12-14 en `tests/input_test.cpp` y `tests/t6` (MIDlet que cuenta `hideNotify/showNotify`).
  **Ninguna de estas novedades se ha compilado ni probado en una Wii U**; sí en PC (incluido ThreadSanitizer/AddressSanitizer en el FTP).

## Mapeo virtual (juegos táctiles)

Muchos juegos J2ME táctiles ignoran las teclas y solo reaccionan a `pointerPressed/Dragged/Released`. Con el mapeo virtual el
mando **toca la pantalla por ti**. Se configura por juego en *Ajustes -> Mapeo virtual...* (también desde el menú en juego, con
+ y -, así puedes ajustarlo viendo el juego). Dentro del menú está todo, empezando por el interruptor *Activar mapeo virtual* (Sí/No). Todo lo que asignes **deja de enviar su tecla** J2ME; lo demás sigue como siempre.

Hay tres tipos de control, dibujados como círculos flotantes sobre la imagen (en TV y GamePad):

- **Botón táctil**: mientras mantienes un botón del mando hay un toque en el centro del círculo (A, B, X, Y, L, R, ZL, ZR, cruceta, +, -, clic de stick).
- **Joystick táctil**: un stick (izq./der.) o la cruceta arrastra el toque desde el centro del círculo hacia donde lo inclinas
  (primero toca el centro, luego arrastra; al soltar vuelve al centro y suelta). Sirve para los joysticks en pantalla de los juegos.
- **Cursor libre**: un stick mueve una mira por toda la pantalla y un botón (por defecto ZR) hace clic; mantenerlo y mover arrastra.

**Editor en pantalla** (*Editar controles en pantalla...*): toca un control con el dedo y arrástralo; o usa el mando:
cruceta = mover (acelera si mantienes), L / R = elegir control, ZL / ZR = tamaño, X = cambiar entrada,
A = añadir botón, Y = añadir joystick, - = borrar, B o + = guardar y salir.
Las instrucciones salen siempre en un panel oscuro fijo (arriba, o abajo si el control seleccionado está en la mitad superior para no taparlo). Hay plantillas rápidas
(*Stick izq. + A/B/X/Y*, *Cruceta + A/B/X/Y*, *Solo cursor*) como punto de partida: lo normal es colocar cada círculo encima de
donde el juego espera el toque (su joystick en pantalla, sus botones...).

Detalles y límites:
- **J2ME solo tiene un puntero** (no hay multitoque). Si pulsas a la vez dos controles (o un control y un dedo), manda el último; el
  anterior se suelta y no recupera el puntero hasta que lo sueltes y lo vuelvas a pulsar. Un juego que necesite joystick **y** botón
  a la vez con dos dedos no se puede reproducir.
- Las posiciones son fracciones de la imagen del juego, así que sirven con cualquier resolución y giro (90/180/270°) y el stick/cursor
  se mueven como los ves en pantalla.
- Se guarda en `config/<juego>.cfg` (`tmOn`, `tmShow`, `tmAlpha`, `cursorStick`, `cursorClick`, `cursorSpeed`, `tm0..tm23`).
- Lógica en `source/touchmap.h` (sin SDL); las pruebas están en `tests/input_test.cpp` (sección 15).

## Nombre y tema de color
- La aplicación se llama **J2U Emulator**. Los archivos y carpetas (`J2MEWiiU.wuhb`, `SD:\wiiu\apps\J2MEWiiU\`) conservan su nombre
  para no perder tus juegos, partidas ni ajustes al actualizar.
- Diseño simple: fondo plano y barra superior sólida, sin degradados ni transparencias costosas (menos trabajo de dibujo que antes).
- Menú del emulador (+) > **Tema de color**: Wii U (claro, por defecto), Azul oscuro, Verde, Rojo, Violeta, Naranja y Grafito.
  El cambio es inmediato y se guarda con "Guardar y volver" (`theme=` en `config/global.cfg`). Cambiar de tema no cuesta rendimiento:
  solo reasigna 9 colores. Para añadir uno nuevo basta una línea en `kThemes` (`source/main.cpp`).

## Diagnóstico y novedades (Asphalt 6)
- Si un juego aún no tiene ajustes guardados, la resolución se deduce del nombre del JAR (`..._480x800.jar` -> 480x800).
- El `.log` del juego (`SD:\wiiu\apps\J2MEWiiU\cache\<juego>.log`) añade cada ~5 s una línea `[diag ...]` con fps reales del juego,
  ms de VM por actualización, resolución y estado/método actual de cada hilo. Si un juego "no avanza", envía ese archivo.
- Asphalt 6 480x800 dibuja girado 90°: usa "Rotar imagen" (90 o 270). La primera pantalla tras el logo es "¿Activar sonido?" y espera A (FIRE).
- En PC: `tests/build_midprun.sh -O2` y `SLEEPEVERY=1 RW=480 RH=800 J2ME_RES=1 J2ME_DUMP=700 ./midprun cldc.bin juego.jar 1500 500 out/f -5@300:1 -5@315:0`
  (variables opcionales: `J2ME_PROF=n` cuenta nativos; compilando con `-DJ2ME_PROFILE` también muestrea métodos Java).

## VM en su propio hilo (rendimiento)
- La VM Java corre en un hilo aparte (`source/sync.h`: SDL en Wii U, std::thread en PC). Antes solo tenía ~11 ms de cada 16,6 ms
  y los `Thread.sleep` del juego se redondeaban a pasos de 16,6 ms (un juego de 20 ms por fotograma caía a 20 fps).
- El hilo principal solo recoge el último fotograma (intercambio de búferes) y sube la textura únicamente si hay uno nuevo.
- El indicador de FPS muestra `FPS` del emulador y `juego` (fotogramas nuevos por segundo del propio juego).
- Medido en PC con Asphalt 6 (menú, 480x800): 21 fps -> 49 fps. En Wii U falta medirlo.
- **Ajuste de fps = Automático (por defecto, por juego).** El emulador mide cada segundo al juego: si duerme (`Thread.sleep`) casi una vez por
  fotograma se frena solo y no se toca; si dibuja sin freno y llega al tope de 60 fps, se le pone un tope de 30 fps (ningún móvil de
  la época daba más, y los juegos con lógica por fotograma iban demasiado rápido). Se decide tras 2 segundos seguidos y queda en el
  `.log` como `[auto] ...`. Con "Mostrar FPS" se ve `(auto N)`. Es una heurística: si un juego queda mal, fija el límite a mano
  (15/20/30/60 fps o Sin limite) en la opción "Ajuste de fps". La clave guardada es `fpsLimit2` (la antigua `fpsLimit` se ignora).
- El ajuste "Límite de FPS" ahora frena al propio juego (el hilo que vuelca la imagen espera al siguiente instante permitido).
  Antes, un juego sin `Thread.sleep` (p. ej. Asphalt 3) dibujaba cientos de veces por segundo y gastaba toda la CPU.
- El `.log` muestra `VM ocupada N%`: si ronda el 100 % el juego está limitado por CPU; si es bajo, se limita él solo
  (muchos juegos J2ME se frenan a ~20-30 fps con `Thread.sleep`, p. ej. Alien Quarantine ~22 fps).
- `J2ME_NOTHREAD=1` (solo PC) vuelve al modo antiguo de un solo hilo para depurar.

## Estructura
- `source/` interfaz SDL2 (`main.cpp`), ajustes, biblioteca de juegos, lector de JAR
- `source/vm/` máquina virtual (`vm.cpp` cargador/GC/hilos, `interp.cpp` bytecode, `natives.cpp`, `midp.cpp` gráficos/RMS, `png.cpp`)
- `jre/` fuentes Java de la librería base; `jre/build_jre.sh` la recompila a `data/cldc.bin` (necesita JDK 17+). Ya va compilada.
- `tests/` pruebas en PC (`tests/run_tests.sh`): VM, MIDlet, mapeo de botones, decodificador WAV (comparado con ffmpeg), sintetizador MIDI y MIDlet de audio

## Compilar
1. Doble clic en `build.bat` (o `build.bat --sd E:` para copiar a la SD).
   - Si devkitPro no está, descarga el instalador oficial y lo abre.
   - Revisa cada paquete (`wiiu-dev`, `wiiu-sdl2`, `wiiu-sdl2_image`, `wiiu-sdl2_ttf`, zlib, freetype, png, jpeg, bzip2) e instala solo los que falten.
2. Resultado: `dist\wiiu\apps\J2MEWiiU\J2MEWiiU.wuhb`.
3. Copia `dist\wiiu` a la raíz de la SD y pon tus `.jar` en `SD:\wiiu\apps\J2MEWiiU\games\`.

Si el enlazado falla por nombres de librerías, ajusta `LIBS` en el `Makefile`.

## Controles
- Menús (biblioteca, menú de un juego, menú del emulador y menú en juego): cruceta/stick mover, `A` aceptar, `B` volver, `X` jugar directo, `+` menú del emulador.
- Juego: cruceta/stick = flechas, `A` = FIRE, `X` = softkey izq., `Y` = softkey der., `B` = 0, `L` = 1, `R` = 3, `ZL` = *, `ZR` = #.
- **Menú en juego: `+` y `-` a la vez.**
- **Mapeo de botones** (Ajustes -> "Mapeo de botones...", también desde el menú en juego): cada entrada del mando (A, B, X, Y, L, R, ZL, ZR,
  cruceta, `+`, `-`, las 4 direcciones de cada stick y los clics L3/R3) se asigna a una tecla J2ME (flechas, OK, softkeys, 0-9, `*`, `#` o ninguna).
  Izquierda/derecha cambia la tecla. Hay un perfil para el **Wii U GamePad** y otro para el **Mando Pro** (la primera fila los alterna; se edita
  por defecto el mando con el que estás navegando). Se guarda por juego; "Usar en todos los juegos" lo deja como predeterminado para los demás.
  Los menús del emulador siempre usan la navegación fija.
- Volumen del audio: Ajustes o menú en juego (por juego).
- **Rotar imagen** (Ajustes y menú en juego): gira la imagen 0 / 90 / 180 / 270 grados (horario o antihorario con izquierda/derecha). Se ajusta
  solo al tamaño de pantalla y el toque del GamePad sigue coincidiendo con lo que se ve. Los botones no cambian (usa el mapeo para reasignarlos).
- **Resolución y orientación**: Ajustes -> "Resolucion del juego" tiene ~30 presets (128x128 ... 480x800, 480x854, 540x960, 720x1280, 1080x1920...)
  y hay "Ancho/Alto personalizado" para cualquier otro valor. "Orientacion" (Ajustes y menú en juego) alterna Vertical/Horizontal intercambiando
  ancho y alto (480x800 <-> 800x480); los presets respetan la orientación elegida y el cambio se aplica en caliente (el juego recibe `sizeChanged`).
- **A/B en los menús son fijos**: `A` siempre acepta y `B` siempre vuelve (biblioteca, menú de cada juego, menú del emulador y menú en juego). No hay ajuste que lo cambie
  (ver `menuFace` en `source/main.cpp`). Los juegos usan los mismos botones físicos; solo cambia la tecla J2ME asignada (Mapeo de botones).

## Fuente de texto (interfaz)
La interfaz usa la fuente del sistema de la Wii U. Si no se pudiera cargar, pon un `font.ttf` en `SD:\wiiu\apps\J2MEWiiU\`.

## Licencia
La fuente bitmap deriva de DejaVu Sans Mono (licencia Bitstream Vera/DejaVu, permisiva).

## Cambios posteriores a 1.2.2
- **Sonido al navegar**: "tic" corto generado por código (`buildNavSound`), mezclado en `audioCallback` aparte del motor de los juegos.
  Suena al cambiar de juego en la biblioteca y al subir/bajar en los menús. Opción *Sonido al navegar* en el menú del emulador
  (`navSound` en `global.cfg`). Si existe `nav.wav` en la carpeta de la app se usa ese sonido.
- **Mostrar en (TV / GamePad)**: antes solo cambiaba el zoom. Ahora `updateScreenTarget()` apaga la pantalla no elegida con
  `GX2SetTVEnable` / `GX2SetDRCEnable`. Con el menú en juego abierto se encienden las dos. Sin probar en consola real.
- Pendiente: mostrar un mensaje en la pantalla "apagada" (p. ej. "Estás en modo GamePad") exige imágenes distintas por pantalla,
  es decir, un backend GX2/WHB propio (ver "Limitación TV vs GamePad").
- **Temas**: se quitaron los temas de color (azul, verde, rojo, violeta, naranja, grafito). Ahora hay cuatro inspirados en consolas:
  Wii U, Nintendo Switch (oscuro, barra roja y acento cian), Super Nintendo y Wii. Un tema guardado con un índice que ya no existe vuelve al primero.
- Pendiente: el sonido sigue saliendo por TV y GamePad a la vez (SDL no deja elegir el dispositivo); hace falta un backend de audio AX propio.


## Rendimiento (v1.3.2)

Medido con Asphalt Urban GT 3D en PC (la Wii U no se pudo medir):

- En carrera el propio juego se limita a 10 fps (espera hasta 100 ms por fotograma con `Thread.sleep(1)`) y su lógica avanza un paso por
  fotograma. Quitar ese tope aceleraría la partida, no la haría más fluida. En PC el emulador rinde ~300-450 fps a 240x320.
- Reparto de CPU en carrera: intérprete ~46 %, rasterizador 3D ~33 %, `Graphics.blit0` ~13 %.
- `m3g.cpp`: camino rápido (`rasterTriFast`/`spanFast`) para textura potencia de 2 con repetición, MODULATE, color constante, sin niebla ni
  umbral alfa, mezcla REPLACE/ALPHA. Coma fija 16.16 para u/v, gradientes por triángulo, división por 255 exacta sin dividir. ~3-4x más
  rápido por llamada; difiere del camino general en ~0,0004 % de píxeles (cambios de texel por redondeo). El resto de casos sigue
  usando `rasterTri`/`drawSpan` sin cambios.
- `interp.cpp`: el presupuesto de ejecución se comprueba en saltos, invocaciones y retornos, no en cada instrucción (~7 % en bucles).
- Probado y descartado: despacho con `goto` calculado (sin mejora en PC; no medido en PPC).
- `tests/vmrun.cpp`: ejecuta `main()` de una clase en PC (faltaba en el zip; lo usan `tests/t1` y `tests/t3`).


## Mascot Capsule Micro3D v3 (nuevo en v1.3.3)

Paquete `com.mascotcapsule.micro3d.v3` en `jre/src` (Graphics3D, Figure, ActionTable, Texture, Effect3D, Light, FigureLayout, AffineTrans,
Vector3D, Util3D). Formato y matemáticas basados en el proyecto J2ME-Loader (Apache 2.0, Yury Kharchenko), reescritos para esta VM.

- Modelos MBAC v2-v5 (vértices/normales/polígonos en los formatos de bits empaquetados, polígonos con textura y de color, patrones,
  huesos) y animaciones MTRA v2-v5 (tipos de hueso 0-6, patrones dinámicos). Texturas BMP de 8 bits (índice 0 = transparente).
- La geometría (esqueleto, iluminación por vértice, grupos por mezcla/cara/doble cara) se calcula en Java; el rasterizado reutiliza
  `draw0`/`clear0` de `m3g.cpp` (registrados también para `com/mascotcapsule/micro3d/v3/Graphics3D`).
- Soportado: perspectiva (FOV y ancho/alto) y paralela (escala y tamaño), iluminación direccional + ambiente, sombreado toon (plano por
  triángulo), transparencia por clave de color, mezcla half/add (sub se aproxima con half), doble cara, patrones.
- NO soportado todavía: `drawCommandList`, `renderPrimitives` (se ignoran con un aviso), mapa esférico (sphere map) y brillo especular.
- Cada `drawFigure` usa su propio z-buffer (como el original). `renderFigure` dibuja al instante en lugar de esperar a `flush`.
- Sin juegos Mascot reales a mano, se probó con un cubo sintético (`tests/mascot/`: modelo MBAC v4, textura BMP, animación MTRA y un MIDlet
  de prueba). El sentido de las caras delanteras (`CULL_BACK` en Graphics3D.java) está deducido de la implementación de referencia.


## M3G modo retenido y espera activa (v1.3.4)

- `World` ahora extiende `Group` (antes extendía `Node`, por eso `addChild` fallaba) y tiene cámara activa y fondo. `Graphics3D.render(World)`
  limpia con el fondo, coloca la cámara con la transformación acumulada de sus padres y dibuja el grafo (Group/Mesh/Sprite3D; cámaras y luces
  se ignoran al dibujar). Probado con Dino Crisis 3D (usa `javax.microedition.m3g` en modo retenido, no Mascot Capsule).
- Pendiente en M3G retenido: iluminación (nodos `Light`), animación (`KeyframeSequence`/`AnimationController`) y cargar `World` desde `.m3g`.
- `System.currentTimeMillis()`: si se lee el reloj 50 veces seguidas sin que cambie el milisegundo (espera activa para limitar fps), el hilo
  duerme 1 ms. Dino Crisis pasó de 213 millones de llamadas por minuto y la VM al 100 % a ~3 %, con los mismos 10 fps.
