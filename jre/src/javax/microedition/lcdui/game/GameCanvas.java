package javax.microedition.lcdui.game;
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
