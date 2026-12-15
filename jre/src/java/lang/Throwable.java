package java.lang;
public class Throwable {
  String message; String where;   // where: pila Java al crearla (solo con J2ME_THROWTRACE=1, para depurar)
  private static native String trace0();
  public Throwable() { where = trace0(); }
  public Throwable(String m) { message = m; where = trace0(); }
  public String getMessage() { return message; }
  public String getLocalizedMessage() { return message; }
  public String toString() { String n = getClass().getName(); return message != null ? n + ": " + message : n; }
  public void printStackTrace() { System.err.println(toString()); if (where != null) System.err.println(where); }
}
