package javax.microedition.m3g;
public class Background extends Object3D {
  public static final int BORDER = 32, REPEAT = 33;
  int color; boolean clearColor = true, clearDepth = true; Image2D img;
  public Background() {}
  public void setColor(int argb) { color = argb; }
  public int getColor() { return color; }
  public void setColorClearEnable(boolean b) { clearColor = b; }
  public boolean isColorClearEnabled() { return clearColor; }
  public void setDepthClearEnable(boolean b) { clearDepth = b; }
  public boolean isDepthClearEnabled() { return clearDepth; }
  public void setImage(Image2D i) { img = i; }
  public Image2D getImage() { return img; }
  public void setImageMode(int x, int y) {}
  public void setCrop(int x, int y, int w, int h) {}
}
