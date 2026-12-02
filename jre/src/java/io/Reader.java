package java.io;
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
