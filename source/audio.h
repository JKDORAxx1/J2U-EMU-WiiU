// Motor de audio de J2ME Wii U (independiente de SDL, se puede probar en el PC).
//  - WAV: PCM 8/16/24/32 bits, float, A-law, mu-law, IMA ADPCM y MS ADPCM.
//  - MIDI (SMF 0/1): sintetizador por software propio (sin soundfont), con percusión en el canal 10.
//  - Secuencias de ToneControl y Manager.playTone().
// render() lo llama el hilo de audio de SDL (que ya tiene el bloqueo del dispositivo tomado).
// El resto de métodos los llama la VM; se protegen con los ganchos de bloqueo (audioSetLockHooks).
#pragma once
#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <vector>

class AudioPlayer;

typedef void (*AudioLockFn)(void);
void audioSetLockHooks(AudioLockFn lock, AudioLockFn unlock);

class AudioEngine {
public:
    AudioEngine();
    ~AudioEngine();

    void setRate(int hz);
    int rate() const { return rate_; }

    // ---- API para la VM ----
    int openData(const uint8_t *data, size_t size);     // WAV o MIDI (autodetecta). 0 = formato no soportado
    int openTone(const uint8_t *seq, size_t size);      // secuencia de ToneControl. 0 = inválida
    bool play(int h, int loops);                        // loops: n veces, -1 = infinito. false = manejador inválido
    void stop(int h);
    void close(int h);
    void setVolume(int h, int level);                   // 0..100
    int state(int h);                                   // -1 inválido, 0 parado/terminado, 1 sonando
    int64_t timeUs(int h);
    int64_t durationUs(int h);                          // -1 = desconocida
    void seekUs(int h, int64_t us);
    void playTone(int note, int ms, int volume);        // Manager.playTone (sin manejador)
    void closeAll();
    void setMaster(int percent);                        // 0..100 (volumen del juego)
    void setPaused(bool p);

    // ---- hilo de audio ----
    void render(int16_t *out, int frames);              // estéreo intercalado

private:
    int rate_ = 48000;
    int master_ = 100;
    bool paused_ = false;
    int nextId_ = 1;
    uint64_t clock_ = 0;
    std::map<int, std::unique_ptr<AudioPlayer>> players_;
    std::vector<float> mixbuf_;

    int add(std::unique_ptr<AudioPlayer> p);
    void evict();
};

AudioEngine &audioEngine();

// Funciones de bajo nivel expuestas para las pruebas
struct WavData {
    int rate = 0, channels = 0;
    std::vector<int16_t> pcm;   // intercalado, 1 o 2 canales
};
bool decodeWav(const uint8_t *d, size_t n, WavData &out);
