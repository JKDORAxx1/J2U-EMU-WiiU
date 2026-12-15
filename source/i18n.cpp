// Traducciones de la interfaz. Clave = el texto en español tal como está escrito en el código; valor = inglés.
// Para añadir otro idioma: sumar un valor a enum Lang (i18n.h), una columna aquí y su nombre en languageName().
// Un texto que no esté en la tabla se muestra tal cual (en español), así que olvidar una frase no rompe nada.
#include "i18n.h"
#include <string_view>
#include <unordered_map>

static int gLang = LANG_ES;

struct Entry { const char *es, *en; };

static const Entry kTable[] = {
    // --- palabras sueltas / valores ---
    {"Si", "Yes"}, {"Automatico", "Automatic"}, {"Sin limite", "Unlimited"},
    {"Encendido", "On"}, {"Apagado", "Off"},
    {"Horizontal", "Landscape"}, {"Vertical", "Portrait"},
    {"Ajustar", "Fit"}, {"Entero", "Integer"}, {"Estirar", "Stretch"},
    {"TV y GamePad", "TV and GamePad"}, {"Solo TV", "TV only"}, {"Solo GamePad", "GamePad only"},
    {"0 grados", "0 degrees"}, {"90 grados (der.)", "90 degrees (right)"}, {"180 grados", "180 degrees"}, {"270 grados (izq.)", "270 degrees (left)"},
    {" juego", " game"}, {" juegos", " games"}, {" controles", " controls"},

    // --- biblioteca ---
    {"No hay juegos todavia", "No games yet"},
    {"Copia tus archivos .jar a:", "Copy your .jar files to:"},
    {"y pulsa + > Recargar biblioteca", "then press + > Reload library"},
    {"Opciones", "Options"}, {"Jugar", "Play"}, {"Menu del emulador", "Emulator menu"},
    {"FTP activo  ", "FTP on  "},
    {"Buscando juegos...", "Searching for games..."},
    {"Leyendo juegos nuevos...  ", "Reading new games...  "},
    {"Preparando interfaz...", "Preparing interface..."},
    {"Actualizando biblioteca...", "Updating library..."},
    {"Recargando biblioteca...", "Reloading library..."},
    {"Biblioteca recargada", "Library reloaded"},

    // --- ajustes del juego ---
    {"Ajustes", "Settings"}, {"Juego del paquete (MIDlet)", "Game in the package (MIDlet)"},
    {"Resolucion del juego", "Game resolution"}, {"Orientacion", "Orientation"},
    {"Ancho personalizado", "Custom width"}, {"Alto personalizado", "Custom height"},
    {"Rotar imagen", "Rotate image"}, {"Modo de escala", "Scale mode"},
    {"Mantener proporcion", "Keep aspect ratio"}, {"Filtro suave", "Smooth filter"},
    {"Mostrar en", "Show on"}, {"Zoom en TV", "TV zoom"}, {"Zoom en GamePad", "GamePad zoom"},
    {"Mostrar FPS", "Show FPS"}, {"Ajuste de fps", "FPS limit"},
    {"Tamano de fuente (medio)", "Font size (medium)"}, {"Suavizado de fuente", "Font smoothing"},
    {"Entrada tactil (GamePad)", "Touch input (GamePad)"}, {"Volumen del audio", "Audio volume"},
    {"Avisar pausa al juego", "Notify game on pause"},
    {"Mapeo de botones...", "Button mapping..."}, {"Mapeo virtual...", "Virtual mapping..."},
    {"Restablecer valores", "Reset values"}, {"Ajustes restablecidos", "Settings reset"},
    {"Guardar y volver", "Save and go back"}, {"Ajustes guardados", "Settings saved"},

    // --- mapeo de botones ---
    {"Mapeo de botones", "Button mapping"},
    {"Boton A", "Button A"}, {"Boton B", "Button B"}, {"Boton X", "Button X"}, {"Boton Y", "Button Y"},
    {"Boton L", "Button L"}, {"Boton R", "Button R"}, {"Boton ZL", "Button ZL"}, {"Boton ZR", "Button ZR"},
    {"Cruceta arriba", "D-pad up"}, {"Cruceta abajo", "D-pad down"}, {"Cruceta izquierda", "D-pad left"}, {"Cruceta derecha", "D-pad right"},
    {"Boton + (Start)", "Button + (Start)"}, {"Boton - (Select)", "Button - (Select)"},
    {"Stick izq. arriba", "Left stick up"}, {"Stick izq. abajo", "Left stick down"},
    {"Stick izq. izquierda", "Left stick left"}, {"Stick izq. derecha", "Left stick right"},
    {"Stick der. arriba", "Right stick up"}, {"Stick der. abajo", "Right stick down"},
    {"Stick der. izquierda", "Right stick left"}, {"Stick der. derecha", "Right stick right"},
    {"Click stick izq. (L3)", "Left stick click (L3)"}, {"Click stick der. (R3)", "Right stick click (R3)"},
    {"Mando Pro de Wii U", "Wii U Pro Controller"},
    {"Ninguna", "None"}, {"Arriba", "Up"}, {"Abajo", "Down"}, {"Izquierda", "Left"}, {"Derecha", "Right"},
    {"Softkey izq.", "Left softkey"}, {"Softkey der.", "Right softkey"},
    {"ningun mando detectado", "no controller detected"}, {"Mando Pro", "Pro Controller"}, {"detectado: ", "detected: "},
    {"Mando que se edita", "Controller being edited"},
    {"Restablecer este mando", "Reset this controller"}, {"Mapeo restablecido", "Mapping reset"},
    {"Copiar al otro mando", "Copy to the other controller"}, {"Copiado a: ", "Copied to: "},
    {"Usar en todos los juegos", "Use for all games"}, {"Mapeo guardado como predeterminado", "Mapping saved as default"},
    {"Volver", "Back"},
    {"Mando: ", "Controller: "}, {"  (perfil GamePad)", "  (GamePad profile)"}, {"  (perfil Mando Pro)", "  (Pro Controller profile)"},

    // --- mapeo virtual ---
    {"Mapeo virtual", "Virtual mapping"},
    {"Para juegos tactiles: el mando toca la pantalla del juego", "For touch games: the controller taps the game screen"},
    {"Activar mapeo virtual", "Enable virtual mapping"}, {"Mostrar controles en pantalla", "Show on-screen controls"},
    {"Opacidad", "Opacity"}, {"Editar controles en pantalla...", "Edit on-screen controls..."},
    {"Plantilla (A = aplicar)", "Template (A = apply)"}, {"Plantilla aplicada: ", "Template applied: "},
    {"Cursor libre con stick", "Free cursor with stick"}, {"Boton de clic del cursor", "Cursor click button"},
    {"Velocidad del cursor", "Cursor speed"}, {"Quitar todos los controles", "Remove all controls"},
    {"Controles eliminados", "Controls removed"}, {"Maximo de controles alcanzado", "Maximum number of controls reached"},
    {"Stick izq.", "Left stick"}, {"Stick der.", "Right stick"}, {"Cruceta", "D-pad"},
    {"Stick izq. + A/B/X/Y", "Left stick + A/B/X/Y"}, {"Cruceta + A/B/X/Y", "D-pad + A/B/X/Y"}, {"Solo cursor (stick der.)", "Cursor only (right stick)"},
    {"Arr", "Up"}, {"Aba", "Dn"}, {"Izq", "Lt"}, {"Der", "Rt"},
    {"Vista previa (no hay juego en marcha)", "Preview (no game running)"},
    {"MAPEO VIRTUAL  -  ", "VIRTUAL MAPPING  -  "},
    {"Control ", "Control "}, {" de ", " of "}, {"joystick (", "joystick ("}, {"boton ", "button "}, {"   tamano ", "   size "},
    {"toca un control o elige uno con L / R", "tap a control or choose one with L / R"},
    {"no hay controles: pulsa A (boton) o Y (joystick) para crear uno", "no controls: press A (button) or Y (joystick) to create one"},
    {"Cruceta / dedo", "D-pad / finger"}, {"mover", "move"}, {"tamano", "size"}, {"anadir boton", "add button"},
    {"borrar control", "delete control"}, {"elegir control", "choose control"}, {"cambiar entrada", "change input"},
    {"anadir joystick", "add joystick"}, {"guardar y salir", "save and exit"},

    // --- menu del juego (popup) y borrado ---
    {"Eliminar juego...", "Delete game..."}, {"Cerrar", "Close"},
    {"Eliminando juego...", "Deleting game..."}, {"Eliminado: ", "Deleted: "},
    {"Juego eliminado, pero: ", "Game deleted, but: "}, {"No se pudo eliminar: ", "Could not delete: "},
    {"Eliminar juego?", "Delete game?"},
    {": se borran el juego, sus partidas, ajustes y log", ": the game, its saves, settings and log will be deleted"},
    {"Cancelar", "Cancel"}, {"Si, eliminar todo", "Yes, delete everything"},
    {"identificador de juego no valido", "invalid game identifier"}, {"no se pudo borrar el .jar", "could not delete the .jar"},
    {"no se pudieron borrar todas las partidas guardadas", "could not delete all saved games"},
    {"no se pudieron borrar los ajustes", "could not delete the settings"}, {"no se pudo borrar el registro", "could not delete the log"},

    // --- FTP ---
    {"Servidor FTP", "FTP server"}, {"Servidor FTP (recibir juegos)...", "FTP server (receive games)..."},
    {"Misma red wifi: abre esa direccion en el PC/movil y copia los .jar", "Same Wi-Fi network: open that address on your PC/phone and copy the .jar files"},
    {"Servidor", "Server"}, {"IP de la consola", "Console IP"}, {"Puerto", "Port"},
    {"no disponible (ver Ajustes de Internet)", "not available (see Internet settings)"},
    {"Escribe en el PC o movil", "Type this on your PC or phone"},
    {"Usuario y clave", "User and password"}, {"cualquiera (acceso libre)", "anything (open access)"},
    {"Conexiones", "Connections"}, {"Archivos recibidos", "Files received"}, {"Ultimo archivo", "Last file"},
    {"Deteniendo servidor FTP...", "Stopping FTP server..."}, {"Servidor FTP apagado", "FTP server off"},
    {"Iniciando servidor FTP...", "Starting FTP server..."}, {"Servidor FTP encendido", "FTP server on"},
    {"No se pudo iniciar el FTP: ", "Could not start FTP: "},
    {"Servidor FTP apagado para jugar", "FTP server turned off to play"},
    {"puerto ", "port "}, {" (IP: Ajustes de Internet)", " (IP: see Internet settings)"},
    {"no hay red disponible (socket)", "no network available (socket)"},
    {"no se pudo abrir el puerto ", "could not open port "},
    {"no se pudo crear el hilo del servidor", "could not create the server thread"},

    // --- menu del emulador / acerca de ---
    {"Tema", "Theme"}, {"Mostrar ayudas", "Show hints"}, {"Sonido al navegar", "Navigation sound"},
    {"Sonido segun la pantalla", "Sound follows screen"}, {"Recargar biblioteca", "Reload library"},
    {"Version del emulador", "Emulator version"}, {"Acerca de", "About"}, {"Salir del emulador", "Exit emulator"},
    {"Autor", "Author"}, {"Hecho en colaboracion con", "Made in collaboration with"},

    // --- menu en juego ---
    {"Menu en juego", "In-game menu"}, {"Continuar", "Continue"}, {"Cerrar juego y volver al menu", "Close game and return to menu"},

    // --- arranque y ejecucion ---
    {"Iniciando juego...", "Starting game..."}, {"Cargando juego...", "Loading game..."},
    {"Juego cerrado", "Game closed"}, {"El juego no respondio al cerrarse", "The game did not respond when closing"},
    {"No se pudo iniciar: ", "Could not start: "}, {"El juego termino: ", "The game ended: "},
    {"Modo prueba: falta el interprete de bytecode J2ME (el juego aun no se ejecuta). ", "Test mode: the J2ME bytecode interpreter is missing (the game is not running yet). "},
    {" FPS  |  juego ", " FPS  |  game "}, {"  (auto ", "  (auto "},
    {"No se pudo separar el sonido: suena por TV y GamePad", "Could not separate the sound: it plays on TV and GamePad"},
    {"Mostrando solo en la TV (GamePad apagado). Con + y - vuelve a encenderse", "Showing on the TV only (GamePad off). Press + and - to turn it back on"},
    {"Mostrando solo en el GamePad (TV apagada). Con + y - vuelve a encenderse", "Showing on the GamePad only (TV off). Press + and - to turn it back on"},
    // mensajes de estado de la VM / del JAR (j2me_runtime.cpp, runtime.cpp)
    {"librería CLDC dañada", "CLDC library damaged"}, {"no se pudo abrir el JAR", "could not open the JAR"},
    {"No se pudo abrir el JAR", "Could not open the JAR"}, {"cancelado", "cancelled"},
    {"el JAR no declara MIDlet-1", "the JAR does not declare MIDlet-1"},
    {"JAR cargado; falta el intérprete de bytecode", "JAR loaded; the bytecode interpreter is missing"},
    {"ejecutando ", "running "},
};

static const std::unordered_map<std::string_view, const char *> &enTable() {
    static const std::unordered_map<std::string_view, const char *> m = [] {
        std::unordered_map<std::string_view, const char *> t;
        for (const Entry &e : kTable) t.emplace(e.es, e.en);
        return t;
    }();
    return m;
}

void setLanguage(int lang) { gLang = (lang == LANG_EN) ? LANG_EN : LANG_ES; }
int language() { return gLang; }

std::string T(const char *es) {
    if (!es) return std::string();
    if (gLang == LANG_ES) return es;
    const auto &t = enTable();
    auto it = t.find(es);
    return it == t.end() ? std::string(es) : std::string(it->second);
}

const char *languageName(int lang) {
    switch (lang) {
        case LANG_EN: return "English";
        default: return "Español";
    }
}
