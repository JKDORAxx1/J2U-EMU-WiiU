package javax.microedition.media.control;
public interface GUIControl extends javax.microedition.media.Control {
  public static final int USE_GUI_PRIMITIVE = 0;
  Object initDisplayMode(int mode, Object arg);
}
