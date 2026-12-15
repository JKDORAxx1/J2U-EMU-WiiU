package javax.microedition.media.control;
// Sin vídeo en este emulador: existe para que las clases que la mencionan se puedan cargar (getControl("VideoControl") devuelve null).
public interface VideoControl extends javax.microedition.media.Control {
  public static final int USE_DIRECT_VIDEO = 1;
  Object initDisplayMode(int mode, Object arg);
  void setDisplayLocation(int x, int y); int getDisplayX(); int getDisplayY();
  void setVisible(boolean visible); void setDisplaySize(int w, int h) throws javax.microedition.media.MediaException;
  void setDisplayFullScreen(boolean fullScreen) throws javax.microedition.media.MediaException;
  int getDisplayWidth(); int getDisplayHeight(); int getSourceWidth(); int getSourceHeight();
  javax.microedition.lcdui.Image getSnapshot(String type) throws javax.microedition.media.MediaException;
}
