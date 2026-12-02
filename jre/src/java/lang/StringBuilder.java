package java.lang;
public final class StringBuilder {
  private char[] buf; private int count;
  public StringBuilder() { buf = new char[16]; }
  public StringBuilder(int cap) { if (cap < 0) throw new NegativeArraySizeException(); buf = new char[cap < 1 ? 1 : cap]; }
  public StringBuilder(String s) { buf = new char[s.length() + 16]; append(s); }
  public int length() { return count; }
  public int capacity() { return buf.length; }
  public void ensureCapacity(int min) {
    if (min > buf.length) { int n = buf.length * 2 + 2; if (n < min) n = min; char[] nb = new char[n]; System.arraycopy(buf, 0, nb, 0, count); buf = nb; }
  }
  public void setLength(int n) { if (n < 0) throw new StringIndexOutOfBoundsException("length " + n); ensureCapacity(n); for (int i = count; i < n; i++) buf[i] = '\0'; count = n; }
  public char charAt(int i) { if (i < 0 || i >= count) throw new StringIndexOutOfBoundsException("index " + i); return buf[i]; }
  public void setCharAt(int i, char c) { if (i < 0 || i >= count) throw new StringIndexOutOfBoundsException("index " + i); buf[i] = c; }
  public void getChars(int sb, int se, char[] dst, int db) { System.arraycopy(buf, sb, dst, db, se - sb); }
  public StringBuilder append(String s) { if (s == null) s = "null"; int n = s.length(); ensureCapacity(count + n); s.getChars(0, n, buf, count); count += n; return this; }
  public StringBuilder append(Object o) { return append(String.valueOf(o)); }
  public StringBuilder append(char[] c) { ensureCapacity(count + c.length); System.arraycopy(c, 0, buf, count, c.length); count += c.length; return this; }
  public StringBuilder append(char[] c, int off, int len) { ensureCapacity(count + len); System.arraycopy(c, off, buf, count, len); count += len; return this; }
  public StringBuilder append(char c) { ensureCapacity(count + 1); buf[count++] = c; return this; }
  public StringBuilder append(boolean b) { return append(b ? "true" : "false"); }
  public StringBuilder append(int i) { return append(Integer.toString(i)); }
  public StringBuilder append(long l) { return append(Long.toString(l)); }
  public StringBuilder append(float f) { return append(Float.toString(f)); }
  public StringBuilder append(double d) { return append(Double.toString(d)); }
  public StringBuilder insert(int off, String s) {
    if (off < 0 || off > count) throw new StringIndexOutOfBoundsException("offset " + off);
    if (s == null) s = "null";
    int n = s.length(); ensureCapacity(count + n);
    System.arraycopy(buf, off, buf, off + n, count - off); s.getChars(0, n, buf, off); count += n; return this;
  }
  public StringBuilder insert(int off, Object o) { return insert(off, String.valueOf(o)); }
  public StringBuilder insert(int off, char c) { return insert(off, String.valueOf(c)); }
  public StringBuilder insert(int off, int i) { return insert(off, Integer.toString(i)); }
  public StringBuilder insert(int off, long l) { return insert(off, Long.toString(l)); }
  public StringBuilder insert(int off, boolean b) { return insert(off, String.valueOf(b)); }
  public StringBuilder delete(int s, int e) {
    if (e > count) e = count;
    if (s < 0 || s > e) throw new StringIndexOutOfBoundsException("start " + s + ", end " + e);
    System.arraycopy(buf, e, buf, s, count - e); count -= e - s; return this;
  }
  public StringBuilder deleteCharAt(int i) { if (i < 0 || i >= count) throw new StringIndexOutOfBoundsException("index " + i); return delete(i, i + 1); }
  public StringBuilder reverse() { for (int i = 0, j = count - 1; i < j; i++, j--) { char t = buf[i]; buf[i] = buf[j]; buf[j] = t; } return this; }
  public int indexOf(String s) { return toString().indexOf(s); }
  public String toString() { return new String(buf, 0, count); }
}
