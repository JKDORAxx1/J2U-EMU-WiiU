package java.lang;
import java.io.InputStream;
import java.io.ByteArrayInputStream;
public final class Class {
  int handle;
  private Class() {}
  public native String getName();
  public static native Class forName(String n) throws ClassNotFoundException;
  public Object newInstance() throws InstantiationException, IllegalAccessException { initialize0(); return newInstance0(); }
  native void initialize0();
  native Object newInstance0();
  public native boolean isInterface();
  public native boolean isArray();
  public native boolean isInstance(Object o);
  public native boolean isAssignableFrom(Class c);
  native byte[] getResource0(String n);
  public InputStream getResourceAsStream(String name) {
    String n = name;
    if (n.length() == 0) return null;
    if (n.charAt(0) != '/') {
      String cn = getName();
      int i = cn.lastIndexOf('.');
      n = i >= 0 ? "/" + cn.substring(0, i).replace('.', '/') + "/" + n : "/" + n;
    }
    byte[] b = getResource0(n);
    return b == null ? null : new ByteArrayInputStream(b);
  }
  public String toString() { return (isInterface() ? "interface " : "class ") + getName(); }
}
