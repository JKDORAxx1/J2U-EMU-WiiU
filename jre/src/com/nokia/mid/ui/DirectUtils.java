package com.nokia.mid.ui;
import javax.microedition.lcdui.Graphics;
import javax.microedition.lcdui.Image;
public class DirectUtils {
  private DirectUtils() {}
  public static DirectGraphics getDirectGraphics(Graphics g) { return new DirectGraphicsImpl(g); }
  public static Image createImage(int w, int h, int argb) {
    int[] p = new int[w * h]; for (int i = 0; i < p.length; i++) p[i] = argb;
    return Image.createRGBImage(p, w, h, true);
  }
  public static Image createImage(byte[] b, int off, int len) { return Image.createImage(b, off, len); }
}
