package test;
import javax.microedition.lcdui.*;
import javax.microedition.midlet.MIDlet;
import com.mascotcapsule.micro3d.v3.*;
public class McTest extends MIDlet {
  static class C extends Canvas {
    Figure fig; ActionTable act; Graphics3D g3 = new Graphics3D(); FigureLayout lay = new FigureLayout(); Effect3D eff = new Effect3D(); int frame; AffineTrans at = new AffineTrans();
    int mode;
    C() throws Exception {
      fig = new Figure("/cube.mbac"); act = new ActionTable("/anim.mtra");
      fig.setTexture(new Texture("/tex.bmp", true));
      lay.setAffineTrans(at); lay.setCenter(120, 160);
      lay.setPerspective(100, 8000, 400);
    }
    protected void paint(Graphics g) {
      g.setColor(0x203040); g.fillRect(0, 0, getWidth(), getHeight());
      at.rotationY(frame * 90); AffineTrans t2 = new AffineTrans(); t2.rotationX(512 + frame * 30); at.mul(t2);
      at.m23 = 5000;
      fig.setPosture(act, 0, (frame % 8) << 16);
      if (frame % 3 == 1) eff.setLight(new Light(new Vector3D(1000, -2000, -3000), 3000, 1000));
      else if (frame % 3 == 2) { eff.setLight(new Light(new Vector3D(1000, -2000, -3000), 3000, 1000)); eff.setShadingType(Effect3D.TOON_SHADING); eff.setToonParams(128, 255, 100); }
      else { eff.setLight(null); eff.setShadingType(0); }
      g3.bind(g); g3.drawFigure(fig, 0, 0, lay, eff); g3.flush(); g3.release(g);
    }
    void step() { frame++; repaint(); serviceRepaints(); }
  }
  protected void startApp() {
    try {
      final C c = new C(); Display.getDisplay(this).setCurrent(c);
      new Thread(new Runnable() { public void run() { try { for (;;) { Thread.sleep(30); c.step(); } } catch (Exception e) { e.printStackTrace(); } } }).start();
    } catch (Exception e) { e.printStackTrace(); }
  }
  protected void pauseApp() {} protected void destroyApp(boolean u) {}
}
