package java.util;
public class Timer {
  private Vector tasks = new Vector();
  private boolean dead;
  private Thread thread;
  public Timer() {
    thread = new Thread(new Runnable() { public void run() { loop(); } }, "Timer");
    thread.start();
  }
  private void loop() {
    for (;;) {
      TimerTask due = null;
      synchronized (tasks) {
        if (dead) return;
        long now = System.currentTimeMillis(), soon = -1;
        for (int i = 0; i < tasks.size(); i++) {
          TimerTask t = (TimerTask) tasks.elementAt(i);
          if (t.cancelled) { tasks.removeElementAt(i--); continue; }
          if (t.next <= now) { due = t; break; }
          if (soon < 0 || t.next < soon) soon = t.next;
        }
        if (due == null) { try { tasks.wait(soon < 0 ? 0 : (soon - now)); } catch (InterruptedException e) {} continue; }
        if (due.period > 0) due.next += due.period; else tasks.removeElement(due);
      }
      try { due.run(); } catch (RuntimeException e) { synchronized (tasks) { dead = true; } return; }
    }
  }
  private void sched(TimerTask t, long first, long period) {
    synchronized (tasks) {
      if (dead) throw new IllegalStateException("Timer already cancelled.");
      if (t.scheduled) throw new IllegalStateException("Task already scheduled or cancelled");
      t.scheduled = true; t.next = System.currentTimeMillis() + first; t.period = period;
      tasks.addElement(t); tasks.notify();
    }
  }
  public void schedule(TimerTask t, long delay) { sched(t, delay, 0); }
  public void schedule(TimerTask t, long delay, long period) { sched(t, delay, period); }
  public void scheduleAtFixedRate(TimerTask t, long delay, long period) { sched(t, delay, period); }
  public void cancel() { synchronized (tasks) { dead = true; tasks.removeAllElements(); tasks.notify(); } }
}
