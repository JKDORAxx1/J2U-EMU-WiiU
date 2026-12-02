package javax.microedition.m3g;
public class CompositingMode extends Object3D {
  public static final int ALPHA = 64, ALPHA_ADD = 65, MODULATE = 66, MODULATE_X2 = 67, REPLACE = 68;
  boolean depthTest = true, depthWrite = true, colorWrite = true, alphaWrite = true; int blending = REPLACE; float threshold, offF, offU;
  public CompositingMode() {}
  public void setBlending(int b) { if (b < ALPHA || b > REPLACE) throw new IllegalArgumentException(); blending = b; }
  public int getBlending() { return blending; }
  public void setDepthTestEnable(boolean b) { depthTest = b; }
  public boolean isDepthTestEnabled() { return depthTest; }
  public void setDepthWriteEnable(boolean b) { depthWrite = b; }
  public boolean isDepthWriteEnabled() { return depthWrite; }
  public void setColorWriteEnable(boolean b) { colorWrite = b; }
  public boolean isColorWriteEnabled() { return colorWrite; }
  public void setAlphaWriteEnable(boolean b) { alphaWrite = b; }
  public boolean isAlphaWriteEnabled() { return alphaWrite; }
  public void setAlphaThreshold(float t) { if (t < 0 || t > 1) throw new IllegalArgumentException(); threshold = t; }
  public float getAlphaThreshold() { return threshold; }
  public void setDepthOffset(float f, float u) { offF = f; offU = u; }
  public float getDepthOffsetFactor() { return offF; }
  public float getDepthOffsetUnits() { return offU; }
}
