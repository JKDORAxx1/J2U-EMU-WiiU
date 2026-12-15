package com.nokia.mid.ui;
import javax.microedition.lcdui.Graphics;
import javax.microedition.lcdui.HostBridge;
import javax.microedition.lcdui.Image;
class DirectGraphicsImpl implements DirectGraphics {
  private final Graphics g;
  DirectGraphicsImpl(Graphics g) { this.g = g; }
  public void setARGBColor(int argb) { HostBridge.setArgb(g, argb); }
  public int getARGBColor() { return HostBridge.getArgb(g); }
  public int getAlphaComponent() { return (HostBridge.getArgb(g) >>> 24) & 255; }
  public int getNativePixelFormat() { return TYPE_INT_8888_ARGB; }
  // manipulación Nokia -> transformación MIDP
  private static int trans(int m) {
    boolean fh = (m & FLIP_HORIZONTAL) != 0, fv = (m & FLIP_VERTICAL) != 0; int rot = m & 0x1FF;
    if (fv) { fh = !fh; rot = (rot + 180) % 360; }
    if (!fh) { switch (rot) { case 90: return 6; case 180: return 3; case 270: return 5; default: return 0; } }
    switch (rot) { case 90: return 4; case 180: return 1; case 270: return 7; default: return 2; }
  }
  public void drawImage(Image img, int x, int y, int anchor, int manipulation) {
    g.drawRegion(img, 0, 0, img.getWidth(), img.getHeight(), trans(manipulation), x, y, anchor);
  }
  public void drawPixels(int[] p, boolean alpha, int off, int scan, int x, int y, int w, int h, int manip, int format) {
    if (w <= 0 || h <= 0) return;
    if (manip == 0) { g.drawRGB(p, off, scan, x, y, w, h, alpha && format == TYPE_INT_8888_ARGB); return; }
    int[] t = new int[w * h];
    for (int j = 0; j < h; j++) System.arraycopy(p, off + j * scan, t, j * w, w);
    if (!(alpha && format == TYPE_INT_8888_ARGB)) for (int i = 0; i < t.length; i++) t[i] |= 0xFF000000;
    Image im = Image.createRGBImage(t, w, h, true);
    g.drawRegion(im, 0, 0, w, h, trans(manip), x, y, Graphics.TOP | Graphics.LEFT);
  }
  private static int conv16(int v, int fmt) {
    int a = 255, r, gg, b;
    switch (fmt) {
      case TYPE_USHORT_4444_ARGB: a = ((v >> 12) & 15) * 17; r = ((v >> 8) & 15) * 17; gg = ((v >> 4) & 15) * 17; b = (v & 15) * 17; break;
      case TYPE_USHORT_444_RGB: r = ((v >> 8) & 15) * 17; gg = ((v >> 4) & 15) * 17; b = (v & 15) * 17; break;
      case TYPE_USHORT_555_RGB: r = ((v >> 10) & 31) * 255 / 31; gg = ((v >> 5) & 31) * 255 / 31; b = (v & 31) * 255 / 31; break;
      case TYPE_USHORT_1555_ARGB: a = (v & 0x8000) != 0 ? 255 : 0; r = ((v >> 10) & 31) * 255 / 31; gg = ((v >> 5) & 31) * 255 / 31; b = (v & 31) * 255 / 31; break;
      default: r = ((v >> 11) & 31) * 255 / 31; gg = ((v >> 5) & 63) * 255 / 63; b = (v & 31) * 255 / 31;
    }
    return (a << 24) | (r << 16) | (gg << 8) | b;
  }
  public void drawPixels(short[] p, boolean alpha, int off, int scan, int x, int y, int w, int h, int manip, int format) {
    if (w <= 0 || h <= 0) return;
    int[] t = new int[w * h];
    for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) { int c = conv16(p[off + j * scan + i] & 0xFFFF, format); t[j * w + i] = alpha ? c : (c | 0xFF000000); }
    drawPixels(t, true, 0, w, x, y, w, h, manip, TYPE_INT_8888_ARGB);
  }
  public void drawPixels(byte[] p, byte[] mask, int off, int scan, int x, int y, int w, int h, int manip, int format) {
    if (w <= 0 || h <= 0) return;
    int[] t = new int[w * h];
    for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) {
      int v = p[off + j * scan + i] & 255, c;
      if (format == TYPE_BYTE_332_RGB) c = (((v >> 5) * 255 / 7) << 16) | ((((v >> 2) & 7) * 255 / 7) << 8) | ((v & 3) * 85);
      else c = (v << 16) | (v << 8) | v;
      int a = (mask != null && (mask[off + j * scan + i] == 0)) ? 0 : 255;
      t[j * w + i] = (a << 24) | c;
    }
    drawPixels(t, true, 0, w, x, y, w, h, manip, TYPE_INT_8888_ARGB);
  }
  public void drawPolygon(int[] xs, int xo, int[] ys, int yo, int n, int argb) {
    int old = HostBridge.getArgb(g); HostBridge.setArgb(g, argb);
    for (int i = 0; i < n; i++) { int j = (i + 1) % n; g.drawLine(xs[xo + i], ys[yo + i], xs[xo + j], ys[yo + j]); }
    HostBridge.setArgb(g, old);
  }
  public void drawTriangle(int x1, int y1, int x2, int y2, int x3, int y3, int argb) {
    drawPolygon(new int[] { x1, x2, x3 }, 0, new int[] { y1, y2, y3 }, 0, 3, argb);
  }
  public void fillPolygon(int[] xs, int xo, int[] ys, int yo, int n, int argb) {
    int old = HostBridge.getArgb(g); HostBridge.setArgb(g, argb);
    for (int i = 1; i + 1 < n; i++) g.fillTriangle(xs[xo], ys[yo], xs[xo + i], ys[yo + i], xs[xo + i + 1], ys[yo + i + 1]);
    HostBridge.setArgb(g, old);
  }
  public void fillTriangle(int x1, int y1, int x2, int y2, int x3, int y3, int argb) {
    fillPolygon(new int[] { x1, x2, x3 }, 0, new int[] { y1, y2, y3 }, 0, 3, argb);
  }
  // Lee píxeles de la superficie actual (relativos a la traslación del Graphics, igual que drawPixels).
  private int argbAt(int[] px, int w, int h, int st0, int st1, int x, int y) {
    int X = x + st0, Y = y + st1; if (X < 0 || Y < 0 || X >= w || Y >= h) return 0;
    return px[Y * w + X];
  }
  private static int pack16(int c, int fmt) {
    int a = c >>> 24, r = (c >> 16) & 255, gg = (c >> 8) & 255, b = c & 255;
    switch (fmt) {
      case TYPE_USHORT_4444_ARGB: return ((a >> 4) << 12) | ((r >> 4) << 8) | ((gg >> 4) << 4) | (b >> 4);
      case TYPE_USHORT_444_RGB: return ((r >> 4) << 8) | ((gg >> 4) << 4) | (b >> 4);
      case TYPE_USHORT_555_RGB: return ((r >> 3) << 10) | ((gg >> 3) << 5) | (b >> 3);
      case TYPE_USHORT_1555_ARGB: return (a >= 128 ? 0x8000 : 0) | ((r >> 3) << 10) | ((gg >> 3) << 5) | (b >> 3);
      default: return ((r >> 3) << 11) | ((gg >> 2) << 5) | (b >> 3);
    }
  }
  public void getPixels(int[] p, int off, int scan, int x, int y, int w, int h, int format) {
    if (p == null) throw new NullPointerException();
    int[] px = HostBridge.pixels(g); int sw = HostBridge.width(g), sh = HostBridge.height(g); int[] st = new int[6]; HostBridge.state(g, st);
    for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) {
      int c = argbAt(px, sw, sh, st[0], st[1], x + i, y + j);
      p[off + j * scan + i] = format == TYPE_INT_888_RGB ? (c & 0xFFFFFF) : c;
    }
  }
  public void getPixels(short[] p, int off, int scan, int x, int y, int w, int h, int format) {
    if (p == null) throw new NullPointerException();
    int[] px = HostBridge.pixels(g); int sw = HostBridge.width(g), sh = HostBridge.height(g); int[] st = new int[6]; HostBridge.state(g, st);
    for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) p[off + j * scan + i] = (short) pack16(argbAt(px, sw, sh, st[0], st[1], x + i, y + j), format);
  }
  public void getPixels(byte[] p, byte[] m, int off, int scan, int x, int y, int w, int h, int format) {
    if (p == null) throw new NullPointerException();
    int[] px = HostBridge.pixels(g); int sw = HostBridge.width(g), sh = HostBridge.height(g); int[] st = new int[6]; HostBridge.state(g, st);
    for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) {
      int c = argbAt(px, sw, sh, st[0], st[1], x + i, y + j), r = (c >> 16) & 255, gg = (c >> 8) & 255, b = c & 255;
      p[off + j * scan + i] = (byte) (format == TYPE_BYTE_332_RGB ? ((r >> 5) << 5) | ((gg >> 5) << 2) | (b >> 6) : (r * 30 + gg * 59 + b * 11) / 100);
      if (m != null) m[off + j * scan + i] = (byte) ((c >>> 24) >= 128 ? 1 : 0);
    }
  }
}
