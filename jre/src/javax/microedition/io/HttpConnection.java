package javax.microedition.io;
public interface HttpConnection extends ContentConnection {
  String GET = "GET", HEAD = "HEAD", POST = "POST";
  int HTTP_OK = 200, HTTP_MOVED_PERM = 301, HTTP_MOVED_TEMP = 302, HTTP_NOT_FOUND = 404, HTTP_INTERNAL_ERROR = 500;
  String getURL(); String getProtocol(); String getHost(); String getFile(); String getRef(); String getQuery(); int getPort();
  String getRequestMethod(); void setRequestMethod(String m) throws java.io.IOException;
  String getRequestProperty(String k); void setRequestProperty(String k, String v) throws java.io.IOException;
  int getResponseCode() throws java.io.IOException; String getResponseMessage() throws java.io.IOException;
  long getExpiration() throws java.io.IOException; long getDate() throws java.io.IOException; long getLastModified() throws java.io.IOException;
  String getHeaderField(String name) throws java.io.IOException; String getHeaderField(int n) throws java.io.IOException;
  String getHeaderFieldKey(int n) throws java.io.IOException;
}
