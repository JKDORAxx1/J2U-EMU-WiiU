// Salida de audio propia por AX (Wii U) para poder elegir TV o GamePad.
// SDL manda el sonido a las dos pantallas a la vez y no deja elegir; aquí se usan dos voces AX (izquierda y derecha)
// enviadas solo al dispositivo pedido. Fuera de la Wii U las funciones no hacen nada (axOutStart devuelve false).
#pragma once
#include <cstdint>

enum AxDevice { AXOUT_TV = 0, AXOUT_GAMEPAD = 1 };
typedef void (*AxRenderFn)(int16_t *stereoOut, int frames);   // debe rellenar "frames" pares L/R; se llama desde un hilo propio

bool axOutStart(AxDevice dev, int rate, AxRenderFn render);    // false = no se pudo (el llamador deja el audio de SDL como estaba)
void axOutStop();
bool axOutRunning();
