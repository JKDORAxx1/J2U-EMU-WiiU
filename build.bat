@echo off
setlocal EnableExtensions EnableDelayedExpansion
chcp 65001 >nul
title J2U Emulator - Compilador
cd /d "%~dp0"

REM ============================================================================
REM  build.bat  -  Compila J2U Emulator (.wuhb / .rpx)
REM
REM  Uso:
REM     build.bat                      compila y deja todo en la carpeta dist\
REM     build.bat --sd E:              ademas copia dist\wiiu a la SD (E:\)
REM     build.bat --dkp D:\devkitPro   si instalaste devkitPro en otra ruta
REM
REM  - Si devkitPro ya esta instalado, NO se vuelve a descargar.
REM  - Los paquetes (wiiu-dev, SDL2, ...) se comprueban uno por uno:
REM    solo se instalan los que falten.
REM ============================================================================

set "DKP=C:\devkitPro"
set "SDDRIVE="

:parse
if "%~1"=="" goto parsed
if /i "%~1"=="--sd"  ( set "SDDRIVE=%~2" & shift & shift & goto parse )
if /i "%~1"=="--dkp" ( set "DKP=%~2" & shift & shift & goto parse )
shift
goto parse
:parsed

echo.
echo ==============================================================
echo   J2U Emulator - compilacion
echo ==============================================================
echo.

REM ---------- 1) devkitPro ----------
if exist "%DKP%\msys2\usr\bin\bash.exe" goto dkp_ok

echo [..] devkitPro no encontrado en %DKP%. Descargando el instalador...
set "INST=%TEMP%\devkitpro-pacman-installer.exe"
powershell -NoProfile -ExecutionPolicy Bypass -Command "[Net.ServicePointManager]::SecurityProtocol=[Net.SecurityProtocolType]::Tls12; Invoke-WebRequest -UseBasicParsing -Uri 'https://github.com/devkitPro/pacman/releases/latest/download/devkitpro-pacman-installer.exe' -OutFile '%INST%'"
if not exist "%INST%" goto err_download

echo [..] Abriendo el instalador de devkitPro.
echo      Pulsa Siguiente/Install y deja la ruta por defecto (C:\devkitPro).
echo      Cuando termine, esta ventana continuara sola.
start /wait "" "%INST%"

if not exist "%DKP%\msys2\usr\bin\bash.exe" goto err_dkp
:dkp_ok
echo [OK] devkitPro encontrado en %DKP%

REM ---------- 2) paquetes + compilacion (dentro de MSYS2) ----------
REM Si la ruta del proyecto tiene espacios, parentesis, & o ', make/sh no pueden usarla:
REM en ese caso se copia el proyecto a una carpeta segura y se compila alli.
set "SRC=%~dp0"
if "!SRC:~-1!"=="\" set "SRC=!SRC:~0,-1!"
set "WORK=!SRC!"
set "TEST=!SRC!"
set "T2=!TEST: =!"
if not "!T2!"=="!TEST!" goto usesafe
set "T2=!TEST:(=!"
if not "!T2!"=="!TEST!" goto usesafe
set "T2=!TEST:)=!"
if not "!T2!"=="!TEST!" goto usesafe
set "T2=!TEST:&=!"
if not "!T2!"=="!TEST!" goto usesafe
set "T2=!TEST:'=!"
if not "!T2!"=="!TEST!" goto usesafe
goto build_start

:usesafe
set "WORK=%SystemDrive%\j2mewiiu_build"
echo [..] La ruta contiene espacios o parentesis. Se compilara en %WORK%
robocopy "!SRC!" "%WORK%" /MIR /XD build dist .git /XF *.wuhb *.rpx *.elf /NFL /NDL /NJH /NJS /NP >nul
if errorlevel 8 goto err_copy

:build_start
REM Arregla fechas "en el futuro" (por ejemplo al descomprimir un zip): evita avisos de make
powershell -NoProfile -ExecutionPolicy Bypass -Command "Get-ChildItem -LiteralPath '%WORK%' -Recurse -File | Where-Object { $_.FullName -notmatch '\\build\\' } | ForEach-Object { $_.LastWriteTime = Get-Date }" >nul 2>&1

set "SCRIPT=%WORK%\tools\build.sh"
set "SCRIPT=!SCRIPT:\=/!"
set "CHERE_INVOKING=1"
set "MSYSTEM=MSYS"
set "DEVKITPRO=/opt/devkitpro"
set "DEVKITPPC=/opt/devkitpro/devkitPPC"

cd /d "%WORK%"
"%DKP%\msys2\usr\bin\bash.exe" -l "!SCRIPT!"
if errorlevel 1 goto err_build
cd /d "!SRC!"
if /i not "!WORK!"=="!SRC!" copy /y "%WORK%\J2MEWiiU.wuhb" "!SRC!\J2MEWiiU.wuhb" >nul
if /i not "!WORK!"=="!SRC!" if exist "%WORK%\J2MEWiiU.rpx" copy /y "%WORK%\J2MEWiiU.rpx" "!SRC!\J2MEWiiU.rpx" >nul

REM ---------- 3) carpeta de salida ----------
if exist dist rmdir /s /q dist
mkdir "dist\wiiu\apps\J2MEWiiU\games" >nul 2>&1
mkdir "dist\wiiu\apps\J2MEWiiU\config" >nul 2>&1
mkdir "dist\wiiu\apps\J2MEWiiU\saves"  >nul 2>&1
copy /y "J2MEWiiU.wuhb" "dist\wiiu\apps\J2MEWiiU\J2MEWiiU.wuhb" >nul
if exist "J2MEWiiU.rpx" copy /y "J2MEWiiU.rpx" "dist\wiiu\apps\J2MEWiiU\J2MEWiiU.rpx" >nul
if exist "font.ttf" copy /y "font.ttf" "dist\wiiu\apps\J2MEWiiU\font.ttf" >nul
REM meta.xml + icon.png: nombre e icono en el Homebrew Launcher de Tiramisu (el .wuhb ya lleva el suyo para Aroma)
if exist "assets\meta.xml" copy /y "assets\meta.xml" "dist\wiiu\apps\J2MEWiiU\meta.xml" >nul
if exist "assets\icon.png" copy /y "assets\icon.png" "dist\wiiu\apps\J2MEWiiU\icon.png" >nul

if "%SDDRIVE%"=="" goto done
if not exist "%SDDRIVE%\" goto err_sd
echo [..] Copiando a %SDDRIVE%\
xcopy /e /i /y "dist\wiiu" "%SDDRIVE%\wiiu" >nul
echo [OK] Copiado a la SD

:done
echo.
echo ==============================================================
echo   LISTO
echo   Archivo:  dist\wiiu\apps\J2MEWiiU\J2MEWiiU.wuhb
echo.
echo   1. Copia la carpeta dist\wiiu a la raiz de tu SD
echo      ^(o ejecuta: build.bat --sd E:^)
echo   2. Pon tus juegos .jar en  SD:\wiiu\apps\J2MEWiiU\games\
echo   3. Abre J2U Emulator desde Aroma
echo ==============================================================
echo.
pause
exit /b 0

:err_download
echo [ERROR] No se pudo descargar el instalador de devkitPro. Revisa tu conexion o instalalo a mano:
echo         https://devkitpro.org/wiki/Getting_Started
goto fail
:err_dkp
echo [ERROR] devkitPro no quedo instalado en %DKP%. Si lo instalaste en otra ruta usa: build.bat --dkp RUTA
goto fail
:err_build
echo [ERROR] La compilacion fallo. Revisa los mensajes de arriba.
goto fail
:err_copy
echo [ERROR] No se pudo copiar el proyecto a %WORK%.
goto fail
:err_sd
echo [ERROR] La unidad %SDDRIVE% no existe.
goto fail
:fail
echo.
pause
exit /b 1
