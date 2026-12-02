import javax.microedition.midlet.*;
import javax.microedition.media.*;
import javax.microedition.media.control.*;
import java.io.*;

public class Snd extends MIDlet implements PlayerListener {
  int endCount;
  public void playerUpdate(Player p, String ev, Object data) { if (ev.equals(PlayerListener.END_OF_MEDIA)) endCount++; System.out.println("evento " + ev); }
  protected void pauseApp() {}
  protected void destroyApp(boolean u) {}
  static void say(String s) { System.out.println(s); }
  protected void startApp() {
    new Thread(new Runnable() { public void run() { try { test(); } catch (Throwable t) { say("EXCEPCION " + t); } say("FIN"); notifyDestroyed(); } }).start();
  }
  void test() throws Exception {
    // 1) WAV con oyente
    InputStream in = getClass().getResourceAsStream("/beep.wav");
    Player p = Manager.createPlayer(in, "audio/x-wav");
    say("wav estado0=" + p.getState() + " tipo=" + p.getContentType());
    p.addPlayerListener(this);
    p.prefetch();
    say("wav prefetch=" + p.getState() + " dur=" + p.getDuration());
    VolumeControl vc = (VolumeControl) p.getControl("VolumeControl");
    say("volumen=" + vc.getLevel() + " -> " + vc.setLevel(80));
    p.start();
    say("wav start=" + p.getState());
    Thread.sleep(900);
    say("wav tras 0.9 s: estado=" + p.getState() + " fines=" + endCount);
    // reutilizar el mismo player
    p.start(); Thread.sleep(900);
    say("wav 2a vez: fines=" + endCount);
    p.close();
    say("wav cerrado=" + p.getState());
    // 2) MIDI con 2 repeticiones
    Player m = Manager.createPlayer(getClass().getResourceAsStream("/song.mid"), "audio/midi");
    m.addPlayerListener(this);
    m.setLoopCount(2);
    m.start();
    Thread.sleep(500);
    say("midi sonando: " + m.getState() + " dur=" + m.getDuration() + " t=" + (m.getMediaTime() > 0));
    m.stop();
    say("midi parado: " + m.getState());
    m.setMediaTime(0);
    m.start();
    int guard = 0;
    while (m.getState() == Player.STARTED && guard++ < 100) Thread.sleep(100);
    say("midi terminado: estado=" + m.getState() + " fines=" + endCount);
    m.close();
    // 3) tonos
    Manager.playTone(72, 300, 100);
    Thread.sleep(400);
    Player t = Manager.createPlayer(Manager.TONE_DEVICE_LOCATOR);
    ToneControl tc = (ToneControl) t.getControl("ToneControl");
    tc.setSequence(new byte[] { ToneControl.VERSION, 1, ToneControl.TEMPO, 30, ToneControl.RESOLUTION, 64, 60, 8, 64, 8, 67, 16 });
    t.realize(); t.prefetch(); t.start();
    Thread.sleep(800);
    say("tonos: estado=" + t.getState());
    t.close();
    // 4) formato no soportado (no debe fallar)
    Player u = Manager.createPlayer(new ByteArrayInputStream(new byte[] { 'I', 'D', '3', 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }), "audio/mpeg");
    u.start(); u.stop(); u.close();
    say("mp3 sin soporte: sin excepcion");
    String[] types = Manager.getSupportedContentTypes(null);
    say("tipos=" + types.length);
    // 5) muchos reproductores sin cerrar (el motor los libera y se reabren al pulsar start)
    Player[] many = new Player[70];
    for (int i = 0; i < many.length; i++) { many[i] = Manager.createPlayer(getClass().getResourceAsStream("/beep.wav"), "audio/x-wav"); many[i].prefetch(); }
    many[0].start(); Thread.sleep(100);
    say("reapertura tras desalojo: estado=" + many[0].getState());
    many[0].stop();
  }
}
