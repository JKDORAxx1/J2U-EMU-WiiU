package javax.microedition.sensor;
public interface ChannelInfo {
  public static final int TYPE_DOUBLE = 1, TYPE_INT = 2, TYPE_OBJECT = 4;
  String getName(); int getDataType(); int getScale(); float getAccuracy(); String getUnit();
  MeasurementRange[] getMeasurementRanges(); int getMeasurementRangeCount(); MeasurementRange getMeasurementRange(int i);
}
