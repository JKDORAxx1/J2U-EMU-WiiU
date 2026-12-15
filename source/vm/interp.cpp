// Bucle del intérprete. Sin recursión C++: cada hilo tiene su propia pila de marcos.
#include "vm.h"
#include "patches.h"
#include <climits>
#include <cstdlib>
#include <algorithm>
#include <cstdint>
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

static bool noQuick() { static int v = -1; if (v < 0) v = getenv("J2ME_NO_QUICK") ? 1 : 0; return v == 1; }
// 1.4.4: reescribe en el sitio un acceso a campo/static ya resuelto por su variante rápida. qc[idx] guarda la dirección del static
// (o el slot del campo); idx se queda en el bytecode, así que todos los sitios que usan el mismo índice del pool comparten la entrada.
// 1.4.4: reconoce los métodos triviales por su bytecode exacto (no synchronized):
//   1: aload_0; getfield #i; ireturn|freturn|areturn  (no estático)   2: getstatic #i; ireturn|freturn|areturn (estático)
//   3: return (void, sin cuerpo)                                       4: aload_0; iload_1|fload_1|aload_1; putfield #i; return (no estático)
// Los códigos de campo pueden estar ya acelerados (0xcb/0xcd/0xce). El campo se usa solo si ya está resuelto en el pool.
static void classifyTrivial(Method *m) {
    m->trivial = 0;
    if (m->flags & (ACC_SYNCHRONIZED | ACC_NATIVE)) return;
    const std::vector<uint8_t> &c = m->code; bool st = m->flags & ACC_STATIC;
    auto isRet1 = [](uint8_t o) { return o == 0xac || o == 0xae || o == 0xb0; };
    if (c.size() == 1 && c[0] == 0xb1) { m->trivial = 3; return; }
    if (!st && c.size() == 5 && c[0] == 0x2a && (c[1] == 0xb4 || c[1] == 0xcd) && isRet1(c[4])) { m->trivial = 1; m->trivIdx = (uint16_t)((c[2] << 8) | c[3]); return; }
    if (st && c.size() == 4 && (c[0] == 0xb2 || c[0] == 0xcb) && isRet1(c[3])) { m->trivial = 2; m->trivIdx = (uint16_t)((c[1] << 8) | c[2]); return; }
    if (!st && c.size() == 6 && c[0] == 0x2a && (c[1] == 0x1b || c[1] == 0x23 || c[1] == 0x2b) && (c[2] == 0xb5 || c[2] == 0xce) && c[5] == 0xb1) {
        m->trivial = 4; m->trivIdx = (uint16_t)((c[3] << 8) | c[4]); return; }
}

static inline void quicken(Class *cls, uint8_t *op, uint8_t q, uint16_t idx, uintptr_t val) {
    if (noQuick()) return;
    if (cls->qc.size() <= idx) cls->qc.resize(std::max(cls->cpCache.size(), (size_t)idx + 1), 0);
    cls->qc[idx] = val; *op = q;
}

void VM::run(Thread *t, int budget) {
    uint32_t fx = 0;      // 1.4.6: cuenta escrituras en heap e invocaciones de este turno (detector de esperas activas)
    if (t->frames.empty()) { terminateThread(t); return; }
    Frame *f; const uint8_t *code; Value *locals, *stk; int sp; uint32_t pc, ipc = 0; Class *cls;
    Value r0; int nret = 0;
    Value tmp;

#define LOAD() do { f = &t->frames.back(); code = f->m->code.data(); locals = f->locals; stk = f->stk; sp = f->sp; pc = f->pc; cls = f->m->owner; } while (0)
#define SAVE() do { f->sp = sp; f->pc = pc; t->lastFx = fx; } while (0)
#define THROW(c, m) do { throwNew(*t, c, m); goto do_throw; } while (0)
#define NPE() THROW("java/lang/NullPointerException", "")
#define NEED_INIT(c) if ((c)->state != INIT_DONE) { f->sp = sp; f->pc = ipc; \
        if (!ensureInit(t, (c))) { if (t->exc) goto do_throw; if (t->state != T_RUNNABLE) return; LOAD(); continue; } }
// Con punteros de 32 bits (Wii U) un int/float/referencia ocupa exactamente la palabra que lee el GC: no hace falta poner a cero
// la otra mitad del slot de 8 bytes (una escritura menos por cada apilado). En PC (64 bits) sí, para no dejar basura en la referencia.
#if UINTPTR_MAX == 0xFFFFFFFFu
#define ZHI(v) ((void)0)
#else
#define ZHI(v) ((v).l = 0)
#endif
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
#if defined(__GNUC__) && !defined(J2ME_NO_GOTO)
#ifndef J2ME_PROFILE
#define NEXT do { ipc = pc; goto *kDisp[code[pc++]]; } while (0)
#else
#define NEXT break
#endif
        // Despacho por tabla de saltos (GCC): sin la comprobación de rango del switch. Las etiquetas L_xx están dentro del switch.
        static void *const kDisp[256] = {&&L_00,&&L_01,&&L_02,&&L_03,&&L_04,&&L_05,&&L_06,&&L_07,&&L_08,&&L_09,&&L_0a,&&L_0b,&&L_0c,&&L_0d,&&L_0e,&&L_0f,&&L_10,&&L_11,&&L_12,&&L_13,&&L_14,&&L_15,&&L_16,&&L_17,&&L_18,&&L_19,&&L_1a,&&L_1b,&&L_1c,&&L_1d,&&L_1e,&&L_1f,&&L_20,&&L_21,&&L_22,&&L_23,&&L_24,&&L_25,&&L_26,&&L_27,&&L_28,&&L_29,&&L_2a,&&L_2b,&&L_2c,&&L_2d,&&L_2e,&&L_2f,&&L_30,&&L_31,&&L_32,&&L_33,&&L_34,&&L_35,&&L_36,&&L_37,&&L_38,&&L_39,&&L_3a,&&L_3b,&&L_3c,&&L_3d,&&L_3e,&&L_3f,&&L_40,&&L_41,&&L_42,&&L_43,&&L_44,&&L_45,&&L_46,&&L_47,&&L_48,&&L_49,&&L_4a,&&L_4b,&&L_4c,&&L_4d,&&L_4e,&&L_4f,&&L_50,&&L_51,&&L_52,&&L_53,&&L_54,&&L_55,&&L_56,&&L_57,&&L_58,&&L_59,&&L_5a,&&L_5b,&&L_5c,&&L_5d,&&L_5e,&&L_5f,&&L_60,&&L_61,&&L_62,&&L_63,&&L_64,&&L_65,&&L_66,&&L_67,&&L_68,&&L_69,&&L_6a,&&L_6b,&&L_6c,&&L_6d,&&L_6e,&&L_6f,&&L_70,&&L_71,&&L_72,&&L_73,&&L_74,&&L_75,&&L_76,&&L_77,&&L_78,&&L_79,&&L_7a,&&L_7b,&&L_7c,&&L_7d,&&L_7e,&&L_7f,&&L_80,&&L_81,&&L_82,&&L_83,&&L_84,&&L_85,&&L_86,&&L_87,&&L_88,&&L_89,&&L_8a,&&L_8b,&&L_8c,&&L_8d,&&L_8e,&&L_8f,&&L_90,&&L_91,&&L_92,&&L_93,&&L_94,&&L_95,&&L_96,&&L_97,&&L_98,&&L_99,&&L_9a,&&L_9b,&&L_9c,&&L_9d,&&L_9e,&&L_9f,&&L_a0,&&L_a1,&&L_a2,&&L_a3,&&L_a4,&&L_a5,&&L_a6,&&L_a7,&&L_a8,&&L_a9,&&L_aa,&&L_ab,&&L_ac,&&L_ad,&&L_ae,&&L_af,&&L_b0,&&L_b1,&&L_b2,&&L_b3,&&L_b4,&&L_b5,&&L_b6,&&L_b7,&&L_b8,&&L_b9,&&L_bad,&&L_bb,&&L_bc,&&L_bd,&&L_be,&&L_bf,&&L_c0,&&L_c1,&&L_c2,&&L_c3,&&L_c4,&&L_c5,&&L_c6,&&L_c7,&&L_c8,&&L_c9,&&L_bad,&&L_cb,&&L_cc,&&L_cd,&&L_ce,&&L_cf,&&L_bad,&&L_bad,&&L_bad,&&L_bad,&&L_bad,&&L_bad,&&L_bad,&&L_bad,&&L_bad,&&L_bad,&&L_bad,&&L_bad,&&L_bad,&&L_bad,&&L_bad,&&L_bad,&&L_bad,&&L_bad,&&L_bad,&&L_bad,&&L_bad,&&L_bad,&&L_bad,&&L_bad,&&L_bad,&&L_bad,&&L_bad,&&L_bad,&&L_bad,&&L_bad,&&L_bad,&&L_bad,&&L_bad,&&L_bad,&&L_bad,&&L_bad,&&L_bad,&&L_bad,&&L_bad,&&L_bad,&&L_bad,&&L_bad,&&L_bad,&&L_bad,&&L_bad,&&L_bad,&&L_bad,&&L_bad};
        ipc = pc;
        goto *kDisp[code[pc++]];
#else
#define NEXT break
#endif

        switch (code[pc++]) {
        case 0x00: L_00: NEXT;
        case 0x01: L_01: ZHI(stk[sp]); stk[sp++].ref = nullptr; NEXT;
        case 0x02: L_02: case 0x03: L_03: case 0x04: L_04: case 0x05: L_05: case 0x06: L_06: case 0x07: L_07: case 0x08: L_08:
            ZHI(stk[sp]); stk[sp++].i = (int)code[ipc] - 3; break;
        case 0x09: L_09: case 0x0a: L_0a: tmp.l = code[ipc] - 9; PUSH2(tmp); NEXT;
        case 0x0b: L_0b: case 0x0c: L_0c: case 0x0d: L_0d: ZHI(stk[sp]); stk[sp++].f = (float)(code[ipc] - 0x0b); NEXT;
        case 0x0e: L_0e: case 0x0f: L_0f: tmp.d = (double)(code[ipc] - 0x0e); PUSH2(tmp); NEXT;
        case 0x10: L_10: ZHI(stk[sp]); stk[sp++].i = (int8_t)code[pc++]; NEXT;
        case 0x11: L_11: ZHI(stk[sp]); stk[sp++].i = S2(pc); pc += 2; NEXT;
        case 0x12: L_12: case 0x13: L_13: {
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
                case CP_CLASS: { Class *c = resolveClassCp(cls, idx); if (!c) THROW("java/lang/NoClassDefFoundError", cls->cf->cp[e.a].utf + " [" + lastError + "]"); stk[sp++].ref = classMirror(c); break; }
                default: THROW("java/lang/VerifyError", "ldc");
            }
            NEXT; }
        case 0x14: L_14: { const CpEntry &e = cls->cf->cp[U2(pc)]; pc += 2; if (e.tag == CP_LONG) tmp.l = e.l; else tmp.d = e.d; PUSH2(tmp); NEXT; }
        // ---- cargas de locales ----
        case 0x15: L_15: case 0x17: L_17: case 0x19: L_19: stk[sp++] = locals[code[pc++]]; NEXT;
        case 0x16: L_16: case 0x18: L_18: stk[sp] = locals[code[pc++]]; stk[sp + 1].l = 0; sp += 2; NEXT;
        case 0x1a: L_1a: case 0x1b: L_1b: case 0x1c: L_1c: case 0x1d: L_1d: stk[sp++] = locals[code[ipc] - 0x1a]; NEXT;
        case 0x1e: L_1e: case 0x1f: L_1f: case 0x20: L_20: case 0x21: L_21: stk[sp] = locals[code[ipc] - 0x1e]; stk[sp + 1].l = 0; sp += 2; NEXT;
        case 0x22: L_22: case 0x23: L_23: case 0x24: L_24: case 0x25: L_25: stk[sp++] = locals[code[ipc] - 0x22]; NEXT;
        case 0x26: L_26: case 0x27: L_27: case 0x28: L_28: case 0x29: L_29: stk[sp] = locals[code[ipc] - 0x26]; stk[sp + 1].l = 0; sp += 2; NEXT;
        case 0x2a: L_2a: case 0x2b: L_2b: case 0x2c: L_2c: case 0x2d: L_2d: stk[sp++] = locals[code[ipc] - 0x2a]; NEXT;
        // ---- cargas de matrices ----
        case 0x2e: L_2e: ARR_LOAD(int32_t, i, ZHI(stk[sp]); stk[sp++].i = v_) NEXT;
        case 0x2f: L_2f: ARR_LOAD(int64_t, l, tmp.l = v_; PUSH2(tmp)) NEXT;
        case 0x30: L_30: ARR_LOAD(float, f, ZHI(stk[sp]); stk[sp++].f = v_) NEXT;
        case 0x31: L_31: ARR_LOAD(double, d, tmp.d = v_; PUSH2(tmp)) NEXT;
        case 0x32: L_32: ARR_LOAD(Object *, ref, ZHI(stk[sp]); stk[sp++].ref = v_) NEXT;
        case 0x33: L_33: ARR_LOAD(int8_t, i, ZHI(stk[sp]); stk[sp++].i = v_) NEXT;
        case 0x34: L_34: ARR_LOAD(uint16_t, i, ZHI(stk[sp]); stk[sp++].i = v_) NEXT;
        case 0x35: L_35: ARR_LOAD(int16_t, i, ZHI(stk[sp]); stk[sp++].i = v_) NEXT;
        // ---- almacenes en locales ----
        case 0x36: L_36: case 0x38: L_38: case 0x3a: L_3a: locals[code[pc++]] = stk[--sp]; NEXT;
        case 0x37: L_37: case 0x39: L_39: sp -= 2; locals[code[pc++]] = stk[sp]; NEXT;
        case 0x3b: L_3b: case 0x3c: L_3c: case 0x3d: L_3d: case 0x3e: L_3e: locals[code[ipc] - 0x3b] = stk[--sp]; NEXT;
        case 0x3f: L_3f: case 0x40: L_40: case 0x41: L_41: case 0x42: L_42: sp -= 2; locals[code[ipc] - 0x3f] = stk[sp]; NEXT;
        case 0x43: L_43: case 0x44: L_44: case 0x45: L_45: case 0x46: L_46: locals[code[ipc] - 0x43] = stk[--sp]; NEXT;
        case 0x47: L_47: case 0x48: L_48: case 0x49: L_49: case 0x4a: L_4a: sp -= 2; locals[code[ipc] - 0x47] = stk[sp]; NEXT;
        case 0x4b: L_4b: case 0x4c: L_4c: case 0x4d: L_4d: case 0x4e: L_4e: locals[code[ipc] - 0x4b] = stk[--sp]; NEXT;
        // ---- almacenes en matrices ----
        case 0x4f: L_4f: case 0x51: L_51: case 0x54: L_54: case 0x55: L_55: case 0x56: L_56: { ++fx;      // iastore fastore bastore castore sastore
            int op = code[ipc]; int32_t val = stk[sp - 1].i; int idx = stk[sp - 2].i; Array *a = (Array *)stk[sp - 3].ref; sp -= 3;
            if (!a) NPE();
            if ((uint32_t)idx >= (uint32_t)a->length) THROW("java/lang/ArrayIndexOutOfBoundsException", std::to_string(idx));
            if (op == 0x4f || op == 0x51) ((int32_t *)adata(a))[idx] = val;
            else if (op == 0x54) ((int8_t *)adata(a))[idx] = (int8_t)val;
            else ((int16_t *)adata(a))[idx] = (int16_t)val;
            NEXT; }
        case 0x50: L_50: case 0x52: L_52: { ++fx;                                        // lastore dastore: [array][idx][valor(2)]
            int64_t val = stk[sp - 2].l; int idx = stk[sp - 3].i; Array *a = (Array *)stk[sp - 4].ref; sp -= 4;
            if (!a) NPE();
            if ((uint32_t)idx >= (uint32_t)a->length) THROW("java/lang/ArrayIndexOutOfBoundsException", std::to_string(idx));
            ((int64_t *)adata(a))[idx] = val;
            NEXT; }
        case 0x53: L_53: { ++fx;                                                   // aastore
            Object *val = stk[sp - 1].ref; int idx = stk[sp - 2].i; Array *a = (Array *)stk[sp - 3].ref; sp -= 3;
            if (!a) NPE();
            if ((uint32_t)idx >= (uint32_t)a->length) THROW("java/lang/ArrayIndexOutOfBoundsException", std::to_string(idx));
            if (val && a->cls->elemClass && val->cls != a->cls->elemClass && !isAssignable(val->cls, a->cls->elemClass))
                THROW("java/lang/ArrayStoreException", val->cls->name);
            ((Object **)adata(a))[idx] = val;
            NEXT; }
        // ---- pila ----
        case 0x57: L_57: sp--; NEXT;
        case 0x58: L_58: sp -= 2; NEXT;
        case 0x59: L_59: stk[sp] = stk[sp - 1]; sp++; NEXT;
        case 0x5a: L_5a: { Value v1 = stk[sp - 1], v2 = stk[sp - 2]; stk[sp - 2] = v1; stk[sp - 1] = v2; stk[sp++] = v1; NEXT; }
        case 0x5b: L_5b: { Value v1 = stk[sp - 1], v2 = stk[sp - 2], v3 = stk[sp - 3]; stk[sp - 3] = v1; stk[sp - 2] = v3; stk[sp - 1] = v2; stk[sp++] = v1; NEXT; }
        case 0x5c: L_5c: stk[sp] = stk[sp - 2]; stk[sp + 1] = stk[sp - 1]; sp += 2; NEXT;
        case 0x5d: L_5d: { Value v1 = stk[sp - 1], v2 = stk[sp - 2], v3 = stk[sp - 3]; stk[sp - 3] = v2; stk[sp - 2] = v1; stk[sp - 1] = v3; stk[sp] = v2; stk[sp + 1] = v1; sp += 2; NEXT; }
        case 0x5e: L_5e: { Value v1 = stk[sp - 1], v2 = stk[sp - 2], v3 = stk[sp - 3], v4 = stk[sp - 4];
            stk[sp - 4] = v2; stk[sp - 3] = v1; stk[sp - 2] = v4; stk[sp - 1] = v3; stk[sp] = v2; stk[sp + 1] = v1; sp += 2; break; }
        case 0x5f: L_5f: { Value v1 = stk[sp - 1]; stk[sp - 1] = stk[sp - 2]; stk[sp - 2] = v1; NEXT; }
        // ---- aritmética int ----
        case 0x60: L_60: stk[sp - 2].i = (int32_t)((uint32_t)stk[sp - 2].i + (uint32_t)stk[sp - 1].i); sp--; NEXT;
        case 0x64: L_64: stk[sp - 2].i = (int32_t)((uint32_t)stk[sp - 2].i - (uint32_t)stk[sp - 1].i); sp--; NEXT;
        case 0x68: L_68: stk[sp - 2].i = (int32_t)((uint32_t)stk[sp - 2].i * (uint32_t)stk[sp - 1].i); sp--; NEXT;
        case 0x6c: L_6c: { int32_t b = stk[sp - 1].i, a = stk[sp - 2].i; if (b == 0) THROW("java/lang/ArithmeticException", "/ by zero");
            stk[sp - 2].i = b == -1 ? (int32_t)(0u - (uint32_t)a) : a / b; sp--; break; }
        case 0x70: L_70: { int32_t b = stk[sp - 1].i, a = stk[sp - 2].i; if (b == 0) THROW("java/lang/ArithmeticException", "/ by zero");
            stk[sp - 2].i = b == -1 ? 0 : a % b; sp--; break; }
        case 0x74: L_74: stk[sp - 1].i = (int32_t)(0u - (uint32_t)stk[sp - 1].i); NEXT;
        case 0x78: L_78: stk[sp - 2].i = (int32_t)((uint32_t)stk[sp - 2].i << (stk[sp - 1].i & 31)); sp--; NEXT;
        case 0x7a: L_7a: stk[sp - 2].i = stk[sp - 2].i >> (stk[sp - 1].i & 31); sp--; NEXT;
        case 0x7c: L_7c: stk[sp - 2].i = (int32_t)((uint32_t)stk[sp - 2].i >> (stk[sp - 1].i & 31)); sp--; NEXT;
        case 0x7e: L_7e: stk[sp - 2].i &= stk[sp - 1].i; sp--; NEXT;
        case 0x80: L_80: stk[sp - 2].i |= stk[sp - 1].i; sp--; NEXT;
        case 0x82: L_82: stk[sp - 2].i ^= stk[sp - 1].i; sp--; NEXT;
        // ---- aritmética long ----
        case 0x61: L_61: stk[sp - 4].l = (int64_t)((uint64_t)stk[sp - 4].l + (uint64_t)stk[sp - 2].l); sp -= 2; NEXT;
        case 0x65: L_65: stk[sp - 4].l = (int64_t)((uint64_t)stk[sp - 4].l - (uint64_t)stk[sp - 2].l); sp -= 2; NEXT;
        case 0x69: L_69: stk[sp - 4].l = (int64_t)((uint64_t)stk[sp - 4].l * (uint64_t)stk[sp - 2].l); sp -= 2; NEXT;
        case 0x6d: L_6d: { int64_t b = stk[sp - 2].l, a = stk[sp - 4].l; if (b == 0) THROW("java/lang/ArithmeticException", "/ by zero");
            stk[sp - 4].l = b == -1 ? (int64_t)(0ull - (uint64_t)a) : a / b; sp -= 2; break; }
        case 0x71: L_71: { int64_t b = stk[sp - 2].l, a = stk[sp - 4].l; if (b == 0) THROW("java/lang/ArithmeticException", "/ by zero");
            stk[sp - 4].l = b == -1 ? 0 : a % b; sp -= 2; break; }
        case 0x75: L_75: stk[sp - 2].l = (int64_t)(0ull - (uint64_t)stk[sp - 2].l); NEXT;
        case 0x79: L_79: stk[sp - 3].l = (int64_t)((uint64_t)stk[sp - 3].l << (stk[sp - 1].i & 63)); sp--; NEXT;
        case 0x7b: L_7b: stk[sp - 3].l = stk[sp - 3].l >> (stk[sp - 1].i & 63); sp--; NEXT;
        case 0x7d: L_7d: stk[sp - 3].l = (int64_t)((uint64_t)stk[sp - 3].l >> (stk[sp - 1].i & 63)); sp--; NEXT;
        case 0x7f: L_7f: stk[sp - 4].l &= stk[sp - 2].l; sp -= 2; NEXT;
        case 0x81: L_81: stk[sp - 4].l |= stk[sp - 2].l; sp -= 2; NEXT;
        case 0x83: L_83: stk[sp - 4].l ^= stk[sp - 2].l; sp -= 2; NEXT;
        // ---- aritmética float ----
        case 0x62: L_62: stk[sp - 2].f = stk[sp - 2].f + stk[sp - 1].f; sp--; NEXT;
        case 0x66: L_66: stk[sp - 2].f = stk[sp - 2].f - stk[sp - 1].f; sp--; NEXT;
        case 0x6a: L_6a: stk[sp - 2].f = stk[sp - 2].f * stk[sp - 1].f; sp--; NEXT;
        case 0x6e: L_6e: stk[sp - 2].f = stk[sp - 2].f / stk[sp - 1].f; sp--; NEXT;
        case 0x72: L_72: stk[sp - 2].f = std::fmod(stk[sp - 2].f, stk[sp - 1].f); sp--; NEXT;
        case 0x76: L_76: stk[sp - 1].f = -stk[sp - 1].f; NEXT;
        // ---- aritmética double ----
        case 0x63: L_63: stk[sp - 4].d = stk[sp - 4].d + stk[sp - 2].d; sp -= 2; NEXT;
        case 0x67: L_67: stk[sp - 4].d = stk[sp - 4].d - stk[sp - 2].d; sp -= 2; NEXT;
        case 0x6b: L_6b: stk[sp - 4].d = stk[sp - 4].d * stk[sp - 2].d; sp -= 2; NEXT;
        case 0x6f: L_6f: stk[sp - 4].d = stk[sp - 4].d / stk[sp - 2].d; sp -= 2; NEXT;
        case 0x73: L_73: stk[sp - 4].d = std::fmod(stk[sp - 4].d, stk[sp - 2].d); sp -= 2; NEXT;
        case 0x77: L_77: stk[sp - 2].d = -stk[sp - 2].d; NEXT;
        case 0x84: L_84: { int idx = code[pc], c = (int8_t)code[pc + 1]; pc += 2; locals[idx].i = (int32_t)((uint32_t)locals[idx].i + (uint32_t)c); NEXT; }
        // ---- conversiones ----
        case 0x85: L_85: { int64_t v = stk[sp - 1].i; stk[sp - 1].l = v; stk[sp].l = 0; sp++; NEXT; }
        case 0x86: L_86: { float v = (float)stk[sp - 1].i; ZHI(stk[sp - 1]); stk[sp - 1].f = v; NEXT; }
        case 0x87: L_87: { double v = (double)stk[sp - 1].i; stk[sp - 1].d = v; stk[sp].l = 0; sp++; NEXT; }
        case 0x88: L_88: { int32_t v = (int32_t)stk[sp - 2].l; ZHI(stk[sp - 2]); stk[sp - 2].i = v; sp--; NEXT; }
        case 0x89: L_89: { float v = (float)stk[sp - 2].l; ZHI(stk[sp - 2]); stk[sp - 2].f = v; sp--; NEXT; }
        case 0x8a: L_8a: { double v = (double)stk[sp - 2].l; stk[sp - 2].d = v; NEXT; }
        case 0x8b: L_8b: { int32_t v = d2i((double)stk[sp - 1].f); ZHI(stk[sp - 1]); stk[sp - 1].i = v; NEXT; }
        case 0x8c: L_8c: { int64_t v = d2l((double)stk[sp - 1].f); stk[sp - 1].l = v; stk[sp].l = 0; sp++; NEXT; }
        case 0x8d: L_8d: { double v = (double)stk[sp - 1].f; stk[sp - 1].d = v; stk[sp].l = 0; sp++; NEXT; }
        case 0x8e: L_8e: { int32_t v = d2i(stk[sp - 2].d); ZHI(stk[sp - 2]); stk[sp - 2].i = v; sp--; NEXT; }
        case 0x8f: L_8f: { int64_t v = d2l(stk[sp - 2].d); stk[sp - 2].l = v; NEXT; }
        case 0x90: L_90: { float v = (float)stk[sp - 2].d; ZHI(stk[sp - 2]); stk[sp - 2].f = v; sp--; NEXT; }
        case 0x91: L_91: stk[sp - 1].i = (int8_t)stk[sp - 1].i; NEXT;
        case 0x92: L_92: stk[sp - 1].i = (uint16_t)stk[sp - 1].i; NEXT;
        case 0x93: L_93: stk[sp - 1].i = (int16_t)stk[sp - 1].i; NEXT;
        // ---- comparaciones ----
        case 0x94: L_94: { int64_t b = stk[sp - 2].l, a = stk[sp - 4].l; sp -= 4; ZHI(stk[sp]); stk[sp++].i = a > b ? 1 : (a == b ? 0 : -1); NEXT; }
        case 0x95: L_95: case 0x96: L_96: { float b = stk[sp - 1].f, a = stk[sp - 2].f; sp -= 2; int r = a > b ? 1 : (a == b ? 0 : (a < b ? -1 : (code[ipc] == 0x96 ? 1 : -1))); ZHI(stk[sp]); stk[sp++].i = r; NEXT; }
        case 0x97: L_97: case 0x98: L_98: { double b = stk[sp - 2].d, a = stk[sp - 4].d; sp -= 4; int r = a > b ? 1 : (a == b ? 0 : (a < b ? -1 : (code[ipc] == 0x98 ? 1 : -1))); ZHI(stk[sp]); stk[sp++].i = r; NEXT; }
        case 0x99: L_99: IF1(v == 0) NEXT;
        case 0x9a: L_9a: IF1(v != 0) NEXT;
        case 0x9b: L_9b: IF1(v < 0) NEXT;
        case 0x9c: L_9c: IF1(v >= 0) NEXT;
        case 0x9d: L_9d: IF1(v > 0) NEXT;
        case 0x9e: L_9e: IF1(v <= 0) NEXT;
        case 0x9f: L_9f: IF2(a == b) NEXT;
        case 0xa0: L_a0: IF2(a != b) NEXT;
        case 0xa1: L_a1: IF2(a < b) NEXT;
        case 0xa2: L_a2: IF2(a >= b) NEXT;
        case 0xa3: L_a3: IF2(a > b) NEXT;
        case 0xa4: L_a4: IF2(a <= b) NEXT;
        case 0xa5: L_a5: { Object *b = stk[sp - 1].ref, *a = stk[sp - 2].ref; sp -= 2; pc = a == b ? ipc + S2(ipc + 1) : ipc + 3; BCHK(); NEXT; }
        case 0xa6: L_a6: { Object *b = stk[sp - 1].ref, *a = stk[sp - 2].ref; sp -= 2; pc = a != b ? ipc + S2(ipc + 1) : ipc + 3; BCHK(); NEXT; }
        case 0xa7: L_a7: pc = ipc + S2(ipc + 1); BCHK(); NEXT;
        case 0xa8: L_a8: ZHI(stk[sp]); stk[sp++].i = (int32_t)(ipc + 3); pc = ipc + S2(ipc + 1); NEXT;
        case 0xa9: L_a9: pc = (uint32_t)locals[code[pc]].i; NEXT;
        case 0xaa: L_aa: { uint32_t p = (ipc + 4) & ~3u; int32_t def = S4(p), lo = S4(p + 4), hi = S4(p + 8); int32_t key = stk[--sp].i;
            pc = ipc + ((key < lo || key > hi) ? def : S4(p + 12 + (key - lo) * 4)); break; }
        case 0xab: L_ab: { uint32_t p = (ipc + 4) & ~3u; int32_t def = S4(p), n = S4(p + 4); int32_t key = stk[--sp].i; int32_t off = def;
            for (int i = 0; i < n; ++i) if (S4(p + 8 + i * 8) == key) { off = S4(p + 12 + i * 8); break; }
            pc = ipc + off; break; }
        // ---- retornos ----
        case 0xac: L_ac: case 0xae: L_ae: case 0xb0: L_b0: r0 = stk[sp - 1]; nret = 1; goto do_return;
        case 0xad: L_ad: case 0xaf: L_af: r0 = stk[sp - 2]; nret = 2; goto do_return;
        case 0xb1: L_b1: nret = 0; goto do_return;
        // ---- campos ----
        case 0xb2: L_b2: case 0xb3: L_b3: { ++fx;
            Field *fl = (Field *)cls->cpCache[U2(pc)];
            if (!fl) fl = resolveFieldCp(cls, U2(pc));
            if (!fl) THROW("java/lang/NoSuchFieldError", cls->cf->cp[cls->cf->cp[U2(pc)].b].utf);
            pc += 2;
            NEED_INIT(fl->owner);
            Value &slot = fl->owner->statics[fl->slot];
            bool wide = fl->type == 'J' || fl->type == 'D', get = code[ipc] == 0xb2;
            if (!wide && fl->owner->state == INIT_DONE) quicken(cls, (uint8_t *)code + ipc, get ? 0xcb : 0xcc, U2(ipc + 1), (uintptr_t)&slot);
            if (get) { if (wide) PUSH2(slot); else stk[sp++] = slot; }
            else { if (wide) { sp -= 2; slot = stk[sp]; } else slot = stk[--sp]; }
            NEXT; }
        case 0xb4: L_b4: {
            Field *fl = (Field *)cls->cpCache[U2(pc)];
            if (!fl) fl = resolveFieldCp(cls, U2(pc));
            if (!fl) THROW("java/lang/NoSuchFieldError", "");
            pc += 2;
            if (fl->type != 'J' && fl->type != 'D') quicken(cls, (uint8_t *)code + ipc, 0xcd, U2(ipc + 1), (uintptr_t)fl->slot);
            Object *o = stk[--sp].ref; if (!o) NPE();
            Value v = ifields(o)[fl->slot];
            if (fl->type == 'J' || fl->type == 'D') PUSH2(v); else stk[sp++] = v;
            NEXT; }
        case 0xb5: L_b5: { ++fx;
            Field *fl = (Field *)cls->cpCache[U2(pc)];
            if (!fl) fl = resolveFieldCp(cls, U2(pc));
            if (!fl) THROW("java/lang/NoSuchFieldError", "");
            pc += 2;
            if (fl->type != 'J' && fl->type != 'D') quicken(cls, (uint8_t *)code + ipc, 0xce, U2(ipc + 1), (uintptr_t)fl->slot);
            Value v;
            if (fl->type == 'J' || fl->type == 'D') { sp -= 2; v = stk[sp]; } else v = stk[--sp];
            Object *o = stk[--sp].ref; if (!o) NPE();
            ifields(o)[fl->slot] = v;
            NEXT; }
        // ---- 1.4.4: códigos acelerados (se reescriben en el bytecode la primera vez que se ejecuta el acceso ya resuelto) ----
        // Evitan en cada ejecución: buscar el Field, comprobar la inicialización de la clase y mirar si es long/double.
        case 0xcb: L_cb: stk[sp++] = *(Value *)cls->qc[U2(pc)]; pc += 2; NEXT;                         // getstatic (1 palabra)
        case 0xcc: L_cc: ++fx; *(Value *)cls->qc[U2(pc)] = stk[--sp]; pc += 2; NEXT;                         // putstatic
        case 0xcd: L_cd: { Object *o = stk[sp - 1].ref; pc += 2; if (!o) NPE();                         // getfield
            stk[sp - 1] = ifields(o)[cls->qc[U2(ipc + 1)]]; NEXT; }
        case 0xce: L_ce: { ++fx; Object *o = stk[sp - 2].ref; pc += 2; if (!o) NPE();                         // putfield
            ifields(o)[cls->qc[U2(ipc + 1)]] = stk[sp - 1]; sp -= 2; NEXT; }
        // 1.4.5: operación propia de los parches por juego (patches.cpp): giro nativo de la pantalla de Plants vs Zombies
        case 0xcf: L_cf: { int rc = pvzRotate(*this, locals[0].ref);
            if (rc == 1) NPE();
            if (rc == 2) THROW("java/lang/ArrayIndexOutOfBoundsException", "giro");
            if (rc == 3) THROW("java/lang/VerifyError", "parche");
            NEXT; }
        // ---- invocaciones ----
        case 0xb6: L_b6: case 0xb7: L_b7: case 0xb8: L_b8: case 0xb9: L_b9: { ++fx;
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
            // 1.4.4: getters, setters y métodos vacíos se resuelven aquí mismo, sin crear marco ni copiar argumentos.
            // (Gameloft y casi todos los juegos llaman a millones de estos por segundo.)
            if (m->trivial != 0) {
                if (m->trivial < 0) classifyTrivial(m);
                if (m->trivial > 0 && !noQuick()) {
                    if (m->trivial == 3) NEXT;                                         // vacío: los argumentos ya se quitaron
                    Field *tf = (Field *)m->owner->cpCache[m->trivIdx];
                    if (tf && tf->type != 'J' && tf->type != 'D') {
                        if (m->trivial == 1) { stk[sp++] = ifields(args[0].ref)[tf->slot]; NEXT; }
                        if (m->trivial == 4) { ifields(args[0].ref)[tf->slot] = args[1]; NEXT; }
                        if (m->trivial == 2 && tf->owner->state == INIT_DONE) { stk[sp++] = tf->owner->statics[tf->slot]; NEXT; }
                    }
                }
            }
            f->sp = sp; f->pc = pc;
            if (!pushFrame(t, m, args, false)) goto do_throw;
            LOAD();
            if (t->state != T_RUNNABLE) return;
            BCHK();
            NEXT; }
        // ---- objetos y matrices ----
        case 0xbb: L_bb: {
            Class *c = resolveClassCp(cls, U2(pc));
            if (!c) THROW("java/lang/NoClassDefFoundError", cls->cf->cp[cls->cf->cp[U2(pc)].a].utf + " [" + lastError + "]");
            pc += 2;
            if (c->flags & (ACC_INTERFACE | ACC_ABSTRACT)) THROW("java/lang/InstantiationError", c->name);
            NEED_INIT(c);
            Object *o = newInstance(c); if (!o) THROW("java/lang/OutOfMemoryError", "");
            ZHI(stk[sp]); stk[sp++].ref = o;
            NEXT; }
        case 0xbc: L_bc: {
            int atype = code[pc++]; int n = stk[sp - 1].i;
            if (n < 0) THROW("java/lang/NegativeArraySizeException", std::to_string(n));
            static const char types[] = {0, 0, 0, 0, 'Z', 'C', 'F', 'D', 'B', 'S', 'I', 'J'};
            Array *a = newPrimArray(types[atype], n); if (!a) THROW("java/lang/OutOfMemoryError", "");
            ZHI(stk[sp - 1]); stk[sp - 1].ref = a;
            NEXT; }
        case 0xbd: L_bd: {
            Class *ec = resolveClassCp(cls, U2(pc));
            if (!ec) THROW("java/lang/NoClassDefFoundError", "[" + lastError + "]");
            pc += 2;
            int n = stk[sp - 1].i;
            if (n < 0) THROW("java/lang/NegativeArraySizeException", std::to_string(n));
            Class *ac = arrayClass(ec->isArray ? "[" + ec->name : "[L" + ec->name + ";");
            Array *a = newArray(ac, n); if (!a) THROW("java/lang/OutOfMemoryError", "");
            ZHI(stk[sp - 1]); stk[sp - 1].ref = a;
            break; }
        case 0xbe: L_be: { Array *a = (Array *)stk[sp - 1].ref; if (!a) NPE(); ZHI(stk[sp - 1]); stk[sp - 1].i = a->length; NEXT; }
        case 0xbf: L_bf: { Object *e = stk[--sp].ref; if (!e) NPE(); t->exc = e; goto do_throw; }
        case 0xc0: L_c0: {
            Class *c = resolveClassCp(cls, U2(pc)); pc += 2;
            if (!c) THROW("java/lang/NoClassDefFoundError", "[" + lastError + "]");
            Object *o = stk[sp - 1].ref;
            if (o && !isAssignable(o->cls, c)) THROW("java/lang/ClassCastException", o->cls->name);
            break; }
        case 0xc1: L_c1: {
            Class *c = resolveClassCp(cls, U2(pc)); pc += 2;
            if (!c) THROW("java/lang/NoClassDefFoundError", "[" + lastError + "]");
            Object *o = stk[sp - 1].ref;
            bool r = o && isAssignable(o->cls, c);
            ZHI(stk[sp - 1]); stk[sp - 1].i = r ? 1 : 0;
            break; }
        case 0xc2: L_c2: {
            Object *o = stk[--sp].ref; if (!o) NPE();
            if (!monitorEnter(t, o, 1)) { SAVE(); return; }   // bloqueado: el planificador lo adquiere al despertar
            break; }
        case 0xc3: L_c3: {
            Object *o = stk[--sp].ref; if (!o) NPE();
            if (!monitorExit(t, o)) THROW("java/lang/IllegalMonitorStateException", "");
            break; }
        case 0xc4: L_c4: {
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
        case 0xc5: L_c5: {
            Class *ac = resolveClassCp(cls, U2(pc)); int dims = code[pc + 2]; pc += 3;
            if (!ac) THROW("java/lang/NoClassDefFoundError", "[" + lastError + "]");
            int counts[16];
            for (int i = dims - 1; i >= 0; --i) { counts[i] = stk[--sp].i; if (counts[i] < 0) THROW("java/lang/NegativeArraySizeException", ""); }
            Object *o = makeMulti(*this, ac, counts, dims); if (!o) THROW("java/lang/OutOfMemoryError", "");
            ZHI(stk[sp]); stk[sp++].ref = o;
            NEXT; }
        case 0xc6: L_c6: { Object *o = stk[--sp].ref; pc = !o ? ipc + S2(ipc + 1) : ipc + 3; BCHK(); NEXT; }
        case 0xc7: L_c7: { Object *o = stk[--sp].ref; pc = o ? ipc + S2(ipc + 1) : ipc + 3; BCHK(); NEXT; }
        case 0xc8: L_c8: pc = ipc + S4(ipc + 1); BCHK(); NEXT;
        case 0xc9: L_c9: ZHI(stk[sp]); stk[sp++].i = (int32_t)(ipc + 5); pc = ipc + S4(ipc + 1); NEXT;
        default: L_bad: THROW("java/lang/VerifyError", "opcode no soportado " + std::to_string(code[ipc]));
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
                if (match) { sp = 0; ZHI(stk[0]); stk[0].ref = exc; sp = 1; pc = e.handler; handled = true; break; }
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
