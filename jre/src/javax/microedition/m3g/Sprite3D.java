package javax.microedition.m3g;
public class Sprite3D extends Node {
  boolean scaled; Image2D img; Appearance ap; int cx, cy, cw, ch;
  public Sprite3D(boolean scaled, Image2D image, Appearance appearance) {
    if (image == null) throw new NullPointerException();
    this.scaled = scaled; setImage(image); ap = appearance;
  }
  public Object3D duplicate() { Sprite3D s = new Sprite3D(scaled, img, ap); s.cx = cx; s.cy = cy; s.cw = cw; s.ch = ch; copyNodeTo(s); return s; }
  public void setImage(Image2D i) { if (i == null) throw new NullPointerException(); img = i; cx = 0; cy = 0; cw = i.getWidth(); ch = i.getHeight(); }
  public Image2D getImage() { return img; }
  public void setAppearance(Appearance a) { ap = a; }
  public Appearance getAppearance() { return ap; }
  public boolean isScaled() { return scaled; }
  public void setCrop(int x, int y, int w, int h) { cx = x; cy = y; cw = w; ch = h; }
  public int getCropX() { return cx; }
  public int getCropY() { return cy; }
  public int getCropWidth() { return cw; }
  public int getCropHeight() { return ch; }
}
