package com.mascotcapsule.micro3d.v3;
public class FigureLayout {
  static final int PARALLEL_SCALE = 0x90000000, PARALLEL_SIZE = 0x91000000, PERSPECTIVE_FOV = 0x92000000, PERSPECTIVE_WH = 0x93000000;
  AffineTrans[] affineArray; AffineTrans affine; int scaleX, scaleY, centerX, centerY, parallelWidth, parallelHeight;
  int near, far, angle, perspectiveWidth, perspectiveHeight, projection;
  public FigureLayout() { this(null, 512, 512, 0, 0); }
  public FigureLayout(AffineTrans trans, int sx, int sy, int cx, int cy) { setAffineTrans(trans); centerX = cx; centerY = cy; setScale(sx, sy); }
  public final AffineTrans getAffineTrans() { return affine; }
  public final int getCenterX() { return centerX; }
  public final int getCenterY() { return centerY; }
  public final int getParallelHeight() { return parallelHeight; }
  public final int getParallelWidth() { return parallelWidth; }
  public final int getScaleX() { return scaleX; }
  public final int getScaleY() { return scaleY; }
  public final void selectAffineTrans(int idx) {
    if (affineArray == null || idx < 0 || idx >= affineArray.length) throw new IllegalArgumentException();
    affine = affineArray[idx];
  }
  public final void setAffineTrans(AffineTrans t) { affine = t == null ? new AffineTrans() : t; if (t == null) affine.setIdentity(); affineArray = null; }
  public final void setAffineTrans(AffineTrans[] t) { setAffineTransArray(t); }
  public final void setAffineTransArray(AffineTrans[] t) {
    if (t == null) throw new NullPointerException();
    if (t.length == 0) throw new IllegalArgumentException();
    for (int i = 0; i < t.length; i++) if (t[i] == null) throw new NullPointerException();
    affineArray = t; affine = t[0];
  }
  public final void setCenter(int cx, int cy) { centerX = cx; centerY = cy; }
  public final void setParallelSize(int w, int h) { if (w < 0 || h < 0) throw new IllegalArgumentException(); parallelWidth = w; parallelHeight = h; projection = PARALLEL_SIZE; }
  public final void setPerspective(int zNear, int zFar, int a) {
    if (zNear >= zFar || zNear < 1 || zFar > 32767 || a < 1 || a > 2047) throw new IllegalArgumentException();
    near = zNear; far = zFar; angle = a; projection = PERSPECTIVE_FOV;
  }
  public final void setPerspective(int zNear, int zFar, int w, int h) {
    if (zNear >= zFar || zNear < 1 || zFar > 32767 || w < 0 || h < 0) throw new IllegalArgumentException();
    near = zNear; far = zFar; perspectiveWidth = w; perspectiveHeight = h; projection = PERSPECTIVE_WH;
  }
  public final void setScale(int sx, int sy) { scaleX = sx; scaleY = sy; projection = PARALLEL_SCALE; }
}
