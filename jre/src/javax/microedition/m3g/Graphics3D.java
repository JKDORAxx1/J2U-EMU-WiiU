package javax.microedition.m3g;
import javax.microedition.lcdui.HostBridge;
/** M3G (JSR-184) modo inmediato. El rasterizado real es nativo (source/vm/m3g.cpp). */
public final class Graphics3D {
  public static final int ANTIALIAS = 2, DITHER = 4, TRUE_COLOR = 8, OVERWRITE = 16;
  private static Graphics3D inst;
  private Object target; private int[] fb; private int fw, fh; private float[] depth; private int[] st = new int[6];
  private int vx, vy, vw, vh; private Camera cam; private Transform camT = new Transform();
  private float[] view = new float[16], vp = new float[16], mvp = new float[16], tmpM = new float[16];
  private float[] fp = new float[32]; private int[] ip = new int[32];
  private static final int[] QUAD = { 0, 1, 2, 2, 1, 3 };
  private Graphics3D() {}
  public static Graphics3D getInstance() { if (inst == null) inst = new Graphics3D(); return inst; }
  public void bindTarget(Object t) { bindTarget(t, true, 0); }
  public void bindTarget(Object t, boolean depthBuffer, int hints) {
    if (t == null) throw new NullPointerException();
    if (target != null) throw new IllegalStateException("Graphics3D already has a rendering target");
    int[] p = HostBridge.pixels(t); if (p == null) throw new IllegalArgumentException();
    target = t; fb = p; fw = HostBridge.width(t); fh = HostBridge.height(t);
    HostBridge.state(t, st);
    if (depth == null || depth.length != fw * fh) depth = new float[fw * fh];
    vx = 0; vy = 0; vw = fw; vh = fh;
  }
  public void releaseTarget() { target = null; fb = null; }
  public Object getTarget() { return target; }
  public boolean isDepthBufferEnabled() { return true; }
  public void setViewport(int x, int y, int w, int h) { if (w <= 0 || h <= 0 || w > 1024 || h > 1024) throw new IllegalArgumentException(); vx = x; vy = y; vw = w; vh = h; }
  public int getViewportX() { return vx; }
  public int getViewportY() { return vy; }
  public int getViewportWidth() { return vw; }
  public int getViewportHeight() { return vh; }
  public void setDepthRange(float n, float f) {}
  public float getDepthRangeNear() { return 0; }
  public float getDepthRangeFar() { return 1; }
  public void setHints(int h) {}
  public int getHints() { return 0; }
  public static int getMaxTextureSize() { return 1024; }
  public static int getMaxTextureUnits() { return 1; }
  public static int getMaxViewportWidth() { return 1024; }
  public static int getMaxViewportHeight() { return 1024; }
  public static int getMaxLights() { return 8; }
  public static boolean isAntialiasingSupported() { return false; }
  public static boolean isTrueColorSupported() { return true; }
  public static boolean isDitheringSupported() { return false; }
  public static boolean isOverwriteSupported() { return true; }
  public static java.util.Hashtable getProperties() { return new java.util.Hashtable(); }
  private int lights;
  public void resetLights() { lights = 0; }
  public int addLight(Light l, Transform t) { if (l == null) throw new NullPointerException(); return lights++; }
  public void setLight(int i, Light l, Transform t) {}
  public int getLightCount() { return lights; }
  public void setCamera(Camera c, Transform t) {
    cam = c; if (c == null) return;
    if (t == null) camT.setIdentity(); else camT.set(t);
    System.arraycopy(camT.m, 0, tmpM, 0, 16);
    Transform inv = new Transform(); inv.set(camT); inv.invert(); System.arraycopy(inv.m, 0, view, 0, 16);
  }
  public Camera getCamera(Transform t) { if (t != null) t.set(camT); return cam; }
  public void clear(Background bg) {
    if (target == null) throw new IllegalStateException();
    int c = 0xFF000000, cc = 1, cd = 1;
    if (bg != null) { c = bg.color | 0xFF000000; cc = bg.clearColor ? 1 : 0; cd = bg.clearDepth ? 1 : 0; }
    clip();
    clear0(fb, depth, fw, ip[2], ip[3], ip[4], ip[5], c, cc != 0, cd != 0);
  }
  /** ip[2..5] = recorte efectivo (clip del Graphics ∩ viewport), en coordenadas absolutas */
  private void clip() {
    int x0 = vx + st[0], y0 = vy + st[1], x1 = x0 + vw, y1 = y0 + vh;
    if (x0 < st[2]) x0 = st[2]; if (y0 < st[3]) y0 = st[3]; if (x1 > st[4]) x1 = st[4]; if (y1 > st[5]) y1 = st[5];
    if (x1 < x0) x1 = x0; if (y1 < y0) y1 = y0;
    ip[2] = x0; ip[3] = y0; ip[4] = x1; ip[5] = y1;
  }
  public void render(VertexBuffer vb, IndexBuffer ib, Appearance ap, Transform t) { render(vb, ib, ap, t, -1); }
  public void render(VertexBuffer vb, IndexBuffer ib, Appearance ap, Transform t, int scope) {
    if (vb == null || ib == null || ap == null) throw new NullPointerException();
    if (target == null || cam == null) throw new IllegalStateException();
    if (vb.pos == null) throw new IllegalStateException();
    float[] model = t == null ? null : t.m;
    Object tc = null; int tcc = 0; Texture2D tx = ap.tex[0];
    if (tx != null && vb.tex[0] != null) { tc = vb.tex[0].raw(); tcc = vb.tex[0].comps; }
    else tx = null;
    Object col = null; int colc = 0;
    if (vb.col != null) { col = vb.col.raw(); colc = vb.col.comps; }
    fp[16] = vb.posScale; fp[17] = vb.posBias[0]; fp[18] = vb.posBias[1]; fp[19] = vb.posBias[2];
    if (tx != null) { fp[20] = vb.texScale[0]; fp[21] = vb.texBias[0][0]; fp[22] = vb.texBias[0][1]; }
    draw(vb.pos.raw(), vb.pos.comps, tc, tcc, col, colc, vb.defColor, ib.tris, ap, tx, model, true);
  }
  public void render(Node n, Transform t) {
    if (n == null) throw new NullPointerException();
    if (target == null || cam == null) throw new IllegalStateException();
    float[] base = new float[16];
    if (t != null) System.arraycopy(t.m, 0, base, 0, 16); else new Transform().get(base);
    renderNode(n, base, 0);
  }
  /** Recorre el grafo (Group/Mesh/Sprite3D) y dibuja cada malla con su transformación compuesta. */
  private void renderNode(Node n, float[] parent, int depth) {
    if (!n.render || depth > 32) return;
    Transform comp = new Transform(); n.getCompositeTransform(comp);
    float[] m = new float[16]; Transform.mul(m, parent, comp.m);
    if (n instanceof Group) {
      Group g = (Group) n;
      for (int i = 0; i < g.kids.size(); i++) renderNode((Node) g.kids.elementAt(i), m, depth + 1);
    } else if (n instanceof Mesh) {
      Mesh me = (Mesh) n; Transform mt = new Transform(); mt.set(m);
      for (int i = 0; i < me.ib.length; i++) {
        if (me.ap[i] == null || me.ib[i] == null) continue;
        render(me.vb, me.ib[i], me.ap[i], mt, -1);
      }
    } else if (n instanceof Sprite3D) {
      Transform pt = new Transform(); pt.set(parent); renderSprite((Sprite3D) n, pt);
    } else if (n instanceof Camera || n instanceof Light) {
      // sin geometría: las luces aún no se aplican (el modo inmediato tampoco las usa)
    } else throw new IllegalArgumentException("Unsupported node type");
  }
  /** Modo retenido: limpia con el fondo del World, coloca la cámara activa (con la transformación acumulada de sus padres) y dibuja el grafo. */
  public void render(World w) { render(w, null); }
  public void render(World w, Transform t) {
    if (w == null) throw new NullPointerException();
    if (target == null) throw new IllegalStateException("No rendering target");
    Camera c = w.cam;
    if (c == null) throw new IllegalStateException("World has no active camera");
    float[] g = new float[16]; new Transform().get(g);                 // identidad
    float[] tmp = new float[16]; Transform comp = new Transform();
    for (Node n = c; n != null; n = n.parent) { n.getCompositeTransform(comp); Transform.mul(tmp, comp.m, g); System.arraycopy(tmp, 0, g, 0, 16); }
    Transform ct = new Transform(); ct.set(g);
    setCamera(c, ct);
    clear(w.bg);
    float[] base = new float[16];
    if (t != null) System.arraycopy(t.m, 0, base, 0, 16); else new Transform().get(base);
    renderNode(w, base, 0);
  }
  private void renderSprite(Sprite3D sp, Transform t) {
    if (!sp.render) return;
    Transform comp = new Transform(); sp.getCompositeTransform(comp);
    float[] mm = new float[16];
    if (t != null) Transform.mul(mm, t.m, comp.m); else System.arraycopy(comp.m, 0, mm, 0, 16);
    float[] mv = new float[16]; Transform.mul(mv, view, mm);
    float ex = mv[3], ey = mv[7], ez = mv[11];
    float[] pj = cam.projMatrix();
    if (ez >= 0 || sp.cw == 0 || sp.ch == 0) return;
    float w = -ez, hw, hh;
    float cwid = sp.cw < 0 ? -sp.cw : sp.cw, chei = sp.ch < 0 ? -sp.ch : sp.ch;
    if (sp.scaled) {
      float sx = (float) Math.sqrt(mv[0] * mv[0] + mv[4] * mv[4] + mv[8] * mv[8]);
      float sy = (float) Math.sqrt(mv[1] * mv[1] + mv[5] * mv[5] + mv[9] * mv[9]);
      hw = cwid * 0.5f * sx; hh = chei * 0.5f * sy;
    } else {
      float p0 = pj[0] == 0 ? 1 : pj[0], p5 = pj[5] == 0 ? 1 : pj[5];
      hw = cwid * 0.5f * (2.0f / vw) * w / p0; hh = chei * 0.5f * (2.0f / vh) * w / p5;
    }
    float[] pos = { ex - hw, ey + hh, ez, ex + hw, ey + hh, ez, ex - hw, ey - hh, ez, ex + hw, ey - hh, ez };
    Image2D im = sp.img; float iw = im.w, ih = im.h;
    float u0 = sp.cx / iw, u1 = (sp.cx + sp.cw) / iw, v0 = sp.cy / ih, v1 = (sp.cy + sp.ch) / ih;
    float[] uv = { u0, v0, u1, v0, u0, v1, u1, v1 };
    Texture2D tx = new Texture2D(im); tx.setWrapping(Texture2D.WRAP_CLAMP, Texture2D.WRAP_CLAMP); tx.setBlending(Texture2D.FUNC_REPLACE);
    Appearance ap = sp.ap != null ? sp.ap : new Appearance();
    fp[16] = 1; fp[17] = fp[18] = fp[19] = 0; fp[20] = 1; fp[21] = fp[22] = 0;
    int al = (int) (sp.alpha * 255 + 0.5f);
    draw(pos, 3, uv, 2, null, 0, (al << 24) | 0xFFFFFF, QUAD, ap, tx, null, false);
  }
  private void draw(Object pos, int posc, Object tc, int tcc, Object col, int colc, int defc, int[] idx, Appearance ap, Texture2D tx, float[] model, boolean useView) {
    float[] pj = cam.projMatrix();
    if (useView) { Transform.mul(vp, pj, view); if (model != null) Transform.mul(mvp, vp, model); else System.arraycopy(vp, 0, mvp, 0, 16); }
    else System.arraycopy(pj, 0, mvp, 0, 16);
    System.arraycopy(mvp, 0, fp, 0, 16);
    clip();
    ip[0] = fw; ip[1] = fh; ip[6] = vx + st[0]; ip[7] = vy + st[1]; ip[8] = vw; ip[9] = vh;
    ip[10] = idx.length; ip[11] = posc; ip[12] = tcc; ip[13] = colc;
    PolygonMode pm = ap.pm; int cull = 1; // por defecto: CULL_BACK + CCW => descarta área > 0
    if (pm != null) {
      if (pm.culling == PolygonMode.CULL_NONE) cull = 0;
      else cull = ((pm.culling == PolygonMode.CULL_BACK) == (pm.winding == PolygonMode.WINDING_CCW)) ? 1 : -1;
    }
    if (!useView) cull = 0;
    ip[14] = cull;
    CompositingMode cm = ap.cm; int bl = 0, dt = 1, dw = 1, cw = 1, ath = 0; fp[26] = 0; fp[27] = 0;
    if (cm != null) {
      bl = cm.blending - CompositingMode.ALPHA; // ALPHA=0.. REPLACE=4  -> reasignado abajo
      switch (cm.blending) { case CompositingMode.ALPHA: bl = 1; break; case CompositingMode.ALPHA_ADD: bl = 2; break; case CompositingMode.MODULATE: bl = 3; break; case CompositingMode.MODULATE_X2: bl = 4; break; default: bl = 0; }
      dt = cm.depthTest ? 1 : 0; dw = cm.depthWrite ? 1 : 0; cw = cm.colorWrite ? 1 : 0; ath = (int) (cm.threshold * 255 + 0.5f);
      fp[26] = cm.offF; fp[27] = cm.offU;
    }
    ip[15] = bl; ip[16] = dt; ip[17] = dw; ip[26] = ath; ip[27] = cw;
    int[] tp = null;
    if (tx != null) {
      Image2D im = tx.img; tp = im.argb;
      ip[18] = im.w; ip[19] = im.h; ip[20] = tx.wrapS == Texture2D.WRAP_REPEAT ? 1 : 0; ip[21] = tx.wrapT == Texture2D.WRAP_REPEAT ? 1 : 0;
      int f = 0; switch (tx.func) { case Texture2D.FUNC_REPLACE: f = 1; break; case Texture2D.FUNC_DECAL: f = 2; break; case Texture2D.FUNC_ADD: f = 3; break; case Texture2D.FUNC_BLEND: f = 4; break; }
      ip[22] = f; ip[28] = 1;
    } else { ip[28] = 0; ip[18] = 0; ip[19] = 0; }
    ip[23] = defc;
    Fog fg = ap.fog;
    if (fg != null) { ip[24] = fg.mode == Fog.LINEAR ? 1 : 2; ip[25] = fg.color; fp[23] = fg.near; fp[24] = fg.far; fp[25] = fg.density; } else ip[24] = 0;
    draw0(fb, depth, pos, tc, col, idx, tp, fp, ip);
  }
  private static native void clear0(int[] fb, float[] depth, int fw, int x0, int y0, int x1, int y1, int color, boolean cc, boolean cd);
  private static native void draw0(int[] fb, float[] depth, Object pos, Object tc, Object col, int[] idx, int[] tex, float[] fp, int[] ip);
}
