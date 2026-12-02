package javax.microedition.media;
// Puente con el motor de audio nativo (source/audio.cpp). Los manejadores son enteros; 0 = no valido.
final class Sound {
  static native int open0(byte[] data);               // WAV o MIDI. 0 = formato no soportado
  static native int openTone0(byte[] seq);            // secuencia de ToneControl
  static native boolean play0(int h, int loops);      // false = el manejador ya no existe
  static native void stop0(int h);
  static native void close0(int h);
  static native void volume0(int h, int level);       // 0..100
  static native int state0(int h);                    // -1 invalido, 0 parado/terminado, 1 sonando
  static native long time0(int h);                    // microsegundos
  static native long duration0(int h);                // microsegundos, -1 = desconocida
  static native void seek0(int h, long us);
  static native void tone0(int note, int ms, int volume);
}
