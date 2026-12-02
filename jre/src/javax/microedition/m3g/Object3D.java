package javax.microedition.m3g;
public abstract class Object3D {
  private int userID; private Object userObject;
  Object3D[] fileObjs; // objetos del archivo .m3g del que viene (Loader); find() los usa como respaldo
  public Object3D find(int id) {
    Object3D r = findLocal(id);
    if (r == null && fileObjs != null) for (int i = 0; i < fileObjs.length; i++) if (fileObjs[i] != null && fileObjs[i].userID == id) return fileObjs[i];
    return r;
  }
  Object3D findLocal(int id) { return userID == id ? this : null; }
  public int getUserID() { return userID; }
  public void setUserID(int id) { userID = id; }
  public Object getUserObject() { return userObject; }
  public void setUserObject(Object o) { userObject = o; }
}
