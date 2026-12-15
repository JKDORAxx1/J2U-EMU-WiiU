public class Q {
    static class A { int x = 1; Object o = "a"; float f = 1.5f; byte b; long l = 5;
        int getX() { return x; } Object getO() { return o; } float getF() { return f; } void setX(int v) { x = v; } void setO(Object v) { o = v; }
        void setF(float v) { f = v; } void setB(int v) { b = (byte) v; } long getL() { return l; } void nada() {} }
    static class B extends A { int getX() { return x * 100; } void nada() { x++; } }
    static class Late { static int v; static { v = 42; System.out.println("clinit Late"); } static int get() { return v; } }
    static int sv = 7; static Object so; static int getSv() { return sv; } static Object getSo() { return so; } static void vacio() {}
    static synchronized int sync() { return sv; }
    public static void main(String[] a) {
        A[] arr = { new A(), new B() }; long acc = 0;
        for (int r = 0; r < 20000; r++) { A p = arr[r & 1]; p.setX(r); acc += p.getX(); p.nada(); acc += p.getX(); p.setF(r * 0.5f); acc += (long) p.getF();
            p.setO(r % 3 == 0 ? null : "s"); acc += p.getO() == null ? 1 : 2; p.setB(r); acc += p.b; acc += p.getL(); sv = r; acc += getSv() + sync(); vacio(); }
        System.out.println("acc=" + acc + " so=" + getSo());
        System.out.println("late=" + Late.get());
        A n = null; try { n.getX(); } catch (NullPointerException e) { System.out.println("npe1"); }
        try { n.setX(3); } catch (NullPointerException e) { System.out.println("npe2"); }
        try { n.nada(); } catch (NullPointerException e) { System.out.println("npe3"); }
    }
}
