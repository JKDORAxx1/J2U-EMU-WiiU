package javax.microedition.m3g;
public class Texture2D extends Transformable {
  public static final int FILTER_BASE_LEVEL = 208, FILTER_LINEAR = 209, FILTER_NEAREST = 210;
  public static final int FUNC_ADD = 224, FUNC_BLEND = 225, FUNC_DECAL = 226, FUNC_MODULATE = 227, FUNC_REPLACE = 228;
  public static final int WRAP_CLAMP = 240, WRAP_REPEAT = 241;
  Image2D img; int wrapS = WRAP_REPEAT, wrapT = WRAP_REPEAT, levelF = FILTER_BASE_LEVEL, imageF = FILTER_NEAREST, func = FUNC_MODULATE, blendColor;
  public Texture2D(Image2D image) { setImage(image); }
  public void setImage(Image2D i) { if (i == null) throw new NullPointerException(); img = i; }
  public Image2D getImage() { return img; }
  public void setFiltering(int level, int image) { levelF = level; imageF = image; }
  public int getLevelFilter() { return levelF; }
  public int getImageFilter() { return imageF; }
  public void setWrapping(int s, int t) { if (s < WRAP_CLAMP || s > WRAP_REPEAT || t < WRAP_CLAMP || t > WRAP_REPEAT) throw new IllegalArgumentException(); wrapS = s; wrapT = t; }
  public int getWrappingS() { return wrapS; }
  public int getWrappingT() { return wrapT; }
  public void setBlending(int f) { if (f < FUNC_ADD || f > FUNC_REPLACE) throw new IllegalArgumentException(); func = f; }
  public int getBlending() { return func; }
  public void setBlendColor(int rgb) { blendColor = rgb & 0xFFFFFF; }
  public int getBlendColor() { return blendColor; }
}
