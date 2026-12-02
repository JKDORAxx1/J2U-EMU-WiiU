package javax.microedition.io.file;
import java.io.*;
import java.util.Enumeration;
public interface FileConnection extends javax.microedition.io.StreamConnection {
  boolean exists(); boolean isDirectory(); boolean canRead(); boolean canWrite();
  void create() throws IOException; void mkdir() throws IOException; void delete() throws IOException;
  long fileSize() throws IOException; long totalSize(); long availableSize();
  String getName(); String getPath(); String getURL();
  Enumeration list() throws IOException; Enumeration list(String filter, boolean hidden) throws IOException;
  void truncate(long byteOffset) throws IOException; void rename(String newName) throws IOException;
  void setFileConnection(String fileName) throws IOException;
  InputStream openInputStream() throws IOException; OutputStream openOutputStream() throws IOException;
  OutputStream openOutputStream(long byteOffset) throws IOException;
  DataInputStream openDataInputStream() throws IOException; DataOutputStream openDataOutputStream() throws IOException;
}
