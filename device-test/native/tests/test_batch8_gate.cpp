// DRAFT batch8 slice C: 28 adapter gate/tail/skeleton
// yang dinilai A/B langsung sah (lihat C-gate-tail.md).
// HEAD 54b569f, verified 12.636/18.265, ADB offline --
// file ini BELUM jalan di perangkat, BELUM TERBUKTI.
// Integrator: pindahkan ke device-test/native/tests/
// (mis. test_batch8_gate.cpp), ganti include di bawah
// menjadi "../framework.h", regen cases.inc/ledger.inc
// lewat device-test/tools/gen_includes.py, build+run;
// apply_verified hanya simbol yang case-nya lulus.
//
// Kriteria klaim (preseden batch5_small 9 tail GOT-
// recorder + batch7_sisa gate dua cabang): SELURUH
// badan terlatih A/B persis -- semua cabang skrip di
// bawah, argumen/return/store/global teramati lewat
// GOT-recorder atau snapshot ternormalisasi; isi
// seberang sink TIDAK diklaim. Satu DT_TEST per
// fungsi, literal mangled di daftar + dipanggil
// literal di body, alamat orig wajib base+alamat
// ledger, slot GOT sink wajib >=1 per sisi (nama
// polos + rev_), global rev wajib ter-resolve --
// selain itu setup gagal eksplisit (check false),
// klaim tidak naik. Preset sink/flag/argumen diubah
// antar panggilan dalam skrip (mutasi); reentransi
// tidak dilatih (badan gate/tail tanpa callback ke
// klaim; callback plate/remove hanya identitasnya
// yang dibandingkan, tidak dijalankan recorder).
//
// TIDAK di file ini (C-gate-tail.md): parsial
// _rwOpenGLRasterRenderFast (callee _ZL direct-bl,
// tanpa GOT), CAEAudioHardware::PlayTrack
// (divergensi AND bool>1 rev), CWaterLevel::
// HandleBeachToysStuff (guard statik tak teramati);
// mustahil IdleThread (b . tak kembali),
// CPlayerSkin::RenderFrontendSkinEdit (deref [0x8]).
// UNCHECKED: isi seberang sink, identitas callback
// rev bila revFn(_ZL...) tak ter-resolve (pointer
// asing non-null di posisi callback ditag nama
// callback, preseden wrapperTag batch5_small),
// byte bool global >1, kesetaraan target terkunci
// 12527bfd (bukti source/disasm ab39a4ce).
#include "../framework.h"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <dlfcn.h>
#include <elf.h>
#include <functional>
#include <initializer_list>
#include <string>
#include <sys/mman.h>
#include <unistd.h>
#include <utility>
#include <vector>

namespace batch8gate {

constexpr size_t kArenaSize = 0x10000;
alignas(16) unsigned char g_arena[2][kArenaSize];
int g_side = 0;
uintptr_t g_origBase = 0;
std::vector<std::string> g_log;
long long g_preset[8] = {};
void* g_presetPtr = nullptr;

std::string num(long long v) { return std::to_string(v); }
std::string fbits(float v) {
    uint32_t u; std::memcpy(&u, &v, 4);
    char b[16]; std::snprintf(b, sizeof b, "%08x", u); return b;
}
void logLine(const std::string& s) { g_log.push_back(s); }

struct Named { void* p[2]; size_t size; const char* name; };
std::vector<Named> g_named;
void registerNamed(void* o, void* r, const char* name,
                   size_t size = 0) {
    for (auto& e : g_named)
        if (e.p[0] == o && e.p[1] == r) return;
    g_named.push_back({{o, r}, size, name});
}
std::string ptrTag(const void* p) {
    if (!p) return "null";
    uintptr_t v = reinterpret_cast<uintptr_t>(p);
    for (auto& e : g_named) {
        uintptr_t base = reinterpret_cast<uintptr_t>(e.p[g_side]);
        if (base && v >= base &&
            (e.size ? v < base + e.size : v == base))
            return v == base
                       ? e.name
                       : std::string(e.name) + "+" +
                             num((long long)(v - base));
    }
    uintptr_t arena = reinterpret_cast<uintptr_t>(g_arena[g_side]);
    if (v >= arena && v < arena + kArenaSize)
        return "arena+" + num((long long)(v - arena));
    return "asing";
}
std::string strTag(const char* s) {
    if (!s) return "null";
    uintptr_t v = reinterpret_cast<uintptr_t>(s);
    uintptr_t arena = reinterpret_cast<uintptr_t>(g_arena[g_side]);
    if (v >= arena && v < arena + kArenaSize)
        return std::string("\"") + s + "\"";
    return "asing";
}
// Posisi callback: orig wajib alamat ledger persis;
// rev wajib revFn(nama) bila ter-resolve, selain itu
// pointer asing non-null ditag nama (UNCHECKED).
dt::Ctx* g_ctx = nullptr;
std::string cbTag(const void* p, uintptr_t origAddr,
                  const char* revMangled, const char* name) {
    if (!p) return "null";
    if (g_side == 0)
        return reinterpret_cast<uintptr_t>(p) ==
                       g_origBase + origAddr
                   ? name
                   : "asing";
    void* r = g_ctx ? g_ctx->revFn(revMangled) : nullptr;
    if (r) return p == r ? name : "asing";
    std::string t = ptrTag(p);
    return t == "asing" ? name : t;
}

struct Fab {
    int side = 0; size_t cur = 0;
    void* alloc(size_t n, size_t al = 16) {
        cur = (cur + al - 1) & ~(al - 1);
        void* p = g_arena[side] + cur; cur += n; return p;
    }
    unsigned char* obj(size_t n, int seed = 7) {
        auto* p = static_cast<unsigned char*>(alloc(n));
        for (size_t i = 0; i < n; ++i)
            p[i] = (unsigned char)((i * 31 + seed * 17 + 5) & 0xFF);
        return p;
    }
    char* str(const char* s) {
        size_t n = std::strlen(s) + 1;
        char* p = static_cast<char*>(alloc(n, 1));
        std::memcpy(p, s, n); return p;
    }
};
std::string hashBytes(const unsigned char* p, size_t n) {
    uint64_t h = 1469598103934665603ull;
    for (size_t i = 0; i < n; ++i) { h ^= p[i]; h *= 1099511628211ull; }
    char b[24];
    std::snprintf(b, sizeof b, "%016llx", (unsigned long long)h);
    return b;
}

// ------------------------------------------------------------ GOT
std::vector<void**> findGotSlots(void* fnPtr, const char* name) {
    std::vector<void**> slots; Dl_info info{};
    if (!fnPtr || !dladdr(fnPtr, &info) || !info.dli_fbase)
        return slots;
    uintptr_t base = reinterpret_cast<uintptr_t>(info.dli_fbase);
    const auto* eh = reinterpret_cast<const Elf64_Ehdr*>(base);
    if (std::memcmp(eh->e_ident, ELFMAG, SELFMAG) != 0) return slots;
    const Elf64_Dyn* dyn = nullptr;
    for (int i = 0; i < eh->e_phnum; ++i) {
        const auto* ph = reinterpret_cast<const Elf64_Phdr*>(
            base + eh->e_phoff + i * eh->e_phentsize);
        if (ph->p_type == PT_DYNAMIC)
            dyn = reinterpret_cast<const Elf64_Dyn*>(base + ph->p_vaddr);
    }
    if (!dyn) return slots;
    uintptr_t ranges[2] = {0, 0}; size_t sizes[2] = {0, 0};
    uintptr_t symtab = 0, strtab = 0;
    auto norm = [&](uintptr_t p) { return p >= base ? p : base + p; };
    for (const Elf64_Dyn* d = dyn; d->d_tag != DT_NULL; ++d) {
        if (d->d_tag == DT_JMPREL) ranges[0] = norm(d->d_un.d_ptr);
        if (d->d_tag == DT_PLTRELSZ) sizes[0] = d->d_un.d_val;
        if (d->d_tag == DT_RELA) ranges[1] = norm(d->d_un.d_ptr);
        if (d->d_tag == DT_RELASZ) sizes[1] = d->d_un.d_val;
        if (d->d_tag == DT_SYMTAB) symtab = norm(d->d_un.d_ptr);
        if (d->d_tag == DT_STRTAB) strtab = norm(d->d_un.d_ptr);
    }
    if (!symtab || !strtab) return slots;
    for (int r = 0; r < 2; ++r) {
        if (!ranges[r]) continue;
        for (size_t off = 0; off + sizeof(Elf64_Rela) <= sizes[r];
             off += sizeof(Elf64_Rela)) {
            const auto* rel = reinterpret_cast<const Elf64_Rela*>(
                ranges[r] + off);
            unsigned sym = ELF64_R_SYM(rel->r_info);
            if (!sym) continue;
            const auto* s = reinterpret_cast<const Elf64_Sym*>(
                symtab + sym * sizeof(Elf64_Sym));
            if (std::strcmp(reinterpret_cast<const char*>(
                                strtab + s->st_name), name) == 0)
                slots.push_back(reinterpret_cast<void**>(
                    norm(rel->r_offset)));
        }
    }
    return slots;
}
uintptr_t dsoBase(void* fnPtr) {
    Dl_info info{};
    if (!fnPtr || !dladdr(fnPtr, &info)) return 0;
    return reinterpret_cast<uintptr_t>(info.dli_fbase);
}
struct GotPatch {
    void** slot = nullptr; void* old = nullptr; bool ok = false;
    bool apply(void** s, void* value) {
        slot = s; long ps = sysconf(_SC_PAGESIZE);
        if (!slot || ps <= 0) return false;
        uintptr_t page =
            reinterpret_cast<uintptr_t>(slot) & ~(uintptr_t)(ps - 1);
        if (mprotect(reinterpret_cast<void*>(page),
                     (size_t)ps + sizeof(void*),
                     PROT_READ | PROT_WRITE) != 0)
            return false;
        old = *slot; *slot = value; ok = true; return true;
    }
    void restore() { if (ok && slot) *slot = old; ok = false; }
};
struct Sides {
    std::vector<GotPatch> patches;
    ~Sides() { for (auto& p : patches) p.restore(); }
};
bool patchSink(dt::Ctx& c, Sides& s, void* fnOrig, void* fnRev,
               const char* sink, void* value) {
    int found[2] = {0, 0}; bool ok = true;
    void* fns[2] = {fnOrig, fnRev};
    for (int side = 0; side < 2; ++side) {
        const std::string names[2] = {sink,
                                      std::string("rev_") + sink};
        for (const auto& n : names)
            for (void** slot : findGotSlots(fns[side], n.c_str())) {
                ++found[side]; bool dup = false;
                for (auto& p : s.patches) if (p.slot == slot) dup = true;
                if (dup) continue;
                s.patches.emplace_back();
                if (!s.patches.back().apply(slot, value)) ok = false;
            }
    }
    bool good = ok && found[0] >= 1 && found[1] >= 1;
    c.check(good, (std::string("GOT sink ") + sink).c_str());
    return good;
}
bool claimFn(dt::Ctx& c, const char* mangled, uintptr_t addr,
             void*& o, void*& r) {
    g_ctx = &c;
    o = c.origFn(mangled); r = c.revFn(mangled);
    if (!o || !r) { c.check(false, mangled); return false; }
    if (!g_origBase) g_origBase = dsoBase(o);
    bool ok = g_origBase &&
              reinterpret_cast<uintptr_t>(o) == g_origBase + addr;
    c.check(ok, (std::string(mangled) + " alamat ledger").c_str());
    return ok;
}
// Global per sisi: orig base+alamat, rev revNamed +
// offset; disimpan/dipulihkan utuh sesudah case.
struct GlobalSlot {
    void* p[2] = {nullptr, nullptr}; size_t size = 0;
    std::vector<unsigned char> saved[2];
    void save() {
        for (int s = 0; s < 2; ++s)
            saved[s].assign(static_cast<unsigned char*>(p[s]),
                            static_cast<unsigned char*>(p[s]) + size);
    }
    void restore() {
        for (int s = 0; s < 2; ++s)
            if (p[s] && saved[s].size() == size)
                std::memcpy(p[s], saved[s].data(), size);
    }
    template <typename T> T& v(int side) {
        return *static_cast<T*>(p[side]);
    }
};
struct GlobalGuard {
    std::vector<GlobalSlot*> slots;
    ~GlobalGuard() { for (auto* s : slots) s->restore(); }
};
bool resolveGlobal(dt::Ctx& c, uintptr_t origAddr, size_t offset,
                   std::initializer_list<const char*> revNames,
                   size_t size, const char* name, GlobalSlot& g,
                   GlobalGuard& guard) {
    g.p[0] = reinterpret_cast<void*>(g_origBase + origAddr + offset);
    g.p[1] = nullptr;
    for (const char* n : revNames) {
        void* base = c.revNamedFn(n);
        if (base) {
            g.p[1] = static_cast<char*>(base) + offset;
            break;
        }
    }
    g.size = size;
    bool ok = g_origBase && g.p[1] != nullptr;
    c.check(ok, (std::string("global ") + name).c_str());
    if (!ok) return false;
    g.save(); guard.slots.push_back(&g);
    registerNamed(g.p[0], g.p[1], name, size);
    return true;
}
// Jalankan skrip identik per sisi, bandingkan log
// persis + model-check substring wajib/absen.
bool runBoth(dt::Ctx& c, const char* what,
             const std::function<void(int)>& script,
             std::initializer_list<const char*> want = {},
             std::initializer_list<const char*> absent = {}) {
    std::vector<std::string> logs[2];
    for (int side = 0; side < 2; ++side) {
        g_side = side; g_log.clear();
        std::memset(g_preset, 0, sizeof g_preset);
        g_presetPtr = nullptr;
        script(side);
        logs[side] = g_log;
    }
    bool same = logs[0] == logs[1];
    if (!same) {
        size_t i = 0;
        while (i < logs[0].size() && i < logs[1].size() &&
               logs[0][i] == logs[1][i])
            ++i;
        std::string msg = std::string(what) + " log beda @" +
            num((long long)i) + " orig=" +
            (i < logs[0].size() ? logs[0][i] : "<habis>") +
            " rev=" + (i < logs[1].size() ? logs[1][i] : "<habis>");
        c.check(false, msg.c_str());
        return false;
    }
    std::string joined;
    for (auto& l : logs[0]) joined += l + "\n";
    for (const char* w : want)
        if (joined.find(w) == std::string::npos) {
            c.check(false,
                    (std::string(what) + " model hilang: " + w).c_str());
            return false;
        }
    for (const char* w : absent)
        if (joined.find(w) != std::string::npos) {
            c.check(false,
                    (std::string(what) + " model absen: " + w).c_str());
            return false;
        }
    c.check(true, what);
    return true;
}
Fab makeFab(int side) {
    Fab f; f.side = side;
    for (size_t i = 0; i < kArenaSize; ++i)
        g_arena[side][i] = (unsigned char)((i * 31 + 124) & 0xFF);
    return f;
}

// ------------------------------------------------------------ perekam
void rec_swap() { logLine("OS_ScreenSwapBuffers()"); }
void rec_glHint(uint32_t a, uint32_t b) {
    logLine("glHint(" + num(a) + "," + num(b) + ")");
}
int rec_glGetUniformLocation(uint32_t prog, const char* name) {
    logLine("glGetUniformLocation(" + num(prog) + "," +
            strTag(name) + ")=" + num(g_preset[0]));
    return (int)g_preset[0];
}
void rec_bindActive() { logLine("ES2Texture::BindActiveTextures()"); }
void* rec_customPipeSetup(void* atomic) {
    logLine("CustomPipeAtomicSetup(" + ptrTag(atomic) + ")=" +
            ptrTag(g_presetPtr));
    return g_presetPtr;
}
int rec_buildCreatePipe() {
    logLine("CCustomBuildingPipeline::CreatePipe()=" +
            num(g_preset[0]));
    return (int)g_preset[0];
}
int rec_buildDNCreatePipe() {
    logLine("CCustomBuildingDNPipeline::CreatePipe()=" +
            num(g_preset[1]));
    return (int)g_preset[1];
}
void rec_buildDestroyPipe() {
    logLine("CCustomBuildingPipeline::DestroyPipe()");
}
void rec_buildDNDestroyPipe() {
    logLine("CCustomBuildingDNPipeline::DestroyPipe()");
}
void rec_requestSpecialModel(int model, const char* name, int flags) {
    logLine("RequestSpecialModel(" + num(model) + "," +
            strTag(name) + "," + num(flags) + ")");
}
void rec_loadCollision(float x, float y, float z, int b) {
    logLine("LoadCollision(" + fbits(x) + "," + fbits(y) + "," +
            fbits(z) + "," + num(b) + ")");
}
void rec_loadAllRequested(int b) {
    logLine("LoadAllRequestedModels(" + num(b) + ")");
}
void rec_loadSoundBank(void* self, uint16_t bank, int16_t slot) {
    logLine("CAEMP3BankLoader::LoadSoundBank(" + ptrTag(self) +
            "," + num(bank) + "," + num(slot) + ")");
}
void rec_loadSound(void* self, uint16_t bank, uint16_t sound,
                   int16_t slot) {
    logLine("CAEMP3BankLoader::LoadSound(" + ptrTag(self) + "," +
            num(bank) + "," + num(sound) + "," + num(slot) + ")");
}
void rec_play(void* self, int16_t start, int8_t flags, float vol) {
    logLine("CAEStreamingChannel::Play(" + ptrTag(self) + "," +
            num(start) + "," + num(flags) + "," + fbits(vol) + ")");
}
// Bool slots dibaca mentah (unsigned) agar AND #1 orig/rev
// teramati untuk nilai bool > 1.
void rec_streamPlayTrack(void* self, uint32_t track, int next,
                         uint32_t offset, int flags, unsigned ut,
                         unsigned unt) {
    logLine("CAEStreamThread::PlayTrack(" + ptrTag(self) + "," +
            num(track) + "," + num(next) + "," + num(offset) + "," +
            num(flags) + "," + num(ut) + "," + num(unt) + ")");
}
void rec_furnishShop(void* self, int sub) {
    logLine("FurnishShop(" + ptrTag(self) + "," + num(sub) + ")");
}
void rec_furnishOffice(void* self) {
    logLine("FurnishOffice(" + ptrTag(self) + ")");
}
void rec_furnishLounge(void* self) {
    logLine("FurnishLounge(" + ptrTag(self) + ")");
}
void rec_furnishBedroom(void* self) {
    logLine("FurnishBedroom(" + ptrTag(self) + ")");
}
void rec_furnishKitchen(void* self) {
    logLine("FurnishKitchen(" + ptrTag(self) + ")");
}
void rec_entityCreateRwObject(void* self) {
    logLine("CEntity::CreateRwObject(" + ptrTag(self) + ")");
}
int rec_canSeeWater() {
    logLine("CanSeeWaterFromCurrArea()=" + num(g_preset[0]));
    return (int)g_preset[0];
}
void rec_waterInit() { logLine("WaterLevelInitialise()"); }
void* rec_geomForAllMaterials(void* geom, void* cb, void* data) {
    std::string tag =
        cbTag(cb, 0x6C8ECC, "_ZL16SetCarPlateMatCBP10RpMaterialPv",
              "SetCarPlateMatCB");
    if (tag == "asing")
        tag = cbTag(cb, 0x6C8FBC,
                    "_ZL28SetCarPlateMatAfterUpgradeCBP10RpMaterialPv",
                    "SetCarPlateMatAfterUpgradeCB");
    logLine("RpGeometryForAllMaterials(" + ptrTag(geom) + "," + tag +
            "," + ptrTag(data) + ")=" + ptrTag(g_presetPtr));
    return g_presetPtr;
}
void rec_planeTrailsRender() { logLine("CPlaneTrails::Render()"); }
void rec_removeTxdSlot(int slot) {
    logLine("RemoveTxdSlot(" + num(slot) + ")");
}
void* rec_rasterCreate(int w, int h, int depth, int flags) {
    logLine("RwRasterCreate(" + num(w) + "," + num(h) + "," +
            num(depth) + "," + num(flags) + ")=" +
            ptrTag(g_presetPtr));
    return g_presetPtr;
}
void rec_setupBackBuffer() { logLine("SetupBackBufferVertex()"); }
void rec_lightsNV() { logLine("SetLightsForNightVision()"); }
void rec_lightsIRHeat() {
    logLine("SetLightsForInfraredVisionHeatObjects()");
}
void rec_restoreIRHeat() {
    logLine("RestoreLightsForInfraredVisionHeatObjects()");
}
void rec_lightsIRDefault() {
    logLine("SetLightsForInfraredVisionDefaultObjects()");
}
void* rec_clumpForAllAtomics(void* clump, void* cb, void* data) {
    logLine("RpClumpForAllAtomics(" + ptrTag(clump) + "," +
            cbTag(cb, 0x6E7930, "_Z12RemoveRefsCBP8RpAtomicPv",
                  "RemoveRefsCB") +
            "," + ptrTag(data) + ")=" + ptrTag(g_presetPtr));
    return g_presetPtr;
}

} // namespace batch8gate

using namespace batch8gate;

// 0x26150C 4B tail OS_ScreenSwapBuffers, p utuh.
DT_TEST(batch8_gate, b8_rq_swap_buffers,
        "_Z24RQ_Command_rqSwapBuffersRPc") {
    void *o, *r;
    if (!claimFn(c, "_Z24RQ_Command_rqSwapBuffersRPc", 0x26150C, o, r))
        return;
    Sides s;
    if (!patchSink(c, s, o, r, "_Z20OS_ScreenSwapBuffersv",
                   (void*)&rec_swap))
        return;
    using Fn = void (*)(char*&);
    runBoth(c, "rqSwapBuffers", [&](int side) {
        Fab fab = makeFab(side);
        char* p = fab.str("cursor");
        registerNamed(g_arena[0], g_arena[1], "arena", kArenaSize);
        Fn fn = reinterpret_cast<Fn>(side ? r : o);
        fn(p); fn(p);
        logLine("p=" + ptrTag(p));
    }, {"OS_ScreenSwapBuffers()"});
}

// 0x261510 12B glHint(0x8192,0x1100), p utuh.
DT_TEST(batch8_gate, b8_rq_debug_marker,
        "_Z24RQ_Command_rqDebugMarkerRPc") {
    void *o, *r;
    if (!claimFn(c, "_Z24RQ_Command_rqDebugMarkerRPc", 0x261510, o, r))
        return;
    Sides s;
    if (!patchSink(c, s, o, r, "glHint", (void*)&rec_glHint)) return;
    using Fn = void (*)(char*&);
    runBoth(c, "rqDebugMarker", [&](int side) {
        Fab fab = makeFab(side);
        char* p = fab.str("marker-payload");
        registerNamed(g_arena[0], g_arena[1], "arena", kArenaSize);
        Fn fn = reinterpret_cast<Fn>(side ? r : o);
        fn(p); fn(p);
        logLine("p=" + ptrTag(p));
    }, {"glHint(33170,4352)"});
}

// 0x26151C 44B uniformID=glGetUniformLocation(program,
// name); isDirty/pad utuh, -1 verbatim.
DT_TEST(batch8_gate, b8_es2_shader_binding_setup,
        "_ZN18ES2RQShaderBinding5SetupEjPKc") {
    void *o, *r;
    if (!claimFn(c, "_ZN18ES2RQShaderBinding5SetupEjPKc", 0x26151C,
                 o, r))
        return;
    Sides s;
    if (!patchSink(c, s, o, r, "glGetUniformLocation",
                   (void*)&rec_glGetUniformLocation))
        return;
    using Fn = void (*)(void*, uint32_t, const char*);
    runBoth(c, "ES2RQShaderBinding::Setup", [&](int side) {
        Fab fab = makeFab(side);
        unsigned char* obj = fab.obj(0x10);
        char* name = fab.str("u_mvp");
        Fn fn = reinterpret_cast<Fn>(side ? r : o);
        g_preset[0] = -1; fn(obj, 7, name);
        logLine("obj=" + hashBytes(obj, 0x10));
        g_preset[0] = 42; fn(obj, 0, "");
        logLine("obj=" + hashBytes(obj, 0x10));
        g_preset[0] = 0; fn(obj, 0xFFFFFFFFu, nullptr);
        logLine("obj=" + hashBytes(obj, 0x10));
    }, {"glGetUniformLocation(7,\"u_mvp\")=-1"});
}

// 0x265434 4B tail ES2Texture::BindActiveTextures.
DT_TEST(batch8_gate, b8_es2_bind_active_textures,
        "_Z21ES2BindActiveTexturesv") {
    void *o, *r;
    if (!claimFn(c, "_Z21ES2BindActiveTexturesv", 0x265434, o, r))
        return;
    Sides s;
    if (!patchSink(c, s, o, r,
                   "_ZN10ES2Texture18BindActiveTexturesEv",
                   (void*)&rec_bindActive))
        return;
    using Fn = void (*)();
    runBoth(c, "ES2BindActiveTextures", [&](int side) {
        Fn fn = reinterpret_cast<Fn>(side ? r : o);
        fn(); fn();
    }, {"ES2Texture::BindActiveTextures()"});
}

// 0x38B210 tail CustomPipeAtomicSetup(atomic), data
// diabaikan, return callee. Klaim _ZL by-name (infra
// alias wave24); ukuran ledger 4B.
DT_TEST(batch8_gate, b8_custom_car_pipeline_cb,
        "_ZL30customCarPipelineSetupAtomicCBP8RpAtomicPv") {
    void *o, *r;
    if (!claimFn(c, "_ZL30customCarPipelineSetupAtomicCBP8RpAtomicPv",
                 0x38B210, o, r))
        return;
    Sides s;
    if (!patchSink(
            c, s, o, r,
            "_ZN24CCustomCarEnvMapPipeline21CustomPipeAtomicSetupEP8RpAtomic",
            (void*)&rec_customPipeSetup))
        return;
    using Fn = void* (*)(void*, void*);
    runBoth(c, "customCarPipelineSetupAtomicCB", [&](int side) {
        Fab fab = makeFab(side);
        unsigned char* atomic = fab.obj(0x80);
        unsigned char* data = fab.obj(0x20);
        registerNamed(g_arena[0], g_arena[1], "arena", kArenaSize);
        Fn fn = reinterpret_cast<Fn>(side ? r : o);
        g_presetPtr = atomic;
        logLine("ret=" + ptrTag(fn(atomic, data)));
        g_presetPtr = nullptr;
        logLine("ret=" + ptrTag(fn(nullptr, nullptr)));
    }, {"CustomPipeAtomicSetup(arena+0)=arena+0"});
}

// 0x38B4FC 36B gate: plain gagal -> false tanpa DN;
// DN di-bool-kan (cset ne).
DT_TEST(batch8_gate, b8_custom_building_initialise,
        "_ZN23CCustomBuildingRenderer10InitialiseEv") {
    void *o, *r;
    if (!claimFn(c, "_ZN23CCustomBuildingRenderer10InitialiseEv",
                 0x38B4FC, o, r))
        return;
    Sides s;
    if (!patchSink(c, s, o, r,
                   "_ZN23CCustomBuildingPipeline10CreatePipeEv",
                   (void*)&rec_buildCreatePipe))
        return;
    if (!patchSink(c, s, o, r,
                   "_ZN25CCustomBuildingDNPipeline10CreatePipeEv",
                   (void*)&rec_buildDNCreatePipe))
        return;
    using Fn = bool (*)();
    runBoth(c, "CCustomBuildingRenderer::Initialise",
            [&](int side) {
                Fn fn = reinterpret_cast<Fn>(side ? r : o);
                const long long scripts[4][2] = {
                    {0, 9}, {1, 0}, {2, -3}, {-1, 5}};
                for (auto& sc : scripts) {
                    g_preset[0] = sc[0]; g_preset[1] = sc[1];
                    logLine("ret=" + num(fn() ? 1 : 0));
                }
            },
            {"ret=0", "ret=1"});
}

// 0x38B520 20B dua DestroyPipe berurutan.
DT_TEST(batch8_gate, b8_custom_building_shutdown,
        "_ZN23CCustomBuildingRenderer8ShutdownEv") {
    void *o, *r;
    if (!claimFn(c, "_ZN23CCustomBuildingRenderer8ShutdownEv",
                 0x38B520, o, r))
        return;
    Sides s;
    if (!patchSink(c, s, o, r,
                   "_ZN23CCustomBuildingPipeline11DestroyPipeEv",
                   (void*)&rec_buildDestroyPipe))
        return;
    if (!patchSink(c, s, o, r,
                   "_ZN25CCustomBuildingDNPipeline11DestroyPipeEv",
                   (void*)&rec_buildDNDestroyPipe))
        return;
    using Fn = void (*)();
    runBoth(c, "CCustomBuildingRenderer::Shutdown", [&](int side) {
        Fn fn = reinterpret_cast<Fn>(side ? r : o);
        fn(); fn();
    }, {"CCustomBuildingPipeline::DestroyPipe()",
        "CCustomBuildingDNPipeline::DestroyPipe()"});
}

// 0x39B2A0 8B RequestSpecialModel(model+290,name,flags).
DT_TEST(batch8_gate, b8_request_special_char,
        "_ZN10CStreaming18RequestSpecialCharEiPKci") {
    void *o, *r;
    if (!claimFn(c, "_ZN10CStreaming18RequestSpecialCharEiPKci",
                 0x39B2A0, o, r))
        return;
    Sides s;
    if (!patchSink(c, s, o, r,
                   "_ZN10CStreaming19RequestSpecialModelEiPKci",
                   (void*)&rec_requestSpecialModel))
        return;
    using Fn = void (*)(int, const char*, int);
    runBoth(c, "CStreaming::RequestSpecialChar", [&](int side) {
        Fab fab = makeFab(side);
        char* name = fab.str("special");
        Fn fn = reinterpret_cast<Fn>(side ? r : o);
        fn(0, name, 12); fn(-1, nullptr, 0); fn(12345, "", -7);
    }, {"RequestSpecialModel(290,\"special\",12)",
        "RequestSpecialModel(289,null,0)"});
}

// 0x39C3DC 48B pos=TheCamera+0x9A0; LoadCollision(pos,
// false); LoadAllRequestedModels(false).
DT_TEST(batch8_gate, b8_sort_out_collision_after_load,
        "_ZN10CCollision25SortOutCollisionAfterLoadEv") {
    void *o, *r;
    if (!claimFn(c, "_ZN10CCollision25SortOutCollisionAfterLoadEv",
                 0x39C3DC, o, r))
        return;
    Sides s;
    if (!patchSink(c, s, o, r, "_ZN9CColStore13LoadCollisionE7CVectorb",
                   (void*)&rec_loadCollision))
        return;
    if (!patchSink(c, s, o, r,
                   "_ZN10CStreaming22LoadAllRequestedModelsEb",
                   (void*)&rec_loadAllRequested))
        return;
    GlobalGuard guard; GlobalSlot camPos;
    if (!resolveGlobal(c, 0xBBA8D0, 0x9A0, {"rev_TheCamera"}, 12,
                       "TheCamera+0x9A0", camPos, guard))
        return;
    using Fn = void (*)();
    runBoth(c, "CCollision::SortOutCollisionAfterLoad",
            [&](int side) {
                float* v = static_cast<float*>(camPos.p[side]);
                v[0] = 1.5f; v[1] = -2.25f; v[2] = 3.75f;
                Fn fn = reinterpret_cast<Fn>(side ? r : o);
                fn();
                v[0] = -0.0f; v[1] = 1e30f; v[2] = -123.5f;
                fn();
            },
            {"LoadAllRequestedModels(0)"});
}

// 0x3A3DB4 12B gpCollisionModelInfo=modelInfo murni.
DT_TEST(batch8_gate, b8_collision_plugin_set_model_info,
        "_ZN16CCollisionPlugin12SetModelInfoEP15CClumpModelInfo") {
    void *o, *r;
    if (!claimFn(c,
                 "_ZN16CCollisionPlugin12SetModelInfoEP15CClumpModelInfo",
                 0x3A3DB4, o, r))
        return;
    GlobalGuard guard; GlobalSlot gp;
    if (!resolveGlobal(
            c, 0x976088, 0,
            {"rev__ZN12_GLOBAL__N_120gpCollisionModelInfoE",
             "rev_gpCollisionModelInfo"},
            8, "gpCollisionModelInfo", gp, guard))
        return;
    using Fn = void (*)(void*);
    runBoth(c, "CCollisionPlugin::SetModelInfo", [&](int side) {
        Fab fab = makeFab(side);
        unsigned char* a = fab.obj(0x40);
        unsigned char* b = fab.obj(0x40);
        registerNamed(g_arena[0], g_arena[1], "arena", kArenaSize);
        Fn fn = reinterpret_cast<Fn>(side ? r : o);
        gp.v<void*>(side) = a;
        fn(b);
        logLine("gp=" + ptrTag(gp.v<void*>(side)));
        fn(nullptr);
        logLine("gp=" + ptrTag(gp.v<void*>(side)));
        fn(a);
        logLine("gp=" + ptrTag(gp.v<void*>(side)));
    }, {"gp=null"});
}

// 0x46D234 20B gate byte this+1; m_pBankLoader+0xB78.
DT_TEST(batch8_gate, b8_ae_load_sound_bank,
        "_ZN16CAEAudioHardware13LoadSoundBankEts") {
    void *o, *r;
    if (!claimFn(c, "_ZN16CAEAudioHardware13LoadSoundBankEts",
                 0x46D234, o, r))
        return;
    Sides s;
    if (!patchSink(c, s, o, r,
                   "_ZN16CAEMP3BankLoader13LoadSoundBankEts",
                   (void*)&rec_loadSoundBank))
        return;
    using Fn = void (*)(void*, uint16_t, int16_t);
    runBoth(c, "CAEAudioHardware::LoadSoundBank", [&](int side) {
        Fab fab = makeFab(side);
        unsigned char* self = fab.obj(0xC00);
        unsigned char* loader = fab.obj(0x40);
        registerNamed(g_arena[0], g_arena[1], "arena", kArenaSize);
        std::memcpy(self + 0xB78, &loader, 8);
        Fn fn = reinterpret_cast<Fn>(side ? r : o);
        self[1] = 0; fn(self, 0xFFFF, -1);
        self[1] = 1; fn(self, 3, 4);
        self[1] = 2; fn(self, 5, 6);
        self[1] = 0; fn(self, 0, 0);
    }, {"LoadSoundBank(arena+3072,65535,-1)"});
}

// 0x46D368 20B gate byte this+1; m_pBankLoader+0xB78.
DT_TEST(batch8_gate, b8_ae_load_sound,
        "_ZN16CAEAudioHardware9LoadSoundEtts") {
    void *o, *r;
    if (!claimFn(c, "_ZN16CAEAudioHardware9LoadSoundEtts", 0x46D368,
                 o, r))
        return;
    Sides s;
    if (!patchSink(c, s, o, r, "_ZN16CAEMP3BankLoader9LoadSoundEtts",
                   (void*)&rec_loadSound))
        return;
    using Fn = void (*)(void*, uint16_t, uint16_t, int16_t);
    runBoth(c, "CAEAudioHardware::LoadSound", [&](int side) {
        Fab fab = makeFab(side);
        unsigned char* self = fab.obj(0xC00);
        unsigned char* loader = fab.obj(0x40);
        registerNamed(g_arena[0], g_arena[1], "arena", kArenaSize);
        std::memcpy(self + 0xB78, &loader, 8);
        Fn fn = reinterpret_cast<Fn>(side ? r : o);
        self[1] = 0; fn(self, 0xFFFF, 0x1234, -2);
        self[1] = 1; fn(self, 3, 4, 5);
        self[1] = 2; fn(self, 6, 7, 8);
        self[1] = 0; fn(self, 0, 0, 0);
    }, {"LoadSound(arena+3072,65535,4660,-2)"});
}

// 0x46D3A4 32B m_pStreamingChannel(+0xB98)->Play(0,
// m_cTrackFlags(+0xD94),1.0f), virtual slot 0x30.
DT_TEST(batch8_gate, b8_ae_start_track_playback,
        "_ZN16CAEAudioHardware18StartTrackPlaybackEv") {
    void *o, *r;
    if (!claimFn(c, "_ZN16CAEAudioHardware18StartTrackPlaybackEv",
                 0x46D3A4, o, r))
        return;
    using Fn = void (*)(void*);
    runBoth(c, "CAEAudioHardware::StartTrackPlayback",
            [&](int side) {
                Fab fab = makeFab(side);
                unsigned char* self = fab.obj(0xE00);
                unsigned char* chan = fab.obj(0x80);
                void** vtable =
                    static_cast<void**>(fab.alloc(16 * 8));
                for (int i = 0; i < 16; ++i) vtable[i] = nullptr;
                vtable[6] = (void*)&rec_play; // slot 0x30
                std::memcpy(chan, &vtable, 8);
                std::memcpy(self + 0xB98, &chan, 8);
                registerNamed(g_arena[0], g_arena[1], "arena",
                              kArenaSize);
                Fn fn = reinterpret_cast<Fn>(side ? r : o);
                self[0xD94] = 0; fn(self);
                self[0xD94] = (unsigned char)-5; fn(self);
                self[0xD94] = 127; fn(self);
            },
            {"Play(arena+3584,0,-5,3f800000)"});
}

// 0x46D38C 24B store m_cTrackFlags(+0xD94) + tail
// m_streamThread(+0xBA0).PlayTrack; orig meng-AND bool
// w5/w6 #1 -- rev diperbaiki koordinator batch8 (inline
// asm AND, disasm host TERAMATI), jadi bool >1 dilatih.
DT_TEST(batch8_gate, b8_ae_play_track,
        "_ZN16CAEAudioHardware9PlayTrackEjijcbb") {
    void *o, *r;
    if (!claimFn(c, "_ZN16CAEAudioHardware9PlayTrackEjijcbb",
                 0x46D38C, o, r))
        return;
    Sides s;
    if (!patchSink(c, s, o, r,
                   "_ZN15CAEStreamThread9PlayTrackEjijcbb",
                   (void*)&rec_streamPlayTrack))
        return;
    using Fn = void (*)(void*, uint32_t, int, uint32_t, int,
                        unsigned, unsigned);
    runBoth(c, "CAEAudioHardware::PlayTrack", [&](int side) {
        Fab fab = makeFab(side);
        unsigned char* self = fab.obj(0xE00);
        registerNamed(g_arena[0], g_arena[1], "arena", kArenaSize);
        Fn fn = reinterpret_cast<Fn>(side ? r : o);
        fn(self, 7, -3, 1234, -5, 0, 1);
        fn(self, 0xFFFFFFFFu, 0, 0, 127, 1, 0);
        fn(self, 42, 42, 999, 0, 2, 3);
        fn(self, 1, -1, 5, -128, 255, 254);
    }, {"PlayTrack(arena+2976,7,-3,1234,-5,0,1)"});
}

// 0x52BB88 64B switch m_box(+0x28)->m_type(+0) 0..4,
// default diam; FurnishShop arg 0.
DT_TEST(batch8_gate, b8_interior_furnish,
        "_ZN10Interior_c7FurnishEv") {
    void *o, *r;
    if (!claimFn(c, "_ZN10Interior_c7FurnishEv", 0x52BB88, o, r))
        return;
    Sides s;
    if (!patchSink(c, s, o, r, "_ZN10Interior_c11FurnishShopEi",
                   (void*)&rec_furnishShop))
        return;
    if (!patchSink(c, s, o, r, "_ZN10Interior_c13FurnishOfficeEv",
                   (void*)&rec_furnishOffice))
        return;
    if (!patchSink(c, s, o, r, "_ZN10Interior_c13FurnishLoungeEv",
                   (void*)&rec_furnishLounge))
        return;
    if (!patchSink(c, s, o, r, "_ZN10Interior_c14FurnishBedroomEv",
                   (void*)&rec_furnishBedroom))
        return;
    if (!patchSink(c, s, o, r, "_ZN10Interior_c14FurnishKitchenEv",
                   (void*)&rec_furnishKitchen))
        return;
    using Fn = void (*)(void*);
    runBoth(c, "Interior_c::Furnish", [&](int side) {
        Fab fab = makeFab(side);
        unsigned char* self = fab.obj(0x100);
        unsigned char* box = fab.obj(0x40);
        registerNamed(g_arena[0], g_arena[1], "arena", kArenaSize);
        std::memcpy(self + 0x28, &box, 8);
        Fn fn = reinterpret_cast<Fn>(side ? r : o);
        for (int t : {0, 1, 2, 3, 4, 5, 255}) {
            box[0] = (unsigned char)t;
            fn(self);
            logLine("type=" + num(t) + " selesai");
        }
    }, {"FurnishShop(arena+0,0)", "FurnishKitchen(arena+0)"});
}

// 0x53C74C 4B tail CEntity::CreateRwObject(this).
DT_TEST(batch8_gate, b8_object_create_rw_object,
        "_ZN7CObject14CreateRwObjectEv") {
    void *o, *r;
    if (!claimFn(c, "_ZN7CObject14CreateRwObjectEv", 0x53C74C, o, r))
        return;
    Sides s;
    if (!patchSink(c, s, o, r, "_ZN7CEntity14CreateRwObjectEv",
                   (void*)&rec_entityCreateRwObject))
        return;
    using Fn = void (*)(void*);
    runBoth(c, "CObject::CreateRwObject", [&](int side) {
        Fab fab = makeFab(side);
        unsigned char* self = fab.obj(0x100);
        registerNamed(g_arena[0], g_arena[1], "arena", kArenaSize);
        Fn fn = reinterpret_cast<Fn>(side ? r : o);
        fn(self); fn(nullptr);
    }, {"CEntity::CreateRwObject(arena+0)",
        "CEntity::CreateRwObject(null)"});
}

// 0x6BFAC8 4B tail CGame::CanSeeWaterFromCurrArea,
// hasil dibuang.
DT_TEST(batch8_gate, b8_render_transparent_water,
        "_ZN11CWaterLevel22RenderTransparentWaterEv") {
    void *o, *r;
    if (!claimFn(c, "_ZN11CWaterLevel22RenderTransparentWaterEv",
                 0x6BFAC8, o, r))
        return;
    Sides s;
    if (!patchSink(c, s, o, r, "_ZN5CGame23CanSeeWaterFromCurrAreaEv",
                   (void*)&rec_canSeeWater))
        return;
    using Fn = void (*)();
    runBoth(c, "CWaterLevel::RenderTransparentWater",
            [&](int side) {
                Fn fn = reinterpret_cast<Fn>(side ? r : o);
                g_preset[0] = 0; fn();
                g_preset[0] = 1; fn();
            },
            {"CanSeeWaterFromCurrArea()=1"});
}

// 0x6BFF48 32B gate sama -> diam; beda -> store +
// WaterLevelInitialise.
DT_TEST(batch8_gate, b8_change_water_configuration,
        "_ZN11CWaterLevel24ChangeWaterConfigurationEi") {
    void *o, *r;
    if (!claimFn(c, "_ZN11CWaterLevel24ChangeWaterConfigurationEi",
                 0x6BFF48, o, r))
        return;
    Sides s;
    if (!patchSink(c, s, o, r,
                   "_ZN11CWaterLevel20WaterLevelInitialiseEv",
                   (void*)&rec_waterInit))
        return;
    GlobalGuard guard; GlobalSlot cfg;
    if (!resolveGlobal(c, 0xCBCD04, 0,
                       {"rev__ZN11CWaterLevel21m_nWaterConfigurationE"},
                       4, "m_nWaterConfiguration", cfg, guard))
        return;
    using Fn = void (*)(int);
    runBoth(c, "CWaterLevel::ChangeWaterConfiguration",
            [&](int side) {
                Fn fn = reinterpret_cast<Fn>(side ? r : o);
                cfg.v<int32_t>(side) = 3;
                for (int v : {3, 4, 4, -1, -1}) {
                    fn(v);
                    logLine("cfg=" + num(cfg.v<int32_t>(side)));
                }
            },
            {"WaterLevelInitialise()", "cfg=-1"});
}

// 0x6C896C 56B RpGeometryForAllMaterials(atomic->
// geometry(+0x30), SetCarPlateMatCB, data); return
// atomic. Klaim _ZL by-name.
DT_TEST(batch8_gate, b8_set_custom_car_plate_cb,
        "_ZL19SetCustomCarPlateCBP8RpAtomicPv") {
    void *o, *r;
    if (!claimFn(c, "_ZL19SetCustomCarPlateCBP8RpAtomicPv", 0x6C896C,
                 o, r))
        return;
    Sides s;
    if (!patchSink(
            c, s, o, r,
            "_Z25RpGeometryForAllMaterialsP10RpGeometryPFP10RpMaterialS2_PvES3_",
            (void*)&rec_geomForAllMaterials))
        return;
    using Fn = void* (*)(void*, void*);
    runBoth(c, "SetCustomCarPlateCB", [&](int side) {
        Fab fab = makeFab(side);
        unsigned char* atomic = fab.obj(0x80);
        unsigned char* geom = fab.obj(0x40);
        char* data = fab.str("PLATE");
        registerNamed(g_arena[0], g_arena[1], "arena", kArenaSize);
        std::memcpy(atomic + 0x30, &geom, 8);
        Fn fn = reinterpret_cast<Fn>(side ? r : o);
        g_presetPtr = geom;
        logLine("ret=" + ptrTag(fn(atomic, data)));
        void* nullGeom = nullptr;
        std::memcpy(atomic + 0x30, &nullGeom, 8);
        g_presetPtr = nullptr;
        logLine("ret=" + ptrTag(fn(atomic, nullptr)));
    }, {"SetCarPlateMatCB"});
}

// 0x6C89E4 52B data diabaikan; geometry jadi data
// callback SetCarPlateMatAfterUpgradeCB; return
// atomic. Klaim _ZL by-name.
DT_TEST(batch8_gate, b8_set_custom_car_plate_after_upgrade_cb,
        "_ZL31SetCustomCarPlateAfterUpgradeCBP8RpAtomicPv") {
    void *o, *r;
    if (!claimFn(c, "_ZL31SetCustomCarPlateAfterUpgradeCBP8RpAtomicPv",
                 0x6C89E4, o, r))
        return;
    Sides s;
    if (!patchSink(
            c, s, o, r,
            "_Z25RpGeometryForAllMaterialsP10RpGeometryPFP10RpMaterialS2_PvES3_",
            (void*)&rec_geomForAllMaterials))
        return;
    using Fn = void* (*)(void*, void*);
    runBoth(c, "SetCustomCarPlateAfterUpgradeCB", [&](int side) {
        Fab fab = makeFab(side);
        unsigned char* atomic = fab.obj(0x80);
        unsigned char* geom = fab.obj(0x40);
        unsigned char* data = fab.obj(0x20);
        registerNamed(g_arena[0], g_arena[1], "arena", kArenaSize);
        std::memcpy(atomic + 0x30, &geom, 8);
        Fn fn = reinterpret_cast<Fn>(side ? r : o);
        g_presetPtr = nullptr;
        logLine("ret=" + ptrTag(fn(atomic, data)));
        logLine("ret=" + ptrTag(fn(atomic, nullptr)));
    }, {"SetCarPlateMatAfterUpgradeCB"});
}

// 0x6CA4D4 4B tail CPlaneTrails::Render.
DT_TEST(batch8_gate, b8_moving_things_render_before_clouds,
        "_ZN13CMovingThings19Render_BeforeCloudsEv") {
    void *o, *r;
    if (!claimFn(c, "_ZN13CMovingThings19Render_BeforeCloudsEv",
                 0x6CA4D4, o, r))
        return;
    Sides s;
    if (!patchSink(c, s, o, r, "_ZN12CPlaneTrails6RenderEv",
                   (void*)&rec_planeTrailsRender))
        return;
    using Fn = void (*)();
    runBoth(c, "CMovingThings::Render_BeforeClouds",
            [&](int side) {
                Fn fn = reinterpret_cast<Fn>(side ? r : o);
                fn(); fn();
            },
            {"CPlaneTrails::Render()"});
}

// 0x6D59B4 16B RemoveTxdSlot((int)m_txdSlot).
DT_TEST(batch8_gate, b8_player_skin_shutdown,
        "_ZN11CPlayerSkin8ShutdownEv") {
    void *o, *r;
    if (!claimFn(c, "_ZN11CPlayerSkin8ShutdownEv", 0x6D59B4, o, r))
        return;
    Sides s;
    if (!patchSink(c, s, o, r, "_ZN9CTxdStore13RemoveTxdSlotEi",
                   (void*)&rec_removeTxdSlot))
        return;
    GlobalGuard guard; GlobalSlot slot;
    if (!resolveGlobal(c, 0xCE9C0C, 0,
                       {"rev__ZN11CPlayerSkin9m_txdSlotE"}, 4,
                       "m_txdSlot", slot, guard))
        return;
    using Fn = void (*)();
    runBoth(c, "CPlayerSkin::Shutdown", [&](int side) {
        Fn fn = reinterpret_cast<Fn>(side ? r : o);
        for (uint32_t v : {7u, 0u, 0xFFFFFFFFu, 0x80000000u}) {
            slot.v<uint32_t>(side) = v;
            fn();
        }
    }, {"RemoveTxdSlot(7)", "RemoveTxdSlot(-1)"});
}

// 0x6D68C0 40B RwRasterCreate(rect.w,rect.h,
// Scene.camera(+8)->raster(+0x80)->depth(+0x20),5).
DT_TEST(batch8_gate, b8_raster_create_post_effects,
        "_ZN12CPostEffects23RasterCreatePostEffectsE6RwRect") {
    void *o, *r;
    if (!claimFn(c, "_ZN12CPostEffects23RasterCreatePostEffectsE6RwRect",
                 0x6D68C0, o, r))
        return;
    Sides s;
    if (!patchSink(c, s, o, r, "_Z14RwRasterCreateiiii",
                   (void*)&rec_rasterCreate))
        return;
    GlobalGuard guard; GlobalSlot sceneCam;
    if (!resolveGlobal(c, 0xC9B370, 8, {"rev_Scene"}, 8,
                       "Scene+8", sceneCam, guard))
        return;
    struct Rect { int32_t x, y, w, h; };
    using Fn = void* (*)(Rect);
    runBoth(c, "CPostEffects::RasterCreatePostEffects",
            [&](int side) {
                Fab fab = makeFab(side);
                unsigned char* camera = fab.obj(0x100);
                unsigned char* raster = fab.obj(0x48);
                registerNamed(g_arena[0], g_arena[1], "arena",
                              kArenaSize);
                std::memcpy(camera + 0x80, &raster, 8);
                sceneCam.v<void*>(side) = camera;
                Fn fn = reinterpret_cast<Fn>(side ? r : o);
                int32_t depth = 32;
                std::memcpy(raster + 0x20, &depth, 4);
                g_presetPtr = raster;
                logLine("ret=" +
                        ptrTag(fn(Rect{1, 2, 640, 480})));
                depth = 0;
                std::memcpy(raster + 0x20, &depth, 4);
                g_presetPtr = nullptr;
                logLine("ret=" +
                        ptrTag(fn(Rect{-5, -6, -7, 0})));
            },
            {"RwRasterCreate(640,480,32,5)",
             "RwRasterCreate(-7,0,0,5)"});
}

// 0x6D6E30 4B tail SetupBackBufferVertex.
DT_TEST(batch8_gate, b8_post_effects_initialise,
        "_ZN12CPostEffects10InitialiseEv") {
    void *o, *r;
    if (!claimFn(c, "_ZN12CPostEffects10InitialiseEv", 0x6D6E30, o,
                 r))
        return;
    Sides s;
    if (!patchSink(c, s, o, r,
                   "_ZN12CPostEffects21SetupBackBufferVertexEv",
                   (void*)&rec_setupBackBuffer))
        return;
    using Fn = void (*)();
    runBoth(c, "CPostEffects::Initialise", [&](int side) {
        Fn fn = reinterpret_cast<Fn>(side ? r : o);
        fn(); fn();
    }, {"SetupBackBufferVertex()"});
}

// Gate dua flag PostEffects x4: flag vision &&
// !m_bInCutscene -> sink; 4 kombinasi per case.
namespace batch8gate {
bool visionGate(dt::Ctx& c, const char* mangled, uintptr_t addr,
                const char* sink, void* rec, uintptr_t flagAddr,
                const char* flagRev, const char* what) {
    void *o, *r;
    if (!claimFn(c, mangled, addr, o, r)) return false;
    Sides s;
    if (!patchSink(c, s, o, r, sink, rec)) return false;
    GlobalGuard guard; GlobalSlot flag, cut;
    if (!resolveGlobal(c, flagAddr, 0, {flagRev}, 1, "visionFlag",
                       flag, guard))
        return false;
    if (!resolveGlobal(c, 0xCEA6A3, 0,
                       {"rev__ZN12CPostEffects13m_bInCutsceneE"}, 1,
                       "m_bInCutscene", cut, guard))
        return false;
    using Fn = void (*)();
    return runBoth(c, what, [&](int side) {
        Fn fn = reinterpret_cast<Fn>(side ? r : o);
        for (int f : {0, 1})
            for (int cs : {0, 1}) {
                flag.v<unsigned char>(side) = (unsigned char)f;
                cut.v<unsigned char>(side) = (unsigned char)cs;
                fn();
                logLine("flag=" + num(f) + " cut=" + num(cs));
            }
    });
}
} // namespace batch8gate

// 0x6DADC0 40B m_bNightVision && !m_bInCutscene.
DT_TEST(batch8_gate, b8_night_vision_set_lights,
        "_ZN12CPostEffects20NightVisionSetLightsEv") {
    visionGate(c, "_ZN12CPostEffects20NightVisionSetLightsEv",
               0x6DADC0, "_Z23SetLightsForNightVisionv",
               (void*)&rec_lightsNV, 0xCEA6A4,
               "rev__ZN12CPostEffects14m_bNightVisionE",
               "CPostEffects::NightVisionSetLights");
}

// 0x6DAF3C 40B m_bInfraredVision && !m_bInCutscene.
DT_TEST(batch8_gate, b8_infrared_set_lights_heat,
        "_ZN12CPostEffects37InfraredVisionSetLightsForHeatObjectsEv") {
    visionGate(
        c,
        "_ZN12CPostEffects37InfraredVisionSetLightsForHeatObjectsEv",
        0x6DAF3C, "_Z37SetLightsForInfraredVisionHeatObjectsv",
        (void*)&rec_lightsIRHeat, 0xCEA6B4,
        "rev__ZN12CPostEffects17m_bInfraredVisionE",
        "CPostEffects::InfraredVisionSetLightsForHeatObjects");
}

// 0x6DB020 40B m_bInfraredVision && !m_bInCutscene.
DT_TEST(batch8_gate, b8_infrared_restore_lights_heat,
        "_ZN12CPostEffects41InfraredVisionRestoreLightsForHeatObjectsEv") {
    visionGate(
        c,
        "_ZN12CPostEffects41InfraredVisionRestoreLightsForHeatObjectsEv",
        0x6DB020, "_Z41RestoreLightsForInfraredVisionHeatObjectsv",
        (void*)&rec_restoreIRHeat, 0xCEA6B4,
        "rev__ZN12CPostEffects17m_bInfraredVisionE",
        "CPostEffects::InfraredVisionRestoreLightsForHeatObjects");
}

// 0x6DB048 40B m_bInfraredVision && !m_bInCutscene.
DT_TEST(batch8_gate, b8_infrared_set_lights_default,
        "_ZN12CPostEffects40InfraredVisionSetLightsForDefaultObjectsEv") {
    visionGate(
        c,
        "_ZN12CPostEffects40InfraredVisionSetLightsForDefaultObjectsEv",
        0x6DB048, "_Z40SetLightsForInfraredVisionDefaultObjectsv",
        (void*)&rec_lightsIRDefault, 0xCEA6B4,
        "rev__ZN12CPostEffects17m_bInfraredVisionE",
        "CPostEffects::InfraredVisionSetLightsForDefaultObjects");
}

// 0x6E7958 16B RpClumpForAllAtomics(clump,
// RemoveRefsCB, nullptr), hasil dibuang.
DT_TEST(batch8_gate, b8_remove_refs_for_atomic,
        "_Z19RemoveRefsForAtomicP7RpClump") {
    void *o, *r;
    if (!claimFn(c, "_Z19RemoveRefsForAtomicP7RpClump", 0x6E7958, o,
                 r))
        return;
    Sides s;
    if (!patchSink(
            c, s, o, r,
            "_Z20RpClumpForAllAtomicsP7RpClumpPFP8RpAtomicS2_PvES3_",
            (void*)&rec_clumpForAllAtomics))
        return;
    using Fn = void (*)(void*);
    runBoth(c, "RemoveRefsForAtomic", [&](int side) {
        Fab fab = makeFab(side);
        unsigned char* clump = fab.obj(0x80);
        registerNamed(g_arena[0], g_arena[1], "arena", kArenaSize);
        Fn fn = reinterpret_cast<Fn>(side ? r : o);
        g_presetPtr = clump;
        fn(clump);
        g_presetPtr = nullptr;
        fn(nullptr);
    }, {"RemoveRefsCB"});
}
