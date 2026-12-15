package javax.microedition.lcdui;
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
  // 1.4.3: GameCanvas vuelca su propio búfer sin copiarlo antes a la pantalla (una copia de pantalla completa menos por fotograma)
  public static void flushImage(Image img) { flush0(img.data, img.w, img.h); }
  public static void flushScreen() { if (screen != null) flush0(screen.data, screen.w, screen.h); }
  private static synchronized void doPaint() {
    Displayable d = current;
    repaintPending = false;
    if (!(d instanceof Canvas)) return;
    ensureScreen(); screenG.reset();
    try { ((Canvas) d).paintHook(screenG); }
    catch (Throwable t) { System.err.println("paint: " + t); t.printStackTrace(); }
    flush0(screen.data, screen.w, screen.h);
  }
  private static void loop() {
    for (;;) {
      int[] ev = poll0();
      if (ev != null) { try { dispatch(ev); } catch (Throwable t) { System.err.println("event: " + t); } continue; }
      // MIDP: callSerially se ejecuta DESPUES de atender los repintados pendientes. Si no, un juego que se vuelve a encolar
      // a sí mismo con callSerially (patrón de EA/Gameloft) deja el bucle ocupado para siempre y nunca llega a pintar.
      if (repaintPending) { doPaint(); continue; }
      Runnable r = null;
      synchronized (serial) { if (serial.size() > 0) { r = (Runnable) serial.elementAt(0); serial.removeElementAt(0); } }
      if (r != null) { try { r.run(); } catch (Throwable t) { System.err.println("callSerially: " + t); } continue; }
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
