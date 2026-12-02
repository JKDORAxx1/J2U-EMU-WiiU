#!/usr/bin/env python3
"""Prueba del servidor FTP con un cliente real (ftplib) y con sockets en crudo. Lo lanza run_ftp_test.sh."""
import ftplib, hashlib, os, socket, subprocess, sys, tempfile, threading, time

BIN, PORT = sys.argv[1], int(sys.argv[2])
root = tempfile.mkdtemp(prefix="ftproot_")
outside = tempfile.mkdtemp(prefix="ftpoutside_")           # nada de esto debe poder tocarse desde el servidor
open(os.path.join(outside, "secreto.txt"), "w").write("no tocar")
fails = 0
def check(cond, msg):
    global fails
    print(("OK   " if cond else "FALLO ") + msg)
    if not cond: fails += 1

p = subprocess.Popen([BIN, root, str(PORT)], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True, bufsize=1)
ready = p.stdout.readline().strip()
check(ready == "READY %d" % PORT, "el servidor arranca (%s)" % ready)
def status():
    p.stdin.write("status\n"); p.stdin.flush(); return p.stdout.readline().strip()
def connect():
    f = ftplib.FTP(); f.connect("127.0.0.1", PORT, timeout=10); f.login("cualquiera", "loquesea"); return f
def sha(path): return hashlib.sha256(open(path, "rb").read()).hexdigest()

f = connect()
check(f.pwd() == "/", "PWD = /")
check("UTF8" in f.sendcmd("FEAT"), "FEAT anuncia UTF8")

# --- PASV debe anunciar la IP a la que SE CONECTÓ el cliente (nunca 0.0.0.0): FileZilla fallaba con 0,0,0,0
r = f.sendcmd("PASV"); nums = r[r.index("(") + 1:r.index(")")].split(",")
check(".".join(nums[:4]) == "127.0.0.1", "PASV anuncia la IP de la conexión, no 0.0.0.0: %s" % r)
r = f.sendcmd("PASV"); check(not r.startswith("227 Modo pasivo (0,0,0,0"), "PASV nunca anuncia 0,0,0,0")
# --- subir un juego grande (3 MB aleatorios) y comprobar que llega idéntico
data = os.urandom(3 * 1024 * 1024 + 123)
src = os.path.join(tempfile.mkdtemp(), "Asphalt 6 480x800.jar"); open(src, "wb").write(data)
t0 = time.time()
with open(src, "rb") as fh: f.storbinary("STOR Asphalt 6 480x800.jar", fh)
dt = time.time() - t0
dst = os.path.join(root, "Asphalt 6 480x800.jar")
check(os.path.exists(dst) and sha(dst) == sha(src), "STOR 3 MB: llega idéntico (%.1f MB/s en local)" % (len(data) / 1e6 / max(dt, 1e-3)))
check(not [n for n in os.listdir(root) if n.endswith(".ftppart")], "no queda ningún .ftppart tras subir")

# --- listados, tamaño, descarga
names = f.nlst()
check(names == ["Asphalt 6 480x800.jar"], "NLST lista el archivo con espacios en el nombre")
lines = []; f.retrlines("LIST", lines.append)
check(len(lines) == 1 and lines[0].startswith("-rw") and lines[0].endswith("Asphalt 6 480x800.jar"), "LIST con formato tipo ls: %r" % (lines[:1],))
check(f.size("Asphalt 6 480x800.jar") == len(data), "SIZE correcto")
buf = bytearray(); f.retrbinary("RETR Asphalt 6 480x800.jar", buf.extend)
check(bytes(buf) == data, "RETR devuelve el mismo contenido")
check(f.sendcmd("MDTM Asphalt 6 480x800.jar").startswith("213 20"), "MDTM responde una fecha")

# --- sobrescribir un archivo existente (en FAT rename() falla si el destino existe)
with open(src, "rb") as fh: f.storbinary("STOR Asphalt 6 480x800.jar", fh)
check(sha(dst) == sha(src), "se puede volver a subir un juego que ya existe (sobrescribe)")

# --- carpetas, renombrar, borrar
f.mkd("extra"); check(os.path.isdir(os.path.join(root, "extra")), "MKD crea carpeta")
f.cwd("extra"); check(f.pwd() == "/extra", "CWD entra en la carpeta")
f.storbinary("STOR a.jad", __import__("io").BytesIO(b"MIDlet-Name: A\n"))
check(os.path.exists(os.path.join(root, "extra", "a.jad")), "STOR dentro de una subcarpeta")
f.rename("a.jad", "b.jad"); check(os.path.exists(os.path.join(root, "extra", "b.jad")) and not os.path.exists(os.path.join(root, "extra", "a.jad")), "RNFR/RNTO renombra")
f.delete("b.jad"); check(not os.path.exists(os.path.join(root, "extra", "b.jad")), "DELE borra")
f.cwd("/"); f.rmd("extra"); check(not os.path.exists(os.path.join(root, "extra")), "RMD borra carpeta vacía")
try: f.sendcmd("PORT 127,0,0,1,200,10"); check(False, "PORT debe rechazarse")
except ftplib.error_perm: check(True, "PORT (modo activo) se rechaza con 502")

# --- la jaula: ni ".." ni rutas absolutas ni nombres raros pueden salir de la carpeta
f.cwd("/"); 
for evil in ["..", "../..", "/../../", "/.."]:
    f.cwd(evil); check(f.pwd() == "/", "CWD %r se queda en la raíz" % evil)
for evil in ["../secreto.txt", "../../" + os.path.basename(outside) + "/secreto.txt", "/../" + os.path.basename(outside) + "/x.txt"]:
    try: f.storbinary("STOR " + evil, __import__("io").BytesIO(b"hack")); 
    except ftplib.all_errors: pass
check(open(os.path.join(outside, "secreto.txt")).read() == "no tocar" and sorted(os.listdir(outside)) == ["secreto.txt"], "STOR con ../ no escribe fuera de la carpeta")
# "../secreto.txt" se recorta a "/secreto.txt" DENTRO de la raíz (la copia "hack" creada arriba), nunca el de fuera
check(open(os.path.join(root, "secreto.txt")).read() == "hack", "el STOR ../secreto.txt quedó contenido dentro de la raíz")
got = bytearray(); f.retrbinary("RETR ../secreto.txt", got.extend)
check(bytes(got) == b"hack", "RETR ../secreto.txt lee la copia de dentro, nunca el archivo de fuera ('no tocar')")
try: f.retrbinary("RETR ../../" + os.path.basename(outside) + "/secreto.txt", lambda b: None); check(False, "RETR hacia la carpeta de fuera debe fallar")
except ftplib.error_perm: check(True, "RETR hacia la carpeta de fuera falla (no existe dentro de la jaula)")
for evil in ["c:\\windows", "a:b", "x*y", "tuberia|x"]:
    try: f.storbinary("STOR " + evil, __import__("io").BytesIO(b"x")); check(False, "nombre %r debe rechazarse" % evil)
    except ftplib.error_perm: check(True, "nombre no válido %r rechazado" % evil)
for evil in ["/", ".", ".."]:
    try: f.rmd(evil); check(False, "RMD %r no debe poder" % evil)
    except ftplib.error_perm: check(True, "RMD %r no puede borrar la raíz" % evil)
check(os.path.isdir(root), "la carpeta raíz sigue existiendo")

# --- contadores
st = status()
check("received=4" in st and "last=secreto.txt" in st, "contadores del servidor (2 juegos + a.jad + secreto.txt): " + st)
ch = int(st.split("changes=")[1].split()[0]); check(ch >= 6, "ftpChanges sube con cada cambio (%d)" % ch)

# --- varias sesiones a la vez, subiendo en paralelo
res = {}
def worker(i):
    try:
        g = connect(); b = os.urandom(1024 * 1024 + i)
        g.storbinary("STOR par%d.jar" % i, __import__("io").BytesIO(b)); g.quit()
        res[i] = sha(os.path.join(root, "par%d.jar" % i)) == hashlib.sha256(b).hexdigest()
    except Exception as e: res[i] = repr(e)
ths = [threading.Thread(target=worker, args=(i,)) for i in range(3)]
[t.start() for t in ths]; [t.join() for t in ths]
check(all(v is True for v in res.values()) and len(res) == 3, "3 subidas simultáneas correctas %s" % res)

# --- límite de sesiones (máx. 4): la quinta recibe 421
conns = []
f.quit()
extra = []
try:
    for i in range(4):
        s = socket.create_connection(("127.0.0.1", PORT), timeout=5); extra.append(s); s.recv(200)
    s5 = socket.create_connection(("127.0.0.1", PORT), timeout=5); r5 = s5.recv(200).decode()
    check(r5.startswith("421"), "la 5ª conexión recibe 421: %r" % r5.strip()); s5.close()
finally:
    for s in extra: s.close()
time.sleep(1.0)
g = connect(); check(g.pwd() == "/", "tras cerrar sesiones se puede volver a conectar"); g.quit()

# --- datos de otro dispositivo: la conexión de datos solo se acepta desde la IP de la sesión (aquí misma IP, así que se comprueba que funciona)
# --- basura y líneas enormes no tumban el servidor
s = socket.create_connection(("127.0.0.1", PORT), timeout=5); s.recv(200)
s.sendall(b"\xff\xf4\xff\xfd\x06ABOR\r\n"); time.sleep(0.2); resp = s.recv(200).decode(errors="replace")
check(len(resp) > 0, "bytes telnet delante de un comando no rompen la sesión: %r" % resp.strip())
s.sendall(b"A" * 6000 + b"\r\n"); time.sleep(0.3)
try: closed = s.recv(10) == b""
except Exception: closed = True
check(closed, "una línea de 6000 bytes cierra esa sesión"); s.close()
g = connect(); check(g.pwd() == "/", "el servidor sigue vivo tras la basura"); g.quit()

# --- parar el servidor con una subida a medias: no debe quedar el .part y debe parar rápido
c = socket.create_connection(("127.0.0.1", PORT), timeout=5); c.recv(200)
def cmd(sock, line):
    sock.sendall((line + "\r\n").encode()); return sock.recv(300).decode()
cmd(c, "USER x"); cmd(c, "PASS x")
r = cmd(c, "PASV"); nums = r[r.index("(") + 1:r.index(")")].split(","); dport = int(nums[4]) * 256 + int(nums[5])
d = socket.create_connection(("127.0.0.1", dport), timeout=5)
c.sendall(b"STOR a_medias.jar\r\n"); time.sleep(0.3)
d.sendall(os.urandom(200000)); time.sleep(0.4)
check(os.path.exists(os.path.join(root, "a_medias.jar.ftppart")) and not os.path.exists(os.path.join(root, "a_medias.jar")), "mientras sube, el archivo es .ftppart (la biblioteca no lo vería como .jar)")
p.stdin.write("stop\n"); p.stdin.flush()
out = p.stdout.readline().strip()
ms = int(out.split()[1]); check(out.startswith("STOPPED") and ms < 3000, "ftpStop con una subida a medias termina rápido: %s" % out)
check(not os.path.exists(os.path.join(root, "a_medias.jar.ftppart")) and not os.path.exists(os.path.join(root, "a_medias.jar")), "la subida interrumpida no deja basura")
c.close(); d.close(); p.wait(timeout=5)
check(p.returncode == 0, "el proceso termina limpio (código %s)" % p.returncode)
check(not [n for n in os.listdir(root) if n.endswith(".ftppart")], "sin .ftppart al final")

# --- reiniciar en el mismo puerto
p2 = subprocess.Popen([BIN, root, str(PORT)], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True, bufsize=1)
r2 = p2.stdout.readline().strip(); check(r2 == "READY %d" % PORT, "se puede reiniciar en el mismo puerto: " + r2)
g = connect(); check("Asphalt 6 480x800.jar" in g.nlst(), "tras reiniciar sigue viendo los juegos"); g.quit()
p2.stdin.write("stop\n"); p2.stdin.flush(); p2.stdout.readline(); p2.wait(timeout=5)

print("TODO OK" if not fails else "FALLOS: %d" % fails)
sys.exit(1 if fails else 0)
