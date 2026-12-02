package javax.microedition.media;
import javax.microedition.media.control.VolumeControl;
// Para formatos que el motor no sabe reproducir (MP3, AMR, OGG...): el juego sigue funcionando, sin sonido.
final class SilentPlayer implements Player, VolumeControl {
  int state = UNREALIZED, level = 100; boolean muted; String type;
  SilentPlayer(String type) { this.type = type == null ? "audio/unknown" : type; }
  public void realize() { if (state == UNREALIZED) state = REALIZED; }
  public void prefetch() { if (state < PREFETCHED) state = PREFETCHED; }
  public void start() { if (state != CLOSED) state = STARTED; }
  public void stop() { if (state == STARTED) state = PREFETCHED; }
  public void deallocate() { if (state != CLOSED) state = REALIZED; }
  public void close() { state = CLOSED; }
  public int getState() { return state; }
  public long getDuration() { return TIME_UNKNOWN; } public long getMediaTime() { return 0; } public long setMediaTime(long t) { return t; }
  public void setLoopCount(int c) {} public String getContentType() { return type; }
  public void addPlayerListener(PlayerListener l) {} public void removePlayerListener(PlayerListener l) {}
  public Control getControl(String t) { return t != null && t.endsWith("VolumeControl") ? this : null; } public Control[] getControls() { return new Control[] { this }; }
  public void setMute(boolean m) { muted = m; } public boolean isMuted() { return muted; } public int setLevel(int l) { level = l < 0 ? 0 : l > 100 ? 100 : l; return level; } public int getLevel() { return level; }
}
