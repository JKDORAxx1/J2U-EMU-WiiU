package java.lang;
public final class Byte extends Number {
  public static final byte MIN_VALUE = -128, MAX_VALUE = 127;
  private final byte value;
  public Byte(byte v) { value = v; }
  public static Byte valueOf(byte v) { return new Byte(v); }
  public static byte parseByte(String s) throws NumberFormatException {
    int i = Integer.parseInt(s, 10);
    if (i < -128 || i > 127) throw new NumberFormatException("Value out of range. Value:\"" + s + "\" Radix:10");
    return (byte) i;
  }
  public int intValue() { return value; }
  public long longValue() { return value; }
  public float floatValue() { return value; }
  public double doubleValue() { return value; }
  public byte byteValue() { return value; }
  public String toString() { return Integer.toString(value); }
  public int hashCode() { return value; }
  public boolean equals(Object o) { return o instanceof Byte && ((Byte) o).value == value; }
}
