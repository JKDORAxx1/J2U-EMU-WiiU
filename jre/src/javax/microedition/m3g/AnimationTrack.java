package javax.microedition.m3g;
/** Une una secuencia de fotogramas clave con una propiedad de un objeto y con el controlador que la reproduce. */
public class AnimationTrack extends Object3D {
  public static final int ALPHA = 256, AMBIENT_COLOR = 257, COLOR = 258, CROP = 259, DENSITY = 260, DIFFUSE_COLOR = 261, EMISSIVE_COLOR = 262,
      FAR_DISTANCE = 263, FIELD_OF_VIEW = 264, INTENSITY = 265, MORPH_WEIGHTS = 266, NEAR_DISTANCE = 267, ORIENTATION = 268, PICKABILITY = 269,
      SCALE = 270, SHININESS = 271, SPECULAR_COLOR = 272, SPOT_ANGLE = 273, SPOT_EXPONENT = 274, TRANSLATION = 275, TRANSPARENCY = 276, VISIBILITY = 277;
  private KeyframeSequence seq; private AnimationController ctl; private int prop;
  public AnimationTrack(KeyframeSequence s, int property) {
    if (s == null) throw new NullPointerException();
    if (property < ALPHA || property > VISIBILITY) throw new IllegalArgumentException();
    seq = s; prop = property;
  }
  public void setController(AnimationController c) { ctl = c; }
  public AnimationController getController() { return ctl; }
  public KeyframeSequence getKeyframeSequence() { return seq; }
  public int getTargetProperty() { return prop; }
}
