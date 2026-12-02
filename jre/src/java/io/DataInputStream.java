package java.io;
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
