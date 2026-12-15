package javax.microedition.m3g;
import java.util.Vector;
public class Group extends Node {
  Vector kids = new Vector();
  public Group() {}
  public void addChild(Node n) {
    if (n == null) throw new NullPointerException();
    if (n == this || n instanceof World || n.parent != null) throw new IllegalArgumentException();
    n.parent = this; kids.addElement(n);
  }
  public void removeChild(Node n) { if (n != null && kids.removeElement(n)) n.parent = null; }
  Object3D findLocal(int id) {
    if (getUserID() == id) return this;
    for (int i = 0; i < kids.size(); i++) { Object3D r = ((Node) kids.elementAt(i)).findLocal(id); if (r != null) return r; }
    return null;
  }
  int animateChildren(int worldTime) {
    int v = Integer.MAX_VALUE;
    for (int i = 0; i < kids.size(); i++) { int c = ((Node) kids.elementAt(i)).animate(worldTime); if (c < v) v = c; }
    return v;
  }
  public Object3D duplicate() { Group g = new Group(); copyNodeTo(g); duplicateKids(g); return g; }
  void duplicateKids(Group to) { for (int i = 0; i < kids.size(); i++) to.addChild((Node) ((Node) kids.elementAt(i)).duplicate()); }
  public int getChildCount() { return kids.size(); }
  public Node getChild(int i) { return (Node) kids.elementAt(i); }
}
