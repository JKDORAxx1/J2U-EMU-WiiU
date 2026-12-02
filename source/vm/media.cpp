// Nativos de javax.microedition.media (puente con el motor de audio, source/audio.cpp).
#include <cstring>
#include "../audio.h"
#include "midp.h"

#define NAT(sig) vm.natives[sig] = [](VM &vm, Thread &t, Value *a, Value *r) -> void
#define UNUSED (void)vm; (void)t; (void)a; (void)r

static inline void retI(Value *r, int32_t v) { r->l = 0; r->i = v; }

void registerMediaNatives(VM &vm) {
    NAT("javax/microedition/media/Sound.open0([B)I") {
        UNUSED;
        Array *b = (Array *)a[0].ref;
        if (!b) { vm.throwNew(t, "java/lang/NullPointerException"); return; }
        retI(r, audioEngine().openData(adata(b), (size_t)b->length));
    };
    NAT("javax/microedition/media/Sound.openTone0([B)I") {
        UNUSED;
        Array *b = (Array *)a[0].ref;
        if (!b) { vm.throwNew(t, "java/lang/NullPointerException"); return; }
        retI(r, audioEngine().openTone(adata(b), (size_t)b->length));
    };
    NAT("javax/microedition/media/Sound.play0(II)Z") { UNUSED; retI(r, audioEngine().play(a[0].i, a[1].i) ? 1 : 0); };
    NAT("javax/microedition/media/Sound.stop0(I)V") { UNUSED; audioEngine().stop(a[0].i); };
    NAT("javax/microedition/media/Sound.close0(I)V") { UNUSED; audioEngine().close(a[0].i); };
    NAT("javax/microedition/media/Sound.volume0(II)V") { UNUSED; audioEngine().setVolume(a[0].i, a[1].i); };
    NAT("javax/microedition/media/Sound.state0(I)I") { UNUSED; retI(r, audioEngine().state(a[0].i)); };
    NAT("javax/microedition/media/Sound.time0(I)J") { UNUSED; r->l = audioEngine().timeUs(a[0].i); };
    NAT("javax/microedition/media/Sound.duration0(I)J") { UNUSED; r->l = audioEngine().durationUs(a[0].i); };
    NAT("javax/microedition/media/Sound.seek0(IJ)V") { UNUSED; audioEngine().seekUs(a[0].i, a[1].l); };
    NAT("javax/microedition/media/Sound.tone0(III)V") { UNUSED; audioEngine().playTone(a[0].i, a[1].i, a[2].i); };
}
