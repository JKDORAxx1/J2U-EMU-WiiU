package javax.microedition.sensor;
import java.io.IOException;
public interface SensorConnection extends javax.microedition.io.Connection {
  public static final int STATE_CLOSED = 4, STATE_LISTENING = 2, STATE_OPENED = 1;
  SensorInfo getSensorInfo(); int getState();
  void setDataListener(DataListener listener, int bufferSize); void removeDataListener();
  Data[] getData(int bufferSize) throws IOException;
  Data[] getData(int bufferSize, long bufferingPeriod, boolean isTimestampIncluded, boolean isUncertaintyIncluded, boolean isValidityIncluded) throws IOException;
  int[] getErrorCodes(); String getErrorText(int errorCode);
}
