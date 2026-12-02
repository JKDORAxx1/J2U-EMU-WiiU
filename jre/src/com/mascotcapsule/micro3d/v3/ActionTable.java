package com.mascotcapsule.micro3d.v3;
import java.io.IOException;
/** Animaciones de esqueleto (MTRA, versiones 2 a 5). */
public class ActionTable {
  static final float TO_FLOAT = 1.0f / 4096.0f, TO_RAD = (float) (Math.PI / 2048.0);
  /** Pista de 3 componentes con claves (fotograma, x, y, z). */
  static final class Track {
    final int[] keys; final float[] v;
    Track(int n) { keys = new int[n]; v = new float[n * 3]; }
    void get(float f, float[] out) {
      int max = keys.length - 1;
      if (f >= keys[max]) { out[0] = v[max * 3]; out[1] = v[max * 3 + 1]; out[2] = v[max * 3 + 2]; return; }
      for (int i = max - 1; i >= 0; i--) {
        if (keys[i] > f) continue;
        int a = i * 3, b = a + 3;
        if (keys[i] == f) { out[0] = v[a]; out[1] = v[a + 1]; out[2] = v[a + 2]; return; }
        float t = (f - keys[i]) / (keys[i + 1] - keys[i]);
        out[0] = v[a] + (v[b] - v[a]) * t; out[1] = v[a + 1] + (v[b + 1] - v[a + 1]) * t; out[2] = v[a + 2] + (v[b + 2] - v[a + 2]) * t;
        return;
      }
      out[0] = v[0]; out[1] = v[1]; out[2] = v[2];
    }
  }
  static final class Roll {
    final int[] keys; final float[] v;
    Roll(int n) { keys = new int[n]; v = new float[n]; }
    float get(float f) {
      int max = keys.length - 1;
      if (f >= keys[max]) return v[max];
      for (int i = max - 1; i >= 0; i--) {
        if (keys[i] > f) continue;
        if (keys[i] == f) return v[i];
        return v[i] + (v[i + 1] - v[i]) / (keys[i + 1] - keys[i]) * (f - keys[i]);
      }
      return 0;
    }
  }
  static final class BoneAct { int type; Track translate, rotate, scale; Roll roll; float[] fixed; }
  static final class Action { int keyframes; BoneAct[] bones; int[] dynFrame, dynPattern; }

  Action[] actions;

  public ActionTable(byte[] b) {
    if (b == null) throw new NullPointerException();
    try { actions = load(b); } catch (IOException e) { throw new RuntimeException(e.toString()); }
  }
  public ActionTable(String name) throws IOException {
    if (name == null) throw new NullPointerException();
    byte[] b = Texture.readResource(name);
    if (b == null) throw new IOException("Resource not found: " + name);
    actions = load(b);
  }
  public final void dispose() { actions = null; }
  public final int getNumAction() { return getNumActions(); }
  public final int getNumActions() { check(); return actions.length; }
  public final int getNumFrame(int idx) { return getNumFrames(idx); }
  public final int getNumFrames(int idx) {
    check(); if (idx < 0 || idx >= actions.length) throw new IllegalArgumentException();
    return actions[idx].keyframes << 16;
  }
  private void check() { if (actions == null) throw new IllegalStateException("ActionTable disposed"); }

  /** Pattern dinámico de una acción en un fotograma (o def si no hay). */
  int patternAt(int action, int frame, int def) {
    Action a = actions[action];
    if (a.dynFrame == null) return def;
    int f = frame < 0 ? 0 : frame >> 16;
    for (int i = a.dynFrame.length - 1; i >= 0; i--) if (a.dynFrame[i] <= f) return a.dynPattern[i];
    return def;
  }

  /** Escribe en m (12 floats por hueso, filas: m00 m01 m02 m03 m10 ...) la pose de cada hueso en el fotograma (16.16). */
  void pose(int action, int frame, float[] m) {
    Action a = actions[action];
    float kgf = (frame < 0 ? 0 : frame) / 65536f;
    float[] t = new float[3], r = new float[3], s = new float[3];
    for (int i = 0; i < a.bones.length; i++) {
      BoneAct b = a.bones[i]; int o = i * 12;
      switch (b.type) {
        case 0: System.arraycopy(b.fixed, 0, m, o, 12); break;
        case 1: setIdentity(m, o); break;
        default: {
          setIdentity(m, o);
          if (b.type == 2 || b.type == 6) { b.translate.get(kgf, t); m[o + 3] = t[0]; m[o + 7] = t[1]; m[o + 11] = t[2]; }
          else if (b.type == 3) { m[o + 3] = b.translate.v[0]; m[o + 7] = b.translate.v[1]; m[o + 11] = b.translate.v[2]; }
          b.rotate.get(kgf, r); aim(m, o, r[0], r[1], r[2]);
          if (b.type == 2 || b.type == 4 || b.type == 6) roll(m, o, b.roll.get(kgf));
          else if (b.type == 3) roll(m, o, b.roll.v[0]);
          if (b.type == 2) {
            b.scale.get(kgf, s);
            m[o] *= s[0]; m[o + 1] *= s[1]; m[o + 2] *= s[2]; m[o + 4] *= s[0]; m[o + 5] *= s[1]; m[o + 6] *= s[2];
            m[o + 8] *= s[0]; m[o + 9] *= s[1]; m[o + 10] *= s[2];
          }
        }
      }
    }
  }
  static void setIdentity(float[] m, int o) { for (int i = 0; i < 12; i++) m[o + i] = 0; m[o] = 1; m[o + 5] = 1; m[o + 10] = 1; }
  /** Orienta el eje Z de la matriz hacia (x,y,z). */
  private static void aim(float[] m, int o, float x, float y, float z) {
    float l = (float) Math.sqrt(x * x + y * y + z * z);
    if (l == 0) { m[o] = 1; m[o + 5] = 1; m[o + 10] = 1; return; }
    l = 1.0f / l; x *= l; y *= l; z *= l;
    float xx = x * x, yy = y * y;
    if (xx > 0 || yy > 0) {
      float a = (1.0f - z) / (yy + xx), b = a * -(x * y);
      m[o] = z + yy * a; m[o + 1] = b; m[o + 2] = x; m[o + 4] = b; m[o + 5] = z + xx * a; m[o + 6] = y; m[o + 8] = -x; m[o + 9] = -y;
    } else { m[o] = 1; m[o + 1] = 0; m[o + 2] = 0; m[o + 4] = 0; m[o + 5] = z; m[o + 6] = 0; m[o + 8] = 0; m[o + 9] = 0; }
    m[o + 10] = z;
  }
  private static void roll(float[] m, int o, float ang) {
    float s = (float) Math.sin(ang), c = (float) Math.cos(ang);
    float a = m[o], b = m[o + 1], d = m[o + 4], e = m[o + 5], f = m[o + 8], g = m[o + 9];
    m[o] = a * c + b * s; m[o + 1] = b * c - a * s; m[o + 4] = d * c + e * s; m[o + 5] = e * c - d * s; m[o + 8] = f * c + g * s; m[o + 9] = g * c - f * s;
  }

  // ---------------------------------------------------------------- lectura MTRA
  private static int pos, end;
  private static byte[] dat;
  private static int ub() throws IOException { if (pos >= end) throw new IOException("EOF"); return dat[pos++] & 0xff; }
  private static int us() throws IOException { int a = ub(); return a | (ub() << 8); }
  private static int ss() throws IOException { return (short) us(); }
  private static int si() throws IOException { int a = us(); return a | (us() << 16); }

  private static synchronized Action[] load(byte[] d) throws IOException {
    dat = d; pos = 0; end = d.length;
    if (ub() != 'M' || ub() != 'T') throw new IOException("Not a MTRA file");
    int ver = ub();
    if (ub() != 0 || ver < 2 || ver > 5) throw new IOException("Unsupported MTRA version " + ver);
    int nAct = us(), nBones = us();
    for (int i = 0; i < 8; i++) us();      // bones por tipo de transformación
    si();                                   // tamaño de datos
    Action[] acts = new Action[nAct];
    for (int ai = 0; ai < nAct; ai++) {
      Action a = new Action(); a.keyframes = us(); a.bones = new BoneAct[nBones];
      for (int bi = 0; bi < nBones; bi++) a.bones[bi] = readBone();
      if (ver >= 5) {
        int n = us(); a.dynFrame = new int[n]; a.dynPattern = new int[n];
        for (int j = 0; j < n; j++) { a.dynFrame[j] = us(); a.dynPattern[j] = si(); }
      }
      acts[ai] = a;
    }
    return acts;
  }
  private static Track track(boolean scaled) throws IOException {
    int n = us(); Track t = new Track(n);
    for (int j = 0; j < n; j++) {
      t.keys[j] = us();
      for (int k = 0; k < 3; k++) { int v = ss(); t.v[j * 3 + k] = scaled ? v * TO_FLOAT : v; }
    }
    return t;
  }
  private static Roll roll() throws IOException {
    int n = us(); Roll r = new Roll(n);
    for (int j = 0; j < n; j++) { r.keys[j] = us(); r.v[j] = ss() * TO_RAD; }
    return r;
  }
  private static BoneAct readBone() throws IOException {
    BoneAct b = new BoneAct(); b.type = ub();
    switch (b.type) {
      case 0: {
        b.fixed = new float[12];
        for (int i = 0; i < 12; i++) { int v = ss(); b.fixed[i] = (i % 4 == 3) ? v : v * TO_FLOAT; }
        break;
      }
      case 1: break;
      case 2: b.translate = track(false); b.scale = track(true); b.rotate = track(false); b.roll = roll(); break;
      case 3: {
        b.translate = new Track(1); b.translate.v[0] = ss(); b.translate.v[1] = ss(); b.translate.v[2] = ss();
        b.rotate = track(false);
        b.roll = new Roll(1); b.roll.v[0] = ss() * TO_RAD;
        break;
      }
      case 4: b.rotate = track(false); b.roll = roll(); break;
      case 5: b.rotate = track(false); break;
      case 6: b.translate = track(false); b.rotate = track(false); b.roll = roll(); break;
      default: throw new IOException("Unsupported bone animation type " + b.type);
    }
    return b;
  }
}
