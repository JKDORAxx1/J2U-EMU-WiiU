import os
SRC='src'
def w(path, text):
    p=os.path.join(SRC,path+'.java'); os.makedirs(os.path.dirname(p),exist_ok=True); open(p,'w').write(text)
L='javax/microedition/lcdui/'

w('javax/microedition/midlet/MIDletStateChangeException', 'package javax.microedition.midlet;\npublic class MIDletStateChangeException extends Exception {\n  public MIDletStateChangeException() { super(); }\n  public MIDletStateChangeException(String m) { super(m); }\n}\n')
w('javax/microedition/midlet/MIDlet', r'''package javax.microedition.midlet;
public abstract class MIDlet {
  protected MIDlet() {}
  protected abstract void startApp() throws MIDletStateChangeException;
  protected abstract void pauseApp();
  protected abstract void destroyApp(boolean unconditional) throws MIDletStateChangeException;
  public final void notifyDestroyed() { exit0(); }
  public final void notifyPaused() {}
  public final void resumeRequest() {}
  public final String getAppProperty(String key) { return prop0(key); }
  public final boolean platformRequest(String url) throws javax.microedition.io.ConnectionNotFoundException { return false; }
  public final int checkPermission(String p) { return 1; }
  private static native void exit0();
  private static native String prop0(String key);
}
''')
w('javax/microedition/io/ConnectionNotFoundException','package javax.microedition.io;\npublic class ConnectionNotFoundException extends java.io.IOException {\n  public ConnectionNotFoundException() { super(); }\n  public ConnectionNotFoundException(String m) { super(m); }\n}\n')

w(L+'Command', r'''package javax.microedition.lcdui;
public class Command {
  public static final int SCREEN = 1, BACK = 2, CANCEL = 3, OK = 4, HELP = 5, STOP = 6, EXIT = 7, ITEM = 8;
  private String label, longLabel; private int type, priority;
  public Command(String label, int type, int priority) { this(label, null, type, priority); }
  public Command(String label, String longLabel, int type, int priority) { this.label = label; this.longLabel = longLabel; this.type = type; this.priority = priority; }
  public String getLabel() { return label; }
  public String getLongLabel() { return longLabel; }
  public int getCommandType() { return type; }
  public int getPriority() { return priority; }
}
''')
w(L+'CommandListener','package javax.microedition.lcdui;\npublic interface CommandListener { void commandAction(Command c, Displayable d); }\n')
w(L+'Displayable', r'''package javax.microedition.lcdui;
import java.util.Vector;
public abstract class Displayable {
  Vector commands = new Vector();
  CommandListener listener;
  String title;
  public int getWidth() { return Display.width0(); }
  public int getHeight() { return Display.height0(); }
  public void setTitle(String t) { title = t; }
  public String getTitle() { return title; }
  public void addCommand(Command c) {
    if (c == null || commands.contains(c)) return;
    int i = 0;
    while (i < commands.size() && ((Command) commands.elementAt(i)).getPriority() <= c.getPriority()) i++;
    commands.insertElementAt(c, i);
  }
  public void removeCommand(Command c) { commands.removeElement(c); }
  public void setCommandListener(CommandListener l) { listener = l; }
  public boolean isShown() { return Display.getCurrent0() == this; }
  protected void sizeChanged(int w, int h) {}
  void showNotify0() {}
  void hideNotify0() {}
}
''')
w(L+'Font', r'''package javax.microedition.lcdui;
public final class Font {
  public static final int FACE_SYSTEM = 0, FACE_MONOSPACE = 32, FACE_PROPORTIONAL = 64;
  public static final int STYLE_PLAIN = 0, STYLE_BOLD = 1, STYLE_ITALIC = 2, STYLE_UNDERLINED = 4;
  public static final int SIZE_MEDIUM = 0, SIZE_SMALL = 8, SIZE_LARGE = 16;
  public static final int FONT_STATIC_TEXT = 0, FONT_INPUT_TEXT = 1;
  private int face, style, size;
  private static Font def = new Font(0, 0, 0);
  private Font(int f, int st, int sz) { face = f; style = st; size = sz; }
  public static Font getDefaultFont() { return def; }
  public static Font getFont(int fontSpecifier) { return def; }
  public static Font getFont(int face, int style, int size) { return new Font(face, style, size); }
  public int getFace() { return face; }
  public int getStyle() { return style; }
  public int getSize() { return size; }
  public boolean isPlain() { return style == 0; }
  public boolean isBold() { return (style & 1) != 0; }
  public boolean isItalic() { return (style & 2) != 0; }
  public boolean isUnderlined() { return (style & 4) != 0; }
  int scale() { return size == SIZE_LARGE ? 2 : 1; }
  int advance() { return 6 * scale() + (isBold() ? 1 : 0); }
  public int getHeight() { return 12 * scale(); }
  public int getBaselinePosition() { return 9 * scale(); }
  public int stringWidth(String s) { return s.length() * advance(); }
  public int charWidth(char c) { return advance(); }
  public int charsWidth(char[] c, int off, int len) { return len * advance(); }
  public int substringWidth(String s, int off, int len) { return len * advance(); }
}
''')
w(L+'Image', r'''package javax.microedition.lcdui;
import java.io.IOException;
import java.io.InputStream;
public class Image {
  int[] data; int w, h; boolean mutable;
  Image(int w, int h, boolean m) { this.w = w; this.h = h; mutable = m; data = new int[w * h]; }
  public static Image createImage(int w, int h) {
    if (w <= 0 || h <= 0) throw new IllegalArgumentException();
    Image i = new Image(w, h, true); Graphics.clear0(i.data, 0xFFFFFFFF); return i;
  }
  public static Image createImage(String name) throws IOException {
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
    for (int k = 0; k < w * h; k++) i.data[k] = alpha ? rgb[k] : (rgb[k] | 0xFF000000);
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
  private static native int[] decode0(byte[] b);
}
''')
w(L+'Graphics', r'''package javax.microedition.lcdui;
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
    blit0(px, sw, sh, cx0, cy0, cx1, cy1, img.data, img.w, img.h, 0, 0, img.w, img.h, 0, x + tx, y + ty, true);
  }
  public void drawRegion(Image img, int xs, int ys, int w, int h, int transform, int xd, int yd, int anchor) {
    if (img == null) throw new NullPointerException();
    if (transform < 0 || transform > 7) throw new IllegalArgumentException();
    if (w < 0 || h < 0 || xs < 0 || ys < 0 || xs + w > img.w || ys + h > img.h) throw new IllegalArgumentException();
    int dw = transform >= 4 ? h : w, dh = transform >= 4 ? w : h;
    if ((anchor & HCENTER) != 0) xd -= dw / 2; else if ((anchor & RIGHT) != 0) xd -= dw;
    if ((anchor & VCENTER) != 0) yd -= dh / 2; else if ((anchor & BOTTOM) != 0) yd -= dh;
    blit0(px, sw, sh, cx0, cy0, cx1, cy1, img.data, img.w, img.h, xs, ys, w, h, transform, xd + tx, yd + ty, true);
  }
  public void drawRGB(int[] rgb, int off, int scan, int x, int y, int w, int h, boolean processAlpha) {
    if (rgb == null) throw new NullPointerException();
    if (w <= 0 || h <= 0) return;
    int[] tmp = new int[w * h];
    for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) { int c = rgb[off + j * scan + i]; tmp[j * w + i] = processAlpha ? c : (c | 0xFF000000); }
    blit0(px, sw, sh, cx0, cy0, cx1, cy1, tmp, w, h, 0, 0, w, h, 0, x + tx, y + ty, true);
  }
  public void copyArea(int xs, int ys, int w, int h, int xd, int yd, int anchor) {
    int[] tmp = new int[w * h];
    blit0(tmp, w, h, 0, 0, w, h, px, sw, sh, xs + tx, ys + ty, w, h, 0, 0, 0, false);
    if ((anchor & HCENTER) != 0) xd -= w / 2; else if ((anchor & RIGHT) != 0) xd -= w;
    if ((anchor & VCENTER) != 0) yd -= h / 2; else if ((anchor & BOTTOM) != 0) yd -= h;
    blit0(px, sw, sh, cx0, cy0, cx1, cy1, tmp, w, h, 0, 0, w, h, 0, xd + tx, yd + ty, false);
  }
  // --- nativos
  static native void clear0(int[] px, int argb);
  static native void fillRect0(int[] px, int w, int h, int cx0, int cy0, int cx1, int cy1, int x, int y, int rw, int rh, int argb);
  static native void drawLine0(int[] px, int w, int h, int cx0, int cy0, int cx1, int cy1, int x0, int y0, int x1, int y1, int argb, int dotted);
  static native void fillArc0(int[] px, int w, int h, int cx0, int cy0, int cx1, int cy1, int x, int y, int rw, int rh, int start, int arc, int argb);
  static native void fillTri0(int[] px, int w, int h, int cx0, int cy0, int cx1, int cy1, int x1, int y1, int x2, int y2, int x3, int y3, int argb);
  static native void drawString0(int[] px, int w, int h, int cx0, int cy0, int cx1, int cy1, String s, int x, int y, int argb, int scale, int bold);
  static native void blit0(int[] dst, int dw, int dh, int cx0, int cy0, int cx1, int cy1, int[] src, int sw, int sh, int sx, int sy, int rw, int rh, int transform, int dx, int dy, boolean alpha);
}
''')
w(L+'Canvas', r'''package javax.microedition.lcdui;
public abstract class Canvas extends Displayable {
  public static final int UP = 1, LEFT = 2, RIGHT = 5, DOWN = 6, FIRE = 8, GAME_A = 9, GAME_B = 10, GAME_C = 11, GAME_D = 12;
  public static final int KEY_NUM0 = 48, KEY_NUM1 = 49, KEY_NUM2 = 50, KEY_NUM3 = 51, KEY_NUM4 = 52, KEY_NUM5 = 53, KEY_NUM6 = 54, KEY_NUM7 = 55, KEY_NUM8 = 56, KEY_NUM9 = 57, KEY_STAR = 42, KEY_POUND = 35;
  public int _keyBits, _latched;      // estado de teclas para GameCanvas
  public boolean _suppress;
  protected Canvas() {}
  protected abstract void paint(Graphics g);
  public void repaint() { Display.requestRepaint(); }
  public void repaint(int x, int y, int w, int h) { Display.requestRepaint(); }
  public final void serviceRepaints() { Display.servicePaint(); }
  public void setFullScreenMode(boolean m) {}
  public boolean hasPointerEvents() { return true; }
  public boolean hasPointerMotionEvents() { return true; }
  public boolean hasRepeatEvents() { return true; }
  public boolean isDoubleBuffered() { return true; }
  protected void keyPressed(int k) {}
  protected void keyReleased(int k) {}
  protected void keyRepeated(int k) {}
  protected void pointerPressed(int x, int y) {}
  protected void pointerReleased(int x, int y) {}
  protected void pointerDragged(int x, int y) {}
  protected void showNotify() {}
  protected void hideNotify() {}
  void showNotify0() { showNotify(); }
  void hideNotify0() { hideNotify(); }
  public int getGameAction(int k) {
    switch (k) {
      case -1: case KEY_NUM2: return UP;
      case -2: case KEY_NUM8: return DOWN;
      case -3: case KEY_NUM4: return LEFT;
      case -4: case KEY_NUM6: return RIGHT;
      case -5: case KEY_NUM5: return FIRE;
      case KEY_NUM1: return GAME_A;
      case KEY_NUM3: return GAME_B;
      case KEY_NUM7: return GAME_C;
      case KEY_NUM9: return GAME_D;
    }
    return 0;
  }
  public int getKeyCode(int a) {
    switch (a) { case UP: return -1; case DOWN: return -2; case LEFT: return -3; case RIGHT: return -4; case FIRE: return -5;
      case GAME_A: return KEY_NUM1; case GAME_B: return KEY_NUM3; case GAME_C: return KEY_NUM7; case GAME_D: return KEY_NUM9; }
    throw new IllegalArgumentException("Invalid game action");
  }
  public String getKeyName(int k) {
    if (k >= 32 && k < 127) return String.valueOf((char) k);
    switch (k) { case -1: return "UP"; case -2: return "DOWN"; case -3: return "LEFT"; case -4: return "RIGHT"; case -5: return "SELECT"; case -6: return "SOFT1"; case -7: return "SOFT2"; }
    return "KEY" + k;
  }
  void bitsFor(int type, int k) {
    int a = getGameAction(k); int bit = 0;
    switch (a) { case UP: bit = 1 << 1; break; case LEFT: bit = 1 << 2; break; case RIGHT: bit = 1 << 5; break; case DOWN: bit = 1 << 6; break;
      case FIRE: bit = 1 << 8; break; case GAME_A: bit = 1 << 9; break; case GAME_B: bit = 1 << 10; break; case GAME_C: bit = 1 << 11; break; case GAME_D: bit = 1 << 12; break; }
    if (type == 1) { _keyBits |= bit; _latched |= bit; } else if (type == 2) _keyBits &= ~bit;
  }
}
''')
w(L+'Display', r'''package javax.microedition.lcdui;
import java.util.Vector;
import javax.microedition.midlet.MIDlet;
public class Display {
  public static final int COLOR_BACKGROUND = 0, COLOR_FOREGROUND = 1, COLOR_HIGHLIGHTED_BACKGROUND = 2, COLOR_HIGHLIGHTED_FOREGROUND = 3, COLOR_BORDER = 4, COLOR_HIGHLIGHTED_BORDER = 5;
  public static final int LIST_ELEMENT = 1, CHOICE_GROUP_ELEMENT = 2, ALERT = 3;
  private static Display inst;
  private static Displayable current;
  private static Image screen;
  private static Graphics screenG;
  private static boolean repaintPending;
  private static Vector serial = new Vector();
  private static boolean started;
  private Display() {}
  public static synchronized Display getDisplay(MIDlet m) {
    if (inst == null) { inst = new Display(); }
    if (!started) {
      started = true;
      Thread t = new Thread(new Runnable() { public void run() { loop(); } }, "EventDispatcher");
      t.start();
    }
    return inst;
  }
  static Displayable getCurrent0() { return current; }
  public Displayable getCurrent() { return current; }
  public void setCurrent(Displayable d) {
    if (d == current) return;
    Displayable old = current;
    if (old != null) old.hideNotify0();
    current = d;
    if (d != null) { d.showNotify0(); requestRepaint(); }
  }
  public void setCurrent(Alert a, Displayable next) { setCurrent(next); }
  public boolean isColor() { return true; }
  public int numColors() { return 16777216; }
  public int numAlphaLevels() { return 256; }
  public int getColor(int c) { return c == COLOR_BACKGROUND ? 0xFFFFFF : 0; }
  public int getBorderStyle(boolean h) { return 0; }
  public void callSerially(Runnable r) { synchronized (serial) { serial.addElement(r); } }
  public boolean flashBacklight(int d) { return false; }
  public boolean vibrate(int d) { return false; }
  public int getBestImageWidth(int t) { return 32; }
  public int getBestImageHeight(int t) { return 32; }
  static native int width0();
  static native int height0();
  private static native int[] poll0();
  private static native void flush0(int[] px, int w, int h);
  static void requestRepaint() { repaintPending = true; }
  static void servicePaint() { doPaint(); }
  private static void ensureScreen() {
    int w = width0(), h = height0();
    if (screen == null || screen.w != w || screen.h != h) {
      screen = Image.createImage(w, h); screenG = screen.getGraphics();
      if (current != null) current.sizeChanged(w, h);
    }
  }
  public static synchronized Graphics screenGraphics() { ensureScreen(); screenG.reset(); return screenG; }
  public static void flushScreen() { if (screen != null) flush0(screen.data, screen.w, screen.h); }
  private static synchronized void doPaint() {
    Displayable d = current;
    repaintPending = false;
    if (!(d instanceof Canvas)) return;
    ensureScreen(); screenG.reset();
    try { ((CanvasAccess) null == null ? d : d).getClass(); ((CanvasPaint) new CanvasPaint()).paint((Canvas) d, screenG); }
    catch (Throwable t) { System.err.println("paint: " + t); }
    flush0(screen.data, screen.w, screen.h);
  }
  private static class CanvasAccess {}
  private static class CanvasPaint extends Canvas {
    protected void paint(Graphics g) {}
    void paint(Canvas c, Graphics g) { c.paintHook(g); }
  }
  private static void loop() {
    for (;;) {
      int[] ev = poll0();
      if (ev != null) { try { dispatch(ev); } catch (Throwable t) { System.err.println("event: " + t); } continue; }
      Runnable r = null;
      synchronized (serial) { if (serial.size() > 0) { r = (Runnable) serial.elementAt(0); serial.removeElementAt(0); } }
      if (r != null) { try { r.run(); } catch (Throwable t) { System.err.println("callSerially: " + t); } continue; }
      if (repaintPending) { doPaint(); continue; }
      try { Thread.sleep(2); } catch (InterruptedException e) {}
    }
  }
  private static void dispatch(int[] ev) {
    Displayable d = current;
    int type = ev[0];
    if (type == 7) { return; }
    if (type == 11) { requestRepaint(); return; }
    if (!(d instanceof Canvas)) return;
    Canvas c = (Canvas) d;
    if (type >= 1 && type <= 3) {
      int k = ev[1];
      c.bitsFor(type, k);
      if ((k == -6 || k == -7) && c.commands.size() > 0 && c.listener != null) {
        if (type == 1) { int idx = k == -6 ? 0 : c.commands.size() - 1; c.listener.commandAction((Command) c.commands.elementAt(idx), c); }
        return;
      }
      if (c._suppress) return;
      if (type == 1) c.keyPressed(k); else if (type == 2) c.keyReleased(k); else c.keyRepeated(k);
    } else if (type == 4) c.pointerPressed(ev[1], ev[2]);
    else if (type == 5) c.pointerReleased(ev[1], ev[2]);
    else if (type == 6) c.pointerDragged(ev[1], ev[2]);
    else if (type == 8) c.hideNotify0();
    else if (type == 9) { c.showNotify0(); requestRepaint(); }
  }
}
''')
# Canvas necesita paintHook (acceso a paint protegido desde Display)
s=open('src/'+L+'Canvas.java').read()
s=s.replace("  protected abstract void paint(Graphics g);","  protected abstract void paint(Graphics g);\n  void paintHook(Graphics g) { paint(g); }")
open('src/'+L+'Canvas.java','w').write(s)
# Simplificar doPaint: llamar directamente al hook (mismo paquete)
s=open('src/'+L+'Display.java').read()
a=s.index("    try { ((CanvasAccess)"); b=s.index("    flush0(screen.data, screen.w, screen.h);\n  }\n  private static class CanvasAccess")
s=s[:a]+"    try { ((Canvas) d).paintHook(screenG); }\n    catch (Throwable t) { System.err.println(\"paint: \" + t); }\n"+s[b:]
c0=s.index("  private static class CanvasAccess {}"); c1=s.index("  private static void loop()")
s=s[:c0]+s[c1:]
open('src/'+L+'Display.java','w').write(s)
w(L+'Alert', 'package javax.microedition.lcdui;\npublic class Alert extends Displayable {\n  private String text; private int timeout = 2000;\n  public Alert(String title) { this.title = title; }\n  public Alert(String title, String text, Image img, AlertType type) { this.title = title; this.text = text; }\n  public String getString() { return text; }\n  public void setString(String s) { text = s; }\n  public int getDefaultTimeout() { return 2000; }\n  public void setTimeout(int t) { timeout = t; }\n  public int getTimeout() { return timeout; }\n}\n')
w(L+'AlertType', 'package javax.microedition.lcdui;\npublic class AlertType {\n  public static final AlertType INFO = new AlertType(), WARNING = new AlertType(), ERROR = new AlertType(), ALARM = new AlertType(), CONFIRMATION = new AlertType();\n  protected AlertType() {}\n  public boolean playSound(Display d) { return false; }\n}\n')

# ---------------- game API
G='javax/microedition/lcdui/game/'
w(G+'GameCanvas', r'''package javax.microedition.lcdui.game;
import javax.microedition.lcdui.*;
public abstract class GameCanvas extends Canvas {
  public static final int UP_PRESSED = 1 << 1, DOWN_PRESSED = 1 << 6, LEFT_PRESSED = 1 << 2, RIGHT_PRESSED = 1 << 5, FIRE_PRESSED = 1 << 8,
      GAME_A_PRESSED = 1 << 9, GAME_B_PRESSED = 1 << 10, GAME_C_PRESSED = 1 << 11, GAME_D_PRESSED = 1 << 12;
  private Image buffer; private Graphics bg;
  protected GameCanvas(boolean suppressKeyEvents) { _suppress = suppressKeyEvents; }
  private void ensure() { int w = getWidth(), h = getHeight(); if (buffer == null || buffer.getWidth() != w || buffer.getHeight() != h) { buffer = Image.createImage(w, h); bg = buffer.getGraphics(); bg.setColor(0xFFFFFF); bg.fillRect(0, 0, w, h); bg.setColor(0); } }
  protected Graphics getGraphics() { ensure(); return bg; }
  public void flushGraphics() { ensure(); Graphics g = Display.screenGraphics(); g.drawImage(buffer, 0, 0, 0); Display.flushScreen(); }
  public void flushGraphics(int x, int y, int w, int h) { flushGraphics(); }
  public int getKeyStates() { int r = _keyBits | _latched; _latched = _keyBits; return r; }
  public void paint(Graphics g) { ensure(); g.drawImage(buffer, 0, 0, 0); }
}
''')
w(G+'Layer', r'''package javax.microedition.lcdui.game;
import javax.microedition.lcdui.Graphics;
public abstract class Layer {
  int x, y, width, height; boolean visible = true;
  Layer(int w, int h) { width = w; height = h; }
  public void setPosition(int x, int y) { this.x = x; this.y = y; }
  public void move(int dx, int dy) { x += dx; y += dy; }
  public final int getX() { return x; }
  public final int getY() { return y; }
  public final int getWidth() { return width; }
  public final int getHeight() { return height; }
  public void setVisible(boolean v) { visible = v; }
  public final boolean isVisible() { return visible; }
  public abstract void paint(Graphics g);
}
''')
w(G+'LayerManager', r'''package javax.microedition.lcdui.game;
import javax.microedition.lcdui.Graphics;
import java.util.Vector;
public class LayerManager {
  private Vector layers = new Vector(); private int vx, vy, vw = 0x7fffffff, vh = 0x7fffffff;
  public LayerManager() {}
  public void append(Layer l) { layers.removeElement(l); layers.addElement(l); }
  public void insert(Layer l, int i) { layers.removeElement(l); layers.insertElementAt(l, i); }
  public Layer getLayerAt(int i) { return (Layer) layers.elementAt(i); }
  public int getSize() { return layers.size(); }
  public void remove(Layer l) { layers.removeElement(l); }
  public void setViewWindow(int x, int y, int w, int h) { if (w < 0 || h < 0) throw new IllegalArgumentException(); vx = x; vy = y; vw = w; vh = h; }
  public void paint(Graphics g, int x, int y) {
    int cx = g.getClipX(), cy = g.getClipY(), cw = g.getClipWidth(), ch = g.getClipHeight();
    g.translate(x - vx, y - vy);
    g.clipRect(vx, vy, vw, vh);
    for (int i = layers.size() - 1; i >= 0; i--) { Layer l = (Layer) layers.elementAt(i); if (l.visible) l.paint(g); }
    g.translate(vx - x, vy - y);
    g.setClip(cx, cy, cw, ch);
  }
}
''')
w(G+'TiledLayer', r'''package javax.microedition.lcdui.game;
import javax.microedition.lcdui.*;
public class TiledLayer extends Layer {
  int cols, rows, tw, th; Image img; int[][] cells; int[] anim = new int[4]; int animCount; int tileCount;
  public TiledLayer(int cols, int rows, Image img, int tw, int th) {
    super(cols * tw, rows * th);
    if (cols < 1 || rows < 1 || tw < 1 || th < 1) throw new IllegalArgumentException();
    this.cols = cols; this.rows = rows; cells = new int[rows][cols];
    setStaticTileSet(img, tw, th);
  }
  public void setStaticTileSet(Image img, int tw, int th) {
    if (tw < 1 || th < 1 || img.getWidth() % tw != 0 || img.getHeight() % th != 0) throw new IllegalArgumentException();
    this.img = img; this.tw = tw; this.th = th; width = cols * tw; height = rows * th;
    tileCount = (img.getWidth() / tw) * (img.getHeight() / th);
  }
  public int createAnimatedTile(int idx) {
    if (idx < 0 || idx > tileCount) throw new IndexOutOfBoundsException();
    if (animCount == anim.length) { int[] n = new int[animCount * 2]; System.arraycopy(anim, 0, n, 0, animCount); anim = n; }
    anim[animCount] = idx; return -(++animCount);
  }
  public void setAnimatedTile(int at, int idx) { at = -at - 1; if (at < 0 || at >= animCount || idx < 0 || idx > tileCount) throw new IndexOutOfBoundsException(); anim[at] = idx; }
  public int getAnimatedTile(int at) { at = -at - 1; if (at < 0 || at >= animCount) throw new IndexOutOfBoundsException(); return anim[at]; }
  public void setCell(int c, int r, int t) {
    if (c < 0 || c >= cols || r < 0 || r >= rows) throw new IndexOutOfBoundsException();
    if (t > tileCount || -t > animCount) throw new IndexOutOfBoundsException();
    cells[r][c] = t;
  }
  public int getCell(int c, int r) { if (c < 0 || c >= cols || r < 0 || r >= rows) throw new IndexOutOfBoundsException(); return cells[r][c]; }
  public void fillCells(int c, int r, int nc, int nr, int t) {
    if (nc < 0 || nr < 0 || c < 0 || r < 0 || c + nc > cols || r + nr > rows) throw new IllegalArgumentException();
    for (int j = r; j < r + nr; j++) for (int i = c; i < c + nc; i++) setCell(i, j, t);
  }
  public final int getCellWidth() { return tw; }
  public final int getCellHeight() { return th; }
  public final int getColumns() { return cols; }
  public final int getRows() { return rows; }
  public final void paint(Graphics g) {
    if (!visible) return;
    int perRow = img.getWidth() / tw;
    int cx = g.getClipX(), cy = g.getClipY(), cw = g.getClipWidth(), ch = g.getClipHeight();
    int c0 = Math.max(0, (cx - x) / tw), c1 = Math.min(cols, (cx + cw - x + tw - 1) / tw);
    int r0 = Math.max(0, (cy - y) / th), r1 = Math.min(rows, (cy + ch - y + th - 1) / th);
    for (int r = r0; r < r1; r++) for (int c = c0; c < c1; c++) {
      int t = cells[r][c];
      if (t == 0) continue;
      if (t < 0) t = anim[-t - 1];
      if (t == 0) continue;
      t--;
      g.drawRegion(img, (t % perRow) * tw, (t / perRow) * th, tw, th, Sprite.TRANS_NONE, x + c * tw, y + r * th, Graphics.TOP | Graphics.LEFT);
    }
  }
}
''')
w(G+'Sprite', r'''package javax.microedition.lcdui.game;
import javax.microedition.lcdui.*;
public class Sprite extends Layer {
  public static final int TRANS_NONE = 0, TRANS_ROT90 = 5, TRANS_ROT180 = 3, TRANS_ROT270 = 6, TRANS_MIRROR = 2, TRANS_MIRROR_ROT90 = 7, TRANS_MIRROR_ROT180 = 1, TRANS_MIRROR_ROT270 = 4;
  private Image img; private int fw, fh, frames, cols; private int[] seq; private int seqIdx, transform;
  private int refX, refY, cx, cy, cw, ch;
  public Sprite(Image i) { super(i.getWidth(), i.getHeight()); init(i, i.getWidth(), i.getHeight()); }
  public Sprite(Image i, int fw, int fh) {
    super(fw, fh);
    if (fw < 1 || fh < 1 || i.getWidth() % fw != 0 || i.getHeight() % fh != 0) throw new IllegalArgumentException();
    init(i, fw, fh);
  }
  public Sprite(Sprite s) {
    super(s.width, s.height);
    img = s.img; fw = s.fw; fh = s.fh; frames = s.frames; cols = s.cols; seq = new int[s.seq.length]; System.arraycopy(s.seq, 0, seq, 0, seq.length);
    seqIdx = s.seqIdx; transform = s.transform; refX = s.refX; refY = s.refY; cx = s.cx; cy = s.cy; cw = s.cw; ch = s.ch; x = s.x; y = s.y; visible = s.visible;
  }
  private void init(Image i, int fw, int fh) {
    img = i; this.fw = fw; this.fh = fh; cols = i.getWidth() / fw; frames = cols * (i.getHeight() / fh);
    seq = new int[frames]; for (int k = 0; k < frames; k++) seq[k] = k;
    seqIdx = 0; transform = 0; refX = 0; refY = 0; cx = 0; cy = 0; cw = fw; ch = fh; width = fw; height = fh;
  }
  public void setImage(Image i, int fw, int fh) {
    if (fw < 1 || fh < 1 || i.getWidth() % fw != 0 || i.getHeight() % fh != 0) throw new IllegalArgumentException();
    int oldFrames = frames, ow = fw, oh = fh;
    int nf = (i.getWidth() / fw) * (i.getHeight() / fh);
    int keepW = this.fw, keepH = this.fh;
    img = i; this.fw = fw; this.fh = fh; cols = i.getWidth() / fw; frames = nf;
    if (nf < oldFrames) { seq = new int[nf]; for (int k = 0; k < nf; k++) seq[k] = k; seqIdx = 0; }
    else if (nf != oldFrames) { seq = new int[nf]; for (int k = 0; k < nf; k++) seq[k] = k; seqIdx = 0; }
    if (keepW != fw || keepH != fh) { cx = 0; cy = 0; cw = fw; ch = fh; refX = 0; refY = 0; }
    applySize();
  }
  private void applySize() { width = transform >= 4 ? fh : fw; height = transform >= 4 ? fw : fh; }
  public void defineReferencePixel(int rx, int ry) { refX = rx; refY = ry; }
  public void setRefPixelPosition(int px, int py) { int[] r = refInTransformed(); x = px - r[0]; y = py - r[1]; }
  public int getRefPixelX() { return x + refInTransformed()[0]; }
  public int getRefPixelY() { return y + refInTransformed()[1]; }
  private int[] pt(int px, int py, int t) {
    int nx, ny;
    switch (t) {
      case TRANS_MIRROR: nx = fw - 1 - px; ny = py; break;
      case TRANS_MIRROR_ROT180: nx = px; ny = fh - 1 - py; break;
      case TRANS_ROT180: nx = fw - 1 - px; ny = fh - 1 - py; break;
      case TRANS_ROT90: nx = fh - 1 - py; ny = px; break;
      case TRANS_ROT270: nx = py; ny = fw - 1 - px; break;
      case TRANS_MIRROR_ROT90: nx = fh - 1 - py; ny = fw - 1 - px; break;
      case TRANS_MIRROR_ROT270: nx = py; ny = px; break;
      default: nx = px; ny = py;
    }
    return new int[] { nx, ny };
  }
  private int[] refInTransformed() { return pt(refX, refY, transform); }
  public void setFrame(int f) { if (f < 0 || f >= seq.length) throw new IndexOutOfBoundsException(); seqIdx = f; }
  public final int getFrame() { return seqIdx; }
  public int getRawFrameCount() { return frames; }
  public int getFrameSequenceLength() { return seq.length; }
  public void nextFrame() { seqIdx = (seqIdx + 1) % seq.length; }
  public void prevFrame() { seqIdx = (seqIdx + seq.length - 1) % seq.length; }
  public void setFrameSequence(int[] s) {
    if (s == null) { seq = new int[frames]; for (int k = 0; k < frames; k++) seq[k] = k; seqIdx = 0; return; }
    if (s.length < 1) throw new IllegalArgumentException();
    for (int k = 0; k < s.length; k++) if (s[k] < 0 || s[k] >= frames) throw new ArrayIndexOutOfBoundsException();
    seq = new int[s.length]; System.arraycopy(s, 0, seq, 0, s.length); seqIdx = 0;
  }
  public void setTransform(int t) {
    if (t < 0 || t > 7) throw new IllegalArgumentException();
    int[] before = refInTransformed(); int rx = x + before[0], ry = y + before[1];
    transform = t; applySize();
    int[] after = refInTransformed(); x = rx - after[0]; y = ry - after[1];
  }
  public void defineCollisionRectangle(int x, int y, int w, int h) { if (w < 0 || h < 0) throw new IllegalArgumentException(); cx = x; cy = y; cw = w; ch = h; }
  private int[] collRect() {   // en coordenadas de pantalla, con la transformación aplicada
    int[] a = pt(cx, cy, transform), b = pt(cx + cw - 1, cy + ch - 1, transform);
    int x0 = Math.min(a[0], b[0]), y0 = Math.min(a[1], b[1]), x1 = Math.max(a[0], b[0]), y1 = Math.max(a[1], b[1]);
    return new int[] { x + x0, y + y0, x1 - x0 + 1, y1 - y0 + 1 };
  }
  private boolean opaque(int sx, int sy) {   // sx,sy: píxel de pantalla relativo al sprite transformado
    int[] src = inverse(sx, sy);
    if (src == null) return false;
    int f = seq[seqIdx];
    int ix = (f % cols) * fw + src[0], iy = (f / cols) * fh + src[1];
    int[] one = new int[1];
    img.getRGB(one, 0, 1, ix, iy, 1, 1);
    return (one[0] >>> 24) != 0;
  }
  private int[] inverse(int tx, int ty) {
    int px, py;
    switch (transform) {
      case TRANS_MIRROR: px = fw - 1 - tx; py = ty; break;
      case TRANS_MIRROR_ROT180: px = tx; py = fh - 1 - ty; break;
      case TRANS_ROT180: px = fw - 1 - tx; py = fh - 1 - ty; break;
      case TRANS_ROT90: px = ty; py = fh - 1 - tx; break;
      case TRANS_ROT270: px = fw - 1 - ty; py = tx; break;
      case TRANS_MIRROR_ROT90: px = fw - 1 - ty; py = fh - 1 - tx; break;
      case TRANS_MIRROR_ROT270: px = ty; py = tx; break;
      default: px = tx; py = ty;
    }
    if (px < 0 || py < 0 || px >= fw || py >= fh) return null;
    return new int[] { px, py };
  }
  public final boolean collidesWith(Sprite s, boolean pixel) {
    if (!visible || !s.visible) return false;
    int[] a = collRect(), b = s.collRect();
    int x0 = Math.max(a[0], b[0]), y0 = Math.max(a[1], b[1]), x1 = Math.min(a[0] + a[2], b[0] + b[2]), y1 = Math.min(a[1] + a[3], b[1] + b[3]);
    if (x0 >= x1 || y0 >= y1) return false;
    if (!pixel) return true;
    for (int yy = y0; yy < y1; yy++) for (int xx = x0; xx < x1; xx++) if (opaque(xx - x, yy - y) && s.opaque(xx - s.x, yy - s.y)) return true;
    return false;
  }
  public final boolean collidesWith(TiledLayer t, boolean pixel) {
    if (!visible || !t.visible) return false;
    int[] a = collRect();
    int c0 = Math.max(0, (a[0] - t.x) / t.tw), c1 = Math.min(t.cols - 1, (a[0] + a[2] - 1 - t.x) / t.tw);
    int r0 = Math.max(0, (a[1] - t.y) / t.th), r1 = Math.min(t.rows - 1, (a[1] + a[3] - 1 - t.y) / t.th);
    for (int r = r0; r <= r1; r++) for (int c = c0; c <= c1; c++) {
      if (t.cells[r][c] == 0) continue;
      if (!pixel) return true;
      int tx0 = t.x + c * t.tw, ty0 = t.y + r * t.th;
      int x0 = Math.max(a[0], tx0), y0 = Math.max(a[1], ty0), x1 = Math.min(a[0] + a[2], tx0 + t.tw), y1 = Math.min(a[1] + a[3], ty0 + t.th);
      for (int yy = y0; yy < y1; yy++) for (int xx = x0; xx < x1; xx++) if (opaque(xx - x, yy - y)) return true;
    }
    return false;
  }
  public final boolean collidesWith(Image i, int ix, int iy, boolean pixel) {
    if (!visible) return false;
    int[] a = collRect();
    int x0 = Math.max(a[0], ix), y0 = Math.max(a[1], iy), x1 = Math.min(a[0] + a[2], ix + i.getWidth()), y1 = Math.min(a[1] + a[3], iy + i.getHeight());
    if (x0 >= x1 || y0 >= y1) return false;
    if (!pixel) return true;
    int[] one = new int[1];
    for (int yy = y0; yy < y1; yy++) for (int xx = x0; xx < x1; xx++) { i.getRGB(one, 0, 1, xx - ix, yy - iy, 1, 1); if ((one[0] >>> 24) != 0 && opaque(xx - x, yy - y)) return true; }
    return false;
  }
  public final void paint(Graphics g) {
    if (!visible) return;
    int f = seq[seqIdx];
    g.drawRegion(img, (f % cols) * fw, (f / cols) * fh, fw, fh, transform, x, y, Graphics.TOP | Graphics.LEFT);
  }
}
''')

# ---------------- RMS
R='javax/microedition/rms/'
for n,s in (('RecordStoreException','Exception'),('RecordStoreNotFoundException','RecordStoreException'),('RecordStoreFullException','RecordStoreException'),
            ('RecordStoreNotOpenException','RecordStoreException'),('InvalidRecordIDException','RecordStoreException')):
    w(R+n, f"package javax.microedition.rms;\npublic class {n} extends {s} {{\n  public {n}() {{ super(); }}\n  public {n}(String m) {{ super(m); }}\n}}\n")
w(R+'RecordFilter','package javax.microedition.rms;\npublic interface RecordFilter { boolean matches(byte[] candidate); }\n')
w(R+'RecordComparator','package javax.microedition.rms;\npublic interface RecordComparator { int PRECEDES = -1, EQUIVALENT = 0, FOLLOWS = 1; int compare(byte[] a, byte[] b); }\n')
w(R+'RecordListener','package javax.microedition.rms;\npublic interface RecordListener { void recordAdded(RecordStore s, int id); void recordChanged(RecordStore s, int id); void recordDeleted(RecordStore s, int id); }\n')
w(R+'RecordEnumeration', r'''package javax.microedition.rms;
public interface RecordEnumeration {
  int numRecords(); byte[] nextRecord() throws InvalidRecordIDException, RecordStoreNotOpenException, RecordStoreException;
  int nextRecordId() throws InvalidRecordIDException; byte[] previousRecord() throws InvalidRecordIDException, RecordStoreNotOpenException, RecordStoreException;
  int previousRecordId() throws InvalidRecordIDException; boolean hasNextElement(); boolean hasPreviousElement(); void reset(); void rebuild(); void keepUpdated(boolean k); boolean isKeptUpdated(); void destroy();
}
''')
w(R+'RecordStore', r'''package javax.microedition.rms;
import java.io.*;
import java.util.Vector;
public class RecordStore {
  public static final int AUTHMODE_PRIVATE = 0, AUTHMODE_ANY = 1;
  private String name; private Vector ids = new Vector(); private Vector data = new Vector();
  private int nextId = 1, version; private boolean open = true; private int openCount = 1;
  private static Vector stores = new Vector();
  private RecordStore(String n) { name = n; }
  private static native byte[] read0(String name);
  private static native boolean write0(String name, byte[] data);
  private static native boolean delete0(String name);
  private static native String[] list0();
  public static synchronized RecordStore openRecordStore(String name, boolean create) throws RecordStoreException {
    if (name == null || name.length() == 0 || name.length() > 32) throw new IllegalArgumentException("bad record store name");
    for (int i = 0; i < stores.size(); i++) { RecordStore s = (RecordStore) stores.elementAt(i); if (s.name.equals(name)) { s.openCount++; return s; } }
    byte[] raw = read0(name);
    RecordStore s = new RecordStore(name);
    if (raw == null) {
      if (!create) throw new RecordStoreNotFoundException(name);
      s.save();
    } else {
      try {
        DataInputStream in = new DataInputStream(new ByteArrayInputStream(raw));
        s.nextId = in.readInt(); s.version = in.readInt(); int n = in.readInt();
        for (int i = 0; i < n; i++) { int id = in.readInt(); int len = in.readInt(); byte[] b = new byte[len]; in.readFully(b); s.ids.addElement(new Integer(id)); s.data.addElement(b); }
      } catch (IOException e) { throw new RecordStoreException("corrupt store " + name); }
    }
    stores.addElement(s);
    return s;
  }
  public static RecordStore openRecordStore(String n, boolean c, int auth, boolean w) throws RecordStoreException { return openRecordStore(n, c); }
  private void save() throws RecordStoreException {
    try {
      ByteArrayOutputStream bo = new ByteArrayOutputStream(); DataOutputStream out = new DataOutputStream(bo);
      out.writeInt(nextId); out.writeInt(version); out.writeInt(ids.size());
      for (int i = 0; i < ids.size(); i++) { byte[] b = (byte[]) data.elementAt(i); out.writeInt(((Integer) ids.elementAt(i)).intValue()); out.writeInt(b.length); out.write(b, 0, b.length); }
      if (!write0(name, bo.toByteArray())) throw new RecordStoreFullException("cannot write " + name);
    } catch (IOException e) { throw new RecordStoreException(e.toString()); }
  }
  private void check() throws RecordStoreNotOpenException { if (!open) throw new RecordStoreNotOpenException(name); }
  private int indexOf(int id) throws InvalidRecordIDException { for (int i = 0; i < ids.size(); i++) if (((Integer) ids.elementAt(i)).intValue() == id) return i; throw new InvalidRecordIDException("" + id); }
  public synchronized void closeRecordStore() throws RecordStoreException {
    check();
    if (--openCount <= 0) { open = false; stores.removeElement(this); }
  }
  public static synchronized void deleteRecordStore(String name) throws RecordStoreException {
    for (int i = 0; i < stores.size(); i++) if (((RecordStore) stores.elementAt(i)).name.equals(name)) throw new RecordStoreException("store is open");
    if (read0(name) == null) throw new RecordStoreNotFoundException(name);
    delete0(name);
  }
  public static String[] listRecordStores() { String[] l = list0(); return l == null || l.length == 0 ? null : l; }
  public synchronized int addRecord(byte[] d, int off, int len) throws RecordStoreException {
    check();
    byte[] b = new byte[len]; if (d != null) System.arraycopy(d, off, b, 0, len);
    int id = nextId++; ids.addElement(new Integer(id)); data.addElement(b); version++; save(); return id;
  }
  public synchronized void deleteRecord(int id) throws RecordStoreException { check(); int i = indexOf(id); ids.removeElementAt(i); data.removeElementAt(i); version++; save(); }
  public synchronized byte[] getRecord(int id) throws RecordStoreException { check(); byte[] b = (byte[]) data.elementAt(indexOf(id)); byte[] r = new byte[b.length]; System.arraycopy(b, 0, r, 0, b.length); return r; }
  public synchronized int getRecord(int id, byte[] buf, int off) throws RecordStoreException { byte[] b = getRecord(id); if (buf.length - off < b.length) throw new ArrayIndexOutOfBoundsException(); System.arraycopy(b, 0, buf, off, b.length); return b.length; }
  public synchronized int getRecordSize(int id) throws RecordStoreException { check(); return ((byte[]) data.elementAt(indexOf(id))).length; }
  public synchronized void setRecord(int id, byte[] d, int off, int len) throws RecordStoreException {
    check(); int i = indexOf(id); byte[] b = new byte[len]; if (d != null) System.arraycopy(d, off, b, 0, len); data.setElementAt(b, i); version++; save();
  }
  public synchronized int getNumRecords() throws RecordStoreNotOpenException { check(); return ids.size(); }
  public synchronized int getNextRecordID() throws RecordStoreException { check(); return nextId; }
  public synchronized int getSize() throws RecordStoreNotOpenException { check(); int n = 12; for (int i = 0; i < data.size(); i++) n += 8 + ((byte[]) data.elementAt(i)).length; return n; }
  public int getSizeAvailable() throws RecordStoreNotOpenException { check(); return 4 * 1024 * 1024; }
  public String getName() throws RecordStoreNotOpenException { check(); return name; }
  public long getLastModified() throws RecordStoreNotOpenException { check(); return System.currentTimeMillis(); }
  public int getVersion() throws RecordStoreNotOpenException { check(); return version; }
  public void addRecordListener(RecordListener l) {}
  public void removeRecordListener(RecordListener l) {}
  public synchronized RecordEnumeration enumerateRecords(RecordFilter f, RecordComparator c, boolean keep) throws RecordStoreNotOpenException {
    check();
    final Vector rids = new Vector(), rdat = new Vector();
    for (int i = 0; i < ids.size(); i++) {
      byte[] b = (byte[]) data.elementAt(i);
      if (f != null && !f.matches(b)) continue;
      int pos = rids.size();
      if (c != null) { pos = 0; while (pos < rids.size() && c.compare((byte[]) rdat.elementAt(pos), b) <= 0) pos++; }
      rids.insertElementAt(ids.elementAt(i), pos); rdat.insertElementAt(b, pos);
    }
    final RecordStore self = this;
    return new RecordEnumeration() {
      int cur = 0;
      public int numRecords() { return rids.size(); }
      public byte[] nextRecord() throws RecordStoreException { if (cur >= rids.size()) throw new InvalidRecordIDException(); return self.getRecord(((Integer) rids.elementAt(cur++)).intValue()); }
      public int nextRecordId() throws InvalidRecordIDException { if (cur >= rids.size()) throw new InvalidRecordIDException(); return ((Integer) rids.elementAt(cur++)).intValue(); }
      public byte[] previousRecord() throws RecordStoreException { if (cur <= 0) throw new InvalidRecordIDException(); return self.getRecord(((Integer) rids.elementAt(--cur)).intValue()); }
      public int previousRecordId() throws InvalidRecordIDException { if (cur <= 0) throw new InvalidRecordIDException(); return ((Integer) rids.elementAt(--cur)).intValue(); }
      public boolean hasNextElement() { return cur < rids.size(); }
      public boolean hasPreviousElement() { return cur > 0; }
      public void reset() { cur = 0; }
      public void rebuild() {}
      public void keepUpdated(boolean k) {}
      public boolean isKeptUpdated() { return false; }
      public void destroy() {}
    };
  }
}
''')

# ---------------- audio (reproductor real: WAV, MIDI y tonos, ver source/audio.cpp)
M='javax/microedition/media/'
w(M+'MediaException','package javax.microedition.media;\npublic class MediaException extends Exception {\n  public MediaException() { super(); }\n  public MediaException(String m) { super(m); }\n}\n')
w(M+'Control','package javax.microedition.media;\npublic interface Control {}\n')
w(M+'PlayerListener','package javax.microedition.media;\npublic interface PlayerListener {\n  String STARTED = "started", STOPPED = "stopped", END_OF_MEDIA = "endOfMedia", CLOSED = "closed", ERROR = "error";\n  void playerUpdate(Player p, String event, Object data);\n}\n')
w(M+'Player', r'''package javax.microedition.media;
public interface Player {
  int CLOSED = 0, UNREALIZED = 100, REALIZED = 200, PREFETCHED = 300, STARTED = 400;
  long TIME_UNKNOWN = -1;
  void realize() throws MediaException; void prefetch() throws MediaException; void start() throws MediaException; void stop() throws MediaException;
  void deallocate(); void close(); int getState(); long getDuration(); long getMediaTime(); long setMediaTime(long t) throws MediaException;
  void setLoopCount(int c); String getContentType(); void addPlayerListener(PlayerListener l); void removePlayerListener(PlayerListener l);
  Control getControl(String type); Control[] getControls();
}
''')
w('javax/microedition/media/control/VolumeControl','package javax.microedition.media.control;\npublic interface VolumeControl extends javax.microedition.media.Control {\n  void setMute(boolean m); boolean isMuted(); int setLevel(int l); int getLevel();\n}\n')
w('javax/microedition/media/control/ToneControl', r'''package javax.microedition.media.control;
public interface ToneControl extends javax.microedition.media.Control {
  byte VERSION = -2, TEMPO = -3, RESOLUTION = -4, BLOCK_START = -5, BLOCK_END = -6, PLAY_BLOCK = -7, SET_VOLUME = -8, REPEAT = -9, C4 = 60, SILENCE = -1;
  void setSequence(byte[] sequence);
}
''')
w(M+'Sound', r'''package javax.microedition.media;
// Puente con el motor de audio nativo (source/audio.cpp). Los manejadores son enteros; 0 = no valido.
final class Sound {
  static native int open0(byte[] data);               // WAV o MIDI. 0 = formato no soportado
  static native int openTone0(byte[] seq);            // secuencia de ToneControl
  static native boolean play0(int h, int loops);      // false = el manejador ya no existe
  static native void stop0(int h);
  static native void close0(int h);
  static native void volume0(int h, int level);       // 0..100
  static native int state0(int h);                    // -1 invalido, 0 parado/terminado, 1 sonando
  static native long time0(int h);                    // microsegundos
  static native long duration0(int h);                // microsegundos, -1 = desconocida
  static native void seek0(int h, long us);
  static native void tone0(int note, int ms, int volume);
}
''')
w(M+'NativePlayer', r'''package javax.microedition.media;
import java.util.Vector;
import javax.microedition.media.control.VolumeControl;
// Reproductor respaldado por el motor nativo. Conserva los bytes originales: si el motor libera el recurso
// (demasiados reproductores abiertos) se vuelve a abrir al llamar a start().
class NativePlayer implements Player, VolumeControl {
  byte[] data; String type; int h; boolean tone;
  int state = UNREALIZED, loops = 1, level = 100; boolean muted;
  Vector listeners;
  NativePlayer(byte[] data, String type) { this.data = data; this.type = type; }

  synchronized boolean ensureOpen() {
    if (h != 0 && Sound.state0(h) >= 0) return true;
    h = 0;
    if (data == null) return false;
    h = tone ? Sound.openTone0(data) : Sound.open0(data);
    if (h != 0) Sound.volume0(h, muted ? 0 : level);
    return h != 0;
  }
  void checkOpen() { if (state == CLOSED) throw new IllegalStateException("Player cerrado"); }
  public void realize() throws MediaException { checkOpen(); if (state == UNREALIZED) state = REALIZED; }
  public void prefetch() throws MediaException {
    checkOpen();
    if (state == UNREALIZED) state = REALIZED;
    if (state == REALIZED) { if (!ensureOpen()) throw new MediaException("Formato de audio no soportado"); state = PREFETCHED; }
  }
  public void start() throws MediaException {
    checkOpen();
    if (state == STARTED) return;
    prefetch();
    if (!ensureOpen() || !Sound.play0(h, loops)) {
      h = 0;
      if (!ensureOpen() || !Sound.play0(h, loops)) throw new MediaException("No se pudo reproducir");
    }
    state = STARTED;
    if (listeners != null) Manager.register(this);
    fire(PlayerListener.STARTED, new Long(getMediaTime()));
  }
  public void stop() throws MediaException {
    checkOpen();
    if (state != STARTED) return;
    Sound.stop0(h);
    state = PREFETCHED;
    Manager.unregister(this);
    fire(PlayerListener.STOPPED, new Long(getMediaTime()));
  }
  public void deallocate() {
    if (state == CLOSED) return;
    if (state == STARTED) { try { stop(); } catch (MediaException e) {} }
    if (state == PREFETCHED) { if (h != 0) { Sound.close0(h); h = 0; } state = REALIZED; }
  }
  public void close() {
    if (state == CLOSED) return;
    if (state == STARTED) { Sound.stop0(h); Manager.unregister(this); }
    if (h != 0) { Sound.close0(h); h = 0; }
    state = CLOSED;
    fire(PlayerListener.CLOSED, null);
    listeners = null; data = null;
  }
  // Se llama desde getState() y desde el hilo de eventos: detecta que el motor termino de reproducir.
  void checkEnd() {
    boolean ended = false;
    synchronized (this) {
      if (state == STARTED && h != 0 && Sound.state0(h) == 0) { state = PREFETCHED; ended = true; }
    }
    if (ended) { Manager.unregister(this); fire(PlayerListener.END_OF_MEDIA, new Long(getDuration())); }
  }
  public int getState() { if (state == STARTED) checkEnd(); return state; }
  public long getDuration() { if (h == 0 || state == CLOSED) return TIME_UNKNOWN; long d = Sound.duration0(h); return d < 0 ? TIME_UNKNOWN : d; }
  public long getMediaTime() { return (h == 0 || state == CLOSED) ? 0 : Sound.time0(h); }
  public long setMediaTime(long t) throws MediaException {
    checkOpen();
    if (t < 0) throw new MediaException("Tiempo no valido");
    if (!ensureOpen()) throw new MediaException("Formato de audio no soportado");
    Sound.seek0(h, t);
    return Sound.time0(h);
  }
  public void setLoopCount(int c) {
    checkOpen();
    if (c == 0) throw new IllegalArgumentException("loopCount = 0");
    loops = c;
  }
  public String getContentType() { checkOpen(); return type; }
  public void addPlayerListener(PlayerListener l) {
    checkOpen();
    if (l == null) return;
    if (listeners == null) listeners = new Vector();
    if (!listeners.contains(l)) listeners.addElement(l);
    if (state == STARTED) Manager.register(this);
    Manager.startPoller();
  }
  public void removePlayerListener(PlayerListener l) { if (listeners != null) listeners.removeElement(l); }
  void fire(String ev, Object d) {
    Vector v = listeners;
    if (v == null || v.size() == 0) return;
    Object[] snap = new Object[v.size()];
    v.copyInto(snap);
    for (int i = 0; i < snap.length; i++) {
      try { ((PlayerListener) snap[i]).playerUpdate(this, ev, d); } catch (Throwable t) {}
    }
  }
  public Control getControl(String t) {
    if (t == null) throw new IllegalArgumentException();
    if (t.endsWith("VolumeControl")) return this;
    if (t.endsWith("ToneControl") && this instanceof javax.microedition.media.control.ToneControl) return (Control) this;
    return null;
  }
  public Control[] getControls() { return new Control[] { this }; }
  public void setMute(boolean m) { muted = m; if (h != 0) Sound.volume0(h, muted ? 0 : level); }
  public boolean isMuted() { return muted; }
  public int setLevel(int l) { level = l < 0 ? 0 : l > 100 ? 100 : l; if (h != 0) Sound.volume0(h, muted ? 0 : level); return level; }
  public int getLevel() { return level; }
}
''')
w(M+'TonePlayer', r'''package javax.microedition.media;
import javax.microedition.media.control.ToneControl;
// Reproductor de "device://tone": se programa con ToneControl.setSequence().
final class TonePlayer extends NativePlayer implements ToneControl {
  TonePlayer() { super(null, "audio/x-tone-seq"); tone = true; }
  public void setSequence(byte[] seq) {
    if (seq == null) throw new IllegalArgumentException("sequence = null");
    if (state == CLOSED || state == STARTED) throw new IllegalStateException();
    int nh = Sound.openTone0(seq);
    if (nh == 0) throw new IllegalArgumentException("Secuencia de tonos no valida");
    if (h != 0) Sound.close0(h);
    h = nh; data = seq;
    Sound.volume0(h, muted ? 0 : level);
    if (state == UNREALIZED) state = REALIZED;
  }
}
''')
w(M+'SilentPlayer', r'''package javax.microedition.media;
import javax.microedition.media.control.VolumeControl;
// Para formatos que el motor no sabe reproducir (MP3, AMR, OGG...): el juego sigue funcionando, sin sonido.
final class SilentPlayer implements Player, VolumeControl {
  int state = UNREALIZED, level = 100; boolean muted; String type;
  SilentPlayer(String type) { this.type = type == null ? "audio/unknown" : type; }
  public void realize() { if (state == UNREALIZED) state = REALIZED; }
  public void prefetch() { if (state < PREFETCHED) state = PREFETCHED; }
  public void start() { if (state != CLOSED) state = STARTED; }
  public void stop() { if (state == STARTED) state = PREFETCHED; }
  public void deallocate() { if (state != CLOSED) state = REALIZED; }
  public void close() { state = CLOSED; }
  public int getState() { return state; }
  public long getDuration() { return TIME_UNKNOWN; } public long getMediaTime() { return 0; } public long setMediaTime(long t) { return t; }
  public void setLoopCount(int c) {} public String getContentType() { return type; }
  public void addPlayerListener(PlayerListener l) {} public void removePlayerListener(PlayerListener l) {}
  public Control getControl(String t) { return t != null && t.endsWith("VolumeControl") ? this : null; } public Control[] getControls() { return new Control[] { this }; }
  public void setMute(boolean m) { muted = m; } public boolean isMuted() { return muted; } public int setLevel(int l) { level = l < 0 ? 0 : l > 100 ? 100 : l; return level; } public int getLevel() { return level; }
}
''')
w(M+'Manager', r'''package javax.microedition.media;
import java.io.*;
import java.util.Vector;
public final class Manager {
  public static final String TONE_DEVICE_LOCATOR = "device://tone";
  private static final Vector active = new Vector();     // reproductores sonando con oyentes
  private static Thread poller;
  private Manager() {}

  static void register(NativePlayer p) { synchronized (active) { if (!active.contains(p)) active.addElement(p); } }
  static void unregister(NativePlayer p) { synchronized (active) { active.removeElement(p); } }
  static synchronized void startPoller() {
    if (poller != null) return;
    poller = new Thread(new Runnable() { public void run() { pollLoop(); } }, "MediaEvents");
    poller.setDaemon(true);
    poller.start();
  }
  private static void pollLoop() {
    while (true) {
      try { Thread.sleep(40); } catch (InterruptedException e) {}
      Object[] snap;
      synchronized (active) { snap = new Object[active.size()]; active.copyInto(snap); }
      for (int i = 0; i < snap.length; i++) { try { ((NativePlayer) snap[i]).checkEnd(); } catch (Throwable t) {} }
    }
  }
  private static byte[] readAll(InputStream in) throws IOException {
    ByteArrayOutputStream bo = new ByteArrayOutputStream(8192);
    byte[] buf = new byte[4096];
    int n;
    while ((n = in.read(buf, 0, buf.length)) > 0) {
      bo.write(buf, 0, n);
      if (bo.size() > 16 * 1024 * 1024) throw new IOException("Archivo de audio demasiado grande");
    }
    return bo.toByteArray();
  }
  private static boolean has(String s, String sub) { return s != null && s.indexOf(sub) >= 0; }
  public static Player createPlayer(InputStream in, String type) throws IOException, MediaException {
    if (in == null) throw new IllegalArgumentException("stream = null");
    byte[] d = readAll(in);
    if (has(type, "tone")) {
      TonePlayer tp = new TonePlayer();
      try { tp.setSequence(d); } catch (IllegalArgumentException e) { throw new MediaException("Secuencia de tonos no valida"); }
      return tp;
    }
    String ct = type;
    if (d.length >= 4 && d[0] == 'M' && d[1] == 'T' && d[2] == 'h' && d[3] == 'd') ct = "audio/midi";
    else if (d.length >= 12 && d[0] == 'R' && d[1] == 'I' && d[2] == 'F' && d[3] == 'F') ct = d[8] == 'R' ? "audio/midi" : "audio/x-wav";
    NativePlayer np = new NativePlayer(d, ct == null ? "audio/x-wav" : ct);
    if (!np.ensureOpen()) return new SilentPlayer(type);   // formato no soportado: sin sonido pero sin romper el juego
    return np;
  }
  public static Player createPlayer(String locator) throws IOException, MediaException {
    if (locator == null) throw new IllegalArgumentException("locator = null");
    if (locator.equals(TONE_DEVICE_LOCATOR)) return new TonePlayer();
    return new SilentPlayer(null);
  }
  public static void playTone(int note, int duration, int volume) throws MediaException {
    if (note < 0 || note > 127 || duration <= 0) throw new IllegalArgumentException("note/duration no validos");
    if (volume < 0) volume = 0; else if (volume > 100) volume = 100;
    Sound.tone0(note, duration, volume);
  }
  public static String[] getSupportedContentTypes(String protocol) {
    if (protocol != null && protocol.equals("device")) return new String[] { "audio/x-tone-seq" };
    if (protocol != null) return new String[0];
    return new String[] { "audio/midi", "audio/mid", "audio/x-midi", "audio/sp-midi", "audio/x-wav", "audio/wav", "audio/x-tone-seq" };
  }
  public static String[] getSupportedProtocols(String type) {
    if (type == null || has(type, "tone")) return new String[] { "device" };
    return new String[0];
  }
}
''')
print('midp ok')
