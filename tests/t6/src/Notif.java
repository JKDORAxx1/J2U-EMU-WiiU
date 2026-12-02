import javax.microedition.midlet.*;
import javax.microedition.lcdui.*;

// Imita lo que hacen muchos juegos reales: al recibir showNotify() vuelven a cargar sus texturas
// (aquí: se cuenta y se pinta la pantalla de "recargando"). El test comprueba que abrir y cerrar el menú
// en juego NO provoque hideNotify/showNotify.
public class Notif extends MIDlet {
    static class C extends Canvas implements Runnable {
        int hides, shows, reloads, frame; boolean run = true;
        protected void paint(Graphics g) {
            g.setColor(0x182848); g.fillRect(0, 0, getWidth(), getHeight());
            g.setColor(0xFFFFFF); g.drawString("frame " + frame + " reloads " + reloads, 4, 4, Graphics.TOP | Graphics.LEFT);
        }
        protected void hideNotify() { hides++; System.out.println("EVT hideNotify #" + hides + " frame=" + frame); }
        protected void showNotify() { shows++; reloads++; System.out.println("EVT showNotify #" + shows + " frame=" + frame + " (el juego recarga texturas)"); }
        public void run() {
            while (run) { frame++; repaint(); serviceRepaints(); try { Thread.sleep(10); } catch (Exception e) {} }
        }
    }
    C c;
    public void startApp() { c = new C(); Display.getDisplay(this).setCurrent(c); new Thread(c).start(); }
    public void pauseApp() {}
    public void destroyApp(boolean u) { c.run = false; }
}
