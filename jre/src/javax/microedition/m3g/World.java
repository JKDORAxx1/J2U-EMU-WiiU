package javax.microedition.m3g;
/** Raíz del grafo de escena (modo retenido): una cámara activa y un fondo opcional. */
public class World extends Group {
  Camera cam; Background bg;
  public World() {}
  public Object3D duplicate() { World w = new World(); copyNodeTo(w); duplicateKids(w); w.cam = cam; w.bg = bg; return w; }
  public void setActiveCamera(Camera c) { if (c == null) throw new NullPointerException(); cam = c; }
  public Camera getActiveCamera() { return cam; }
  public void setBackground(Background b) { bg = b; }
  public Background getBackground() { return bg; }
}
