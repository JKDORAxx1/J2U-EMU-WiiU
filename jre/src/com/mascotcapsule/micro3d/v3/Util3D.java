package com.mascotcapsule.micro3d.v3;
/** Mascot Capsule Micro3D v3: funciones matemáticas en coma fija (ángulos: 4096 = vuelta completa, valores: 4096 = 1.0). */
public class Util3D {
  public static int sqrt(int p) {
    if (p == 0) return 0;
    double a;
    if (p < 0) { if (p > 0xfffd0002) return 0xffff; a = p & 0xffffffffL; } else a = p;
    return (int) Math.round(Math.sqrt(a));
  }
  public static int sin(int p) { return (int) Math.round(Math.sin(p * Math.PI / 2048) * 4096); }
  public static int cos(int p) { return sin(p + 1024); }
  static int isqrt(int x) { return x <= 0 ? 0 : (int) Math.round(Math.sqrt(x)); }
}
