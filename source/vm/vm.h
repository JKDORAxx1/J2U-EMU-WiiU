// Máquina virtual Java (subconjunto CLDC 1.1 / JVM 1.x) para J2ME Wii U.
// - Intérprete de bytecode sin recursión C++ (hilos "verdes" planificados por la propia VM)
// - GC mark&sweep; las pilas se escanean de forma conservadora, los campos de forma precisa
// - Librería base (java.lang, java.util, java.io, ...) escrita en Java e incrustada (cldc.bin)
#pragma once
#include <algorithm>
#include <atomic>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include "classfile.h"
#include "../jar.h"

struct VM; struct Class; struct Object; struct Thread; struct Method;

union Value { int32_t i; float f; int64_t l; double d; Object *ref; };

enum { OF_MARK = 1, OF_ARRAY = 2,
       // 1.4.4: clasificación del alfa de los píxeles de una imagen inmutable (se calcula una vez, en el primer dibujo)
       OF_ALPHA_KNOWN = 4, OF_ALPHA_OPAQUE = 8, OF_ALPHA_BINARY = 16 };
struct Object { Class *cls; uint32_t flags; int32_t hash; };
// etype: 'Z','B','C','S','I','J','F','D' o 'L' (referencias, incluidas otras matrices)
struct Array : Object { int32_t length; int32_t etype; };

inline Value *ifields(Object *o) { return (Value *)((uint8_t *)o + ((sizeof(Object) + 7) & ~(size_t)7)); }
inline uint8_t *adata(Array *a) { return (uint8_t *)a + ((sizeof(Array) + 7) & ~(size_t)7); }
inline bool isArrayObj(const Object *o) { return o->flags & OF_ARRAY; }

enum {
    ACC_PUBLIC = 0x1, ACC_PRIVATE = 0x2, ACC_PROTECTED = 0x4, ACC_STATIC = 0x8, ACC_FINAL = 0x10,
    ACC_SYNCHRONIZED = 0x20, ACC_NATIVE = 0x100, ACC_INTERFACE = 0x200, ACC_ABSTRACT = 0x400
};

typedef void (*NativeFn)(VM &, Thread &, Value *args, Value *ret);

struct Field { std::string name, desc; uint16_t flags = 0; int slot = 0; char type = 'I'; Class *owner = nullptr; };

struct Method {
    Class *owner = nullptr;
    std::string name, desc;
    uint16_t flags = 0, maxStack = 0, maxLocals = 0;
    std::vector<uint8_t> code;
    std::vector<ExcEntry> exc;
    int argSlots = 0;       // incluye "this" si no es estático; long/double = 2
    char ret = 'V';
    NativeFn native = nullptr;
    Class *icCls = nullptr;        // caché en línea de invokevirtual/invokeinterface (último receptor)
    Method *icTgt = nullptr;
    // 1.4.4: métodos triviales que se ejecutan sin crear marco (-1 sin clasificar, 0 normal, 1 getter de campo,
    // 2 getter static, 3 vacío, 4 setter de campo). trivIdx = índice del pool del campo.
    int8_t trivial = -1;
    uint16_t trivIdx = 0;
};

enum InitState { INIT_NONE, INIT_RUNNING, INIT_DONE };

struct Class {
    std::string name;
    Class *super = nullptr;
    std::vector<Class *> interfaces;
    uint16_t flags = 0;
    std::unique_ptr<ClassFile> cf;
    std::vector<Field> fields;
    std::vector<Method *> methods;
    std::unordered_map<std::string, Method *> mmap;       // "nombre(desc)" -> método declarado aquí
    int instSlots = 0;
    std::vector<int> refSlots;                            // slots de instancia que son referencias (heredados incluidos)
    std::vector<Value> statics;
    std::vector<int> staticRefSlots;
    InitState state = INIT_NONE;
    Thread *initThread = nullptr;
    Object *mirror = nullptr;
    int id = 0;
    bool isArray = false;
    char elemType = 0;                                    // matrices: 'L' o primitivo
    Class *elemClass = nullptr;                           // matrices de referencias
    std::unordered_map<Method *, Method *> vcache;
    std::vector<void *> cpCache;                          // entradas del pool ya resueltas
    std::vector<uintptr_t> qc;                            // 1.4.4: códigos acelerados (0xcb-0xce): dirección del static o slot del campo
    bool isInterface() const { return flags & ACC_INTERFACE; }
};

struct Frame {
    Method *m;
    Value *locals, *stk;
    uint32_t pc;
    int sp;
    Class *initOf;      // si es un <clinit>, clase que se marca inicializada al volver
    Object *monObj;     // monitor a liberar al volver (métodos synchronized)
    bool discardRet;    // llamada iniciada desde C++: el valor devuelto se descarta
};

enum ThreadState { T_RUNNABLE, T_SLEEPING, T_WAITING, T_BLOCKED_MON, T_BLOCKED_INIT, T_DEAD };

struct Thread {
    int id = 0;
    std::vector<Frame> frames;
    std::vector<Value> mem;
    int state = T_RUNNABLE;
    int64_t wakeAt = 0;             // 0 = sin límite
    Object *waitObj = nullptr;
    int monCount = 1;               // reentradas a recuperar al adquirir el monitor
    Class *waitClass = nullptr;
    bool yieldReq = false;
    uint32_t lastFx = 1;            // 1.4.6: efectos visibles (escrituras en heap, invocaciones) del último turno; 0 = el turno fue una espera activa
    int spin = 0;                   // turnos seguidos agotados sin efectos
    Object *exc = nullptr;          // excepción pendiente
    Object *javaObj = nullptr;      // java.lang.Thread asociado
    bool interruptReq = false;
    uint64_t waitSeq = 0;
    bool daemon = false;
    Method *pendM = nullptr;        // llamada diferida pedida por un nativo (se apila tras devolver el valor)
    Value pendArgs[4];
    std::vector<Method *> trace;    // métodos desenrollados por la excepción en curso (para depurar)
};

struct Monitor { Thread *owner = nullptr; int count = 0; };

struct VM {
    VM();
    ~VM();

    // ---- configuración ----
    std::vector<std::shared_ptr<Jar>> jars;                // [0] = librería base, el resto = el juego
    std::unordered_map<std::string, NativeFn> natives;     // "clase.nombre(desc)"
    std::function<void(const std::string &, bool isErr)> output;   // System.out / System.err
    std::function<bool(const std::string &, std::vector<uint8_t> &)> resourceLoader; // getResourceAsStream
    std::function<void(const std::string &, std::vector<uint8_t> &)> classPatcher;   // 1.4.5: parches por juego sobre los bytes de cada clase
    std::map<std::string, std::string> props;              // System.getProperty
    void *host = nullptr;                                  // datos del anfitrión para los nativos (lcdui, ...)
    size_t gcThreshold = 24u << 20;
    int maxFrames = 1500;
    int stackSlots = 24 * 1024;

    // ---- clases ----
    Class *loadClass(const std::string &name);
    Class *arrayClass(const std::string &name);            // "[I", "[Ljava/lang/String;", ...
    bool isAssignable(Class *from, Class *to);
    Method *findMethod(Class *c, const std::string &name, const std::string &desc);
    Method *findVirtual(Class *rt, Method *decl);
    Field *findField(Class *c, const std::string &name, const std::string &desc);
    Field *fieldByName(Class *c, const std::string &name);
    Class *resolveClassCp(Class *from, int idx);
    Class *classFromMirror(Object *mirror);
    Object *classMirror(Class *c);

    // ---- objetos ----
    Object *newInstance(Class *c);
    Array *newArray(Class *arrCls, int len);
    Array *newPrimArray(char etype, int len);
    Object *newString(const std::u16string &s);
    Object *newStringUtf8(const std::string &s);
    Object *intern(const std::u16string &s);
    std::u16string toU16(Object *s);
    std::string toUtf8(Object *s);
    void throwNew(Thread &t, const char *cls, const std::string &msg = "");

    // ---- ejecución ----
    Thread *newThread(Object *javaObj = nullptr);
    bool pushFrame(Thread *t, Method *m, const Value *args, bool discardRet);
    void run(Thread *t, int budget);
    void wakeThreads();
    bool tick(int budgetPerThread);                        // false = no queda ningún hilo no-daemon vivo
    bool anyRunnable();
    int64_t nowMs();
    std::atomic<int> pausedMs{0};                          // ms totales en pausa (menú en juego): se restan de los relojes del juego (32 bits: la Wii U no tiene atómicos de 64)
    int64_t nextWakeMs();                                  // para dormir en el bucle principal (-1 = nada)
    void collect();
    bool ensureInit(Thread *t, Class *c);                  // true si ya está lista
    bool monitorEnter(Thread *t, Object *o, int count = 1);
    bool monitorExit(Thread *t, Object *o);
    Thread *currentThread = nullptr;
    std::vector<Thread *> threads;

    // ---- arranque ----
    bool boot();                                           // carga las clases base; llamar tras añadir la librería
    Thread *spawnStatic(const std::string &cls, const std::string &name, const std::string &desc, const std::vector<Value> &args);
    // Crea un hilo que construye `cls` (constructor sin argumentos) y llama a method()V
    Thread *spawnObjectCall(const std::string &cls, const std::string &method, Object **outObj = nullptr);
    std::string lastError;
    bool exitRequested = false;
    int exitCode = 0;

    // ---- internos ----
    std::unordered_map<std::string, Class *> classes;
    std::vector<Class *> classList;
    std::vector<Object *> heap;
    std::vector<Object *> sortedHeap;                      // candidatos conservadores durante collect()
    uint64_t spinSleeps = 0;                                // esperas activas frenadas (diagnóstico)
    size_t allocBytes = 0;
    size_t liveAfterGc = 0;                                 // bytes vivos tras la última recolección
    // System.gc()/Runtime.gc() es solo una sugerencia en Java. Los juegos de Gameloft lo llaman muchísimo (cargas, cambios de
    // escena e incluso por fotograma); cada llamada era una recolección completa = tirones. Ahora solo se recolecta si desde la
    // última vez se asignaron al menos 1 MB (o 1/8 de lo vivo): misma memoria libre real, sin parones inútiles.
    void gcHint() { size_t grown = allocBytes > liveAfterGc ? allocBytes - liveAfterGc : 0; if (grown >= std::max<size_t>(1u << 20, liveAfterGc / 8)) gcRequested = true; }
    bool gcRequested = false;
    uint64_t statClock = 0, statSleep = 0;                  // lecturas de reloj y Thread.sleep(>=8 ms) del juego (detección de ritmo)
    uint64_t gcCount = 0; double gcMs = 0;                 // diagnóstico: recolecciones y tiempo total
    std::map<std::u16string, Object *> interned;
    std::unordered_map<Object *, Monitor> monitors;
    std::unordered_map<Class *, Object *> mirrors;
    uint64_t waitCounter = 0;
    int nextThreadId = 1;
    int64_t startTicks = 0;

    Class *clsObject = nullptr, *clsString = nullptr, *clsClass = nullptr, *clsThread = nullptr, *clsThrowable = nullptr;
    int strValueSlot = -1, throwMsgSlot = -1, classHandleSlot = -1, threadAliveSlot = -1;
    int32_t hashCounter = 0x1234567;

    Object *allocRaw(size_t bytes, Class *c, bool arr);
    void link(Class *c);
    void mark(Object *o, std::vector<Object *> &work);
    void markValue(Value v, std::vector<Object *> &work);
    void releaseFrame(Thread *t, Frame &f, bool normal);
    bool readClassBytes(const std::string &name, std::vector<uint8_t> &out);
    Method *resolveMethodCp(Class *from, int idx);
    Field *resolveFieldCp(Class *from, int idx);
    void terminateThread(Thread *t);
    void printUncaught(Thread *t);
    std::string stackTraceString(Object *exc);
};

// Utilidades de descriptor
int descArgSlots(const std::string &desc, bool isStatic);
char descRet(const std::string &desc);
void registerNatives(VM &vm);
