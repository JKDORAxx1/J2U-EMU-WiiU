package javax.microedition.lcdui;
public abstract class Canvas extends Displayable {
  public static final int UP = 1, LEFT = 2, RIGHT = 5, DOWN = 6, FIRE = 8, GAME_A = 9, GAME_B = 10, GAME_C = 11, GAME_D = 12;
  public static final int KEY_NUM0 = 48, KEY_NUM1 = 49, KEY_NUM2 = 50, KEY_NUM3 = 51, KEY_NUM4 = 52, KEY_NUM5 = 53, KEY_NUM6 = 54, KEY_NUM7 = 55, KEY_NUM8 = 56, KEY_NUM9 = 57, KEY_STAR = 42, KEY_POUND = 35;
  public int _keyBits, _latched;      // estado de teclas para GameCanvas
  public boolean _suppress;
  protected Canvas() {}
  protected abstract void paint(Graphics g);
  void paintHook(Graphics g) { paint(g); }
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
