#!/bin/bash
# Compila la mini librería CLDC (necesita un JDK 17+ con módulo jdk.compiler) y genera ../data/cldc.bin (un JAR)
set -e
cd "$(dirname "$0")"
rm -rf classes && mkdir -p classes ../data
JAVAC="javac"; command -v javac >/dev/null 2>&1 || JAVAC="java -m jdk.compiler/com.sun.tools.javac.Main"
$JAVAC --patch-module java.base=src -XDstringConcat=inline -nowarn -d classes $(find src -name '*.java')
python3 - <<'PY'
import zipfile, os
z = zipfile.ZipFile('../data/cldc.bin', 'w', zipfile.ZIP_DEFLATED)
for r, _, fs in os.walk('classes'):
    for f in sorted(fs):
        p = os.path.join(r, f); z.write(p, os.path.relpath(p, 'classes'))
z.close()
print('cldc.bin:', os.path.getsize('../data/cldc.bin'), 'bytes')
PY
