// Salida de audio por AX: ver axout.h. Solo se compila para Wii U; en PC son funciones vacías.
#include "axout.h"

#ifdef __WIIU__
#include <coreinit/cache.h>
#include <malloc.h>
#include <sndcore2/core.h>
#include <sndcore2/device.h>
#include <sndcore2/voice.h>
#include <atomic>
#include <cstring>
#include <vector>
#include "config.h"   // bootLog
#include "sync.h"

namespace {
const int kRing = 4096;                  // fotogramas por voz (~85 ms a 48 kHz)
AXVoice *gVoice[2] = {nullptr, nullptr}; // 0 = izquierda, 1 = derecha
int16_t *gBuf[2] = {nullptr, nullptr};
Thr gThread;
std::atomic<bool> gStop{false};
std::atomic<bool> gRunning{false};
AxRenderFn gRender = nullptr;
int gWrite = 0;                          // por dónde se va escribiendo en el anillo

void setMix(AXVoice *v, AXDeviceType dev, bool on, int channel) {
    AXVoiceDeviceMixData mix[6];
    memset(mix, 0, sizeof mix);
    if (on) mix[channel].bus[0].volume = 0x8000;
    AXSetVoiceDeviceMix(v, dev, 0, mix);
}

void fill(int frames) {
    static int16_t tmp[2 * 1024];
    while (frames > 0) {
        const int n = frames > 1024 ? 1024 : frames;
        gRender(tmp, n);
        for (int i = 0; i < n; ++i) {
            const int p = (gWrite + i) % kRing;
            gBuf[0][p] = tmp[2 * i];
            gBuf[1][p] = tmp[2 * i + 1];
        }
        gWrite = (gWrite + n) % kRing;
        frames -= n;
    }
    DCFlushRange(gBuf[0], kRing * sizeof(int16_t));
    DCFlushRange(gBuf[1], kRing * sizeof(int16_t));
}

int audioThread(void *) {
    while (!gStop.load()) {
        AXVoiceOffsets off;
        AXGetVoiceOffsets(gVoice[0], &off);
        const int cur = (int)off.currentOffset % kRing;
        const int lead = (gWrite - cur + kRing) % kRing;          // fotogramas ya escritos por delante de lo que suena
        const int want = kRing * 3 / 4;
        if (lead < want - 256) fill(want - lead);
        sleepMs(6);
    }
    return 0;
}
}  // namespace

bool axOutRunning() { return gRunning.load(); }

bool axOutStart(AxDevice dev, int rate, AxRenderFn render) {
    if (gRunning.load() || !render) return false;
    if (rate != 48000) { bootLog("axout: solo 48000 Hz"); return false; }
    for (int i = 0; i < 2; ++i) {
        gBuf[i] = (int16_t *)memalign(0x40, kRing * sizeof(int16_t));
        if (!gBuf[i]) { bootLog("axout: sin memoria"); axOutStop(); return false; }
        memset(gBuf[i], 0, kRing * sizeof(int16_t));
        DCFlushRange(gBuf[i], kRing * sizeof(int16_t));
    }
    for (int i = 0; i < 2; ++i) {
        gVoice[i] = AXAcquireVoice(25, nullptr, nullptr);
        if (!gVoice[i]) { bootLog("axout: AXAcquireVoice fallo"); axOutStop(); return false; }
    }
    gRender = render;
    gWrite = 0;
    const AXDeviceType on = dev == AXOUT_TV ? AX_DEVICE_TYPE_TV : AX_DEVICE_TYPE_DRC;
    const AXDeviceType off = dev == AXOUT_TV ? AX_DEVICE_TYPE_DRC : AX_DEVICE_TYPE_TV;
    fill(kRing / 2);                                             // medio anillo ya listo antes de empezar
    for (int i = 0; i < 2; ++i) {
        AXVoice *v = gVoice[i];
        AXVoiceBegin(v);
        AXSetVoiceType(v, 0);
        AXVoiceVeData ve;
        ve.volume = 0x8000; ve.delta = 0;
        AXSetVoiceVe(v, &ve);
        setMix(v, on, true, i);          // voz izquierda -> canal 0, voz derecha -> canal 1, solo en el dispositivo elegido
        setMix(v, off, false, 0);        // el otro dispositivo queda en silencio
        AXVoiceOffsets offs;
        memset(&offs, 0, sizeof offs);
        offs.dataType = AX_VOICE_FORMAT_LPCM16;
        offs.loopingEnabled = AX_VOICE_LOOP_ENABLED;
        offs.loopOffset = 0;
        offs.endOffset = kRing - 1;
        offs.currentOffset = 0;
        offs.data = gBuf[i];
        AXSetVoiceOffsets(v, &offs);
        AXVoiceSrc src;
        memset(&src, 0, sizeof src);
        src.ratio = 0x00010000;
        AXSetVoiceSrcType(v, AX_VOICE_SRC_TYPE_NONE);
        AXSetVoiceSrc(v, &src);
        AXSetVoiceState(v, AX_VOICE_STATE_PLAYING);
        AXVoiceEnd(v);
    }
    gStop = false;
    gRunning = true;
    if (!gThread.start(audioThread, nullptr, 64u << 10, "J2ME-AX")) { bootLog("axout: no se pudo crear el hilo"); axOutStop(); return false; }
    bootLog(dev == AXOUT_TV ? "axout: sonido solo por la TV" : "axout: sonido solo por el GamePad");
    return true;
}

void axOutStop() {
    gStop = true;
    if (gThread.joinable()) gThread.join();
    for (int i = 0; i < 2; ++i) {
        if (gVoice[i]) {
            AXVoiceBegin(gVoice[i]);
            AXSetVoiceState(gVoice[i], AX_VOICE_STATE_STOPPED);
            AXVoiceEnd(gVoice[i]);
            AXFreeVoice(gVoice[i]);
            gVoice[i] = nullptr;
        }
        if (gBuf[i]) { free(gBuf[i]); gBuf[i] = nullptr; }
    }
    gRunning = false;
}

#else  // fuera de la Wii U
bool axOutStart(AxDevice, int, AxRenderFn) { return false; }
void axOutStop() {}
bool axOutRunning() { return false; }
#endif
