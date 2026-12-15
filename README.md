# J2U Emulator

**English** · [Español](#-español)

J2ME (Java ME) game emulator for the Nintendo Wii U.

## How to add games
1. Copy the `wiiu` folder of the app to the root of your SD card. The app lives in `SD:\wiiu\apps\J2MEWiiU\`.
2. Put your `.jar` games (and their `.jad` files, if any) in `SD:\wiiu\apps\J2MEWiiU\games\`.
3. Open the emulator. If it was already open, press `+` > **Reload library**.

**Using FTP instead of the SD card:**
1. Connect the console and your PC/phone to the same network.
2. In the emulator, press `+` > **FTP server (receive games)...**. The screen shows the console IP, the port and the full address (`ftp://IP:port`).
3. In FileZilla, WinSCP, Windows Explorer or any phone FTP app, connect with any user and password and copy your `.jar`/`.jad` files into the `games` folder.
4. Leave the FTP screen. The library refreshes by itself.

If FTPiiU (the Aroma plugin) is already using port 21, pick another **Port** in the FTP screen (left/right: Automatic, 21, 2121, 5000, 8021, 2221). The console IP is the same for both; only the port must differ. The choice is saved.

The FTP access is open: turn it on only on a network you trust and turn it off when you finish. It also shuts down by itself when you start a game.

## Menu navigation
| Button | Action |
|---|---|
| D-pad / stick | Move |
| `A` | Accept |
| `B` | Back |
| `X` | Play the selected game right away |
| `+` | Open the emulator menu |
| `+` and `-` together (in a game) | Open the in-game menu |

## Library
Shows all your games with icon, name, developer and version.
- Press `A` on a game to open its menu:
  - **Play**: starts the game.
  - **Settings**: opens the game's own settings (see below).
  - **Delete game...**: asks for confirmation (the highlighted option is *Cancel*) and deletes the `.jar`, its `.jad`, the game's settings, its log and its save data. Other games are not touched.
  - **Close**: goes back to the library.

## Emulator menu (`+` in the library)
| Option | What it does |
|---|---|
| Theme | Wii U, Super Nintendo, Wii |
| Show hints | Shows or hides the help texts |
| Navigation sound | Soft "tick" (Switch-like) when moving between games and menu options. To use your own sound, put a WAV named `nav.wav` in `SD:\wiiu\apps\J2MEWiiU\` |
| Reload library | Rescans the `games` folder |
| FTP server (receive games)... | Turns on the FTP server (see above) |
| Emulator version | Shows the version |
| About | Shows the author |
| Save and go back | Saves the emulator settings and returns to the library |
| Quit emulator | Saves and closes the emulator |

## Game settings
Open them from the game menu (**Settings**) or from the in-game menu (**Settings**). Every game keeps its own.

| Option | What it does |
|---|---|
| Game resolution | About 30 presets (128x128 up to 1080x1920) |
| Orientation | Portrait / landscape (swaps width and height) |
| Custom width / Custom height | Any other size |
| Rotate image | 0°, 90°, 180°, 270° |
| Scale mode | Fit, Integer, Stretch, Original |
| Keep aspect ratio | Yes / No |
| Smooth filter | Smooth or sharp pixels |
| Show on | TV and GamePad, TV only (GamePad screen is switched off), GamePad only (TV is switched off). Opening the in-game menu (`+` and `-`) turns both screens back on |
| TV zoom / GamePad zoom | 50% to 200% |
| Show FPS | Shows the emulator FPS and the game's own FPS |
| FPS limit | Automatic, no limit, 15, 20, 30 or 60 |
| Font size / Font smoothing | For the text drawn by the game |
| Touch input (GamePad) | Uses the GamePad screen as the game's pointer |
| Audio volume | 0–100% |
| Notify pause to game | Tells the game when the menu opens (off by default) |
| Button mapping... | See below |
| Virtual mapping... | See below |

If a game has no saved settings, its resolution is guessed from the file name (`..._480x800.jar` → 480x800).

## In-game menu (`+` and `-` together)
The game is frozen while the menu is open.

| Option | What it does |
|---|---|
| Continue | Returns to the game |
| Settings | All the game settings in one place (FPS, audio volume, button/virtual mapping, Show on, zoom, rotation, orientation, resolution...). Every option appears only once. **Save and go back** saves them |
| Close game and return to the menu | Stops the game and goes back to the library |

With **Show on > GamePad only** the TV is switched off **and its sound is muted**: the audio plays only through the GamePad. Opening the in-game menu turns both screens and the TV sound back on.

## Button mapping
Found in **Settings > Button mapping...** (also in the in-game menu). Every controller input can be assigned to a J2ME key: arrows, OK, softkeys, 0–9, `*`, `#` or none.
- Inputs: A, B, X, Y, L, R, ZL, ZR, D-pad, `+`, `-`, the four directions of each stick and the stick clicks.
- Use left/right to change the key. The first row switches between the **Wii U GamePad** profile and the **Pro Controller** profile.
- **Use in all games** makes the current mapping the default for the other games.
- Default keys: D-pad/stick = arrows, `A` = OK, `X` = left softkey, `Y` = right softkey, `B` = 0, `L` = 1, `R` = 3, `ZL` = *, `ZR` = #.

## Virtual mapping (touch games)
Found in **Settings > Virtual mapping...** (also in the in-game menu). For games that only react to the touch screen: the controller touches the screen for you.
- **Enable virtual mapping:** turns the feature on or off.
- **Show on-screen controls:** shows or hides the circles over the image.
- **Template:** quick starting layouts (left stick + A/B/X/Y, D-pad + A/B/X/Y, cursor only). Press `A` to apply.
- **Edit on-screen controls...:** touch a control and drag it, or use the controller: D-pad moves, `L`/`R` pick a control, `ZL`/`ZR` change size, `X` changes the input, `A` adds a button, `Y` adds a joystick, `-` deletes, `B` or `+` saves and exits.
- **Remove all controls:** clears everything.
- Control types: *touch button* (a held button touches the circle's center), *touch joystick* (a stick drags the touch from the center) and *free cursor* (a stick moves a crosshair and `ZR` clicks).

J2ME has only one pointer, so two controls cannot be pressed at the same time.

---

# 🇪🇸 Español

[English](#j2u-emulator) · **Español**

Emulador de juegos J2ME (Java ME) para la Nintendo Wii U.

## Cómo poner los juegos
1. Copia la carpeta `wiiu` de la app a la raíz de tu tarjeta SD. La app queda en `SD:\wiiu\apps\J2MEWiiU\`.
2. Pon tus juegos `.jar` (y sus `.jad`, si los hay) en `SD:\wiiu\apps\J2MEWiiU\games\`.
3. Abre el emulador. Si ya estaba abierto, pulsa `+` > **Recargar biblioteca**.

**Usando FTP en lugar de la SD:**
1. Conecta la consola y tu PC/móvil a la misma red.
2. En el emulador, pulsa `+` > **Servidor FTP (recibir juegos)...**. La pantalla muestra la IP de la consola, el puerto y la dirección completa (`ftp://IP:puerto`).
3. En FileZilla, WinSCP, el Explorador de Windows o cualquier app de FTP del móvil, conéctate con cualquier usuario y clave y copia tus `.jar`/`.jad` en la carpeta `games`.
4. Sal de la pantalla del FTP. La biblioteca se actualiza sola.

Si FTPiiU (el plugin de Aroma) ya usa el puerto 21, elige otro **Puerto** en la pantalla del FTP (izquierda/derecha: Automatico, 21, 2121, 5000, 8021, 2221). La IP de la consola es la misma para ambos; solo el puerto debe ser distinto. La elección se guarda.

El acceso por FTP es libre: enciéndelo solo en una red de confianza y apágalo al terminar. También se apaga solo al iniciar un juego.

## Navegación por los menús
| Botón | Acción |
|---|---|
| Cruceta / stick | Mover |
| `A` | Aceptar |
| `B` | Volver |
| `X` | Jugar directamente el juego seleccionado |
| `+` | Abrir el menú del emulador |
| `+` y `-` a la vez (en un juego) | Abrir el menú en juego |

## Biblioteca
Muestra todos tus juegos con icono, nombre, desarrollador y versión.
- Pulsa `A` sobre un juego para abrir su menú:
  - **Jugar**: inicia el juego.
  - **Ajustes**: abre los ajustes propios del juego (mira más abajo).
  - **Eliminar juego...**: pide confirmación (la opción marcada es *Cancelar*) y borra el `.jar`, su `.jad`, los ajustes del juego, su registro y sus partidas guardadas. No toca a los demás juegos.
  - **Cerrar**: vuelve a la biblioteca.

## Menú del emulador (`+` en la biblioteca)
| Opción | Qué hace |
|---|---|
| Tema | Wii U, Super Nintendo, Wii |
| Mostrar ayudas | Muestra u oculta los textos de ayuda |
| Recargar biblioteca | Vuelve a leer la carpeta `games` |
| Servidor FTP (recibir juegos)... | Enciende el servidor FTP (mira arriba) |
| Versión del emulador | Muestra la versión |
| Acerca de | Muestra el autor |
| Guardar y volver | Guarda los ajustes del emulador y vuelve a la biblioteca |
| Salir del emulador | Guarda y cierra el emulador |

## Ajustes del juego
Se abren desde el menú del juego (**Ajustes**) o desde el menú en juego (**Ajustes**). Cada juego guarda los suyos.

| Opción | Qué hace |
|---|---|
| Resolución del juego | Unos 30 presets (de 128x128 a 1080x1920) |
| Orientación | Vertical / horizontal (intercambia ancho y alto) |
| Ancho personalizado / Alto personalizado | Cualquier otro tamaño |
| Rotar imagen | 0°, 90°, 180°, 270° |
| Modo de escala | Ajustar, Entero, Estirar, Original |
| Mantener proporción | Sí / No |
| Filtro suave | Píxeles suavizados o nítidos |
| Mostrar en | TV y GamePad, solo TV, solo GamePad |
| Zoom en TV / Zoom en GamePad | De 50% a 200% |
| Mostrar FPS | Muestra los FPS del emulador y los del propio juego |
| Ajuste de fps | Automático, sin límite, 15, 20, 30 o 60 |
| Tamaño de fuente / Suavizado de fuente | Para el texto que dibuja el juego |
| Entrada táctil (GamePad) | Usa la pantalla del GamePad como puntero del juego |
| Volumen del audio | 0–100% |
| Avisar pausa al juego | Avisa al juego cuando se abre el menú (desactivado por defecto) |
| Mapeo de botones... | Mira más abajo |
| Mapeo virtual... | Mira más abajo |

Si un juego aún no tiene ajustes guardados, la resolución se deduce del nombre del archivo (`..._480x800.jar` → 480x800).

## Menú en juego (`+` y `-` a la vez)
El juego se congela mientras el menú está abierto.

| Opción | Qué hace |
|---|---|
| Continuar | Vuelve al juego |
| Ajustes | Todos los ajustes del juego en un solo sitio (FPS, volumen, mapeo de botones/virtual, Mostrar en, zoom, rotación, orientación, resolución...). Cada opción aparece una sola vez. **Guardar y volver** los guarda |
| Cerrar juego y volver al menú | Detiene el juego y vuelve a la biblioteca |

Con **Mostrar en > Solo GamePad** la TV se apaga **y su sonido se silencia**: el audio sale solo por el GamePad. Al abrir el menú en juego se encienden de nuevo las dos pantallas y el sonido de la TV.

## Mapeo de botones
Está en **Ajustes > Mapeo de botones...** (también en el menú en juego). Cada entrada del mando se puede asignar a una tecla J2ME: flechas, OK, softkeys, 0–9, `*`, `#` o ninguna.
- Entradas: A, B, X, Y, L, R, ZL, ZR, cruceta, `+`, `-`, las cuatro direcciones de cada stick y los clics de stick.
- Usa izquierda/derecha para cambiar la tecla. La primera fila alterna entre el perfil del **Wii U GamePad** y el del **Mando Pro**.
- **Usar en todos los juegos** deja el mapeo actual como predeterminado para los demás juegos.
- Teclas por defecto: cruceta/stick = flechas, `A` = OK, `X` = softkey izquierda, `Y` = softkey derecha, `B` = 0, `L` = 1, `R` = 3, `ZL` = *, `ZR` = #.

## Mapeo virtual (juegos táctiles)
Está en **Ajustes > Mapeo virtual...** (también en el menú en juego). Para juegos que solo reaccionan a la pantalla táctil: el mando toca la pantalla por ti.
- **Activar mapeo virtual:** enciende o apaga la función.
- **Mostrar controles en pantalla:** muestra u oculta los círculos sobre la imagen.
- **Plantilla:** diseños rápidos de partida (stick izq. + A/B/X/Y, cruceta + A/B/X/Y, solo cursor). Pulsa `A` para aplicarla.
- **Editar controles en pantalla...:** toca un control y arrástralo, o usa el mando: la cruceta mueve, `L`/`R` eligen control, `ZL`/`ZR` cambian el tamaño, `X` cambia la entrada, `A` añade un botón, `Y` añade un joystick, `-` borra, `B` o `+` guardan y salen.
- **Quitar todos los controles:** borra todo.
- Tipos de control: *botón táctil* (un botón mantenido toca el centro del círculo), *joystick táctil* (un stick arrastra el toque desde el centro) y *cursor libre* (un stick mueve una mira y `ZR` hace clic).

J2ME solo tiene un puntero, así que no se pueden pulsar dos controles a la vez.
