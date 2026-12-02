package javax.microedition.media;
import java.io.*;
import java.util.Vector;
public final class Manager {
  public static final String TONE_DEVICE_LOCATOR = "device://tone";
  private static final Vector active = new Vector();     // reproductores sonando con oyentes
  private static Thread poller;
  private Manager() {}

  static void register(NativePlayer p) { synchronized (active) { if (!active.contains(p)) active.addElement(p); } }
  static void unregister(NativePlayer p) { synchronized (active) { active.removeElement(p); } }
  static synchronized void startPoller() {
    if (poller != null) return;
    poller = new Thread(new Runnable() { public void run() { pollLoop(); } }, "MediaEvents");
    poller.setDaemon(true);
    poller.start();
  }
  private static void pollLoop() {
    while (true) {
      try { Thread.sleep(40); } catch (InterruptedException e) {}
      Object[] snap;
      synchronized (active) { snap = new Object[active.size()]; active.copyInto(snap); }
      for (int i = 0; i < snap.length; i++) { try { ((NativePlayer) snap[i]).checkEnd(); } catch (Throwable t) {} }
    }
  }
  private static byte[] readAll(InputStream in) throws IOException {
    ByteArrayOutputStream bo = new ByteArrayOutputStream(8192);
    byte[] buf = new byte[4096];
    int n;
    while ((n = in.read(buf, 0, buf.length)) > 0) {
      bo.write(buf, 0, n);
      if (bo.size() > 16 * 1024 * 1024) throw new IOException("Archivo de audio demasiado grande");
    }
    return bo.toByteArray();
  }
  private static boolean has(String s, String sub) { return s != null && s.indexOf(sub) >= 0; }
  public static Player createPlayer(InputStream in, String type) throws IOException, MediaException {
    if (in == null) throw new IllegalArgumentException("stream = null");
    byte[] d = readAll(in);
    if (has(type, "tone")) {
      TonePlayer tp = new TonePlayer();
      try { tp.setSequence(d); } catch (IllegalArgumentException e) { throw new MediaException("Secuencia de tonos no valida"); }
      return tp;
    }
    String ct = type;
    if (d.length >= 4 && d[0] == 'M' && d[1] == 'T' && d[2] == 'h' && d[3] == 'd') ct = "audio/midi";
    else if (d.length >= 12 && d[0] == 'R' && d[1] == 'I' && d[2] == 'F' && d[3] == 'F') ct = d[8] == 'R' ? "audio/midi" : "audio/x-wav";
    NativePlayer np = new NativePlayer(d, ct == null ? "audio/x-wav" : ct);
    if (!np.ensureOpen()) return new SilentPlayer(type);   // formato no soportado: sin sonido pero sin romper el juego
    return np;
  }
  public static Player createPlayer(String locator) throws IOException, MediaException {
    if (locator == null) throw new IllegalArgumentException("locator = null");
    if (locator.equals(TONE_DEVICE_LOCATOR)) return new TonePlayer();
    return new SilentPlayer(null);
  }
  public static void playTone(int note, int duration, int volume) throws MediaException {
    if (note < 0 || note > 127 || duration <= 0) throw new IllegalArgumentException("note/duration no validos");
    if (volume < 0) volume = 0; else if (volume > 100) volume = 100;
    Sound.tone0(note, duration, volume);
  }
  public static String[] getSupportedContentTypes(String protocol) {
    if (protocol != null && protocol.equals("device")) return new String[] { "audio/x-tone-seq" };
    if (protocol != null) return new String[0];
    return new String[] { "audio/midi", "audio/mid", "audio/x-midi", "audio/sp-midi", "audio/x-wav", "audio/wav", "audio/x-tone-seq" };
  }
  public static String[] getSupportedProtocols(String type) {
    if (type == null || has(type, "tone")) return new String[] { "device" };
    return new String[0];
  }
}
