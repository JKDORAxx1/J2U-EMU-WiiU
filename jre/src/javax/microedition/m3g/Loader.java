package javax.microedition.m3g;
import java.io.IOException;
import java.io.InputStream;
import java.util.Vector;
/** Cargador de archivos .m3g (JSR-184). Soporta Group, Mesh, Appearance, CompositingMode, PolygonMode, Material, Fog,
 *  Texture2D, Image2D, Background, Camera, Light, VertexArray, VertexBuffer, TriangleStripArray, World, AnimationController, AnimationTrack,
 *  KeyframeSequence y referencias externas a imágenes (no soporta SkinnedMesh ni MorphingMesh). */
public class Loader {
  private Loader() {}
  public static Object3D[] load(String name) throws IOException {
    if (name == null) throw new NullPointerException();
    InputStream is = Loader.class.getResourceAsStream(name.startsWith("/") ? name : "/" + name);
    if (is == null) throw new IOException("Resource not found: " + name);
    byte[] data;
    try {
      java.io.ByteArrayOutputStream bo = new java.io.ByteArrayOutputStream(); byte[] buf = new byte[1024]; int n;
      while ((n = is.read(buf, 0, buf.length)) > 0) bo.write(buf, 0, n);
      data = bo.toByteArray();
    } finally { is.close(); }
    Object3D[] img = asImage(data, 0);
    if (img != null) return img;
    String base = name; int sl = base.lastIndexOf('/'); base = sl >= 0 ? base.substring(0, sl + 1) : "/";
    return new Reader(data, 0, base).run();
  }
  // JSR-184: Loader.load también importa imágenes PNG/JPEG sueltas (devuelve un único Image2D RGB o RGBA).
  private static Object3D[] asImage(byte[] d, int off) throws IOException {
    if (d.length - off < 4) return null;
    int a = d[off] & 255, b = d[off + 1] & 255;
    boolean png = a == 0x89 && b == 0x50, jpg = a == 0xFF && b == 0xD8, gif = a == 'G' && b == 'I';
    if (!png && !jpg && !gif) return null;
    javax.microedition.lcdui.Image im = javax.microedition.lcdui.Image.createImage(d, off, d.length - off);
    return new Object3D[] { new Image2D(Image2D.RGBA, im) };
  }
  public static Object3D[] load(byte[] data, int offset) throws IOException {
    if (data == null) throw new NullPointerException();
    if (offset < 0 || offset >= data.length) throw new IndexOutOfBoundsException();
    Object3D[] img = asImage(data, offset);
    if (img != null) return img;
    return new Reader(data, offset, "/").run();
  }

  private static final class Reader {
    byte[] d; int p; String base; Vector objs = new Vector(); Vector refd = new Vector();
    Reader(byte[] d, int off, String base) { this.d = d; this.p = off; this.base = base; }
    int u8() throws IOException { if (p >= end) throw new IOException("Unexpected end of M3G data"); return d[p++] & 255; }
    int end;
    int u16() throws IOException { int a = u8(); return a | (u8() << 8); }
    int i32() throws IOException { int a = u16(); return a | (u16() << 16); }
    float f32() throws IOException { return Float.intBitsToFloat(i32()); }
    boolean bool() throws IOException { return u8() != 0; }
    int rgb() throws IOException { int r = u8(), g = u8(); return (r << 16) | (g << 8) | u8(); }
    int rgba() throws IOException { int r = u8(), g = u8(), b = u8(); return (u8() << 24) | (r << 16) | (g << 8) | b; }
    String str() throws IOException { StringBuffer sb = new StringBuffer(); int c; while ((c = u8()) != 0) sb.append((char) c); return sb.toString(); }
    float[] vec3() throws IOException { return new float[] { f32(), f32(), f32() }; }

    static String hex(byte[] d, int p) { StringBuffer sb = new StringBuffer(); for (int i = 0; i < 12 && p + i < d.length; i++) { if (p + i < 0) continue; sb.append(Integer.toHexString((d[p + i] & 255) | 256).substring(1)).append(' '); } return sb.toString(); }
    Object3D[] run() throws IOException {
      byte[] sig = { (byte) 0xAB, 'J', 'S', 'R', '1', '8', '4', (byte) 0xBB, 13, 10, 26, 10 };
      for (int i = 0; i < 12; i++) if (p + i >= d.length || d[p + i] != sig[i]) throw new IOException("Not an M3G file (offset " + p + ", tam " + d.length + ", inicio " + hex(d, p) + ")");
      p += 12; end = d.length;
      Vector pendingFix = new Vector();
      while (p < d.length) {
        int comp = d[p] & 255; int total = rdI(p + 1), unc = rdI(p + 5);
        if (total < 13 || p + total > d.length) throw new IOException("Bad M3G section");
        byte[] body;
        if (comp == 0) { body = new byte[unc]; System.arraycopy(d, p + 9, body, 0, unc); }
        else if (comp == 1) body = Inflate.zlib(d, p + 9, total - 13, unc);
        else throw new IOException("Unknown M3G compression");
        p += total;
        parseSection(body);
      }
      Object3D[] all = new Object3D[objs.size()];
      for (int i = 0; i < all.length; i++) all[i] = (Object3D) objs.elementAt(i);
      for (int i = 0; i < all.length; i++) if (all[i] != null) all[i].fileObjs = all;
      Vector roots = new Vector();
      for (int i = 0; i < all.length; i++) if (all[i] != null && !((Boolean) refd.elementAt(i)).booleanValue()) roots.addElement(all[i]);
      Object3D[] r = new Object3D[roots.size()]; for (int i = 0; i < r.length; i++) r[i] = (Object3D) roots.elementAt(i);
      return r;
    }
    int rdI(int o) { return (d[o] & 255) | ((d[o + 1] & 255) << 8) | ((d[o + 2] & 255) << 16) | ((d[o + 3] & 255) << 24); }

    void parseSection(byte[] body) throws IOException {
      byte[] sd = d; int sp = p, se = end;
      d = body; p = 0; end = body.length;
      try {
        while (p < end) {
          int type = u8(), len = i32(); int stop = p + len;
          if (len < 0 || stop > end) throw new IOException("Bad M3G object length");
          Object3D o = readObject(type, stop);
          objs.addElement(o); refd.addElement(Boolean.FALSE);
          p = stop;
        }
      } finally { d = sd; p = sp; end = se; }
    }
    Object3D ref() throws IOException {
      int i = i32(); if (i == 0) return null;
      if (i < 0 || i > objs.size()) throw new IOException("Bad M3G object reference");
      refd.setElementAt(Boolean.TRUE, i - 1); return (Object3D) objs.elementAt(i - 1);
    }
    void obj3d(Object3D o) throws IOException {
      o.setUserID(i32());
      int nt = i32(); for (int i = 0; i < nt; i++) { Object3D t = ref(); if (t instanceof AnimationTrack) o.addAnimationTrack((AnimationTrack) t); }
      int np = i32(); for (int i = 0; i < np; i++) { i32(); int l = i32(); p += l; }
    }
    void transformable(Transformable t) throws IOException {
      if (bool()) {
        float[] tr = vec3(), sc = vec3(); float ang = f32(); float[] ax = vec3();
        t.setTranslation(tr[0], tr[1], tr[2]); t.setScale(sc[0], sc[1], sc[2]); t.setOrientation(ang, ax[0], ax[1], ax[2]);
      }
      if (bool()) { float[] m = new float[16]; for (int i = 0; i < 16; i++) m[i] = f32(); Transform x = new Transform(); x.set(m); t.setTransform(x); }
    }
    void node(Node n) throws IOException {
      obj3d(n); transformable(n);
      n.setRenderingEnable(bool()); n.setPickingEnable(bool()); int a = u8(); n.setAlphaFactor(a / 255f); n.setScope(i32());
      if (bool()) { u8(); u8(); i32(); i32(); }
    }
    Object3D readObject(int type, int stop) throws IOException {
      switch (type) {
        case 0: { p = stop; return null; }                                  // cabecera
        case 255: { String uri = str(); return external(uri); }
        case 3: { Appearance a = new Appearance(); obj3d(a); a.setLayer(u8());
          a.setCompositingMode((CompositingMode) ref()); a.setFog((Fog) ref()); a.setPolygonMode((PolygonMode) ref()); a.setMaterial((Material) ref());
          int nt = i32(); for (int i = 0; i < nt; i++) { Texture2D t = (Texture2D) ref(); if (i < 8) a.setTexture(i, t); } return a; }
        case 4: { Background b = new Background(); obj3d(b); b.setColor(rgba()); b.setImage((Image2D) ref()); u8(); u8(); i32(); i32(); i32(); i32();
          b.setDepthClearEnable(bool()); b.setColorClearEnable(bool()); return b; }
        case 5: { Camera c = new Camera(); node(c); int pt = u8();
          if (pt == Camera.GENERIC) { float[] m = new float[16]; for (int i = 0; i < 16; i++) m[i] = f32(); Transform t = new Transform(); t.set(m); c.setGeneric(t); }
          else { float fovy = f32(), asp = f32(), nr = f32(), fr = f32(); if (pt == Camera.PARALLEL) c.setParallel(fovy, asp, nr, fr); else c.setPerspective(fovy, asp, nr, fr); }
          return c; }
        case 6: { CompositingMode c = new CompositingMode(); obj3d(c); c.setDepthTestEnable(bool()); c.setDepthWriteEnable(bool()); c.setColorWriteEnable(bool()); c.setAlphaWriteEnable(bool());
          c.setBlending(u8()); c.setAlphaThreshold(u8() / 255f); float f = f32(), u = f32(); c.setDepthOffset(f, u); return c; }
        case 7: { Fog f = new Fog(); obj3d(f); f.setColor(rgb()); int m = u8(); f.setMode(m);
          if (m == Fog.EXPONENTIAL) f.setDensity(f32()); else { float n = f32(), fa = f32(); f.setLinear(n, fa); } return f; }
        case 8: { PolygonMode m = new PolygonMode(); obj3d(m); m.setCulling(u8()); m.setShading(u8()); m.setWinding(u8());
          m.setTwoSidedLightingEnable(bool()); m.setLocalCameraLightingEnable(bool()); m.setPerspectiveCorrectionEnable(bool()); return m; }
        case 9: { Group g = new Group(); node(g); int n = i32(); for (int i = 0; i < n; i++) { Node c = (Node) ref(); if (c != null) g.addChild(c); } return g; }
        case 10: { Image2D im; Object3D tmp = new Object3D() {}; obj3d(tmp); int fmt = u8(); boolean mut = bool(); int w = i32(), h = i32();
          if (mut) im = new Image2D(fmt, w, h);
          else { int pl = i32(); byte[] pal = null; if (pl > 0) { pal = new byte[pl]; System.arraycopy(d, p, pal, 0, pl); p += pl; }
            int xl = i32(); byte[] px = new byte[xl]; System.arraycopy(d, p, px, 0, xl); p += xl;
            im = pal != null ? new Image2D(fmt, w, h, px, pal) : new Image2D(fmt, w, h, px); }
          im.setUserID(tmp.getUserID()); return im; }
        case 11: { Object3D tmp = new Object3D() {}; obj3d(tmp); int enc = u8(); int[] idx; int first = 0; int cnt = -1;
          if (enc < 128) { first = enc == 0 ? i32() : enc == 1 ? u8() : u16(); idx = null; }
          else { cnt = i32(); idx = new int[cnt]; for (int i = 0; i < cnt; i++) idx[i] = enc == 128 ? i32() : enc == 129 ? u8() : u16(); }
          int ns = i32(); int[] strips = new int[ns]; for (int i = 0; i < ns; i++) strips[i] = i32();
          TriangleStripArray t = idx == null ? new TriangleStripArray(first, strips) : new TriangleStripArray(idx, strips); t.setUserID(tmp.getUserID()); return t; }
        case 12: { Light l = new Light(); node(l); l.setAttenuation(f32(), f32(), f32()); l.setColor(rgb()); l.setMode(u8()); l.setIntensity(f32()); l.setSpotAngle(f32()); l.setSpotExponent(f32()); return l; }
        case 13: { Material m = new Material(); obj3d(m); m.setColor(Material.AMBIENT, rgb() | 0xFF000000); m.setColor(Material.DIFFUSE, rgba());
          m.setColor(Material.EMISSIVE, rgb() | 0xFF000000); m.setColor(Material.SPECULAR, rgb() | 0xFF000000); m.setShininess(f32()); m.setVertexColorTrackingEnable(bool()); return m; }
        case 14: { Object3D tmpv = null; Group dummy = null; Node holder = new Group(); node(holder);
          VertexBuffer vb = (VertexBuffer) ref(); int n = i32(); IndexBuffer[] ib = new IndexBuffer[n]; Appearance[] ap = new Appearance[n];
          for (int i = 0; i < n; i++) { ib[i] = (IndexBuffer) ref(); ap[i] = (Appearance) ref(); }
          Mesh m = new Mesh(vb, ib, ap); copyNode(holder, m); return m; }
        case 16: { Node holder = new Group(); node(holder);
          VertexBuffer vb = (VertexBuffer) ref(); int n = i32(); IndexBuffer[] ib = new IndexBuffer[n]; Appearance[] ap = new Appearance[n];
          for (int i = 0; i < n; i++) { ib[i] = (IndexBuffer) ref(); ap[i] = (Appearance) ref(); }
          Group sk = (Group) ref(); if (sk == null) sk = new Group();
          SkinnedMesh m = new SkinnedMesh(vb, ib, ap, sk); copyNode(holder, m);
          int nt = i32();
          for (int i = 0; i < nt; i++) { Node bone = (Node) ref(); int fv = i32(), cnt = i32(), w = i32(); if (bone != null && cnt > 0 && w > 0) { try { m.addTransform(bone, w, fv, cnt); } catch (RuntimeException e) {} } }
          return m; }
        case 17: { Image2D[] im = new Image2D[1]; Texture2D t = new Texture2D(new Image2D(Image2D.RGB, 1, 1)); obj3d(t); transformable(t);
          Image2D img = (Image2D) ref(); if (img != null) t.setImage(img); t.setBlendColor(rgb()); t.setBlending(u8()); int ws = u8(), wt = u8(); t.setWrapping(ws, wt); int lf = u8(), imf = u8(); t.setFiltering(lf, imf); return t; }
        case 18: { Group h = new Group(); node(h); Image2D img = (Image2D) ref(); Appearance ap = (Appearance) ref(); boolean sc = bool(); int cx = i32(), cy = i32(), cw = i32(), ch = i32();
          Sprite3D s = new Sprite3D(sc, img, ap); s.setCrop(cx, cy, cw, ch); copyNode(h, s); return s; }
        case 20: { Object3D tmp = new Object3D() {}; obj3d(tmp); int cs = u8(), cc = u8(), enc = u8(), n = u16();
          VertexArray v = new VertexArray(n, cc, cs);
          if (cs == 1) { byte[] a = new byte[n * cc]; for (int i = 0; i < a.length; i++) { int x = d[p++]; if (enc == 1 && i >= cc) x += a[i - cc]; a[i] = (byte) x; } v.set(0, n, a); }
          else { short[] a = new short[n * cc]; for (int i = 0; i < a.length; i++) { int x = (short) u16(); if (enc == 1 && i >= cc) x += a[i - cc]; a[i] = (short) x; } v.set(0, n, a); }
          v.setUserID(tmp.getUserID()); return v; }
        case 21: { VertexBuffer vb = new VertexBuffer(); obj3d(vb); vb.setDefaultColor(rgba());
          VertexArray pos = (VertexArray) ref(); float[] bias = vec3(); float scale = f32();
          VertexArray nrm = (VertexArray) ref(); VertexArray col = (VertexArray) ref();
          if (pos != null) vb.setPositions(pos, scale, bias);
          if (nrm != null) vb.setNormals(nrm); if (col != null) vb.setColors(col);
          int nt = i32(); for (int i = 0; i < nt; i++) { VertexArray tc = (VertexArray) ref(); float[] tb = vec3(); float ts = f32(); if (tc != null && i < 8) vb.setTexCoords(i, tc, ts, tb); }
          return vb; }
        case 1: { AnimationController c = new AnimationController(); obj3d(c); float sp = f32(), wt = f32(); int a = i32(), b = i32(); float rs = f32(); int rw = i32();
          c.setWeight(wt < 0 ? 0 : wt); c.setActiveInterval(a <= b ? a : b, a <= b ? b : a); c.setPosition(rs, rw); c.setSpeed(sp, rw); return c; }
        case 2: { Object3D tmp = new Object3D() {}; obj3d(tmp); KeyframeSequence ks = (KeyframeSequence) ref(); AnimationController ac = (AnimationController) ref(); int prop = i32();
          if (ks == null) throw new IOException("AnimationTrack without keyframes");
          AnimationTrack t = new AnimationTrack(ks, prop); t.setUserID(tmp.getUserID()); t.setController(ac); return t; }
        case 19: { Object3D tmp = new Object3D() {}; obj3d(tmp); int interp = u8(), rep = u8(), enc = u8(); int dur = i32(), vf = i32(), vl = i32(), cc = i32(), kc = i32();
          if (kc < 1 || cc < 1 || cc > 64 || kc > 65536) throw new IOException("Bad KeyframeSequence");
          KeyframeSequence k = new KeyframeSequence(kc, cc, interp); k.setUserID(tmp.getUserID());
          float[] bias = null, scale = null;
          if (enc != 0) { bias = new float[cc]; scale = new float[cc]; for (int i = 0; i < cc; i++) bias[i] = f32(); for (int i = 0; i < cc; i++) scale[i] = f32(); }
          float[] v = new float[cc];
          for (int i = 0; i < kc; i++) {
            int time = i32();
            for (int j = 0; j < cc; j++) v[j] = enc == 0 ? f32() : enc == 1 ? bias[j] + scale[j] * (u8() / 255f) : bias[j] + scale[j] * (u16() / 65535f);
            k.setKeyframe(i, time, v);
          }
          if (dur > 0) k.setDuration(dur);
          k.setRepeatMode(rep == 193 ? KeyframeSequence.LOOP : KeyframeSequence.CONSTANT);
          if (vf >= 0 && vf < kc && vl >= 0 && vl < kc) k.setValidRange(vf, vl);
          return k; }
        case 22: { World w = new World(); node(w); int n = i32(); for (int i = 0; i < n; i++) { Node c = (Node) ref(); if (c != null) w.addChild(c); }
          Camera cam = (Camera) ref(); Background bg = (Background) ref(); if (cam != null) w.setActiveCamera(cam); if (bg != null) w.setBackground(bg); return w; }
        default: throw new IOException("Unsupported M3G object type " + type);
      }
    }
    void copyNode(Node from, Node to) {
      float[] a = new float[4]; from.getTranslation(a); to.setTranslation(a[0], a[1], a[2]);
      from.getScale(a); to.setScale(a[0], a[1], a[2]); from.getOrientation(a); to.setOrientation(a[0], a[1], a[2], a[3]);
      Transform t = new Transform(); from.getTransform(t); to.setTransform(t);
      to.setRenderingEnable(from.isRenderingEnabled()); to.setPickingEnable(from.isPickingEnabled()); to.setAlphaFactor(from.getAlphaFactor()); to.setScope(from.getScope());
      to.setUserID(from.getUserID());
      if (from.tracks != null) { to.tracks = new Vector(); for (int i = 0; i < from.tracks.size(); i++) to.tracks.addElement(from.tracks.elementAt(i)); }
    }
    Object3D external(String uri) throws IOException {
      String n = uri.startsWith("/") ? uri : base + uri;
      InputStream is = Loader.class.getResourceAsStream(n);
      if (is == null) throw new IOException("External resource not found: " + uri);
      try {
        javax.microedition.lcdui.Image img = javax.microedition.lcdui.Image.createImage(is);
        return new Image2D(Image2D.RGBA, img);
      } finally { is.close(); }
    }
  }
}
