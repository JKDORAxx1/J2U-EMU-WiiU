package javax.microedition.rms;
import java.io.*;
import java.util.Vector;
public class RecordStore {
  public static final int AUTHMODE_PRIVATE = 0, AUTHMODE_ANY = 1;
  private String name; private Vector ids = new Vector(); private Vector data = new Vector();
  private int nextId = 1, version; private boolean open = true; private int openCount = 1;
  private static Vector stores = new Vector();
  private RecordStore(String n) { name = n; }
  private static native byte[] read0(String name);
  private static native boolean write0(String name, byte[] data);
  private static native boolean delete0(String name);
  private static native String[] list0();
  public static synchronized RecordStore openRecordStore(String name, boolean create) throws RecordStoreException {
    if (name == null || name.length() == 0 || name.length() > 32) throw new IllegalArgumentException("bad record store name");
    for (int i = 0; i < stores.size(); i++) { RecordStore s = (RecordStore) stores.elementAt(i); if (s.name.equals(name)) { s.openCount++; return s; } }
    byte[] raw = read0(name);
    RecordStore s = new RecordStore(name);
    if (raw == null) {
      if (!create) throw new RecordStoreNotFoundException(name);
      s.save();
    } else {
      try {
        DataInputStream in = new DataInputStream(new ByteArrayInputStream(raw));
        s.nextId = in.readInt(); s.version = in.readInt(); int n = in.readInt();
        for (int i = 0; i < n; i++) { int id = in.readInt(); int len = in.readInt(); byte[] b = new byte[len]; in.readFully(b); s.ids.addElement(new Integer(id)); s.data.addElement(b); }
      } catch (IOException e) { throw new RecordStoreException("corrupt store " + name); }
    }
    stores.addElement(s);
    return s;
  }
  public static RecordStore openRecordStore(String n, boolean c, int auth, boolean w) throws RecordStoreException { return openRecordStore(n, c); }
  private void save() throws RecordStoreException {
    try {
      ByteArrayOutputStream bo = new ByteArrayOutputStream(); DataOutputStream out = new DataOutputStream(bo);
      out.writeInt(nextId); out.writeInt(version); out.writeInt(ids.size());
      for (int i = 0; i < ids.size(); i++) { byte[] b = (byte[]) data.elementAt(i); out.writeInt(((Integer) ids.elementAt(i)).intValue()); out.writeInt(b.length); out.write(b, 0, b.length); }
      if (!write0(name, bo.toByteArray())) throw new RecordStoreFullException("cannot write " + name);
    } catch (IOException e) { throw new RecordStoreException(e.toString()); }
  }
  private void check() throws RecordStoreNotOpenException { if (!open) throw new RecordStoreNotOpenException(name); }
  private int indexOf(int id) throws InvalidRecordIDException { for (int i = 0; i < ids.size(); i++) if (((Integer) ids.elementAt(i)).intValue() == id) return i; throw new InvalidRecordIDException("" + id); }
  public synchronized void closeRecordStore() throws RecordStoreException {
    check();
    if (--openCount <= 0) { open = false; stores.removeElement(this); }
  }
  public static synchronized void deleteRecordStore(String name) throws RecordStoreException {
    for (int i = 0; i < stores.size(); i++) if (((RecordStore) stores.elementAt(i)).name.equals(name)) throw new RecordStoreException("store is open");
    if (read0(name) == null) throw new RecordStoreNotFoundException(name);
    delete0(name);
  }
  public static String[] listRecordStores() { String[] l = list0(); return l == null || l.length == 0 ? null : l; }
  public synchronized int addRecord(byte[] d, int off, int len) throws RecordStoreException {
    check();
    byte[] b = new byte[len]; if (d != null) System.arraycopy(d, off, b, 0, len);
    int id = nextId++; ids.addElement(new Integer(id)); data.addElement(b); version++; save(); return id;
  }
  public synchronized void deleteRecord(int id) throws RecordStoreException { check(); int i = indexOf(id); ids.removeElementAt(i); data.removeElementAt(i); version++; save(); }
  public synchronized byte[] getRecord(int id) throws RecordStoreException { check(); byte[] b = (byte[]) data.elementAt(indexOf(id)); byte[] r = new byte[b.length]; System.arraycopy(b, 0, r, 0, b.length); return r; }
  public synchronized int getRecord(int id, byte[] buf, int off) throws RecordStoreException { byte[] b = getRecord(id); if (buf.length - off < b.length) throw new ArrayIndexOutOfBoundsException(); System.arraycopy(b, 0, buf, off, b.length); return b.length; }
  public synchronized int getRecordSize(int id) throws RecordStoreException { check(); return ((byte[]) data.elementAt(indexOf(id))).length; }
  public synchronized void setRecord(int id, byte[] d, int off, int len) throws RecordStoreException {
    check(); int i = indexOf(id); byte[] b = new byte[len]; if (d != null) System.arraycopy(d, off, b, 0, len); data.setElementAt(b, i); version++; save();
  }
  public synchronized int getNumRecords() throws RecordStoreNotOpenException { check(); return ids.size(); }
  public synchronized int getNextRecordID() throws RecordStoreException { check(); return nextId; }
  public synchronized int getSize() throws RecordStoreNotOpenException { check(); int n = 12; for (int i = 0; i < data.size(); i++) n += 8 + ((byte[]) data.elementAt(i)).length; return n; }
  public int getSizeAvailable() throws RecordStoreNotOpenException { check(); return 4 * 1024 * 1024; }
  public String getName() throws RecordStoreNotOpenException { check(); return name; }
  public long getLastModified() throws RecordStoreNotOpenException { check(); return System.currentTimeMillis(); }
  public int getVersion() throws RecordStoreNotOpenException { check(); return version; }
  public void addRecordListener(RecordListener l) {}
  public void removeRecordListener(RecordListener l) {}
  public synchronized RecordEnumeration enumerateRecords(RecordFilter f, RecordComparator c, boolean keep) throws RecordStoreNotOpenException {
    check();
    final Vector rids = new Vector(), rdat = new Vector();
    for (int i = 0; i < ids.size(); i++) {
      byte[] b = (byte[]) data.elementAt(i);
      if (f != null && !f.matches(b)) continue;
      int pos = rids.size();
      if (c != null) { pos = 0; while (pos < rids.size() && c.compare((byte[]) rdat.elementAt(pos), b) <= 0) pos++; }
      rids.insertElementAt(ids.elementAt(i), pos); rdat.insertElementAt(b, pos);
    }
    final RecordStore self = this;
    return new RecordEnumeration() {
      int cur = 0;
      public int numRecords() { return rids.size(); }
      public byte[] nextRecord() throws RecordStoreException { if (cur >= rids.size()) throw new InvalidRecordIDException(); return self.getRecord(((Integer) rids.elementAt(cur++)).intValue()); }
      public int nextRecordId() throws InvalidRecordIDException { if (cur >= rids.size()) throw new InvalidRecordIDException(); return ((Integer) rids.elementAt(cur++)).intValue(); }
      public byte[] previousRecord() throws RecordStoreException { if (cur <= 0) throw new InvalidRecordIDException(); return self.getRecord(((Integer) rids.elementAt(--cur)).intValue()); }
      public int previousRecordId() throws InvalidRecordIDException { if (cur <= 0) throw new InvalidRecordIDException(); return ((Integer) rids.elementAt(--cur)).intValue(); }
      public boolean hasNextElement() { return cur < rids.size(); }
      public boolean hasPreviousElement() { return cur > 0; }
      public void reset() { cur = 0; }
      public void rebuild() {}
      public void keepUpdated(boolean k) {}
      public boolean isKeptUpdated() { return false; }
      public void destroy() {}
    };
  }
}
