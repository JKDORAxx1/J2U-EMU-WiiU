package javax.microedition.m3g;
public abstract class Node extends Transformable {
  public static final int NONE = 144, ORIGIN = 145, X_AXIS = 146, Y_AXIS = 147, Z_AXIS = 148;
  boolean render = true, pick = true; float alpha = 1; int scope = -1;
  public void setRenderingEnable(boolean b) { render = b; }
  public boolean isRenderingEnabled() { return render; }
  public void setPickingEnable(boolean b) { pick = b; }
  public boolean isPickingEnabled() { return pick; }
  public void setAlphaFactor(float a) { if (a < 0 || a > 1) throw new IllegalArgumentException(); alpha = a; }
  public float getAlphaFactor() { return alpha; }
  public void setScope(int s) { scope = s; }
  public int getScope() { return scope; }
  Node parent;
  public Node getParent() { return parent; }
}
