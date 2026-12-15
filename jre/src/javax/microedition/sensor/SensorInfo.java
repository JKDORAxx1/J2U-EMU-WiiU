package javax.microedition.sensor;
public interface SensorInfo {
  public static final int CONN_EMBEDDED = 1, CONN_REMOTE = 2, CONN_SHORT_RANGE_WIRELESS = 4, CONN_WIRE = 8;
  public static final String CONTEXT_TYPE_AMBIENT = "ambient", CONTEXT_TYPE_DEVICE = "device", CONTEXT_TYPE_USER = "user", CONTEXT_TYPE_VEHICLE = "vehicle";
  String getDescription(); String getModel(); String getQuantity(); String getContextType(); int getConnectionType();
  int getMaxBufferSize(); boolean isAvailabilityPushSupported(); boolean isConditionPushSupported(); String getUrl();
  ChannelInfo[] getChannelInfos(); int getErrorCodes(); String[] getPropertyNames(); Object getProperty(String name);
}
