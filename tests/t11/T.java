import javax.microedition.m3g.*;
public class T {
    static void p(String n, Transform t) { float[] m = new float[16]; t.get(m); StringBuffer sb = new StringBuffer(n + ":"); for (int i = 0; i < 16; i++) sb.append(' ').append(((int) (m[i] * 1000 + (m[i] < 0 ? -0.5 : 0.5))) / 1000.0); System.out.println(sb); }
    public static void main(String[] a) {
        Transform t = new Transform(); t.postRotate(180f, 0f, 1f, 0f); p("rotY180", t);
        t.setIdentity(); t.postRotate(90f, 0f, 0f, 1f); p("rotZ90", t);
        t.setIdentity(); t.postRotate(90f, 0f, 0f, -1f); p("rotZ-90", t);
        t.setIdentity(); t.postRotate(-90f, 1f, 0f, 0f); p("rotX-90", t);
        t.setIdentity(); t.postRotate(90f, 1f, 1f, 0f); p("rot(1,1,0)90", t);
        t.setIdentity(); t.postTranslate(1f, 2f, 3f); t.postRotate(90f, 0f, 1f, 0f); p("T*R", t);
        Transform u = new Transform(); u.postScale(2f, -1f, 3f); u.postTranslate(1f, 0f, 0f); p("S then T", u);
        float[] v = { 1, 2, 3, 1 }; u.transform(v); System.out.println(v[0] + " " + v[1] + " " + v[2] + " " + v[3]);
        Transform w = new Transform(); w.postRotate(30f, 0f, 1f, 0f); Transform z = new Transform(); z.postTranslate(5f, 0f, 0f); z.postMultiply(w); p("T*R30", z);
        z.invert(); p("inv", z);
    }
}
