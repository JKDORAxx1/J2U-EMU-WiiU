package javax.microedition.lcdui.game;
import javax.microedition.lcdui.*;
public class Sprite extends Layer {
  public static final int TRANS_NONE = 0, TRANS_ROT90 = 5, TRANS_ROT180 = 3, TRANS_ROT270 = 6, TRANS_MIRROR = 2, TRANS_MIRROR_ROT90 = 7, TRANS_MIRROR_ROT180 = 1, TRANS_MIRROR_ROT270 = 4;
  private Image img; private int fw, fh, frames, cols; private int[] seq; private int seqIdx, transform;
  private int refX, refY, cx, cy, cw, ch;
  public Sprite(Image i) { super(i.getWidth(), i.getHeight()); init(i, i.getWidth(), i.getHeight()); }
  public Sprite(Image i, int fw, int fh) {
    super(fw, fh);
    if (fw < 1 || fh < 1 || i.getWidth() % fw != 0 || i.getHeight() % fh != 0) throw new IllegalArgumentException();
    init(i, fw, fh);
  }
  public Sprite(Sprite s) {
    super(s.width, s.height);
    img = s.img; fw = s.fw; fh = s.fh; frames = s.frames; cols = s.cols; seq = new int[s.seq.length]; System.arraycopy(s.seq, 0, seq, 0, seq.length);
    seqIdx = s.seqIdx; transform = s.transform; refX = s.refX; refY = s.refY; cx = s.cx; cy = s.cy; cw = s.cw; ch = s.ch; x = s.x; y = s.y; visible = s.visible;
  }
  private void init(Image i, int fw, int fh) {
    img = i; this.fw = fw; this.fh = fh; cols = i.getWidth() / fw; frames = cols * (i.getHeight() / fh);
    seq = new int[frames]; for (int k = 0; k < frames; k++) seq[k] = k;
    seqIdx = 0; transform = 0; refX = 0; refY = 0; cx = 0; cy = 0; cw = fw; ch = fh; width = fw; height = fh;
  }
  public void setImage(Image i, int fw, int fh) {
    if (fw < 1 || fh < 1 || i.getWidth() % fw != 0 || i.getHeight() % fh != 0) throw new IllegalArgumentException();
    int oldFrames = frames, ow = fw, oh = fh;
    int nf = (i.getWidth() / fw) * (i.getHeight() / fh);
    int keepW = this.fw, keepH = this.fh;
    img = i; this.fw = fw; this.fh = fh; cols = i.getWidth() / fw; frames = nf;
    if (nf < oldFrames) { seq = new int[nf]; for (int k = 0; k < nf; k++) seq[k] = k; seqIdx = 0; }
    else if (nf != oldFrames) { seq = new int[nf]; for (int k = 0; k < nf; k++) seq[k] = k; seqIdx = 0; }
    if (keepW != fw || keepH != fh) { cx = 0; cy = 0; cw = fw; ch = fh; refX = 0; refY = 0; }
    applySize();
  }
  private void applySize() { width = transform >= 4 ? fh : fw; height = transform >= 4 ? fw : fh; }
  public void defineReferencePixel(int rx, int ry) { refX = rx; refY = ry; }
  public void setRefPixelPosition(int px, int py) { int[] r = refInTransformed(); x = px - r[0]; y = py - r[1]; }
  public int getRefPixelX() { return x + refInTransformed()[0]; }
  public int getRefPixelY() { return y + refInTransformed()[1]; }
  private int[] pt(int px, int py, int t) {
    int nx, ny;
    switch (t) {
      case TRANS_MIRROR: nx = fw - 1 - px; ny = py; break;
      case TRANS_MIRROR_ROT180: nx = px; ny = fh - 1 - py; break;
      case TRANS_ROT180: nx = fw - 1 - px; ny = fh - 1 - py; break;
      case TRANS_ROT90: nx = fh - 1 - py; ny = px; break;
      case TRANS_ROT270: nx = py; ny = fw - 1 - px; break;
      case TRANS_MIRROR_ROT90: nx = fh - 1 - py; ny = fw - 1 - px; break;
      case TRANS_MIRROR_ROT270: nx = py; ny = px; break;
      default: nx = px; ny = py;
    }
    return new int[] { nx, ny };
  }
  private int[] refInTransformed() { return pt(refX, refY, transform); }
  public void setFrame(int f) { if (f < 0 || f >= seq.length) throw new IndexOutOfBoundsException(); seqIdx = f; }
  public final int getFrame() { return seqIdx; }
  public int getRawFrameCount() { return frames; }
  public int getFrameSequenceLength() { return seq.length; }
  public void nextFrame() { seqIdx = (seqIdx + 1) % seq.length; }
  public void prevFrame() { seqIdx = (seqIdx + seq.length - 1) % seq.length; }
  public void setFrameSequence(int[] s) {
    if (s == null) { seq = new int[frames]; for (int k = 0; k < frames; k++) seq[k] = k; seqIdx = 0; return; }
    if (s.length < 1) throw new IllegalArgumentException();
    for (int k = 0; k < s.length; k++) if (s[k] < 0 || s[k] >= frames) throw new ArrayIndexOutOfBoundsException();
    seq = new int[s.length]; System.arraycopy(s, 0, seq, 0, s.length); seqIdx = 0;
  }
  public void setTransform(int t) {
    if (t < 0 || t > 7) throw new IllegalArgumentException();
    int[] before = refInTransformed(); int rx = x + before[0], ry = y + before[1];
    transform = t; applySize();
    int[] after = refInTransformed(); x = rx - after[0]; y = ry - after[1];
  }
  public void defineCollisionRectangle(int x, int y, int w, int h) { if (w < 0 || h < 0) throw new IllegalArgumentException(); cx = x; cy = y; cw = w; ch = h; }
  private int[] collRect() {   // en coordenadas de pantalla, con la transformación aplicada
    int[] a = pt(cx, cy, transform), b = pt(cx + cw - 1, cy + ch - 1, transform);
    int x0 = Math.min(a[0], b[0]), y0 = Math.min(a[1], b[1]), x1 = Math.max(a[0], b[0]), y1 = Math.max(a[1], b[1]);
    return new int[] { x + x0, y + y0, x1 - x0 + 1, y1 - y0 + 1 };
  }
  private boolean opaque(int sx, int sy) {   // sx,sy: píxel de pantalla relativo al sprite transformado
    int[] src = inverse(sx, sy);
    if (src == null) return false;
    int f = seq[seqIdx];
    int ix = (f % cols) * fw + src[0], iy = (f / cols) * fh + src[1];
    int[] one = new int[1];
    img.getRGB(one, 0, 1, ix, iy, 1, 1);
    return (one[0] >>> 24) != 0;
  }
  private int[] inverse(int tx, int ty) {
    int px, py;
    switch (transform) {
      case TRANS_MIRROR: px = fw - 1 - tx; py = ty; break;
      case TRANS_MIRROR_ROT180: px = tx; py = fh - 1 - ty; break;
      case TRANS_ROT180: px = fw - 1 - tx; py = fh - 1 - ty; break;
      case TRANS_ROT90: px = ty; py = fh - 1 - tx; break;
      case TRANS_ROT270: px = fw - 1 - ty; py = tx; break;
      case TRANS_MIRROR_ROT90: px = fw - 1 - ty; py = fh - 1 - tx; break;
      case TRANS_MIRROR_ROT270: px = ty; py = tx; break;
      default: px = tx; py = ty;
    }
    if (px < 0 || py < 0 || px >= fw || py >= fh) return null;
    return new int[] { px, py };
  }
  public final boolean collidesWith(Sprite s, boolean pixel) {
    if (!visible || !s.visible) return false;
    int[] a = collRect(), b = s.collRect();
    int x0 = Math.max(a[0], b[0]), y0 = Math.max(a[1], b[1]), x1 = Math.min(a[0] + a[2], b[0] + b[2]), y1 = Math.min(a[1] + a[3], b[1] + b[3]);
    if (x0 >= x1 || y0 >= y1) return false;
    if (!pixel) return true;
    for (int yy = y0; yy < y1; yy++) for (int xx = x0; xx < x1; xx++) if (opaque(xx - x, yy - y) && s.opaque(xx - s.x, yy - s.y)) return true;
    return false;
  }
  public final boolean collidesWith(TiledLayer t, boolean pixel) {
    if (!visible || !t.visible) return false;
    int[] a = collRect();
    int c0 = Math.max(0, (a[0] - t.x) / t.tw), c1 = Math.min(t.cols - 1, (a[0] + a[2] - 1 - t.x) / t.tw);
    int r0 = Math.max(0, (a[1] - t.y) / t.th), r1 = Math.min(t.rows - 1, (a[1] + a[3] - 1 - t.y) / t.th);
    for (int r = r0; r <= r1; r++) for (int c = c0; c <= c1; c++) {
      if (t.cells[r][c] == 0) continue;
      if (!pixel) return true;
      int tx0 = t.x + c * t.tw, ty0 = t.y + r * t.th;
      int x0 = Math.max(a[0], tx0), y0 = Math.max(a[1], ty0), x1 = Math.min(a[0] + a[2], tx0 + t.tw), y1 = Math.min(a[1] + a[3], ty0 + t.th);
      for (int yy = y0; yy < y1; yy++) for (int xx = x0; xx < x1; xx++) if (opaque(xx - x, yy - y)) return true;
    }
    return false;
  }
  public final boolean collidesWith(Image i, int ix, int iy, boolean pixel) {
    if (!visible) return false;
    int[] a = collRect();
    int x0 = Math.max(a[0], ix), y0 = Math.max(a[1], iy), x1 = Math.min(a[0] + a[2], ix + i.getWidth()), y1 = Math.min(a[1] + a[3], iy + i.getHeight());
    if (x0 >= x1 || y0 >= y1) return false;
    if (!pixel) return true;
    int[] one = new int[1];
    for (int yy = y0; yy < y1; yy++) for (int xx = x0; xx < x1; xx++) { i.getRGB(one, 0, 1, xx - ix, yy - iy, 1, 1); if ((one[0] >>> 24) != 0 && opaque(xx - x, yy - y)) return true; }
    return false;
  }
  public final void paint(Graphics g) {
    if (!visible) return;
    int f = seq[seqIdx];
    g.drawRegion(img, (f % cols) * fw, (f / cols) * fh, fw, fh, transform, x, y, Graphics.TOP | Graphics.LEFT);
  }
}
