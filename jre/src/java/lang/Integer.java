package java.lang;
public final class Integer extends Number {
  public static final int MIN_VALUE = 0x80000000, MAX_VALUE = 0x7fffffff;
  private final int value;
  public Integer(int v) { value = v; }
  public static Integer valueOf(int v) { return new Integer(v); }
  public static Integer valueOf(String s) throws NumberFormatException { return new Integer(parseInt(s, 10)); }
  public static Integer valueOf(String s, int r) throws NumberFormatException { return new Integer(parseInt(s, r)); }
  public int intValue() { return value; }
  public long longValue() { return value; }
  public float floatValue() { return value; }
  public double doubleValue() { return value; }
  public byte byteValue() { return (byte) value; }
  public short shortValue() { return (short) value; }
  public String toString() { return toString(value, 10); }
  public int hashCode() { return value; }
  public boolean equals(Object o) { return o instanceof Integer && ((Integer) o).value == value; }
  public int compareTo(Integer o) { return compare(value, o.value); }
  public static int compare(int a, int b) { return a < b ? -1 : (a == b ? 0 : 1); }
  public static int parseInt(String s) throws NumberFormatException { return parseInt(s, 10); }
  public static int parseInt(String s, int radix) throws NumberFormatException {
    if (s == null) throw new NumberFormatException("null");
    int len = s.length();
    if (len == 0) throw new NumberFormatException("For input string: \"" + s + "\"");
    int i = 0; boolean neg = false;
    char first = s.charAt(0);
    if (first == '-' || first == '+') { neg = first == '-'; i = 1; if (len == 1) throw new NumberFormatException("For input string: \"" + s + "\""); }
    long result = 0;
    for (; i < len; i++) {
      int d = Character.digit(s.charAt(i), radix);
      if (d < 0) throw new NumberFormatException("For input string: \"" + s + "\"");
      result = result * radix + d;
      if (result > 2147483648L) throw new NumberFormatException("For input string: \"" + s + "\"");
    }
    if (neg) result = -result;
    if (result > 2147483647L || result < -2147483648L) throw new NumberFormatException("For input string: \"" + s + "\"");
    return (int) result;
  }
  public static String toString(int v) { return toString(v, 10); }
  public static String toString(int v, int radix) {
    if (radix < 2 || radix > 36) radix = 10;
    if (v == 0) return "0";
    char[] buf = new char[33];
    int pos = 33; boolean neg = v < 0;
    long n = v; if (neg) n = -n;
    while (n > 0) { buf[--pos] = Character.forDigit((int) (n % radix), radix); n /= radix; }
    if (neg) buf[--pos] = '-';
    return new String(buf, pos, 33 - pos);
  }
  private static String unsigned(int v, int shift) {
    if (v == 0) return "0";
    char[] buf = new char[32]; int pos = 32; int mask = (1 << shift) - 1;
    while (v != 0) { buf[--pos] = Character.forDigit(v & mask, 1 << shift); v >>>= shift; }
    return new String(buf, pos, 32 - pos);
  }
  public static String toHexString(int v) { return unsigned(v, 4); }
  public static String toOctalString(int v) { return unsigned(v, 3); }
  public static String toBinaryString(int v) { return unsigned(v, 1); }
}
