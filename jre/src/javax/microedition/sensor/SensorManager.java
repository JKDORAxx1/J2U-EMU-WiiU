package javax.microedition.sensor;
// Este emulador no tiene sensores: los juegos que los usan (acelerómetro) no encuentran ninguno y siguen con los controles normales.
public class SensorManager {
  private SensorManager() {}
  public static SensorInfo[] findSensors(String quantity, String contextType) { return new SensorInfo[0]; }
  public static SensorInfo[] findSensors(String url) { return new SensorInfo[0]; }
  public static void addSensorListener(SensorListener listener, SensorInfo info) {}
  public static void addSensorListener(SensorListener listener, String quantity) {}
  public static void removeSensorListener(SensorListener listener) {}
}
