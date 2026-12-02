import java.util.*;

interface Shape { double area(); String name(); int SIDES = 0; }
abstract class Base implements Shape {
    static int created;
    static { System.out.println("Base.<clinit>"); }
    protected String label;
    { created++; }
    Base(String l) { label = l; System.out.println("Base(" + l + ")"); }
    public String name() { return label; }
    public String toString() { return name() + "[" + area() + "]"; }
}
class Rect extends Base {
    int w, h;
    static { System.out.println("Rect.<clinit>"); }
    Rect(int w, int h) { super("rect"); this.w = w; this.h = h; }
    public double area() { return w * h; }
}
class Circle extends Base {
    double r;
    Circle(double r) { super("circle"); this.r = r; }
    public double area() { return Math.PI * r * r; }
    public String name() { return "C:" + super.name(); }
}
class MyEx extends Exception { int code; MyEx(String m, int c) { super(m); code = c; } }

public class Test1 {
    static int fib(int n) { return n < 2 ? n : fib(n - 1) + fib(n - 2); }
    static int fin() { try { return 1; } finally { System.out.println("finally in fin()"); } }
    static void thrower(int k) throws MyEx { if (k > 2) throw new MyEx("too big", k); }
    static String sw(String s) {
        switch (s) { case "a": return "A"; case "bb": return "BB"; case "ccc": return "CCC"; default: return "?"; }
    }
    static int sw2(int x) {
        switch (x) { case 1: return 10; case 2: return 20; case 3: return 30; case 100: return 1000; default: return -1; }
    }
    static int sw3(int x) { switch (x) { case 1: return 10; case 5: return 50; case 1000: return 5000; default: return 0; } }

    public static void main(String[] args) throws Exception {
        // --- aritmética
        int a = Integer.MAX_VALUE; a++;
        System.out.println("overflow " + a + " " + (Integer.MIN_VALUE / -1) + " " + (Integer.MIN_VALUE % -1));
        System.out.println("shifts " + (-8 >> 1) + " " + (-8 >>> 28) + " " + (1 << 33) + " " + (1L << 33) + " " + (-1L >>> 60));
        long big = 1234567890123456789L;
        System.out.println("long " + big * 3 + " " + big / 7 + " " + big % 1000 + " " + (big ^ 0xFFFF) + " " + Long.MAX_VALUE + " " + Long.MIN_VALUE);
        System.out.println("casts " + (byte) 200 + " " + (short) 70000 + " " + (char) 65 + " " + (int) 3.99 + " " + (int) -3.99 + " " + (long) 1e30 + " " + (int) Double.NaN + " " + (int) 1e20f);
        System.out.println("float " + (1.0f / 3) + " " + (2.0 / 3) + " " + 100.0f + " " + 1e10 + " " + 1.5e-5 + " " + 0.001 + " " + 123456789.0 + " " + 3.0e7f + " " + (float) 0.1 + " " + 5e-324);
        System.out.println("float2 " + (0.1 + 0.2) + " " + (float) (0.1 + 0.2) + " " + 1.0 / 0 + " " + -1.0 / 0 + " " + 0.0 / 0 + " " + (-0.0) + " " + 7.5 % 2 + " " + -7.5 % 2);
        System.out.println("cmp " + (0.0 == -0.0) + " " + (Double.NaN == Double.NaN) + " " + (Double.NaN != Double.NaN) + " " + (1.0 < Double.NaN));
        System.out.println("math " + Math.abs(-5) + " " + Math.max(3, 9) + " " + Math.min(-1L, 4L) + " " + Math.sqrt(144) + " " + Math.floor(-2.5) + " " + Math.ceil(2.1) + " " + Math.round(2.5) + " " + Math.round(-2.5) + " " + Math.pow(2, 10));
        // --- strings
        String s = "Hello, World";
        System.out.println(s.length() + " " + s.charAt(4) + " " + s.substring(7) + " " + s.substring(0, 5) + " " + s.indexOf('o') + " " + s.indexOf("World") + " " + s.lastIndexOf('o') + " " + s.toUpperCase() + " " + s.toLowerCase());
        System.out.println("  trim me ".trim() + "|" + "abc".compareTo("abd") + "|" + "abc".equals("abc") + "|" + "ABC".equalsIgnoreCase("abc") + "|" + s.replace('l', 'L') + "|" + s.startsWith("Hell") + "|" + s.endsWith("x"));
        System.out.println(sw("a") + sw("bb") + sw("ccc") + sw("zzz") + " " + sw2(1) + sw2(3) + sw2(100) + sw2(7) + " " + sw3(1) + sw3(5) + sw3(1000) + sw3(2));
        String s1 = "ab", s2 = "a" + "b", s3 = new String("ab");
        System.out.println((s1 == s2) + " " + (s1 == s3) + " " + (s1 == s3.intern()) + " " + s1.hashCode() + " " + "hello".hashCode());
        StringBuffer sb = new StringBuffer();
        for (int i = 0; i < 5; i++) sb.append(i).append(',');
        sb.insert(0, "[").append(']').reverse();
        System.out.println(sb + " " + sb.length() + " " + Integer.toHexString(-1) + " " + Integer.toBinaryString(10) + " " + Integer.toString(255, 16) + " " + Long.toString(-99999999999L) + " " + Integer.parseInt("-123") + " " + Integer.parseInt("7f", 16));
        char[] cs = {'x', 'y', 'z'};
        System.out.println(new String(cs) + String.valueOf(cs, 0, 2 > 1 ? 3 : 0).length() + " " + String.valueOf(3.5f) + String.valueOf(true) + String.valueOf('c') + String.valueOf(10L));
        // --- arreglos
        int[] arr = new int[5];
        for (int i = 0; i < arr.length; i++) arr[i] = i * i;
        int[] cl = (int[]) arr.clone(); cl[0] = 99;
        int[][] grid = new int[3][4]; grid[2][3] = 7;
        int[][][] cube = new int[2][3][]; 
        long[] la = new long[3]; la[1] = 1L << 40; double[] da = {1.5, 2.5}; byte[] ba = new byte[3]; ba[0] = (byte) 200; char[] ca = new char[2]; ca[0] = 'q'; boolean[] za = new boolean[2]; za[1] = true;
        System.out.println(arr[4] + " " + cl[0] + arr[0] + " " + grid[2][3] + grid.length + grid[0].length + " " + cube[1].length + (cube[1][0] == null) + " " + la[1] + " " + da[1] + " " + ba[0] + " " + (int) ca[0] + " " + za[1]);
        int[] dst = new int[8]; System.arraycopy(arr, 1, dst, 2, 3); System.arraycopy(dst, 2, dst, 3, 4);
        System.out.println(dst[0] + "," + dst[1] + "," + dst[2] + "," + dst[3] + "," + dst[4] + "," + dst[5] + "," + dst[6]);
        Object[] objs = new String[2];
        try { objs[0] = new Integer(1); } catch (ArrayStoreException e) { System.out.println("ArrayStoreException"); }
        try { int[] z = new int[2]; z[2] = 1; } catch (ArrayIndexOutOfBoundsException e) { System.out.println("AIOOBE"); }
        try { int[] z = new int[-1]; } catch (NegativeArraySizeException e) { System.out.println("NASE"); }
        // --- excepciones
        try { System.out.println(1 / (arr[0])); } catch (ArithmeticException e) { System.out.println("AE " + e.getMessage()); }
        try { String n = null; n.length(); } catch (NullPointerException e) { System.out.println("NPE"); }
        try { Object o = "s"; Integer i = (Integer) o; } catch (ClassCastException e) { System.out.println("CCE"); }
        try { Integer.parseInt("abc"); } catch (NumberFormatException e) { System.out.println(e.getMessage()); }
        try { thrower(1); thrower(5); } catch (MyEx e) { System.out.println("MyEx " + e.getMessage() + " " + e.code); } finally { System.out.println("finally 1"); }
        System.out.println(fin());
        try { try { throw new IllegalStateException("inner"); } finally { System.out.println("cleanup"); } } catch (RuntimeException e) { System.out.println("caught " + e); }
        // --- objetos
        System.out.println("before shapes");
        Shape[] shapes = { new Rect(3, 4), new Circle(1.5) };
        for (int i = 0; i < shapes.length; i++) System.out.println(shapes[i] + " " + (shapes[i] instanceof Rect) + " " + (shapes[i] instanceof Base) + " " + Shape.SIDES);
        System.out.println("created " + Base.created);
        Object ob = new Object();
        System.out.println((ob.hashCode() == ob.hashCode()) + " " + ob.equals(ob) + " " + new Rect(1, 1).getClass().getName() + " " + (shapes[0].getClass() == Rect.class));
        Runnable anon = new Runnable() { public void run() { System.out.println("anon run " + fib(15)); } };
        anon.run();
        // --- colecciones
        Vector v = new Vector();
        for (int i = 0; i < 12; i++) v.addElement(new Integer(i * 3));
        v.removeElementAt(2); v.insertElementAt("ins", 1);
        System.out.println(v + " " + v.size() + " " + v.indexOf(new Integer(9)) + " " + v.contains("ins") + " " + v.firstElement() + " " + v.lastElement());
        Stack st = new Stack(); st.push("a"); st.push("b"); st.push("c");
        System.out.println(st.pop() + (String) st.peek() + st.size() + st.search("a") + st.empty());
        Hashtable ht = new Hashtable();
        String[] keys = {"one", "two", "three", "four", "five", "six", "seven", "eight", "nine", "ten", "eleven", "twelve", "thirteen"};
        for (int i = 0; i < keys.length; i++) ht.put(keys[i], new Integer(i + 1));
        ht.put("two", new Integer(22)); ht.remove("ten");
        StringBuffer ks = new StringBuffer();
        for (Enumeration e = ht.keys(); e.hasMoreElements();) { Object k = e.nextElement(); ks.append(k).append('=').append(ht.get(k)).append(' '); }
        System.out.println(ks + "| " + ht.size() + " " + ht.containsKey("six") + " " + ht.get("nope"));
        Hashtable hi = new Hashtable(); for (int i = 0; i < 20; i++) hi.put(new Integer(i * 7), "v" + i);
        for (Enumeration e = hi.elements(); e.hasMoreElements();) System.out.print(e.nextElement() + " ");
        System.out.println();
        Random rnd = new Random(42);
        System.out.println(rnd.nextInt() + " " + rnd.nextInt(100) + " " + rnd.nextInt(64) + " " + rnd.nextLong() + " " + rnd.nextBoolean() + " " + rnd.nextDouble() + " " + rnd.nextFloat());
        // --- hilos
        final int[] counter = new int[1];
        final Object lock = new Object();
        Thread[] ts = new Thread[4];
        for (int i = 0; i < ts.length; i++) {
            ts[i] = new Thread(new Runnable() { public void run() { for (int k = 0; k < 2000; k++) { synchronized (lock) { counter[0]++; } if (k % 500 == 0) Thread.yield(); } } });
            ts[i].start();
        }
        for (int i = 0; i < ts.length; i++) ts[i].join();
        System.out.println("counter " + counter[0]);
        final Vector queue = new Vector();
        Thread prod = new Thread(new Runnable() { public void run() {
            for (int i = 0; i < 5; i++) { try { Thread.sleep(5); } catch (InterruptedException e) {} synchronized (queue) { queue.addElement(new Integer(i)); queue.notify(); } }
        } });
        prod.start();
        int got = 0, sum = 0;
        while (got < 5) { synchronized (queue) { while (queue.isEmpty()) queue.wait(); sum += ((Integer) queue.elementAt(0)).intValue(); queue.removeElementAt(0); got++; } }
        System.out.println("consumed sum " + sum + " alive=" + prod.isAlive());
        Thread t3 = new Thread(new Runnable() { public void run() { try { Thread.sleep(10000); System.out.println("not interrupted"); } catch (InterruptedException e) { System.out.println("interrupted!"); } } });
        t3.start(); Thread.sleep(20); t3.interrupt(); t3.join();
        System.out.println(Thread.currentThread().getName());
        // --- bucles / rendimiento
        long acc = 0; for (int i = 0; i < 300000; i++) { acc += i % 7 * (i & 3); }
        System.out.println("fib(20)=" + fib(20) + " acc=" + acc);
        // --- GC
        Object keep = new int[10];
        for (int i = 0; i < 20000; i++) { String tmp = "x" + i; int[] junk = new int[100]; junk[0] = tmp.length(); keep = (i % 1000 == 0) ? new Vector() : keep; }
        System.out.println("gc done " + (keep instanceof Vector));
        System.out.println(System.getProperty("microedition.platform") + " " + (System.currentTimeMillis() > 0));
        System.exit(0);
    }
}
