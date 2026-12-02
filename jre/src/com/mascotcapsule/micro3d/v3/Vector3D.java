package com.mascotcapsule.micro3d.v3;
public class Vector3D {
  public int x, y, z;
  public Vector3D() {}
  public Vector3D(int x, int y, int z) { this.x = x; this.y = y; this.z = z; }
  public Vector3D(Vector3D v) { if (v == null) throw new NullPointerException(); x = v.x; y = v.y; z = v.z; }
  public final int getX() { return x; }
  public final int getY() { return y; }
  public final int getZ() { return z; }
  public final int innerProduct(Vector3D v) { if (v == null) throw new NullPointerException(); return x * v.x + y * v.y + z * v.z; }
  public static int innerProduct(Vector3D a, Vector3D b) { if (a == null) throw new NullPointerException(); return a.innerProduct(b); }
  public final void outerProduct(Vector3D v) {
    if (v == null) throw new NullPointerException();
    int ox = x, oy = y, oz = z;
    x = oy * v.z - oz * v.y; y = oz * v.x - ox * v.z; z = ox * v.y - oy * v.x;
  }
  public static Vector3D outerProduct(Vector3D a, Vector3D b) {
    if (a == null || b == null) throw new NullPointerException();
    return new Vector3D(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
  }
  public final void set(int x, int y, int z) { this.x = x; this.y = y; this.z = z; }
  public final void set(Vector3D v) { if (v == null) throw new NullPointerException(); x = v.x; y = v.y; z = v.z; }
  public final void setX(int x) { this.x = x; }
  public final void setY(int y) { this.y = y; }
  public final void setZ(int z) { this.z = z; }
  /** Normaliza a longitud 4096. */
  public final void unit() {
    int px = x, py = y, pz = z;
    int m = Math.abs(px) | Math.abs(py) | Math.abs(pz), lz = 32;
    while (m != 0) { m >>>= 1; lz--; }
    int shift = lz - 17;
    if (shift > 0) { px <<= shift; py <<= shift; pz <<= shift; }
    else if (shift < 0) { shift = -shift; px >>= shift; py >>= shift; pz >>= shift; }
    int i = Util3D.sqrt(px * px + py * py + pz * pz);
    if (i != 0) { x = (px << 12) / i; y = (py << 12) / i; z = (pz << 12) / i; }
    else { x = 0; y = 0; z = 4096; }
  }
}
