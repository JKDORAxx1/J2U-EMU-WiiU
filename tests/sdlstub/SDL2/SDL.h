// Stub mínimo de SDL2 solo para comprobar la sintaxis de main.cpp en el PC (no es SDL real).
#pragma once
#include <cstdint>
#include <cstring>
typedef uint64_t Uint64; typedef uint8_t Uint8; typedef uint16_t Uint16; typedef uint32_t Uint32; typedef int32_t Sint32; typedef int16_t Sint16;
#define SDLCALL
struct SDL_Rect { int x, y, w, h; }; struct SDL_Point { int x, y; }; struct SDL_Color { Uint8 r, g, b, a; };
struct SDL_Window; struct SDL_Renderer; struct SDL_Texture; struct SDL_RWops; struct SDL_GameController; struct SDL_Joystick;
struct SDL_Surface { int w, h, pitch; void *pixels; };
typedef Sint32 SDL_JoystickID; typedef Uint32 SDL_AudioDeviceID; typedef Uint16 SDL_AudioFormat;
typedef void (*SDL_AudioCallback)(void *, Uint8 *, int);
struct SDL_AudioSpec { int freq; SDL_AudioFormat format; Uint8 channels, silence; Uint16 samples; Uint32 size; SDL_AudioCallback callback; void *userdata; };
#define AUDIO_S16SYS 0x8010
struct SDL_ControllerDeviceEvent { Uint32 type; Sint32 which; };
struct SDL_ControllerButtonEvent { Uint32 type; SDL_JoystickID which; Uint8 button, state; };
struct SDL_ControllerAxisEvent { Uint32 type; SDL_JoystickID which; Uint8 axis; Sint16 value; };
struct SDL_TouchFingerEvent { Uint32 type; float x, y; };
union SDL_Event { Uint32 type; SDL_ControllerDeviceEvent cdevice; SDL_ControllerButtonEvent cbutton; SDL_ControllerAxisEvent caxis; SDL_TouchFingerEvent tfinger; };
enum { SDL_QUIT = 0x100, SDL_CONTROLLERAXISMOTION = 0x650, SDL_CONTROLLERBUTTONDOWN, SDL_CONTROLLERBUTTONUP, SDL_CONTROLLERDEVICEADDED, SDL_CONTROLLERDEVICEREMOVED,
       SDL_FINGERDOWN = 0x700, SDL_FINGERUP, SDL_FINGERMOTION };
enum { SDL_CONTROLLER_BUTTON_A, SDL_CONTROLLER_BUTTON_B, SDL_CONTROLLER_BUTTON_X, SDL_CONTROLLER_BUTTON_Y, SDL_CONTROLLER_BUTTON_BACK, SDL_CONTROLLER_BUTTON_GUIDE,
       SDL_CONTROLLER_BUTTON_START, SDL_CONTROLLER_BUTTON_LEFTSTICK, SDL_CONTROLLER_BUTTON_RIGHTSTICK, SDL_CONTROLLER_BUTTON_LEFTSHOULDER, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER,
       SDL_CONTROLLER_BUTTON_DPAD_UP, SDL_CONTROLLER_BUTTON_DPAD_DOWN, SDL_CONTROLLER_BUTTON_DPAD_LEFT, SDL_CONTROLLER_BUTTON_DPAD_RIGHT };
enum { SDL_CONTROLLER_AXIS_LEFTX, SDL_CONTROLLER_AXIS_LEFTY, SDL_CONTROLLER_AXIS_RIGHTX, SDL_CONTROLLER_AXIS_RIGHTY, SDL_CONTROLLER_AXIS_TRIGGERLEFT, SDL_CONTROLLER_AXIS_TRIGGERRIGHT };
enum { SDL_INIT_TIMER = 1, SDL_INIT_AUDIO = 0x10, SDL_INIT_VIDEO = 0x20, SDL_INIT_JOYSTICK = 0x200, SDL_INIT_GAMECONTROLLER = 0x2000 };
enum { SDL_BLENDMODE_BLEND = 1 }; enum { SDL_RENDERER_ACCELERATED = 2, SDL_RENDERER_PRESENTVSYNC = 4 };
enum { SDL_TEXTUREACCESS_STREAMING = 1 }; enum { SDL_WINDOW_SHOWN = 4 }; enum { SDL_PIXELFORMAT_ARGB8888 = 1 };
#define SDL_WINDOWPOS_CENTERED 0x2FFF0000
#define SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS "A"
#define SDL_HINT_RENDER_SCALE_QUALITY "B"
#define SDL_zero(x) memset(&(x), 0, sizeof(x))
int SDL_Init(Uint32); int SDL_InitSubSystem(Uint32); void SDL_Quit(); bool SDL_SetHint(const char *, const char *); Uint32 SDL_GetTicks(); int SDL_PollEvent(SDL_Event *); void SDL_PumpEvents();
SDL_Window *SDL_CreateWindow(const char *, int, int, int, int, Uint32); void SDL_DestroyWindow(SDL_Window *);
SDL_Renderer *SDL_CreateRenderer(SDL_Window *, int, Uint32); void SDL_DestroyRenderer(SDL_Renderer *);
int SDL_RenderSetLogicalSize(SDL_Renderer *, int, int); int SDL_SetRenderDrawBlendMode(SDL_Renderer *, int); int SDL_SetRenderDrawColor(SDL_Renderer *, Uint8, Uint8, Uint8, Uint8);
int SDL_RenderClear(SDL_Renderer *); void SDL_RenderPresent(SDL_Renderer *); int SDL_RenderFillRect(SDL_Renderer *, const SDL_Rect *); int SDL_RenderCopy(SDL_Renderer *, SDL_Texture *, const SDL_Rect *, const SDL_Rect *);
enum SDL_RendererFlip { SDL_FLIP_NONE = 0 };
int SDL_RenderCopyEx(SDL_Renderer *, SDL_Texture *, const SDL_Rect *, const SDL_Rect *, double, const SDL_Point *, SDL_RendererFlip);
int SDL_RenderSetClipRect(SDL_Renderer *, const SDL_Rect *);
SDL_Texture *SDL_CreateTexture(SDL_Renderer *, Uint32, int, int, int); SDL_Texture *SDL_CreateTextureFromSurface(SDL_Renderer *, SDL_Surface *); void SDL_DestroyTexture(SDL_Texture *);
int SDL_QueryTexture(SDL_Texture *, Uint32 *, int *, int *, int *); int SDL_UpdateTexture(SDL_Texture *, const SDL_Rect *, const void *, int);
void SDL_FreeSurface(SDL_Surface *); SDL_Surface *SDL_ConvertSurfaceFormat(SDL_Surface *, Uint32, Uint32); SDL_RWops *SDL_RWFromConstMem(const void *, int);
int SDL_NumJoysticks(); int SDL_IsGameController(int); SDL_GameController *SDL_GameControllerOpen(int); void SDL_GameControllerClose(SDL_GameController *);
const char *SDL_GameControllerName(SDL_GameController *); SDL_Joystick *SDL_GameControllerGetJoystick(SDL_GameController *); SDL_JoystickID SDL_JoystickInstanceID(SDL_Joystick *);
SDL_GameController *SDL_GameControllerFromInstanceID(SDL_JoystickID);
SDL_AudioDeviceID SDL_OpenAudioDevice(const char *, int, const SDL_AudioSpec *, SDL_AudioSpec *, int); void SDL_PauseAudioDevice(SDL_AudioDeviceID, int);
void SDL_CloseAudioDevice(SDL_AudioDeviceID); void SDL_LockAudioDevice(SDL_AudioDeviceID); void SDL_UnlockAudioDevice(SDL_AudioDeviceID);
int SDL_SetTextureColorMod(SDL_Texture *, Uint8, Uint8, Uint8); int SDL_SetTextureAlphaMod(SDL_Texture *, Uint8); int SDL_SetTextureBlendMode(SDL_Texture *, int);
Uint64 SDL_GetPerformanceCounter(); Uint64 SDL_GetPerformanceFrequency();
