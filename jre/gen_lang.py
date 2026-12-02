import os
SRC='src'
def w(path, text):
    p=os.path.join(SRC,path+'.java'); os.makedirs(os.path.dirname(p),exist_ok=True); open(p,'w').write(text)

# ---------------- excepciones
exc = {
 'java.lang':[('Exception','Throwable'),('RuntimeException','Exception'),('Error','Throwable'),
   ('ArithmeticException','RuntimeException'),('IndexOutOfBoundsException','RuntimeException'),
   ('ArrayIndexOutOfBoundsException','IndexOutOfBoundsException'),('StringIndexOutOfBoundsException','IndexOutOfBoundsException'),
   ('ArrayStoreException','RuntimeException'),('ClassCastException','RuntimeException'),('ClassNotFoundException','Exception'),
   ('CloneNotSupportedException','Exception'),('IllegalAccessException','Exception'),('IllegalArgumentException','RuntimeException'),
   ('IllegalMonitorStateException','RuntimeException'),('IllegalStateException','RuntimeException'),
   ('IllegalThreadStateException','IllegalArgumentException'),('InstantiationException','Exception'),('InterruptedException','Exception'),
   ('NegativeArraySizeException','RuntimeException'),('NullPointerException','RuntimeException'),
   ('NumberFormatException','IllegalArgumentException'),('SecurityException','RuntimeException'),
   ('UnsupportedOperationException','RuntimeException'),
   ('VirtualMachineError','Error'),('OutOfMemoryError','VirtualMachineError'),('StackOverflowError','VirtualMachineError'),
   ('LinkageError','Error'),('NoClassDefFoundError','LinkageError'),('UnsatisfiedLinkError','LinkageError'),('VerifyError','LinkageError'),
   ('IncompatibleClassChangeError','LinkageError'),('NoSuchFieldError','IncompatibleClassChangeError'),
   ('NoSuchMethodError','IncompatibleClassChangeError'),('AbstractMethodError','IncompatibleClassChangeError'),
   ('InstantiationError','IncompatibleClassChangeError')],
 'java.util':[('EmptyStackException','RuntimeException'),('NoSuchElementException','RuntimeException')],
 'java.io':[('IOException','Exception'),('EOFException','IOException'),('UnsupportedEncodingException','IOException'),
   ('InterruptedIOException','IOException')],
}
for pkg,lst in exc.items():
    for n,s in lst:
        sup = s if (pkg!='java.util' and pkg!='java.io') or s in ('Exception','RuntimeException') else s
        w(pkg.replace('.','/')+'/'+n, f"package {pkg};\npublic class {n} extends {sup} {{\n  public {n}() {{ super(); }}\n  public {n}(String m) {{ super(m); }}\n}}\n")

w('java/lang/Throwable', r'''package java.lang;
public class Throwable {
  String message;
  public Throwable() {}
  public Throwable(String m) { message = m; }
  public String getMessage() { return message; }
  public String getLocalizedMessage() { return message; }
  public String toString() { String n = getClass().getName(); return message != null ? n + ": " + message : n; }
  public void printStackTrace() { System.err.println(toString()); }
}
''')
w('java/lang/Runnable','package java.lang;\npublic interface Runnable { void run(); }\n')
w('java/lang/Object', r'''package java.lang;
public class Object {
  public Object() {}
  public native int hashCode();
  public final native Class getClass();
  public boolean equals(Object o) { return this == o; }
  public String toString() { return getClass().getName() + "@" + Integer.toHexString(hashCode()); }
  public final native void notify();
  public final native void notifyAll();
  public final native void wait(long ms) throws InterruptedException;
  public final void wait() throws InterruptedException { wait(0L); }
  protected native Object clone() throws CloneNotSupportedException;
}
''')
w('java/lang/Class', r'''package java.lang;
import java.io.InputStream;
import java.io.ByteArrayInputStream;
public final class Class {
  int handle;
  private Class() {}
  public native String getName();
  public static native Class forName(String n) throws ClassNotFoundException;
  public Object newInstance() throws InstantiationException, IllegalAccessException { initialize0(); return newInstance0(); }
  native void initialize0();
  native Object newInstance0();
  public native boolean isInterface();
  public native boolean isArray();
  public native boolean isInstance(Object o);
  public native boolean isAssignableFrom(Class c);
  native byte[] getResource0(String n);
  public InputStream getResourceAsStream(String name) {
    String n = name;
    if (n.length() == 0) return null;
    if (n.charAt(0) != '/') {
      String cn = getName();
      int i = cn.lastIndexOf('.');
      n = i >= 0 ? "/" + cn.substring(0, i).replace('.', '/') + "/" + n : "/" + n;
    }
    byte[] b = getResource0(n);
    return b == null ? null : new ByteArrayInputStream(b);
  }
  public String toString() { return (isInterface() ? "interface " : "class ") + getName(); }
}
''')
w('java/lang/System', r'''package java.lang;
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
''')
w('java/lang/Runtime', r'''package java.lang;
public class Runtime {
  private static Runtime rt = new Runtime();
  private Runtime() {}
  public static Runtime getRuntime() { return rt; }
  public native long freeMemory();
  public native long totalMemory();
  public native void gc();
  public native void exit(int code);
}
''')
w('java/lang/Number','package java.lang;\npublic abstract class Number {\n  public abstract int intValue();\n  public abstract long longValue();\n  public abstract float floatValue();\n  public abstract double doubleValue();\n}\n')
w('java/lang/Thread', r'''package java.lang;
public class Thread implements Runnable {
  public static final int MIN_PRIORITY = 1, NORM_PRIORITY = 5, MAX_PRIORITY = 10;
  private Runnable target;
  private String name;
  int tid;
  boolean alive;
  private boolean started, interrupted, daemon;
  private int priority = 5;
  private static int counter;
  public Thread() { this(null, null); }
  public Thread(Runnable r) { this(r, null); }
  public Thread(String n) { this(null, n); }
  public Thread(Runnable r, String n) { target = r; name = n != null ? n : "Thread-" + (counter++); }
  public void run() { if (target != null) target.run(); }
  public synchronized void start() {
    if (started) throw new IllegalThreadStateException();
    started = true; alive = true;
    start0();
  }
  private native void start0();
  private native void interrupt0();
  public static native Thread currentThread();
  public static native void sleep(long ms) throws InterruptedException;
  public static native void yield();
  public final boolean isAlive() { return alive; }
  public void interrupt() { interrupted = true; interrupt0(); }
  public boolean isInterrupted() { return interrupted; }
  public static boolean interrupted() { Thread t = currentThread(); boolean r = t.interrupted; t.interrupted = false; return r; }
  public final void join() throws InterruptedException { synchronized (this) { while (alive) wait(); } }
  public final void join(long ms) throws InterruptedException {
    long end = System.currentTimeMillis() + ms;
    synchronized (this) { while (alive) { long left = end - System.currentTimeMillis(); if (left <= 0) break; wait(left); } }
  }
  public final String getName() { return name == null ? "main" : name; }
  public final void setName(String n) { name = n; }
  public final void setPriority(int p) { priority = p; }
  public final int getPriority() { return priority; }
  public final void setDaemon(boolean d) { daemon = d; }
  public final boolean isDaemon() { return daemon; }
  public String toString() { return "Thread[" + getName() + "]"; }
}
''')
w('java/lang/Boolean', r'''package java.lang;
public final class Boolean {
  public static final Boolean TRUE = new Boolean(true), FALSE = new Boolean(false);
  private final boolean value;
  public Boolean(boolean v) { value = v; }
  public boolean booleanValue() { return value; }
  public static Boolean valueOf(boolean b) { return b ? TRUE : FALSE; }
  public static Boolean valueOf(String s) { return valueOf(parseBoolean(s)); }
  public static boolean parseBoolean(String s) { return s != null && s.equalsIgnoreCase("true"); }
  public static String toString(boolean b) { return b ? "true" : "false"; }
  public String toString() { return value ? "true" : "false"; }
  public int hashCode() { return value ? 1231 : 1237; }
  public boolean equals(Object o) { return o instanceof Boolean && ((Boolean) o).value == value; }
}
''')
w('java/lang/Character', r'''package java.lang;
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
''')
# Integer / Long
def intlike(name, prim, bits, minv, maxv, parse_doc):
    return None
w('java/lang/Integer', r'''package java.lang;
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
''')
w('java/lang/Long', r'''package java.lang;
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
''')
for nm,prim,mn,mx,cast in (('Short','short','-32768','32767','(short)'),('Byte','byte','-128','127','(byte)')):
    w('java/lang/'+nm, f'''package java.lang;
public final class {nm} extends Number {{
  public static final {prim} MIN_VALUE = {mn}, MAX_VALUE = {mx};
  private final {prim} value;
  public {nm}({prim} v) {{ value = v; }}
  public static {nm} valueOf({prim} v) {{ return new {nm}(v); }}
  public static {prim} parse{nm}(String s) throws NumberFormatException {{
    int i = Integer.parseInt(s, 10);
    if (i < {mn} || i > {mx}) throw new NumberFormatException("Value out of range. Value:\\"" + s + "\\" Radix:10");
    return {cast} i;
  }}
  public int intValue() {{ return value; }}
  public long longValue() {{ return value; }}
  public float floatValue() {{ return value; }}
  public double doubleValue() {{ return value; }}
  public {prim} {prim}Value() {{ return value; }}
  public String toString() {{ return Integer.toString(value); }}
  public int hashCode() {{ return value; }}
  public boolean equals(Object o) {{ return o instanceof {nm} && (({nm}) o).value == value; }}
}}
''')
for nm,prim,bitsf,bitsc,tos,parse in (('Float','float','floatToIntBits','int','toString0','(float) Double.parse0(s)'),('Double','double','doubleToLongBits','long','toString0','Double.parse0(s)')):
    extra = ''
    if nm=='Float':
        extra = '''  public static native int floatToIntBits(float f);
  public static native float intBitsToFloat(int i);
  public static native String toString0(float f);
  public static final float MAX_VALUE = 3.4028235E38f, MIN_VALUE = 1.4E-45f, POSITIVE_INFINITY = 1.0f / 0.0f, NEGATIVE_INFINITY = -1.0f / 0.0f, NaN = 0.0f / 0.0f;
  public static float parseFloat(String s) throws NumberFormatException { return (float) Double.parse0(s); }
  public static Float valueOf(String s) throws NumberFormatException { return new Float(parseFloat(s)); }
  public int hashCode() { return floatToIntBits(value); }
  public boolean equals(Object o) { return o instanceof Float && floatToIntBits(((Float) o).value) == floatToIntBits(value); }
  public static String toString(float f) { return toString0(f); }
  public String toString() { return toString0(value); }
'''
    else:
        extra = '''  public static native long doubleToLongBits(double d);
  public static native double longBitsToDouble(long l);
  static native String toString0(double d);
  static native double parse0(String s);
  public static final double MAX_VALUE = 1.7976931348623157E308, MIN_VALUE = 4.9E-324, POSITIVE_INFINITY = 1.0 / 0.0, NEGATIVE_INFINITY = -1.0 / 0.0, NaN = 0.0 / 0.0;
  public static double parseDouble(String s) throws NumberFormatException { return parse0(s); }
  public static Double valueOf(String s) throws NumberFormatException { return new Double(parse0(s)); }
  public int hashCode() { long b = doubleToLongBits(value); return (int) (b ^ (b >>> 32)); }
  public boolean equals(Object o) { return o instanceof Double && doubleToLongBits(((Double) o).value) == doubleToLongBits(value); }
  public static String toString(double d) { return toString0(d); }
  public String toString() { return toString0(value); }
'''
    w('java/lang/'+nm, f'''package java.lang;
public final class {nm} extends Number {{
  private final {prim} value;
  public {nm}({prim} v) {{ value = v; }}
  public static {nm} valueOf({prim} v) {{ return new {nm}(v); }}
  public int intValue() {{ return (int) value; }}
  public long longValue() {{ return (long) value; }}
  public float floatValue() {{ return (float) value; }}
  public double doubleValue() {{ return (double) value; }}
  public boolean isNaN() {{ return value != value; }}
  public boolean isInfinite() {{ return value == POSITIVE_INFINITY || value == NEGATIVE_INFINITY; }}
  public static boolean isNaN({prim} v) {{ return v != v; }}
  public static boolean isInfinite({prim} v) {{ return v == POSITIVE_INFINITY || v == NEGATIVE_INFINITY; }}
  public static int compare({prim} a, {prim} b) {{ return a < b ? -1 : (a > b ? 1 : 0); }}
{extra}}}
''')
w('java/lang/Math', r'''package java.lang;
public final class Math {
  public static final double PI = 3.141592653589793, E = 2.718281828459045;
  private static java.util.Random rnd;
  private Math() {}
  public static native double sin(double x); public static native double cos(double x); public static native double tan(double x);
  public static native double sqrt(double x); public static native double asin(double x); public static native double acos(double x);
  public static native double atan(double x); public static native double atan2(double y, double x); public static native double exp(double x);
  public static native double log(double x); public static native double pow(double a, double b);
  public static native double floor(double x); public static native double ceil(double x); public static native double rint(double x);
  public static int abs(int a) { return a < 0 ? -a : a; }
  public static long abs(long a) { return a < 0 ? -a : a; }
  public static float abs(float a) { return a <= 0.0f ? 0.0f - a : a; }
  public static double abs(double a) { return a <= 0.0 ? 0.0 - a : a; }
  public static int max(int a, int b) { return a >= b ? a : b; }
  public static long max(long a, long b) { return a >= b ? a : b; }
  public static float max(float a, float b) { return a >= b ? a : b; }
  public static double max(double a, double b) { return a >= b ? a : b; }
  public static int min(int a, int b) { return a <= b ? a : b; }
  public static long min(long a, long b) { return a <= b ? a : b; }
  public static float min(float a, float b) { return a <= b ? a : b; }
  public static double min(double a, double b) { return a <= b ? a : b; }
  public static int round(float a) { return (int) floor(a + 0.5f); }
  public static long round(double a) { return (long) floor(a + 0.5); }
  public static double toRadians(double d) { return d / 180.0 * PI; }
  public static double toDegrees(double r) { return r * 180.0 / PI; }
  public static synchronized double random() { if (rnd == null) rnd = new java.util.Random(); return rnd.nextDouble(); }
}
''')

# ---------------- String
w('java/lang/String', r'''package java.lang;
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
    String e = enc.toUpperCase();
    if (e.equals("UTF-8") || e.equals("UTF8")) return true;
    if (e.equals("ISO-8859-1") || e.equals("ISO8859_1") || e.equals("US-ASCII") || e.equals("ASCII") || e.equals("CP1252") || e.equals("WINDOWS-1252")) return false;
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
  public byte[] getBytes() { try { return getBytes("UTF-8"); } catch (UnsupportedEncodingException e) { return null; } }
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
''')

# ---------------- StringBuffer / StringBuilder
SB = r'''package java.lang;
public final class NAME {
  private char[] buf; private int count;
  public NAME() { buf = new char[16]; }
  public NAME(int cap) { if (cap < 0) throw new NegativeArraySizeException(); buf = new char[cap < 1 ? 1 : cap]; }
  public NAME(String s) { buf = new char[s.length() + 16]; append(s); }
  public int length() { return count; }
  public int capacity() { return buf.length; }
  public void ensureCapacity(int min) {
    if (min > buf.length) { int n = buf.length * 2 + 2; if (n < min) n = min; char[] nb = new char[n]; System.arraycopy(buf, 0, nb, 0, count); buf = nb; }
  }
  public void setLength(int n) { if (n < 0) throw new StringIndexOutOfBoundsException("length " + n); ensureCapacity(n); for (int i = count; i < n; i++) buf[i] = '\0'; count = n; }
  public char charAt(int i) { if (i < 0 || i >= count) throw new StringIndexOutOfBoundsException("index " + i); return buf[i]; }
  public void setCharAt(int i, char c) { if (i < 0 || i >= count) throw new StringIndexOutOfBoundsException("index " + i); buf[i] = c; }
  public void getChars(int sb, int se, char[] dst, int db) { System.arraycopy(buf, sb, dst, db, se - sb); }
  public NAME append(String s) { if (s == null) s = "null"; int n = s.length(); ensureCapacity(count + n); s.getChars(0, n, buf, count); count += n; return this; }
  public NAME append(Object o) { return append(String.valueOf(o)); }
  public NAME append(char[] c) { ensureCapacity(count + c.length); System.arraycopy(c, 0, buf, count, c.length); count += c.length; return this; }
  public NAME append(char[] c, int off, int len) { ensureCapacity(count + len); System.arraycopy(c, off, buf, count, len); count += len; return this; }
  public NAME append(char c) { ensureCapacity(count + 1); buf[count++] = c; return this; }
  public NAME append(boolean b) { return append(b ? "true" : "false"); }
  public NAME append(int i) { return append(Integer.toString(i)); }
  public NAME append(long l) { return append(Long.toString(l)); }
  public NAME append(float f) { return append(Float.toString(f)); }
  public NAME append(double d) { return append(Double.toString(d)); }
  public NAME insert(int off, String s) {
    if (off < 0 || off > count) throw new StringIndexOutOfBoundsException("offset " + off);
    if (s == null) s = "null";
    int n = s.length(); ensureCapacity(count + n);
    System.arraycopy(buf, off, buf, off + n, count - off); s.getChars(0, n, buf, off); count += n; return this;
  }
  public NAME insert(int off, Object o) { return insert(off, String.valueOf(o)); }
  public NAME insert(int off, char c) { return insert(off, String.valueOf(c)); }
  public NAME insert(int off, int i) { return insert(off, Integer.toString(i)); }
  public NAME insert(int off, long l) { return insert(off, Long.toString(l)); }
  public NAME insert(int off, boolean b) { return insert(off, String.valueOf(b)); }
  public NAME delete(int s, int e) {
    if (e > count) e = count;
    if (s < 0 || s > e) throw new StringIndexOutOfBoundsException("start " + s + ", end " + e);
    System.arraycopy(buf, e, buf, s, count - e); count -= e - s; return this;
  }
  public NAME deleteCharAt(int i) { if (i < 0 || i >= count) throw new StringIndexOutOfBoundsException("index " + i); return delete(i, i + 1); }
  public NAME reverse() { for (int i = 0, j = count - 1; i < j; i++, j--) { char t = buf[i]; buf[i] = buf[j]; buf[j] = t; } return this; }
  public int indexOf(String s) { return toString().indexOf(s); }
  public String toString() { return new String(buf, 0, count); }
}
'''
w('java/lang/StringBuffer', SB.replace('NAME','StringBuffer'))
w('java/lang/StringBuilder', SB.replace('NAME','StringBuilder'))
print('lang ok')
