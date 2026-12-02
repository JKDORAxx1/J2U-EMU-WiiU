package javax.microedition.lcdui;
import java.util.Vector;
public abstract class Displayable {
  Vector commands = new Vector();
  CommandListener listener;
  String title;
  public int getWidth() { return Display.width0(); }
  public int getHeight() { return Display.height0(); }
  public void setTitle(String t) { title = t; }
  public String getTitle() { return title; }
  public void addCommand(Command c) {
    if (c == null || commands.contains(c)) return;
    int i = 0;
    while (i < commands.size() && ((Command) commands.elementAt(i)).getPriority() <= c.getPriority()) i++;
    commands.insertElementAt(c, i);
  }
  public void removeCommand(Command c) { commands.removeElement(c); }
  public void setCommandListener(CommandListener l) { listener = l; }
  public boolean isShown() { return Display.getCurrent0() == this; }
  protected void sizeChanged(int w, int h) {}
  void showNotify0() {}
  void hideNotify0() {}
}
