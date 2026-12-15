package javax.microedition.lcdui;
public class Graphics {
  public static final int HCENTER = 1, VCENTER = 2, LEFT = 4, RIGHT = 8, TOP = 16, BOTTOM = 32, BASELINE = 64, SOLID = 0, DOTTED = 1;
  int[] px; int sw, sh;
  int tx, ty, cx0, cy0, cx1, cy1;
  int argb = 0xFF000000; Font font = Font.getDefaultFont(); int stroke;
  Graphics(Image img) { px = img.data; sw = img.w; sh = img.h; reset(); }
  void reset() { tx = 0; ty = 0; cx0 = 0; cy0 = 0; cx1 = sw; cy1 = sh; argb = 0xFF000000; font = Font.getDefaultFont(); stroke = 0; }
  // --- color
  public void setColor(int rgb) { argb = 0xFF000000 | rgb; }
  public void setColor(int r, int g, int b) {
    if (r < 0 || r > 255 || g < 0 || g > 255 || b < 0 || b > 255) throw new IllegalArgumentException();
    argb = 0xFF000000 | (r << 16) | (g << 8) | b;
  }
  public void setGrayScale(int v) { if (v < 0 || v > 255) throw new IllegalArgumentException(); setColor(v, v, v); }
  public int getColor() { return argb & 0xFFFFFF; }
  public int getRedComponent() { return (argb >> 16) & 255; }
  public int getGreenComponent() { return (argb >> 8) & 255; }
  public int getBlueComponent() { return argb & 255; }
  public int getGrayScale() { return (getRedComponent() + getGreenComponent() + getBlueComponent()) / 3; }
  public int getDisplayColor(int c) { return c & 0xFFFFFF; }
  // --- estado
  public void translate(int x, int y) { tx += x; ty += y; }
  public int getTranslateX() { return tx; }
  public int getTranslateY() { return ty; }
  public void setClip(int x, int y, int w, int h) {
    int x0 = x + tx, y0 = y + ty, x1 = x0 + w, y1 = y0 + h;
    cx0 = x0 < 0 ? 0 : x0; cy0 = y0 < 0 ? 0 : y0; cx1 = x1 > sw ? sw : x1; cy1 = y1 > sh ? sh : y1;
    if (cx1 < cx0) cx1 = cx0; if (cy1 < cy0) cy1 = cy0;
  }
  public void clipRect(int x, int y, int w, int h) {
    int x0 = x + tx, y0 = y + ty, x1 = x0 + w, y1 = y0 + h;
    if (x0 > cx0) cx0 = x0; if (y0 > cy0) cy0 = y0; if (x1 < cx1) cx1 = x1; if (y1 < cy1) cy1 = y1;
    if (cx1 < cx0) cx1 = cx0; if (cy1 < cy0) cy1 = cy0;
  }
  public int getClipX() { return cx0 - tx; }
  public int getClipY() { return cy0 - ty; }
  public int getClipWidth() { return cx1 - cx0; }
  public int getClipHeight() { return cy1 - cy0; }
  public void setFont(Font f) { font = f == null ? Font.getDefaultFont() : f; }
  public Font getFont() { return font; }
  public void setStrokeStyle(int s) { if (s != SOLID && s != DOTTED) throw new IllegalArgumentException(); stroke = s; }
  public int getStrokeStyle() { return stroke; }
  // --- primitivas
  public void fillRect(int x, int y, int w, int h) { if (w > 0 && h > 0) fillRect0(px, sw, sh, cx0, cy0, cx1, cy1, x + tx, y + ty, w, h, argb); }
  public void drawRect(int x, int y, int w, int h) {
    if (w < 0 || h < 0) return;
    fillRect(x, y, w + 1, 1); if (h > 0) fillRect(x, y + h, w + 1, 1);
    if (h > 1) { fillRect(x, y + 1, 1, h - 1); if (w > 0) fillRect(x + w, y + 1, 1, h - 1); }
  }
  public void drawLine(int x1, int y1, int x2, int y2) { drawLine0(px, sw, sh, cx0, cy0, cx1, cy1, x1 + tx, y1 + ty, x2 + tx, y2 + ty, argb, stroke); }
  public void fillRoundRect(int x, int y, int w, int h, int aw, int ah) {
    if (w <= 0 || h <= 0) return;
    if (aw <= 0 || ah <= 0) { fillRect(x, y, w, h); return; }
    if (aw > w) aw = w; if (ah > h) ah = h;
    int rx = aw / 2, ry = ah / 2;
    for (int j = 0; j < h; j++) {
      int dy = j < ry ? ry - j : (j >= h - ry ? j - (h - ry) + 1 : 0);
      int inset = 0;
      if (dy > 0) { double t = 1.0 - (double) (dy - 0.5) * (dy - 0.5) / ((double) ry * ry); inset = rx - (int) (rx * Math.sqrt(t < 0 ? 0 : t) + 0.5); }
      fillRect(x + inset, y + j, w - 2 * inset, 1);
    }
  }
  public void drawRoundRect(int x, int y, int w, int h, int aw, int ah) {
    if (w < 0 || h < 0) return;
    int rx = aw / 2, ry = ah / 2;
    drawLine(x + rx, y, x + w - rx, y); drawLine(x + rx, y + h, x + w - rx, y + h);
    drawLine(x, y + ry, x, y + h - ry); drawLine(x + w, y + ry, x + w, y + h - ry);
    drawArc(x, y, aw, ah, 90, 90); drawArc(x + w - aw, y, aw, ah, 0, 90);
    drawArc(x, y + h - ah, aw, ah, 180, 90); drawArc(x + w - aw, y + h - ah, aw, ah, 270, 90);
  }
  public void fillArc(int x, int y, int w, int h, int start, int arc) { if (w > 0 && h > 0) fillArc0(px, sw, sh, cx0, cy0, cx1, cy1, x + tx, y + ty, w, h, start, arc, argb); }
  public void drawArc(int x, int y, int w, int h, int start, int arc) {
    if (w < 0 || h < 0 || arc == 0) return;
    if (arc > 360) arc = 360; if (arc < -360) arc = -360;
    double cx = x + w / 2.0, cy = y + h / 2.0, rx = w / 2.0, ry = h / 2.0;
    int steps = (int) (Math.max(w, h) * Math.abs(arc) / 90.0) + 8;
    int px0 = 0, py0 = 0;
    for (int i = 0; i <= steps; i++) {
      double a = Math.toRadians(start + arc * (double) i / steps);
      int ax = (int) Math.floor(cx + rx * Math.cos(a) + 0.5), ay = (int) Math.floor(cy - ry * Math.sin(a) + 0.5);
      if (i > 0) drawLine(px0, py0, ax, ay);
      px0 = ax; py0 = ay;
    }
  }
  public void fillTriangle(int x1, int y1, int x2, int y2, int x3, int y3) { fillTri0(px, sw, sh, cx0, cy0, cx1, cy1, x1 + tx, y1 + ty, x2 + tx, y2 + ty, x3 + tx, y3 + ty, argb); }
  // --- texto
  public void drawString(String s, int x, int y, int anchor) { drawText(s, 0, s.length(), x, y, anchor); }
  public void drawSubstring(String s, int off, int len, int x, int y, int anchor) { if (off < 0 || len < 0 || off + len > s.length()) throw new StringIndexOutOfBoundsException(); drawText(s, off, len, x, y, anchor); }
  public void drawChar(char c, int x, int y, int anchor) { drawText(String.valueOf(c), 0, 1, x, y, anchor); }
  public void drawChars(char[] data, int off, int len, int x, int y, int anchor) { drawText(new String(data, off, len), 0, len, x, y, anchor); }
  private void drawText(String s, int off, int len, int x, int y, int anchor) {
    int wd = len * font.advance(), ht = font.getHeight();
    if ((anchor & HCENTER) != 0) x -= wd / 2; else if ((anchor & RIGHT) != 0) x -= wd;
    if ((anchor & BOTTOM) != 0) y -= ht; else if ((anchor & BASELINE) != 0) y -= font.getBaselinePosition();
    drawString0(px, sw, sh, cx0, cy0, cx1, cy1, s.substring(off, off + len), x + tx, y + ty, argb, font.scale(), font.isBold() ? 1 : 0);
    if (font.isUnderlined()) fillRect(x, y + font.getBaselinePosition() + 1, wd, 1);
  }
  // --- imágenes
  public void drawImage(Image img, int x, int y, int anchor) {
    if (img == null) throw new NullPointerException();
    if ((anchor & HCENTER) != 0) x -= img.w / 2; else if ((anchor & RIGHT) != 0) x -= img.w;
    if ((anchor & VCENTER) != 0) y -= img.h / 2; else if ((anchor & BOTTOM) != 0) y -= img.h;
    blit0(px, sw, sh, cx0, cy0, cx1, cy1, img.data, img.w, img.h, 0, 0, img.w, img.h, 0, x + tx, y + ty, !img.mutable);
  }
  public void drawRegion(Image img, int xs, int ys, int w, int h, int transform, int xd, int yd, int anchor) {
    if (img == null) throw new NullPointerException();
    if (transform < 0 || transform > 7) throw new IllegalArgumentException();
    if (w < 0 || h < 0 || xs < 0 || ys < 0 || xs + w > img.w || ys + h > img.h) throw new IllegalArgumentException();
    int dw = transform >= 4 ? h : w, dh = transform >= 4 ? w : h;
    if ((anchor & HCENTER) != 0) xd -= dw / 2; else if ((anchor & RIGHT) != 0) xd -= dw;
    if ((anchor & VCENTER) != 0) yd -= dh / 2; else if ((anchor & BOTTOM) != 0) yd -= dh;
    blit0(px, sw, sh, cx0, cy0, cx1, cy1, img.data, img.w, img.h, xs, ys, w, h, transform, xd + tx, yd + ty, !img.mutable);
  }
  public void drawRGB(int[] rgb, int off, int scan, int x, int y, int w, int h, boolean processAlpha) {
    if (rgb == null) throw new NullPointerException();
    if (w <= 0 || h <= 0) return;
    // 1.4.3: directo en nativo (antes: matriz temporal w*h y un bucle Java por píxel en cada llamada)
    rgb0(px, sw, sh, cx0, cy0, cx1, cy1, rgb, off, scan, x + tx, y + ty, w, h, processAlpha);
  }
  public void copyArea(int xs, int ys, int w, int h, int xd, int yd, int anchor) {
    if ((anchor & HCENTER) != 0) xd -= w / 2; else if ((anchor & RIGHT) != 0) xd -= w;
    if ((anchor & VCENTER) != 0) yd -= h / 2; else if ((anchor & BOTTOM) != 0) yd -= h;
    if (w > 0 && h > 0) copy0(px, sw, sh, cx0, cy0, cx1, cy1, xs + tx, ys + ty, w, h, xd + tx, yd + ty);
  }
  // --- nativos
  static native void rgb0(int[] dst, int dw, int dh, int cx0, int cy0, int cx1, int cy1, int[] src, int off, int scan, int x, int y, int w, int h, boolean alpha);
  static native void copy0(int[] px, int w, int h, int cx0, int cy0, int cx1, int cy1, int xs, int ys, int rw, int rh, int xd, int yd);
  static native void clear0(int[] px, int argb);
  static native void fillRect0(int[] px, int w, int h, int cx0, int cy0, int cx1, int cy1, int x, int y, int rw, int rh, int argb);
  static native void drawLine0(int[] px, int w, int h, int cx0, int cy0, int cx1, int cy1, int x0, int y0, int x1, int y1, int argb, int dotted);
  static native void fillArc0(int[] px, int w, int h, int cx0, int cy0, int cx1, int cy1, int x, int y, int rw, int rh, int start, int arc, int argb);
  static native void fillTri0(int[] px, int w, int h, int cx0, int cy0, int cx1, int cy1, int x1, int y1, int x2, int y2, int x3, int y3, int argb);
  static native void drawString0(int[] px, int w, int h, int cx0, int cy0, int cx1, int cy1, String s, int x, int y, int argb, int scale, int bold);
  static native void blit0(int[] dst, int dw, int dh, int cx0, int cy0, int cx1, int cy1, int[] src, int sw, int sh, int sx, int sy, int rw, int rh, int transform, int dx, int dy, boolean alpha);
}
