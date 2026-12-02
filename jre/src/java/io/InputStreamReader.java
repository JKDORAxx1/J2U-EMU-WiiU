package java.io;
public class InputStreamReader extends Reader {
  private InputStream in; private boolean utf8;
  public InputStreamReader(InputStream i) { in = i; }
  public InputStreamReader(InputStream i, String enc) throws UnsupportedEncodingException {
    in = i; String u = enc.toUpperCase(); StringBuffer sb = new StringBuffer();
    for (int k = 0; k < u.length(); k++) { char c = u.charAt(k); if (c != '-' && c != '_' && c != ' ') sb.append(c); }
    String e = sb.toString();
    if (e.equals("UTF8")) utf8 = true;
    else if (!(e.equals("ISO88591") || e.equals("LATIN1") || e.equals("USASCII") || e.equals("ASCII") || e.equals("CP1252") || e.equals("WINDOWS1252"))) throw new UnsupportedEncodingException(enc);
  }
  public int read() throws IOException {
    int c = in.read();
    if (c < 0 || !utf8 || c < 0x80) return c;
    if ((c & 0xE0) == 0xC0) return ((c & 0x1F) << 6) | (in.read() & 0x3F);
    int b = in.read(), d = in.read();
    return ((c & 0x0F) << 12) | ((b & 0x3F) << 6) | (d & 0x3F);
  }
  public void close() throws IOException { in.close(); }
}
