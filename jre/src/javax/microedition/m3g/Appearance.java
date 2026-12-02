package javax.microedition.m3g;
public class Appearance extends Object3D {
  CompositingMode cm; PolygonMode pm; Fog fog; Material mat; Texture2D[] tex = new Texture2D[8]; int layer;
  public Appearance() {}
  Object3D findLocal(int id) {
    if (getUserID() == id) return this;
    Object3D[] c = { cm, pm, fog, mat };
    for (int i = 0; i < c.length; i++) if (c[i] != null && c[i].getUserID() == id) return c[i];
    for (int i = 0; i < tex.length; i++) if (tex[i] != null) { if (tex[i].getUserID() == id) return tex[i]; if (tex[i].img != null && tex[i].img.getUserID() == id) return tex[i].img; }
    return null;
  }
  public void setCompositingMode(CompositingMode c) { cm = c; }
  public CompositingMode getCompositingMode() { return cm; }
  public void setPolygonMode(PolygonMode p) { pm = p; }
  public PolygonMode getPolygonMode() { return pm; }
  public void setFog(Fog f) { fog = f; }
  public Fog getFog() { return fog; }
  public void setMaterial(Material m) { mat = m; }
  public Material getMaterial() { return mat; }
  public void setTexture(int i, Texture2D t) { if (i < 0 || i >= 8) throw new IndexOutOfBoundsException(); tex[i] = t; }
  public Texture2D getTexture(int i) { if (i < 0 || i >= 8) throw new IndexOutOfBoundsException(); return tex[i]; }
  public void setLayer(int l) { layer = l; }
  public int getLayer() { return layer; }
}
