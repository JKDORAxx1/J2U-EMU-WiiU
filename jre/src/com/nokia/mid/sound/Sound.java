package com.nokia.mid.sound;
import java.io.ByteArrayInputStream;
import javax.microedition.media.*;
import javax.microedition.media.control.VolumeControl;
// API de sonido de Nokia sobre el motor MMAPI del emulador (WAV y MIDI; los tonos de timbre Nokia no se reproducen).
public class Sound {
  public static final int FORMAT_TONE = 1, FORMAT_WAV = 5;
  public static final int SOUND_PLAYING = 0, SOUND_STOPPED = 1, SOUND_UNINITIALIZED = 3;
  private Player player; private int state = SOUND_UNINITIALIZED, gain = 255, toneNote = -1, toneMs;
  private SoundListener listener; private boolean listening;
  public Sound(byte[] data, int type) { init(data, type); }
  public Sound(int freq, long duration) { init(freq, duration); }
  public static int getConcurrentSoundCount(int type) { return 1; }
  public static int[] getSupportedFormats() { return new int[] { FORMAT_WAV, FORMAT_TONE }; }
  public int getGain() { return gain; }
  public void setGain(int g) { gain = g < 0 ? 0 : g > 255 ? 255 : g; apply(); }
  public int getState() { return state; }
  public void init(byte[] data, int type) {
    release();
    if (data == null) throw new NullPointerException();
    try { player = Manager.createPlayer(new ByteArrayInputStream(data), null); player.realize(); state = SOUND_STOPPED; }
    catch (Throwable e) { player = null; state = SOUND_UNINITIALIZED; }
    apply();
  }
  public void init(int freq, long duration) {
    release();
    if (freq < 0 || duration <= 0) throw new IllegalArgumentException();
    double n = 69; double f = freq <= 0 ? 440 : freq;
    while (f > 466.2) { f /= 1.0594631; n++; } while (f < 415.3) { f *= 1.0594631; n--; }
    toneNote = (int) n < 0 ? 0 : (int) n > 127 ? 127 : (int) n; toneMs = (int) duration; state = SOUND_STOPPED;
  }
  private void apply() {
    if (player == null) return;
    try { VolumeControl vc = (VolumeControl) player.getControl("VolumeControl"); if (vc != null) vc.setLevel(gain * 100 / 255); } catch (Throwable e) {}
  }
  public void play(int loop) {
    if (state == SOUND_UNINITIALIZED) return;
    try {
      if (player != null) {
        player.stop(); player.setMediaTime(0); player.setLoopCount(loop <= 0 ? -1 : loop);
        if (!listening) { listening = true; player.addPlayerListener(new PlayerListener() { public void playerUpdate(Player p, String e, Object d) {
          if (e == PlayerListener.END_OF_MEDIA || e == PlayerListener.STOPPED) { if (state == SOUND_PLAYING) { state = SOUND_STOPPED; notifyState(SOUND_STOPPED); } } } }); }
        player.start();
      } else if (toneNote >= 0) Manager.playTone(toneNote, toneMs, gain * 100 / 255);
      state = SOUND_PLAYING; notifyState(SOUND_PLAYING);
    } catch (Throwable e) {}
  }
  public void stop() { if (player != null) { try { player.stop(); } catch (Throwable e) {} } if (state == SOUND_PLAYING) { state = SOUND_STOPPED; notifyState(SOUND_STOPPED); } }
  public void resume() { if (player != null && state == SOUND_STOPPED) { try { player.start(); state = SOUND_PLAYING; notifyState(SOUND_PLAYING); } catch (Throwable e) {} } }
  public void release() { if (player != null) { try { player.close(); } catch (Throwable e) {} player = null; } state = SOUND_UNINITIALIZED; listening = false; toneNote = -1; }
  public void setSoundListener(SoundListener l) { listener = l; }
  private void notifyState(int ev) { SoundListener l = listener; if (l != null) { try { l.soundStateChanged(this, ev); } catch (Throwable e) {} } }
}
