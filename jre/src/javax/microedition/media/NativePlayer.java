package javax.microedition.media;
import java.util.Vector;
import javax.microedition.media.control.VolumeControl;
// Reproductor respaldado por el motor nativo. Conserva los bytes originales: si el motor libera el recurso
// (demasiados reproductores abiertos) se vuelve a abrir al llamar a start().
class NativePlayer implements Player, VolumeControl {
  byte[] data; String type; int h; boolean tone;
  int state = UNREALIZED, loops = 1, level = 100; boolean muted;
  Vector listeners;
  NativePlayer(byte[] data, String type) { this.data = data; this.type = type; }

  synchronized boolean ensureOpen() {
    if (h != 0 && Sound.state0(h) >= 0) return true;
    h = 0;
    if (data == null) return false;
    h = tone ? Sound.openTone0(data) : Sound.open0(data);
    if (h != 0) Sound.volume0(h, muted ? 0 : level);
    return h != 0;
  }
  void checkOpen() { if (state == CLOSED) throw new IllegalStateException("Player cerrado"); }
  public void realize() throws MediaException { checkOpen(); if (state == UNREALIZED) state = REALIZED; }
  public void prefetch() throws MediaException {
    checkOpen();
    if (state == UNREALIZED) state = REALIZED;
    if (state == REALIZED) { if (!ensureOpen()) throw new MediaException("Formato de audio no soportado"); state = PREFETCHED; }
  }
  public void start() throws MediaException {
    checkOpen();
    if (state == STARTED) return;
    prefetch();
    if (!ensureOpen() || !Sound.play0(h, loops)) {
      h = 0;
      if (!ensureOpen() || !Sound.play0(h, loops)) throw new MediaException("No se pudo reproducir");
    }
    state = STARTED;
    if (listeners != null) Manager.register(this);
    fire(PlayerListener.STARTED, new Long(getMediaTime()));
  }
  public void stop() throws MediaException {
    checkOpen();
    if (state != STARTED) return;
    Sound.stop0(h);
    state = PREFETCHED;
    Manager.unregister(this);
    fire(PlayerListener.STOPPED, new Long(getMediaTime()));
  }
  public void deallocate() {
    if (state == CLOSED) return;
    if (state == STARTED) { try { stop(); } catch (MediaException e) {} }
    if (state == PREFETCHED) { if (h != 0) { Sound.close0(h); h = 0; } state = REALIZED; }
  }
  public void close() {
    if (state == CLOSED) return;
    if (state == STARTED) { Sound.stop0(h); Manager.unregister(this); }
    if (h != 0) { Sound.close0(h); h = 0; }
    state = CLOSED;
    fire(PlayerListener.CLOSED, null);
    listeners = null; data = null;
  }
  // Se llama desde getState() y desde el hilo de eventos: detecta que el motor termino de reproducir.
  void checkEnd() {
    boolean ended = false;
    synchronized (this) {
      if (state == STARTED && h != 0 && Sound.state0(h) == 0) { state = PREFETCHED; ended = true; }
    }
    if (ended) { Manager.unregister(this); fire(PlayerListener.END_OF_MEDIA, new Long(getDuration())); }
  }
  public int getState() { if (state == STARTED) checkEnd(); return state; }
  public long getDuration() { if (h == 0 || state == CLOSED) return TIME_UNKNOWN; long d = Sound.duration0(h); return d < 0 ? TIME_UNKNOWN : d; }
  public long getMediaTime() { return (h == 0 || state == CLOSED) ? 0 : Sound.time0(h); }
  public long setMediaTime(long t) throws MediaException {
    checkOpen();
    if (t < 0) throw new MediaException("Tiempo no valido");
    if (!ensureOpen()) throw new MediaException("Formato de audio no soportado");
    Sound.seek0(h, t);
    return Sound.time0(h);
  }
  public void setLoopCount(int c) {
    checkOpen();
    if (c == 0) throw new IllegalArgumentException("loopCount = 0");
    loops = c;
  }
  public String getContentType() { checkOpen(); return type; }
  public void addPlayerListener(PlayerListener l) {
    checkOpen();
    if (l == null) return;
    if (listeners == null) listeners = new Vector();
    if (!listeners.contains(l)) listeners.addElement(l);
    if (state == STARTED) Manager.register(this);
    Manager.startPoller();
  }
  public void removePlayerListener(PlayerListener l) { if (listeners != null) listeners.removeElement(l); }
  void fire(String ev, Object d) {
    Vector v = listeners;
    if (v == null || v.size() == 0) return;
    Object[] snap = new Object[v.size()];
    v.copyInto(snap);
    for (int i = 0; i < snap.length; i++) {
      try { ((PlayerListener) snap[i]).playerUpdate(this, ev, d); } catch (Throwable t) {}
    }
  }
  public Control getControl(String t) {
    if (t == null) throw new IllegalArgumentException();
    if (t.endsWith("VolumeControl")) return this;
    if (t.endsWith("ToneControl") && this instanceof javax.microedition.media.control.ToneControl) return (Control) this;
    return null;
  }
  public Control[] getControls() { return new Control[] { this }; }
  public void setMute(boolean m) { muted = m; if (h != 0) Sound.volume0(h, muted ? 0 : level); }
  public boolean isMuted() { return muted; }
  public int setLevel(int l) { level = l < 0 ? 0 : l > 100 ? 100 : l; if (h != 0) Sound.volume0(h, muted ? 0 : level); return level; }
  public int getLevel() { return level; }
}
