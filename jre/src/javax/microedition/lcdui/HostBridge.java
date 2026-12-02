package javax.microedition.lcdui;
/** Puente interno (no es API J2ME): da acceso a los píxeles de Graphics/Image a M3G y a Nokia UI. */
public final class HostBridge {
  private HostBridge() {}
  public static int[] pixels(Object o) { if (o instanceof Graphics) return ((Graphics) o).px; if (o instanceof Image) return ((Image) o).data; return null; }
  public static int width(Object o) { if (o instanceof Graphics) return ((Graphics) o).sw; if (o instanceof Image) return ((Image) o).w; return 0; }
  public static int height(Object o) { if (o instanceof Graphics) return ((Graphics) o).sh; if (o instanceof Image) return ((Image) o).h; return 0; }
  /** out = {translateX, translateY, clipX0, clipY0, clipX1, clipY1} (coordenadas absolutas de la superficie) */
  public static void state(Object o, int[] out) {
    if (o instanceof Graphics) { Graphics g = (Graphics) o; out[0] = g.tx; out[1] = g.ty; out[2] = g.cx0; out[3] = g.cy0; out[4] = g.cx1; out[5] = g.cy1; }
    else { out[0] = 0; out[1] = 0; out[2] = 0; out[3] = 0; out[4] = width(o); out[5] = height(o); }
  }
  public static void setArgb(Graphics g, int argb) { g.argb = argb; }
  public static int getArgb(Graphics g) { return g.argb; }
}
