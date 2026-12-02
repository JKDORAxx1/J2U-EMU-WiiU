package java.lang;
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
