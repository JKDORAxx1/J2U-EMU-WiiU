package com.mascotcapsule.micro3d.v3;
import java.io.IOException;
import java.io.InputStream;
/** Textura Mascot Capsule: BMP de 8 bits con paleta; el índice 0 es transparente. */
public class Texture {
  final boolean forModel; int w, h; int[] argb;
  public Texture(byte[] b, boolean isForModel) {
    if (b == null) throw new NullPointerException();
    forModel = isForModel;
    try { parse(b); } catch (IOException e) { throw new RuntimeException(e.toString()); }
  }
  public Texture(String name, boolean isForModel) throws IOException {
    if (name == null) throw new NullPointerException();
    forModel = isForModel;
    byte[] b = readResource(name);
    if (b == null) throw new IOException("Resource not found: " + name);
    parse(b);
  }
  public final void dispose() {}

  static byte[] readResource(String name) throws IOException {
    InputStream is = Texture.class.getResourceAsStream(name.startsWith("/") ? name : "/" + name);
    if (is == null) return null;
    try {
      java.io.ByteArrayOutputStream bo = new java.io.ByteArrayOutputStream(); byte[] buf = new byte[1024]; int n;
      while ((n = is.read(buf, 0, buf.length)) > 0) bo.write(buf, 0, n);
      return bo.toByteArray();
    } finally { is.close(); }
  }
  private static int u8(byte[] d, int p) { return d[p] & 0xff; }
  private static int u16(byte[] d, int p) { return (d[p] & 0xff) | ((d[p + 1] & 0xff) << 8); }
  private static int i32(byte[] d, int p) { return (d[p] & 0xff) | ((d[p + 1] & 0xff) << 8) | ((d[p + 2] & 0xff) << 16) | (d[p + 3] << 24); }
  private void parse(byte[] d) throws IOException {
    if (d.length < 26 || d[0] != 'B' || d[1] != 'M') throw new IOException("Not a BMP");
    int raster = i32(d, 10), dib = i32(d, 14), width, height, bpp; boolean bottomUp;
    if (dib == 12) { width = u16(d, 18); height = u16(d, 20); bpp = u16(d, 24); bottomUp = true; }
    else if (dib >= 40) {
      width = i32(d, 18); int hh = i32(d, 22); bottomUp = hh >= 0; height = hh < 0 ? -hh : hh; bpp = u16(d, 28);
      if (i32(d, 30) != 0) throw new IOException("Compressed BMP not supported");
    } else throw new IOException("Unsupported BMP header " + dib);
    if (bpp != 8) throw new IOException("Unsupported BMP depth " + bpp);
    if (width <= 0 || height <= 0 || width > 1024 || height > 1024) throw new IOException("Bad BMP size");
    int pal = 14 + dib, entry = dib == 12 ? 3 : 4, stride = (width + 3) & ~3;
    w = width; h = height; argb = new int[w * h];
    for (int y = 0; y < height; y++) {
      int srcRow = bottomUp ? height - 1 - y : y, p = raster + srcRow * stride;
      for (int x = 0; x < width; x++) {
        int idx = u8(d, p + x), q = pal + idx * entry;
        argb[y * w + x] = idx == 0 ? 0 : (0xFF000000 | (u8(d, q + 2) << 16) | (u8(d, q + 1) << 8) | u8(d, q));
        // el índice 0 es el color transparente, pero conservamos su RGB por si el modelo no usa transparencia
        if (idx == 0) argb[y * w + x] = (u8(d, q + 2) << 16) | (u8(d, q + 1) << 8) | u8(d, q);
      }
    }
  }
}
