import javax.microedition.midlet.*;
import javax.microedition.lcdui.*;
import javax.microedition.lcdui.game.*;
import javax.microedition.rms.*;

public class Game extends MIDlet {
    static class C extends GameCanvas implements Runnable {
        Image img; Sprite sp; TiledLayer tl; LayerManager lm; int x = 100, y = 150, frame; boolean run = true; int saved;
        C() {
            super(true);
            try { img = Image.createImage("/icon.png"); } catch (Exception e) { System.out.println("no icon " + e); }
            sp = new Sprite(img, 16, 16);
            tl = new TiledLayer(8, 2, img, 16, 16);
            for (int i = 0; i < 8; i++) tl.setCell(i, i % 2, 1 + (i % 2));
            lm = new LayerManager(); lm.append(sp); lm.append(tl);
            try {
                RecordStore rs = RecordStore.openRecordStore("score", true);
                if (rs.getNumRecords() == 0) { byte[] b = {1}; rs.addRecord(b, 0, 1); saved = 1; }
                else { byte[] b = rs.getRecord(1); saved = (b[0] & 0xff) + 1; b[0] = (byte) saved; rs.setRecord(1, b, 0, 1); }
                rs.closeRecordStore();
            } catch (Exception e) { System.out.println("rms " + e); }
            System.out.println("launch count = " + saved);
        }
        public void run() {
            Graphics g = getGraphics();
            while (run) {
                int k = getKeyStates();
                if ((k & LEFT_PRESSED) != 0) x -= 3;
                if ((k & RIGHT_PRESSED) != 0) x += 3;
                if ((k & UP_PRESSED) != 0) y -= 3;
                if ((k & DOWN_PRESSED) != 0) y += 3;
                g.setColor(0x182848); g.fillRect(0, 0, getWidth(), getHeight());
                lm.setViewWindow(0, 0, getWidth(), 40); 
                g.setColor(0xFFFFFF); g.drawString("J2ME Wii U  frame " + frame, 4, 4, Graphics.TOP | Graphics.LEFT);
                g.setColor(0xFF4040); g.fillRect(x, y, 20, 20);
                g.setColor(0x40FF40); g.drawRect(10, 60, 100, 40); g.drawLine(10, 60, 110, 100);
                g.setColor(0xFFFF00); g.fillArc(130, 60, 40, 40, 0, 360); g.setColor(0x00FFFF); g.fillArc(180, 60, 40, 40, 30, 120);
                g.setColor(0xFF80FF); g.fillTriangle(20, 120, 60, 120, 40, 90);
                g.setColor(0x8080FF); g.fillRoundRect(130, 110, 90, 30, 16, 16);
                g.setColor(0xFFFFFF); g.drawString("RMS launches: " + saved, 135, 118, Graphics.TOP | Graphics.LEFT);
                sp.setPosition(x - 24, y); sp.setFrame(frame / 10 % 2); 
                lm.paint(g, 0, 200);
                g.drawRegion(img, 0, 0, 16, 16, Sprite.TRANS_ROT90, 20, 270, Graphics.TOP | Graphics.LEFT);
                g.drawRegion(img, 0, 0, 16, 16, Sprite.TRANS_MIRROR, 50, 270, Graphics.TOP | Graphics.LEFT);
                flushGraphics(); frame++;
                try { Thread.sleep(10); } catch (Exception e) {}
            }
        }
    }
    C c;
    public void startApp() {
        c = new C();
        Display.getDisplay(this).setCurrent(c);
        new Thread(c).start();
        System.out.println("startApp ok, prop=" + getAppProperty("MIDlet-Vendor"));
    }
    public void pauseApp() {}
    public void destroyApp(boolean u) { c.run = false; }
}
