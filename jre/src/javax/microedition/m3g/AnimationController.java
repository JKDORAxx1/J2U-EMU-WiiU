package javax.microedition.m3g;
/** Controla cuándo y a qué velocidad se reproducen las pistas de animación que lo usan (JSR-184). */
public class AnimationController extends Object3D {
  private float speed = 1, weight = 1, refSeq = 0;
  private int activeStart = 0, activeEnd = 0, refWorld = 0;
  public AnimationController() {}
  public void setActiveInterval(int start, int end) {
    if (start > end) throw new IllegalArgumentException();
    activeStart = start; activeEnd = end;
  }
  public int getActiveIntervalStart() { return activeStart; }
  public int getActiveIntervalEnd() { return activeEnd; }
  public void setSpeed(float s, int worldTime) { refSeq = getPosition(worldTime); refWorld = worldTime; speed = s; }
  public float getSpeed() { return speed; }
  public void setWeight(float w) { if (w < 0) throw new IllegalArgumentException(); weight = w; }
  public float getWeight() { return weight; }
  public void setPosition(float seqTime, int worldTime) { refSeq = seqTime; refWorld = worldTime; }
  public float getPosition(int worldTime) { return refSeq + speed * (worldTime - refWorld); }
  public int getRefWorldTime() { return refWorld; }
  /** Activo si el intervalo es (0,0) (siempre) o el tiempo cae dentro de [inicio, fin). */
  boolean isActive(int worldTime) { return activeStart == activeEnd || (worldTime >= activeStart && worldTime < activeEnd); }
}
