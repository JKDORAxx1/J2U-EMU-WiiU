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
  void applyAnimated(int property, float[] v) {
    if (property == AnimationTrack.ALPHA) { float a = v[0]; alpha = a < 0 ? 0 : a > 1 ? 1 : a; }
    else if (property == AnimationTrack.VISIBILITY) render = v[0] >= 0.5f;
    else if (property == AnimationTrack.PICKABILITY) pick = v[0] >= 0.5f;
    else super.applyAnimated(property, v);
  }
  /** Copia en "to" lo común a todos los nodos (transformación, visibilidad, alfa, ámbito, id y pistas de animación). */
  void copyNodeTo(Node to) {
    copyTransformTo(to);
    to.render = render; to.pick = pick; to.alpha = alpha; to.scope = scope;
    to.setUserID(getUserID()); to.setUserObject(getUserObject());
    if (tracks != null) { to.tracks = new java.util.Vector(); for (int i = 0; i < tracks.size(); i++) to.tracks.addElement(tracks.elementAt(i)); }
  }
  private static Transform toRoot(Node n) {
    Transform acc = new Transform(); n.getCompositeTransform(acc);
    for (Node p = n.parent; p != null; p = p.parent) { Transform t = new Transform(); p.getCompositeTransform(t); t.postMultiply(acc); acc = t; }
    return acc;
  }
  /** Transformación que lleva coordenadas de este nodo al sistema del nodo "target". false si no están en el mismo árbol. */
  public boolean getTransformTo(Node target, Transform out) {
    if (target == null || out == null) throw new NullPointerException();
    Node ra = this; while (ra.parent != null) ra = ra.parent;
    Node rb = target; while (rb.parent != null) rb = rb.parent;
    if (ra != rb) return false;
    Transform inv = toRoot(target);
    try { inv.invert(); } catch (ArithmeticException e) { return false; }
    inv.postMultiply(toRoot(this));
    out.set(inv);
    return true;
  }
}
