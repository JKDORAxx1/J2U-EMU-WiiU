package javax.microedition.lcdui;
/** Cuadro de texto de MIDP. El emulador no tiene teclado de texto: guarda el texto y lo devuelve tal cual. */
public class TextBox extends Screen {
  private StringBuffer text = new StringBuffer(); private int max, constraints;
  public TextBox(String title, String s, int maxSize, int constraints) {
    this.title = title; this.max = maxSize < 1 ? 1 : maxSize; this.constraints = constraints;
    if (s != null) setString(s);
  }
  public String getString() { return text.toString(); }
  public void setString(String s) { text.setLength(0); if (s != null) text.append(s.length() > max ? s.substring(0, max) : s); }
  public void insert(String s, int pos) { if (s != null && text.length() + s.length() <= max) text.insert(pos, s); }
  public void delete(int off, int len) { text.delete(off, off + len); }
  public int size() { return text.length(); }
  public int getMaxSize() { return max; }
  public int setMaxSize(int m) { max = m < 1 ? 1 : m; return max; }
  public int getCaretPosition() { return text.length(); }
  public int getConstraints() { return constraints; }
  public void setConstraints(int c) { constraints = c; }
  public int getChars(char[] d) { String s = text.toString(); s.getChars(0, s.length(), d, 0); return s.length(); }
}
