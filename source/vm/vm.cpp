#include "vm.h"
#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <cstring>

// ----------------------------------------------------------------------------- descriptores
int descArgSlots(const std::string &d, bool isStatic) {
    int n = isStatic ? 0 : 1;
    size_t i = 1;
    while (i < d.size() && d[i] != ')') {
        char c = d[i];
        if (c == 'J' || c == 'D') { n += 2; i++; }
        else if (c == 'L') { n++; i = d.find(';', i) + 1; }
        else if (c == '[') {
            while (d[i] == '[') i++;
            if (d[i] == 'L') i = d.find(';', i) + 1; else i++;
            n++;
        } else { n++; i++; }
    }
    return n;
}
char descRet(const std::string &d) {
    size_t p = d.find(')');
    return p == std::string::npos ? 'V' : d[p + 1];
}
static char refType(const std::string &desc) { char c = desc[0]; return c == '[' ? 'L' : c; }
static std::string mkey(const std::string &n, const std::string &d) { return n + d; }

static size_t elemSize(int et) {
    switch (et) { case 'Z': case 'B': return 1; case 'C': case 'S': return 2; case 'I': case 'F': return 4; case 'J': case 'D': return 8; default: return sizeof(void *); }
}
static size_t objSize(Object *o) {
    if (isArrayObj(o)) { Array *a = (Array *)o; return ((sizeof(Array) + 7) & ~(size_t)7) + (size_t)a->length * elemSize(a->etype); }
    return ((sizeof(Object) + 7) & ~(size_t)7) + (size_t)o->cls->instSlots * sizeof(Value);
}

// ----------------------------------------------------------------------------- construcción
VM::VM() {
    heap.reserve(1 << 16);
    startTicks = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
    registerNatives(*this);
    props["microedition.platform"] = "J2ME Wii U";
    props["microedition.encoding"] = "ISO-8859-1";
    props["microedition.configuration"] = "CLDC-1.1";
    props["microedition.profiles"] = "MIDP-2.0";
    props["microedition.locale"] = "en-US";
    props["microedition.hostname"] = "localhost";
    props["file.separator"] = "/";
    props["line.separator"] = "\n";
}

VM::~VM() {
    for (Object *o : heap) free(o);
    for (Thread *t : threads) delete t;
    for (Class *c : classList) {
        for (Method *m : c->methods) delete m;
        delete c;
    }
}

int64_t VM::nowMs() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count() - startTicks - (int64_t)pausedMs.load();
}

bool VM::boot() {
    clsObject = loadClass("java/lang/Object");
    clsClass = loadClass("java/lang/Class");
    clsString = loadClass("java/lang/String");
    clsThread = loadClass("java/lang/Thread");
    clsThrowable = loadClass("java/lang/Throwable");
    if (!clsObject || !clsClass || !clsString || !clsThread || !clsThrowable) { lastError = "faltan clases base de la librería CLDC"; return false; }
    Field *f;
    if (!(f = fieldByName(clsString, "value"))) { lastError = "String.value"; return false; }
    strValueSlot = f->slot;
    if (!(f = fieldByName(clsThrowable, "message"))) { lastError = "Throwable.message"; return false; }
    throwMsgSlot = f->slot;
    if (!(f = fieldByName(clsClass, "handle"))) { lastError = "Class.handle"; return false; }
    classHandleSlot = f->slot;
    if (!(f = fieldByName(clsThread, "alive"))) { lastError = "Thread.alive"; return false; }
    threadAliveSlot = f->slot;
    return true;
}

// ----------------------------------------------------------------------------- carga de clases
bool VM::readClassBytes(const std::string &name, std::vector<uint8_t> &out) {
    std::string path = name + ".class";
    for (auto &j : jars)
        if (j->has(path) && j->read(path, out)) return true;
    return false;
}

Class *VM::loadClass(const std::string &name) {
    auto it = classes.find(name);
    if (it != classes.end()) return it->second;
    if (!name.empty() && name[0] == '[') return arrayClass(name);

    std::vector<uint8_t> bytes;
    if (!readClassBytes(name, bytes)) { lastError = "clase no encontrada: " + name; return nullptr; }
    if (classPatcher) classPatcher(name, bytes);
    std::unique_ptr<ClassFile> cf(new ClassFile());
    std::string err;
    if (!parseClassFile(bytes.data(), bytes.size(), *cf, err)) { lastError = "clase inválida " + name + ": " + err; return nullptr; }
    if (cf->name != name) { lastError = "nombre de clase no coincide: " + name + " / " + cf->name; return nullptr; }

    Class *c = new Class();
    c->name = name;
    c->flags = cf->flags;
    c->id = (int)classList.size();
    classList.push_back(c);
    classes[name] = c;
    c->cf = std::move(cf);

    if (!c->cf->superName.empty()) {
        c->super = loadClass(c->cf->superName);
        if (!c->super) { classes.erase(name); return nullptr; }
    }
    for (auto &in : c->cf->interfaces) {
        Class *ic = loadClass(in);
        if (!ic) { classes.erase(name); return nullptr; }
        c->interfaces.push_back(ic);
    }
    link(c);
    return c;
}

void VM::link(Class *c) {
    ClassFile &cf = *c->cf;
    c->instSlots = c->super ? c->super->instSlots : 0;
    if (c->super) c->refSlots = c->super->refSlots;
    for (auto &fi : cf.fields) {
        Field f;
        f.name = fi.name; f.desc = fi.desc; f.flags = fi.flags; f.type = refType(fi.desc); f.owner = c;
        if (fi.flags & ACC_STATIC) {
            f.slot = (int)c->statics.size();
            Value z; z.l = 0;
            c->statics.push_back(z);
            if (f.type == 'L') c->staticRefSlots.push_back(f.slot);
        } else {
            f.slot = c->instSlots++;
            if (f.type == 'L') c->refSlots.push_back(f.slot);
        }
        c->fields.push_back(f);
    }
    for (auto &mi : cf.methods) {
        Method *m = new Method();
        m->owner = c; m->name = mi.name; m->desc = mi.desc; m->flags = mi.flags;
        m->maxStack = mi.maxStack; m->maxLocals = mi.maxLocals;
        m->code = mi.code; m->exc = mi.exc;
        m->argSlots = descArgSlots(mi.desc, mi.flags & ACC_STATIC);
        m->ret = descRet(mi.desc);
        if (mi.flags & ACC_NATIVE) {
            auto it = natives.find(c->name + "." + mi.name + mi.desc);
            if (it != natives.end()) m->native = it->second;
        }
        c->methods.push_back(m);
        c->mmap[mkey(m->name, m->desc)] = m;
    }
    c->cpCache.assign(cf.cp.size(), nullptr);
}

Class *VM::arrayClass(const std::string &name) {
    auto it = classes.find(name);
    if (it != classes.end()) return it->second;
    Class *c = new Class();
    c->name = name; c->isArray = true; c->flags = ACC_PUBLIC | ACC_FINAL;
    c->super = clsObject ? clsObject : loadClass("java/lang/Object");
    c->state = INIT_DONE;
    c->id = (int)classList.size();
    char e = name.size() > 1 ? name[1] : 'L';
    if (e == 'L' || e == '[') {
        c->elemType = 'L';
        c->elemClass = loadClass(e == 'L' ? name.substr(2, name.size() - 3) : name.substr(1));
        if (!c->elemClass) { delete c; return nullptr; }
    } else c->elemType = e;
    classList.push_back(c);
    classes[name] = c;
    return c;
}

static bool implementsIface(Class *c, Class *iface) {
    for (Class *k = c; k; k = k->super)
        for (Class *i : k->interfaces)
            if (i == iface || implementsIface(i, iface)) return true;
    return false;
}

bool VM::isAssignable(Class *from, Class *to) {
    if (from == to || to == clsObject) return true;
    if (from->isArray) {
        if (!to->isArray) return false;
        if (from->elemType != 'L' || to->elemType != 'L') return from->elemType == to->elemType;
        return isAssignable(from->elemClass, to->elemClass);
    }
    if (to->isInterface()) return implementsIface(from, to) || from == to;
    for (Class *k = from; k; k = k->super) if (k == to) return true;
    return false;
}

Method *VM::findMethod(Class *c, const std::string &name, const std::string &desc) {
    std::string key = mkey(name, desc);
    for (Class *k = c; k; k = k->super) {
        auto it = k->mmap.find(key);
        if (it != k->mmap.end()) return it->second;
    }
    // interfaces (métodos abstractos o estáticos heredados)
    std::vector<Class *> work;
    for (Class *k = c; k; k = k->super) for (Class *i : k->interfaces) work.push_back(i);
    for (size_t i = 0; i < work.size(); ++i) {
        auto it = work[i]->mmap.find(key);
        if (it != work[i]->mmap.end()) return it->second;
        for (Class *s : work[i]->interfaces) work.push_back(s);
    }
    return nullptr;
}

Method *VM::findVirtual(Class *rt, Method *decl) {
    if (decl->flags & ACC_PRIVATE) return decl;
    auto it = rt->vcache.find(decl);
    if (it != rt->vcache.end()) return it->second;
    std::string key = mkey(decl->name, decl->desc);
    Method *found = nullptr;
    for (Class *k = rt; k && !found; k = k->super) {
        auto f = k->mmap.find(key);
        if (f != k->mmap.end() && !(f->second->flags & ACC_ABSTRACT)) found = f->second;
    }
    rt->vcache[decl] = found;
    return found;
}

Field *VM::findField(Class *c, const std::string &name, const std::string &desc) {
    for (Class *k = c; k; k = k->super) {
        for (auto &f : k->fields) if (f.name == name && f.desc == desc) return &f;
        std::vector<Class *> work(k->interfaces.begin(), k->interfaces.end());
        for (size_t i = 0; i < work.size(); ++i) {
            for (auto &f : work[i]->fields) if (f.name == name && f.desc == desc) return &f;
            for (Class *s : work[i]->interfaces) work.push_back(s);
        }
    }
    return nullptr;
}

Field *VM::fieldByName(Class *c, const std::string &name) {
    for (Class *k = c; k; k = k->super) for (auto &f : k->fields) if (f.name == name) return &f;
    return nullptr;
}

Class *VM::resolveClassCp(Class *from, int idx) {
    if (from->cpCache[idx]) return (Class *)from->cpCache[idx];
    const CpEntry &e = from->cf->cp[idx];
    Class *c = loadClass(from->cf->cp[e.a].utf);
    from->cpCache[idx] = c;
    return c;
}

Method *VM::resolveMethodCp(Class *from, int idx) {
    if (from->cpCache[idx]) return (Method *)from->cpCache[idx];
    const CpEntry &e = from->cf->cp[idx];
    Class *c = resolveClassCp(from, e.a);
    if (!c) return nullptr;
    const CpEntry &nt = from->cf->cp[e.b];
    Method *m = findMethod(c, from->cf->cp[nt.a].utf, from->cf->cp[nt.b].utf);
    if (!m && c->isArray) m = findMethod(clsObject, from->cf->cp[nt.a].utf, from->cf->cp[nt.b].utf);
    from->cpCache[idx] = m;
    return m;
}

Field *VM::resolveFieldCp(Class *from, int idx) {
    if (from->cpCache[idx]) return (Field *)from->cpCache[idx];
    const CpEntry &e = from->cf->cp[idx];
    Class *c = resolveClassCp(from, e.a);
    if (!c) return nullptr;
    const CpEntry &nt = from->cf->cp[e.b];
    Field *f = findField(c, from->cf->cp[nt.a].utf, from->cf->cp[nt.b].utf);
    from->cpCache[idx] = f;
    return f;
}

Object *VM::classMirror(Class *c) {
    auto it = mirrors.find(c);
    if (it != mirrors.end()) return it->second;
    Object *o = newInstance(clsClass);
    ifields(o)[classHandleSlot].i = c->id;
    mirrors[c] = o;
    return o;
}
Class *VM::classFromMirror(Object *m) { return classList[ifields(m)[classHandleSlot].i]; }

// ----------------------------------------------------------------------------- memoria
Object *VM::allocRaw(size_t bytes, Class *c, bool arr) {
    Object *o = (Object *)calloc(1, bytes);
    if (!o) return nullptr;
    o->cls = c;
    o->flags = arr ? OF_ARRAY : 0;
    heap.push_back(o);
    allocBytes += bytes;
    if (allocBytes > gcThreshold) gcRequested = true;
    return o;
}

Object *VM::newInstance(Class *c) {
    return allocRaw(((sizeof(Object) + 7) & ~(size_t)7) + (size_t)c->instSlots * sizeof(Value), c, false);
}

Array *VM::newArray(Class *arrCls, int len) {
    size_t bytes = ((sizeof(Array) + 7) & ~(size_t)7) + (size_t)len * elemSize(arrCls->elemType);
    Array *a = (Array *)allocRaw(bytes, arrCls, true);
    if (a) { a->length = len; a->etype = arrCls->elemType; }
    return a;
}

Array *VM::newPrimArray(char et, int len) { return newArray(arrayClass(std::string("[") + et), len); }

Object *VM::newString(const std::u16string &s) {
    Array *arr = newPrimArray('C', (int)s.size());
    if (!arr) return nullptr;
    if (!s.empty()) memcpy(adata(arr), s.data(), s.size() * 2);
    Object *o = newInstance(clsString);
    if (!o) return nullptr;
    ifields(o)[strValueSlot].ref = arr;
    return o;
}

static std::u16string utf8ToU16(const std::string &s) {
    std::u16string r;
    size_t i = 0, n = s.size();
    while (i < n) {
        uint8_t c = s[i];
        uint32_t cp; int len;
        if (c < 0x80) { cp = c; len = 1; }
        else if ((c & 0xE0) == 0xC0 && i + 1 < n) { cp = ((c & 0x1F) << 6) | (s[i + 1] & 0x3F); len = 2; }
        else if ((c & 0xF0) == 0xE0 && i + 2 < n) { cp = ((c & 0x0F) << 12) | ((s[i + 1] & 0x3F) << 6) | (s[i + 2] & 0x3F); len = 3; }
        else if ((c & 0xF8) == 0xF0 && i + 3 < n) { cp = ((c & 7) << 18) | ((s[i + 1] & 0x3F) << 12) | ((s[i + 2] & 0x3F) << 6) | (s[i + 3] & 0x3F); len = 4; }
        else { cp = c; len = 1; }
        i += len;
        if (cp >= 0x10000) { cp -= 0x10000; r += (char16_t)(0xD800 + (cp >> 10)); r += (char16_t)(0xDC00 + (cp & 0x3FF)); }
        else r += (char16_t)cp;
    }
    return r;
}

Object *VM::newStringUtf8(const std::string &s) { return newString(utf8ToU16(s)); }

Object *VM::intern(const std::u16string &s) {
    auto it = interned.find(s);
    if (it != interned.end()) return it->second;
    Object *o = newString(s);
    if (o) interned[s] = o;
    return o;
}

std::u16string VM::toU16(Object *s) {
    if (!s) return u"null";
    Array *a = (Array *)ifields(s)[strValueSlot].ref;
    if (!a) return std::u16string();
    return std::u16string((const char16_t *)adata(a), a->length);
}

std::string VM::toUtf8(Object *s) {
    std::u16string u = toU16(s);
    std::string r;
    for (size_t i = 0; i < u.size(); ++i) {
        uint32_t c = u[i];
        if (c >= 0xD800 && c < 0xDC00 && i + 1 < u.size() && u[i + 1] >= 0xDC00 && u[i + 1] < 0xE000) {
            c = 0x10000 + ((c - 0xD800) << 10) + (u[i + 1] - 0xDC00); ++i;
        }
        if (c < 0x80) r += (char)c;
        else if (c < 0x800) { r += (char)(0xC0 | (c >> 6)); r += (char)(0x80 | (c & 0x3F)); }
        else if (c < 0x10000) { r += (char)(0xE0 | (c >> 12)); r += (char)(0x80 | ((c >> 6) & 0x3F)); r += (char)(0x80 | (c & 0x3F)); }
        else { r += (char)(0xF0 | (c >> 18)); r += (char)(0x80 | ((c >> 12) & 0x3F)); r += (char)(0x80 | ((c >> 6) & 0x3F)); r += (char)(0x80 | (c & 0x3F)); }
    }
    return r;
}

void VM::throwNew(Thread &t, const char *cls, const std::string &msg) {
    Class *c = loadClass(cls);
    if (!c) c = loadClass("java/lang/Error");
    if (!c) { t.exc = nullptr; return; }
    Object *o = newInstance(c);
    if (!o) return;
    if (!msg.empty()) ifields(o)[throwMsgSlot].ref = newStringUtf8(msg);
    t.exc = o;
    static const bool tr = getenv("J2ME_THROWTRACE") != nullptr;   // depuración: pila Java en el momento de crear la excepción
    if (tr) {
        std::string s = std::string("[throw] ") + cls + (msg.empty() ? "" : ": " + msg) + "\n";
        int n = 0;
        for (size_t i = t.frames.size(); i-- > 0 && n < 12; ++n) s += "    at " + t.frames[i].m->owner->name + "." + t.frames[i].m->name + t.frames[i].m->desc + " pc=" + std::to_string(t.frames[i].pc) + "\n";
        fputs(s.c_str(), stderr);
    }
}

// ----------------------------------------------------------------------------- monitores
bool VM::monitorEnter(Thread *t, Object *o, int count) {
    Monitor &m = monitors[o];
    if (!m.owner || m.owner == t) { m.owner = t; m.count += count; return true; }
    t->state = T_BLOCKED_MON; t->waitObj = o; t->monCount = count;
    return false;
}

bool VM::monitorExit(Thread *t, Object *o) {
    auto it = monitors.find(o);
    if (it == monitors.end() || it->second.owner != t) return false;
    if (--it->second.count <= 0) monitors.erase(it);
    return true;
}

// ----------------------------------------------------------------------------- hilos y marcos
Thread *VM::newThread(Object *javaObj) {
    Thread *t = new Thread();
    t->id = nextThreadId++;
    t->mem.assign(stackSlots, Value{});
    t->frames.reserve(maxFrames + 16);      // los punteros a Frame deben ser estables
    t->javaObj = javaObj;
    threads.push_back(t);
    return t;
}

bool VM::pushFrame(Thread *t, Method *m, const Value *args, bool discardRet) {
    Value *base;
    if (t->frames.empty()) base = t->mem.data();
    else { Frame &top = t->frames.back(); base = top.stk + top.sp; }
    Value *end = t->mem.data() + t->mem.size();
    if (base + m->maxLocals + m->maxStack + 8 > end || (int)t->frames.size() >= maxFrames || m->argSlots > m->maxLocals) {
        throwNew(*t, "java/lang/StackOverflowError");
        return false;
    }
    if (args != base && m->argSlots) memmove(base, args, m->argSlots * sizeof(Value));
    for (int i = m->argSlots; i < m->maxLocals; ++i) base[i].l = 0;
    Frame f;
    f.m = m; f.locals = base; f.stk = base + m->maxLocals; f.pc = 0; f.sp = 0;
    f.initOf = nullptr; f.monObj = nullptr; f.discardRet = discardRet;
    if (m->flags & ACC_SYNCHRONIZED) {
        f.monObj = (m->flags & ACC_STATIC) ? classMirror(m->owner) : base[0].ref;
        if (f.monObj) monitorEnter(t, f.monObj, 1);   // si está ocupado, el hilo queda BLOCKED_MON
    }
    t->frames.push_back(f);
    return true;
}

void VM::releaseFrame(Thread *t, Frame &f, bool normal) {
    (void)normal;
    if (f.monObj) monitorExit(t, f.monObj);
    if (f.initOf) { f.initOf->state = INIT_DONE; f.initOf->initThread = nullptr; }
}

bool VM::ensureInit(Thread *t, Class *c) {
    if (c->state == INIT_DONE) return true;
    if (c->state == INIT_RUNNING) {
        if (c->initThread == t) return true;
        t->state = T_BLOCKED_INIT; t->waitClass = c;
        return false;
    }
    // aplicar ConstantValue de los campos estáticos
    for (auto &fi : c->cf->fields) {
        if (!(fi.flags & ACC_STATIC) || !fi.constIdx) continue;
        Field *f = nullptr;
        for (auto &x : c->fields) if (x.name == fi.name) f = &x;
        if (!f) continue;
        const CpEntry &e = c->cf->cp[fi.constIdx];
        Value &v = c->statics[f->slot];
        v.l = 0;
        switch (e.tag) {
            case CP_INT: v.i = e.i; break;
            case CP_FLOAT: v.f = e.f; break;
            case CP_LONG: v.l = e.l; break;
            case CP_DOUBLE: v.d = e.d; break;
            case CP_STRING: v.ref = intern(mutf8ToU16(c->cf->cp[e.a].utf)); break;
        }
    }
    Method *ci = nullptr;
    auto it = c->mmap.find("<clinit>()V");
    if (it != c->mmap.end() && !it->second->code.empty()) ci = it->second;

    bool pending = false;
    if (ci) {
        c->state = INIT_RUNNING; c->initThread = t;
        if (!pushFrame(t, ci, nullptr, true)) return false;
        t->frames.back().initOf = c;
        pending = true;
    }
    if (c->super && c->super->state != INIT_DONE) {
        if (!ensureInit(t, c->super)) pending = true;
    }
    if (!ci) {
        if (pending) return false;     // reintentar cuando termine la superclase
        c->state = INIT_DONE;
        return true;
    }
    return false;
}

Thread *VM::spawnStatic(const std::string &cls, const std::string &name, const std::string &desc, const std::vector<Value> &args) {
    Class *c = loadClass(cls);
    if (!c) return nullptr;
    Method *m = findMethod(c, name, desc);
    if (!m || m->code.empty()) { lastError = "método no encontrado: " + cls + "." + name + desc; return nullptr; }
    Thread *t = newThread();
    std::vector<Value> a(args);
    a.resize(std::max<size_t>(a.size(), (size_t)m->argSlots));
    if (!pushFrame(t, m, a.data(), true)) { t->state = T_DEAD; return nullptr; }
    ensureInit(t, c);
    return t;
}

Thread *VM::spawnObjectCall(const std::string &cls, const std::string &method, Object **outObj) {
    Class *c = loadClass(cls);
    if (!c) return nullptr;
    Method *mm = findMethod(c, method, "()V");
    Method *init = findMethod(c, "<init>", "()V");
    if (!mm || !init) { lastError = "falta " + cls + "." + method + "()V o su constructor sin argumentos"; return nullptr; }
    Object *obj = newInstance(c);
    if (outObj) *outObj = obj;
    Thread *t = newThread();
    Value a[1]; a[0].l = 0; a[0].ref = obj;
    // Se apilan al revés: primero lo que se ejecuta al final
    if (!pushFrame(t, mm->flags & ACC_ABSTRACT ? mm : findVirtual(c, mm), a, true)) return nullptr;
    pushFrame(t, init, a, true);
    ensureInit(t, c);
    return t;
}

// ----------------------------------------------------------------------------- planificador
bool VM::anyRunnable() {
    for (Thread *t : threads) if (t->state == T_RUNNABLE) return true;
    return false;
}

int64_t VM::nextWakeMs() {
    int64_t best = -1;
    for (Thread *t : threads)
        if ((t->state == T_SLEEPING || t->state == T_WAITING) && t->wakeAt > 0 && (best < 0 || t->wakeAt < best)) best = t->wakeAt;
    return best;
}

void VM::wakeThreads() {
    int64_t now = nowMs();
    for (Thread *t : threads) {
        switch (t->state) {
            case T_SLEEPING: if (now >= t->wakeAt) t->state = T_RUNNABLE; break;
            case T_WAITING: if (t->wakeAt > 0 && now >= t->wakeAt) { t->state = T_BLOCKED_MON; t->wakeAt = 0; } break;
            case T_BLOCKED_INIT: if (t->waitClass->state == INIT_DONE) t->state = T_RUNNABLE; break;
            default: break;
        }
        if (t->state == T_BLOCKED_MON) {
            auto it = monitors.find(t->waitObj);
            if (it == monitors.end() || !it->second.owner) {
                Monitor &m = monitors[t->waitObj];
                m.owner = t; m.count = t->monCount;
                t->state = T_RUNNABLE;
            }
        }
    }
}

bool VM::tick(int budget) {
    wakeThreads();
    for (size_t i = 0; i < threads.size(); ++i) {
        Thread *t = threads[i];
        if (t->state != T_RUNNABLE) continue;
        currentThread = t;
        t->yieldReq = false;
        run(t, budget);
        // 1.4.6: espera activa = un turno completo sin escribir en el heap ni invocar nada (solo leer y comparar). Gameloft y otros la usan
        // para esperar a otro hilo; en la consola se llevaba media CPU. Tras 2 turnos así seguidos el hilo duerme 2 ms (no pierde nada: si
        // sale de su espera es por una escritura de otro hilo y el retraso es mínimo).
        if (t->state == T_RUNNABLE && !t->yieldReq && t->lastFx == 0) {
            if (++t->spin >= 2 && threads.size() > 1) { t->state = T_SLEEPING; t->wakeAt = nowMs() + 2; t->spin = 0; spinSleeps++; }
        } else t->spin = 0;
    }
    currentThread = nullptr;
    if (gcRequested) collect();
    wakeThreads();
    for (size_t i = 0; i < threads.size();) {
        if (threads[i]->state == T_DEAD) { delete threads[i]; threads.erase(threads.begin() + i); }
        else ++i;
    }
    for (Thread *t : threads) if (!t->daemon) return true;
    return false;
}

void VM::terminateThread(Thread *t) {
    t->state = T_DEAD;
    t->frames.clear();
    if (t->javaObj) {
        ifields(t->javaObj)[threadAliveSlot].i = 0;
        // despertar a quien hiciera join()
        for (Thread *w : threads)
            if (w->state == T_WAITING && w->waitObj == t->javaObj) { w->state = T_BLOCKED_MON; w->wakeAt = 0; }
    }
}

std::string VM::stackTraceString(Object *exc) {
    std::string s = exc->cls->name;
    for (char &c : s) if (c == '/') c = '.';
    Object *msg = ifields(exc)[throwMsgSlot].ref;
    if (msg) s += ": " + toUtf8(msg);
    return s;
}

void VM::printUncaught(Thread *t) {
    std::string s = "Exception in thread \"Thread-" + std::to_string(t->id) + "\" " + stackTraceString(t->exc) + "\n";
    for (Method *m : t->trace) s += "\tat " + m->owner->name + "." + m->name + "\n";
    if (output) output(s, true);
    t->trace.clear();
}

// ----------------------------------------------------------------------------- GC
void VM::markValue(Value v, std::vector<Object *> &work) {
    Object *o = v.ref;
    if (o) sortedHeap.push_back(o);   // candidato: se valida contra el heap después (puede no ser un puntero real)
    (void)work;
}

void VM::mark(Object *o, std::vector<Object *> &work) {
    if (o && !(o->flags & OF_MARK)) { o->flags |= OF_MARK; work.push_back(o); }
}

void VM::collect() {
    gcRequested = false;
    auto gcT0 = std::chrono::steady_clock::now();
    std::vector<Object *> work;
    sortedHeap.clear();   // aquí: candidatos conservadores de las pilas (pocos)
    for (Class *c : classList)
        for (int s : c->staticRefSlots) mark(c->statics[s].ref, work);
    for (auto &kv : interned) mark(kv.second, work);
    for (auto &kv : mirrors) mark(kv.second, work);
    for (auto &kv : monitors) mark(kv.first, work);
    for (Thread *t : threads) {
        mark(t->exc, work); mark(t->javaObj, work); mark(t->waitObj, work);
        if (t->frames.empty()) continue;
        Frame &top = t->frames.back();
        Value *end = top.stk + top.sp;
        for (Value *p = t->mem.data(); p < end; ++p) markValue(*p, work);
        for (Frame &f : t->frames) mark(f.monObj, work);
    }
    if (!sortedHeap.empty()) {
        std::sort(sortedHeap.begin(), sortedHeap.end());
        sortedHeap.erase(std::unique(sortedHeap.begin(), sortedHeap.end()), sortedHeap.end());
        Object *lo = sortedHeap.front(), *hi = sortedHeap.back();
        for (Object *o : heap)
            if (o >= lo && o <= hi && std::binary_search(sortedHeap.begin(), sortedHeap.end(), o) && !(o->flags & OF_MARK)) { o->flags |= OF_MARK; work.push_back(o); }
    }
    while (!work.empty()) {
        Object *o = work.back(); work.pop_back();
        if (isArrayObj(o)) {
            Array *a = (Array *)o;
            if (a->etype == 'L') {
                Object **d = (Object **)adata(a);
                for (int i = 0; i < a->length; ++i) mark(d[i], work);
            }
        } else {
            Value *f = ifields(o);
            for (int s : o->cls->refSlots) mark(f[s].ref, work);
        }
    }
    size_t live = 0, w = 0;
    for (size_t i = 0; i < heap.size(); ++i) {
        Object *o = heap[i];
        if (o->flags & OF_MARK) { o->flags &= ~OF_MARK; heap[w++] = o; live += objSize(o); }
        else free(o);
    }
    heap.resize(w);
    sortedHeap.clear(); sortedHeap.shrink_to_fit();
    allocBytes = live; liveAfterGc = live;
    gcThreshold = std::max<size_t>(gcThreshold, live * 2);
    gcCount++; gcMs += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - gcT0).count();
}
