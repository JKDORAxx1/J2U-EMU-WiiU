package java.lang;
public final class Short extends Number {
  public static final short MIN_VALUE = -32768, MAX_VALUE = 32767;
  private final short value;
  public Short(short v) { value = v; }
  public static Short valueOf(short v) { return new Short(v); }
  public static short parseShort(String s) throws NumberFormatException {
    int i = Integer.parseInt(s, 10);
    if (i < -32768 || i > 32767) throw new NumberFormatException("Value out of range. Value:\"" + s + "\" Radix:10");
    return (short) i;
  }
  public int intValue() { return value; }
  public long longValue() { return value; }
  public float floatValue() { return value; }
  public double doubleValue() { return value; }
  public short shortValue() { return value; }
  public String toString() { return Integer.toString(value); }
  public int hashCode() { return value; }
  public boolean equals(Object o) { return o instanceof Short && ((Short) o).value == value; }
}
