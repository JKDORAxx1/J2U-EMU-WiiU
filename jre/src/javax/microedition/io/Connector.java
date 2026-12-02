package javax.microedition.io;
import java.io.*;
// Sin red en este emulador: open() siempre lanza ConnectionNotFoundException (IOException),
// que los juegos ya capturan; así no mueren con NoClassDefFoundError.
public class Connector {
  public static final int READ = 1, WRITE = 2, READ_WRITE = 3;
  private Connector() {}
  public static Connection open(String name) throws IOException { return open(name, READ_WRITE, false); }
  public static Connection open(String name, int mode) throws IOException { return open(name, mode, false); }
  public static Connection open(String name, int mode, boolean timeouts) throws IOException {
    if (name == null) throw new IllegalArgumentException("name = null");
    throw new ConnectionNotFoundException("Sin red: " + name);
  }
  public static DataInputStream openDataInputStream(String name) throws IOException { throw new ConnectionNotFoundException("Sin red: " + name); }
  public static DataOutputStream openDataOutputStream(String name) throws IOException { throw new ConnectionNotFoundException("Sin red: " + name); }
  public static InputStream openInputStream(String name) throws IOException { throw new ConnectionNotFoundException("Sin red: " + name); }
  public static OutputStream openOutputStream(String name) throws IOException { throw new ConnectionNotFoundException("Sin red: " + name); }
}
