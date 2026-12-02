package javax.microedition.io.file;
import java.util.Enumeration;
import java.util.Vector;
/** El emulador no expone un sistema de archivos (JSR-75): no hay raíces, así que el juego usa RMS para guardar. */
public class FileSystemRegistry {
  public static Enumeration listRoots() { return new Vector().elements(); }
  public static boolean addFileSystemListener(Object l) { return false; }
  public static boolean removeFileSystemListener(Object l) { return false; }
}
