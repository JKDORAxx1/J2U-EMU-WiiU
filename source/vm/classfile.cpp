#include "classfile.h"
#include <cstring>

namespace {
struct Reader {
    const uint8_t *p; size_t n, pos = 0; bool ok = true;
    uint8_t u1() { if (pos + 1 > n) { ok = false; return 0; } return p[pos++]; }
    uint16_t u2() { if (pos + 2 > n) { ok = false; return 0; } uint16_t v = (p[pos] << 8) | p[pos + 1]; pos += 2; return v; }
    uint32_t u4() { if (pos + 4 > n) { ok = false; return 0; } uint32_t v = ((uint32_t)p[pos] << 24) | (p[pos + 1] << 16) | (p[pos + 2] << 8) | p[pos + 3]; pos += 4; return v; }
    void skip(size_t k) { if (pos + k > n) { ok = false; pos = n; } else pos += k; }
};
}

std::u16string mutf8ToU16(const std::string &s) {
    std::u16string r;
    size_t i = 0, n = s.size();
    while (i < n) {
        uint8_t c = s[i];
        if (c < 0x80) { r += (char16_t)c; i++; }
        else if ((c & 0xE0) == 0xC0 && i + 1 < n) { r += (char16_t)(((c & 0x1F) << 6) | (s[i + 1] & 0x3F)); i += 2; }
        else if ((c & 0xF0) == 0xE0 && i + 2 < n) { r += (char16_t)(((c & 0x0F) << 12) | ((s[i + 1] & 0x3F) << 6) | (s[i + 2] & 0x3F)); i += 3; }
        else { r += (char16_t)c; i++; }
    }
    return r;
}

bool parseClassFile(const uint8_t *data, size_t size, ClassFile &cf, std::string &err) {
    Reader r{data, size};
    if (r.u4() != 0xCAFEBABE) { err = "bad magic"; return false; }
    r.u2(); cf.major = r.u2();
    int cpn = r.u2();
    cf.cp.resize(cpn);
    for (int i = 1; i < cpn && r.ok; ++i) {
        CpEntry &e = cf.cp[i];
        e.tag = r.u1();
        switch (e.tag) {
            case CP_UTF8: { int len = r.u2(); if (r.pos + len > size) { r.ok = false; break; } e.utf.assign((const char *)data + r.pos, len); r.skip(len); break; }
            case CP_INT: e.i = (int32_t)r.u4(); break;
            case CP_FLOAT: { uint32_t v = r.u4(); memcpy(&e.f, &v, 4); break; }
            case CP_LONG: { uint64_t hi = r.u4(), lo = r.u4(); e.l = (int64_t)((hi << 32) | lo); i++; break; }
            case CP_DOUBLE: { uint64_t hi = r.u4(), lo = r.u4(); uint64_t v = (hi << 32) | lo; memcpy(&e.d, &v, 8); i++; break; }
            case CP_CLASS: case CP_STRING: e.a = r.u2(); break;
            case CP_FIELD: case CP_METHOD: case CP_IMETHOD: case CP_NAMETYPE: e.a = r.u2(); e.b = r.u2(); break;
            case 15: r.u1(); r.u2(); break;            // MethodHandle
            case 16: case 19: case 20: r.u2(); break;  // MethodType, Module, Package
            case 17: case 18: r.u4(); break;           // Dynamic, InvokeDynamic
            default: err = "bad constant pool tag"; return false;
        }
    }
    if (!r.ok) { err = "truncated constant pool"; return false; }
    auto utf = [&](int i) -> std::string { return (i > 0 && i < cpn) ? cf.cp[i].utf : std::string(); };
    auto className = [&](int i) -> std::string { return (i > 0 && i < cpn) ? utf(cf.cp[i].a) : std::string(); };

    cf.flags = r.u2();
    cf.name = className(r.u2());
    cf.superName = className(r.u2());
    int ni = r.u2();
    for (int i = 0; i < ni; ++i) cf.interfaces.push_back(className(r.u2()));

    int nf = r.u2();
    for (int i = 0; i < nf && r.ok; ++i) {
        FieldInfo f;
        f.flags = r.u2(); f.name = utf(r.u2()); f.desc = utf(r.u2());
        int na = r.u2();
        for (int a = 0; a < na; ++a) {
            std::string an = utf(r.u2()); uint32_t len = r.u4(); size_t end = r.pos + len;
            if (an == "ConstantValue") f.constIdx = r.u2();
            r.pos = end;
        }
        cf.fields.push_back(f);
    }
    int nm = r.u2();
    for (int i = 0; i < nm && r.ok; ++i) {
        MethodInfo m;
        m.flags = r.u2(); m.name = utf(r.u2()); m.desc = utf(r.u2());
        int na = r.u2();
        for (int a = 0; a < na && r.ok; ++a) {
            std::string an = utf(r.u2()); uint32_t len = r.u4(); size_t end = r.pos + len;
            if (an == "Code") {
                m.hasCode = true;
                m.maxStack = r.u2(); m.maxLocals = r.u2();
                uint32_t cl = r.u4();
                if (r.pos + cl > size) { r.ok = false; break; }
                m.code.assign(data + r.pos, data + r.pos + cl); r.skip(cl);
                int ne = r.u2();
                for (int k = 0; k < ne; ++k) { ExcEntry e; e.start = r.u2(); e.end = r.u2(); e.handler = r.u2(); e.catchType = r.u2(); m.exc.push_back(e); }
            }
            r.pos = end;
        }
        cf.methods.push_back(std::move(m));
    }
    if (!r.ok) { err = "truncated class"; return false; }
    return true;
}
