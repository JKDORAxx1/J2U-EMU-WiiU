package com.nokia.mid.ui;
/** Control de luces y vibración de Nokia. En el emulador no hay hardware que controlar: todas las llamadas se aceptan y no hacen nada. */
public class DeviceControl {
  private DeviceControl() {}
  public static void setLights(int num, int level) {}
  public static void flashLights(long duration) {}
  public static void startVibra(int freq, long duration) {}
  public static void stopVibra() {}
}
