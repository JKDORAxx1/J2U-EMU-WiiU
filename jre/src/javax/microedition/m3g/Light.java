package javax.microedition.m3g;
/** Luz M3G: se acepta y se guarda, pero el rasterizador no calcula iluminación (se pinta con el color de vértice/textura). */
public class Light extends Node {
  public static final int AMBIENT = 128, DIRECTIONAL = 129, OMNI = 130, SPOT = 131;
  private int mode = DIRECTIONAL, color = 0xFFFFFF; private float intensity = 1, spotAngle = 45, spotExp, ac = 1, al, aq;
  public Light() {}
  public Object3D duplicate() {
    Light l = new Light(); l.mode = mode; l.color = color; l.intensity = intensity; l.spotAngle = spotAngle; l.spotExp = spotExp; l.ac = ac; l.al = al; l.aq = aq;
    copyNodeTo(l); return l;
  }
  public void setMode(int m) { if (m < AMBIENT || m > SPOT) throw new IllegalArgumentException(); mode = m; }
  public int getMode() { return mode; }
  public void setIntensity(float i) { intensity = i; }
  public float getIntensity() { return intensity; }
  public void setColor(int rgb) { color = rgb & 0xFFFFFF; }
  public int getColor() { return color; }
  public void setAttenuation(float c, float l, float q) { ac = c; al = l; aq = q; }
  public void setSpotAngle(float a) { spotAngle = a; }
  public float getSpotAngle() { return spotAngle; }
  public void setSpotExponent(float e) { spotExp = e; }
  public float getSpotExponent() { return spotExp; }
}
