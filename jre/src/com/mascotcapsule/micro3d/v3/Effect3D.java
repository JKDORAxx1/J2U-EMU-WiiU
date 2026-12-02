package com.mascotcapsule.micro3d.v3;
public class Effect3D {
  public static final int NORMAL_SHADING = 0, TOON_SHADING = 1;
  Light light; Texture texture; int shading, toonHigh, toonLow, toonThreshold; boolean isTransparency;
  public Effect3D() { shading = NORMAL_SHADING; isTransparency = true; }
  public Effect3D(Light light, int shading, boolean isEnableTrans, Texture tex) {
    setShadingType(shading); setSphereTexture(tex); this.light = light; isTransparency = isEnableTrans;
  }
  public final Light getLight() { return light; }
  public final int getShading() { return shading; }
  public final int getShadingType() { return shading; }
  public final Texture getSphereMap() { return texture; }
  public final Texture getSphereTexture() { return texture; }
  public final int getThreshold() { return toonThreshold; }
  public final int getThresholdHigh() { return toonHigh; }
  public final int getThresholdLow() { return toonLow; }
  public final int getToonHigh() { return toonHigh; }
  public final int getToonLow() { return toonLow; }
  public final int getToonThreshold() { return toonThreshold; }
  public final boolean isSemiTransparentEnabled() { return isTransparency; }
  public final boolean isTransparency() { return isTransparency; }
  public final void setLight(Light light) { this.light = light; }
  public final void setSemiTransparentEnabled(boolean e) { isTransparency = e; }
  public final void setShading(int s) { setShadingType(s); }
  public final void setShadingType(int s) { if ((s & ~TOON_SHADING) != 0) throw new IllegalArgumentException(); shading = s; }
  public final void setSphereMap(Texture t) { setSphereTexture(t); }
  public final void setSphereTexture(Texture t) { if (t != null && t.forModel) throw new IllegalArgumentException(); texture = t; }
  public final void setThreshold(int th, int hi, int lo) { setToonParams(th, hi, lo); }
  public final void setToonParams(int th, int hi, int lo) {
    if (((th & ~0xff) | (hi & ~0xff) | (lo & ~0xff)) != 0) throw new IllegalArgumentException();
    toonThreshold = th; toonHigh = hi; toonLow = lo;
  }
  public final void setTransparency(boolean e) { isTransparency = e; }
}
