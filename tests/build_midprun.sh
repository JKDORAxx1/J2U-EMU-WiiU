#!/bin/bash
# $1 = flags extra (p.ej. -O1 -g o -fsanitize=address,undefined)
g++ -std=c++17 "$@" -Wall -Wextra -o midprun midprun.cpp ../source/audio.cpp ../source/vm/media.cpp ../source/runtime.cpp ../source/j2me_runtime.cpp ../source/config.cpp ../source/library.cpp ../source/jar.cpp ../source/vm/vm.cpp ../source/vm/interp.cpp ../source/vm/natives.cpp ../source/vm/midp.cpp ../source/vm/m3g.cpp ../source/vm/png.cpp ../source/vm/classfile.cpp ../source/vm/patches.cpp -lz
