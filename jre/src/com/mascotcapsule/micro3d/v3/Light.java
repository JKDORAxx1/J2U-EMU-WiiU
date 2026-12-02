package com.mascotcapsule.micro3d.v3;
public class Light {
  Vector3D direction; int dirIntensity, ambIntensity;
  public Light() { direction = new Vector3D(0, 0, 4096); dirIntensity = 4096; ambIntensity = 4096; }
  public Light(Vector3D dir, int dirIntensity, int ambIntensity) {
    if (dir == null) throw new NullPointerException();
    direction = new Vector3D(dir); this.dirIntensity = dirIntensity; this.ambIntensity = ambIntensity;
  }
  public final int getAmbientIntensity() { return ambIntensity; }
  public final int getAmbIntensity() { return ambIntensity; }
  public Vector3D getDirection() { return direction; }
  public final int getDirIntensity() { return dirIntensity; }
  public final Vector3D getParallelLightDirection() { return direction; }
  public final int getParallelLightIntensity() { return dirIntensity; }
  public final void setAmbientIntensity(int p) { ambIntensity = p; }
  public final void setAmbIntensity(int p) { ambIntensity = p; }
  public final void setDirection(Vector3D v) { if (v == null) throw new NullPointerException(); direction = new Vector3D(v); }
  public final void setDirIntensity(int p) { dirIntensity = p; }
  public final void setParallelLightDirection(Vector3D v) { setDirection(v); }
  public final void setParallelLightIntensity(int p) { dirIntensity = p; }
}
