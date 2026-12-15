package javax.microedition.m3g;
import java.util.Vector;
/** Malla con esqueleto (JSR-184). Se guarda el esqueleto y los pesos; el dibujo usa la malla en reposo (ver Graphics3D.renderNode). */
public class SkinnedMesh extends Mesh {
  Group skeleton; Vector bones = new Vector(); Vector bFirst = new Vector(), bCount = new Vector(), bWeight = new Vector();
  public SkinnedMesh(VertexBuffer v, IndexBuffer i, Appearance a, Group skeleton) { super(v, i, a); init(skeleton); }
  public SkinnedMesh(VertexBuffer v, IndexBuffer[] i, Appearance[] a, Group skeleton) { super(v, i, a); init(skeleton); }
  private void init(Group s) { if (s == null) throw new NullPointerException(); skeleton = s; }
  public Group getSkeleton() { return skeleton; }
  public void addTransform(Node bone, int weight, int firstVertex, int numVertices) {
    if (bone == null) throw new NullPointerException();
    if (weight <= 0 || numVertices <= 0 || firstVertex < 0 || firstVertex + numVertices > 65535) throw new IllegalArgumentException();
    bones.addElement(bone); bFirst.addElement(new Integer(firstVertex)); bCount.addElement(new Integer(numVertices)); bWeight.addElement(new Integer(weight));
  }
  public void getBoneTransform(Node bone, Transform out) { if (bone == null || out == null) throw new NullPointerException(); out.setIdentity(); }
  public int getBoneVertices(Node bone, int[] indices, float[] weights) { return 0; }
}
