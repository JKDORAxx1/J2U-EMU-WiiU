package javax.microedition.sensor;
public class MeasurementRange {
  private double a, b, r;
  public MeasurementRange(double smallest, double largest, double resolution) { a = smallest; b = largest; r = resolution; }
  public double getSmallestValue() { return a; }
  public double getLargestValue() { return b; }
  public double getResolution() { return r; }
}
