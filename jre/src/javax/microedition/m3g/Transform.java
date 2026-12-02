package javax.microedition.m3g;
public class Transform {
  float[] m = new float[16];
  public Transform() { setIdentity(); }
  public Transform(Transform t) { set(t); }
  public void setIdentity() { for (int i = 0; i < 16; i++) m[i] = 0; m[0] = 1; m[5] = 1; m[10] = 1; m[15] = 1; }
  public void set(Transform t) { if (t == null) throw new NullPointerException(); if (t != this) System.arraycopy(t.m, 0, m, 0, 16); }
  public void set(float[] a) { if (a == null) throw new NullPointerException(); if (a.length < 16) throw new IllegalArgumentException(); System.arraycopy(a, 0, m, 0, 16); }
  public void get(float[] a) { if (a == null) throw new NullPointerException(); if (a.length < 16) throw new IllegalArgumentException(); System.arraycopy(m, 0, a, 0, 16); }
  /** r = a * b (matrices 4x4 por filas); r puede ser a o b */
  static void mul(float[] r, float[] a, float[] b) {
    float[] t = new float[16];
    for (int i = 0; i < 4; i++) for (int j = 0; j < 4; j++) {
      int k = i * 4;
      t[k + j] = a[k] * b[j] + a[k + 1] * b[4 + j] + a[k + 2] * b[8 + j] + a[k + 3] * b[12 + j];
    }
    System.arraycopy(t, 0, r, 0, 16);
  }
  public void postMultiply(Transform t) { if (t == null) throw new NullPointerException(); mul(m, m, t.m); }
  public void postScale(float sx, float sy, float sz) {
    for (int i = 0; i < 4; i++) { m[i * 4] *= sx; m[i * 4 + 1] *= sy; m[i * 4 + 2] *= sz; }
  }
  public void postTranslate(float tx, float ty, float tz) {
    for (int i = 0; i < 4; i++) m[i * 4 + 3] += m[i * 4] * tx + m[i * 4 + 1] * ty + m[i * 4 + 2] * tz;
  }
  public void postRotate(float angle, float ax, float ay, float az) {
    float len = (float) Math.sqrt(ax * ax + ay * ay + az * az);
    if (len == 0) { if (angle == 0) return; throw new IllegalArgumentException(); }
    ax /= len; ay /= len; az /= len;
    double r = Math.toRadians(angle); float c = (float) Math.cos(r), s = (float) Math.sin(r), t = 1 - c;
    float[] R = new float[16];
    R[0] = t * ax * ax + c; R[1] = t * ax * ay - s * az; R[2] = t * ax * az + s * ay;
    R[4] = t * ax * ay + s * az; R[5] = t * ay * ay + c; R[6] = t * ay * az - s * ax;
    R[8] = t * ax * az - s * ay; R[9] = t * ay * az + s * ax; R[10] = t * az * az + c; R[15] = 1;
    mul(m, m, R);
  }
  public void postRotateQuat(float qx, float qy, float qz, float qw) {
    float n = (float) Math.sqrt(qx * qx + qy * qy + qz * qz + qw * qw);
    if (n == 0) throw new ArithmeticException();
    qx /= n; qy /= n; qz /= n; qw /= n;
    float[] R = new float[16];
    R[0] = 1 - 2 * (qy * qy + qz * qz); R[1] = 2 * (qx * qy - qz * qw); R[2] = 2 * (qx * qz + qy * qw);
    R[4] = 2 * (qx * qy + qz * qw); R[5] = 1 - 2 * (qx * qx + qz * qz); R[6] = 2 * (qy * qz - qx * qw);
    R[8] = 2 * (qx * qz - qy * qw); R[9] = 2 * (qy * qz + qx * qw); R[10] = 1 - 2 * (qx * qx + qy * qy); R[15] = 1;
    mul(m, m, R);
  }
  public void transpose() {
    for (int i = 0; i < 4; i++) for (int j = i + 1; j < 4; j++) { float t = m[i * 4 + j]; m[i * 4 + j] = m[j * 4 + i]; m[j * 4 + i] = t; }
  }
  public void invert() {
    float[] a = m, o = new float[16];
    o[0] = a[5]*a[10]*a[15] - a[5]*a[11]*a[14] - a[9]*a[6]*a[15] + a[9]*a[7]*a[14] + a[13]*a[6]*a[11] - a[13]*a[7]*a[10];
    o[4] = -a[4]*a[10]*a[15] + a[4]*a[11]*a[14] + a[8]*a[6]*a[15] - a[8]*a[7]*a[14] - a[12]*a[6]*a[11] + a[12]*a[7]*a[10];
    o[8] = a[4]*a[9]*a[15] - a[4]*a[11]*a[13] - a[8]*a[5]*a[15] + a[8]*a[7]*a[13] + a[12]*a[5]*a[11] - a[12]*a[7]*a[9];
    o[12] = -a[4]*a[9]*a[14] + a[4]*a[10]*a[13] + a[8]*a[5]*a[14] - a[8]*a[6]*a[13] - a[12]*a[5]*a[10] + a[12]*a[6]*a[9];
    o[1] = -a[1]*a[10]*a[15] + a[1]*a[11]*a[14] + a[9]*a[2]*a[15] - a[9]*a[3]*a[14] - a[13]*a[2]*a[11] + a[13]*a[3]*a[10];
    o[5] = a[0]*a[10]*a[15] - a[0]*a[11]*a[14] - a[8]*a[2]*a[15] + a[8]*a[3]*a[14] + a[12]*a[2]*a[11] - a[12]*a[3]*a[10];
    o[9] = -a[0]*a[9]*a[15] + a[0]*a[11]*a[13] + a[8]*a[1]*a[15] - a[8]*a[3]*a[13] - a[12]*a[1]*a[11] + a[12]*a[3]*a[9];
    o[13] = a[0]*a[9]*a[14] - a[0]*a[10]*a[13] - a[8]*a[1]*a[14] + a[8]*a[2]*a[13] + a[12]*a[1]*a[10] - a[12]*a[2]*a[9];
    o[2] = a[1]*a[6]*a[15] - a[1]*a[7]*a[14] - a[5]*a[2]*a[15] + a[5]*a[3]*a[14] + a[13]*a[2]*a[7] - a[13]*a[3]*a[6];
    o[6] = -a[0]*a[6]*a[15] + a[0]*a[7]*a[14] + a[4]*a[2]*a[15] - a[4]*a[3]*a[14] - a[12]*a[2]*a[7] + a[12]*a[3]*a[6];
    o[10] = a[0]*a[5]*a[15] - a[0]*a[7]*a[13] - a[4]*a[1]*a[15] + a[4]*a[3]*a[13] + a[12]*a[1]*a[7] - a[12]*a[3]*a[5];
    o[14] = -a[0]*a[5]*a[14] + a[0]*a[6]*a[13] + a[4]*a[1]*a[14] - a[4]*a[2]*a[13] - a[12]*a[1]*a[6] + a[12]*a[2]*a[5];
    o[3] = -a[1]*a[6]*a[11] + a[1]*a[7]*a[10] + a[5]*a[2]*a[11] - a[5]*a[3]*a[10] - a[9]*a[2]*a[7] + a[9]*a[3]*a[6];
    o[7] = a[0]*a[6]*a[11] - a[0]*a[7]*a[10] - a[4]*a[2]*a[11] + a[4]*a[3]*a[10] + a[8]*a[2]*a[7] - a[8]*a[3]*a[6];
    o[11] = -a[0]*a[5]*a[11] + a[0]*a[7]*a[9] + a[4]*a[1]*a[11] - a[4]*a[3]*a[9] - a[8]*a[1]*a[7] + a[8]*a[3]*a[5];
    o[15] = a[0]*a[5]*a[10] - a[0]*a[6]*a[9] - a[4]*a[1]*a[10] + a[4]*a[2]*a[9] + a[8]*a[1]*a[6] - a[8]*a[2]*a[5];
    float det = a[0] * o[0] + a[1] * o[4] + a[2] * o[8] + a[3] * o[12];
    if (det == 0) throw new ArithmeticException("Matrix not invertible");
    float inv = 1.0f / det;
    for (int i = 0; i < 16; i++) m[i] = o[i] * inv;
  }
  /** Transforma in situ un arreglo de vectores (x,y,z,w) */
  public void transform(float[] v) {
    if (v == null) throw new NullPointerException();
    if (v.length % 4 != 0) throw new IllegalArgumentException();
    for (int i = 0; i < v.length; i += 4) {
      float x = v[i], y = v[i + 1], z = v[i + 2], w = v[i + 3];
      v[i] = m[0]*x + m[1]*y + m[2]*z + m[3]*w; v[i+1] = m[4]*x + m[5]*y + m[6]*z + m[7]*w;
      v[i+2] = m[8]*x + m[9]*y + m[10]*z + m[11]*w; v[i+3] = m[12]*x + m[13]*y + m[14]*z + m[15]*w;
    }
  }
  public void transform(VertexArray in, float[] out, boolean w) {
    if (in == null || out == null) throw new NullPointerException();
    int n = in.getVertexCount(), c = in.getComponentCount(), st = w ? 4 : 3;
    if (out.length < n * st) throw new IllegalArgumentException();
    for (int i = 0; i < n; i++) {
      float x = in.comp(i, 0), y = in.comp(i, 1), z = c > 2 ? in.comp(i, 2) : 0, ww = w ? 1 : 1;
      out[i*st] = m[0]*x + m[1]*y + m[2]*z + m[3]*ww; out[i*st+1] = m[4]*x + m[5]*y + m[6]*z + m[7]*ww; out[i*st+2] = m[8]*x + m[9]*y + m[10]*z + m[11]*ww;
      if (w) out[i*st+3] = m[12]*x + m[13]*y + m[14]*z + m[15];
    }
  }
}
