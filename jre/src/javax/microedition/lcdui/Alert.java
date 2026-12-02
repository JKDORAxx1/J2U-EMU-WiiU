package javax.microedition.lcdui;
public class Alert extends Displayable {
  private String text; private int timeout = 2000;
  public Alert(String title) { this.title = title; }
  public Alert(String title, String text, Image img, AlertType type) { this.title = title; this.text = text; }
  public String getString() { return text; }
  public void setString(String s) { text = s; }
  public int getDefaultTimeout() { return 2000; }
  public void setTimeout(int t) { timeout = t; }
  public int getTimeout() { return timeout; }
}
