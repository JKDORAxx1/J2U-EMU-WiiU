package java.lang;
public final class Double extends Number {
  private final double value;
  public Double(double v) { value = v; }
  public static Double valueOf(double v) { return new Double(v); }
  public int intValue() { return (int) value; }
  public long longValue() { return (long) value; }
  public float floatValue() { return (float) value; }
  public double doubleValue() { return (double) value; }
  public boolean isNaN() { return value != value; }
  public boolean isInfinite() { return value == POSITIVE_INFINITY || value == NEGATIVE_INFINITY; }
  public static boolean isNaN(double v) { return v != v; }
  public static boolean isInfinite(double v) { return v == POSITIVE_INFINITY || v == NEGATIVE_INFINITY; }
  public static int compare(double a, double b) { return a < b ? -1 : (a > b ? 1 : 0); }
  public static native long doubleToLongBits(double d);
  public static native double longBitsToDouble(long l);
  static native String toString0(double d);
  static native double parse0(String s);
  public static final double MAX_VALUE = 1.7976931348623157E308, MIN_VALUE = 4.9E-324, POSITIVE_INFINITY = 1.0 / 0.0, NEGATIVE_INFINITY = -1.0 / 0.0, NaN = 0.0 / 0.0;
  public static double parseDouble(String s) throws NumberFormatException { return parse0(s); }
  public static Double valueOf(String s) throws NumberFormatException { return new Double(parse0(s)); }
  public int hashCode() { long b = doubleToLongBits(value); return (int) (b ^ (b >>> 32)); }
  public boolean equals(Object o) { return o instanceof Double && doubleToLongBits(((Double) o).value) == doubleToLongBits(value); }
  public static String toString(double d) { return toString0(d); }
  public String toString() { return toString0(value); }
}
