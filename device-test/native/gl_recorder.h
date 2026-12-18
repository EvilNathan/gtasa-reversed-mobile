// GENERATED — JANGAN EDIT TANGAN.
// Sumber: device-test/tools/gl_recorder_gen.py (tabel 77 entry
// point batch18); regenerasi dari device-test/:
//   python3 tools/gl_recorder_gen.py --emit-header native/gl_recorder.h
// build_apk.sh menjalankan --check-header (fail-closed bila
// header stale/edit tangan) + --check-orig/--check-rev terhadap
// import dynsym kedua DSO; header ini juga masuk stale-check
// objek adapter. Desain+risiko:
// proposals/batch18/gl-recording-prep.md; integrasi:
// proposals/batch19/gl-recorder-integrate.md; installer +
// hash tertunda: proposals/batch25/gl-installer.md. Basis
// infra-cd.md §5.
// Header-only, TANPA DT_TEST/klaim di header ini; satu-satunya
// pemakai adapter adalah case diagnostik batch25
// (gl_installer_diag, 0 simbol/klaim). Perekam bernama
// rec_* (bukan gl*) agar header ini sendiri tidak
// mengintersep apa pun; installer GOT di native/gl_installer.h
// (pola wave26/37 + batch17 GotSet) memasang rec_* ke
// 74 slot x 2 DSO = 148, fail-closed.
// Hash tertunda vertex-attrib (batch25, risiko 4 prep):
// pointer CPU glVertexAttribPointer dicatat cpu-deferred dan
// isinya di-hash saat glDrawArrays/glDrawElements berikutnya
// (token va[...] di baris draw). Attrib CPU enabled yang
// belum ter-hash saat EndWindow, draw elements ber-indices
// offset/buffer, dan size/type/stride tak dikenal =
// kFlagNoHash (klaim gugur), bukan token diam.
// eglGetProcAddress perekam mengembalikan rec_* dinamis untuk
// 3 nama dikenal, nullptr+flag untuk sisanya — TIDAK PERNAH
// meneruskan ke EGL asli (jalur tak terekam = klaim batal).
//
// Aturan klaim (ringkas; lengkap di .md): log kedua sisi sama
// persis + flags==0 kedua sisi + >=2 skenario (sukses + satu
// gagal relevan) + efek non-GL dibandingkan. Urutan panggilan
// sama BUKAN bukti hasil render sama.
#pragma once
#include <algorithm>
#include <cstdio>
#include <cstdint>
#include <cstddef>
#include <cstring>
#include <map>
#include <mutex>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace glrec {

enum Flag : uint32_t {
    kFlagNone = 0,
    kFlagUnregHandle = 1u << 0,  // handle asing tak terdaftar seed
    kFlagDeletedUse = 1u << 1,   // pakai sesudah delete
    kFlagDoubleDelete = 1u << 2,
    kFlagUnknownProc = 1u << 3,  // eglGetProcAddress nama asing
    kFlagScriptExhaust = 1u << 4,
    kFlagNoHash = 1u << 5,       // format/type tak dikenal: isi tak di-hash
    kFlagStray = 1u << 6,        // panggilan di luar jendela sisi
    kFlagOversize = 1u << 7,     // buffer > cap hash
    kFlagMultiThread = 1u << 8,  // panggilan dari >1 thread
};

struct HandleInfo { int ordinal; bool alive; std::string seedName; };

// State satu vertex-attrib untuk hash tertunda (batch25).
// cpu=true: ptr menunjuk array CPU, isi di-hash saat draw.
// cpu=false: offset di boundBuffer (0 = tak ada buffer).
// hashedSinceSet di-reset BeginWindow + Enable + Pointer;
// EndWindow men-flag attrib CPU enabled yang belum ter-hash.
struct AttribState {
    bool set = false;
    bool enabled = false;
    bool cpu = false;
    bool normalized = false;
    bool hashedSinceSet = false;
    int32_t size = 0;
    uint32_t type = 0;
    int32_t stride = 0;
    const unsigned char* ptr = nullptr;  // cpu saja
    uint32_t boundBuffer = 0;            // !cpu saja
    uintptr_t offset = 0;                // !cpu saja
};

struct State {
    bool inWindow = false;
    std::thread::id ownerThread{};  // thread panggilan pertama
    bool ownerSet = false;
    uint32_t flags = kFlagNone;
    std::vector<std::string> log;
    // (kind,id) -> info; ordinal = urutan alokasi/seed per kind.
    std::map<std::pair<std::string, uint32_t>, HandleInfo> handles;
    std::map<std::string, int> nextOrdinal;
    std::map<std::string, uint32_t> nextId;  // mulai 0x1000 (wave42)
    // Skrip query: antrean per kunci; habis -> flag + nilai default.
    std::vector<uint32_t> errorQueue;
    std::map<uint64_t, std::vector<int32_t>> intQueue;  // fn<<32|pname
    std::map<uint32_t, std::string> stringTable;        // glGetString
    std::map<int32_t, std::string> eglStringTable;
    std::string infoLog = "";       // isi glGet*InfoLog
    bool compileOk = true, linkOk = true;
    uint32_t fbStatus = 0x8CD5;     // GL_FRAMEBUFFER_COMPLETE
    bool procNull = false;          // eglGetProcAddress -> nullptr
    bool createFail = false;        // Create* -> 0
    std::map<std::pair<uint32_t, std::string>, int32_t> locations;
    int32_t nextLocation = 0;
    std::vector<std::string> missingLocations;  // -> -1
    uint64_t timeNV = 0, freqNV = 1000000000ull;
    uint32_t boundArrayBuffer = 0, boundElementBuffer = 0;
    std::map<uint32_t, AttribState> attribs;  // per index
    static constexpr size_t kHashCap = 64u << 20;
};

inline State& S() { static State s; return s; }
// Satu mutex untuk semua rec_* (di luar State agar State tetap
// bisa disalin sebagai snapshot sisi). rec_* tidak memanggil
// rec_* lain dan tidak callback ke game, jadi lock per
// panggilan tidak deadlock dari dalam perekam; panggilan dari
// thread kedua tetap tercatat kFlagMultiThread (urutan log
// antar-thread tidak membuktikan apa pun -> klaim gugur).
inline std::mutex& Mutex() { static std::mutex m; return m; }

// Skenario siap pakai; klaim wajib >=2, satu di antaranya gagal
// yang relevan dengan cabang fungsi target.
enum class Scenario { kOk, kCompileFail, kLinkFail, kFbIncomplete,
                      kProcNull, kCreateFail, kErrorOnce };
inline void ApplyScenario(State& s, Scenario sc) {
    s.compileOk = sc != Scenario::kCompileFail;
    s.linkOk = sc != Scenario::kLinkFail;
    s.fbStatus = sc == Scenario::kFbIncomplete ? 0x8CD6u : 0x8CD5u;
    s.procNull = sc == Scenario::kProcNull;
    s.createFail = sc == Scenario::kCreateFail;
    if (sc == Scenario::kErrorOnce) s.errorQueue = {0x0502};  // INVALID_OPERATION
    if (!s.compileOk || !s.linkOk) s.infoLog = "scripted failure\n";
}
// API adapter: Reset per sisi/skenario, RegisterSeed sebelum
// BeginWindow, Snapshot sesudah EndWindow, lalu Compare.
inline void Reset(Scenario sc = Scenario::kOk) {
    std::lock_guard<std::mutex> lock(Mutex());
    S() = State{};
    ApplyScenario(S(), sc);
}
inline void BeginWindow() {
    std::lock_guard<std::mutex> lock(Mutex());
    S().inWindow = true;
    // Hash jendela sebelumnya tidak menutup mutasi array CPU
    // di jendela ini: tiap jendela wajib draw untuk meng-hash.
    for (auto& kv : S().attribs) kv.second.hashedSinceSet = false;
}
inline void EndWindow() {
    std::lock_guard<std::mutex> lock(Mutex());
    // Attrib CPU enabled yang tak pernah ter-hash di jendela
    // ini = isi array tak teramati (fungsi pengisi vertex
    // tanpa draw tidak boleh lolos dari perekam ini).
    for (auto& kv : S().attribs)
        if (kv.second.enabled && kv.second.set && kv.second.cpu &&
            !kv.second.hashedSinceSet)
            S().flags |= kFlagNoHash;
    S().inWindow = false;
}
inline State Snapshot() {
    std::lock_guard<std::mutex> lock(Mutex());
    return S();
}

inline uint64_t fnv(const unsigned char* p, size_t n) {
    uint64_t h = 1469598103934665603ull;
    for (size_t i = 0; i < n; ++i) { h ^= p[i]; h *= 1099511628211ull; }
    return h;
}
inline std::string hex64(uint64_t v) {
    char b[19]; std::snprintf(b, sizeof b, "0x%016llx",
                              (unsigned long long)v); return b;
}
inline std::string fmtU(uint32_t v) {
    char b[16]; std::snprintf(b, sizeof b, "0x%x", v); return b;
}
inline std::string fmtI(int64_t v) { return std::to_string(v); }
inline std::string fmtF(float v) {  // bit-pattern: NaN/-0.0 ikut beda
    uint32_t bits; std::memcpy(&bits, &v, 4); return "f" + fmtU(bits);
}
inline std::string fmtPtr(const void* p) {
    if (!p) return "null";
    uintptr_t v = (uintptr_t)p;
    // Nilai kecil = offset GPU, bukan alamat CPU: jangan deref.
    if (v < 0x10000) return "off:" + std::to_string(v);
    return "ptr";  // alamat mentah TIDAK dibandingkan
}
inline std::string fmtStr(const char* s) {
    if (!s) return "null";
    size_t n = std::strlen(s);
    return "\"" + std::string(s, n > 64 ? 64 : n) + "\"#" +
           hex64(fnv((const unsigned char*)s, n)) + "/" +
           std::to_string(n);
}
inline std::string fmtBuf(const void* p, int64_t len) {
    if (!p) return "null/" + std::to_string(len);
    if (len < 0) { S().flags |= kFlagNoHash; return "badlen"; }
    if ((uint64_t)len > State::kHashCap) {
        S().flags |= kFlagOversize;
        return "oversize/" + std::to_string(len);
    }
    return "buf[" + std::to_string(len) + "]#" +
           hex64(fnv((const unsigned char*)p, (size_t)len));
}
// Byte-per-piksel format/type GLES2 yang dikenal; 0 = tak dikenal
// (perekam menolak menebak ukuran -> kFlagNoHash, klaim turun).
inline int bpp(uint32_t format, uint32_t type) {
    int comp = format == 0x1908 ? 4 : format == 0x1907 ? 3
             : (format == 0x1906 || format == 0x1909) ? 2
             : (format == 0x1903 || format == 0x1902 ||
                format == 0x1901) ? 1 : 0;
    int sz = type == 0x1401 || type == 0x1400 ? 1
           : type == 0x1403 || type == 0x1402 ? 2
           : type == 0x1405 || type == 0x1404 || type == 0x1406 ? 4
           : (type == 0x8033 || type == 0x8034 || type == 0x8363) ? 2
           : 0;
    if (!comp || !sz) return 0;
    if (type == 0x8033 || type == 0x8034 || type == 0x8363) return 2;
    return comp * sz;
}
inline std::string fmtHandle(const char* kind, uint32_t id) {
    if (id == 0) return std::string(kind) + "#0";
    auto it = S().handles.find({kind, id});
    if (it == S().handles.end()) {
        // Handle asing: JANGAN samakan diam-diam sebagai
        // "pertama terlihat" — itu menyembunyikan handle salah.
        // Adapter wajib RegisterSeed() sebelum jendela sisi.
        S().flags |= kFlagUnregHandle;
        return std::string(kind) + "#UNREG(" + fmtU(id) + ")";
    }
    if (!it->second.alive) S().flags |= kFlagDeletedUse;
    if (!it->second.seedName.empty())
        return std::string(kind) + "@" + it->second.seedName;
    return std::string(kind) + "#" + std::to_string(it->second.ordinal);
}
inline uint32_t allocHandle(const char* kind) {
    uint32_t& next = S().nextId[kind];
    if (!next) next = 0x1000;
    uint32_t id = next++;
    int ord = S().nextOrdinal[kind]++;
    S().handles[{kind, id}] = {ord, true, ""};
    return id;
}
inline void RegisterSeed(const char* kind, uint32_t id,
                         const char* name) {
    std::lock_guard<std::mutex> lock(Mutex());
    S().handles[{kind, id}] = {-1, true, name};
}
// Seed state attrib/buffer sebelum BeginWindow tanpa log/stray
// (adapter yang targetnya mengandalkan state terikat warisan).
// Buffer seed tetap wajib RegisterSeed agar token draw
// ternormalisasi @nama, bukan id mentah beda sisi.
inline void SeedVertexAttribCpu(uint32_t index, int32_t size,
                                uint32_t type, bool normalized,
                                int32_t stride, const void* ptr,
                                bool enabled) {
    std::lock_guard<std::mutex> lock(Mutex());
    AttribState a;
    a.set = true; a.enabled = enabled; a.cpu = true;
    a.normalized = normalized; a.size = size; a.type = type;
    a.stride = stride;
    a.ptr = static_cast<const unsigned char*>(ptr);
    S().attribs[index] = a;
}
inline void SeedVertexAttribBuffer(uint32_t index, int32_t size,
                                   uint32_t type, bool normalized,
                                   int32_t stride, uint32_t buffer,
                                   uintptr_t offset, bool enabled) {
    std::lock_guard<std::mutex> lock(Mutex());
    AttribState a;
    a.set = true; a.enabled = enabled; a.cpu = false;
    a.normalized = normalized; a.size = size; a.type = type;
    a.stride = stride; a.boundBuffer = buffer; a.offset = offset;
    S().attribs[index] = a;
}
inline void SeedBoundBuffers(uint32_t arrayBuffer,
                             uint32_t elementBuffer) {
    std::lock_guard<std::mutex> lock(Mutex());
    S().boundArrayBuffer = arrayBuffer;
    S().boundElementBuffer = elementBuffer;
}
inline std::string deleteOne(const char* kind, uint32_t id) {
    std::string s = fmtHandle(kind, id);
    if (id == 0) return s;  // delete 0 = no-op sah di GL
    auto it = S().handles.find({kind, id});
    if (it != S().handles.end()) {
        if (!it->second.alive) S().flags |= kFlagDoubleDelete;
        it->second.alive = false;
    }
    return s;
}
inline void logCall(const char* name, const std::string& args) {
    // Hanya dipanggil rec_* di bawah Mutex().
    std::thread::id tid = std::this_thread::get_id();
    if (!S().ownerSet) {
        S().ownerSet = true;
        S().ownerThread = tid;
    } else if (S().ownerThread != tid) {
        S().flags |= kFlagMultiThread;
    }
    if (!S().inWindow) S().flags |= kFlagStray;
    S().log.push_back(std::string(name) + "(" + args + ")");
}
// --- Hash tertunda vertex-attrib (batch25) -------------------
// Byte per komponen type attrib GLES2; 0 = tak dikenal
// (termasuk size di luar 1..4, mis. GL_BGRA): menolak menebak.
inline int attribTypeSize(uint32_t type) {
    return (type == 0x1400 || type == 0x1401) ? 1   // BYTE/UBYTE
         : (type == 0x1402 || type == 0x1403) ? 2   // SHORT/USHORT
         : (type == 0x1406 || type == 0x140C) ? 4   // FLOAT/FIXED
         : 0;
}
inline int64_t attribElemBytes(const AttribState& a) {
    int ts = attribTypeSize(a.type);
    if (!ts || a.size < 1 || a.size > 4) return 0;
    return (int64_t)a.size * ts;
}
// Token va[...] untuk satu draw: semua attrib enabled urut
// index. indexed=false: vertex first..first+count-1.
// indexed=true: vertex indices[0..count-1] urutan indeks
// (multiplisitas ikut). rangeKnown=false (indices offset/
// buffer, argumen draw invalid): attrib CPU = kFlagNoHash.
// Span + byte ter-hash dibatasi kHashCap SEBELUM deref;
// count==0 meng-hash kosong dan TIDAK menandai hashedSinceSet
// (isi tak dikonsumsi draw kosong).
inline std::string fmtDrawAttribs(const uint32_t* indices,
                                  int64_t first, int64_t count,
                                  bool indexed, bool rangeKnown) {
    std::string out = "va[";
    bool firstPart = true;
    for (auto& kv : S().attribs) {
        AttribState& a = kv.second;
        if (!a.enabled) continue;
        out += firstPart ? "" : ",";
        firstPart = false;
        out += std::to_string(kv.first) + ":";
        if (!a.set) {
            S().flags |= kFlagNoHash;
            out += "unset";
            continue;
        }
        if (!a.cpu) {
            out += "gpu(" + fmtHandle("buffer", a.boundBuffer) +
                   ",off:" + std::to_string((uint64_t)a.offset) + ")";
            continue;
        }
        if (!rangeKnown) {
            S().flags |= kFlagNoHash;
            out += "cpu-unhashed";
            continue;
        }
        int64_t elem = attribElemBytes(a);
        if (!elem || a.stride < 0 || !a.ptr) {
            S().flags |= kFlagNoHash;
            out += "cpu-badfmt";
            continue;
        }
        int64_t effStride = a.stride ? a.stride : elem;
        int64_t hashedBytes = count * elem;
        int64_t spanVerts = 0;
        if (count > 0) {
            if (indexed) {
                uint32_t mx = 0;
                for (int64_t i = 0; i < count; ++i)
                    if (indices[i] > mx) mx = indices[i];
                spanVerts = (int64_t)mx + 1;
            } else {
                spanVerts = first + count;
            }
        }
        // Cek overflow/cap sebelum deref: faktor dibatasi dulu.
        if (hashedBytes < 0 ||
            hashedBytes > (int64_t)State::kHashCap ||
            effStride > (int64_t)State::kHashCap ||
            (spanVerts > 0 &&
             spanVerts - 1 >
                 ((int64_t)State::kHashCap - elem) / effStride)) {
            S().flags |= kFlagOversize;
            out += "oversize";
            continue;
        }
        uint64_t h = 1469598103934665603ull;
        for (int64_t i = 0; i < count; ++i) {
            int64_t v = indexed ? (int64_t)indices[i] : first + i;
            const unsigned char* seg = a.ptr + v * effStride;
            for (int64_t b = 0; b < elem; ++b) {
                h ^= seg[b];
                h *= 1099511628211ull;
            }
        }
        if (count > 0) a.hashedSinceSet = true;
        out += "buf[" + std::to_string(hashedBytes) + "]#" + hex64(h);
    }
    return out + "]";
}
inline bool hasUnhashedCpuAttrib(const State& s) {
    for (auto& kv : s.attribs)
        if (kv.second.enabled && kv.second.set && kv.second.cpu &&
            !kv.second.hashedSinceSet)
            return true;
    return false;
}
inline int32_t scriptInt(uint32_t fnTag, uint32_t pname, int32_t def) {
    auto& q = S().intQueue[((uint64_t)fnTag << 32) | pname];
    if (q.empty()) return def;
    int32_t v = q.front(); q.erase(q.begin());
    return v;
}
inline int32_t location(uint32_t program, const char* name) {
    std::string n = name ? name : "";
    for (auto& m : S().missingLocations) if (m == n) return -1;
    auto key = std::make_pair(program, n);
    auto it = S().locations.find(key);
    if (it != S().locations.end()) return it->second;
    int32_t loc = S().nextLocation++;
    S().locations[key] = loc;
    return loc;
}
inline void rec_glAlphaFuncQCOM(uint32_t, float);
inline uint64_t rec_eglGetSystemTimeNV(void);
inline uint64_t rec_eglGetSystemTimeFrequencyNV(void);
inline void writeInfoLog(int32_t bufSize, int32_t* length, char* buf) {
    const std::string& src = S().infoLog;
    int32_t n = 0;
    if (buf && bufSize > 0) {
        n = (int32_t)std::min(src.size(), (size_t)bufSize - 1);
        std::memcpy(buf, src.data(), n); buf[n] = 0;
    }
    if (length) *length = n;
}

// eglGetDisplay [EGL]
inline void* rec_eglGetDisplay(int32_t display_id) {
    std::lock_guard<std::mutex> lock(Mutex());

    logCall("eglGetDisplay", fmtI(display_id));
    return (void*)(uintptr_t)0xE61;  // token tetap, bukan display asli
}

// eglGetProcAddress [EGL]
inline void* rec_eglGetProcAddress(const char* procname) {
    std::lock_guard<std::mutex> lock(Mutex());

    logCall("eglGetProcAddress", fmtStr(procname));
    if (S().procNull || !procname) return nullptr;
    std::string n = procname;
    if (n == "glAlphaFuncQCOM") return (void*)&rec_glAlphaFuncQCOM;
    if (n == "eglGetSystemTimeNV") return (void*)&rec_eglGetSystemTimeNV;
    if (n == "eglGetSystemTimeFrequencyNV")
        return (void*)&rec_eglGetSystemTimeFrequencyNV;
    S().flags |= kFlagUnknownProc;  // jangan teruskan ke EGL asli
    return nullptr;
}

// eglQueryString [EGL]
inline const char* rec_eglQueryString(void* dpy, int32_t name) {
    std::lock_guard<std::mutex> lock(Mutex());

    logCall("eglQueryString", fmtPtr(dpy) + "," + fmtI(name));
    auto it = S().eglStringTable.find(name);
    return it == S().eglStringTable.end() ? "" : it->second.c_str();
}

// glActiveTexture [SKALAR]
inline void rec_glActiveTexture(uint32_t texture) {
    std::lock_guard<std::mutex> lock(Mutex());
    logCall("glActiveTexture", fmtU(texture));
}

// glBlendFunc [SKALAR]
inline void rec_glBlendFunc(uint32_t sfactor, uint32_t dfactor) {
    std::lock_guard<std::mutex> lock(Mutex());
    logCall("glBlendFunc", fmtU(sfactor) + "," + fmtU(dfactor));
}

// glBlendFuncSeparate [SKALAR]
inline void rec_glBlendFuncSeparate(uint32_t srcRGB, uint32_t dstRGB, uint32_t srcAlpha, uint32_t dstAlpha) {
    std::lock_guard<std::mutex> lock(Mutex());
    logCall("glBlendFuncSeparate", fmtU(srcRGB) + "," + fmtU(dstRGB) + "," + fmtU(srcAlpha) + "," + fmtU(dstAlpha));
}

// glClear [SKALAR]
inline void rec_glClear(uint32_t mask) {
    std::lock_guard<std::mutex> lock(Mutex());
    logCall("glClear", fmtU(mask));
}

// glClearColor [SKALAR]
inline void rec_glClearColor(float red, float green, float blue, float alpha) {
    std::lock_guard<std::mutex> lock(Mutex());
    logCall("glClearColor", fmtF(red) + "," + fmtF(green) + "," + fmtF(blue) + "," + fmtF(alpha));
}

// glClearDepthf [SKALAR]
inline void rec_glClearDepthf(float d) {
    std::lock_guard<std::mutex> lock(Mutex());
    logCall("glClearDepthf", fmtF(d));
}

// glClearStencil [SKALAR]
inline void rec_glClearStencil(int32_t s) {
    std::lock_guard<std::mutex> lock(Mutex());
    logCall("glClearStencil", fmtI((int64_t)s));
}

// glCullFace [SKALAR]
inline void rec_glCullFace(uint32_t mode) {
    std::lock_guard<std::mutex> lock(Mutex());
    logCall("glCullFace", fmtU(mode));
}

// glDepthFunc [SKALAR]
inline void rec_glDepthFunc(uint32_t func) {
    std::lock_guard<std::mutex> lock(Mutex());
    logCall("glDepthFunc", fmtU(func));
}

// glDepthMask [SKALAR]
inline void rec_glDepthMask(unsigned char flag) {
    std::lock_guard<std::mutex> lock(Mutex());
    logCall("glDepthMask", fmtU(flag));
}

// glDisable [SKALAR]
inline void rec_glDisable(uint32_t cap) {
    std::lock_guard<std::mutex> lock(Mutex());
    logCall("glDisable", fmtU(cap));
}

// glDisableVertexAttribArray [SKALAR]
inline void rec_glDisableVertexAttribArray(uint32_t index) {
    std::lock_guard<std::mutex> lock(Mutex());

    S().attribs[index].enabled = false;
    logCall("glDisableVertexAttribArray", fmtU(index));
}

// glDrawArrays [SKALAR]
inline void rec_glDrawArrays(uint32_t mode, int32_t first, int32_t count) {
    std::lock_guard<std::mutex> lock(Mutex());

    bool okRange = first >= 0 && count >= 0;
    if (!okRange) S().flags |= kFlagNoHash;
    std::string va = fmtDrawAttribs(nullptr, first, count,
                                    false, okRange);
    logCall("glDrawArrays", fmtU(mode) + "," + fmtI(first) + "," +
            fmtI(count) + "|" + va);
}

// glEnable [SKALAR]
inline void rec_glEnable(uint32_t cap) {
    std::lock_guard<std::mutex> lock(Mutex());
    logCall("glEnable", fmtU(cap));
}

// glEnableVertexAttribArray [SKALAR]
inline void rec_glEnableVertexAttribArray(uint32_t index) {
    std::lock_guard<std::mutex> lock(Mutex());

    AttribState& a = S().attribs[index];
    if (!a.enabled) a.hashedSinceSet = false;
    a.enabled = true;
    logCall("glEnableVertexAttribArray", fmtU(index));
}

// glFrontFace [SKALAR]
inline void rec_glFrontFace(uint32_t mode) {
    std::lock_guard<std::mutex> lock(Mutex());
    logCall("glFrontFace", fmtU(mode));
}

// glHint [SKALAR]
inline void rec_glHint(uint32_t target, uint32_t mode) {
    std::lock_guard<std::mutex> lock(Mutex());
    logCall("glHint", fmtU(target) + "," + fmtU(mode));
}

// glPolygonOffset [SKALAR]
inline void rec_glPolygonOffset(float factor, float units) {
    std::lock_guard<std::mutex> lock(Mutex());
    logCall("glPolygonOffset", fmtF(factor) + "," + fmtF(units));
}

// glRenderbufferStorage [SKALAR]
inline void rec_glRenderbufferStorage(uint32_t target, uint32_t internalformat, int32_t width, int32_t height) {
    std::lock_guard<std::mutex> lock(Mutex());
    logCall("glRenderbufferStorage", fmtU(target) + "," + fmtU(internalformat) + "," + fmtI((int64_t)width) + "," + fmtI((int64_t)height));
}

// glScissor [SKALAR]
inline void rec_glScissor(int32_t x, int32_t y, int32_t width, int32_t height) {
    std::lock_guard<std::mutex> lock(Mutex());
    logCall("glScissor", fmtI((int64_t)x) + "," + fmtI((int64_t)y) + "," + fmtI((int64_t)width) + "," + fmtI((int64_t)height));
}

// glTexParameterf [SKALAR]
inline void rec_glTexParameterf(uint32_t target, uint32_t pname, float param) {
    std::lock_guard<std::mutex> lock(Mutex());
    logCall("glTexParameterf", fmtU(target) + "," + fmtU(pname) + "," + fmtF(param));
}

// glTexParameteri [SKALAR]
inline void rec_glTexParameteri(uint32_t target, uint32_t pname, int32_t param) {
    std::lock_guard<std::mutex> lock(Mutex());
    logCall("glTexParameteri", fmtU(target) + "," + fmtU(pname) + "," + fmtI((int64_t)param));
}

// glUniform1i [SKALAR]
inline void rec_glUniform1i(int32_t location, int32_t v0) {
    std::lock_guard<std::mutex> lock(Mutex());
    logCall("glUniform1i", fmtI((int64_t)location) + "," + fmtI((int64_t)v0));
}

// glViewport [SKALAR]
inline void rec_glViewport(int32_t x, int32_t y, int32_t width, int32_t height) {
    std::lock_guard<std::mutex> lock(Mutex());
    logCall("glViewport", fmtI((int64_t)x) + "," + fmtI((int64_t)y) + "," + fmtI((int64_t)width) + "," + fmtI((int64_t)height));
}

// glAttachShader [HANDLE_IN]
inline void rec_glAttachShader(uint32_t program, uint32_t shader) {
    std::lock_guard<std::mutex> lock(Mutex());
    logCall("glAttachShader", fmtHandle("program", program) + "," + fmtHandle("shader", shader));
}

// glBindBuffer [HANDLE_IN]
inline void rec_glBindBuffer(uint32_t target, uint32_t buffer) {
    std::lock_guard<std::mutex> lock(Mutex());

    if (target == 0x8892) S().boundArrayBuffer = buffer;       // ARRAY_BUFFER
    if (target == 0x8893) S().boundElementBuffer = buffer;     // ELEMENT_ARRAY_BUFFER
    logCall("glBindBuffer", fmtU(target) + "," + fmtHandle("buffer", buffer));
}

// glBindFramebuffer [HANDLE_IN]
inline void rec_glBindFramebuffer(uint32_t target, uint32_t framebuffer) {
    std::lock_guard<std::mutex> lock(Mutex());
    logCall("glBindFramebuffer", fmtU(target) + "," + fmtHandle("framebuffer", framebuffer));
}

// glBindRenderbuffer [HANDLE_IN]
inline void rec_glBindRenderbuffer(uint32_t target, uint32_t renderbuffer) {
    std::lock_guard<std::mutex> lock(Mutex());
    logCall("glBindRenderbuffer", fmtU(target) + "," + fmtHandle("renderbuffer", renderbuffer));
}

// glBindTexture [HANDLE_IN]
inline void rec_glBindTexture(uint32_t target, uint32_t texture) {
    std::lock_guard<std::mutex> lock(Mutex());
    logCall("glBindTexture", fmtU(target) + "," + fmtHandle("texture", texture));
}

// glCompileShader [HANDLE_IN]
inline void rec_glCompileShader(uint32_t shader) {
    std::lock_guard<std::mutex> lock(Mutex());
    logCall("glCompileShader", fmtHandle("shader", shader));
}

// glDeleteProgram [HANDLE_IN]
inline void rec_glDeleteProgram(uint32_t program) {
    std::lock_guard<std::mutex> lock(Mutex());

    logCall("glDeleteProgram", deleteOne("program", program));
}

// glDeleteShader [HANDLE_IN]
inline void rec_glDeleteShader(uint32_t shader) {
    std::lock_guard<std::mutex> lock(Mutex());

    logCall("glDeleteShader", deleteOne("shader", shader));
}

// glFramebufferRenderbuffer [HANDLE_IN]
inline void rec_glFramebufferRenderbuffer(uint32_t target, uint32_t attachment, uint32_t renderbuffertarget, uint32_t renderbuffer) {
    std::lock_guard<std::mutex> lock(Mutex());
    logCall("glFramebufferRenderbuffer", fmtU(target) + "," + fmtU(attachment) + "," + fmtU(renderbuffertarget) + "," + fmtHandle("renderbuffer", renderbuffer));
}

// glFramebufferTexture2D [HANDLE_IN]
inline void rec_glFramebufferTexture2D(uint32_t target, uint32_t attachment, uint32_t textarget, uint32_t texture, int32_t level) {
    std::lock_guard<std::mutex> lock(Mutex());
    logCall("glFramebufferTexture2D", fmtU(target) + "," + fmtU(attachment) + "," + fmtU(textarget) + "," + fmtHandle("texture", texture) + "," + fmtI((int64_t)level));
}

// glLinkProgram [HANDLE_IN]
inline void rec_glLinkProgram(uint32_t program) {
    std::lock_guard<std::mutex> lock(Mutex());
    logCall("glLinkProgram", fmtHandle("program", program));
}

// glUseProgram [HANDLE_IN]
inline void rec_glUseProgram(uint32_t program) {
    std::lock_guard<std::mutex> lock(Mutex());
    logCall("glUseProgram", fmtHandle("program", program));
}

// glCreateProgram [HANDLE_OUT]
inline uint32_t rec_glCreateProgram(void) {
    std::lock_guard<std::mutex> lock(Mutex());

    uint32_t id = S().createFail ? 0 : allocHandle("program");
    logCall("glCreateProgram", "->" + fmtHandle("program", id));
    return id;
}

// glCreateShader [HANDLE_OUT]
inline uint32_t rec_glCreateShader(uint32_t type) {
    std::lock_guard<std::mutex> lock(Mutex());

    uint32_t id = S().createFail ? 0 : allocHandle("shader");
    logCall("glCreateShader", fmtU(type) + "->" + fmtHandle("shader", id));
    return id;
}

// glGenBuffers [HANDLE_OUT]
inline void rec_glGenBuffers(int32_t n, uint32_t* buffers) {
    std::lock_guard<std::mutex> lock(Mutex());

    std::string ids;
    for (int32_t i = 0; i < n; ++i) {
        uint32_t id = allocHandle("buffer");
        if (buffers) buffers[i] = id;
        ids += (i ? "," : "") + fmtHandle("buffer", id);
    }
    logCall("glGenBuffers", fmtI(n) + "->[" + ids + "]");
}

// glGenFramebuffers [HANDLE_OUT]
inline void rec_glGenFramebuffers(int32_t n, uint32_t* framebuffers) {
    std::lock_guard<std::mutex> lock(Mutex());

    std::string ids;
    for (int32_t i = 0; i < n; ++i) {
        uint32_t id = allocHandle("framebuffer");
        if (framebuffers) framebuffers[i] = id;
        ids += (i ? "," : "") + fmtHandle("framebuffer", id);
    }
    logCall("glGenFramebuffers", fmtI(n) + "->[" + ids + "]");
}

// glGenRenderbuffers [HANDLE_OUT]
inline void rec_glGenRenderbuffers(int32_t n, uint32_t* renderbuffers) {
    std::lock_guard<std::mutex> lock(Mutex());

    std::string ids;
    for (int32_t i = 0; i < n; ++i) {
        uint32_t id = allocHandle("renderbuffer");
        if (renderbuffers) renderbuffers[i] = id;
        ids += (i ? "," : "") + fmtHandle("renderbuffer", id);
    }
    logCall("glGenRenderbuffers", fmtI(n) + "->[" + ids + "]");
}

// glGenTextures [HANDLE_OUT]
inline void rec_glGenTextures(int32_t n, uint32_t* textures) {
    std::lock_guard<std::mutex> lock(Mutex());

    std::string ids;
    for (int32_t i = 0; i < n; ++i) {
        uint32_t id = allocHandle("texture");
        if (textures) textures[i] = id;
        ids += (i ? "," : "") + fmtHandle("texture", id);
    }
    logCall("glGenTextures", fmtI(n) + "->[" + ids + "]");
}

// glDeleteBuffers [HANDLE_DELARR]
inline void rec_glDeleteBuffers(int32_t n, const uint32_t* buffers) {
    std::lock_guard<std::mutex> lock(Mutex());

    std::string ids;
    for (int32_t i = 0; i < n; ++i)
        ids += (i ? "," : "") +
               deleteOne("buffer", buffers ? buffers[i] : 0);
    logCall("glDeleteBuffers", fmtI(n) + ",[" + ids + "]");
}

// glDeleteFramebuffers [HANDLE_DELARR]
inline void rec_glDeleteFramebuffers(int32_t n, const uint32_t* framebuffers) {
    std::lock_guard<std::mutex> lock(Mutex());

    std::string ids;
    for (int32_t i = 0; i < n; ++i)
        ids += (i ? "," : "") +
               deleteOne("framebuffer", framebuffers ? framebuffers[i] : 0);
    logCall("glDeleteFramebuffers", fmtI(n) + ",[" + ids + "]");
}

// glDeleteRenderbuffers [HANDLE_DELARR]
inline void rec_glDeleteRenderbuffers(int32_t n, const uint32_t* renderbuffers) {
    std::lock_guard<std::mutex> lock(Mutex());

    std::string ids;
    for (int32_t i = 0; i < n; ++i)
        ids += (i ? "," : "") +
               deleteOne("renderbuffer", renderbuffers ? renderbuffers[i] : 0);
    logCall("glDeleteRenderbuffers", fmtI(n) + ",[" + ids + "]");
}

// glDeleteTextures [HANDLE_DELARR]
inline void rec_glDeleteTextures(int32_t n, const uint32_t* textures) {
    std::lock_guard<std::mutex> lock(Mutex());

    std::string ids;
    for (int32_t i = 0; i < n; ++i)
        ids += (i ? "," : "") +
               deleteOne("texture", textures ? textures[i] : 0);
    logCall("glDeleteTextures", fmtI(n) + ",[" + ids + "]");
}

// glBufferData [BUFFER_IN]
inline void rec_glBufferData(uint32_t target, intptr_t size, const void* data, uint32_t usage) {
    std::lock_guard<std::mutex> lock(Mutex());

    logCall("glBufferData", fmtU(target) + "," + fmtI((int64_t)size) + "," + fmtBuf((const void*)data, (int64_t)(size)) + "," + fmtU(usage));
}

// glCompressedTexImage2D [BUFFER_IN]
inline void rec_glCompressedTexImage2D(uint32_t target, int32_t level, uint32_t internalformat, int32_t width, int32_t height, int32_t border, int32_t imageSize, const void* data) {
    std::lock_guard<std::mutex> lock(Mutex());

    logCall("glCompressedTexImage2D", fmtU(target) + "," + fmtI((int64_t)level) + "," + fmtU(internalformat) + "," + fmtI((int64_t)width) + "," + fmtI((int64_t)height) + "," + fmtI((int64_t)border) + "," + fmtI((int64_t)imageSize) + "," + fmtBuf((const void*)data, (int64_t)(imageSize)));
}

// glTexImage2D [BUFFER_IN]
inline void rec_glTexImage2D(uint32_t target, int32_t level, int32_t internalformat, int32_t width, int32_t height, int32_t border, uint32_t format, uint32_t type, const void* pixels) {
    std::lock_guard<std::mutex> lock(Mutex());

    int b = bpp(format, type);
    std::string px = !pixels ? "null"
        : b == 0 ? (S().flags |= kFlagNoHash, std::string("nohash"))
        : fmtBuf(pixels, (int64_t)width * height * b);
    logCall("glTexImage2D", fmtU(target) + "," + fmtI(level) + "," +
            fmtI(internalformat) + "," + fmtI(width) + "x" + fmtI(height) +
            "," + fmtI(border) + "," + fmtU(format) + "," + fmtU(type) +
            "," + px);
}

// glUniform1fv [BUFFER_IN]
inline void rec_glUniform1fv(int32_t location, int32_t count, const float* value) {
    std::lock_guard<std::mutex> lock(Mutex());

    logCall("glUniform1fv", fmtI((int64_t)location) + "," + fmtI((int64_t)count) + "," + fmtBuf((const void*)value, (int64_t)(count*4)));
}

// glUniform2fv [BUFFER_IN]
inline void rec_glUniform2fv(int32_t location, int32_t count, const float* value) {
    std::lock_guard<std::mutex> lock(Mutex());

    logCall("glUniform2fv", fmtI((int64_t)location) + "," + fmtI((int64_t)count) + "," + fmtBuf((const void*)value, (int64_t)(count*8)));
}

// glUniform3fv [BUFFER_IN]
inline void rec_glUniform3fv(int32_t location, int32_t count, const float* value) {
    std::lock_guard<std::mutex> lock(Mutex());

    logCall("glUniform3fv", fmtI((int64_t)location) + "," + fmtI((int64_t)count) + "," + fmtBuf((const void*)value, (int64_t)(count*12)));
}

// glUniform4fv [BUFFER_IN]
inline void rec_glUniform4fv(int32_t location, int32_t count, const float* value) {
    std::lock_guard<std::mutex> lock(Mutex());

    logCall("glUniform4fv", fmtI((int64_t)location) + "," + fmtI((int64_t)count) + "," + fmtBuf((const void*)value, (int64_t)(count*16)));
}

// glUniformMatrix3fv [BUFFER_IN]
inline void rec_glUniformMatrix3fv(int32_t location, int32_t count, unsigned char transpose, const float* value) {
    std::lock_guard<std::mutex> lock(Mutex());

    logCall("glUniformMatrix3fv", fmtI((int64_t)location) + "," + fmtI((int64_t)count) + "," + fmtU(transpose) + "," + fmtBuf((const void*)value, (int64_t)(count*36)));
}

// glUniformMatrix4fv [BUFFER_IN]
inline void rec_glUniformMatrix4fv(int32_t location, int32_t count, unsigned char transpose, const float* value) {
    std::lock_guard<std::mutex> lock(Mutex());

    logCall("glUniformMatrix4fv", fmtI((int64_t)location) + "," + fmtI((int64_t)count) + "," + fmtU(transpose) + "," + fmtBuf((const void*)value, (int64_t)(count*64)));
}

// glVertexAttrib4fv [BUFFER_IN]
inline void rec_glVertexAttrib4fv(uint32_t index, const float* v) {
    std::lock_guard<std::mutex> lock(Mutex());

    logCall("glVertexAttrib4fv", fmtU(index) + "," + fmtBuf((const void*)v, (int64_t)(16)));
}

// glBindAttribLocation [STRING_IN]
inline void rec_glBindAttribLocation(uint32_t program, uint32_t index, const char* name) {
    std::lock_guard<std::mutex> lock(Mutex());
    logCall("glBindAttribLocation", fmtHandle("program", program) + "," + fmtU(index) + "," + fmtStr(name));
}

// glShaderSource [STRING_IN]
inline void rec_glShaderSource(uint32_t shader, int32_t count, const char* const* string, const int32_t* length) {
    std::lock_guard<std::mutex> lock(Mutex());

    std::string all;
    for (int32_t i = 0; i < count; ++i) {
        const char* s = string ? string[i] : nullptr;
        int64_t len = !s ? 0 : (length && length[i] >= 0
                                 ? length[i] : (int64_t)std::strlen(s));
        all += fmtBuf(s, len) + ";";
    }
    logCall("glShaderSource", fmtHandle("shader", shader) + "," +
            fmtI(count) + "," + all);
}

// glCheckFramebufferStatus [QUERY]
inline uint32_t rec_glCheckFramebufferStatus(uint32_t target) {
    std::lock_guard<std::mutex> lock(Mutex());

    logCall("glCheckFramebufferStatus", fmtU(target) + "->" + fmtU(S().fbStatus));
    return S().fbStatus;
}

// glGetAttribLocation [QUERY]
inline int32_t rec_glGetAttribLocation(uint32_t program, const char* name) {
    std::lock_guard<std::mutex> lock(Mutex());

    int32_t loc = location(program, name);
    logCall("glGetAttribLocation", fmtHandle("program", program) + "," +
            fmtStr(name) + "->" + fmtI(loc));
    return loc;
}

// glGetError [QUERY]
inline uint32_t rec_glGetError(void) {
    std::lock_guard<std::mutex> lock(Mutex());

    uint32_t e = 0;
    if (!S().errorQueue.empty()) {
        e = S().errorQueue.front();
        S().errorQueue.erase(S().errorQueue.begin());
    }
    logCall("glGetError", "->" + fmtU(e));
    return e;
}

// glGetIntegerv [QUERY]
inline void rec_glGetIntegerv(uint32_t pname, int32_t* data) {
    std::lock_guard<std::mutex> lock(Mutex());

    // Jumlah int per pname: VIEWPORT/SCISSOR_BOX=4,
    // MAX_VIEWPORT_DIMS/ALIASED_*_RANGE=2, sisanya 1.
    int cnt = (pname == 0x0BA2 || pname == 0x0C10) ? 4
            : (pname == 0x0D3A || pname == 0x846D || pname == 0x846E) ? 2 : 1;
    std::string vals;
    for (int i = 0; i < cnt; ++i) {
        int32_t v = scriptInt(1, pname, 0);
        if (data) data[i] = v;
        vals += (i ? "," : "") + fmtI(v);
    }
    logCall("glGetIntegerv", fmtU(pname) + "->[" + vals + "]");
}

// glGetProgramiv [QUERY]
inline void rec_glGetProgramiv(uint32_t program, uint32_t pname, int32_t* params) {
    std::lock_guard<std::mutex> lock(Mutex());

    int32_t def = pname == 0x8B82 ? (S().linkOk ? 1 : 0)          // LINK_STATUS
                : pname == 0x8B84 ? (int32_t)S().infoLog.size() + 1
                : pname == 0x8B83 ? 1 : 0;  // VALIDATE_STATUS
    int32_t v = scriptInt(2, pname, def);
    if (params) *params = v;
    logCall("glGetProgramiv", fmtHandle("program", program) + "," +
            fmtU(pname) + "->" + fmtI(v));
}

// glGetShaderiv [QUERY]
inline void rec_glGetShaderiv(uint32_t shader, uint32_t pname, int32_t* params) {
    std::lock_guard<std::mutex> lock(Mutex());

    int32_t def = pname == 0x8B81 ? (S().compileOk ? 1 : 0)       // COMPILE_STATUS
                : pname == 0x8B84 ? (int32_t)S().infoLog.size() + 1
                : pname == 0x8B4F ? 1 : 0;  // SHADER_TYPE kasar; skrip bila dibaca
    int32_t v = scriptInt(3, pname, def);
    if (params) *params = v;
    logCall("glGetShaderiv", fmtHandle("shader", shader) + "," +
            fmtU(pname) + "->" + fmtI(v));
}

// glGetString [QUERY]
inline const unsigned char* rec_glGetString(uint32_t name) {
    std::lock_guard<std::mutex> lock(Mutex());

    auto it = S().stringTable.find(name);
    const char* s = it == S().stringTable.end() ? "" : it->second.c_str();
    logCall("glGetString", fmtU(name) + "->" + fmtStr(s));
    return (const unsigned char*)s;
}

// glGetUniformLocation [QUERY]
inline int32_t rec_glGetUniformLocation(uint32_t program, const char* name) {
    std::lock_guard<std::mutex> lock(Mutex());

    int32_t loc = location(program, name);
    logCall("glGetUniformLocation", fmtHandle("program", program) + "," +
            fmtStr(name) + "->" + fmtI(loc));
    return loc;
}

// glDrawElements [PTR_OFF]
inline void rec_glDrawElements(uint32_t mode, int32_t count, uint32_t type, const void* indices) {
    std::lock_guard<std::mutex> lock(Mutex());

    // indices = offset bila ELEMENT_ARRAY_BUFFER terikat/nilai
    // kecil: rentang vertex tak diketahui -> attrib CPU
    // cpu-unhashed + flag. Pointer CPU: hash indeks + hash
    // tertunda attrib per indeks. Type indeks tak dikenal
    // (selain UBYTE/USHORT/UINT) = flag, bukan tebakan 4B.
    std::string idx;
    std::string va;
    int sz = type == 0x1401 ? 1 : type == 0x1403 ? 2
           : type == 0x1405 ? 4 : 0;
    if (count < 0 || !sz) {
        S().flags |= kFlagNoHash;
        idx = "badargs";
        va = fmtDrawAttribs(nullptr, 0, 0, true, false);
    } else if (S().boundElementBuffer ||
               (uintptr_t)indices < 0x10000) {
        idx = fmtPtr(indices);
        va = fmtDrawAttribs(nullptr, 0, count, true, false);
    } else if ((int64_t)count * sz >
               (int64_t)State::kHashCap) {
        S().flags |= kFlagOversize;
        idx = "oversize/" + std::to_string(count);
        va = fmtDrawAttribs(nullptr, 0, count, true, false);
    } else {
        idx = fmtBuf(indices, (int64_t)count * sz);
        std::vector<uint32_t> norm;
        norm.reserve((size_t)count);
        const unsigned char* raw =
            static_cast<const unsigned char*>(indices);
        for (int32_t i = 0; i < count; ++i) {
            uint32_t v = 0;
            std::memcpy(&v, raw + (size_t)i * sz, (size_t)sz);
            norm.push_back(v);
        }
        va = fmtDrawAttribs(norm.data(), 0, count, true, true);
    }
    logCall("glDrawElements", fmtU(mode) + "," + fmtI(count) + "," +
            fmtU(type) + "," + idx + "|" + va);
}

// glVertexAttribPointer [PTR_OFF]
inline void rec_glVertexAttribPointer(uint32_t index, int32_t size, uint32_t type, unsigned char normalized, int32_t stride, const void* pointer) {
    std::lock_guard<std::mutex> lock(Mutex());

    // Isi array CPU tidak di-hash di sini (panjang belum
    // diketahui): state dicatat, hash tertunda saat draw
    // berikutnya (fmtDrawAttribs). size/type/stride invalid
    // langsung flag agar tak menunggu draw yang mungkin absen.
    AttribState& a = S().attribs[index];
    bool wasEnabled = a.enabled;
    a = AttribState{};
    a.enabled = wasEnabled;
    a.set = true;
    a.size = size; a.type = type;
    a.normalized = normalized != 0; a.stride = stride;
    if (!attribElemBytes(a) || stride < 0)
        S().flags |= kFlagNoHash;
    std::string p;
    if (S().boundArrayBuffer || (uintptr_t)pointer < 0x10000) {
        a.cpu = false;
        a.boundBuffer = S().boundArrayBuffer;
        a.offset = (uintptr_t)pointer;
        p = fmtPtr(pointer);
    } else {
        a.cpu = true;
        a.ptr = static_cast<const unsigned char*>(pointer);
        p = "cpu-deferred";
    }
    logCall("glVertexAttribPointer", fmtU(index) + "," + fmtI(size) +
            "," + fmtU(type) + "," + fmtU(normalized) + "," +
            fmtI(stride) + "," + p);
}

// glGetProgramInfoLog [BUFFER_OUT]
inline void rec_glGetProgramInfoLog(uint32_t program, int32_t bufSize, int32_t* length, char* infoLog) {
    std::lock_guard<std::mutex> lock(Mutex());

    writeInfoLog(bufSize, length, infoLog);
    logCall("glGetProgramInfoLog", fmtHandle("program", program) + "," +
            fmtI(bufSize) + "->" + fmtStr(infoLog));
}

// glGetShaderInfoLog [BUFFER_OUT]
inline void rec_glGetShaderInfoLog(uint32_t shader, int32_t bufSize, int32_t* length, char* infoLog) {
    std::lock_guard<std::mutex> lock(Mutex());

    writeInfoLog(bufSize, length, infoLog);
    logCall("glGetShaderInfoLog", fmtHandle("shader", shader) + "," +
            fmtI(bufSize) + "->" + fmtStr(infoLog));
}

// glReadPixels [BUFFER_OUT]
inline void rec_glReadPixels(int32_t x, int32_t y, int32_t width, int32_t height, uint32_t format, uint32_t type, void* pixels) {
    std::lock_guard<std::mutex> lock(Mutex());

    int b = bpp(format, type);
    int64_t n = b ? (int64_t)width * height * b : 0;
    if (!b) S().flags |= kFlagNoHash;
    if (pixels && n > 0 && n <= (int64_t)State::kHashCap)
        for (int64_t i = 0; i < n; ++i)
            ((unsigned char*)pixels)[i] = (unsigned char)(i * 31 + 7);
    logCall("glReadPixels", fmtI(x) + "," + fmtI(y) + "," +
            fmtI(width) + "x" + fmtI(height) + "," + fmtU(format) +
            "," + fmtU(type) + "->pattern[" + fmtI(n) + "]");
}

// glAlphaFuncQCOM [SKALAR]
inline void rec_glAlphaFuncQCOM(uint32_t func, float ref) {
    std::lock_guard<std::mutex> lock(Mutex());
    logCall("glAlphaFuncQCOM", fmtU(func) + "," + fmtF(ref));
}

// eglGetSystemTimeNV [QUERY]
inline uint64_t rec_eglGetSystemTimeNV(void) {
    std::lock_guard<std::mutex> lock(Mutex());

    uint64_t t = S().timeNV;
    logCall("eglGetSystemTimeNV", "->" + std::to_string(t));
    return t;
}

// eglGetSystemTimeFrequencyNV [QUERY]
inline uint64_t rec_eglGetSystemTimeFrequencyNV(void) {
    std::lock_guard<std::mutex> lock(Mutex());

    logCall("eglGetSystemTimeFrequencyNV",
            "->" + std::to_string(S().freqNV));
    return S().freqNV;
}

struct EntryPoint { const char* name; void* fn; const char* category; bool dynamic; };
inline const EntryPoint kEntryPoints[] = {
    {"eglGetDisplay", (void*)&rec_eglGetDisplay, "EGL", false},
    {"eglGetProcAddress", (void*)&rec_eglGetProcAddress, "EGL", false},
    {"eglQueryString", (void*)&rec_eglQueryString, "EGL", false},
    {"glActiveTexture", (void*)&rec_glActiveTexture, "SKALAR", false},
    {"glBlendFunc", (void*)&rec_glBlendFunc, "SKALAR", false},
    {"glBlendFuncSeparate", (void*)&rec_glBlendFuncSeparate, "SKALAR", false},
    {"glClear", (void*)&rec_glClear, "SKALAR", false},
    {"glClearColor", (void*)&rec_glClearColor, "SKALAR", false},
    {"glClearDepthf", (void*)&rec_glClearDepthf, "SKALAR", false},
    {"glClearStencil", (void*)&rec_glClearStencil, "SKALAR", false},
    {"glCullFace", (void*)&rec_glCullFace, "SKALAR", false},
    {"glDepthFunc", (void*)&rec_glDepthFunc, "SKALAR", false},
    {"glDepthMask", (void*)&rec_glDepthMask, "SKALAR", false},
    {"glDisable", (void*)&rec_glDisable, "SKALAR", false},
    {"glDisableVertexAttribArray", (void*)&rec_glDisableVertexAttribArray, "SKALAR", false},
    {"glDrawArrays", (void*)&rec_glDrawArrays, "SKALAR", false},
    {"glEnable", (void*)&rec_glEnable, "SKALAR", false},
    {"glEnableVertexAttribArray", (void*)&rec_glEnableVertexAttribArray, "SKALAR", false},
    {"glFrontFace", (void*)&rec_glFrontFace, "SKALAR", false},
    {"glHint", (void*)&rec_glHint, "SKALAR", false},
    {"glPolygonOffset", (void*)&rec_glPolygonOffset, "SKALAR", false},
    {"glRenderbufferStorage", (void*)&rec_glRenderbufferStorage, "SKALAR", false},
    {"glScissor", (void*)&rec_glScissor, "SKALAR", false},
    {"glTexParameterf", (void*)&rec_glTexParameterf, "SKALAR", false},
    {"glTexParameteri", (void*)&rec_glTexParameteri, "SKALAR", false},
    {"glUniform1i", (void*)&rec_glUniform1i, "SKALAR", false},
    {"glViewport", (void*)&rec_glViewport, "SKALAR", false},
    {"glAttachShader", (void*)&rec_glAttachShader, "HANDLE_IN", false},
    {"glBindBuffer", (void*)&rec_glBindBuffer, "HANDLE_IN", false},
    {"glBindFramebuffer", (void*)&rec_glBindFramebuffer, "HANDLE_IN", false},
    {"glBindRenderbuffer", (void*)&rec_glBindRenderbuffer, "HANDLE_IN", false},
    {"glBindTexture", (void*)&rec_glBindTexture, "HANDLE_IN", false},
    {"glCompileShader", (void*)&rec_glCompileShader, "HANDLE_IN", false},
    {"glDeleteProgram", (void*)&rec_glDeleteProgram, "HANDLE_IN", false},
    {"glDeleteShader", (void*)&rec_glDeleteShader, "HANDLE_IN", false},
    {"glFramebufferRenderbuffer", (void*)&rec_glFramebufferRenderbuffer, "HANDLE_IN", false},
    {"glFramebufferTexture2D", (void*)&rec_glFramebufferTexture2D, "HANDLE_IN", false},
    {"glLinkProgram", (void*)&rec_glLinkProgram, "HANDLE_IN", false},
    {"glUseProgram", (void*)&rec_glUseProgram, "HANDLE_IN", false},
    {"glCreateProgram", (void*)&rec_glCreateProgram, "HANDLE_OUT", false},
    {"glCreateShader", (void*)&rec_glCreateShader, "HANDLE_OUT", false},
    {"glGenBuffers", (void*)&rec_glGenBuffers, "HANDLE_OUT", false},
    {"glGenFramebuffers", (void*)&rec_glGenFramebuffers, "HANDLE_OUT", false},
    {"glGenRenderbuffers", (void*)&rec_glGenRenderbuffers, "HANDLE_OUT", false},
    {"glGenTextures", (void*)&rec_glGenTextures, "HANDLE_OUT", false},
    {"glDeleteBuffers", (void*)&rec_glDeleteBuffers, "HANDLE_DELARR", false},
    {"glDeleteFramebuffers", (void*)&rec_glDeleteFramebuffers, "HANDLE_DELARR", false},
    {"glDeleteRenderbuffers", (void*)&rec_glDeleteRenderbuffers, "HANDLE_DELARR", false},
    {"glDeleteTextures", (void*)&rec_glDeleteTextures, "HANDLE_DELARR", false},
    {"glBufferData", (void*)&rec_glBufferData, "BUFFER_IN", false},
    {"glCompressedTexImage2D", (void*)&rec_glCompressedTexImage2D, "BUFFER_IN", false},
    {"glTexImage2D", (void*)&rec_glTexImage2D, "BUFFER_IN", false},
    {"glUniform1fv", (void*)&rec_glUniform1fv, "BUFFER_IN", false},
    {"glUniform2fv", (void*)&rec_glUniform2fv, "BUFFER_IN", false},
    {"glUniform3fv", (void*)&rec_glUniform3fv, "BUFFER_IN", false},
    {"glUniform4fv", (void*)&rec_glUniform4fv, "BUFFER_IN", false},
    {"glUniformMatrix3fv", (void*)&rec_glUniformMatrix3fv, "BUFFER_IN", false},
    {"glUniformMatrix4fv", (void*)&rec_glUniformMatrix4fv, "BUFFER_IN", false},
    {"glVertexAttrib4fv", (void*)&rec_glVertexAttrib4fv, "BUFFER_IN", false},
    {"glBindAttribLocation", (void*)&rec_glBindAttribLocation, "STRING_IN", false},
    {"glShaderSource", (void*)&rec_glShaderSource, "STRING_IN", false},
    {"glCheckFramebufferStatus", (void*)&rec_glCheckFramebufferStatus, "QUERY", false},
    {"glGetAttribLocation", (void*)&rec_glGetAttribLocation, "QUERY", false},
    {"glGetError", (void*)&rec_glGetError, "QUERY", false},
    {"glGetIntegerv", (void*)&rec_glGetIntegerv, "QUERY", false},
    {"glGetProgramiv", (void*)&rec_glGetProgramiv, "QUERY", false},
    {"glGetShaderiv", (void*)&rec_glGetShaderiv, "QUERY", false},
    {"glGetString", (void*)&rec_glGetString, "QUERY", false},
    {"glGetUniformLocation", (void*)&rec_glGetUniformLocation, "QUERY", false},
    {"glDrawElements", (void*)&rec_glDrawElements, "PTR_OFF", false},
    {"glVertexAttribPointer", (void*)&rec_glVertexAttribPointer, "PTR_OFF", false},
    {"glGetProgramInfoLog", (void*)&rec_glGetProgramInfoLog, "BUFFER_OUT", false},
    {"glGetShaderInfoLog", (void*)&rec_glGetShaderInfoLog, "BUFFER_OUT", false},
    {"glReadPixels", (void*)&rec_glReadPixels, "BUFFER_OUT", false},
    {"glAlphaFuncQCOM", (void*)&rec_glAlphaFuncQCOM, "SKALAR", true},
    {"eglGetSystemTimeNV", (void*)&rec_eglGetSystemTimeNV, "QUERY", true},
    {"eglGetSystemTimeFrequencyNV", (void*)&rec_eglGetSystemTimeFrequencyNV, "QUERY", true},
};

inline constexpr std::size_t kEntryPointCount =
    sizeof(kEntryPoints) / sizeof(kEntryPoints[0]);
inline constexpr std::size_t kGotEntryPointCount = 74;
inline constexpr std::size_t kDynamicEntryPointCount = 3;
static_assert(kEntryPointCount ==
                  kGotEntryPointCount + kDynamicEntryPointCount,
              "tabel berubah: perbarui hitungan + dokumen batch19");

// Installer: native/gl_installer.h (batch25, pola GotPatch
// wave26/37 + batch17 GotSet, tabel kEntryPoints di atas).
// Fail-closed: preflight 74 slot x 2 DSO = 148 sebelum patch
// apa pun; satu slot absen/duplikat/ekstra gl*|egl* = gagal
// total tanpa patch, mprotect gagal di tengah = patch parsial
// dipulihkan. Slot dinamis tidak punya GOT; dicapai hanya
// lewat rec_eglGetProcAddress. BELUM TERBUKTI di perangkat:
// sebelum case diagnostik gl_installer_diag lulus di perangkat
// nyata, tidak ada case yang boleh mengklaim dari perekam ini.
//
// Banding: log sama persis, flags==0 kedua sisi, jumlah per
// fungsi otomatis ikut dari log. Beda pertama dilaporkan.
inline bool Compare(const State& a, const State& b, std::string* why) {
    // Snapshot tanpa EndWindow pun tidak boleh menyembunyikan
    // attrib CPU enabled yang belum ter-hash.
    if (hasUnhashedCpuAttrib(a) || hasUnhashedCpuAttrib(b)) {
        *why = "vertex-attrib CPU enabled belum ter-hash";
        return false;
    }
    if (a.flags || b.flags) {
        *why = "flags orig=" + fmtU(a.flags) + " rev=" + fmtU(b.flags);
        return false;
    }
    if (a.log.size() != b.log.size()) {
        *why = "jumlah panggilan " + std::to_string(a.log.size()) +
               " vs " + std::to_string(b.log.size());
        return false;
    }
    for (size_t i = 0; i < a.log.size(); ++i)
        if (a.log[i] != b.log[i]) {
            *why = "beda di #" + std::to_string(i) + ": " + a.log[i] +
                   " vs " + b.log[i];
            return false;
        }
    return true;
}
}  // namespace glrec

