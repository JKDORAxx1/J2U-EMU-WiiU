package javax.microedition.m3g;
public abstract class IndexBuffer extends Object3D {
  int[] tris; // lista de triángulos (3 índices por triángulo)
  public int getIndexCount() { return tris.length; }
  public void getIndices(int[] o) { System.arraycopy(tris, 0, o, 0, tris.length); }
}
