import javax.microedition.lcdui.*;
public class G {
    static int[] ref(int W, int H, int[] base, int[] rgb, int off, int scan, int x, int y, int w, int h, boolean al, int cx, int cy, int cw, int ch) {
        int[] d = (int[]) base.clone();
        for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) {
            int X = x + i, Y = y + j; if (X < cx || Y < cy || X >= cx + cw || Y >= cy + ch || X < 0 || Y < 0 || X >= W || Y >= H) continue;
            int c = rgb[off + j * scan + i]; if (!al) c |= 0xFF000000;
            int a = c >>> 24; if (a == 255) d[Y * W + X] = c; else if (a != 0) {
                int o = d[Y * W + X], ia = 255 - a;
                int rb = (((c & 0xFF00FF) * a + (o & 0xFF00FF) * ia) >>> 8) & 0xFF00FF, g = (((c & 0xFF00) * a + (o & 0xFF00) * ia) >>> 8) & 0xFF00;
                d[Y * W + X] = 0xFF000000 | rb | g; }
        }
        return d;
    }
    public static void main(String[] a) {
        java.util.Random r = new java.util.Random(3); int bad = 0;
        for (int t = 0; t < 300; t++) {
            int W = 40, H = 30; Image im = Image.createImage(W, H); Graphics g = im.getGraphics();
            for (int k = 0; k < 5; k++) { g.setColor(r.nextInt()); g.fillRect(r.nextInt(40) - 5, r.nextInt(30) - 5, r.nextInt(30), r.nextInt(30)); }
            int[] base = new int[W * H]; im.getRGB(base, 0, W, 0, 0, W, H);
            int w = 1 + r.nextInt(30), h = 1 + r.nextInt(20), scan = w + r.nextInt(5), off = r.nextInt(4);
            int[] src = new int[off + scan * h + w]; for (int i = 0; i < src.length; i++) src[i] = (r.nextInt(3) == 0 ? 0 : r.nextInt(2) == 0 ? 0xFF000000 : (r.nextInt(256) << 24)) | (r.nextInt() & 0xFFFFFF);
            int x = r.nextInt(50) - 10, y = r.nextInt(40) - 10, cx = r.nextInt(10), cy = r.nextInt(10), cw = 10 + r.nextInt(30), ch = 10 + r.nextInt(25);
            boolean al = r.nextBoolean();
            g.setClip(cx, cy, cw, ch); g.drawRGB(src, off, scan, x, y, w, h, al);
            int[] got = new int[W * H]; im.getRGB(got, 0, W, 0, 0, W, H);
            int[] exp = ref(W, H, base, src, off, scan, x, y, w, h, al, cx, cy, cw, ch);
            for (int i = 0; i < got.length; i++) if (got[i] != exp[i]) { bad++; break; }
            // copyArea sin solape de clip: comparar con copia manual
            g.setClip(0, 0, W, H); im.getRGB(base, 0, W, 0, 0, W, H);
            int sx = r.nextInt(20), sy = r.nextInt(15), cw2 = 1 + r.nextInt(15), ch2 = 1 + r.nextInt(10), dx = r.nextInt(20), dy = r.nextInt(15);
            g.copyArea(sx, sy, cw2, ch2, dx, dy, Graphics.TOP | Graphics.LEFT);
            im.getRGB(got, 0, W, 0, 0, W, H);
            int[] e2 = (int[]) base.clone();
            for (int j = 0; j < ch2; j++) for (int i = 0; i < cw2; i++) { int X = dx + i, Y = dy + j; if (X < W && Y < H) e2[Y * W + X] = base[(sy + j) * W + sx + i]; }
            for (int i = 0; i < got.length; i++) if (got[i] != e2[i]) { bad++; System.out.println("copy " + t); break; }
        }
        int[] c = {0x00123456, 0x80FFFFFF}; Image ri = Image.createRGBImage(c, 2, 1, false); int[] o = new int[2]; ri.getRGB(o, 0, 2, 0, 0, 2, 1);
        System.out.println("fallos=" + bad + " rgbimg=" + Integer.toHexString(o[0]) + "," + Integer.toHexString(o[1]));
    }
}
