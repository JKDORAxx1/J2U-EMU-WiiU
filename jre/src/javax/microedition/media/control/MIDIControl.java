package javax.microedition.media.control;
public interface MIDIControl extends javax.microedition.media.Control {
  public static final int NOTE_ON = 144, CONTROL_CHANGE = 176;
  boolean isBankQuerySupported(); int[] getProgram(int channel) throws javax.microedition.media.MediaException; int getChannelVolume(int channel);
  void setProgram(int channel, int bank, int program); void setChannelVolume(int channel, int volume);
  int[] getBankList(boolean custom) throws javax.microedition.media.MediaException; int[] getProgramList(int bank) throws javax.microedition.media.MediaException;
  String getProgramName(int bank, int prog) throws javax.microedition.media.MediaException; String getKeyName(int bank, int prog, int key) throws javax.microedition.media.MediaException;
  void shortMidiEvent(int type, int data1, int data2); int longMidiEvent(byte[] data, int offset, int length);
}
