package java.lang;
import java.io.PrintStream;
public final class System {
  public static final PrintStream out = new PrintStream(false);
  public static final PrintStream err = new PrintStream(true);
  private System() {}
  public static native long currentTimeMillis();
  public static native long nanoTime();
  public static native void arraycopy(Object src, int sp, Object dst, int dp, int n);
  public static native int identityHashCode(Object o);
  public static native void gc();
  public static native String getProperty(String key);
  public static native void writeOut(String s, boolean err);
  public static void exit(int code) { Runtime.getRuntime().exit(code); }
}
