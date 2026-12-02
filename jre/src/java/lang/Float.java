package java.lang;
public final class Float extends Number {
  private final float value;
  public Float(float v) { value = v; }
  public static Float valueOf(float v) { return new Float(v); }
  public int intValue() { return (int) value; }
  public long longValue() { return (long) value; }
  public float floatValue() { return (float) value; }
  public double doubleValue() { return (double) value; }
  public boolean isNaN() { return value != value; }
  public boolean isInfinite() { return value == POSITIVE_INFINITY || value == NEGATIVE_INFINITY; }
  public static boolean isNaN(float v) { return v != v; }
  public static boolean isInfinite(float v) { return v == POSITIVE_INFINITY || v == NEGATIVE_INFINITY; }
  public static int compare(float a, float b) { return a < b ? -1 : (a > b ? 1 : 0); }
  public static native int floatToIntBits(float f);
  public static native float intBitsToFloat(int i);
  public static native String toString0(float f);
  public static final float MAX_VALUE = 3.4028235E38f, MIN_VALUE = 1.4E-45f, POSITIVE_INFINITY = 1.0f / 0.0f, NEGATIVE_INFINITY = -1.0f / 0.0f, NaN = 0.0f / 0.0f;
  public static float parseFloat(String s) throws NumberFormatException { return (float) Double.parse0(s); }
  public static Float valueOf(String s) throws NumberFormatException { return new Float(parseFloat(s)); }
  public int hashCode() { return floatToIntBits(value); }
  public boolean equals(Object o) { return o instanceof Float && floatToIntBits(((Float) o).value) == floatToIntBits(value); }
  public static String toString(float f) { return toString0(f); }
  public String toString() { return toString0(value); }
}
