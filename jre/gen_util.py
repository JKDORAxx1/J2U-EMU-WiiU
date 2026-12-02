import os
SRC='src'
def w(path, text):
    p=os.path.join(SRC,path+'.java'); os.makedirs(os.path.dirname(p),exist_ok=True); open(p,'w').write(text)

# ---------------- java.io
w('java/io/InputStream', r'''package java.io;
public abstract class InputStream {
  public abstract int read() throws IOException;
  public int read(byte[] b) throws IOException { return read(b, 0, b.length); }
  public int read(byte[] b, int off, int len) throws IOException {
    if (len == 0) return 0;
    int c = read();
    if (c == -1) return -1;
    b[off] = (byte) c;
    int i = 1;
    for (; i < len; i++) { c = read(); if (c == -1) break; b[off + i] = (byte) c; }
    return i;
  }
  public long skip(long n) throws IOException { long r = 0; while (r < n && read() != -1) r++; return r; }
  public int available() throws IOException { return 0; }
  public void close() throws IOException {}
  public void mark(int limit) {}
  public void reset() throws IOException { throw new IOException("mark/reset not supported"); }
  public boolean markSupported() { return false; }
}
''')
w('java/io/OutputStream', r'''package java.io;
public abstract class OutputStream {
  public abstract void write(int b) throws IOException;
  public void write(byte[] b) throws IOException { write(b, 0, b.length); }
  public void write(byte[] b, int off, int len) throws IOException { for (int i = 0; i < len; i++) write(b[off + i]); }
  public void flush() throws IOException {}
  public void close() throws IOException {}
}
''')
w('java/io/ByteArrayInputStream', r'''package java.io;
public class ByteArrayInputStream extends InputStream {
  protected byte[] buf; protected int pos, mark, count;
  public ByteArrayInputStream(byte[] b) { buf = b; count = b.length; }
  public ByteArrayInputStream(byte[] b, int off, int len) { buf = b; pos = off; mark = off; count = off + len > b.length ? b.length : off + len; }
  public int read() { return pos < count ? (buf[pos++] & 0xff) : -1; }
  public int read(byte[] b, int off, int len) {
    if (pos >= count) return -1;
    if (len > count - pos) len = count - pos;
    if (len <= 0) return 0;
    System.arraycopy(buf, pos, b, off, len); pos += len; return len;
  }
  public long skip(long n) { if (n > count - pos) n = count - pos; if (n < 0) return 0; pos += (int) n; return n; }
  public int available() { return count - pos; }
  public boolean markSupported() { return true; }
  public void mark(int l) { mark = pos; }
  public void reset() { pos = mark; }
  public void close() {}
}
''')
w('java/io/ByteArrayOutputStream', r'''package java.io;
public class ByteArrayOutputStream extends OutputStream {
  protected byte[] buf; protected int count;
  public ByteArrayOutputStream() { buf = new byte[32]; }
  public ByteArrayOutputStream(int n) { buf = new byte[n < 1 ? 1 : n]; }
  private void grow(int min) { if (min > buf.length) { int n = buf.length * 2; if (n < min) n = min; byte[] nb = new byte[n]; System.arraycopy(buf, 0, nb, 0, count); buf = nb; } }
  public void write(int b) { grow(count + 1); buf[count++] = (byte) b; }
  public void write(byte[] b, int off, int len) { grow(count + len); System.arraycopy(b, off, buf, count, len); count += len; }
  public void reset() { count = 0; }
  public int size() { return count; }
  public byte[] toByteArray() { byte[] r = new byte[count]; System.arraycopy(buf, 0, r, 0, count); return r; }
  public String toString() { return new String(buf, 0, count); }
}
''')
w('java/io/PrintStream', r'''package java.io;
public class PrintStream extends OutputStream {
  private boolean toErr; private OutputStream os;
  public PrintStream(boolean err) { toErr = err; }
  public PrintStream(OutputStream o) { os = o; }
  private void out(String s) {
    if (os == null) { System.writeOut(s, toErr); return; }
    try { os.write(s.getBytes()); } catch (IOException e) {}
  }
  public void write(int b) { char[] c = new char[1]; c[0] = (char) (b & 0xff); out(new String(c)); }
  public void flush() { if (os != null) { try { os.flush(); } catch (IOException e) {} } }
  public void close() { if (os != null) { try { os.close(); } catch (IOException e) {} } }
  public void print(String s) { out(s == null ? "null" : s); }
  public void print(Object o) { out(String.valueOf(o)); }
  public void print(char[] c) { out(new String(c)); }
  public void print(char c) { out(String.valueOf(c)); }
  public void print(int i) { out(Integer.toString(i)); }
  public void print(long l) { out(Long.toString(l)); }
  public void print(boolean b) { out(b ? "true" : "false"); }
  public void print(float f) { out(Float.toString(f)); }
  public void print(double d) { out(Double.toString(d)); }
  public void println() { out("\n"); }
  public void println(String s) { out((s == null ? "null" : s) + "\n"); }
  public void println(Object o) { out(String.valueOf(o) + "\n"); }
  public void println(char[] c) { out(new String(c) + "\n"); }
  public void println(char c) { out(String.valueOf(c) + "\n"); }
  public void println(int i) { out(Integer.toString(i) + "\n"); }
  public void println(long l) { out(Long.toString(l) + "\n"); }
  public void println(boolean b) { out((b ? "true" : "false") + "\n"); }
  public void println(float f) { out(Float.toString(f) + "\n"); }
  public void println(double d) { out(Double.toString(d) + "\n"); }
}
''')
w('java/io/DataInput', r'''package java.io;
public interface DataInput {
  void readFully(byte[] b) throws IOException; void readFully(byte[] b, int off, int len) throws IOException;
  int skipBytes(int n) throws IOException; boolean readBoolean() throws IOException; byte readByte() throws IOException;
  int readUnsignedByte() throws IOException; short readShort() throws IOException; int readUnsignedShort() throws IOException;
  char readChar() throws IOException; int readInt() throws IOException; long readLong() throws IOException;
  float readFloat() throws IOException; double readDouble() throws IOException; String readUTF() throws IOException;
}
''')
w('java/io/DataOutput', r'''package java.io;
public interface DataOutput {
  void write(int b) throws IOException; void write(byte[] b) throws IOException; void write(byte[] b, int off, int len) throws IOException;
  void writeBoolean(boolean v) throws IOException; void writeByte(int v) throws IOException; void writeShort(int v) throws IOException;
  void writeChar(int v) throws IOException; void writeInt(int v) throws IOException; void writeLong(long v) throws IOException;
  void writeFloat(float v) throws IOException; void writeDouble(double v) throws IOException;
  void writeChars(String s) throws IOException; void writeUTF(String s) throws IOException;
}
''')
w('java/io/DataInputStream', r'''package java.io;
public class DataInputStream extends InputStream implements DataInput {
  private InputStream in;
  public DataInputStream(InputStream i) { in = i; }
  public int read() throws IOException { return in.read(); }
  public int read(byte[] b, int off, int len) throws IOException { return in.read(b, off, len); }
  public int available() throws IOException { return in.available(); }
  public long skip(long n) throws IOException { return in.skip(n); }
  public void close() throws IOException { in.close(); }
  public boolean markSupported() { return in.markSupported(); }
  public void mark(int l) { in.mark(l); }
  public void reset() throws IOException { in.reset(); }
  private int rd() throws IOException { int c = in.read(); if (c < 0) throw new EOFException(); return c; }
  public void readFully(byte[] b) throws IOException { readFully(b, 0, b.length); }
  public void readFully(byte[] b, int off, int len) throws IOException {
    int n = 0;
    while (n < len) { int c = in.read(b, off + n, len - n); if (c < 0) throw new EOFException(); n += c; }
  }
  public int skipBytes(int n) throws IOException { int s = 0; while (s < n && in.read() >= 0) s++; return s; }
  public boolean readBoolean() throws IOException { return rd() != 0; }
  public byte readByte() throws IOException { return (byte) rd(); }
  public int readUnsignedByte() throws IOException { return rd(); }
  public short readShort() throws IOException { int a = rd(), b = rd(); return (short) ((a << 8) | b); }
  public int readUnsignedShort() throws IOException { int a = rd(), b = rd(); return (a << 8) | b; }
  public char readChar() throws IOException { int a = rd(), b = rd(); return (char) ((a << 8) | b); }
  public int readInt() throws IOException { int a = rd(), b = rd(), c = rd(), d = rd(); return (a << 24) | (b << 16) | (c << 8) | d; }
  public long readLong() throws IOException { long h = readInt(); long l = readInt() & 0xffffffffL; return (h << 32) | l; }
  public float readFloat() throws IOException { return Float.intBitsToFloat(readInt()); }
  public double readDouble() throws IOException { return Double.longBitsToDouble(readLong()); }
  public String readUTF() throws IOException {
    int len = readUnsignedShort();
    byte[] b = new byte[len]; readFully(b, 0, len);
    char[] out = new char[len]; int n = 0, i = 0;
    while (i < len) {
      int c = b[i++] & 0xff;
      if (c < 0x80) out[n++] = (char) c;
      else if ((c & 0xE0) == 0xC0) out[n++] = (char) (((c & 0x1F) << 6) | (b[i++] & 0x3F));
      else { out[n++] = (char) (((c & 0x0F) << 12) | ((b[i] & 0x3F) << 6) | (b[i + 1] & 0x3F)); i += 2; }
    }
    return new String(out, 0, n);
  }
}
''')
w('java/io/DataOutputStream', r'''package java.io;
public class DataOutputStream extends OutputStream implements DataOutput {
  protected OutputStream out; protected int written;
  public DataOutputStream(OutputStream o) { out = o; }
  public void write(int b) throws IOException { out.write(b); written++; }
  public void write(byte[] b, int off, int len) throws IOException { out.write(b, off, len); written += len; }
  public void flush() throws IOException { out.flush(); }
  public void close() throws IOException { out.close(); }
  public final int size() { return written; }
  public void writeBoolean(boolean v) throws IOException { write(v ? 1 : 0); }
  public void writeByte(int v) throws IOException { write(v); }
  public void writeShort(int v) throws IOException { write((v >>> 8) & 0xff); write(v & 0xff); }
  public void writeChar(int v) throws IOException { writeShort(v); }
  public void writeInt(int v) throws IOException { write((v >>> 24) & 0xff); write((v >>> 16) & 0xff); write((v >>> 8) & 0xff); write(v & 0xff); }
  public void writeLong(long v) throws IOException { writeInt((int) (v >>> 32)); writeInt((int) v); }
  public void writeFloat(float v) throws IOException { writeInt(Float.floatToIntBits(v)); }
  public void writeDouble(double v) throws IOException { writeLong(Double.doubleToLongBits(v)); }
  public void writeChars(String s) throws IOException { for (int i = 0; i < s.length(); i++) writeChar(s.charAt(i)); }
  public void writeUTF(String s) throws IOException {
    int n = 0;
    for (int i = 0; i < s.length(); i++) { char c = s.charAt(i); n += (c >= 1 && c < 0x80) ? 1 : (c < 0x800 ? 2 : 3); }
    if (n > 65535) throw new IOException("UTF too long");
    writeShort(n);
    for (int i = 0; i < s.length(); i++) {
      char c = s.charAt(i);
      if (c >= 1 && c < 0x80) write(c);
      else if (c < 0x800) { write(0xC0 | (c >> 6)); write(0x80 | (c & 0x3F)); }
      else { write(0xE0 | (c >> 12)); write(0x80 | ((c >> 6) & 0x3F)); write(0x80 | (c & 0x3F)); }
    }
  }
}
''')
w('java/io/Reader', r'''package java.io;
public abstract class Reader {
  public abstract int read() throws IOException;
  public int read(char[] b) throws IOException { return read(b, 0, b.length); }
  public int read(char[] b, int off, int len) throws IOException {
    int i = 0;
    for (; i < len; i++) { int c = read(); if (c < 0) break; b[off + i] = (char) c; }
    return i == 0 && len > 0 ? -1 : i;
  }
  public void close() throws IOException {}
}
''')
w('java/io/InputStreamReader', r'''package java.io;
public class InputStreamReader extends Reader {
  private InputStream in; private boolean utf8;
  public InputStreamReader(InputStream i) { in = i; }
  public InputStreamReader(InputStream i, String enc) throws UnsupportedEncodingException {
    in = i; String e = enc.toUpperCase();
    if (e.equals("UTF-8") || e.equals("UTF8")) utf8 = true;
    else if (!(e.equals("ISO-8859-1") || e.equals("US-ASCII") || e.equals("ASCII"))) throw new UnsupportedEncodingException(enc);
  }
  public int read() throws IOException {
    int c = in.read();
    if (c < 0 || !utf8 || c < 0x80) return c;
    if ((c & 0xE0) == 0xC0) return ((c & 0x1F) << 6) | (in.read() & 0x3F);
    int b = in.read(), d = in.read();
    return ((c & 0x0F) << 12) | ((b & 0x3F) << 6) | (d & 0x3F);
  }
  public void close() throws IOException { in.close(); }
}
''')

# ---------------- java.util
w('java/util/Enumeration','package java.util;\npublic interface Enumeration { boolean hasMoreElements(); Object nextElement(); }\n')
w('java/util/Vector', r'''package java.util;
public class Vector {
  protected Object[] elementData; protected int elementCount; protected int capacityIncrement;
  public Vector() { this(10, 0); }
  public Vector(int cap) { this(cap, 0); }
  public Vector(int cap, int inc) { if (cap < 0) throw new IllegalArgumentException("Illegal Capacity: " + cap); elementData = new Object[cap < 1 ? 1 : cap]; capacityIncrement = inc; }
  public synchronized void ensureCapacity(int min) {
    if (min > elementData.length) {
      int n = capacityIncrement > 0 ? elementData.length + capacityIncrement : elementData.length * 2;
      if (n < min) n = min;
      Object[] nd = new Object[n]; System.arraycopy(elementData, 0, nd, 0, elementCount); elementData = nd;
    }
  }
  public synchronized void trimToSize() { Object[] nd = new Object[elementCount < 1 ? 1 : elementCount]; System.arraycopy(elementData, 0, nd, 0, elementCount); elementData = nd; }
  public synchronized void setSize(int n) {
    if (n > elementCount) ensureCapacity(n); else for (int i = n; i < elementCount; i++) elementData[i] = null;
    elementCount = n;
  }
  public int capacity() { return elementData.length; }
  public int size() { return elementCount; }
  public boolean isEmpty() { return elementCount == 0; }
  public Enumeration elements() {
    final Vector v = this;
    return new Enumeration() {
      int i = 0;
      public boolean hasMoreElements() { return i < v.elementCount; }
      public Object nextElement() { synchronized (v) { if (i < v.elementCount) return v.elementData[i++]; } throw new NoSuchElementException("Vector Enumeration"); }
    };
  }
  public boolean contains(Object o) { return indexOf(o, 0) >= 0; }
  public int indexOf(Object o) { return indexOf(o, 0); }
  public synchronized int indexOf(Object o, int from) {
    for (int i = from; i < elementCount; i++) if (o == null ? elementData[i] == null : o.equals(elementData[i])) return i;
    return -1;
  }
  public int lastIndexOf(Object o) { return lastIndexOf(o, elementCount - 1); }
  public synchronized int lastIndexOf(Object o, int from) {
    for (int i = from; i >= 0; i--) if (o == null ? elementData[i] == null : o.equals(elementData[i])) return i;
    return -1;
  }
  public synchronized Object elementAt(int i) {
    if (i >= elementCount || i < 0) throw new ArrayIndexOutOfBoundsException(i + " >= " + elementCount);
    return elementData[i];
  }
  public synchronized Object firstElement() { if (elementCount == 0) throw new NoSuchElementException(); return elementData[0]; }
  public synchronized Object lastElement() { if (elementCount == 0) throw new NoSuchElementException(); return elementData[elementCount - 1]; }
  public synchronized void setElementAt(Object o, int i) { if (i >= elementCount || i < 0) throw new ArrayIndexOutOfBoundsException(i + " >= " + elementCount); elementData[i] = o; }
  public synchronized void removeElementAt(int i) {
    if (i >= elementCount || i < 0) throw new ArrayIndexOutOfBoundsException(i + " >= " + elementCount);
    System.arraycopy(elementData, i + 1, elementData, i, elementCount - i - 1);
    elementCount--; elementData[elementCount] = null;
  }
  public synchronized void insertElementAt(Object o, int i) {
    if (i > elementCount || i < 0) throw new ArrayIndexOutOfBoundsException(i + " > " + elementCount);
    ensureCapacity(elementCount + 1);
    System.arraycopy(elementData, i, elementData, i + 1, elementCount - i);
    elementData[i] = o; elementCount++;
  }
  public synchronized void addElement(Object o) { ensureCapacity(elementCount + 1); elementData[elementCount++] = o; }
  public synchronized boolean removeElement(Object o) { int i = indexOf(o, 0); if (i >= 0) { removeElementAt(i); return true; } return false; }
  public synchronized void removeAllElements() { for (int i = 0; i < elementCount; i++) elementData[i] = null; elementCount = 0; }
  public synchronized void copyInto(Object[] a) { System.arraycopy(elementData, 0, a, 0, elementCount); }
  public synchronized String toString() {
    StringBuffer sb = new StringBuffer(); sb.append('[');
    for (int i = 0; i < elementCount; i++) { if (i > 0) sb.append(", "); sb.append(String.valueOf(elementData[i])); }
    return sb.append(']').toString();
  }
}
''')
w('java/util/Stack', r'''package java.util;
public class Stack extends Vector {
  public Stack() {}
  public Object push(Object o) { addElement(o); return o; }
  public synchronized Object pop() { int n = size(); if (n == 0) throw new EmptyStackException(); Object o = elementAt(n - 1); removeElementAt(n - 1); return o; }
  public synchronized Object peek() { int n = size(); if (n == 0) throw new EmptyStackException(); return elementAt(n - 1); }
  public boolean empty() { return size() == 0; }
  public synchronized int search(Object o) { int i = lastIndexOf(o); return i >= 0 ? size() - i : -1; }
}
''')
w('java/util/Hashtable', r'''package java.util;
public class Hashtable {
  private static class Entry { int hash; Object key, value; Entry next; }
  private Entry[] table; private int count, threshold;
  public Hashtable() { this(11); }
  public Hashtable(int cap) { if (cap < 0) throw new IllegalArgumentException("Illegal Capacity: " + cap); if (cap == 0) cap = 1; table = new Entry[cap]; threshold = (int) (cap * 0.75f); }
  public int size() { return count; }
  public boolean isEmpty() { return count == 0; }
  public synchronized Object get(Object key) {
    int h = key.hashCode(); int idx = (h & 0x7FFFFFFF) % table.length;
    for (Entry e = table[idx]; e != null; e = e.next) if (e.hash == h && e.key.equals(key)) return e.value;
    return null;
  }
  public synchronized boolean containsKey(Object key) {
    int h = key.hashCode(); int idx = (h & 0x7FFFFFFF) % table.length;
    for (Entry e = table[idx]; e != null; e = e.next) if (e.hash == h && e.key.equals(key)) return true;
    return false;
  }
  public synchronized boolean contains(Object value) {
    if (value == null) throw new NullPointerException();
    for (int i = table.length; i-- > 0;) for (Entry e = table[i]; e != null; e = e.next) if (e.value.equals(value)) return true;
    return false;
  }
  protected void rehash() {
    int oldCap = table.length; Entry[] old = table;
    int newCap = oldCap * 2 + 1; Entry[] nt = new Entry[newCap];
    threshold = (int) (newCap * 0.75f); table = nt;
    for (int i = oldCap; i-- > 0;) {
      for (Entry o = old[i]; o != null;) {
        Entry e = o; o = o.next;
        int idx = (e.hash & 0x7FFFFFFF) % newCap;
        e.next = nt[idx]; nt[idx] = e;
      }
    }
  }
  public synchronized Object put(Object key, Object value) {
    if (value == null) throw new NullPointerException();
    int h = key.hashCode(); int idx = (h & 0x7FFFFFFF) % table.length;
    for (Entry e = table[idx]; e != null; e = e.next) if (e.hash == h && e.key.equals(key)) { Object old = e.value; e.value = value; return old; }
    if (count >= threshold) { rehash(); idx = (h & 0x7FFFFFFF) % table.length; }
    Entry e = new Entry(); e.hash = h; e.key = key; e.value = value; e.next = table[idx]; table[idx] = e; count++;
    return null;
  }
  public synchronized Object remove(Object key) {
    int h = key.hashCode(); int idx = (h & 0x7FFFFFFF) % table.length;
    for (Entry e = table[idx], prev = null; e != null; prev = e, e = e.next) {
      if (e.hash == h && e.key.equals(key)) { if (prev != null) prev.next = e.next; else table[idx] = e.next; count--; Object o = e.value; e.value = null; return o; }
    }
    return null;
  }
  public synchronized void clear() { for (int i = table.length; --i >= 0;) table[i] = null; count = 0; }
  private Enumeration enumerate(final boolean keys) {
    final Hashtable ht = this;
    return new Enumeration() {
      Entry[] tab = ht.table; int index = tab.length; Entry entry;
      public boolean hasMoreElements() {
        while (entry == null && index > 0) entry = tab[--index];
        return entry != null;
      }
      public Object nextElement() {
        while (entry == null && index > 0) entry = tab[--index];
        if (entry != null) { Entry e = entry; entry = e.next; return keys ? e.key : e.value; }
        throw new NoSuchElementException("Hashtable Enumerator");
      }
    };
  }
  public synchronized Enumeration keys() { return enumerate(true); }
  public synchronized Enumeration elements() { return enumerate(false); }
  public synchronized String toString() {
    StringBuffer sb = new StringBuffer(); sb.append('{');
    Enumeration k = keys(); boolean first = true;
    while (k.hasMoreElements()) { Object key = k.nextElement(); if (!first) sb.append(", "); first = false; sb.append(String.valueOf(key)).append('=').append(String.valueOf(get(key))); }
    return sb.append('}').toString();
  }
}
''')
w('java/util/Random', r'''package java.util;
public class Random {
  private long seed;
  private static long uniq = 8682522807148012L;
  public Random() { this((uniq = uniq * 181783497276652981L) ^ System.nanoTime()); }
  public Random(long s) { setSeed(s); }
  public synchronized void setSeed(long s) { seed = (s ^ 0x5DEECE66DL) & ((1L << 48) - 1); }
  protected synchronized int next(int bits) {
    seed = (seed * 0x5DEECE66DL + 0xBL) & ((1L << 48) - 1);
    return (int) (seed >>> (48 - bits));
  }
  public int nextInt() { return next(32); }
  public int nextInt(int n) {
    if (n <= 0) throw new IllegalArgumentException("n must be positive");
    if ((n & -n) == n) return (int) ((n * (long) next(31)) >> 31);
    int bits, val;
    do { bits = next(31); val = bits % n; } while (bits - val + (n - 1) < 0);
    return val;
  }
  public long nextLong() { return ((long) next(32) << 32) + next(32); }
  public boolean nextBoolean() { return next(1) != 0; }
  public float nextFloat() { return next(24) / ((float) (1 << 24)); }
  public double nextDouble() { return (((long) next(26) << 27) + next(27)) / (double) (1L << 53); }
}
''')
w('java/util/Date', r'''package java.util;
public class Date {
  private long time;
  public Date() { time = System.currentTimeMillis(); }
  public Date(long t) { time = t; }
  public long getTime() { return time; }
  public void setTime(long t) { time = t; }
  public boolean equals(Object o) { return o instanceof Date && ((Date) o).time == time; }
  public int hashCode() { return (int) time ^ (int) (time >> 32); }
  public String toString() { return "Date[" + time + "]"; }
}
''')
w('java/util/TimerTask', r'''package java.util;
public abstract class TimerTask implements Runnable {
  boolean cancelled; long next, period; boolean scheduled;
  protected TimerTask() {}
  public abstract void run();
  public boolean cancel() { boolean r = scheduled && !cancelled; cancelled = true; return r; }
  public long scheduledExecutionTime() { return next; }
}
''')
w('java/util/Timer', r'''package java.util;
public class Timer {
  private Vector tasks = new Vector();
  private boolean dead;
  private Thread thread;
  public Timer() {
    thread = new Thread(new Runnable() { public void run() { loop(); } }, "Timer");
    thread.start();
  }
  private void loop() {
    for (;;) {
      TimerTask due = null;
      synchronized (tasks) {
        if (dead) return;
        long now = System.currentTimeMillis(), soon = -1;
        for (int i = 0; i < tasks.size(); i++) {
          TimerTask t = (TimerTask) tasks.elementAt(i);
          if (t.cancelled) { tasks.removeElementAt(i--); continue; }
          if (t.next <= now) { due = t; break; }
          if (soon < 0 || t.next < soon) soon = t.next;
        }
        if (due == null) { try { tasks.wait(soon < 0 ? 0 : (soon - now)); } catch (InterruptedException e) {} continue; }
        if (due.period > 0) due.next += due.period; else tasks.removeElement(due);
      }
      try { due.run(); } catch (RuntimeException e) { synchronized (tasks) { dead = true; } return; }
    }
  }
  private void sched(TimerTask t, long first, long period) {
    synchronized (tasks) {
      if (dead) throw new IllegalStateException("Timer already cancelled.");
      if (t.scheduled) throw new IllegalStateException("Task already scheduled or cancelled");
      t.scheduled = true; t.next = System.currentTimeMillis() + first; t.period = period;
      tasks.addElement(t); tasks.notify();
    }
  }
  public void schedule(TimerTask t, long delay) { sched(t, delay, 0); }
  public void schedule(TimerTask t, long delay, long period) { sched(t, delay, period); }
  public void scheduleAtFixedRate(TimerTask t, long delay, long period) { sched(t, delay, period); }
  public void cancel() { synchronized (tasks) { dead = true; tasks.removeAllElements(); tasks.notify(); } }
}
''')
print("util ok")
