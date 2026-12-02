package javax.microedition.lcdui.game;
import javax.microedition.lcdui.*;
public class TiledLayer extends Layer {
  int cols, rows, tw, th; Image img; int[][] cells; int[] anim = new int[4]; int animCount; int tileCount;
  public TiledLayer(int cols, int rows, Image img, int tw, int th) {
    super(cols * tw, rows * th);
    if (cols < 1 || rows < 1 || tw < 1 || th < 1) throw new IllegalArgumentException();
    this.cols = cols; this.rows = rows; cells = new int[rows][cols];
    setStaticTileSet(img, tw, th);
  }
  public void setStaticTileSet(Image img, int tw, int th) {
    if (tw < 1 || th < 1 || img.getWidth() % tw != 0 || img.getHeight() % th != 0) throw new IllegalArgumentException();
    this.img = img; this.tw = tw; this.th = th; width = cols * tw; height = rows * th;
    tileCount = (img.getWidth() / tw) * (img.getHeight() / th);
  }
  public int createAnimatedTile(int idx) {
    if (idx < 0 || idx > tileCount) throw new IndexOutOfBoundsException();
    if (animCount == anim.length) { int[] n = new int[animCount * 2]; System.arraycopy(anim, 0, n, 0, animCount); anim = n; }
    anim[animCount] = idx; return -(++animCount);
  }
  public void setAnimatedTile(int at, int idx) { at = -at - 1; if (at < 0 || at >= animCount || idx < 0 || idx > tileCount) throw new IndexOutOfBoundsException(); anim[at] = idx; }
  public int getAnimatedTile(int at) { at = -at - 1; if (at < 0 || at >= animCount) throw new IndexOutOfBoundsException(); return anim[at]; }
  public void setCell(int c, int r, int t) {
    if (c < 0 || c >= cols || r < 0 || r >= rows) throw new IndexOutOfBoundsException();
    if (t > tileCount || -t > animCount) throw new IndexOutOfBoundsException();
    cells[r][c] = t;
  }
  public int getCell(int c, int r) { if (c < 0 || c >= cols || r < 0 || r >= rows) throw new IndexOutOfBoundsException(); return cells[r][c]; }
  public void fillCells(int c, int r, int nc, int nr, int t) {
    if (nc < 0 || nr < 0 || c < 0 || r < 0 || c + nc > cols || r + nr > rows) throw new IllegalArgumentException();
    for (int j = r; j < r + nr; j++) for (int i = c; i < c + nc; i++) setCell(i, j, t);
  }
  public final int getCellWidth() { return tw; }
  public final int getCellHeight() { return th; }
  public final int getColumns() { return cols; }
  public final int getRows() { return rows; }
  public final void paint(Graphics g) {
    if (!visible) return;
    int perRow = img.getWidth() / tw;
    int cx = g.getClipX(), cy = g.getClipY(), cw = g.getClipWidth(), ch = g.getClipHeight();
    int c0 = Math.max(0, (cx - x) / tw), c1 = Math.min(cols, (cx + cw - x + tw - 1) / tw);
    int r0 = Math.max(0, (cy - y) / th), r1 = Math.min(rows, (cy + ch - y + th - 1) / th);
    for (int r = r0; r < r1; r++) for (int c = c0; c < c1; c++) {
      int t = cells[r][c];
      if (t == 0) continue;
      if (t < 0) t = anim[-t - 1];
      if (t == 0) continue;
      t--;
      g.drawRegion(img, (t % perRow) * tw, (t / perRow) * th, tw, th, Sprite.TRANS_NONE, x + c * tw, y + r * th, Graphics.TOP | Graphics.LEFT);
    }
  }
}
