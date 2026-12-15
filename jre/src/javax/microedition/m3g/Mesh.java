package javax.microedition.m3g;
public class Mesh extends Node {
  VertexBuffer vb; IndexBuffer[] ib; Appearance[] ap;
  public Mesh(VertexBuffer v, IndexBuffer i, Appearance a) {
    if (v == null || i == null) throw new NullPointerException();
    vb = v; ib = new IndexBuffer[] { i }; ap = new Appearance[] { a };
  }
  public Mesh(VertexBuffer v, IndexBuffer[] i, Appearance[] a) {
    if (v == null || i == null || a == null) throw new NullPointerException();
    if (i.length == 0 || a.length < i.length) throw new IllegalArgumentException();
    vb = v; ib = new IndexBuffer[i.length]; ap = new Appearance[i.length];
    for (int k = 0; k < i.length; k++) { ib[k] = i[k]; ap[k] = a[k]; }
  }
  Object3D findLocal(int id) {
    if (getUserID() == id) return this;
    if (vb != null && vb.getUserID() == id) return vb;
    for (int i = 0; i < ib.length; i++) { if (ib[i] != null && ib[i].getUserID() == id) return ib[i]; if (ap[i] != null) { Object3D r = ap[i].findLocal(id); if (r != null) return r; } }
    return null;
  }
  public Object3D duplicate() { Mesh m = new Mesh(vb, ib, ap); copyNodeTo(m); return m; }
  public VertexBuffer getVertexBuffer() { return vb; }
  public int getSubmeshCount() { return ib.length; }
  public IndexBuffer getIndexBuffer(int i) { return ib[i]; }
  public Appearance getAppearance(int i) { return ap[i]; }
  public void setAppearance(int i, Appearance a) { ap[i] = a; }
}
