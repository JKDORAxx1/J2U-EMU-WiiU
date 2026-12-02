package javax.microedition.m3g;
public class Material extends Object3D {
  public static final int AMBIENT = 1024, DIFFUSE = 2048, EMISSIVE = 4096, SPECULAR = 8192;
  int amb = 0x333333, dif = 0xFFCCCCCC, emi, spe; float shin; boolean track;
  public Material() {}
  public void setColor(int target, int argb) {
    if ((target & AMBIENT) != 0) amb = argb; if ((target & DIFFUSE) != 0) dif = argb; if ((target & EMISSIVE) != 0) emi = argb; if ((target & SPECULAR) != 0) spe = argb;
  }
  public int getColor(int t) { switch (t) { case AMBIENT: return amb; case DIFFUSE: return dif; case EMISSIVE: return emi; case SPECULAR: return spe; } throw new IllegalArgumentException(); }
  public void setShininess(float s) { shin = s; }
  public float getShininess() { return shin; }
  public void setVertexColorTrackingEnable(boolean b) { track = b; }
  public boolean isVertexColorTrackingEnabled() { return track; }
}
