// Bucle del intérprete. Sin recursión C++: cada hilo tiene su propia pila de marcos.
#include "vm.h"
#include <climits>
#include <cmath>
#include <cstring>
#include <unordered_map>
bool g_profOn = false;
std::unordered_map<std::string, long> g_prof;
#ifdef J2ME_PROFILE
static unsigned g_sampleCtr = 0;
#endif

#define U2(o) ((uint16_t)((code[o] << 8) | code[(o) + 1]))
#define S2(o) ((int16_t)U2(o))
#define S4(o) ((int32_t)(((uint32_t)code[o] << 24) | ((uint32_t)code[(o) + 1] << 16) | ((uint32_t)code[(o) + 2] << 8) | code[(o) + 3]))

static int32_t d2i(double d) { if (d != d) return 0; if (d >= 2147483647.0) return INT_MAX; if (d <= -2147483648.0) return INT_MIN; return (int32_t)d; }
static int64_t d2l(double d) { if (d != d) return 0; if (d >= 9.223372036854775807e18) return INT64_MAX; if (d <= -9.223372036854775808e18) return INT64_MIN; return (int64_t)d; }

static Object *makeMulti(VM &vm, Class *arrCls, const int *counts, int n) {
    Array *a = vm.newArray(arrCls, counts[0]);
    if (!a || n <= 1) return a;
    Object **d = (Object **)adata(a);
    for (int i = 0; i < counts[0]; ++i) { d[i] = makeMulti(vm, arrCls->elemClass, counts + 1, n - 1); if (!d[i]) return nullptr; }
    return a;
}

void VM::run(Thread *t, int budget) {
    if (t->frames.empty()) { terminateThread(t); return; }
    Frame *f; const uint8_t *code; Value *locals, *stk; int sp; uint32_t pc, ipc = 0; Class *cls;
    Value r0; int nret = 0;
    Value tmp;

#define LOAD() do { f = &t->frames.back(); code = f->m->code.data(); locals = f->locals; stk = f->stk; sp = f->sp; pc = f->pc; cls = f->m->owner; } while (0)
#define SAVE() do { f->sp = sp; f->pc = pc; } while (0)
#define THROW(c, m) do { throwNew(*t, c, m); goto do_throw; } while (0)
#define NPE() THROW("java/lang/NullPointerException", "")
#define NEED_INIT(c) if ((c)->state != INIT_DONE) { f->sp = sp; f->pc = ipc; \
        if (!ensureInit(t, (c))) { if (t->exc) goto do_throw; if (t->state != T_RUNNABLE) return; LOAD(); continue; } }
#define PUSH2(v) do { stk[sp] = (v); stk[sp + 1].l = 0; sp += 2; } while (0)
#define ARR_LOAD(T, field, extra) { int idx = stk[sp - 1].i; Array *a = (Array *)stk[sp - 2].ref; if (!a) NPE(); \
        if ((uint32_t)idx >= (uint32_t)a->length) THROW("java/lang/ArrayIndexOutOfBoundsException", std::to_string(idx)); \
        sp -= 2; T v_ = ((T *)adata(a))[idx]; extra; }
#define BCHK() do { if (--budget <= 0) { SAVE(); return; } } while (0)
#define IF1(cond) { int32_t v = stk[--sp].i; if (cond) { pc = ipc + S2(ipc + 1); BCHK(); } else pc = ipc + 3; }
#define IF2(cond) { int32_t b = stk[sp - 1].i, a = stk[sp - 2].i; sp -= 2; if (cond) { pc = ipc + S2(ipc + 1); BCHK(); } else pc = ipc + 3; }

    LOAD();
    if (t->exc) { ipc = pc ? pc - 1 : 0; goto do_throw; }

    for (;;) {
#ifdef J2ME_PROFILE
        if ((++g_sampleCtr & 0x1FFF) == 0) g_prof["[bytecode] " + f->m->owner->name + "." + f->m->name + f->m->desc]++;
#endif
        ipc = pc;
        switch (code[pc++]) {
        case 0x00: break;
        case 0x01: stk[sp].l = 0; stk[sp++].ref = nullptr; break;
        case 0x02: case 0x03: case 0x04: case 0x05: case 0x06: case 0x07: case 0x08:
            stk[sp].l = 0; stk[sp++].i = (int)code[ipc] - 3; break;
        case 0x09: case 0x0a: tmp.l = code[ipc] - 9; PUSH2(tmp); break;
        case 0x0b: case 0x0c: case 0x0d: stk[sp].l = 0; stk[sp++].f = (float)(code[ipc] - 0x0b); break;
        case 0x0e: case 0x0f: tmp.d = (double)(code[ipc] - 0x0e); PUSH2(tmp); break;
        case 0x10: stk[sp].l = 0; stk[sp++].i = (int8_t)code[pc++]; break;
        case 0x11: stk[sp].l = 0; stk[sp++].i = S2(pc); pc += 2; break;
        case 0x12: case 0x13: {
            int idx = code[ipc] == 0x12 ? code[pc++] : (pc += 2, U2(pc - 2));
            const CpEntry &e = cls->cf->cp[idx];
            stk[sp].l = 0;
            switch (e.tag) {
                case CP_INT: stk[sp++].i = e.i; break;
                case CP_FLOAT: stk[sp++].f = e.f; break;
                case CP_STRING:
                    if (!cls->cpCache[idx]) cls->cpCache[idx] = intern(mutf8ToU16(cls->cf->cp[e.a].utf));
                    stk[sp++].ref = (Object *)cls->cpCache[idx];
                    break;
                case CP_CLASS: { Class *c = resolveClassCp(cls, idx); if (!c) THROW("java/lang/NoClassDefFoundError", cls->cf->cp[e.a].utf); stk[sp++].ref = classMirror(c); break; }
                default: THROW("java/lang/VerifyError", "ldc");
            }
            break; }
        case 0x14: { const CpEntry &e = cls->cf->cp[U2(pc)]; pc += 2; if (e.tag == CP_LONG) tmp.l = e.l; else tmp.d = e.d; PUSH2(tmp); break; }
        // ---- cargas de locales ----
        case 0x15: case 0x17: case 0x19: stk[sp++] = locals[code[pc++]]; break;
        case 0x16: case 0x18: stk[sp] = locals[code[pc++]]; stk[sp + 1].l = 0; sp += 2; break;
        case 0x1a: case 0x1b: case 0x1c: case 0x1d: stk[sp++] = locals[code[ipc] - 0x1a]; break;
        case 0x1e: case 0x1f: case 0x20: case 0x21: stk[sp] = locals[code[ipc] - 0x1e]; stk[sp + 1].l = 0; sp += 2; break;
        case 0x22: case 0x23: case 0x24: case 0x25: stk[sp++] = locals[code[ipc] - 0x22]; break;
        case 0x26: case 0x27: case 0x28: case 0x29: stk[sp] = locals[code[ipc] - 0x26]; stk[sp + 1].l = 0; sp += 2; break;
        case 0x2a: case 0x2b: case 0x2c: case 0x2d: stk[sp++] = locals[code[ipc] - 0x2a]; break;
        // ---- cargas de matrices ----
        case 0x2e: ARR_LOAD(int32_t, i, stk[sp].l = 0; stk[sp++].i = v_) break;
        case 0x2f: ARR_LOAD(int64_t, l, tmp.l = v_; PUSH2(tmp)) break;
        case 0x30: ARR_LOAD(float, f, stk[sp].l = 0; stk[sp++].f = v_) break;
        case 0x31: ARR_LOAD(double, d, tmp.d = v_; PUSH2(tmp)) break;
        case 0x32: ARR_LOAD(Object *, ref, stk[sp].l = 0; stk[sp++].ref = v_) break;
        case 0x33: ARR_LOAD(int8_t, i, stk[sp].l = 0; stk[sp++].i = v_) break;
        case 0x34: ARR_LOAD(uint16_t, i, stk[sp].l = 0; stk[sp++].i = v_) break;
        case 0x35: ARR_LOAD(int16_t, i, stk[sp].l = 0; stk[sp++].i = v_) break;
        // ---- almacenes en locales ----
        case 0x36: case 0x38: case 0x3a: locals[code[pc++]] = stk[--sp]; break;
        case 0x37: case 0x39: sp -= 2; locals[code[pc++]] = stk[sp]; break;
        case 0x3b: case 0x3c: case 0x3d: case 0x3e: locals[code[ipc] - 0x3b] = stk[--sp]; break;
        case 0x3f: case 0x40: case 0x41: case 0x42: sp -= 2; locals[code[ipc] - 0x3f] = stk[sp]; break;
        case 0x43: case 0x44: case 0x45: case 0x46: locals[code[ipc] - 0x43] = stk[--sp]; break;
        case 0x47: case 0x48: case 0x49: case 0x4a: sp -= 2; locals[code[ipc] - 0x47] = stk[sp]; break;
        case 0x4b: case 0x4c: case 0x4d: case 0x4e: locals[code[ipc] - 0x4b] = stk[--sp]; break;
        // ---- almacenes en matrices ----
        case 0x4f: case 0x51: case 0x54: case 0x55: case 0x56: {      // iastore fastore bastore castore sastore
            int op = code[ipc]; int32_t val = stk[sp - 1].i; int idx = stk[sp - 2].i; Array *a = (Array *)stk[sp - 3].ref; sp -= 3;
            if (!a) NPE();
            if ((uint32_t)idx >= (uint32_t)a->length) THROW("java/lang/ArrayIndexOutOfBoundsException", std::to_string(idx));
            if (op == 0x4f || op == 0x51) ((int32_t *)adata(a))[idx] = val;
            else if (op == 0x54) ((int8_t *)adata(a))[idx] = (int8_t)val;
            else ((int16_t *)adata(a))[idx] = (int16_t)val;
            break; }
        case 0x50: case 0x52: {                                        // lastore dastore: [array][idx][valor(2)]
            int64_t val = stk[sp - 2].l; int idx = stk[sp - 3].i; Array *a = (Array *)stk[sp - 4].ref; sp -= 4;
            if (!a) NPE();
            if ((uint32_t)idx >= (uint32_t)a->length) THROW("java/lang/ArrayIndexOutOfBoundsException", std::to_string(idx));
            ((int64_t *)adata(a))[idx] = val;
            break; }
        case 0x53: {                                                   // aastore
            Object *val = stk[sp - 1].ref; int idx = stk[sp - 2].i; Array *a = (Array *)stk[sp - 3].ref; sp -= 3;
            if (!a) NPE();
            if ((uint32_t)idx >= (uint32_t)a->length) THROW("java/lang/ArrayIndexOutOfBoundsException", std::to_string(idx));
            if (val && a->cls->elemClass && val->cls != a->cls->elemClass && !isAssignable(val->cls, a->cls->elemClass))
                THROW("java/lang/ArrayStoreException", val->cls->name);
            ((Object **)adata(a))[idx] = val;
            break; }
        // ---- pila ----
        case 0x57: sp--; break;
        case 0x58: sp -= 2; break;
        case 0x59: stk[sp] = stk[sp - 1]; sp++; break;
        case 0x5a: { Value v1 = stk[sp - 1], v2 = stk[sp - 2]; stk[sp - 2] = v1; stk[sp - 1] = v2; stk[sp++] = v1; break; }
        case 0x5b: { Value v1 = stk[sp - 1], v2 = stk[sp - 2], v3 = stk[sp - 3]; stk[sp - 3] = v1; stk[sp - 2] = v3; stk[sp - 1] = v2; stk[sp++] = v1; break; }
        case 0x5c: stk[sp] = stk[sp - 2]; stk[sp + 1] = stk[sp - 1]; sp += 2; break;
        case 0x5d: { Value v1 = stk[sp - 1], v2 = stk[sp - 2], v3 = stk[sp - 3]; stk[sp - 3] = v2; stk[sp - 2] = v1; stk[sp - 1] = v3; stk[sp] = v2; stk[sp + 1] = v1; sp += 2; break; }
        case 0x5e: { Value v1 = stk[sp - 1], v2 = stk[sp - 2], v3 = stk[sp - 3], v4 = stk[sp - 4];
            stk[sp - 4] = v2; stk[sp - 3] = v1; stk[sp - 2] = v4; stk[sp - 1] = v3; stk[sp] = v2; stk[sp + 1] = v1; sp += 2; break; }
        case 0x5f: { Value v1 = stk[sp - 1]; stk[sp - 1] = stk[sp - 2]; stk[sp - 2] = v1; break; }
        // ---- aritmética int ----
        case 0x60: stk[sp - 2].i = (int32_t)((uint32_t)stk[sp - 2].i + (uint32_t)stk[sp - 1].i); sp--; break;
        case 0x64: stk[sp - 2].i = (int32_t)((uint32_t)stk[sp - 2].i - (uint32_t)stk[sp - 1].i); sp--; break;
        case 0x68: stk[sp - 2].i = (int32_t)((uint32_t)stk[sp - 2].i * (uint32_t)stk[sp - 1].i); sp--; break;
        case 0x6c: { int32_t b = stk[sp - 1].i, a = stk[sp - 2].i; if (b == 0) THROW("java/lang/ArithmeticException", "/ by zero");
            stk[sp - 2].i = b == -1 ? (int32_t)(0u - (uint32_t)a) : a / b; sp--; break; }
        case 0x70: { int32_t b = stk[sp - 1].i, a = stk[sp - 2].i; if (b == 0) THROW("java/lang/ArithmeticException", "/ by zero");
            stk[sp - 2].i = b == -1 ? 0 : a % b; sp--; break; }
        case 0x74: stk[sp - 1].i = (int32_t)(0u - (uint32_t)stk[sp - 1].i); break;
        case 0x78: stk[sp - 2].i = (int32_t)((uint32_t)stk[sp - 2].i << (stk[sp - 1].i & 31)); sp--; break;
        case 0x7a: stk[sp - 2].i = stk[sp - 2].i >> (stk[sp - 1].i & 31); sp--; break;
        case 0x7c: stk[sp - 2].i = (int32_t)((uint32_t)stk[sp - 2].i >> (stk[sp - 1].i & 31)); sp--; break;
        case 0x7e: stk[sp - 2].i &= stk[sp - 1].i; sp--; break;
        case 0x80: stk[sp - 2].i |= stk[sp - 1].i; sp--; break;
        case 0x82: stk[sp - 2].i ^= stk[sp - 1].i; sp--; break;
        // ---- aritmética long ----
        case 0x61: stk[sp - 4].l = (int64_t)((uint64_t)stk[sp - 4].l + (uint64_t)stk[sp - 2].l); sp -= 2; break;
        case 0x65: stk[sp - 4].l = (int64_t)((uint64_t)stk[sp - 4].l - (uint64_t)stk[sp - 2].l); sp -= 2; break;
        case 0x69: stk[sp - 4].l = (int64_t)((uint64_t)stk[sp - 4].l * (uint64_t)stk[sp - 2].l); sp -= 2; break;
        case 0x6d: { int64_t b = stk[sp - 2].l, a = stk[sp - 4].l; if (b == 0) THROW("java/lang/ArithmeticException", "/ by zero");
            stk[sp - 4].l = b == -1 ? (int64_t)(0ull - (uint64_t)a) : a / b; sp -= 2; break; }
        case 0x71: { int64_t b = stk[sp - 2].l, a = stk[sp - 4].l; if (b == 0) THROW("java/lang/ArithmeticException", "/ by zero");
            stk[sp - 4].l = b == -1 ? 0 : a % b; sp -= 2; break; }
        case 0x75: stk[sp - 2].l = (int64_t)(0ull - (uint64_t)stk[sp - 2].l); break;
        case 0x79: stk[sp - 3].l = (int64_t)((uint64_t)stk[sp - 3].l << (stk[sp - 1].i & 63)); sp--; break;
        case 0x7b: stk[sp - 3].l = stk[sp - 3].l >> (stk[sp - 1].i & 63); sp--; break;
        case 0x7d: stk[sp - 3].l = (int64_t)((uint64_t)stk[sp - 3].l >> (stk[sp - 1].i & 63)); sp--; break;
        case 0x7f: stk[sp - 4].l &= stk[sp - 2].l; sp -= 2; break;
        case 0x81: stk[sp - 4].l |= stk[sp - 2].l; sp -= 2; break;
        case 0x83: stk[sp - 4].l ^= stk[sp - 2].l; sp -= 2; break;
        // ---- aritmética float ----
        case 0x62: stk[sp - 2].f = stk[sp - 2].f + stk[sp - 1].f; sp--; break;
        case 0x66: stk[sp - 2].f = stk[sp - 2].f - stk[sp - 1].f; sp--; break;
        case 0x6a: stk[sp - 2].f = stk[sp - 2].f * stk[sp - 1].f; sp--; break;
        case 0x6e: stk[sp - 2].f = stk[sp - 2].f / stk[sp - 1].f; sp--; break;
        case 0x72: stk[sp - 2].f = std::fmod(stk[sp - 2].f, stk[sp - 1].f); sp--; break;
        case 0x76: stk[sp - 1].f = -stk[sp - 1].f; break;
        // ---- aritmética double ----
        case 0x63: stk[sp - 4].d = stk[sp - 4].d + stk[sp - 2].d; sp -= 2; break;
        case 0x67: stk[sp - 4].d = stk[sp - 4].d - stk[sp - 2].d; sp -= 2; break;
        case 0x6b: stk[sp - 4].d = stk[sp - 4].d * stk[sp - 2].d; sp -= 2; break;
        case 0x6f: stk[sp - 4].d = stk[sp - 4].d / stk[sp - 2].d; sp -= 2; break;
        case 0x73: stk[sp - 4].d = std::fmod(stk[sp - 4].d, stk[sp - 2].d); sp -= 2; break;
        case 0x77: stk[sp - 2].d = -stk[sp - 2].d; break;
        case 0x84: { int idx = code[pc], c = (int8_t)code[pc + 1]; pc += 2; locals[idx].i = (int32_t)((uint32_t)locals[idx].i + (uint32_t)c); break; }
        // ---- conversiones ----
        case 0x85: { int64_t v = stk[sp - 1].i; stk[sp - 1].l = v; stk[sp].l = 0; sp++; break; }
        case 0x86: { float v = (float)stk[sp - 1].i; stk[sp - 1].l = 0; stk[sp - 1].f = v; break; }
        case 0x87: { double v = (double)stk[sp - 1].i; stk[sp - 1].d = v; stk[sp].l = 0; sp++; break; }
        case 0x88: { int32_t v = (int32_t)stk[sp - 2].l; stk[sp - 2].l = 0; stk[sp - 2].i = v; sp--; break; }
        case 0x89: { float v = (float)stk[sp - 2].l; stk[sp - 2].l = 0; stk[sp - 2].f = v; sp--; break; }
        case 0x8a: { double v = (double)stk[sp - 2].l; stk[sp - 2].d = v; break; }
        case 0x8b: { int32_t v = d2i((double)stk[sp - 1].f); stk[sp - 1].l = 0; stk[sp - 1].i = v; break; }
        case 0x8c: { int64_t v = d2l((double)stk[sp - 1].f); stk[sp - 1].l = v; stk[sp].l = 0; sp++; break; }
        case 0x8d: { double v = (double)stk[sp - 1].f; stk[sp - 1].d = v; stk[sp].l = 0; sp++; break; }
        case 0x8e: { int32_t v = d2i(stk[sp - 2].d); stk[sp - 2].l = 0; stk[sp - 2].i = v; sp--; break; }
        case 0x8f: { int64_t v = d2l(stk[sp - 2].d); stk[sp - 2].l = v; break; }
        case 0x90: { float v = (float)stk[sp - 2].d; stk[sp - 2].l = 0; stk[sp - 2].f = v; sp--; break; }
        case 0x91: stk[sp - 1].i = (int8_t)stk[sp - 1].i; break;
        case 0x92: stk[sp - 1].i = (uint16_t)stk[sp - 1].i; break;
        case 0x93: stk[sp - 1].i = (int16_t)stk[sp - 1].i; break;
        // ---- comparaciones ----
        case 0x94: { int64_t b = stk[sp - 2].l, a = stk[sp - 4].l; sp -= 4; stk[sp].l = 0; stk[sp++].i = a > b ? 1 : (a == b ? 0 : -1); break; }
        case 0x95: case 0x96: { float b = stk[sp - 1].f, a = stk[sp - 2].f; sp -= 2; int r = a > b ? 1 : (a == b ? 0 : (a < b ? -1 : (code[ipc] == 0x96 ? 1 : -1))); stk[sp].l = 0; stk[sp++].i = r; break; }
        case 0x97: case 0x98: { double b = stk[sp - 2].d, a = stk[sp - 4].d; sp -= 4; int r = a > b ? 1 : (a == b ? 0 : (a < b ? -1 : (code[ipc] == 0x98 ? 1 : -1))); stk[sp].l = 0; stk[sp++].i = r; break; }
        case 0x99: IF1(v == 0) break;
        case 0x9a: IF1(v != 0) break;
        case 0x9b: IF1(v < 0) break;
        case 0x9c: IF1(v >= 0) break;
        case 0x9d: IF1(v > 0) break;
        case 0x9e: IF1(v <= 0) break;
        case 0x9f: IF2(a == b) break;
        case 0xa0: IF2(a != b) break;
        case 0xa1: IF2(a < b) break;
        case 0xa2: IF2(a >= b) break;
        case 0xa3: IF2(a > b) break;
        case 0xa4: IF2(a <= b) break;
        case 0xa5: { Object *b = stk[sp - 1].ref, *a = stk[sp - 2].ref; sp -= 2; pc = a == b ? ipc + S2(ipc + 1) : ipc + 3; BCHK(); break; }
        case 0xa6: { Object *b = stk[sp - 1].ref, *a = stk[sp - 2].ref; sp -= 2; pc = a != b ? ipc + S2(ipc + 1) : ipc + 3; BCHK(); break; }
        case 0xa7: pc = ipc + S2(ipc + 1); BCHK(); break;
        case 0xa8: stk[sp].l = 0; stk[sp++].i = (int32_t)(ipc + 3); pc = ipc + S2(ipc + 1); break;
        case 0xa9: pc = (uint32_t)locals[code[pc]].i; break;
        case 0xaa: { uint32_t p = (ipc + 4) & ~3u; int32_t def = S4(p), lo = S4(p + 4), hi = S4(p + 8); int32_t key = stk[--sp].i;
            pc = ipc + ((key < lo || key > hi) ? def : S4(p + 12 + (key - lo) * 4)); break; }
        case 0xab: { uint32_t p = (ipc + 4) & ~3u; int32_t def = S4(p), n = S4(p + 4); int32_t key = stk[--sp].i; int32_t off = def;
            for (int i = 0; i < n; ++i) if (S4(p + 8 + i * 8) == key) { off = S4(p + 12 + i * 8); break; }
            pc = ipc + off; break; }
        // ---- retornos ----
        case 0xac: case 0xae: case 0xb0: r0 = stk[sp - 1]; nret = 1; goto do_return;
        case 0xad: case 0xaf: r0 = stk[sp - 2]; nret = 2; goto do_return;
        case 0xb1: nret = 0; goto do_return;
        // ---- campos ----
        case 0xb2: case 0xb3: {
            Field *fl = (Field *)cls->cpCache[U2(pc)];
            if (!fl) fl = resolveFieldCp(cls, U2(pc));
            if (!fl) THROW("java/lang/NoSuchFieldError", cls->cf->cp[cls->cf->cp[U2(pc)].b].utf);
            pc += 2;
            NEED_INIT(fl->owner);
            Value &slot = fl->owner->statics[fl->slot];
            if (code[ipc] == 0xb2) { if (fl->type == 'J' || fl->type == 'D') PUSH2(slot); else stk[sp++] = slot; }
            else { if (fl->type == 'J' || fl->type == 'D') { sp -= 2; slot = stk[sp]; } else slot = stk[--sp]; }
            break; }
        case 0xb4: {
            Field *fl = (Field *)cls->cpCache[U2(pc)];
            if (!fl) fl = resolveFieldCp(cls, U2(pc));
            if (!fl) THROW("java/lang/NoSuchFieldError", "");
            pc += 2;
            Object *o = stk[--sp].ref; if (!o) NPE();
            Value v = ifields(o)[fl->slot];
            if (fl->type == 'J' || fl->type == 'D') PUSH2(v); else stk[sp++] = v;
            break; }
        case 0xb5: {
            Field *fl = (Field *)cls->cpCache[U2(pc)];
            if (!fl) fl = resolveFieldCp(cls, U2(pc));
            if (!fl) THROW("java/lang/NoSuchFieldError", "");
            pc += 2;
            Value v;
            if (fl->type == 'J' || fl->type == 'D') { sp -= 2; v = stk[sp]; } else v = stk[--sp];
            Object *o = stk[--sp].ref; if (!o) NPE();
            ifields(o)[fl->slot] = v;
            break; }
        // ---- invocaciones ----
        case 0xb6: case 0xb7: case 0xb8: case 0xb9: {
            int op = code[ipc];
            int idx = U2(pc);
            pc += (op == 0xb9) ? 4 : 2;
            Method *decl = (Method *)cls->cpCache[idx];
            if (!decl) decl = resolveMethodCp(cls, idx);
            if (!decl) {
                const CpEntry &e = cls->cf->cp[idx], &nt = cls->cf->cp[e.b];
                THROW("java/lang/NoSuchMethodError", cls->cf->cp[cls->cf->cp[e.a].a].utf + "." + cls->cf->cp[nt.a].utf + cls->cf->cp[nt.b].utf);
            }
            Method *m = decl;
            Value *args = stk + sp - decl->argSlots;
            if (op == 0xb8) { NEED_INIT(decl->owner); }
            else {
                Object *recv = args[0].ref;
                if (!recv) NPE();
                if (op == 0xb6 || op == 0xb9) {
                    if (decl->icCls == recv->cls) m = decl->icTgt;
                    else {
                        m = findVirtual(recv->cls, decl);
                        if (!m) THROW("java/lang/AbstractMethodError", recv->cls->name + "." + decl->name + decl->desc);
                        decl->icCls = recv->cls; decl->icTgt = m;
                    }
                }
            }
            sp -= decl->argSlots;
            if (m->flags & ACC_NATIVE) {
                if (!m->native) THROW("java/lang/UnsatisfiedLinkError", m->owner->name + "." + m->name + m->desc);
                Value ret; ret.l = 0;
                size_t depth = t->frames.size();
                f->sp = sp; f->pc = pc;
                if (g_profOn) g_prof[m->owner->name + "." + m->name + m->desc]++;
                m->native(*this, *t, args, &ret);
                if (t->exc) goto do_throw;
                switch (m->ret) {
                    case 'V': break;
                    case 'J': case 'D': PUSH2(ret); break;
                    default: stk[sp++] = ret;
                }
                f->sp = sp; f->pc = pc;
                if (t->pendM) {
                    Method *pm = t->pendM; t->pendM = nullptr;
                    if (!pushFrame(t, pm, t->pendArgs, true)) goto do_throw;
                    LOAD();
                    if (t->state != T_RUNNABLE) return;
                    break;
                }
                if (t->frames.size() != depth) {      // un nativo void apiló marcos (p. ej. inicialización de clase)
                    LOAD();
                    if (t->state != T_RUNNABLE) return;
                    break;
                }
                if (t->state != T_RUNNABLE || t->yieldReq) return;
                break;
            }
            if (m->code.empty()) THROW("java/lang/AbstractMethodError", m->owner->name + "." + m->name + m->desc);
            f->sp = sp; f->pc = pc;
            if (!pushFrame(t, m, args, false)) goto do_throw;
            LOAD();
            if (t->state != T_RUNNABLE) return;
            BCHK();
            break; }
        // ---- objetos y matrices ----
        case 0xbb: {
            Class *c = resolveClassCp(cls, U2(pc));
            if (!c) THROW("java/lang/NoClassDefFoundError", cls->cf->cp[cls->cf->cp[U2(pc)].a].utf);
            pc += 2;
            if (c->flags & (ACC_INTERFACE | ACC_ABSTRACT)) THROW("java/lang/InstantiationError", c->name);
            NEED_INIT(c);
            Object *o = newInstance(c); if (!o) THROW("java/lang/OutOfMemoryError", "");
            stk[sp].l = 0; stk[sp++].ref = o;
            break; }
        case 0xbc: {
            int atype = code[pc++]; int n = stk[sp - 1].i;
            if (n < 0) THROW("java/lang/NegativeArraySizeException", std::to_string(n));
            static const char types[] = {0, 0, 0, 0, 'Z', 'C', 'F', 'D', 'B', 'S', 'I', 'J'};
            Array *a = newPrimArray(types[atype], n); if (!a) THROW("java/lang/OutOfMemoryError", "");
            stk[sp - 1].l = 0; stk[sp - 1].ref = a;
            break; }
        case 0xbd: {
            Class *ec = resolveClassCp(cls, U2(pc));
            if (!ec) THROW("java/lang/NoClassDefFoundError", "");
            pc += 2;
            int n = stk[sp - 1].i;
            if (n < 0) THROW("java/lang/NegativeArraySizeException", std::to_string(n));
            Class *ac = arrayClass(ec->isArray ? "[" + ec->name : "[L" + ec->name + ";");
            Array *a = newArray(ac, n); if (!a) THROW("java/lang/OutOfMemoryError", "");
            stk[sp - 1].l = 0; stk[sp - 1].ref = a;
            break; }
        case 0xbe: { Array *a = (Array *)stk[sp - 1].ref; if (!a) NPE(); stk[sp - 1].l = 0; stk[sp - 1].i = a->length; break; }
        case 0xbf: { Object *e = stk[--sp].ref; if (!e) NPE(); t->exc = e; goto do_throw; }
        case 0xc0: {
            Class *c = resolveClassCp(cls, U2(pc)); pc += 2;
            if (!c) THROW("java/lang/NoClassDefFoundError", "");
            Object *o = stk[sp - 1].ref;
            if (o && !isAssignable(o->cls, c)) THROW("java/lang/ClassCastException", o->cls->name);
            break; }
        case 0xc1: {
            Class *c = resolveClassCp(cls, U2(pc)); pc += 2;
            if (!c) THROW("java/lang/NoClassDefFoundError", "");
            Object *o = stk[sp - 1].ref;
            bool r = o && isAssignable(o->cls, c);
            stk[sp - 1].l = 0; stk[sp - 1].i = r ? 1 : 0;
            break; }
        case 0xc2: {
            Object *o = stk[--sp].ref; if (!o) NPE();
            if (!monitorEnter(t, o, 1)) { SAVE(); return; }   // bloqueado: el planificador lo adquiere al despertar
            break; }
        case 0xc3: {
            Object *o = stk[--sp].ref; if (!o) NPE();
            if (!monitorExit(t, o)) THROW("java/lang/IllegalMonitorStateException", "");
            break; }
        case 0xc4: {
            int op2 = code[pc++]; int idx = U2(pc); pc += 2;
            switch (op2) {
                case 0x15: case 0x17: case 0x19: stk[sp++] = locals[idx]; break;
                case 0x16: case 0x18: stk[sp] = locals[idx]; stk[sp + 1].l = 0; sp += 2; break;
                case 0x36: case 0x38: case 0x3a: locals[idx] = stk[--sp]; break;
                case 0x37: case 0x39: sp -= 2; locals[idx] = stk[sp]; break;
                case 0x84: { int c = S2(pc); pc += 2; locals[idx].i = (int32_t)((uint32_t)locals[idx].i + (uint32_t)c); break; }
                case 0xa9: pc = (uint32_t)locals[idx].i; break;
                default: THROW("java/lang/VerifyError", "wide");
            }
            break; }
        case 0xc5: {
            Class *ac = resolveClassCp(cls, U2(pc)); int dims = code[pc + 2]; pc += 3;
            if (!ac) THROW("java/lang/NoClassDefFoundError", "");
            int counts[16];
            for (int i = dims - 1; i >= 0; --i) { counts[i] = stk[--sp].i; if (counts[i] < 0) THROW("java/lang/NegativeArraySizeException", ""); }
            Object *o = makeMulti(*this, ac, counts, dims); if (!o) THROW("java/lang/OutOfMemoryError", "");
            stk[sp].l = 0; stk[sp++].ref = o;
            break; }
        case 0xc6: { Object *o = stk[--sp].ref; pc = !o ? ipc + S2(ipc + 1) : ipc + 3; BCHK(); break; }
        case 0xc7: { Object *o = stk[--sp].ref; pc = o ? ipc + S2(ipc + 1) : ipc + 3; BCHK(); break; }
        case 0xc8: pc = ipc + S4(ipc + 1); BCHK(); break;
        case 0xc9: stk[sp].l = 0; stk[sp++].i = (int32_t)(ipc + 5); pc = ipc + S4(ipc + 1); break;
        default: THROW("java/lang/VerifyError", "opcode no soportado " + std::to_string(code[ipc]));
        }
        continue;

    do_return: {
        bool discard = f->discardRet;
        releaseFrame(t, *f, true);
        t->frames.pop_back();
        if (t->frames.empty()) { terminateThread(t); return; }
        LOAD();
        if (--budget <= 0) { if (!discard) { if (nret == 1) stk[sp++] = r0; else if (nret == 2) { stk[sp] = r0; stk[sp + 1].l = 0; sp += 2; } } SAVE(); return; }
        if (!discard) {
            if (nret == 1) stk[sp++] = r0;
            else if (nret == 2) { stk[sp] = r0; stk[sp + 1].l = 0; sp += 2; }
        }
        continue; }

    do_throw: {
        Object *exc = t->exc;
        uint32_t fpc = ipc;
        bool handled = false;
        while (!handled) {
            Method *m = f->m;
            for (const ExcEntry &e : m->exc) {
                if (fpc < e.start || fpc >= e.end) continue;
                bool match = e.catchType == 0;
                if (!match) { Class *ct = resolveClassCp(m->owner, e.catchType); match = ct && isAssignable(exc->cls, ct); }
                if (match) { sp = 0; stk[0].l = 0; stk[0].ref = exc; sp = 1; pc = e.handler; handled = true; break; }
            }
            if (handled) break;
            t->trace.push_back(m);
            releaseFrame(t, *f, false);
            t->frames.pop_back();
            if (t->frames.empty()) { printUncaught(t); terminateThread(t); t->exc = nullptr; return; }
            LOAD();
            fpc = pc ? pc - 1 : 0;
        }
        t->exc = nullptr;
        t->trace.clear();
        continue; }
    }
}
