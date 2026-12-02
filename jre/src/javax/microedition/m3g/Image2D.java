package javax.microedition.m3g;
public class Image2D extends Object3D {
  public static final int ALPHA = 96, LUMINANCE = 97, LUMINANCE_ALPHA = 98, RGB = 99, RGBA = 100;
  int fmt, w, h; int[] argb; boolean mutable;
  static int bpp(int f) { switch (f) { case ALPHA: case LUMINANCE: return 1; case LUMINANCE_ALPHA: return 2; case RGB: return 3; case RGBA: return 4; } throw new IllegalArgumentException(); }
  private static int px(int f, byte[] b, int o) {
    switch (f) {
      case ALPHA: return ((b[o] & 255) << 24) | 0xFFFFFF;
      case LUMINANCE: { int l = b[o] & 255; return 0xFF000000 | (l << 16) | (l << 8) | l; }
      case LUMINANCE_ALPHA: { int l = b[o] & 255; return ((b[o + 1] & 255) << 24) | (l << 16) | (l << 8) | l; }
      case RGB: return 0xFF000000 | ((b[o] & 255) << 16) | ((b[o + 1] & 255) << 8) | (b[o + 2] & 255);
      default: return ((b[o + 3] & 255) << 24) | ((b[o] & 255) << 16) | ((b[o + 1] & 255) << 8) | (b[o + 2] & 255);
    }
  }
  public Image2D(int format, int width, int height) {
    bpp(format); if (width <= 0 || height <= 0) throw new IllegalArgumentException();
    fmt = format; w = width; h = height; mutable = true; argb = new int[w * h];
    for (int i = 0; i < argb.length; i++) argb[i] = 0xFFFFFFFF;
  }
  public Image2D(int format, int width, int height, byte[] image) {
    this(format, width, height);
    if (image == null) throw new NullPointerException();
    int bp = bpp(format); if (image.length < w * h * bp) throw new IllegalArgumentException();
    for (int i = 0; i < w * h; i++) argb[i] = px(fmt, image, i * bp);
    mutable = false;
  }
  public Image2D(int format, int width, int height, byte[] image, byte[] palette) {
    this(format, width, height);
    if (image == null || palette == null) throw new NullPointerException();
    int bp = bpp(format);
    for (int i = 0; i < w * h; i++) argb[i] = px(fmt, palette, (image[i] & 255) * bp);
    mutable = false;
  }
  public Image2D(int format, Object image) {
    if (image == null) throw new NullPointerException();
    int[] p = javax.microedition.lcdui.HostBridge.pixels(image);
    if (p == null) throw new IllegalArgumentException();
    bpp(format); fmt = format; w = javax.microedition.lcdui.HostBridge.width(image); h = javax.microedition.lcdui.HostBridge.height(image);
    argb = new int[w * h]; System.arraycopy(p, 0, argb, 0, w * h);
    for (int i = 0; i < argb.length; i++) {
      int c = argb[i];
      if (format == RGB) argb[i] = c | 0xFF000000;
      else if (format == LUMINANCE) { int l = (((c >> 16) & 255) * 30 + ((c >> 8) & 255) * 59 + (c & 255) * 11) / 100; argb[i] = 0xFF000000 | (l << 16) | (l << 8) | l; }
      else if (format == ALPHA) argb[i] = (c & 0xFF000000) | 0xFFFFFF;
    }
  }
  public void set(int x, int y, int width, int height, byte[] image) {
    if (image == null) throw new NullPointerException();
    if (!mutable) throw new IllegalStateException();
    int bp = bpp(fmt);
    if (width < 0 || height < 0 || x < 0 || y < 0 || x + width > w || y + height > h || image.length < width * height * bp) throw new IllegalArgumentException();
    for (int j = 0; j < height; j++) for (int i = 0; i < width; i++) argb[(y + j) * w + x + i] = px(fmt, image, (j * width + i) * bp);
  }
  public boolean isMutable() { return mutable; }
  public int getFormat() { return fmt; }
  public int getWidth() { return w; }
  public int getHeight() { return h; }
}
