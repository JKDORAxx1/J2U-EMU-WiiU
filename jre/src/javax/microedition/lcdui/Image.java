package javax.microedition.lcdui;
import java.io.IOException;
import java.io.InputStream;
public class Image {
  int[] data; int w, h; boolean mutable;
  // Constructor que adopta el arreglo de píxeles (r[0]=ancho, r[1]=alto, píxeles desde r[2]) sin copiarlo dos veces
  Image(int w, int h, boolean m, int[] raw) { this.w = w; this.h = h; mutable = m; data = new int[w * h]; System.arraycopy(raw, 2, data, 0, w * h); }
  Image(int w, int h, boolean m) { this.w = w; this.h = h; mutable = m; data = new int[w * h]; }
  public static Image createImage(int w, int h) {
    if (w <= 0 || h <= 0) throw new IllegalArgumentException();
    Image i = new Image(w, h, true); Graphics.clear0(i.data, 0xFFFFFFFF); return i;
  }
  public static Image createImage(String name) throws IOException {
    int[] q = loadRes0(name);
    if (q != null) { Image im = new Image(q[0], q[1], false, q); return im; }
    InputStream is = Image.class.getResourceAsStream(name);
    if (is == null) throw new IOException("Resource not found: " + name);
    return createImage(is);
  }
  public static Image createImage(InputStream is) throws IOException {
    java.io.ByteArrayOutputStream bo = new java.io.ByteArrayOutputStream();
    byte[] buf = new byte[4096]; int n;
    while ((n = is.read(buf, 0, buf.length)) > 0) bo.write(buf, 0, n);
    byte[] b = bo.toByteArray();
    return createImage(b, 0, b.length);
  }
  public static Image createImage(byte[] b, int off, int len) {
    if (off < 0 || len < 0 || off + len > b.length) throw new ArrayIndexOutOfBoundsException();
    byte[] sub = b;
    if (off != 0 || len != b.length) { sub = new byte[len]; System.arraycopy(b, off, sub, 0, len); }
    int[] r = decode0(sub);
    if (r == null) throw new IllegalArgumentException("Image format not supported");
    Image i = new Image(r[0], r[1], false);
    System.arraycopy(r, 2, i.data, 0, r[0] * r[1]);
    return i;
  }
  public static Image createImage(Image src) {
    if (src == null) throw new NullPointerException();
    if (!src.mutable) return src;
    Image i = new Image(src.w, src.h, false); System.arraycopy(src.data, 0, i.data, 0, src.data.length); return i;
  }
  public static Image createImage(Image src, int x, int y, int w, int h, int transform) {
    if (x < 0 || y < 0 || w <= 0 || h <= 0 || x + w > src.w || y + h > src.h) throw new IllegalArgumentException();
    boolean swap = transform >= 4;
    Image i = new Image(swap ? h : w, swap ? w : h, false);
    Graphics.blit0(i.data, i.w, i.h, 0, 0, i.w, i.h, src.data, src.w, src.h, x, y, w, h, transform, 0, 0, false);
    return i;
  }
  public static Image createRGBImage(int[] rgb, int w, int h, boolean alpha) {
    if (w <= 0 || h <= 0) throw new IllegalArgumentException();
    if (rgb.length < w * h) throw new ArrayIndexOutOfBoundsException();
    Image i = new Image(w, h, false);
    System.arraycopy(rgb, 0, i.data, 0, w * h);
    if (!alpha) opaque0(i.data, w * h);
    return i;
  }
  public Graphics getGraphics() { if (!mutable) throw new IllegalStateException(); return new Graphics(this); }
  public int getWidth() { return w; }
  public int getHeight() { return h; }
  public boolean isMutable() { return mutable; }
  public void getRGB(int[] rgb, int off, int scan, int x, int y, int ww, int hh) {
    if (x < 0 || y < 0 || ww < 0 || hh < 0 || x + ww > w || y + hh > h) throw new IllegalArgumentException();
    for (int j = 0; j < hh; j++) System.arraycopy(data, (y + j) * w + x, rgb, off + j * scan, ww);
  }
  static native void opaque0(int[] px, int n);
  private static native int[] decode0(byte[] b);
  private static native int[] loadRes0(String name);
}
