import java.util.*;
public class Bench {
    static int fib(int n) { return n < 2 ? n : fib(n - 1) + fib(n - 2); }
    static class Node { Node next; int v; Node(int v, Node n) { this.v = v; next = n; } }
    public static void main(String[] a) {
        long t0 = System.currentTimeMillis();
        System.out.println("fib(27)=" + fib(27));
        long t1 = System.currentTimeMillis();
        int[] sieve = new int[2000000]; int cnt = 0;
        for (int i = 2; i < sieve.length; i++) { if (sieve[i] == 0) { cnt++; for (int j = i * 2; j < sieve.length; j += i) sieve[j] = 1; } }
        System.out.println("primes=" + cnt);
        long t2 = System.currentTimeMillis();
        Node head = null; long sum = 0;
        for (int r = 0; r < 200; r++) { head = null; for (int i = 0; i < 5000; i++) head = new Node(i, head); for (Node n = head; n != null; n = n.next) sum += n.v; }
        System.out.println("list sum=" + sum);
        long t3 = System.currentTimeMillis();
        StringBuffer sb = new StringBuffer(); for (int i = 0; i < 20000; i++) { sb.append(i); if (sb.length() > 1000) sb.setLength(0); }
        System.out.println("sb=" + sb.length());
        long t4 = System.currentTimeMillis();
        System.err.println("TIMES fib=" + (t1 - t0) + "ms sieve=" + (t2 - t1) + "ms alloc=" + (t3 - t2) + "ms sb=" + (t4 - t3) + "ms");
    }
}
