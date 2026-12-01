# J2U Emulator

Emulador de juegos J2ME (Java ME) para la Nintendo Wii U.

**Versión:** 1.3.5 · **Autor:** JK DORA / Luis Rojas

---

## Índice

1. [Cómo poner los juegos](#cómo-poner-los-juegos)
2. [Navegación por los menús](#navegación-por-los-menús)
3. [Biblioteca](#biblioteca)
4. [Menú del emulador](#menú-del-emulador)
5. [Ajustes del juego](#ajustes-del-juego)
6. [Menú en juego](#menú-en-juego)
7. [Mapeo de botones](#mapeo-de-botones)
8. [Mapeo virtual (juegos táctiles)](#mapeo-virtual-juegos-táctiles)
9. [Avisos en pantalla](#avisos-en-pantalla)
10. [Consejos y notas](#consejos-y-notas)

---

## Cómo poner los juegos

### Con la tarjeta SD
1. Copia la carpeta `wiiu` de la app a la raíz de tu tarjeta SD. La app queda en `SD:\wiiu\apps\J2MEWiiU\`.
2. Pon tus juegos `.jar` (y sus `.jad`, si los hay) en `SD:\wiiu\apps\J2MEWiiU\games\`.
3. Abre el emulador. Si ya estaba abierto, pulsa `+` > **Recargar biblioteca**.

### Con FTP (sin sacar la SD)
1. Conecta la consola y tu PC o móvil a la misma red.
2. En el emulador pulsa `+` > **Servidor FTP (recibir juegos)...**. La pantalla muestra la IP de la consola, el puerto y la dirección completa (`ftp://IP:puerto`).
3. En FileZilla, WinSCP, el Explorador de Windows o cualquier app de FTP del móvil, conéctate con cualquier usuario y clave y copia tus `.jar` / `.jad` en la carpeta `games`.
4. Sal de la pantalla del FTP. La biblioteca se actualiza sola.

> **Ojo:** el acceso por FTP es libre (sin contraseña real). Enciéndelo solo en una red de confianza y apágalo al terminar. También se apaga solo al iniciar un juego.

---

## Navegación por los menús

| Botón | Acción |
|---|---|
| Cruceta / stick | Mover |
| `A` | Aceptar |
| `B` | Volver |
| `X` | Jugar directamente el juego seleccionado |
| `Y` | Cambiar la vista de la biblioteca |
| `+` | Abrir el menú del emulador |
| `+` y `-` a la vez (dentro de un juego) | Abrir el menú en juego |

---

## Biblioteca

Muestra todos tus juegos con icono, nombre, desarrollador y versión.

**Vistas** (se cambian con `Y`):
- **Lista:** una fila por juego.
- **Vista pequeña:** iconos pequeños, con todos los juegos en pantalla.

Al pulsar `A` sobre un juego se abre su menú:

| Opción | Qué hace |
|---|---|
| Jugar | Inicia el juego |
| Ajustes | Abre los ajustes propios del juego |
| Eliminar juego... | Pide confirmación (la opción marcada es *Cancelar*) y borra el `.jar`, su `.jad`, los ajustes del juego, su registro y sus partidas guardadas. No toca a los demás juegos |
| Cerrar | Vuelve a la biblioteca |

---

## Menú del emulador

Se abre con `+` desde la biblioteca. Estos ajustes son del emulador en general, no de un juego en concreto.

| Opción | Qué hace |
|---|---|
| Vista de la biblioteca | Cambia entre Lista y Vista pequeña |
| Tema | Wii U, Nintendo Switch, Super Nintendo o Wii |
| Mostrar ayudas | Muestra u oculta los textos de ayuda |
| Sonido al navegar | Un "tick" suave al moverte entre juegos y opciones. Para usar tu propio sonido, pon un WAV llamado `nav.wav` en `SD:\wiiu\apps\J2MEWiiU\` |
| Sonido según la pantalla | Con *Mostrar en* en solo TV o solo GamePad, el sonido sale únicamente por la pantalla elegida |
| Recargar biblioteca | Vuelve a leer la carpeta `games` |
| Servidor FTP (recibir juegos)... | Enciende el servidor FTP (ver arriba) |
| Versión del emulador | Muestra la versión |
| Autor | Muestra el autor |
| Guardar y volver | Guarda los ajustes del emulador y vuelve a la biblioteca |
| Salir del emulador | Guarda y cierra el emulador |

---

## Ajustes del juego

Cada juego guarda los suyos. Se abren desde el menú del juego (**Ajustes**, pulsando `A` sobre un juego) o desde el menú en juego.

> Algunas opciones solo aparecen en los ajustes del **menú en juego**, porque es donde se ven sus efectos al instante. Están marcadas con ⏵ en la tabla.

| Opción | Qué hace |
|---|---|
| Resolución del juego | Unos 30 presets (de 128x128 a 1080x1920) |
| Orientación | Vertical u horizontal (intercambia ancho y alto) |
| Ancho personalizado / Alto personalizado | Cualquier otro tamaño |
| Rotar imagen ⏵ | 0°, 90°, 180° o 270° |
| Modo de escala | Ajustar, Entero, Estirar u Original |
| Mantener proporción | Sí / No |
| Filtro suave | Píxeles suavizados o nítidos |
| Mostrar en ⏵ | TV y GamePad, solo TV (se apaga el GamePad) o solo GamePad (se apaga la TV) |
| Zoom en TV / Zoom en GamePad ⏵ | De 50 % a 200 % |
| Mostrar FPS | Muestra los FPS del emulador y los del propio juego |
| Ajuste de fps | Automático, sin límite, 15, 20, 30 o 60 |
| Tamaño de fuente / Suavizado de fuente | Para el texto que dibuja el juego |
| Entrada táctil (GamePad) | Usa la pantalla del GamePad como puntero del juego |
| Volumen del audio | De 0 a 100 % |
| Avisar pausa al juego | Avisa al juego cuando se abre el menú (desactivado por defecto) |
| Mapeo de botones... | Ver [Mapeo de botones](#mapeo-de-botones) |
| Mapeo virtual... ⏵ | Ver [Mapeo virtual](#mapeo-virtual-juegos-táctiles) |

Si un juego aún no tiene ajustes guardados, la resolución se deduce del nombre del archivo (`..._480x800.jar` → 480x800).

---

## Menú en juego

Se abre con `+` y `-` a la vez mientras juegas. **El juego queda congelado** mientras el menú está abierto.

| Opción | Qué hace |
|---|---|
| Continuar | Vuelve al juego |
| Ajustes | Todos los ajustes del juego en un solo sitio, incluidas las opciones marcadas con ⏵ (rotación, Mostrar en, zoom y mapeo virtual). Con **Guardar y volver** se guardan; el aviso "Ajustes guardados" dura 1 segundo |
| Cerrar juego y volver al menú | Detiene el juego y vuelve a la biblioteca |

Con **Mostrar en > Solo GamePad** la TV se apaga **y su sonido se silencia**: el audio sale solo por el GamePad. Al abrir el menú en juego se encienden de nuevo las dos pantallas y el sonido de la TV.

---

## Mapeo de botones

Está en **Ajustes > Mapeo de botones...** (también en el menú en juego). Cada entrada del mando se puede asignar a una tecla J2ME: flechas, OK, softkeys, 0–9, `*`, `#` o ninguna.

- **Entradas:** A, B, X, Y, L, R, ZL, ZR, cruceta, `+`, `-`, las cuatro direcciones de cada stick y los clics de stick.
- Usa izquierda/derecha para cambiar la tecla. La primera fila alterna entre el perfil del **Wii U GamePad** y el del **Mando Pro**.
- **Usar en todos los juegos** deja el mapeo actual como predeterminado para los demás juegos.

**Teclas por defecto**

| Entrada | Tecla J2ME |
|---|---|
| Cruceta / stick | Flechas |
| `A` | OK |
| `X` | Softkey izquierda |
| `Y` | Softkey derecha |
| `B` | 0 |
| `L` | 1 |
| `R` | 3 |
| `ZL` | `*` |
| `ZR` | `#` |

---

## Mapeo virtual (juegos táctiles)

Se abre desde el **menú en juego > Ajustes > Mapeo virtual...**. Sirve para los juegos que solo reaccionan a la pantalla táctil: el mando toca la pantalla por ti.

| Opción | Qué hace |
|---|---|
| Activar mapeo virtual | Enciende o apaga la función |
| Mostrar controles en pantalla | Muestra u oculta los círculos sobre la imagen |
| Plantilla | Diseños rápidos de partida (stick izq. + A/B/X/Y, cruceta + A/B/X/Y, solo cursor). Pulsa `A` para aplicarla |
| Editar controles en pantalla... | Ver abajo |
| Quitar todos los controles | Borra todo |

**Editar controles:** toca un control y arrástralo, o usa el mando:

| Botón | Acción |
|---|---|
| Cruceta | Mueve el control |
| `L` / `R` | Elegir control |
| `ZL` / `ZR` | Cambiar el tamaño |
| `X` | Cambiar la entrada |
| `A` | Añadir un botón |
| `Y` | Añadir un joystick |
| `-` | Borrar el control |
| `B` o `+` | Guardar y salir |

**Tipos de control**
- **Botón táctil:** un botón mantenido toca el centro del círculo.
- **Joystick táctil:** un stick arrastra el toque desde el centro.
- **Cursor libre:** un stick mueve una mira y `ZR` hace clic.

> J2ME solo tiene un puntero, así que no se pueden pulsar dos controles a la vez.

---

## Avisos en pantalla

El emulador muestra avisos flotantes breves, por ejemplo:
- **Ajustes guardados** al guardar los ajustes (1 segundo si lo haces desde el menú en juego).
- **Juego cerrado** al cerrar un juego y volver a la biblioteca.

---

## Consejos y notas

- Cada juego tiene sus propios ajustes, su registro y sus partidas guardadas.
- Si un juego táctil no responde con el mando, prueba el **Mapeo virtual**; si necesitas otras teclas, usa el **Mapeo de botones**.
- Si la imagen se ve pequeña, grande o mal orientada, cámbialo con **Resolución**, **Orientación**, **Modo de escala** y, dentro del juego, **Zoom** y **Rotar imagen**.
- Para ir más fluido, prueba **Ajuste de fps** y desactiva **Filtro suave**.
- Este emulador no se ha probado con todos los juegos: algunos pueden no funcionar o necesitar ajustes.
