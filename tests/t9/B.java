import javax.microedition.lcdui.*;
public class B {
    public static void main(String[] a) {
        java.util.Random r = new java.util.Random(11); long h = 0;
        Image dst = Image.createImage(64, 48); Graphics g = dst.getGraphics();
        for (int t = 0; t < 2000; t++) {
            int w = 1 + r.nextInt(20), hh = 1 + r.nextInt(20), kind = r.nextInt(4);
            int[] p = new int[w * hh];
            for (int i = 0; i < p.length; i++) { int c = r.nextInt() & 0xFFFFFF;
                p[i] = kind == 0 ? c | 0xFF000000 : kind == 1 ? (r.nextBoolean() ? c | 0xFF000000 : c) : (r.nextInt(256) << 24) | c; }
            Image src;
            if (kind == 3) { src = Image.createImage(w, hh); Graphics sg = src.getGraphics(); sg.drawRGB(p, 0, w, 0, 0, w, hh, true); }
            else src = Image.createRGBImage(p, w, hh, true);
            g.setClip(r.nextInt(20), r.nextInt(15), 10 + r.nextInt(50), 10 + r.nextInt(40));
            int x = r.nextInt(70) - 10, y = r.nextInt(55) - 10;
            if (r.nextInt(4) == 0) g.drawImage(src, x, y, 0);
            else { int rx = r.nextInt(w), ry = r.nextInt(hh), rw = 1 + r.nextInt(w - rx), rh = 1 + r.nextInt(hh - ry);
                g.drawRegion(src, rx, ry, rw, rh, r.nextInt(8), x, y, 0); }
            if (r.nextInt(7) == 0) { Image c2 = Image.createImage(src, 0, 0, w, hh, r.nextInt(8)); g.drawImage(c2, r.nextInt(60), r.nextInt(40), 0); }
            if (t % 50 == 0) { int[] o = new int[64 * 48]; dst.getRGB(o, 0, 64, 0, 0, 64, 48); for (int i = 0; i < o.length; i++) h = h * 31 + o[i]; }
        }
        int[] o = new int[64 * 48]; dst.getRGB(o, 0, 64, 0, 0, 64, 48); for (int i = 0; i < o.length; i++) h = h * 31 + o[i];
        System.out.println("hash=" + h);
    }
}
