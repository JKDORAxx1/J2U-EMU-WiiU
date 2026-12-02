#!/bin/bash
# Se ejecuta dentro del MSYS2 de devkitPro (lo lanza build.bat). También sirve en Linux/macOS con dkp-pacman.
set -e
cd "$(dirname "$0")/.."

export DEVKITPRO="${DEVKITPRO:-/opt/devkitpro}"
export DEVKITPPC="${DEVKITPPC:-$DEVKITPRO/devkitPPC}"
export PATH="$DEVKITPRO/tools/bin:$DEVKITPPC/bin:$PATH"

PM=pacman
command -v dkp-pacman >/dev/null 2>&1 && PM=dkp-pacman

# --- 1) Paquetes necesarios: solo se instalan los que faltan ---------------------------------
GROUPS_NEEDED=(wiiu-dev)
PKGS_NEEDED=(wiiu-sdl2 wiiu-sdl2_image wiiu-sdl2_ttf ppc-zlib ppc-freetype ppc-libpng ppc-libjpeg-turbo ppc-bzip2 ppc-harfbuzz ppc-libwebp ppc-brotli)

MISSING=()
for g in "${GROUPS_NEEDED[@]}"; do
    if [ -n "$($PM -Qg "$g" 2>/dev/null)" ]; then echo "[OK] grupo $g ya instalado"; else MISSING+=("$g"); fi
done
for p in "${PKGS_NEEDED[@]}"; do
    if $PM -Qq "$p" >/dev/null 2>&1; then echo "[OK] $p ya instalado"; else MISSING+=("$p"); fi
done

if [ ${#MISSING[@]} -gt 0 ]; then
    echo "[..] Instalando: ${MISSING[*]}"
    $PM -Sy --noconfirm >/dev/null 2>&1 || true
    $PM -S --needed --noconfirm "${MISSING[@]}"
else
    echo "[OK] Todas las dependencias ya estaban instaladas"
fi

if ! command -v make >/dev/null 2>&1; then
    echo "[..] Instalando make"
    pacman -S --needed --noconfirm make
fi

# --- 1b) Librería Java base (data/cldc.bin): debe existir antes de compilar ------------------
if [ ! -f data/cldc.bin ]; then
    echo "[..] Falta data/cldc.bin, intentando generarlo con Java (jre/build_jre.sh)"
    if command -v java >/dev/null 2>&1 && command -v python3 >/dev/null 2>&1; then
        bash jre/build_jre.sh || true
    fi
    if [ ! -f data/cldc.bin ]; then
        echo "[ERROR] No existe data/cldc.bin. Descomprime el proyecto completo (debe incluir la carpeta data)."
        exit 1
    fi
fi

# --- 2) Compilar ------------------------------------------------------------------------------
echo "[..] Compilando J2ME Wii U"
rm -f J2MEWiiU.wuhb   # fuerza regenerar el .wuhb con el nombre y el icono actuales
make -j"$(nproc 2>/dev/null || echo 2)"

[ -f J2MEWiiU.wuhb ] || { echo "[ERROR] No se generó J2MEWiiU.wuhb"; exit 1; }
echo "[OK] Compilación terminada"
