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
  // --- animación (JSR-184) ---
  java.util.Vector tracks;                       // AnimationTrack
  public void addAnimationTrack(AnimationTrack t) {
    if (t == null) throw new NullPointerException();
    if (tracks == null) tracks = new java.util.Vector();
    if (tracks.contains(t)) throw new IllegalArgumentException();
    tracks.addElement(t);
  }
  public void removeAnimationTrack(AnimationTrack t) { if (tracks != null) tracks.removeElement(t); }
  public int getAnimationTrackCount() { return tracks == null ? 0 : tracks.size(); }
  public AnimationTrack getAnimationTrack(int i) {
    if (tracks == null || i < 0 || i >= tracks.size()) throw new IndexOutOfBoundsException();
    return (AnimationTrack) tracks.elementAt(i);
  }
  /** Evalúa las pistas de este objeto (y las de sus hijos) en el tiempo de mundo dado. Devuelve 0 si alguna pista estaba activa. */
  public int animate(int worldTime) {
    int validity = Integer.MAX_VALUE;
    if (tracks != null && tracks.size() > 0) {
      float[][] sum = new float[22][];
      for (int k = 0; k < tracks.size(); k++) {
        AnimationTrack t = (AnimationTrack) tracks.elementAt(k);
        AnimationController c = t.getController();
        if (c == null || !c.isActive(worldTime) || c.getWeight() <= 0) continue;
        KeyframeSequence s = t.getKeyframeSequence();
        int n = s.getComponentCount(); float[] v = new float[n];
        s.sample(c.getPosition(worldTime), v);
        int pi = t.getTargetProperty() - AnimationTrack.ALPHA;
        if (pi < 0 || pi >= 22) continue;
        float w = c.getWeight();
        if (sum[pi] == null) sum[pi] = new float[n];
        else if (sum[pi].length != n) continue;
        float[] acc = sum[pi];
        if (t.getTargetProperty() == AnimationTrack.ORIENTATION && n == 4) {        // cuaterniones: mismo hemisferio antes de sumar
          float dot = acc[0] * v[0] + acc[1] * v[1] + acc[2] * v[2] + acc[3] * v[3];
          if (dot < 0) w = -w;
        }
        for (int i = 0; i < n; i++) acc[i] += w * v[i];
        validity = 0;
      }
      for (int pi = 0; pi < 22; pi++) if (sum[pi] != null) applyAnimated(AnimationTrack.ALPHA + pi, sum[pi]);
    }
    int cv = animateChildren(worldTime);
    return cv < validity ? cv : validity;
  }
  void applyAnimated(int property, float[] v) {}
  int animateChildren(int worldTime) { return Integer.MAX_VALUE; }
  /** Copia superficial: los nodos se duplican (con su subárbol) y los componentes (apariencias, buffers...) se comparten. */
  public Object3D duplicate() { return this; }
  public int getUserID() { return userID; }
  public void setUserID(int id) { userID = id; }
  public Object getUserObject() { return userObject; }
  public void setUserObject(Object o) { userObject = o; }
}
