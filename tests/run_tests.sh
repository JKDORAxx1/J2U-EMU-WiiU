#!/bin/bash
# Pruebas de la VM en el PC (necesita g++, zlib, python3 y un JDK 17+).
#  1) Test1: programa Java amplio; su salida debe ser IDÉNTICA a la de la JVM real.
#  2) Bench: velocidad y estrés del GC.
#  3) Game: MIDlet real (GameCanvas, Sprite, PNG, RMS) con el runtime completo.
#  4) Audio: decodificador WAV contra ffmpeg, sintetizador MIDI, tonos y MIDlet de audio (si hay ffmpeg y numpy).
#  5) Entrada: mapeo de botones (main.cpp con SDL de mentira).
set -e
cd "$(dirname "$0")"
JAVAC="javac"; command -v javac >/dev/null 2>&1 || JAVAC="java -m jdk.compiler/com.sun.tools.javac.Main"
JOPTS="-source 8 -target 8 -XDstringConcat=inline -Xlint:-options -nowarn"
mkjar() { python3 - "$1" "$2" <<'PY'
import zipfile, os, sys
z = zipfile.ZipFile(sys.argv[1], 'w', zipfile.ZIP_DEFLATED)
for r, _, fs in os.walk(sys.argv[2]):
    for f in fs:
        p = os.path.join(r, f); z.write(p, os.path.relpath(p, sys.argv[2]))
z.close()
PY
}
echo "== librería Java"; (cd ../jre && ./build_jre.sh)
SRC="../source/audio.cpp ../source/vm/media.cpp ../source/vm/vm.cpp ../source/vm/interp.cpp ../source/vm/natives.cpp ../source/vm/midp.cpp ../source/vm/m3g.cpp ../source/vm/classfile.cpp ../source/vm/patches.cpp ../source/jar.cpp"
g++ -std=c++17 -O1 -g -Wall -Wextra -o vmrun vmrun.cpp $SRC -lz

echo "== Test1 (comparación con la JVM real)"
rm -rf t1/cls && mkdir t1/cls && $JAVAC $JOPTS -d t1/cls t1/Test1.java 2>&1 | grep -v "^Note" || true
mkjar t1/t1.jar t1/cls
java -cp t1/cls Test1 > t1/expected.txt
./vmrun ../data/cldc.bin t1/t1.jar Test1 > t1/actual.txt
if diff <(grep -v "null true" t1/expected.txt) <(grep -v "J2ME Wii U true" t1/actual.txt); then echo "OK: salida idéntica a la JVM real"; else echo "FALLO"; exit 1; fi
echo "== Test1 con GC cada 1 MB"
GC_MB=1 ./vmrun ../data/cldc.bin t1/t1.jar Test1 | diff <(grep -v "null true" t1/expected.txt) <(grep -v "J2ME Wii U true" -) && echo "OK"

echo "== Bench"
rm -rf t3/cls && mkdir t3/cls && $JAVAC $JOPTS -d t3/cls t3/Bench.java 2>&1 | grep -v "^Note" || true
mkjar t3/b.jar t3/cls
g++ -std=c++17 -O2 -o vmrun_o2 vmrun.cpp $SRC -lz
./vmrun_o2 ../data/cldc.bin t3/b.jar Bench

echo "== MIDlet (runtime completo)"
rm -rf t4/cls && mkdir t4/cls && $JAVAC $JOPTS -cp ../jre/classes -d t4/cls t4/src/Game.java 2>&1 | grep -v "^Note" || true
python3 - <<'PY'
import zipfile, os
z = zipfile.ZipFile('t4/game.jar', 'w', zipfile.ZIP_DEFLATED)
z.write('t4/MANIFEST.MF', 'META-INF/MANIFEST.MF'); z.write('t4/res/icon.png', 'icon.png')
for r, _, fs in os.walk('t4/cls'):
    for f in fs:
        p = os.path.join(r, f); z.write(p, os.path.relpath(p, 't4/cls'))
z.close()
PY
./build_midprun.sh -O1 -g
rm -rf J2MEWiiU_data out && mkdir out
./midprun ../data/cldc.bin t4/game.jar 400 100 out/f -1@150:1 -1@250:0
cat J2MEWiiU_data/cache/game.log
echo "Fotogramas PPM en tests/out/"

echo "== Entrada: mapeo de botones"
g++ -std=gnu++17 -O0 -g -Wall -Wextra -Wno-unused-function -Isdlstub -I../source -I../source/vm -o input_test input_test.cpp ../source/config.cpp ../source/library.cpp ../source/jar.cpp ../source/audio.cpp ../source/ftp_server.cpp ../source/axout.cpp ../source/i18n.cpp -lz -lpthread
J2U_TEST_JAR=t4/game.jar ./input_test | tail -3

echo "== Menú en juego: pausar/reanudar no debe mandar hideNotify/showNotify al juego"
rm -rf t6/cls && mkdir t6/cls && $JAVAC $JOPTS -cp ../jre/classes -d t6/cls t6/src/Notif.java 2>&1 | grep -v "^Note" || true
python3 - <<'PY'
import zipfile, os
z = zipfile.ZipFile('t6/notif.jar', 'w', zipfile.ZIP_DEFLATED)
z.write('t6/MANIFEST.MF', 'META-INF/MANIFEST.MF'); z.write('t6/res/icon.png', 'icon.png')
for r, _, fs in os.walk('t6/cls'):
    for f in fs:
        p = os.path.join(r, f); z.write(p, os.path.relpath(p, 't6/cls'))
z.close()
PY
rm -rf J2MEWiiU_data && SLEEPEVERY=1 PAUSE_AT=60 RESUME_AT=120 ./midprun ../data/cldc.bin t6/notif.jar 200 1000 out/n 2>/dev/null
if [ "$(grep -c hideNotify J2MEWiiU_data/cache/notif.log)" = "0" ] && [ "$(grep -c showNotify J2MEWiiU_data/cache/notif.log)" = "1" ]; then echo "OK: el menu en juego no avisa al juego"; else echo "FALLO"; cat J2MEWiiU_data/cache/notif.log; exit 1; fi
rm -rf J2MEWiiU_data && NOTIFY_PAUSE=1 SLEEPEVERY=1 PAUSE_AT=60 RESUME_AT=120 ./midprun ../data/cldc.bin t6/notif.jar 200 1000 out/n 2>/dev/null
grep -q hideNotify J2MEWiiU_data/cache/notif.log && echo "OK: con 'Avisar pausa al juego' si se avisa" || { echo FALLO; exit 1; }

echo "== Servidor FTP (cliente real)"
./run_ftp_test.sh | tail -2

echo "== Audio"
g++ -std=c++17 -O2 -Wall -Wextra -o audiotest audiotest.cpp ../source/audio.cpp
if command -v ffmpeg >/dev/null 2>&1 && python3 -c "import numpy" 2>/dev/null; then
  python3 audio_test_wav.py | tail -15
  python3 audio_test_midi.py > /tmp/midi_res.txt || true
  echo "MIDI y tonos: $(grep -c '^OK' /tmp/midi_res.txt) pruebas correctas"
  grep -v '^OK' /tmp/midi_res.txt || true
  rm -rf t5/cls && mkdir t5/cls && $JAVAC $JOPTS -cp ../jre/classes -d t5/cls t5/src/Snd.java 2>&1 | grep -v "^Note" || true
  python3 - <<'PY'
import zipfile, os
z = zipfile.ZipFile('t5/snd.jar', 'w', zipfile.ZIP_DEFLATED)
z.write('t5/MANIFEST.MF', 'META-INF/MANIFEST.MF'); z.write('t5/res/beep.wav', 'beep.wav'); z.write('t5/res/song.mid', 'song.mid')
for r, _, fs in os.walk('t5/cls'):
    for f in fs:
        p = os.path.join(r, f); z.write(p, os.path.relpath(p, 't5/cls'))
z.close()
PY
  rm -rf J2MEWiiU_data && AUDIO_OUT=audio/out/e2e.wav ./midprun ../data/cldc.bin t5/snd.jar 3000000 1000000 /tmp/f >/dev/null 2>&1 || true
  cat J2MEWiiU_data/cache/snd.log
else
  echo "(sin ffmpeg/numpy: se omiten las pruebas de audio con análisis)"
fi

echo "== Ajustes y biblioteca: primer arranque, migración del tema, guardado sin leer la SD"
g++ -std=gnu++17 -Wall -Wextra -DJ2ME_BASE='"/tmp/j2u_cfgtest"' -I../source -o config_test config_test.cpp ../source/config.cpp ../source/library.cpp ../source/jar.cpp -lz -lpthread
J2U_TEST_JAR=t4/game.jar ./config_test | tail -3

echo "== Idioma (Español / English)"
g++ -std=gnu++17 -Wall -Wextra -DJ2ME_BASE='"/tmp/j2u_i18ntest"' -I../source -o i18n_test i18n_test.cpp ../source/i18n.cpp ../source/config.cpp -lpthread
./i18n_test

echo "== Compatibilidad: PNG entrelazado y JAR con varios MIDlets"
mkdir -p compat/out && python3 compat/make_fixtures.py compat/out
g++ -std=gnu++17 -Wall -Wextra -DJ2ME_BASE='"/tmp/j2u_compattest"' -I../source -I../source/vm -o compat_test compat_test.cpp ../source/vm/png.cpp ../source/library.cpp ../source/jar.cpp ../source/config.cpp -lz -lpthread
./compat_test compat/out
