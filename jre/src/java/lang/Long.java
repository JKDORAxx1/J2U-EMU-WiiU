package java.lang;
public final class Long extends Number {
  public static final long MIN_VALUE = 0x8000000000000000L, MAX_VALUE = 0x7fffffffffffffffL;
  private final long value;
  public Long(long v) { value = v; }
  public static Long valueOf(long v) { return new Long(v); }
  public static Long valueOf(String s) throws NumberFormatException { return new Long(parseLong(s, 10)); }
  public int intValue() { return (int) value; }
  public long longValue() { return value; }
  public float floatValue() { return value; }
  public double doubleValue() { return value; }
  public String toString() { return toString(value, 10); }
  public int hashCode() { return (int) (value ^ (value >>> 32)); }
  public boolean equals(Object o) { return o instanceof Long && ((Long) o).value == value; }
  public int compareTo(Long o) { return value < o.value ? -1 : (value == o.value ? 0 : 1); }
  public static long parseLong(String s) throws NumberFormatException { return parseLong(s, 10); }
  public static long parseLong(String s, int radix) throws NumberFormatException {
    if (s == null) throw new NumberFormatException("null");
    int len = s.length();
    if (len == 0) throw new NumberFormatException("For input string: \"" + s + "\"");
    int i = 0; boolean neg = false;
    char first = s.charAt(0);
    if (first == '-' || first == '+') { neg = first == '-'; i = 1; if (len == 1) throw new NumberFormatException("For input string: \"" + s + "\""); }
    long result = 0;
    long limit = neg ? Long.MIN_VALUE : -Long.MAX_VALUE;
    for (; i < len; i++) {
      int d = Character.digit(s.charAt(i), radix);
      if (d < 0) throw new NumberFormatException("For input string: \"" + s + "\"");
      if (result < limit / radix) throw new NumberFormatException("For input string: \"" + s + "\"");
      result *= radix;
      if (result < limit + d) throw new NumberFormatException("For input string: \"" + s + "\"");
      result -= d;
    }
    return neg ? result : -result;
  }
  public static String toString(long v) { return toString(v, 10); }
  public static String toString(long v, int radix) {
    if (radix < 2 || radix > 36) radix = 10;
    if (v == 0) return "0";
    char[] buf = new char[65]; int pos = 65; boolean neg = v < 0;
    if (!neg) v = -v;
    while (v != 0) { buf[--pos] = Character.forDigit((int) -(v % radix), radix); v /= radix; }
    if (neg) buf[--pos] = '-';
    return new String(buf, pos, 65 - pos);
  }
  public static String toHexString(long v) {
    if (v == 0) return "0";
    char[] buf = new char[16]; int pos = 16;
    while (v != 0) { buf[--pos] = Character.forDigit((int) (v & 15), 16); v >>>= 4; }
    return new String(buf, pos, 16 - pos);
  }
}
