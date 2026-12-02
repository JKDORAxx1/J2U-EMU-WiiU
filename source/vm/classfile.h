// Parser de archivos .class (formato JVM). Acepta versiones antiguas (45+) usadas por J2ME.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

enum CpTag {
    CP_UTF8 = 1, CP_INT = 3, CP_FLOAT = 4, CP_LONG = 5, CP_DOUBLE = 6, CP_CLASS = 7, CP_STRING = 8,
    CP_FIELD = 9, CP_METHOD = 10, CP_IMETHOD = 11, CP_NAMETYPE = 12
};

struct CpEntry {
    uint8_t tag = 0;
    uint16_t a = 0, b = 0;      // índices (Class: a=nombre; Ref: a=clase b=nameAndType; NameType: a=nombre b=descriptor)
    int32_t i = 0;
    float f = 0;
    int64_t l = 0;
    double d = 0;
    std::string utf;            // UTF-8 modificado tal cual
};

struct ExcEntry { uint16_t start, end, handler, catchType; };

struct MethodInfo {
    uint16_t flags = 0;
    std::string name, desc;
    bool hasCode = false;
    uint16_t maxStack = 0, maxLocals = 0;
    std::vector<uint8_t> code;
    std::vector<ExcEntry> exc;
};

struct FieldInfo {
    uint16_t flags = 0;
    std::string name, desc;
    uint16_t constIdx = 0;      // ConstantValue (0 = ninguno)
};

struct ClassFile {
    uint16_t major = 0;
    uint16_t flags = 0;
    std::string name, superName;
    std::vector<std::string> interfaces;
    std::vector<CpEntry> cp;
    std::vector<FieldInfo> fields;
    std::vector<MethodInfo> methods;
};

bool parseClassFile(const uint8_t *data, size_t size, ClassFile &out, std::string &err);
// Convierte UTF-8 modificado a UTF-16
std::u16string mutf8ToU16(const std::string &s);
