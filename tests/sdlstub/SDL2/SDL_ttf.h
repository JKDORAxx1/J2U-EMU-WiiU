#pragma once
#include "SDL.h"
struct TTF_Font; int TTF_Init(); void TTF_Quit(); TTF_Font *TTF_OpenFont(const char *, int); TTF_Font *TTF_OpenFontRW(SDL_RWops *, int, int); void TTF_CloseFont(TTF_Font *);
SDL_Surface *TTF_RenderUTF8_Blended(TTF_Font *, const char *, SDL_Color); int TTF_SizeUTF8(TTF_Font *, const char *, int *, int *);
enum { TTF_HINTING_NONE = 3 }; void TTF_SetFontHinting(TTF_Font *, int); void TTF_SetFontKerning(TTF_Font *, int);
