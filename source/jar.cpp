#include "jar.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <zlib.h>

static uint16_t u16(const uint8_t *p) { return p[0] | (p[1] << 8); }
static uint32_t u32(const uint8_t *p) { return p[0] | (p[1] << 8) | (p[2] << 16) | ((uint32_t)p[3] << 24); }

Jar::~Jar() { if (fp) fclose(fp); }

bool Jar::open(const std::string &path) {
    FILE *f = fopen(path.c_str(), "rb");
    if (!f) return false;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (n < 22) { fclose(f); return false; }
    data.resize(n);
    size_t got = fread(data.data(), 1, n, f);
    fclose(f);
    if ((long)got != n) return false;
    return index();
}

bool Jar::openMem(const uint8_t *p, size_t n) {
    if (n < 22) return false;
    data.assign(p, p + n);
    return index();
}

bool Jar::openRef(const uint8_t *p, size_t n) {
    if (n < 22) return false;
    ext = p; extSize = n;
    return index();
}

// Busca el EOCD (firma 0x06054b50) hacia atrás en [buf, buf+n). -1 si no está.
static long findEocd(const uint8_t *buf, long n) {
    for (long i = n - 22; i >= 0 && i >= n - 22 - 65535; --i)
        if (u32(&buf[i]) == 0x06054b50) return i;
    return -1;
}

// Lee el "central directory" desde cd (cdLen bytes). Las posiciones guardadas son las del ARCHIVO, no las del búfer.
bool Jar::parseCentral(const uint8_t *cd, size_t cdLen, uint32_t count) {
    size_t p = 0;
    for (uint32_t i = 0; i < count; ++i) {
        if (p + 46 > cdLen || u32(cd + p) != 0x02014b50) return false;
        JarEntry e;
        e.method = u16(cd + p + 10);
        e.compSize = u32(cd + p + 20);
        e.size = u32(cd + p + 24);
        uint16_t nl = u16(cd + p + 28), xl = u16(cd + p + 30), cl = u16(cd + p + 32);
        e.localOffset = u32(cd + p + 42);
        if (p + 46 + nl > cdLen) return false;
        entries[std::string((const char *)cd + p + 46, nl)] = e;
        p += 46 + nl + xl + cl;
    }
    return true;
}

bool Jar::index() {
    entries.clear();
    const uint8_t *d = base();
    long n = (long)size();
    long eocd = findEocd(d, n);
    if (eocd < 0) return false;
    uint16_t count = u16(&d[eocd + 10]);
    uint32_t cdOff = u32(&d[eocd + 16]);
    if ((uint64_t)cdOff > (uint64_t)n) return false;
    return parseCentral(d + cdOff, (size_t)n - cdOff, count);
}

bool Jar::openLazy(const std::string &path) {
    entries.clear();
    if (fp) { fclose(fp); fp = nullptr; }
    fp = fopen(path.c_str(), "rb");
    if (!fp) return false;
    auto fail = [this] { fclose(fp); fp = nullptr; entries.clear(); return false; };
    if (fseek(fp, 0, SEEK_END) != 0) return fail();
    long n = ftell(fp);
    if (n < 22) return fail();
    fileLen = (uint64_t)n;
    const long tailLen = (long)std::min<uint64_t>(fileLen, 22u + 65535u), tailStart = n - tailLen;
    std::vector<uint8_t> tail((size_t)tailLen);
    if (fseek(fp, tailStart, SEEK_SET) != 0 || fread(tail.data(), 1, (size_t)tailLen, fp) != (size_t)tailLen) return fail();
    long eocd = findEocd(tail.data(), tailLen);
    if (eocd < 0) return fail();
    uint16_t count = u16(&tail[eocd + 10]);
    uint32_t cdSize = u32(&tail[eocd + 12]), cdOff = u32(&tail[eocd + 16]);
    if ((uint64_t)cdOff > fileLen) return fail();
    bool ok;
    if ((long)cdOff >= tailStart) {                         // el directorio ya está en lo leído
        size_t off = (size_t)((long)cdOff - tailStart);
        ok = parseCentral(tail.data() + off, (size_t)tailLen - off, count);
    } else {                                                // directorio grande: se lee aparte
        if (cdSize > (32u << 20) || (uint64_t)cdOff + cdSize > fileLen) return fail();
        std::vector<uint8_t> cd(cdSize);
        if (fseek(fp, (long)cdOff, SEEK_SET) != 0 || (cdSize && fread(cd.data(), 1, cdSize, fp) != cdSize)) return fail();
        ok = parseCentral(cd.data(), cd.size(), count);
    }
    return ok ? true : fail();
}

bool Jar::read(const std::string &name, std::vector<uint8_t> &out) const {
    auto it = entries.find(name);
    if (it == entries.end()) return false;
    const JarEntry &e = it->second;
    const uint8_t *src = nullptr;
    std::vector<uint8_t> tmp;                                // solo en modo perezoso: datos comprimidos leídos del archivo
    if (fp) {
        uint8_t lh[30];
        if (fseek(fp, (long)e.localOffset, SEEK_SET) != 0 || fread(lh, 1, 30, fp) != 30 || u32(lh) != 0x04034b50) return false;
        uint64_t start = (uint64_t)e.localOffset + 30 + u16(lh + 26) + u16(lh + 28);
        if (start + e.compSize > fileLen) return false;
        tmp.resize(e.compSize);
        if (e.compSize && (fseek(fp, (long)start, SEEK_SET) != 0 || fread(tmp.data(), 1, e.compSize, fp) != e.compSize)) return false;
        src = tmp.data();
    } else {
        const uint8_t *d = base();
        size_t n = size();
        uint32_t lh = e.localOffset;
        if ((uint64_t)lh + 30 > n || u32(&d[lh]) != 0x04034b50) return false;
        uint32_t start = lh + 30 + u16(&d[lh + 26]) + u16(&d[lh + 28]);
        if ((uint64_t)start + e.compSize > n) return false;
        src = &d[start];
    }
    out.resize(e.size);
    if (e.method == 0) {
        if (e.compSize != e.size) return false;
        if (e.size) memcpy(out.data(), src, e.size);
        return true;
    }
    if (e.method != 8) return false;
    if (e.size == 0) return true;
    z_stream zs;
    memset(&zs, 0, sizeof zs);
    if (inflateInit2(&zs, -MAX_WBITS) != Z_OK) return false;
    zs.next_in = (Bytef *)src;
    zs.avail_in = e.compSize;
    zs.next_out = out.data();
    zs.avail_out = e.size;
    int r = inflate(&zs, Z_FINISH);
    inflateEnd(&zs);
    return r == Z_STREAM_END;
}

std::vector<std::string> Jar::names() const {
    std::vector<std::string> v;
    for (auto &kv : entries) v.push_back(kv.first);
    return v;
}

std::map<std::string, std::string> parseManifest(const std::vector<uint8_t> &raw) {
    std::map<std::string, std::string> m;
    std::string text((const char *)raw.data(), raw.size());
    // Desdoblar líneas de continuación (empiezan con espacio)
    std::vector<std::string> lines;
    size_t i = 0;
    while (i < text.size()) {
        size_t e = text.find('\n', i);
        if (e == std::string::npos) e = text.size();
        std::string l = text.substr(i, e - i);
        if (!l.empty() && l.back() == '\r') l.pop_back();
        if (!l.empty() && l[0] == ' ' && !lines.empty()) lines.back() += l.substr(1);
        else lines.push_back(l);
        i = e + 1;
    }
    for (auto &l : lines) {
        size_t c = l.find(':');
        if (c == std::string::npos) continue;
        std::string k = l.substr(0, c), v = l.substr(c + 1);
        while (!v.empty() && v[0] == ' ') v.erase(0, 1);
        if (!m.count(k)) m[k] = v;
    }
    return m;
}
