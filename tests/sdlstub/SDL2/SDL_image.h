#pragma once
#include "SDL.h"
enum { IMG_INIT_PNG = 2 }; int IMG_Init(int); void IMG_Quit(); SDL_Surface *IMG_Load_RW(SDL_RWops *, int);
