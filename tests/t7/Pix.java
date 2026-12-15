// Carga tipo Gameloft: decodificar módulos RLE/paleta en int[] y escalar con bucles por píxel, campos y llamadas.
public class Pix {
    int[] pal = new int[256]; byte[] data; int[] buf = new int[64 * 64]; int[] dst = new int[480 * 800];
    int fx, fy; static int sCount;
    Pix() { java.util.Random r = new java.util.Random(7); data = new byte[64 * 64]; for (int i = 0; i < data.length; i++) data[i] = (byte) r.nextInt(); for (int i = 0; i < 256; i++) pal[i] = 0xFF000000 | (i * 0x10101); }
    private boolean decode(int off, byte[] d, int w, int h, int fl) {
        int[] b = buf; int[] p = pal; int n = w * h, k = 0;
        for (int i = 0; i < n; ) {
            int c = d[(off + k++) & 4095] & 0xFF;
            if (c > 0xF0) { int run = c - 0xF0; int col = p[d[(off + k++) & 4095] & 0xFF]; while (run-- > 0 && i < n) b[i++] = col; }
            else b[i++] = c == 0 ? 0 : p[c];
        }
        return fl != 0;
    }
    private int px(int x) { return x * fx >> 8; }
    void scaled(int dx, int dy, int w, int h) {
        int[] b = buf, d = dst; int sw = px(w), sh = h * fy >> 8;
        for (int j = 0; j < sh; j++) { int sy = (j << 8) / fy; int row = (dy + j) * 480;
            for (int i = 0; i < sw; i++) { int c = b[sy * w + ((i << 8) / fx)]; if ((c >>> 24) != 0) d[row + dx + i] = c; } }
        sCount++;
    }
    public static void main(String[] a) {
        Pix p = new Pix(); p.fx = 384; p.fy = 384;
        long t0 = System.currentTimeMillis(); int acc = 0;
        for (int r = 0; r < 300; r++) { if (p.decode(r * 13, p.data, 64, 64, r & 1)) acc++; p.scaled((r * 7) % 380, (r * 11) % 700, 64, 64); }
        long t1 = System.currentTimeMillis();
        int s = 0; for (int i = 0; i < p.dst.length; i += 97) s += p.dst[i];
        System.out.println("pix acc=" + acc + " s=" + s + " n=" + sCount);
        System.err.println("TIMES pix=" + (t1 - t0) + "ms");
    }
}
