package javax.microedition.m3g;
public class TriangleStripArray extends IndexBuffer {
  public TriangleStripArray(int first, int[] strips) {
    if (strips == null) throw new NullPointerException();
    int tot = 0; for (int i = 0; i < strips.length; i++) { if (strips[i] < 3) throw new IllegalArgumentException(); tot += strips[i]; }
    int[] idx = new int[tot]; for (int i = 0; i < tot; i++) idx[i] = first + i;
    build(idx, strips);
  }
  public TriangleStripArray(int[] indices, int[] strips) {
    if (indices == null || strips == null) throw new NullPointerException();
    int tot = 0; for (int i = 0; i < strips.length; i++) { if (strips[i] < 3) throw new IllegalArgumentException(); tot += strips[i]; }
    if (tot > indices.length) throw new IllegalArgumentException();
    build(indices, strips);
  }
  private void build(int[] idx, int[] strips) {
    int nt = 0; for (int i = 0; i < strips.length; i++) nt += strips[i] - 2;
    tris = new int[nt * 3]; int o = 0, base = 0;
    for (int s = 0; s < strips.length; s++) {
      int len = strips[s];
      for (int k = 0; k < len - 2; k++) {
        if ((k & 1) == 0) { tris[o++] = idx[base + k]; tris[o++] = idx[base + k + 1]; }
        else { tris[o++] = idx[base + k + 1]; tris[o++] = idx[base + k]; }
        tris[o++] = idx[base + k + 2];
      }
      base += len;
    }
  }
}
