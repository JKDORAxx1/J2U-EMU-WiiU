package javax.microedition.m3g;
public abstract class Transformable extends Object3D {
  float tx, ty, tz, sx = 1, sy = 1, sz = 1, angle, ax, ay, az = 1;
  Transform xf = new Transform();
  public void setTranslation(float x, float y, float z) { tx = x; ty = y; tz = z; }
  public void translate(float x, float y, float z) { tx += x; ty += y; tz += z; }
  public void getTranslation(float[] o) { o[0] = tx; o[1] = ty; o[2] = tz; }
  public void setScale(float x, float y, float z) { sx = x; sy = y; sz = z; }
  public void scale(float x, float y, float z) { sx *= x; sy *= y; sz *= z; }
  public void getScale(float[] o) { o[0] = sx; o[1] = sy; o[2] = sz; }
  public void setOrientation(float a, float x, float y, float z) { angle = a; ax = x; ay = y; az = z; }
  public void postRotate(float a, float x, float y, float z) {
    Transform t = new Transform(); t.postRotate(angle, ax, ay, az); t.postRotate(a, x, y, z); fromRot(t);
  }
  public void preRotate(float a, float x, float y, float z) {
    Transform t = new Transform(); t.postRotate(a, x, y, z); t.postRotate(angle, ax, ay, az); fromRot(t);
  }
  private void fromRot(Transform t) {
    float[] m = t.m; float tr = m[0] + m[5] + m[10];
    double c = (tr - 1) / 2; if (c > 1) c = 1; if (c < -1) c = -1;
    double th = Math.acos(c);
    float x = m[9] - m[6], y = m[2] - m[8], z = m[4] - m[1];
    float l = (float) Math.sqrt(x * x + y * y + z * z);
    if (l < 1e-6f) { angle = 0; ax = 0; ay = 0; az = 1; return; }
    angle = (float) Math.toDegrees(th); ax = x / l; ay = y / l; az = z / l;
  }
  public void getOrientation(float[] o) { o[0] = angle; o[1] = ax; o[2] = ay; o[3] = az; }
  public void setTransform(Transform t) { if (t == null) xf.setIdentity(); else xf.set(t); }
  public void getTransform(Transform t) { t.set(xf); }
  void applyAnimated(int property, float[] v) {
    if (property == AnimationTrack.TRANSLATION && v.length >= 3) { tx = v[0]; ty = v[1]; tz = v[2]; }
    else if (property == AnimationTrack.SCALE) {
      if (v.length >= 3) { sx = v[0]; sy = v[1]; sz = v[2]; } else if (v.length == 1) { sx = v[0]; sy = v[0]; sz = v[0]; }
    } else if (property == AnimationTrack.ORIENTATION && v.length >= 4) {
      float l = (float) Math.sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2] + v[3] * v[3]);
      if (l < 1e-6f) return;
      float qx = v[0] / l, qy = v[1] / l, qz = v[2] / l, qw = v[3] / l;
      if (qw > 1) qw = 1; if (qw < -1) qw = -1;
      float s = (float) Math.sqrt(1 - qw * qw);
      if (s < 1e-6f) { angle = 0; ax = 0; ay = 0; az = 1; }
      else { angle = (float) Math.toDegrees(2 * Math.acos(qw)); ax = qx / s; ay = qy / s; az = qz / s; }
    }
  }
  void copyTransformTo(Transformable to) {
    to.tx = tx; to.ty = ty; to.tz = tz; to.sx = sx; to.sy = sy; to.sz = sz; to.angle = angle; to.ax = ax; to.ay = ay; to.az = az;
    to.xf.set(xf);
  }
  public void getCompositeTransform(Transform out) {
    out.setIdentity(); out.postTranslate(tx, ty, tz); out.postRotate(angle, ax, ay, az); out.postScale(sx, sy, sz); out.postMultiply(xf);
  }
}
