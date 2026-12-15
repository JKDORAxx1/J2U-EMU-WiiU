package javax.microedition.m3g;
/** Lista de fotogramas clave (tiempo + valor) de una propiedad animada, con interpolación y repetición (JSR-184).
 *  SPLINE y SQUAD se aproximan con LINEAR y SLERP respectivamente. */
public class KeyframeSequence extends Object3D {
  public static final int LINEAR = 176, SLERP = 177, SPLINE = 178, SQUAD = 179, STEP = 180, CONSTANT = 192, LOOP = 193;
  private int[] times; private float[][] vals; private int comps, interp, repeat = CONSTANT, duration, first, last;
  public KeyframeSequence(int numKeyframes, int numComponents, int interpolation) {
    if (numKeyframes < 1 || numComponents < 1 || interpolation < LINEAR || interpolation > STEP) throw new IllegalArgumentException();
    if ((interpolation == SLERP || interpolation == SQUAD) && numComponents != 4) throw new IllegalArgumentException();
    times = new int[numKeyframes]; vals = new float[numKeyframes][numComponents];
    comps = numComponents; interp = interpolation; first = 0; last = numKeyframes - 1;
  }
  public void setKeyframe(int index, int time, float[] value) {
    if (value == null) throw new NullPointerException();
    if (index < 0 || index >= times.length) throw new IndexOutOfBoundsException();
    if (value.length < comps) throw new IllegalArgumentException();
    times[index] = time; for (int i = 0; i < comps; i++) vals[index][i] = value[i];
  }
  public int getKeyframe(int index, float[] value) {
    if (index < 0 || index >= times.length) throw new IndexOutOfBoundsException();
    if (value != null) { if (value.length < comps) throw new IllegalArgumentException(); for (int i = 0; i < comps; i++) value[i] = vals[index][i]; }
    return times[index];
  }
  public void setValidRange(int f, int l) {
    if (f < 0 || f >= times.length || l < 0 || l >= times.length) throw new IndexOutOfBoundsException();
    first = f; last = l;
  }
  public int getValidRangeFirst() { return first; }
  public int getValidRangeLast() { return last; }
  public void setDuration(int d) { if (d < 1) throw new IllegalArgumentException(); duration = d; }
  public int getDuration() { return duration; }
  public void setRepeatMode(int m) { if (m != CONSTANT && m != LOOP) throw new IllegalArgumentException(); repeat = m; }
  public int getRepeatMode() { return repeat; }
  public int getKeyframeCount() { return times.length; }
  public int getComponentCount() { return comps; }
  public int getInterpolationType() { return interp; }

  /** Valor de la secuencia en el tiempo dado (se escribe en out, de tamaño getComponentCount()). */
  void sample(float seq, float[] out) {
    int f = first, l = last;
    if (l < f) { int n = times.length; l += n; }               // rango que da la vuelta: se recorre con índices módulo n
    int n = times.length;
    boolean loop = repeat == LOOP && duration > 0;
    float t = seq;
    if (loop) t = t - duration * (float) Math.floor(t / duration);
    int cnt = l - f + 1;
    if (cnt <= 1) { copy(vals[f % n], out); return; }
    float tf = times[f % n], tl = times[l % n];
    if (t < tf) {
      if (!loop) { copy(vals[f % n], out); return; }
      segment(l % n, tl - duration, f % n, tf, t, out);
    } else if (t >= tl) {
      if (!loop) { copy(vals[l % n], out); return; }
      segment(l % n, tl, f % n, tf + duration, t, out);
    } else {
      int i = f;
      while (i < l - 1 && times[(i + 1) % n] <= t) i++;
      segment(i % n, times[i % n], (i + 1) % n, times[(i + 1) % n], t, out);
    }
  }
  private void copy(float[] v, float[] out) { for (int i = 0; i < comps; i++) out[i] = v[i]; }
  private void segment(int a, float ta, int b, float tb, float t, float[] out) {
    float[] va = vals[a], vb = vals[b];
    if (interp == STEP) { copy(va, out); return; }
    float u = tb > ta ? (t - ta) / (tb - ta) : 0;
    if (u < 0) u = 0; if (u > 1) u = 1;
    if ((interp == SLERP || interp == SQUAD) && comps == 4) { slerp(va, vb, u, out); return; }
    for (int i = 0; i < comps; i++) out[i] = va[i] + (vb[i] - va[i]) * u;
  }
  private static void slerp(float[] a, float[] b, float u, float[] out) {
    float dot = a[0] * b[0] + a[1] * b[1] + a[2] * b[2] + a[3] * b[3];
    float s = 1; if (dot < 0) { dot = -dot; s = -1; }
    float ka, kb;
    if (dot > 0.9995f) { ka = 1 - u; kb = u * s; }
    else {
      double th = Math.acos(dot), sn = Math.sin(th);
      ka = (float) (Math.sin((1 - u) * th) / sn); kb = (float) (Math.sin(u * th) / sn) * s;
    }
    float l = 0;
    for (int i = 0; i < 4; i++) { out[i] = ka * a[i] + kb * b[i]; l += out[i] * out[i]; }
    l = (float) Math.sqrt(l); if (l > 1e-6f) for (int i = 0; i < 4; i++) out[i] /= l;
  }
}
