# Genera los archivos de prueba de compat_test: un PNG Adam7 (Pillow no sabe escribirlos) y un JAR con dos MIDlets.
import zlib, struct, zipfile, sys
out = sys.argv[1]
W, H = 13, 11
px = [[(x * 19 + y * 7 & 255, x * 3 + y * 23 & 255, (x ^ y) * 17 & 255, 255 - (x * y) % 200) for x in range(W)] for y in range(H)]
P = [(0,0,8,8),(4,0,8,8),(0,4,4,8),(2,0,4,4),(0,2,2,4),(1,0,2,2),(0,1,1,2)]
raw = b''
for xs, ys, dx, dy in P:
    xsz = list(range(xs, W, dx)); ysz = list(range(ys, H, dy))
    if not xsz or not ysz: continue
    prev = bytes(len(xsz) * 4)
    for y in ysz:
        row = bytes(v for x in xsz for v in px[y][x])
        raw += b'\x02' + bytes((row[i] - prev[i]) & 255 for i in range(len(row)))     # filtro "Up"
        prev = row
def chunk(t, d): return struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d) & 0xffffffff)
png = b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', W, H, 8, 6, 0, 0, 1)) + chunk(b'IDAT', zlib.compress(raw)) + chunk(b'IEND', b'')
open(out + '/adam7.png', 'wb').write(png)
open(out + '/adam7.txt', 'w').write(' '.join('%08x' % (a << 24 | r << 16 | g << 8 | b) for row in px for (r, g, b, a) in row))
mf = 'Manifest-Version: 1.0\r\nMIDlet-Name: Paquete\r\nMIDlet-1: Primero, /icon.png, com.ej.Uno\r\nMIDlet-2: Segundo, /icon.png, com.ej.\r\n Dos\r\n'
z = zipfile.ZipFile(out + '/pack2.jar', 'w'); z.writestr('META-INF/MANIFEST.MF', mf); z.close()
