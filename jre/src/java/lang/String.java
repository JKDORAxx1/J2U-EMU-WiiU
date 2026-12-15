package java.lang;
import java.io.UnsupportedEncodingException;
public final class String {
  char[] value;
  private int hash;
  public String() { value = new char[0]; }
  public String(String s) { value = s.value; }
  public String(char[] c) { value = new char[c.length]; System.arraycopy(c, 0, value, 0, c.length); }
  public String(char[] c, int off, int n) {
    if (off < 0 || n < 0 || off + n > c.length) throw new StringIndexOutOfBoundsException("offset " + off + ", count " + n);
    value = new char[n]; System.arraycopy(c, off, value, 0, n);
  }
  public String(StringBuffer sb) { value = sb.toString().value; }
  public String(byte[] b) { this(b, 0, b.length); }
  public String(byte[] b, int off, int len) { value = decode(b, off, len, false); }
  public String(byte[] b, String enc) throws UnsupportedEncodingException { this(b, 0, b.length, enc); }
  public String(byte[] b, int off, int len, String enc) throws UnsupportedEncodingException { value = decode(b, off, len, isUtf8(enc)); }
  private static boolean isUtf8(String enc) throws UnsupportedEncodingException {
    if (enc == null) throw new NullPointerException();
    String e = enc.toUpperCase().replace('-', ' ').replace('_', ' ');
    StringBuffer sb = new StringBuffer(); for (int i = 0; i < e.length(); i++) { char c = e.charAt(i); if (c != ' ') sb.append(c); }
    e = sb.toString();   // normaliza alias: "ISO8859-1", "ISO-8859-1", "ISO_8859_1" -> "ISO88591"
    if (e.equals("UTF8")) return true;
    if (e.equals("ISO88591") || e.equals("ISO885915") || e.equals("LATIN1") || e.equals("USASCII") || e.equals("ASCII") || e.equals("CP1252") || e.equals("WINDOWS1252") || e.equals("CP819") || e.equals("8859") || e.equals("ISO8859")) return false;
    throw new UnsupportedEncodingException(enc);
  }
  private static char[] decode(byte[] b, int off, int len, boolean utf8) {
    if (off < 0 || len < 0 || off + len > b.length) throw new StringIndexOutOfBoundsException("offset " + off + ", count " + len);
    char[] out = new char[len]; int n = 0;
    int i = off, end = off + len;
    while (i < end) {
      int c = b[i++] & 0xff;
      if (!utf8 || c < 0x80) out[n++] = (char) c;
      else if ((c & 0xE0) == 0xC0 && i < end) out[n++] = (char) (((c & 0x1F) << 6) | (b[i++] & 0x3F));
      else if ((c & 0xF0) == 0xE0 && i + 1 < end) { out[n++] = (char) (((c & 0x0F) << 12) | ((b[i] & 0x3F) << 6) | (b[i + 1] & 0x3F)); i += 2; }
      else out[n++] = '?';
    }
    char[] r = new char[n]; System.arraycopy(out, 0, r, 0, n); return r;
  }
  public int length() { return value.length; }
  public char charAt(int i) { if (i < 0 || i >= value.length) throw new StringIndexOutOfBoundsException("index " + i); return value[i]; }
  public boolean equals(Object o) {
    if (this == o) return true;
    if (!(o instanceof String)) return false;
    char[] a = value, b = ((String) o).value;
    if (a.length != b.length) return false;
    for (int i = 0; i < a.length; i++) if (a[i] != b[i]) return false;
    return true;
  }
  public boolean equalsIgnoreCase(String s) {
    if (s == null || s.value.length != value.length) return false;
    for (int i = 0; i < value.length; i++) {
      char a = value[i], b = s.value[i];
      if (a != b && Character.toUpperCase(a) != Character.toUpperCase(b) && Character.toLowerCase(a) != Character.toLowerCase(b)) return false;
    }
    return true;
  }
  public int hashCode() {
    int h = hash;
    if (h == 0) { for (int i = 0; i < value.length; i++) h = 31 * h + value[i]; hash = h; }
    return h;
  }
  public int compareTo(String o) {
    char[] a = value, b = o.value; int n = a.length < b.length ? a.length : b.length;
    for (int i = 0; i < n; i++) if (a[i] != b[i]) return a[i] - b[i];
    return a.length - b.length;
  }
  public boolean startsWith(String p) { return startsWith(p, 0); }
  public boolean startsWith(String p, int off) {
    if (off < 0 || off + p.value.length > value.length) return false;
    for (int i = 0; i < p.value.length; i++) if (value[off + i] != p.value[i]) return false;
    return true;
  }
  public boolean endsWith(String s) { return startsWith(s, value.length - s.value.length); }
  public int indexOf(int c) { return indexOf(c, 0); }
  public int indexOf(int c, int from) { if (from < 0) from = 0; for (int i = from; i < value.length; i++) if (value[i] == c) return i; return -1; }
  public int indexOf(String s) { return indexOf(s, 0); }
  public int indexOf(String s, int from) {
    if (from < 0) from = 0;
    int n = s.value.length;
    for (int i = from; i + n <= value.length; i++) if (startsWith(s, i)) return i;
    return -1;
  }
  public int lastIndexOf(int c) { return lastIndexOf(c, value.length - 1); }
  public int lastIndexOf(int c, int from) { for (int i = from >= value.length ? value.length - 1 : from; i >= 0; i--) if (value[i] == c) return i; return -1; }
  public int lastIndexOf(String s) {
    for (int i = value.length - s.value.length; i >= 0; i--) if (startsWith(s, i)) return i;
    return -1;
  }
  public String substring(int b) { return substring(b, value.length); }
  public String substring(int b, int e) {
    if (b < 0 || e > value.length || b > e) throw new StringIndexOutOfBoundsException("begin " + b + ", end " + e + ", length " + value.length);
    if (b == 0 && e == value.length) return this;
    return new String(value, b, e - b);
  }
  public String concat(String s) {
    if (s.value.length == 0) return this;
    char[] r = new char[value.length + s.value.length];
    System.arraycopy(value, 0, r, 0, value.length); System.arraycopy(s.value, 0, r, value.length, s.value.length);
    String o = new String(); o.value = r; return o;
  }
  public String replace(char a, char b) {
    if (a == b) return this;
    char[] r = null;
    for (int i = 0; i < value.length; i++) if (value[i] == a) { if (r == null) { r = new char[value.length]; System.arraycopy(value, 0, r, 0, value.length); } r[i] = b; }
    if (r == null) return this;
    String o = new String(); o.value = r; return o;
  }
  public String toLowerCase() { char[] r = new char[value.length]; for (int i = 0; i < r.length; i++) r[i] = Character.toLowerCase(value[i]); String o = new String(); o.value = r; return o; }
  public String toUpperCase() { char[] r = new char[value.length]; for (int i = 0; i < r.length; i++) r[i] = Character.toUpperCase(value[i]); String o = new String(); o.value = r; return o; }
  public String trim() {
    int b = 0, e = value.length;
    while (b < e && value[b] <= ' ') b++;
    while (e > b && value[e - 1] <= ' ') e--;
    return substring(b, e);
  }
  public boolean isEmpty() { return value.length == 0; }
  public char[] toCharArray() { char[] r = new char[value.length]; System.arraycopy(value, 0, r, 0, value.length); return r; }
  public void getChars(int sb, int se, char[] dst, int db) { System.arraycopy(value, sb, dst, db, se - sb); }
  // 1.4.6: codificación por defecto ISO-8859-1 (como los móviles y como el constructor String(byte[])): 1 byte por carácter; con UTF-8 los juegos que recorren
  // getBytes() con charAt() (Atrapapalabra) se salían del texto al haber tildes.
  public byte[] getBytes() { try { return getBytes("ISO-8859-1"); } catch (UnsupportedEncodingException e) { return null; } }
  public byte[] getBytes(String enc) throws UnsupportedEncodingException {
    boolean utf8 = isUtf8(enc);
    int n = 0;
    for (int i = 0; i < value.length; i++) { char c = value[i]; n += !utf8 || c < 0x80 ? 1 : (c < 0x800 ? 2 : 3); }
    byte[] r = new byte[n]; int p = 0;
    for (int i = 0; i < value.length; i++) {
      char c = value[i];
      if (!utf8) r[p++] = c < 256 ? (byte) c : (byte) '?';
      else if (c < 0x80) r[p++] = (byte) c;
      else if (c < 0x800) { r[p++] = (byte) (0xC0 | (c >> 6)); r[p++] = (byte) (0x80 | (c & 0x3F)); }
      else { r[p++] = (byte) (0xE0 | (c >> 12)); r[p++] = (byte) (0x80 | ((c >> 6) & 0x3F)); r[p++] = (byte) (0x80 | (c & 0x3F)); }
    }
    return r;
  }
  public String toString() { return this; }
  public native String intern();
  public static String valueOf(Object o) { return o == null ? "null" : o.toString(); }
  public static String valueOf(char[] c) { return new String(c); }
  public static String valueOf(char[] c, int off, int n) { return new String(c, off, n); }
  public static String copyValueOf(char[] c) { return new String(c); }
  public static String copyValueOf(char[] c, int off, int n) { return new String(c, off, n); }
  public static String valueOf(boolean b) { return b ? "true" : "false"; }
  public static String valueOf(char c) { char[] a = new char[1]; a[0] = c; String o = new String(); o.value = a; return o; }
  public static String valueOf(int i) { return Integer.toString(i); }
  public static String valueOf(long l) { return Long.toString(l); }
  public static String valueOf(float f) { return Float.toString(f); }
  public static String valueOf(double d) { return Double.toString(d); }
}
