package javax.microedition.media;
import javax.microedition.media.control.ToneControl;
// Reproductor de "device://tone": se programa con ToneControl.setSequence().
final class TonePlayer extends NativePlayer implements ToneControl {
  TonePlayer() { super(null, "audio/x-tone-seq"); tone = true; }
  public void setSequence(byte[] seq) {
    if (seq == null) throw new IllegalArgumentException("sequence = null");
    if (state == CLOSED || state == STARTED) throw new IllegalStateException();
    int nh = Sound.openTone0(seq);
    if (nh == 0) throw new IllegalArgumentException("Secuencia de tonos no valida");
    if (h != 0) Sound.close0(h);
    h = nh; data = seq;
    Sound.volume0(h, muted ? 0 : level);
    if (state == UNREALIZED) state = REALIZED;
  }
}
