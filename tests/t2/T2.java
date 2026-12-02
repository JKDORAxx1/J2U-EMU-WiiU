public class T2 {
    static int c;
    public static void main(String[] a) throws Exception {
        final Object lock = new Object();
        System.out.println("start");
        Thread t = new Thread(new Runnable() { public void run() { System.out.println("in thread"); synchronized (lock) { c++; } System.out.println("thread done"); } });
        t.start();
        System.out.println("started");
        t.join();
        System.out.println("joined " + c);
    }
}
