package javax.microedition.m3g;
public class Camera extends Node {
  public static final int GENERIC = 48, PARALLEL = 49, PERSPECTIVE = 50;
  private Transform proj = new Transform(); private int type = GENERIC;
  public Camera() {}
  public Object3D duplicate() { Camera c = new Camera(); c.proj.set(proj); c.type = type; copyNodeTo(c); return c; }
  public void setPerspective(float fovy, float aspect, float near, float far) {
    if (fovy <= 0 || fovy >= 180 || aspect <= 0 || near <= 0 || far <= 0) throw new IllegalArgumentException();
    double h = Math.toRadians(fovy) / 2; float tn = (float) (Math.sin(h) / Math.cos(h));
    float[] m = new float[16];
    m[0] = 1.0f / (aspect * tn); m[5] = 1.0f / tn; m[10] = -(far + near) / (far - near); m[11] = -2.0f * far * near / (far - near); m[14] = -1;
    proj.set(m); type = PERSPECTIVE;
  }
  public void setParallel(float height, float aspect, float near, float far) {
    if (height <= 0 || aspect <= 0) throw new IllegalArgumentException();
    float[] m = new float[16];
    m[0] = 2.0f / (height * aspect); m[5] = 2.0f / height; m[10] = -2.0f / (far - near); m[11] = -(far + near) / (far - near); m[15] = 1;
    proj.set(m); type = PARALLEL;
  }
  public void setGeneric(Transform t) { proj.set(t); type = GENERIC; }
  public int getProjection(Transform t) { if (t != null) t.set(proj); return type; }
  float[] projMatrix() { return proj.m; }
}
