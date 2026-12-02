package com.mascotcapsule.micro3d.v3;
import javax.microedition.lcdui.Graphics;
import javax.microedition.lcdui.HostBridge;
/** Mascot Capsule Micro3D v3 (modo inmediato). La geometría se prepara aquí; el rasterizado es el nativo de m3g.cpp. */
public class Graphics3D {
  public static final int COMMAND_AFFINE_INDEX = 0x87000000, COMMAND_AMBIENT_LIGHT = 0xA0000000, COMMAND_ATTRIBUTE = 0x83000000, COMMAND_CENTER = 0x85000000;
  public static final int COMMAND_CLIP = 0x84000000, COMMAND_DIRECTION_LIGHT = 0xA1000000, COMMAND_END = 0x80000000, COMMAND_FLUSH = 0x82000000;
  public static final int COMMAND_LIST_VERSION_1_0 = 0xFE000001, COMMAND_NOP = 0x81000000, COMMAND_PARALLEL_SCALE = 0x90000000, COMMAND_PARALLEL_SIZE = 0x91000000;
  public static final int COMMAND_PERSPECTIVE_FOV = 0x92000000, COMMAND_PERSPECTIVE_WH = 0x93000000, COMMAND_TEXTURE_INDEX = 0x86000000, COMMAND_THRESHOLD = 0xAF000000;
  public static final int ENV_ATTR_LIGHTING = 1, ENV_ATTR_SEMI_TRANSPARENT = 8, ENV_ATTR_SPHERE_MAP = 2, ENV_ATTR_TOON_SHADING = 4;
  public static final int PATTR_BLEND_ADD = 64, PATTR_BLEND_HALF = 32, PATTR_BLEND_NORMAL = 0, PATTR_BLEND_SUB = 96, PATTR_COLORKEY = 16, PATTR_LIGHTING = 1, PATTR_SPHERE_MAP = 2;
  public static final int PDATA_COLOR_NONE = 0, PDATA_COLOR_PER_COMMAND = 1024, PDATA_COLOR_PER_FACE = 2048, PDATA_NORMAL_NONE = 0, PDATA_NORMAL_PER_FACE = 512;
  public static final int PDATA_NORMAL_PER_VERTEX = 768, PDATA_POINT_SPRITE_PARAMS_PER_CMD = 4096, PDATA_POINT_SPRITE_PARAMS_PER_FACE = 8192;
  public static final int PDATA_POINT_SPRITE_PARAMS_PER_VERTEX = 12288, PDATA_TEXURE_COORD = 12288, PDATA_TEXURE_COORD_NONE = 0;
  public static final int POINT_SPRITE_LOCAL_SIZE = 0, POINT_SPRITE_NO_PERS = 2, POINT_SPRITE_PERSPECTIVE = 0, POINT_SPRITE_PIXEL_SIZE = 1;
  public static final int PRIMITVE_LINES = 0x2000000, PRIMITVE_POINTS = 0x1000000, PRIMITVE_POINT_SPRITES = 0x5000000, PRIMITVE_QUADS = 0x4000000, PRIMITVE_TRIANGLES = 0x3000000;

  /** Las caras delanteras de Mascot Capsule son antihorarias en el espacio GL (eje Y de pantalla invertido): equivale a descartar área < 0. */
  private static final int CULL_BACK = -1;

  private Graphics target; private int[] fb; private int fw, fh; private float[] depth; private final int[] st = new int[6];
  private final float[] fp = new float[32]; private final int[] ip = new int[32];
  private final float[] mvp = new float[16];
  private int[] idxBuf = new int[0]; private byte[] colBuf = new byte[0]; private float[] lit = new float[0];
  private static boolean warned;

  public Graphics3D() {}
  public final synchronized void bind(Graphics g) {
    if (g == null) throw new NullPointerException("Argument 'Graphics' is NULL");
    if (target != null) throw new IllegalStateException("Target already bound");
    int[] p = HostBridge.pixels(g); if (p == null) throw new IllegalArgumentException();
    target = g; fb = p; fw = HostBridge.width(g); fh = HostBridge.height(g);
    if (depth == null || depth.length != fw * fh) depth = new float[fw * fh];
    HostBridge.state(g, st);
  }
  public final synchronized void release(Graphics g) {
    if (g == null) throw new NullPointerException("Argument 'Graphics' is NULL");
    target = null; fb = null;
  }
  public final void dispose() {}
  public final void flush() { check(); }
  private void check() { if (target == null) throw new IllegalStateException("No target is bound"); }

  public final void drawFigure(Figure figure, int x, int y, FigureLayout layout, Effect3D effect) {
    check();
    if (figure == null || layout == null || effect == null) throw new NullPointerException();
    render(figure, x, y, layout, effect);
  }
  /** En el original acumula y dibuja en flush(); aquí se dibuja directamente (el resultado es el mismo salvo el orden entre figuras). */
  public final void renderFigure(Figure figure, int x, int y, FigureLayout layout, Effect3D effect) {
    check();
    if (figure == null || layout == null || effect == null) throw new NullPointerException();
    render(figure, x, y, layout, effect);
  }
  public final void drawCommandList(Texture[] textures, int x, int y, FigureLayout layout, Effect3D effect, int[] commandList) {
    check();
    if (layout == null || effect == null || commandList == null) throw new NullPointerException();
    unsupported("drawCommandList");
  }
  public final void drawCommandList(Texture texture, int x, int y, FigureLayout layout, Effect3D effect, int[] commandList) {
    check();
    if (layout == null || effect == null || commandList == null) throw new NullPointerException();
    unsupported("drawCommandList");
  }
  public final void renderPrimitives(Texture texture, int x, int y, FigureLayout layout, Effect3D effect, int command, int numPrimitives,
                                     int[] vertexCoords, int[] normals, int[] textureCoords, int[] colors) {
    check();
    if (layout == null || effect == null || vertexCoords == null || normals == null || textureCoords == null || colors == null) throw new NullPointerException();
    if (command < 0 || numPrimitives <= 0 || numPrimitives >= 256) throw new IllegalArgumentException();
    unsupported("renderPrimitives");
  }
  private static void unsupported(String what) {
    if (!warned) { warned = true; System.out.println("[micro3d] " + what + " aún no está soportado (se ignora)"); }
  }

  // ---------------------------------------------------------------------------------------------
  private void render(Figure f, int ox, int oy, FigureLayout lay, Effect3D eff) {
    int x0 = Math.max(st[2], 0), y0 = Math.max(st[3], 0), x1 = Math.min(st[4], fw), y1 = Math.min(st[5], fh);
    if (x1 <= x0 || y1 <= y0) return;
    if (f.nT == 0 && f.nC == 0) return;
    AffineTrans a = lay.affine;
    float r00 = a.m00 / 4096f, r01 = a.m01 / 4096f, r02 = a.m02 / 4096f, r10 = a.m10 / 4096f, r11 = a.m11 / 4096f, r12 = a.m12 / 4096f;
    float r20 = a.m20 / 4096f, r21 = a.m21 / 4096f, r22 = a.m22 / 4096f, t0 = a.m03, t1 = a.m13, t2 = a.m23;
    // ---- proyección: filas (coef. de xv, yv, zv, 1) de x, y, z, w de recorte
    float cx = lay.centerX + ox, cy = lay.centerY + oy, W = fw, H = fh;
    float tx = 2.0f * cx / W - 1.0f, ty = 2.0f * cy / H - 1.0f;
    float[] P = new float[16];
    switch (lay.projection) {
      case FigureLayout.PARALLEL_SCALE: {
        if (lay.scaleX == 0 || lay.scaleY == 0) return;
        float sx = 2.0f / (W * (4096.0f / lay.scaleX)), sy = 2.0f / (H * (4096.0f / lay.scaleY));
        P[0] = sx; P[3] = tx; P[5] = -sy; P[7] = -ty; P[10] = 1.0f / 65536.0f; P[15] = 1; break;
      }
      case FigureLayout.PARALLEL_SIZE: {
        if (lay.parallelWidth <= 0 || lay.parallelHeight <= 0) return;
        P[0] = 2.0f / lay.parallelWidth; P[3] = tx; P[5] = -2.0f / lay.parallelHeight; P[7] = -ty; P[10] = 1.0f / 65536.0f; P[15] = 1; break;
      }
      case FigureLayout.PERSPECTIVE_FOV: {
        int ang = Math.max(2, Math.min(2046, lay.angle)); float n = lay.near, fr = lay.far;
        if (n <= 0 || fr <= n) return;
        float sx = 1.0f / (float) Math.tan(ang / 4096.0 * Math.PI), sy = sx * (W / H);
        P[0] = sx; P[2] = tx; P[5] = -sy; P[6] = -ty; P[10] = (fr + n) / (fr - n); P[11] = -2.0f * fr * n / (fr - n); P[14] = 1; break;
      }
      default: {   // PERSPECTIVE_WH
        float n = lay.near, fr = lay.far;
        if (n <= 0 || fr <= n || lay.perspectiveWidth == 0 || lay.perspectiveHeight == 0) return;
        float sx = 2.0f * n / (lay.perspectiveWidth / 4096.0f), sy = 2.0f * n / (lay.perspectiveHeight / 4096.0f);
        P[0] = sx; P[2] = tx; P[5] = -sy; P[6] = -ty; P[10] = (fr + n) / (fr - n); P[11] = -2.0f * fr * n / (fr - n); P[14] = 1; break;
      }
    }
    for (int k = 0; k < 4; k++) {
      float p0 = P[k * 4], p1 = P[k * 4 + 1], p2 = P[k * 4 + 2], p3 = P[k * 4 + 3];
      mvp[k * 4] = p0 * r00 + p1 * r10 + p2 * r20; mvp[k * 4 + 1] = p0 * r01 + p1 * r11 + p2 * r21; mvp[k * 4 + 2] = p0 * r02 + p1 * r12 + p2 * r22;
      mvp[k * 4 + 3] = p0 * t0 + p1 * t1 + p2 * t2 + p3;
    }
    System.arraycopy(mvp, 0, fp, 0, 16);
    // ---- iluminación por vértice (espacio de la cámara)
    Light light = eff.light; boolean lighting = light != null && f.skinN != null; boolean toon = lighting && eff.shading == Effect3D.TOON_SHADING;
    if (lighting) {
      float amb = Math.max(0, Math.min(4096, light.ambIntensity)) / 4096f, dirI = Math.max(0, Math.min(16384, light.dirIntensity)) / 4096f;
      float lx = light.direction.x, ly = light.direction.y, lz = light.direction.z, ll = (float) Math.sqrt(lx * lx + ly * ly + lz * lz);
      if (ll == 0) ll = 1; ll = -1.0f / ll; lx *= ll; ly *= ll; lz *= ll;
      if (lit.length < f.nV) lit = new float[f.nV];
      float[] n = f.skinN;
      for (int v = 0, k = 0; v < f.nV; v++, k += 3) {
        float nx = n[k] * r00 + n[k + 1] * r01 + n[k + 2] * r02, ny = n[k] * r10 + n[k + 1] * r11 + n[k + 2] * r12, nz = n[k] * r20 + n[k + 1] * r21 + n[k + 2] * r22;
        float nl = (float) Math.sqrt(nx * nx + ny * ny + nz * nz);
        float d = nl > 0 ? (nx * lx + ny * ly + nz * lz) / nl : 0; if (d < 0) d = 0;
        float li = amb + dirI * d; lit[v] = li > 1 ? 1 : li;
      }
    }
    // ---- posiciones por esquina (se recalculan solo si cambió la pose)
    if (f.posGen != f.skinGen || f.posT == null) {
      f.posT = new float[f.nT * 9]; f.posC = new float[f.nC * 9];
      float[] sv = f.skinV;
      for (int i = 0, n = f.nT * 3; i < n; i++) { int v = f.tIdx[i] * 3, o = i * 3; f.posT[o] = sv[v]; f.posT[o + 1] = sv[v + 1]; f.posT[o + 2] = sv[v + 2]; }
      for (int i = 0, n = f.nC * 3; i < n; i++) { int v = f.cIdx[i] * 3, o = i * 3; f.posC[o] = sv[v]; f.posC[o + 1] = sv[v + 1]; f.posC[o + 2] = sv[v + 2]; }
      f.posGen = f.skinGen;
    }
    // ---- profundidad: cada figura tiene su propio z-buffer (el original lo limpia tras cada drawFigure)
    clear0(fb, depth, fw, x0, y0, x1, y1, 0, false, true);
    ip[0] = fw; ip[1] = fh; ip[2] = x0; ip[3] = y0; ip[4] = x1; ip[5] = y1; ip[6] = 0; ip[7] = 0; ip[8] = fw; ip[9] = fh;
    fp[16] = 1; fp[17] = 0; fp[18] = 0; fp[19] = 0; fp[20] = 1; fp[21] = 0; fp[22] = 0; fp[26] = 0; fp[27] = 0;
    boolean semi = eff.isTransparency;
    for (int pass = 0; pass < 2; pass++) {
      if (pass == 1 && !semi) break;
      drawGroups(f, f.tGroups, true, pass, semi, lighting, toon, eff);
      drawGroups(f, f.cGroups, false, pass, semi, lighting, toon, eff);
    }
  }

  private void drawGroups(Figure f, int[] groups, boolean textured, int pass, boolean semi, boolean lighting, boolean toon, Effect3D eff) {
    int[] idx = textured ? f.tIdx : f.cIdx, flags = textured ? f.tFlags : f.cFlags, pat = textured ? f.tPat : f.cPat; float[] pos = textured ? f.posT : f.posC;
    for (int g = 0; g < groups.length; g += 6) {
      int blend = groups[g], face = groups[g + 1], dbl = groups[g + 2], trans = groups[g + 3], start = groups[g + 4], cnt = groups[g + 5];
      if (!semi) blend = 0;                                // sin transparencia: todo se dibuja opaco
      if ((blend == 0) != (pass == 0)) continue;
      Texture tex = null;
      if (textured) {
        if (f.textures == null) continue;
        tex = f.textureIndex >= 0 ? f.textures[f.textureIndex] : (face < f.textures.length ? f.textures[face] : null);
        if (tex == null) continue;
      }
      if (idxBuf.length < cnt * 3) idxBuf = new int[cnt * 3];
      boolean needCol = lighting || !textured || blend != 0;
      int total = (textured ? f.nT : f.nC) * 12; if (needCol && colBuf.length < total) colBuf = new byte[total];
      int n = 0, alpha = blend == 2 || blend == 6 ? 128 : 255, pattern = f.pattern;
      for (int t = start, end = start + cnt; t < end; t++) {
        int pp = pat[t]; if ((pp & pattern) != pp) continue;
        int c = t * 3; idxBuf[n * 3] = c; idxBuf[n * 3 + 1] = c + 1; idxBuf[n * 3 + 2] = c + 2;
        if (needCol) {
          int fl = flags[t]; float li = 1.0f;
          if (lighting && (fl & Figure.F_LIGHT) != 0) {
            if (toon) {
              float avg = (lit[idx[c]] + lit[idx[c + 1]] + lit[idx[c + 2]]) / 3.0f;
              li = (avg < eff.toonThreshold / 255.0f ? eff.toonLow : eff.toonHigh) / 255.0f;
            }
            for (int k = 0; k < 3; k++) {
              float l = toon ? li : lit[idx[c + k]];
              int o = (c + k) * 4, g8 = (int) (l * 255.0f + 0.5f);
              if (textured) { colBuf[o] = (byte) g8; colBuf[o + 1] = (byte) g8; colBuf[o + 2] = (byte) g8; }
              else { int rgb = f.cRGB[t]; colBuf[o] = (byte) (((rgb >> 16) & 255) * g8 / 255); colBuf[o + 1] = (byte) (((rgb >> 8) & 255) * g8 / 255); colBuf[o + 2] = (byte) ((rgb & 255) * g8 / 255); }
              colBuf[o + 3] = (byte) alpha;
            }
          } else {
            for (int k = 0; k < 3; k++) {
              int o = (c + k) * 4;
              if (textured) { colBuf[o] = (byte) 255; colBuf[o + 1] = (byte) 255; colBuf[o + 2] = (byte) 255; }
              else { int rgb = f.cRGB[t]; colBuf[o] = (byte) (rgb >> 16); colBuf[o + 1] = (byte) (rgb >> 8); colBuf[o + 2] = (byte) rgb; }
              colBuf[o + 3] = (byte) alpha;
            }
          }
        }
        n++;
      }
      if (n == 0) continue;
      // las posiciones y UV de este grupo empiezan en la esquina start*3
      float[] gp = pos; Object tc = null; int tcc = 0;
      ip[10] = n * 3; ip[11] = 3; ip[12] = textured ? 2 : 0; ip[13] = needCol ? 4 : 0;
      ip[14] = dbl != 0 ? 0 : CULL_BACK;
      ip[15] = blend == 4 ? 2 : (blend == 0 ? 0 : 1); ip[16] = 1; ip[17] = blend == 0 ? 1 : 0; ip[27] = 1;
      ip[26] = trans != 0 ? 128 : 0; ip[23] = 0xFFFFFFFF; ip[24] = 0;
      int[] tp = null;
      if (textured) {
        tp = tex.argb; ip[18] = tex.w; ip[19] = tex.h; ip[20] = 1; ip[21] = 1; ip[22] = 0; ip[28] = 1; fp[20] = 1.0f / tex.w; tc = f.tUV;
        if (tex.w != tex.h) { float[] u = new float[f.tUV.length]; float kw = 1.0f / tex.w, kh = 1.0f / tex.h; for (int i = 0; i < u.length; i += 2) { u[i] = f.tUV[i] * kw; u[i + 1] = f.tUV[i + 1] * kh; } tc = u; fp[20] = 1; }
        tcc = 2;
      } else { ip[28] = 0; ip[18] = 0; ip[19] = 0; }
      draw0(fb, depth, gp, tc, needCol ? (Object) colBuf : null, idxBuf, tp, fp, ip);
    }
  }

  private static native void clear0(int[] fb, float[] depth, int fw, int x0, int y0, int x1, int y1, int color, boolean cc, boolean cd);
  private static native void draw0(int[] fb, float[] depth, Object pos, Object tc, Object col, int[] idx, int[] tex, float[] fp, int[] ip);
}
