package java.lang;
public final class Character {
  public static final char MIN_VALUE = '\u0000', MAX_VALUE = '\uffff';
  public static final int MIN_RADIX = 2, MAX_RADIX = 36;
  private final char value;
  public Character(char c) { value = c; }
  public char charValue() { return value; }
  public static Character valueOf(char c) { return new Character(c); }
  public String toString() { return String.valueOf(value); }
  public static String toString(char c) { return String.valueOf(c); }
  public int hashCode() { return value; }
  public boolean equals(Object o) { return o instanceof Character && ((Character) o).value == value; }
  public static boolean isDigit(char c) { return c >= '0' && c <= '9'; }
  public static boolean isLowerCase(char c) { return (c >= 'a' && c <= 'z') || (c >= 0xDF && c <= 0xFF && c != 0xF7); }
  public static boolean isUpperCase(char c) { return (c >= 'A' && c <= 'Z') || (c >= 0xC0 && c <= 0xDE && c != 0xD7); }
  public static boolean isLetter(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= 0xC0 && c != 0xD7 && c != 0xF7 && c < 0x2000) || (c >= 0x3040 && c < 0xD800); }
  public static boolean isLetterOrDigit(char c) { return isLetter(c) || isDigit(c); }
  public static boolean isSpaceChar(char c) { return c == ' ' || c == 0xA0; }
  public static boolean isWhitespace(char c) { return c == ' ' || (c >= 9 && c <= 13) || (c >= 28 && c <= 31); }
  public static char toLowerCase(char c) { if (c >= 'A' && c <= 'Z') return (char) (c + 32); if (c >= 0xC0 && c <= 0xDE && c != 0xD7) return (char) (c + 32); return c; }
  public static char toUpperCase(char c) { if (c >= 'a' && c <= 'z') return (char) (c - 32); if (c >= 0xE0 && c <= 0xFE && c != 0xF7) return (char) (c - 32); return c; }
  public static int digit(char c, int radix) {
    int d = -1;
    if (c >= '0' && c <= '9') d = c - '0'; else if (c >= 'a' && c <= 'z') d = c - 'a' + 10; else if (c >= 'A' && c <= 'Z') d = c - 'A' + 10;
    return d < radix ? d : -1;
  }
  public static char forDigit(int d, int radix) {
    if (d < 0 || d >= radix || radix < 2 || radix > 36) return '\0';
    return d < 10 ? (char) ('0' + d) : (char) ('a' + d - 10);
  }
}
