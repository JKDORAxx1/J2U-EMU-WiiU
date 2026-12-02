package java.io;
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
