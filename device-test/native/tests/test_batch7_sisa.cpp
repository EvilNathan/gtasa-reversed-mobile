// Batch7 sisa: nilai ulang 39 simbol belum terklaim
// (36 gate/tail/skeleton + NVEventAppMain 0x31EF78 +
// NVEventMainLoopThreadFunc 0x334FEC + load_file
// 0x3315CC; HEAD a34a7d9, verified 12.636/18.265,
// ADB offline -- file ini BELUM jalan di perangkat,
// BELUM TERBUKTI). Sudut batch5/6: SIGSEGV oracle,
// direct-bl callee terklaim/verified jalan asli,
// GOT-recorder, fabrikasi global penuh, fake-VM/JNI.
// Klaim hanya badan substantif yang terlatih A/B
// persis; gate/tail murni tetap ditolak (daftar di
// bawah). Pola batch1-6: satu literal mangled per
// klaim di DT_TEST + dipanggil literal di body,
// alamat orig = base+alamat ledger, oracle log sink
// + return/fault + snapshot hash ternormalisasi,
// model-check hadir/absen per skrip, setup gagal
// eksplisit bila fn/global/slot GOT wajib hilang.
// Mutasi satu per skrip di sink pemilik mode;
// reentransi klaim sama di Clump/Rx/load_file.
//
// Klaim (6):
//  ClumpCollisionStreamRead 0x3A3C98 272B: dispatch
//   magic COL2/COL3/COLL/lain -> LoadCollisionModel
//   Ver2/Ver3/LoadCollisionModel (argumen scratch
//   +0x20 vs scratch, dataSize-0x18), Lock/Release
//   ScratchPad, RwStreamRead menulis chunk skrip ke
//   PC_Scratch fabrikasi, operator new+CColModel
//   ctor, MakeMultipleAlloc, SetColModel(model,true)
//   atas gpCollisionModelInfo fabrikasi, flag
//   m_flags|=0x800, return stream. Semua callee PLT
//   GOT-recorder; isi seberang sink tidak diklaim.
//  CTempColModels::Shutdown 0x3A67A4 332B: enumerasi
//   persis 12 model bernama + 20 slot CutObj stride
//   0x38, 33x RemoveCollisionVolumes PLT recorder
//   dengan identitas global ternormalisasi; urutan/
//   kelengkapan enumerasi adalah isi badan, bukan
//   gate/tail.
//  RxRenderStateVectorGetDefaultRenderStateVector
//   0x27C014 104B: engineStatus==3 -> return
//   RwEngineInstance+_rxPipelineGlobalsOffset+8
//   (aritmetika pointer global fabrikasi); selain
//   itu _rwerror(0x80000018)+RwErrorSet{0,kode}
//   +return null. Dua cabang penuh terlatih.
//  load_file 0x3315CC 320B: NvFOpen("",path,false,
//   true) direct-bl verified jalan ASLI kedua sisi
//   atas fabrikasi penuh state-nya (StorageRoot
//   Buffer, s_manager, assetsFiles count=0,
//   ReadApkAsZip=0) sehingga argumen teramati lewat
//   sink seberangnya (sprintf hasil, AAssetManager_
//   open filename, fopen path) -- menjawab alasan
//   batch5. Cabang FILE (ftell/fseek END/ftell/
//   fseek pos sxtw/fread/fclose) dan AAsset
//   (getLength x3+getRemainingLength, avail=
//   remain-b+a, readLen min signed-32, AAsset_read/
//   close), dispatch close membaca ulang type,
//   free handle, buf[length]=0, return buf; jalur
//   handle null = SIGSEGV oracle si_addr=0 kedua
//   sisi sesudah free di NvFOpen.
//  NVEventAppMain 0x31EF78 1472B: badan penuh
//   terlatih -- Preinit/KeyboardInitialize verified
//   asli, memset lastGamepadAxis, base_time dari
//   gettimeofday skrip, ANDThread init (key_create
//   +malloc+setspecific), fileMutex, DoInitGraphics
//   ->initGraphics terklaim asli, loop tunggu
//   IsInitGraphics/IsAndroidPaused/OSQuit dengan
//   ProcessEvents terklaim asli atas antrean
//   s_eventQueue fabrikasi (QUIT/RESUME/PAUSE/
//   ACCEL/WINDOW_SIZE/LOMEM; KEY/TOUCH dihindari
//   karena LIB_InputEvent direct di seberang
//   KeyboardEvent tidak difabrikasi di sini),
//   MakeCurrent inline (lock EGL, env/thiz null ->
//   log tanpa unlock, CallBooleanMethod PLT),
//   AND_SystemInitialize terklaim asli (caps sink
//   egl/gl/fopen/gz skrip non-null pola batch5,
//   FetchBuildinfo JNI vtable fabrikasi),
//   GetDeviceType -> isLowMemoryDevice bit-math,
//   billingMutex lalu gameServiceMutex, conflict
//   Handler=0, OS_ApplicationInitialize gagal ->
//   return tanpa cleanup, wifi/network state ->
//   OS_ApplicationEvent(0x19,&state), UnmakeCurrent
//   inline (unlock selalu), OS_ApplicationStartup
//   (windowSize,argc quirk) gagal -> Event(0),
//   loop utama ProcessEvents + loop paused/usleep
//   25000 + timing gettimeofday (quirk usec di luar
//   [0,999999] memakai fraksi last_current_time
//   +0.00033, lastPrint >5), DeltaTime pertama
//   quirk prev absolut, OS_ApplicationTick(float),
//   AND_GamepadUpdate terklaim asli (hook L41
//   callInt = recorder pengganti PLT rev, preseden
//   wave36; type -1 berhenti), AND_FileUpdate
//   terklaim asli (firstAsyncFile null),
//   AND_BillingUpdate terklaim asli (appUsesBilling
//   =0), quit||tickQuit keluar, cleanup Event(0),
//   key_delete, items free/null/numItems=0, destroy
//   billingMutex+null, AND_ClearAchievementData
//   verified asli (achievements null, lock
//   gameServiceMutex), cek ulang billingMutex null,
//   destroy fileMutex+null, gameServiceMutex bocor.
//   Global rev ganda (extern C L40 vs _ZL L28 untuk
//   thiz/makeCurrent/unMakeCurrent/initEGL) di-seed
//   identik; orig satu storage.
//  NVEventMainLoopThreadFunc 0x334FEC 88B:
//   NVEventAppMain(0,nullptr) direct (diklaim file
//   ini, setup sama, jalur exit cepat + loop penuh),
//   m_block queue=0, pthread_cond_broadcast
//   &queue.javaSync.cond, s_alreadyFinishing=1,
//   CallVoidMethod(env,thiz,s_finish), return null.
//
// Fix source terbukti disasm ab39a4ce (L40):
//  urutan mutex NVEventAppMain billingMutex dulu
//  baru gameServiceMutex (0x31F1D4/0x31F220; rev
//  lama terbalik), prev DeltaTime awal = tv
//  absolut (0x31F360/0x31F408; rev lama tv-base,
//  delta pertama beda sebesar base_time).
//
// Ditolak tetap (33 gate/tail/skeleton, per simbol):
//  _rwOpenGLRasterRenderFast forwarding konstan;
//  RQ_Command_rqSwapBuffers/rqDebugMarker tail PLT
//  konstan; ES2RQShaderBinding::Setup forwarding+
//  store; ES2BindActiveTextures/customCarPipeline
//  SetupAtomicCB/CObject::CreateRwObject/
//  CWaterLevel::RenderTransparentWater/CMoving
//  Things::Render_BeforeClouds/CPostEffects::
//  Initialise tail 4B; CCustomBuildingRenderer::
//  Initialise/Shutdown gate dua panggilan;
//  CStreaming::RequestSpecialChar add+tail direct;
//  CCollision::SortOutCollisionAfterLoad forwarding
//  vec+2 panggilan; CCollisionPlugin::SetModelInfo
//  store global murni; CAEAudioHardware::LoadSound
//  Bank/LoadSound gate byte+tail, PlayTrack store+
//  AND bool+tail (divergensi bool>1 rev dicatat
//  batch5_small, tidak diperbaiki/diklaim di sini),
//  StartTrackPlayback dispatch virtual forwarding;
//  IdleThread b . tak pernah kembali (oracle PC
//  hanya membuktikan loop, tanpa isi badan);
//  Interior_c::Furnish dispatcher switch tail;
//  CWaterLevel::HandleBeachToysStuff skeleton guard
//  statik + hasil FindPlayerPed dibuang, Change
//  WaterConfiguration gate+store+tail; SetCustom
//  CarPlateCB/AfterUpgradeCB forwarding geometry+
//  callback; CPlayerSkin::Shutdown load+tail,
//  RenderFrontendSkinEdit selalu deref [0x8]
//  sebelum sink/angle-update apa pun (TERAMATI
//  disasm 0x6D5AD8 sesudah w10=8) -- SIGSEGV oracle
//  hanya membuktikan crash, badan substantif tidak
//  pernah terlatih, fabrikasi global tidak menolong
//  karena alamat 0x8 tidak bisa di-seed; CPost
//  Effects::RasterCreatePostEffects shuffle argumen
//  +tail, NightVision/InfraredVision x4 gate dua
//  flag+tail; RemoveRefsForAtomic callback global
//  +tail. Fragmen e843419@ x27 dan __cxx_global_
//  array_dtor duplikat x8 di luar tugas, tetap.
// UNCHECKED: isi seberang sink, KEY/TOUCH Process
//  Events, jalur caps null-string, alias global
//  selain yang di-seed, kesetaraan target terkunci
//  12527bfd (bukti disasm ab39a4ce samptest
//  baca-saja). Integrator regen+build+run;
//  apply_verified hanya yang lulus.
#define _GNU_SOURCE 1
#include <cerrno>
#include <cmath>
#include <csetjmp>
#include <csignal>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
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

#include "../framework.h"

namespace batch7sisa {
constexpr size_t kArenaSize = 0x400000;
alignas(16) static unsigned char g_arena[2][kArenaSize];
int g_side = 0;
bool g_inClaim = false;
bool g_inRecorder = false;
uintptr_t g_origBase = 0;
std::vector<std::string> g_out;
void out(const std::string& s) { g_out.push_back(s); }
std::string num(long long v) { return std::to_string(v); }
std::string fbits(float v) {
    uint32_t u; std::memcpy(&u, &v, 4);
    char b[16]; std::snprintf(b, sizeof b, "%08x", u); return b;
}
std::string dbits(double v) {
    uint64_t u; std::memcpy(&u, &v, 8);
    char b[24]; std::snprintf(b, sizeof b, "%016llx",
                               (unsigned long long)u); return b;
}
std::string hashBytes(const unsigned char* p, size_t n) {
    uint64_t h = 1469598103934665603ull;
    for (size_t i = 0; i < n; ++i) { h ^= p[i]; h *= 1099511628211ull; }
    char b[24]; std::snprintf(b, sizeof b, "%016llx",
                              (unsigned long long)h);
    return b;
}
void fillPattern(unsigned char* p, size_t n, int seed = 7) {
    for (size_t i = 0; i < n; ++i)
        p[i] = (unsigned char)((i * 31 + seed * 17 + 5) & 0xFF);
}
struct Fab {
    int side = 0; size_t cur = 0;
    void* alloc(size_t n, size_t al = 8) {
        cur = (cur + al - 1) & ~(al - 1);
        void* p = g_arena[side] + cur; cur += n; return p;
    }
    unsigned char* bytes(size_t n, bool zero = false) {
        auto* p = static_cast<unsigned char*>(alloc(n, 1));
        if (zero) std::memset(p, 0, n);
        return p;
    }
    void* zeroObj(size_t n) {
        void* p = alloc(n, 16); std::memset(p, 0, n); return p;
    }
    template <typename T> T* obj(size_t count) {
        return static_cast<T*>(alloc(count * sizeof(T), 16));
    }
    char* str(const char* s) {
        size_t n = std::strlen(s) + 1;
        char* p = static_cast<char*>(alloc(n, 1));
        std::memcpy(p, s, n); return p;
    }
};
Fab* g_fab = nullptr;
void resetSide(int side) { fillPattern(g_arena[side], kArenaSize, 7); }
struct NamedPtr { void* p[2]; size_t size; const char* name; };
std::vector<NamedPtr> g_named;
void registerNamed(void* o, void* r, const char* name, size_t size = 0) {
    for (auto& e : g_named) if (e.p[0] == o && e.p[1] == r) return;
    g_named.push_back({{o, r}, size, name});
}
std::string ptrTag(const void* p) {
    if (!p) return "NULL";
    const unsigned char* q = static_cast<const unsigned char*>(p);
    for (int s = 0; s < 2; ++s)
        if (q >= g_arena[s] && q < g_arena[s] + kArenaSize)
            return std::string(s == g_side ? "A+" : "Aasing+") +
                   num((long long)(q - g_arena[s]));
    for (const auto& e : g_named) {
        const unsigned char* b =
            static_cast<const unsigned char*>(e.p[g_side]);
        if (b && q >= b && q < b + (e.size ? e.size : 1))
            return std::string("fn:") + e.name + "+" +
                   num((long long)(q - b));
    }
    return "asing";
}
std::string strTag(const char* s) {
    if (!s) return "NULL";
    std::string r = "\"";
    for (size_t i = 0; i < 96 && s[i]; ++i) {
        unsigned char ch = (unsigned char)s[i];
        r += (ch >= 32 && ch < 127) ? (char)ch : '?';
    }
    return r + "\"";
}
std::string hashNorm(const void* ptr, size_t n) {
    std::vector<unsigned char> buf(
        static_cast<const unsigned char*>(ptr),
        static_cast<const unsigned char*>(ptr) + n);
    for (size_t off = 0; off + 8 <= n; off += 8) {
        uint64_t v; std::memcpy(&v, buf.data() + off, 8);
        const unsigned char* q =
            reinterpret_cast<const unsigned char*>((uintptr_t)v);
        uint64_t code = 0; bool hit = false;
        for (int s = 0; s < 2 && !hit; ++s)
            if (q >= g_arena[s] && q < g_arena[s] + kArenaSize) {
                code = 0xA0000000ull + (uint64_t)(q - g_arena[s]) +
                       (s == g_side ? 0 : 0x80000000ull); hit = true;
            }
        if (!hit)
            for (size_t i = 0; i < g_named.size(); ++i) {
                const unsigned char* b = static_cast<const unsigned char*>(
                    g_named[i].p[g_side]);
                size_t sz = g_named[i].size ? g_named[i].size : 1;
                if (b && q >= b && q < b + sz) {
                    code = 0xC0000000ull + i * 0x100000 +
                           (uint64_t)(q - b); hit = true; break;
                }
                b = static_cast<const unsigned char*>(
                    g_named[i].p[1 - g_side]);
                if (b && q >= b && q < b + sz) {
                    code = 0xC8000000ull + i * 0x100000 +
                           (uint64_t)(q - b); hit = true; break;
                }
            }
        if (hit) std::memcpy(buf.data() + off, &code, 8);
    }
    return hashBytes(buf.data(), n);
}
template <typename T> T& at(void* base, size_t off) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + off);
}
template <typename T> T atc(const void* base, size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + off);
}
struct Preset {
    int mutateMode = 0; bool mutated = false;
    int mutateMode2 = 0; bool mutated2 = false;
    bool reentered = false;
    void* specific = nullptr;
    std::vector<void*> specificSeq; size_t specificIdx = 0;
    std::vector<int> boolSeq; size_t boolIdx = 0;
    std::vector<int> intSeq; size_t intIdx = 0;
    std::vector<int> tickSeq; size_t tickIdx = 0;
    int appInitRet = 1; int startupRet = 1;
    std::vector<std::pair<long, long>> timeSeq; size_t timeIdx = 0;
    void* fopenRet = nullptr; void* assetRet = nullptr;
    std::vector<long> ftellSeq; size_t ftellIdx = 0;
    std::vector<long> assetLenSeq; size_t assetLenIdx = 0;
    long assetRemain = 0;
    std::string freadContent; std::string assetContent;
    std::vector<unsigned char> chunk;
    const char* build[3] = {"", "", ""};
    int buildIdx = 0;
    std::vector<std::pair<std::string, std::string>> files;
    std::string lastPath;
    std::vector<std::string> gzLines; size_t gzIdx = 0;
    int rwerrorRet = 0x77;
    int removeCount = 0;
    std::vector<void*> argMids;
};
Preset g_pre;
std::function<void(int)> g_mutateHook;
std::function<void(int)> g_mutateHook2;
std::function<void()> g_reenterHook;
void tryMutate(std::initializer_list<int> modes) {
    for (int m : modes) {
        bool first = g_pre.mutateMode && !g_pre.mutated &&
                     m == g_pre.mutateMode;
        bool second = g_pre.mutateMode2 && !g_pre.mutated2 &&
                      m == g_pre.mutateMode2;
        if (!first && !second) continue;
        if (first) g_pre.mutated = true; else g_pre.mutated2 = true;
        bool saved = g_inRecorder; g_inRecorder = true;
        out("mutasi(mode=" + num(m) + ",inClaim=" +
            num(g_inClaim ? 1 : 0) + ")");
        g_inRecorder = saved;
        if (first && g_mutateHook) g_mutateHook(m);
        if (second && g_mutateHook2) g_mutateHook2(m);
        return;
    }
}
void tryReenter() {
    if (!g_reenterHook || g_pre.reentered) return;
    g_pre.reentered = true;
    bool saved = g_inRecorder; g_inRecorder = true;
    out("reentransi(inClaim=" + num(g_inClaim ? 1 : 0) + ")");
    g_inRecorder = saved;
    g_reenterHook();
}
template <typename Fn> auto callClaim(Fn&& fn) -> decltype(fn()) {
    bool saved = g_inClaim; g_inClaim = true;
    auto r = fn(); g_inClaim = saved; return r;
}
void callClaimVoid(const std::function<void()>& fn) {
    bool saved = g_inClaim; g_inClaim = true; fn(); g_inClaim = saved;
}
bool recActive() { return g_inClaim && !g_inRecorder; }
void recOut(const std::string& s) {
    if (!recActive()) return;
    g_inRecorder = true; out(s); g_inRecorder = false;
}
template <typename Fn>
void script(dt::Ctx& c, const std::vector<std::string>& want,
            const std::vector<std::string>& absent,
            const std::string& what, Fn&& fn) {
    std::vector<std::string> logs[2];
    for (int side = 0; side < 2; ++side) {
        g_side = side; g_out.clear(); g_pre = Preset{};
        g_mutateHook = nullptr; g_mutateHook2 = nullptr;
        g_reenterHook = nullptr;
        g_inClaim = false; g_inRecorder = false;
        resetSide(side); fn(side); logs[side] = g_out;
    }
    if (logs[0] != logs[1]) {
        size_t i = 0;
        while (i < logs[0].size() && i < logs[1].size() &&
               logs[0][i] == logs[1][i]) ++i;
        c.check(false, (what + " log beda @" + num((long long)i) +
                        " orig=" + (i < logs[0].size() ? logs[0][i]
                                                        : "<habis>") +
                        " rev=" + (i < logs[1].size() ? logs[1][i]
                                                       : "<habis>"))
                           .c_str());
        return;
    }
    std::string joined;
    for (const auto& line : logs[0]) joined += line + "\n";
    for (const auto& w : want)
        if (joined.find(w) == std::string::npos) {
            c.check(false, (what + " model hilang: " + w).c_str());
            return;
        }
    for (const auto& w : absent)
        if (joined.find(w) != std::string::npos) {
            c.check(false, (what + " model absen dilanggar: " + w)
                               .c_str());
            return;
        }
    c.check(true, what.c_str());
}
// GOT patch pola batch5/6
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
                     PROT_READ | PROT_WRITE) != 0) return false;
        old = *slot; *slot = value; ok = true; return true;
    }
    void restore() { if (ok && slot) *slot = old; ok = false; }
};
struct Sides {
    std::vector<GotPatch> patches;
    ~Sides() { for (auto& p : patches) p.restore(); }
};
bool patchSink(dt::Ctx& c, Sides& s, void* fnOrig, void* fnRev,
               std::initializer_list<const char*> aliases, void* value,
               bool requireOrig, bool requireRev, const char* what) {
    int found[2] = {0, 0}; bool ok = true;
    void* fns[2] = {fnOrig, fnRev};
    for (const char* name : aliases)
        for (int side = 0; side < 2; ++side) {
            const std::string names[2] = {name,
                                          std::string("rev_") + name};
            for (const auto& n : names)
                for (void** slot : findGotSlots(fns[side], n.c_str())) {
                    ++found[side]; bool dup = false;
                    for (auto& p : s.patches) if (p.slot == slot) dup = true;
                    if (dup) continue;
                    s.patches.emplace_back();
                    if (!s.patches.back().apply(slot, value)) ok = false;
                }
        }
    bool good = ok && (!requireOrig || found[0] >= 1) &&
                (!requireRev || found[1] >= 1);
    c.check(good, what); return good;
}
bool claimFn(dt::Ctx& c, const char* mangled, uintptr_t addr,
             void*& o, void*& r) {
    o = c.origFn(mangled); r = c.revFn(mangled);
    if (!o || !r) { c.check(false, mangled); return false; }
    if (!g_origBase) g_origBase = dsoBase(o);
    bool ok = g_origBase &&
              reinterpret_cast<uintptr_t>(o) == g_origBase + addr;
    c.check(ok, (std::string(mangled) + " alamat ledger").c_str());
    if (ok) registerNamed(o, r, mangled);
    return ok;
}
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
    void zero(int side) { std::memset(p[side], 0, size); }
};
struct GlobalGuard {
    std::vector<GlobalSlot*> slots;
    ~GlobalGuard() { for (auto* s : slots) s->restore(); }
};
bool resolveGlobal(dt::Ctx& c, uintptr_t origAddr,
                   std::initializer_list<const char*> revNames,
                   size_t size, const char* name, GlobalSlot& g,
                   GlobalGuard& guard) {
    g.p[0] = reinterpret_cast<void*>(g_origBase + origAddr);
    g.p[1] = nullptr;
    for (const char* n : revNames) {
        g.p[1] = c.revNamedFn(n);
        if (g.p[1]) break;
    }
    g.size = size;
    bool ok = g_origBase && g.p[1] != nullptr;
    c.check(ok, (std::string("global ") + name).c_str());
    if (!ok) return false;
    g.save(); guard.slots.push_back(&g);
    registerNamed(g.p[0], g.p[1], name, size);
    return true;
}

// ---------------------------------------------------------- perekam umum
void* arenaAlloc(size_t n) {
    return g_fab ? g_fab->alloc(n ? n : 8, 16) : nullptr;
}
void* rec_malloc(size_t n) {
    void* r = arenaAlloc(n);
    recOut("malloc(" + num((long long)n) + ")=" + ptrTag(r));
    tryMutate({700}); return r;
}
void rec_free(void* p) {
    recOut("free(" + ptrTag(p) + ")"); tryMutate({701});
}
void* rec_new(size_t n) {
    void* r = arenaAlloc(n);
    recOut("operator new(" + num((long long)n) + ")=" + ptrTag(r));
    tryMutate({702}); return r;
}
void* rec_new_array(size_t n) {
    void* r = arenaAlloc(n);
    recOut("operator new[](" + num((long long)n) + ")=" + ptrTag(r));
    tryMutate({703}); return r;
}
void rec_delete(void* p) {
    recOut("operator delete(" + ptrTag(p) + ")"); tryMutate({704});
}
void rec_delete_array(void* p) {
    recOut("operator delete[](" + ptrTag(p) + ")");
    tryMutate({705});
}
void* rec_memset(void* dst, int v, size_t n) {
    // Diam: jumlah/ukuran memset bisa beda inline antar
    // compiler; state oracle yang membandingkan.
    std::memset(dst, v, n); tryMutate({706}); return dst;
}
void* rec_memcpy(void* dst, const void* src, size_t n) {
    std::memcpy(dst, src, n); return dst;
}
char* rec_strcpy(char* dst, const char* src) {
    return std::strcpy(dst, src);
}
char* rec_strncpy(char* dst, const char* src, size_t n) {
    return std::strncpy(dst, src, n);
}
size_t rec_strlen(const char* s) { return std::strlen(s); }
int rec_strcmp(const char* a, const char* b) {
    return std::strcmp(a, b);
}
int rec_strcasecmp(const char* a, const char* b) {
    return strcasecmp(a, b);
}
char* rec_strstr(const char* h, const char* n) {
    return const_cast<char*>(std::strstr(h, n));
}
int rec_sprintf(char* buf, const char* fmt, ...) {
    va_list ap; va_start(ap, fmt);
    int r = std::vsprintf(buf, fmt, ap);
    va_end(ap);
    recOut("sprintf(fmt=" + strTag(fmt) + ")=" + strTag(buf));
    tryMutate({707}); return r;
}
int rec_android_log(int prio, const char* tag, const char* fmt, ...) {
    recOut("__android_log_print(prio=" + num(prio) +
           ",tag=" + strTag(tag) + ",fmt=" + strTag(fmt) + ")");
    tryMutate({708}); return 0;
}
int rec_usleep(unsigned us) {
    recOut("usleep(" + num(us) + ")"); tryMutate({709}); return 0;
}
// file/asset
void* rec_fopen(const char* path, const char* mode) {
    g_pre.lastPath = path ? path : "";
    void* r = g_pre.fopenRet;
    // caps: path skrip dikenal -> FILE fabrikasi dari fopenRet
    // yang di-seed skrip; load_file: fopenRet eksplisit.
    recOut("fopen(path=" + strTag(path) + ",mode=" + strTag(mode) +
           ")=" + ptrTag(r));
    tryMutate({710}); return r;
}
int rec_fclose(void* fp) {
    recOut("fclose(" + ptrTag(fp) + ")"); tryMutate({711});
    return 0;
}
long rec_ftell(void* fp) {
    long r = g_pre.ftellIdx < g_pre.ftellSeq.size()
                 ? g_pre.ftellSeq[g_pre.ftellIdx++]
                 : -1;
    recOut("ftell(" + ptrTag(fp) + ")=" + num(r));
    tryMutate({712}); return r;
}
int rec_fseek(void* fp, long off, int whence) {
    recOut("fseek(" + ptrTag(fp) + ",off=" + num(off) +
           ",whence=" + num(whence) + ")");
    tryMutate({713}); return 0;
}
size_t rec_fread(void* ptr, size_t size, size_t nmemb, void* fp) {
    std::string content = g_pre.freadContent;
    if (content.empty())
        for (auto& kv : g_pre.files)
            if (kv.first == g_pre.lastPath) content = kv.second;
    size_t want = size * nmemb;
    size_t got = content.size() < want ? content.size() : want;
    if (got) std::memcpy(ptr, content.data(), got);
    recOut("fread(ptr=" + ptrTag(ptr) + ",size=" +
           num((long long)size) + ",nmemb=" + num((long long)nmemb) +
           ",fp=" + ptrTag(fp) + ")=" +
           num((long long)(size ? got / size : 0)) +
           " hash=" + hashBytes((unsigned char*)ptr, got));
    tryMutate({714});
    return size ? got / size : 0;
}
void* rec_asset_open(void* mgr, const char* name, int mode) {
    void* r = g_pre.assetRet;
    recOut("AAssetManager_open(mgr=" + ptrTag(mgr) +
           ",name=" + strTag(name) + ",mode=" + num(mode) +
           ")=" + ptrTag(r));
    tryMutate({715}); return r;
}
long rec_asset_length(void* a) {
    long r = g_pre.assetLenIdx < g_pre.assetLenSeq.size()
                 ? g_pre.assetLenSeq[g_pre.assetLenIdx++]
                 : 0;
    recOut("AAsset_getLength(" + ptrTag(a) + ")=" + num(r));
    tryMutate({716}); return r;
}
long rec_asset_remaining(void* a) {
    recOut("AAsset_getRemainingLength(" + ptrTag(a) + ")=" +
           num(g_pre.assetRemain));
    tryMutate({717}); return g_pre.assetRemain;
}
int rec_asset_read(void* a, void* buf, size_t n) {
    size_t got = g_pre.assetContent.size() < n
                     ? g_pre.assetContent.size() : n;
    if (got) std::memcpy(buf, g_pre.assetContent.data(), got);
    recOut("AAsset_read(" + ptrTag(a) + ",buf=" + ptrTag(buf) +
           ",n=" + num((long long)n) + ")=" + num((long long)got) +
           " hash=" + hashBytes((unsigned char*)buf, got));
    tryReenter(); tryMutate({718});
    return (int)got;
}
void rec_asset_close(void* a) {
    recOut("AAsset_close(" + ptrTag(a) + ")"); tryMutate({719});
}
// collision
void rec_lock_scratch() {
    recOut("CMemoryMgr::LockScratchPad()"); tryMutate({720});
}
void rec_release_scratch() {
    recOut("CMemoryMgr::ReleaseScratchPad()"); tryMutate({721});
}
unsigned rec_rw_stream_read(void* stream, void* buf, unsigned n) {
    size_t got = g_pre.chunk.size() < n ? g_pre.chunk.size() : n;
    if (got) std::memcpy(buf, g_pre.chunk.data(), got);
    recOut("RwStreamRead(stream=" + ptrTag(stream) +
           ",buf=" + ptrTag(buf) + ",n=" + num(n) + ")=" +
           num((long long)got));
    tryMutate({722}); return (unsigned)got;
}
void* rec_colmodel_new(size_t n) {
    void* r = arenaAlloc(n);
    fillPattern((unsigned char*)r, n, 11);
    recOut("CColModel::operator new(" + num((long long)n) +
           ")=" + ptrTag(r));
    tryMutate({723}); return r;
}
void rec_colmodel_ctor(void* self) {
    std::memset(self, 0, 0x38);
    recOut("CColModel::CColModel(" + ptrTag(self) + ")");
    tryMutate({724});
}
void rec_load_col_ver2(void* data, unsigned size, void* model,
                       const char* name) {
    recOut("LoadCollisionModelVer2(data=" + ptrTag(data) +
           ",size=" + num(size) + ",model=" + ptrTag(model) +
           ",name=" + strTag(name) + ")");
    tryReenter(); tryMutate({725});
}
void rec_load_col_ver3(void* data, unsigned size, void* model,
                       const char* name) {
    recOut("LoadCollisionModelVer3(data=" + ptrTag(data) +
           ",size=" + num(size) + ",model=" + ptrTag(model) +
           ",name=" + strTag(name) + ")");
    tryReenter(); tryMutate({726});
}
void rec_load_col(void* data, void* model, const char* name) {
    recOut("LoadCollisionModel(data=" + ptrTag(data) +
           ",model=" + ptrTag(model) + ",name=" + strTag(name) +
           ")");
    tryReenter(); tryMutate({727});
}
void rec_make_multiple_alloc(void* self) {
    recOut("CColModel::MakeMultipleAlloc(" + ptrTag(self) + ")");
    tryMutate({728});
}
void rec_set_col_model(void* self, void* model, bool flag) {
    recOut("CBaseModelInfo::SetColModel(self=" + ptrTag(self) +
           ",model=" + ptrTag(model) + ",flag=" + num(flag) + ")");
    tryMutate({729});
}
void rec_remove_collision_volumes(void* self) {
    ++g_pre.removeCount;
    recOut("CColModel::RemoveCollisionVolumes(" + ptrTag(self) +
           ")#" + num(g_pre.removeCount));
    tryMutate({730});
}
// rx error
int rec_rwerror(int code, ...) {
    recOut("_rwerror(code=" + num(code) + ")=" +
           num(g_pre.rwerrorRet));
    tryMutate({731}); return g_pre.rwerrorRet;
}
void rec_rw_error_set(void* err) {
    recOut("RwErrorSet(pluginID=" + num(atc<int>(err, 0)) +
           ",errorCode=" + num(atc<int>(err, 4)) + ")");
    tryReenter(); tryMutate({732});
}
// pthread
int rec_mutex_lock(void* m) {
    recOut("pthread_mutex_lock(" + ptrTag(m) + ")");
    tryMutate({733}); return 0;
}
int rec_mutex_unlock(void* m) {
    recOut("pthread_mutex_unlock(" + ptrTag(m) + ")");
    tryMutate({734}); return 0;
}
int rec_mutex_init(void* m, const void* attr) {
    recOut("pthread_mutex_init(" + ptrTag(m) + ",attr=" +
           ptrTag(attr) + ")");
    tryMutate({735}); return 0;
}
int rec_mutex_destroy(void* m) {
    recOut("pthread_mutex_destroy(" + ptrTag(m) + ")");
    tryMutate({736}); return 0;
}
int rec_mutexattr_init(void* a) {
    recOut("pthread_mutexattr_init(" + ptrTag(a) + ")");
    tryMutate({737}); return 0;
}
int rec_mutexattr_settype(void* a, int t) {
    recOut("pthread_mutexattr_settype(" + ptrTag(a) + "," +
           num(t) + ")");
    tryMutate({738}); return 0;
}
int rec_mutexattr_destroy(void* a) {
    recOut("pthread_mutexattr_destroy(" + ptrTag(a) + ")");
    tryMutate({739}); return 0;
}
int rec_cond_broadcast(void* cond) {
    recOut("pthread_cond_broadcast(" + ptrTag(cond) + ")");
    tryMutate({740}); return 0;
}
int rec_cond_signal(void* cond) {
    recOut("pthread_cond_signal(" + ptrTag(cond) + ")");
    tryMutate({741}); return 0;
}
int rec_cond_wait(void* cond, void* mutex) {
    recOut("pthread_cond_wait(cond=" + ptrTag(cond) +
           ",mutex=" + ptrTag(mutex) + ")");
    tryMutate({742}); return 0;
}
int rec_cond_timedwait(void* cond, void* mutex, const void* ts) {
    recOut("pthread_cond_timedwait(cond=" + ptrTag(cond) +
           ",mutex=" + ptrTag(mutex) + ",ts=" + ptrTag(ts) +
           ",sec=" + num((long long)atc<long>(ts, 0)) +
           ",nsec=" + num((long long)atc<long>(ts, 8)) + ")");
    tryMutate({743}); return 0;
}
int rec_key_create(unsigned* key, void (*dtor)(void*)) {
    if (key) *key = 0xB2;
    recOut("pthread_key_create(key=" + ptrTag(key) +
           ",dtor=" + ptrTag((void*)dtor) + ")=0");
    tryMutate({744}); return 0;
}
int rec_key_delete(unsigned key) {
    recOut("pthread_key_delete(" + num(key) + ")");
    tryMutate({745}); return 0;
}
void* rec_getspecific(unsigned key) {
    void* r = g_pre.specificIdx < g_pre.specificSeq.size()
                  ? g_pre.specificSeq[g_pre.specificIdx++]
                  : g_pre.specific;
    recOut("pthread_getspecific(key=" + num(key) + ")=" +
           ptrTag(r));
    tryMutate({746}); return r;
}
int rec_setspecific(unsigned key, const void* v) {
    recOut("pthread_setspecific(key=" + num(key) +
           ",v=" + ptrTag(v) + ")=0");
    tryMutate({747}); return 0;
}
// OS application + JNI PLT
void rec_os_preinit() {
    recOut("OS_ApplicationPreinit()"); tryMutate({748});
}
int rec_os_initialize(int argc, const char** argv) {
    recOut("OS_ApplicationInitialize(argc=" + num(argc) +
           ",argv=" + ptrTag(argv) + ")=" + num(g_pre.appInitRet));
    tryMutate({749}); return g_pre.appInitRet;
}
int rec_os_startup(int w, int h, int depth, const char** argv) {
    recOut("OS_ApplicationStartup(w=" + num(w) + ",h=" + num(h) +
           ",depth=" + num(depth) + ",argv=" + ptrTag(argv) +
           ")=" + num(g_pre.startupRet));
    tryMutate({750}); return g_pre.startupRet;
}
void rec_os_event(int type, void* p) {
    std::string extra;
    if (p && type == 0x19)
        extra = ",state=" + num(atc<int>(p, 0));
    recOut("OS_ApplicationEvent(type=" + num(type) +
           ",p=" + ptrTag(p) + extra + ")");
    tryMutate({751});
}
int rec_os_tick(float dt) {
    int r = g_pre.tickIdx < g_pre.tickSeq.size()
                ? g_pre.tickSeq[g_pre.tickIdx++] : 1;
    recOut("OS_ApplicationTick(dt=" + fbits(dt) + ")=" + num(r));
    tryMutate({752}); return r;
}
int rec_gettimeofday(void* tv, void* tz) {
    std::pair<long, long> t = g_pre.timeIdx < g_pre.timeSeq.size()
                                  ? g_pre.timeSeq[g_pre.timeIdx++]
                                  : std::make_pair(0L, 0L);
    at<long>(tv, 0) = t.first; at<long>(tv, 8) = t.second;
    recOut("gettimeofday(sec=" + num(t.first) +
           ",usec=" + num(t.second) + ",tz=" + ptrTag(tz) + ")");
    tryMutate({753}); return 0;
}
int nextBool() {
    return g_pre.boolIdx < g_pre.boolSeq.size()
               ? g_pre.boolSeq[g_pre.boolIdx++] : 1;
}
int nextInt() {
    return g_pre.intIdx < g_pre.intSeq.size()
               ? g_pre.intSeq[g_pre.intIdx++] : 0;
}
std::string argTag(void* mid, long long a0) {
    for (void* m : g_pre.argMids)
        if (m == mid) return num(a0);
    return "-";
}
int rec_call_boolean(void* env, void* obj, void* mid, ...) {
    va_list ap; va_start(ap, mid);
    int a0 = va_arg(ap, int); va_end(ap);
    int r = nextBool();
    recOut("CallBooleanMethod(env=" + ptrTag(env) +
           ",obj=" + ptrTag(obj) + ",mid=" + ptrTag(mid) +
           ",a0=" + argTag(mid, a0) + ")=" + num(r));
    tryMutate({754}); return r;
}
int rec_call_int(void* env, void* obj, void* mid, ...) {
    va_list ap; va_start(ap, mid);
    int a0 = va_arg(ap, int); va_end(ap);
    int r = nextInt();
    recOut("CallIntMethod(env=" + ptrTag(env) +
           ",obj=" + ptrTag(obj) + ",mid=" + ptrTag(mid) +
           ",a0=" + argTag(mid, a0) + ")=" + num(r));
    tryMutate({755}); return r;
}
void* rec_call_object(void* env, void* obj, void* mid, ...) {
    va_list ap; va_start(ap, mid);
    int a0 = va_arg(ap, int); va_end(ap);
    void* r = arenaAlloc(16);
    recOut("CallObjectMethod(env=" + ptrTag(env) +
           ",obj=" + ptrTag(obj) + ",mid=" + ptrTag(mid) +
           ",a0=" + argTag(mid, a0) + ")=" + ptrTag(r));
    tryMutate({756}); return r;
}
void rec_call_void(void* env, void* obj, void* mid, ...) {
    recOut("CallVoidMethod(env=" + ptrTag(env) +
           ",obj=" + ptrTag(obj) + ",mid=" + ptrTag(mid) + ")");
    tryMutate({757});
}
float rec_call_float(void* env, void* obj, void* mid, ...) {
    recOut("CallFloatMethod(env=" + ptrTag(env) +
           ",obj=" + ptrTag(obj) + ",mid=" + ptrTag(mid) + ")");
    tryMutate({758}); return 0.0f;
}
// JNI vtable fabrikasi (FetchBuildinfo)
const char* jni_get_string_utf_chars(void* env, void* str,
                                     unsigned char* isCopy) {
    if (isCopy) *isCopy = 0;
    const char* r = g_pre.build[g_pre.buildIdx < 3
                                    ? g_pre.buildIdx++ : 2];
    recOut("JNI.GetStringUTFChars(env=" + ptrTag(env) +
           ",str=" + ptrTag(str) + ")=" + strTag(r));
    tryMutate({759}); return r;
}
void jni_release_string_utf_chars(void* env, void* str,
                                  const char* chars) {
    recOut("JNI.ReleaseStringUTFChars(env=" + ptrTag(env) +
           ",str=" + ptrTag(str) + ",chars=" + strTag(chars) + ")");
    tryMutate({760});
}
void jni_delete_local_ref(void* env, void* obj) {
    recOut("JNI.DeleteLocalRef(env=" + ptrTag(env) +
           ",obj=" + ptrTag(obj) + ")");
    tryMutate({761});
}
void* makeJniEnv(Fab& fab) {
    void** table = fab.obj<void*>(234);
    for (int i = 0; i < 234; ++i) table[i] = nullptr;
    table[23] = (void*)jni_delete_local_ref;        // 0xb8
    table[169] = (void*)jni_get_string_utf_chars;   // 0x548
    table[171] = (void*)jni_release_string_utf_chars; // 0x558
    void** env = fab.obj<void*>(1);
    env[0] = table;
    return env;
}
// caps sink (AND_SystemInitialize -> nvGetSystemCapabilities)
void* rec_egl_get_display(void* d) {
    void* r = arenaAlloc(16);
    recOut("eglGetDisplay(" + ptrTag(d) + ")=" + ptrTag(r));
    tryMutate({762}); return r;
}
const char* rec_egl_query_string(void* d, int name) {
    const char* r = "EGL_EXT_test";
    recOut("eglQueryString(d=" + ptrTag(d) + ",name=" + num(name) +
           ")=" + strTag(r));
    tryMutate({763}); return r;
}
const unsigned char* rec_gl_get_string(unsigned name) {
    const char* r = name == 0x1F00   ? "TestVendor"
                    : name == 0x1F01 ? "TestRenderer"
                    : name == 0x1F02 ? "OpenGL ES 3.0"
                                     : "GL_EXT_test";
    recOut("glGetString(name=" + num(name) + ")=" + strTag(r));
    tryMutate({764});
    return (const unsigned char*)r;
}
void* rec_egl_get_proc_address(const char* name) {
    recOut("eglGetProcAddress(" + strTag(name) + ")=NULL");
    tryMutate({765}); return nullptr;
}
void* rec_gzopen(const char* path, const char* mode) {
    void* r = arenaAlloc(16);
    recOut("gzopen(path=" + strTag(path) + ",mode=" + strTag(mode) +
           ")=" + ptrTag(r));
    tryMutate({766}); return r;
}
char* rec_gzgets(void* gz, char* buf, int len) {
    if (g_pre.gzIdx >= g_pre.gzLines.size()) {
        recOut("gzgets(" + ptrTag(gz) + ")=NULL");
        tryMutate({767}); return nullptr;
    }
    std::string line = g_pre.gzLines[g_pre.gzIdx++];
    std::strncpy(buf, line.c_str(), (size_t)len - 1);
    buf[len - 1] = 0;
    recOut("gzgets(" + ptrTag(gz) + ")=" + strTag(buf));
    tryMutate({767}); return buf;
}
int rec_gzclose(void* gz) {
    recOut("gzclose(" + ptrTag(gz) + ")"); tryMutate({768});
    return 0;
}

// ---------------------------------------------------------- collision
void case_batch7_collision(dt::Ctx& c) {
    void *oClump, *rClump, *oShut, *rShut;
    bool ok = true;
    ok &= claimFn(c, "_ZL24ClumpCollisionStreamReadP8RwStreamiPvii",
                  0x3A3C98, oClump, rClump);
    ok &= claimFn(c, "_ZN14CTempColModels8ShutdownEv", 0x3A67A4,
                  oShut, rShut);
    if (!ok) return;
    using ClumpFn = void* (*)(void*, int, void*, int, int);
    using VoidFn = void (*)();
    ClumpFn clump[2] = {(ClumpFn)oClump, (ClumpFn)rClump};
    VoidFn shut[2] = {(VoidFn)oShut, (VoidFn)rShut};
    Sides sides;
    auto patch = [&](std::initializer_list<const char*> n, void* v,
                     bool ro, bool rr, const char* w) {
        ok &= patchSink(c, sides, oClump, rClump, n, v, ro, rr, w);
    };
    patch({"_ZN10CMemoryMgr14LockScratchPadEv"},
          (void*)rec_lock_scratch, true, true, "got LockScratchPad");
    patch({"_ZN10CMemoryMgr17ReleaseScratchPadEv"},
          (void*)rec_release_scratch, true, true,
          "got ReleaseScratchPad");
    patch({"_Z12RwStreamReadP8RwStreamPvj"},
          (void*)rec_rw_stream_read, true, true, "got RwStreamRead");
    patch({"_ZN9CColModelnwEm"}, (void*)rec_colmodel_new, true,
          true, "got CColModel new");
    patch({"_ZN9CColModelC1Ev"}, (void*)rec_colmodel_ctor, true,
          true, "got CColModel ctor");
    patch({"_ZN11CFileLoader22LoadCollisionModelVer2EPhjR9CColModelPKc"},
          (void*)rec_load_col_ver2, true, true, "got LoadVer2");
    patch({"_ZN11CFileLoader22LoadCollisionModelVer3EPhjR9CColModelPKc"},
          (void*)rec_load_col_ver3, true, true, "got LoadVer3");
    patch({"_ZN11CFileLoader18LoadCollisionModelEPhR9CColModelPKc"},
          (void*)rec_load_col, true, true, "got LoadCol");
    patch({"_ZN9CColModel17MakeMultipleAllocEv"},
          (void*)rec_make_multiple_alloc, true, true,
          "got MakeMultipleAlloc");
    patch({"_ZN14CBaseModelInfo11SetColModelEP9CColModelb"},
          (void*)rec_set_col_model, true, true, "got SetColModel");
    patch({"_ZN9CColModel22RemoveCollisionVolumesEv"},
          (void*)rec_remove_collision_volumes, true, true,
          "got RemoveCollisionVolumes");
    if (!ok) return;
    GlobalGuard guard;
    GlobalSlot scratch, gpInfo;
    ok &= resolveGlobal(c, 0xD2D638, {"rev_PC_Scratch"}, 0x1000,
                        "PC_Scratch", scratch, guard);
    ok &= resolveGlobal(
        c, 0x976088, {"rev__ZN12_GLOBAL__N_120gpCollisionModelInfoE"},
        8, "gpCollisionModelInfo", gpInfo, guard);
    struct ModelGlobal { const char* mangled; uintptr_t addr;
                         const char* name; GlobalSlot slot; };
    ModelGlobal models[] = {
        {"_ZN14CTempColModels15ms_colModelBBoxE", 0x9760C8,
         "ms_colModelBBox", {}},
        {"_ZN14CTempColModels15ms_colModelPed1E", 0x976560,
         "ms_colModelPed1", {}},
        {"_ZN14CTempColModels15ms_colModelPed2E", 0x976598,
         "ms_colModelPed2", {}},
        {"_ZN14CTempColModels16ms_colModelDoor1E", 0x9765D0,
         "ms_colModelDoor1", {}},
        {"_ZN14CTempColModels18ms_colModelBumper1E", 0x976608,
         "ms_colModelBumper1", {}},
        {"_ZN14CTempColModels17ms_colModelPanel1E", 0x976640,
         "ms_colModelPanel1", {}},
        {"_ZN14CTempColModels18ms_colModelBonnet1E", 0x976678,
         "ms_colModelBonnet1", {}},
        {"_ZN14CTempColModels16ms_colModelBoot1E", 0x9766B0,
         "ms_colModelBoot1", {}},
        {"_ZN14CTempColModels17ms_colModelWheel1E", 0x9766E8,
         "ms_colModelWheel1", {}},
        {"_ZN14CTempColModels20ms_colModelBodyPart1E", 0x976720,
         "ms_colModelBodyPart1", {}},
        {"_ZN14CTempColModels20ms_colModelBodyPart2E", 0x976758,
         "ms_colModelBodyPart2", {}},
        {"_ZN14CTempColModels17ms_colModelWeaponE", 0x976790,
         "ms_colModelWeapon", {}},
        {"_ZN14CTempColModels17ms_colModelCutObjE", 0x976100,
         "ms_colModelCutObj", {}},
    };
    for (auto& m : models) {
        std::string rev = std::string("rev_") + m.mangled;
        size_t sz = std::string(m.name) == "ms_colModelCutObj"
                        ? 20 * 0x38 : 0x38;
        // revNames butuh literal hidup: pakai buffer statik
        static thread_local std::string buf;
        buf = rev;
        ok &= resolveGlobal(c, m.addr, {buf.c_str()}, sz, m.name,
                            m.slot, guard);
    }
    if (!ok) return;
    auto clumpScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side}; g_fab = &fab;
            fillPattern((unsigned char*)scratch.p[side], 0x1000, 3);
            unsigned char* info = (unsigned char*)fab.zeroObj(0x40);
            at<unsigned short>(info, 0x2c) = 0x1234;
            gpInfo.v<void*>(side) = info;
            void* stream = fab.zeroObj(0x20);
            auto makeChunk = [&](uint32_t magic, uint32_t dataSize) {
                g_pre.chunk.assign(0x40, 0);
                std::memcpy(g_pre.chunk.data(), &magic, 4);
                std::memcpy(g_pre.chunk.data() + 4, &dataSize, 4);
                for (size_t i = 8; i < g_pre.chunk.size(); ++i)
                    g_pre.chunk[i] = (unsigned char)(i * 7 + 1);
            };
            int size = 0x40;
            if (kind == 0) makeChunk(0x324C4F43, 0x38);      // COL2
            else if (kind == 1) makeChunk(0x334C4F43, 0x30); // COL3
            else if (kind == 2) makeChunk(0x4C4C4F43, 0x30); // COLL
            else if (kind == 3) makeChunk(0xDEADBEEF, 0x30); // lain
            else if (kind == 4) makeChunk(0x324C4F43, 0x10); // underflow
            else if (kind == 5) { // mutasi flags di SetColModel
                makeChunk(0x334C4F43, 0x28);
                g_pre.mutateMode = 729;
                g_mutateHook = [&](int) {
                    at<unsigned short>(info, 0x2c) = 0x00FF;
                    out("mutasi flags=00ff");
                };
            } else { // reentransi: nested COLL dari LoadVer2
                makeChunk(0x324C4F43, 0x38);
                g_reenterHook = [&] {
                    std::vector<unsigned char> saved = g_pre.chunk;
                    makeChunk(0x4C4C4F43, 0x30);
                    void* nestedStream = fab.zeroObj(0x20);
                    void* nr = callClaim([&] {
                        return clump[side](nestedStream, 0x40,
                                           nullptr, 0, 0);
                    });
                    out("nested ret=" + ptrTag(nr) +
                        " flags=" +
                        num(atc<unsigned short>(info, 0x2c)));
                    g_pre.chunk = saved;
                };
            }
            void* r = callClaim([&] {
                return clump[side](stream, size, fab.zeroObj(8), 5, 6);
            });
            out("clump kind=" + num(kind) + " ret=" + ptrTag(r) +
                " stream=" + ptrTag(stream) +
                " flags=" + num(atc<unsigned short>(info, 0x2c)) +
                " scratchHash=" +
                hashBytes((unsigned char*)scratch.p[side], 0x40) +
                " infoHash=" + hashNorm(info, 0x40));
        };
    };
    const char* wantClump[7] = {"LoadCollisionModelVer2",
                                "LoadCollisionModelVer3",
                                "LoadCollisionModel(data=fn:PC_Scratch+32",
                                "LoadCollisionModel(data=fn:PC_Scratch+0",
                                "size=4294967288",
                                "mutasi flags=00ff",
                                "reentransi(inClaim=1)"};
    for (int k = 0; k < 7; ++k)
        script(c, {"clump kind=" + num(k), wantClump[k],
                   "SetColModel", "ReleaseScratchPad"},
               k == 3 ? std::vector<std::string>{"Ver2", "Ver3"}
                      : std::vector<std::string>{},
               "ClumpCollisionStreamRead " + num(k), clumpScript(k));
    auto shutScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side}; g_fab = &fab;
            int seed = 20;
            for (auto& m : models) {
                fillPattern((unsigned char*)m.slot.p[side],
                            m.slot.size, seed++);
            }
            if (kind == 1) {
                g_pre.mutateMode = 730;
                g_mutateHook = [&](int) {
                    ((unsigned char*)models[0].slot.p[side])[0] ^= 0xFF;
                    out("mutasi BBox[0]");
                };
            }
            callClaimVoid([&] { shut[side](); });
            std::string hashes;
            for (auto& m : models)
                hashes += std::string(m.name) + "=" +
                          hashBytes((unsigned char*)m.slot.p[side],
                                    m.slot.size) + " ";
            out("shutdown kind=" + num(kind) +
                " count=" + num(g_pre.removeCount) + " " + hashes);
        };
    };
    for (int k = 0; k < 2; ++k)
        script(c, {"shutdown kind=" + num(k), "count=33",
                   "RemoveCollisionVolumes(fn:ms_colModelBBox+0)#1",
                   "RemoveCollisionVolumes(fn:ms_colModelCutObj+1064)#33"},
               {}, "CTempColModels::Shutdown " + num(k),
               shutScript(k));
}

// ---------------------------------------------------------- rx
void case_batch7_rx(dt::Ctx& c) {
    void *oFn, *rFn;
    bool ok = claimFn(
        c, "_Z46RxRenderStateVectorGetDefaultRenderStateVectorv",
        0x27C014, oFn, rFn);
    if (!ok) return;
    using Fn = void* (*)();
    Fn fn[2] = {(Fn)oFn, (Fn)rFn};
    Sides sides;
    ok &= patchSink(c, sides, oFn, rFn, {"_Z8_rwerroriz"},
                    (void*)rec_rwerror, true, true, "got _rwerror");
    ok &= patchSink(c, sides, oFn, rFn, {"_Z10RwErrorSetP7RwError"},
                    (void*)rec_rw_error_set, true, true,
                    "got RwErrorSet");
    if (!ok) return;
    GlobalGuard guard;
    GlobalSlot engineInst, pipeOff;
    ok &= resolveGlobal(c, 0x89A358, {"rev_RwEngineInstance"}, 8,
                        "RwEngineInstance", engineInst, guard);
    ok &= resolveGlobal(c, 0x89A778, {"rev__rxPipelineGlobalsOffset"},
                        4, "_rxPipelineGlobalsOffset", pipeOff, guard);
    if (!ok) return;
    auto scr = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side}; g_fab = &fab;
            unsigned char* engine = (unsigned char*)fab.zeroObj(0x400);
            fillPattern(engine, 0x400, 5);
            at<int>(engine, 0x280) = kind == 0 ? 3 : kind == 1 ? 2 : 0;
            engineInst.v<void*>(side) = engine;
            pipeOff.v<int>(side) = kind == 3 ? -0x40 : 0x100;
            if (kind == 3) at<int>(engine, 0x280) = 3;
            if (kind == 4) { // mutasi status di _rwerror
                at<int>(engine, 0x280) = 2;
                g_pre.mutateMode = 731;
                g_mutateHook = [&](int) {
                    at<int>(engine, 0x280) = 3;
                    out("mutasi engineStatus=3");
                };
            }
            if (kind == 5) { // reentransi dari RwErrorSet
                at<int>(engine, 0x280) = 1;
                g_reenterHook = [&] {
                    at<int>(engine, 0x280) = 3;
                    void* nr = callClaim([&] { return fn[side](); });
                    out("nested ret=" + ptrTag(nr));
                    at<int>(engine, 0x280) = 1;
                };
            }
            void* r = callClaim([&] { return fn[side](); });
            out("rx kind=" + num(kind) + " ret=" + ptrTag(r) +
                " engine=" + ptrTag(engine) +
                " status=" + num(atc<int>(engine, 0x280)) +
                " off=" + num(pipeOff.v<int>(side)));
        };
    };
    for (int k = 0; k < 6; ++k)
        script(c, {"rx kind=" + num(k),
                   (k == 0 || k == 3) ? "ret=A+" : "RwErrorSet"},
               (k == 0 || k == 3)
                   ? std::vector<std::string>{"_rwerror"}
                   : std::vector<std::string>{},
               "RxRenderStateVectorGetDefault " + num(k), scr(k));
}

// ---------------------------------------------------------- load_file
sigjmp_buf g_faultJmp;
volatile sig_atomic_t g_faultSig = 0;
void* volatile g_faultAddr = nullptr;
void faultHandler(int sig, siginfo_t* info, void*) {
    g_faultSig = sig;
    g_faultAddr = info ? info->si_addr : nullptr;
    siglongjmp(g_faultJmp, 1);
}
void case_batch7_loadfile(dt::Ctx& c) {
    void *oFn, *rFn;
    bool ok = claimFn(c, "_Z9load_filePKc", 0x3315CC, oFn, rFn);
    if (!ok) return;
    using Fn = char* (*)(const char*);
    Fn fn[2] = {(Fn)oFn, (Fn)rFn};
    Sides sides;
    auto patch = [&](std::initializer_list<const char*> n, void* v,
                     bool ro, bool rr, const char* w) {
        ok &= patchSink(c, sides, oFn, rFn, n, v, ro, rr, w);
    };
    patch({"malloc"}, (void*)rec_malloc, true, true, "got malloc");
    patch({"free"}, (void*)rec_free, true, true, "got free");
    patch({"sprintf"}, (void*)rec_sprintf, true, true, "got sprintf");
    patch({"strcasecmp"}, (void*)rec_strcasecmp, false, false,
          "got strcasecmp");
    patch({"strstr"}, (void*)rec_strstr, false, false, "got strstr");
    patch({"strlen"}, (void*)rec_strlen, false, false, "got strlen");
    patch({"memcpy"}, (void*)rec_memcpy, false, false, "got memcpy");
    patch({"strcpy"}, (void*)rec_strcpy, false, false, "got strcpy");
    patch({"strncpy"}, (void*)rec_strncpy, false, false,
          "got strncpy");
    patch({"AAssetManager_open"}, (void*)rec_asset_open, true, true,
          "got AAssetManager_open");
    patch({"fopen"}, (void*)rec_fopen, true, true, "got fopen");
    patch({"ftell"}, (void*)rec_ftell, true, true, "got ftell");
    patch({"fseek"}, (void*)rec_fseek, true, true, "got fseek");
    patch({"fread"}, (void*)rec_fread, true, true, "got fread");
    patch({"fclose"}, (void*)rec_fclose, true, true, "got fclose");
    patch({"AAsset_getLength"}, (void*)rec_asset_length, true, true,
          "got AAsset_getLength");
    patch({"AAsset_getRemainingLength"},
          (void*)rec_asset_remaining, true, true,
          "got AAsset_getRemainingLength");
    patch({"AAsset_read"}, (void*)rec_asset_read, true, true,
          "got AAsset_read");
    patch({"AAsset_close"}, (void*)rec_asset_close, true, true,
          "got AAsset_close");
    patch({"_Znam"}, (void*)rec_new_array, true, true,
          "got operator new[]");
    if (!ok) return;
    GlobalGuard guard;
    GlobalSlot storageRoot, manager, assetsFiles, readApk;
    ok &= resolveGlobal(c, 0x8B46A8, {"rev_StorageRootBuffer"},
                        0x200, "StorageRootBuffer", storageRoot, guard);
    ok &= resolveGlobal(
        c, 0x8B60B0,
        {"rev__ZN12_GLOBAL__N_19s_managerE", "rev__ZL9s_manager"},
        8, "s_manager", manager, guard);
    ok &= resolveGlobal(c, 0x8B6098, {"rev__ZL11assetsFiles"}, 0x10,
                        "assetsFiles", assetsFiles, guard);
    ok &= resolveGlobal(
        c, 0x8B8280,
        {"rev__ZN12_GLOBAL__N_112ReadApkAsZipE",
         "rev__ZZ7NvFOpenPKcS0_bbE12ReadApkAsZip"},
        1, "ReadApkAsZip", readApk, guard);
    if (!ok) return;
    auto seed = [&](Fab& fab, int side) {
        std::memset(storageRoot.p[side], 0, 0x200);
        std::strcpy((char*)storageRoot.p[side], "/root/");
        manager.v<void*>(side) = fab.zeroObj(16);
        assetsFiles.zero(side);
        readApk.v<unsigned char>(side) = 0;
    };
    auto scr = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side}; g_fab = &fab;
            seed(fab, side);
            char* path = fab.str("data.bin");
            if (kind == 0) { // asset, remain < len
                g_pre.assetRet = fab.zeroObj(16);
                g_pre.assetLenSeq = {10, 10, 10};
                g_pre.assetRemain = 4;
                g_pre.assetContent = "0123456789";
            } else if (kind == 1) { // asset penuh
                g_pre.assetRet = fab.zeroObj(16);
                g_pre.assetLenSeq = {5, 5, 5};
                g_pre.assetRemain = 5;
                g_pre.assetContent = "hello";
            } else if (kind == 2) { // fopen FILE
                g_pre.assetRet = nullptr;
                g_pre.fopenRet = fab.zeroObj(16);
                g_pre.ftellSeq = {3, 8};
                g_pre.freadContent = "filedata";
            } else if (kind == 3) { // handle null -> SIGSEGV
                g_pre.assetRet = nullptr;
                g_pre.fopenRet = nullptr;
            } else if (kind == 4) { // mutasi remain di getLength
                g_pre.assetRet = fab.zeroObj(16);
                g_pre.assetLenSeq = {10, 10, 10};
                g_pre.assetRemain = 10;
                g_pre.assetContent = "0123456789";
                g_pre.mutateMode = 716;
                g_mutateHook = [&](int) {
                    g_pre.assetRemain = 2;
                    out("mutasi remain=2");
                };
            } else { // reentransi dari AAsset_read
                g_pre.assetRet = fab.zeroObj(16);
                g_pre.assetLenSeq = {5, 5, 5, 3, 3, 3};
                g_pre.assetRemain = 5;
                g_pre.assetContent = "hello";
                g_reenterHook = [&] {
                    long savedRemain = g_pre.assetRemain;
                    std::string savedContent = g_pre.assetContent;
                    void* savedAsset = g_pre.assetRet;
                    g_pre.assetRemain = 3;
                    g_pre.assetContent = "abc";
                    g_pre.assetRet = fab.zeroObj(16);
                    char* nestedPath = fab.str("nested.bin");
                    char* nr = callClaim(
                        [&] { return fn[side](nestedPath); });
                    out(std::string("nested buf=") + strTag(nr));
                    g_pre.assetRemain = savedRemain;
                    g_pre.assetContent = savedContent;
                    g_pre.assetRet = savedAsset;
                };
            }
            if (kind == 3) {
                struct sigaction sa {}, old {};
                sa.sa_sigaction = faultHandler;
                sa.sa_flags = SA_SIGINFO;
                sigemptyset(&sa.sa_mask);
                sigaction(SIGSEGV, &sa, &old);
                g_faultSig = 0; g_faultAddr = nullptr;
                if (sigsetjmp(g_faultJmp, 1) == 0) {
                    char* r = callClaim([&] { return fn[side](path); });
                    out("loadfile kind=3 nofault ret=" + ptrTag(r));
                } else {
                    out("loadfile kind=3 fault sig=" +
                        num(g_faultSig) + " addr=" +
                        ptrTag(g_faultAddr));
                }
                sigaction(SIGSEGV, &old, nullptr);
                return;
            }
            char* r = callClaim([&] { return fn[side](path); });
            out("loadfile kind=" + num(kind) + " buf=" + strTag(r) +
                " bufTag=" + ptrTag(r));
        };
    };
    const char* wantLoad[6] = {"AAsset_read", "buf=\"hello\"",
                               "fread", "fault sig=11 addr=NULL",
                               "mutasi remain=2",
                               "reentransi(inClaim=1)"};
    for (int k = 0; k < 6; ++k)
        script(c, {"loadfile kind=" + num(k), wantLoad[k],
                   "sprintf", "AAssetManager_open"},
               k == 2 ? std::vector<std::string>{"AAsset_read"}
                      : std::vector<std::string>{},
               "load_file " + num(k), scr(k));
}

// ---------------------------------------------------------- appmain
struct CallArgsMirror {
    long long i[10]{}; double d = 0.0; void* obj = nullptr;
};
struct HostHooksMirror {
    std::function<void*()> currentEnv;
    std::function<void(int, void*)> libInputEvent;
    std::function<void(int, void*)> osApplicationEvent;
    std::function<int(void*, void*, void*, const CallArgsMirror&)>
        callInt;
    std::function<float(void*, void*, void*, const CallArgsMirror&)>
        callFloat;
    std::function<unsigned char(void*, void*, void*,
                                const CallArgsMirror&)> callBoolean;
    std::function<void*(void*, void*, void*, const CallArgsMirror&)>
        callObject;
    std::function<void(void*, void*, void*, const CallArgsMirror&)>
        callVoid;
    std::function<int(int, const char*, const char*, const char*)>
        logPrint;
    std::function<void(void*, bool)> nvGetSystemCapabilities;
    std::function<int(const char*, void**)> zipFindFromStorage;
};
struct AppSetup {
    Sides sides;
    GlobalGuard guard;
    GlobalSlot lastAxis, baseTime, initted, storageKey, fileMutex,
        billingMutex, gameServiceMutex, eglCtx, doInit, isInit,
        paused, wasPaused, multiplayer, lowMem, appInitialized,
        appStarted, winSize, items, numItems, iter, lastCurrent,
        lastPrint, conflict, thizZL, thizC, thizL41, makeZL, makeC,
        unmakeZL, unmakeC, initEglZL, initEglC, finish, queue,
        alreadyFinishing, getDevType, wifi, network, getBuild,
        chip, form, defined, buildinfo, accel, gpType, gpMask,
        nvToKk, kkDown, kkChar, kkShift, appControlled, appUses,
        firstAsync, achievements, achievementCount, procAction,
        procX, procY, gpTypeM, gpButtonsM, gpAxisM;
    HostHooksMirror* hooks = nullptr;
    HostHooksMirror savedHooks;
    bool hooksInstalled = false;
    ~AppSetup() {
        if (hooks && hooksInstalled) *hooks = savedHooks;
    }
    bool init(dt::Ctx& c, void* oFn, void* rFn) {
        bool ok = true;
        auto patch = [&](std::initializer_list<const char*> n, void* v,
                         bool ro, bool rr, const char* w) {
            ok &= patchSink(c, sides, oFn, rFn, n, v, ro, rr, w);
        };
        patch({"_Z21OS_ApplicationPreinitv"}, (void*)rec_os_preinit,
              true, true, "got OS_ApplicationPreinit");
        patch({"memset"}, (void*)rec_memset, false, false,
              "got memset");
        patch({"gettimeofday"}, (void*)rec_gettimeofday, true, true,
              "got gettimeofday");
        patch({"pthread_key_create"}, (void*)rec_key_create, true,
              true, "got key_create");
        patch({"pthread_key_delete"}, (void*)rec_key_delete, true,
              true, "got key_delete");
        patch({"malloc"}, (void*)rec_malloc, false, false,
              "got malloc");
        patch({"free"}, (void*)rec_free, false, false, "got free");
        patch({"pthread_setspecific"}, (void*)rec_setspecific, false,
              false, "got setspecific");
        patch({"pthread_getspecific"}, (void*)rec_getspecific, true,
              true, "got getspecific");
        patch({"_Znwm"}, (void*)rec_new, true, true, "got new");
        patch({"_ZdlPv"}, (void*)rec_delete, false, false,
              "got delete");
        patch({"_ZdaPv"}, (void*)rec_delete_array, false, false,
              "got delete[]");
        patch({"pthread_mutexattr_init"}, (void*)rec_mutexattr_init,
              true, true, "got mutexattr_init");
        patch({"pthread_mutexattr_settype"},
              (void*)rec_mutexattr_settype, true, true,
              "got mutexattr_settype");
        patch({"pthread_mutexattr_destroy"},
              (void*)rec_mutexattr_destroy, false, false,
              "got mutexattr_destroy");
        patch({"pthread_mutex_init"}, (void*)rec_mutex_init, true,
              true, "got mutex_init");
        patch({"pthread_mutex_lock"}, (void*)rec_mutex_lock, true,
              true, "got mutex_lock");
        patch({"pthread_mutex_unlock"}, (void*)rec_mutex_unlock,
              true, true, "got mutex_unlock");
        patch({"pthread_mutex_destroy"}, (void*)rec_mutex_destroy,
              false, false, "got mutex_destroy");
        patch({"pthread_cond_broadcast"}, (void*)rec_cond_broadcast,
              false, false, "got cond_broadcast");
        patch({"pthread_cond_signal"}, (void*)rec_cond_signal, false,
              false, "got cond_signal");
        patch({"pthread_cond_wait"}, (void*)rec_cond_wait, false,
              false, "got cond_wait");
        patch({"pthread_cond_timedwait"}, (void*)rec_cond_timedwait,
              false, false, "got cond_timedwait");
        patch({"__android_log_print"}, (void*)rec_android_log, false,
              false, "got android_log");
        patch({"_ZN7_JNIEnv17CallBooleanMethodEP8_jobjectP10_jmethodIDz"},
              (void*)rec_call_boolean, true, true, "got CallBoolean");
        patch({"_ZN7_JNIEnv13CallIntMethodEP8_jobjectP10_jmethodIDz"},
              (void*)rec_call_int, true, false, "got CallInt");
        patch({"_ZN7_JNIEnv16CallObjectMethodEP8_jobjectP10_jmethodIDz"},
              (void*)rec_call_object, true, true, "got CallObject");
        patch({"_ZN7_JNIEnv14CallVoidMethodEP8_jobjectP10_jmethodIDz"},
              (void*)rec_call_void, false, false, "got CallVoid");
        patch({"_ZN7_JNIEnv15CallFloatMethodEP8_jobjectP10_jmethodIDz"},
              (void*)rec_call_float, false, false, "got CallFloat");
        patch({"_Z24OS_ApplicationInitializeiPPKc"},
              (void*)rec_os_initialize, true, true,
              "got OS_ApplicationInitialize");
        patch({"_Z21OS_ApplicationStartupiiiPPKc"},
              (void*)rec_os_startup, true, true,
              "got OS_ApplicationStartup");
        patch({"_Z19OS_ApplicationEvent11OSEventTypePv"},
              (void*)rec_os_event, true, true, "got OS_ApplicationEvent");
        patch({"_Z18OS_ApplicationTickf"}, (void*)rec_os_tick, true,
              true, "got OS_ApplicationTick");
        patch({"usleep"}, (void*)rec_usleep, false, false,
              "got usleep");
        patch({"eglGetDisplay"}, (void*)rec_egl_get_display, false,
              false, "got eglGetDisplay");
        patch({"eglQueryString"}, (void*)rec_egl_query_string, false,
              false, "got eglQueryString");
        patch({"glGetString"}, (void*)rec_gl_get_string, false,
              false, "got glGetString");
        patch({"eglGetProcAddress"}, (void*)rec_egl_get_proc_address,
              false, false, "got eglGetProcAddress");
        patch({"fopen"}, (void*)rec_fopen, false, false, "got fopen");
        patch({"fread"}, (void*)rec_fread, false, false, "got fread");
        patch({"fclose"}, (void*)rec_fclose, false, false,
              "got fclose");
        patch({"gzopen"}, (void*)rec_gzopen, false, false,
              "got gzopen");
        patch({"gzgets"}, (void*)rec_gzgets, false, false,
              "got gzgets");
        patch({"gzclose"}, (void*)rec_gzclose, false, false,
              "got gzclose");
        patch({"strcpy"}, (void*)rec_strcpy, false, false,
              "got strcpy");
        patch({"strcasecmp"}, (void*)rec_strcasecmp, false, false,
              "got strcasecmp");
        patch({"strlen"}, (void*)rec_strlen, false, false,
              "got strlen");
        patch({"strstr"}, (void*)rec_strstr, false, false,
              "got strstr");
        if (!ok) return false;
        auto G = [&](uintptr_t addr,
                     std::initializer_list<const char*> rev, size_t sz,
                     const char* name, GlobalSlot& slot) {
            ok &= resolveGlobal(c, addr, rev, sz, name, slot, guard);
        };
        G(0x8B48A8, {"rev_lastGamepadAxis"}, 0x60, "lastGamepadAxis",
          lastAxis);
        G(0x8B4F08, {"rev_base_time"}, 8, "base_time", baseTime);
        G(0x8B4F00, {"rev_ANDThread_Initted"}, 1, "ANDThread_Initted",
          initted);
        G(0x8B4EFC, {"rev_ANDThreadStorageKey"}, 4,
          "ANDThreadStorageKey", storageKey);
        G(0x8B4698, {"rev_fileMutex"}, 8, "fileMutex", fileMutex);
        G(0x8B4F68, {"rev_billingMutex"}, 8, "billingMutex",
          billingMutex);
        G(0x8B4F88, {"rev_gameServiceMutex"}, 8, "gameServiceMutex",
          gameServiceMutex);
        G(0x8B4E88, {"rev_AndroidEGLContext"}, 8, "AndroidEGLContext",
          eglCtx);
        G(0x8B4EAC, {"rev_DoInitGraphics"}, 1, "DoInitGraphics",
          doInit);
        G(0x8B4E90, {"rev_IsInitGraphics"}, 1, "IsInitGraphics",
          isInit);
        G(0x85DC5C, {"rev_IsAndroidPaused"}, 4, "IsAndroidPaused",
          paused);
        G(0x8B4E84, {"rev_WasAndroidPaused"}, 4, "WasAndroidPaused",
          wasPaused);
        G(0x8B4E94, {"rev_IsAndroidInMultiplayer"}, 4,
          "IsAndroidInMultiplayer", multiplayer);
        G(0x8B4E74, {"rev_isLowMemoryDevice"}, 1, "isLowMemoryDevice",
          lowMem);
        G(0x8B4E81, {"rev_AND_AppInitialized"}, 1, "AND_AppInitialized",
          appInitialized);
        G(0x8B4E82, {"rev_AND_AppStarted"}, 1, "AND_AppStarted",
          appStarted);
        G(0x85DC54, {"rev_windowSize"}, 8, "windowSize", winSize);
        G(0x8B4F70, {"rev_items"}, 8, "items", items);
        G(0x8B4F78, {"rev_numItems"}, 4, "numItems", numItems);
        G(0x8B4EB0, {"rev__ZZ14NVEventAppMainiPPcE4iter"}, 4,
          "NVEventAppMain::iter", iter);
        G(0x8B4F20, {"rev__ZZ15OS_TimeAccuratevE17last_current_time"},
          8, "last_current_time", lastCurrent);
        G(0x8B4F28, {"rev__ZZ15OS_TimeAccuratevE9lastPrint"}, 8,
          "lastPrint", lastPrint);
        G(0x8B4FB0,
          {"rev__ZN12_GLOBAL__N_117s_conflictHandlerE",
           "rev__ZL17s_conflictHandler"},
          8, "s_conflictHandler", conflict);
        G(0x8B60C0, {"rev__ZL18s_event_globalThiz"}, 8,
          "s_event_globalThizZL", thizZL);
        G(0x8B60C0, {"rev_s_event_globalThiz"}, 8,
          "s_event_globalThizC", thizC);
        G(0x8B60C0, {"rev_L41_s_event_globalThiz"}, 8,
          "s_event_globalThizL41", thizL41);
        G(0x8B79B8, {"rev__ZL13s_makeCurrent"}, 8, "s_makeCurrentZL",
          makeZL);
        G(0x8B79B8, {"rev_s_makeCurrent"}, 8, "s_makeCurrentC",
          makeC);
        G(0x8B79C0, {"rev__ZL15s_unMakeCurrent"}, 8,
          "s_unMakeCurrentZL", unmakeZL);
        G(0x8B79C0, {"rev_s_unMakeCurrent"}, 8, "s_unMakeCurrentC",
          unmakeC);
        G(0x8B79B0, {"rev__ZL9s_initEGL"}, 8, "s_initEGLZL",
          initEglZL);
        G(0x8B79B0, {"rev_s_initEGL"}, 8, "s_initEGLC", initEglC);
        G(0x8B81F8, {"rev__ZL8s_finish"}, 8, "s_finish", finish);
        G(0x8B6108, {"rev__ZN12_GLOBAL__N_112s_eventQueueE"}, 0x18A8,
          "s_eventQueue", queue);
        G(0x8BDDD8,
          {"rev__ZN12_GLOBAL__N_118s_alreadyFinishingE",
           "rev__ZL18s_alreadyFinishing"},
          1, "s_alreadyFinishing", alreadyFinishing);
        G(0x8BD5C0, {"rev_s_GetDeviceType"}, 8, "s_GetDeviceType",
          getDevType);
        G(0x8BD6B8, {"rev_s_IsWifiAvailable"}, 8, "s_IsWifiAvailable",
          wifi);
        G(0x8BD6B0, {"rev_s_IsNetworkAvailable"}, 8,
          "s_IsNetworkAvailable", network);
        G(0x8BD5D0, {"rev_s_GetAndroidBuildinfo"}, 8,
          "s_GetAndroidBuildinfo", getBuild);
        G(0x85DC6C, {"rev_deviceChip"}, 4, "deviceChip", chip);
        G(0x85DC70, {"rev_deviceForm"}, 4, "deviceForm", form);
        G(0x85DC74, {"rev_definedDevice"}, 4, "definedDevice",
          defined);
        G(0x8BD7E8, {"rev_staticBuildinfo"}, 768, "staticBuildinfo",
          buildinfo);
        G(0x8B4918, {"rev_accelerometerValues"}, 12,
          "accelerometerValues", accel);
        G(0x85DC44, {"rev_lastGamepadType"}, 16, "lastGamepadType",
          gpType);
        G(0x8B4908, {"rev_lastGamepadMask"}, 16, "lastGamepadMask",
          gpMask);
        G(0x8B4940, {"rev_NVtoKK"}, 0x3FC, "NVtoKK", nvToKk);
        G(0x8B4D3C, {"rev_KKDown"}, 100, "KKDown", kkDown);
        G(0x8B4DA0, {"rev_KKtoChar"}, 100, "KKtoChar", kkChar);
        G(0x8B4E04, {"rev_KKtoShiftedChar"}, 100, "KKtoShiftedChar",
          kkShift);
        G(0x8B4F7C,
          {"rev__ZN12_GLOBAL__N_120appControlledUpdatesE",
           "rev__ZL20appControlledUpdates"},
          1, "appControlledUpdates", appControlled);
        G(0x8B4F7D,
          {"rev__ZN12_GLOBAL__N_114appUsesBillingE",
           "rev__ZL14appUsesBilling"},
          1, "appUsesBilling", appUses);
        G(0x8B46A0, {"rev__ZN11AndroidFile14firstAsyncFileE"}, 8,
          "firstAsyncFile", firstAsync);
        G(0x8B4FA0, {"rev_achievements"}, 8, "achievements",
          achievements);
        G(0x8B4FA8, {"rev_achievementCount"}, 4, "achievementCount",
          achievementCount);
        G(0x85DC60, {"rev__ZZ13ProcessEventsbE10lastAction"}, 8,
          "ProcessEvents::lastAction", procAction);
        G(0x8B4E9C, {"rev__ZZ13ProcessEventsbE5lastX"}, 8,
          "ProcessEvents::lastX", procX);
        G(0x8B4EA4, {"rev__ZZ13ProcessEventsbE5lastY"}, 8,
          "ProcessEvents::lastY", procY);
        G(0x8BD558, {"rev_s_getGamepadType"}, 8, "s_getGamepadType",
          gpTypeM);
        G(0x8BD560, {"rev_s_getGamepadButtons"}, 8,
          "s_getGamepadButtons", gpButtonsM);
        G(0x8BD568, {"rev_s_getGamepadAxis"}, 8, "s_getGamepadAxis",
          gpAxisM);
        if (!ok) return false;
        // Hook L41 rev: recorder pengganti PLT JNI rev
        // (preseden wave36); orig memakai PLT recorder.
        using HostFn = HostHooksMirror& (*)();
        HostFn hostFn = c.rev<HostFn>("_Z7L41Hostv");
        c.check(hostFn != nullptr, "rev L41Host");
        if (!hostFn) return false;
        hooks = &hostFn();
        savedHooks = *hooks;
        hooksInstalled = true;
        hooks->libInputEvent = [](int t, void* p) {
            recOut("LIB_InputEvent(type=" + num(t) +
                   ",p=" + ptrTag(p) + ")");
        };
        hooks->osApplicationEvent = [](int t, void* p) {
            rec_os_event(t, p);
        };
        hooks->callInt = [](void* env, void* obj, void* mid,
                            const CallArgsMirror& a) {
            int r = nextInt();
            recOut("CallIntMethod(env=" + ptrTag(env) +
                   ",obj=" + ptrTag(obj) + ",mid=" + ptrTag(mid) +
                   ",a0=" + argTag(mid, a.i[0]) + ")=" + num(r));
            tryMutate({755});
            return r;
        };
        hooks->callFloat = [](void* env, void* obj, void* mid,
                              const CallArgsMirror& a) {
            (void)a;
            recOut("CallFloatMethod(env=" + ptrTag(env) +
                   ",obj=" + ptrTag(obj) + ",mid=" + ptrTag(mid) +
                   ")");
            tryMutate({758});
            return 0.0f;
        };
        return true;
    }
    void setEvents(int side,
                   const std::vector<std::vector<int>>& evs) {
        unsigned char* q = (unsigned char*)queue.p[side];
        std::memset(q, 0, 0x18A8);
        at<int>(q, 0) = (int)evs.size();
        at<int>(q, 4) = 0;
        at<int>(q, 0xa0) = (int)evs.size();
        for (size_t i = 0; i < evs.size(); ++i) {
            unsigned char* e = q + 0xa8 + i * 0x18;
            for (size_t j = 0; j < evs[i].size() && j < 6; ++j)
                at<int>(e, j * 4) = evs[i][j];
        }
    }
    void insertEvent(int side, int type) {
        unsigned char* q = (unsigned char*)queue.p[side];
        int idx = atc<int>(q, 0);
        unsigned char* e = q + 0xa8 + (idx & 0xff) * 0x18;
        std::memset(e, 0, 0x18);
        at<int>(e, 0) = type;
        at<int>(q, 0) = idx + 1;
        at<int>(q, 0xa0) = atc<int>(q, 0xa0) + 1;
    }
    // Seed bersama AppMain/ThreadFunc; kind sama di kedua case.
    char** seed(int kind, int side, Fab& fab) {
        void* env = makeJniEnv(fab);
        void* thiz = fab.zeroObj(16);
        void* mMake = fab.zeroObj(16);
        void* mUnmake = fab.zeroObj(16);
        void* mInitEgl = fab.zeroObj(16);
        void* mFinish = fab.zeroObj(16);
        void* mGetDev = fab.zeroObj(16);
        void* mWifi = fab.zeroObj(16);
        void* mNetwork = fab.zeroObj(16);
        void* mGetBuild = fab.zeroObj(16);
        void* mGpType = fab.zeroObj(16);
        void* mGpButtons = fab.zeroObj(16);
        void* mGpAxis = fab.zeroObj(16);
        void* eglObj = fab.zeroObj(0x30);
        void* itemsObj = fab.zeroObj(0x40);
        char* arg0 = fab.str("prog");
        char* arg1 = fab.str("arg");
        char** argv = fab.obj<char*>(2);
        argv[0] = arg0; argv[1] = arg1;
        g_pre.specific = env;
        g_pre.argMids = {mInitEgl, mGetBuild, mGpType,
                         mGpButtons, mGpAxis};
        g_pre.fopenRet = fab.zeroObj(16);
        g_pre.files = {
            {"/sys/devices/system/cpu/present", "0-3\n"},
            {"/sys/devices/system/cpu/cpu0/cpufreq/cpuinfo_max_freq",
             "2000000\n"},
            {"/proc/cpuinfo",
             "Features : neon vfpv4\nCPU architecture: 8\n"
             "CPU part : 0xc0f\n"},
            {"/proc/meminfo", "MemTotal: 2048000 kB\n"},
            {"/sys/devices/platform/tegra-nvmap/misc/nvmap/"
             "heap-generic-0/total_size", "268435456\n"},
            {"/sys/devices/platform/tegra-nvmap/misc/nvmap/"
             "heap-generic-0/free_size", "134217728\n"},
        };
        g_pre.gzLines = {"CONFIG_ARCH_TEGRA=y\n", "CONFIG_TEGRA_A=y\n"};
        g_pre.build[0] = "Amazon";
        g_pre.build[1] = "x";
        g_pre.build[2] = "SD123";
        // global dasar
        fillPattern((unsigned char*)lastAxis.p[side], 0x60, 9);
        baseTime.v<double>(side) = -1.0;
        initted.v<unsigned char>(side) = 0;
        storageKey.v<unsigned>(side) = 0x55;
        fileMutex.v<void*>(side) = nullptr;
        billingMutex.v<void*>(side) = nullptr;
        gameServiceMutex.v<void*>(side) = nullptr;
        eglCtx.v<void*>(side) = eglObj;
        doInit.v<unsigned char>(side) = 0;
        isInit.v<unsigned char>(side) = 1;
        paused.v<int>(side) = 0;
        wasPaused.v<int>(side) = 0;
        multiplayer.v<int>(side) = 0;
        lowMem.v<unsigned char>(side) = 0xEE;
        appInitialized.v<unsigned char>(side) = 0;
        appStarted.v<unsigned char>(side) = 0;
        at<int>(winSize.p[side], 0) = 1024;
        at<int>(winSize.p[side], 4) = 600;
        items.v<void*>(side) = itemsObj;
        numItems.v<int>(side) = 3;
        iter.v<int>(side) = 0;
        lastCurrent.v<double>(side) = 0.0;
        lastPrint.v<double>(side) = 0.0;
        conflict.v<void*>(side) = fab.zeroObj(8);
        thizZL.v<void*>(side) = thiz;
        thizC.v<void*>(side) = thiz;
        thizL41.v<void*>(side) = thiz;
        makeZL.v<void*>(side) = mMake; makeC.v<void*>(side) = mMake;
        unmakeZL.v<void*>(side) = mUnmake;
        unmakeC.v<void*>(side) = mUnmake;
        initEglZL.v<void*>(side) = mInitEgl;
        initEglC.v<void*>(side) = mInitEgl;
        finish.v<void*>(side) = mFinish;
        alreadyFinishing.v<unsigned char>(side) = 0;
        getDevType.v<void*>(side) = mGetDev;
        wifi.v<void*>(side) = mWifi;
        network.v<void*>(side) = mNetwork;
        getBuild.v<void*>(side) = mGetBuild;
        chip.v<int>(side) = -1; form.v<int>(side) = -1;
        defined.v<int>(side) = -1;
        std::memset(buildinfo.p[side], 0, 768);
        std::memset(accel.p[side], 0, 12);
        at<int>(gpType.p[side], 0) = -1;
        for (int i = 1; i < 4; ++i) at<int>(gpType.p[side], i * 4) = 0;
        std::memset(gpMask.p[side], 0, 16);
        std::memset(nvToKk.p[side], 0x5A, 0x3FC);
        std::memset(kkDown.p[side], 0x5A, 100);
        std::memset(kkChar.p[side], 0x5A, 100);
        std::memset(kkShift.p[side], 0x5A, 100);
        appControlled.v<unsigned char>(side) = 1;
        appUses.v<unsigned char>(side) = 0;
        firstAsync.v<void*>(side) = nullptr;
        achievements.v<void*>(side) = nullptr;
        achievementCount.v<int>(side) = 7;
        procAction.zero(side); procX.zero(side); procY.zero(side);
        gpTypeM.v<void*>(side) = mGpType;
        gpButtonsM.v<void*>(side) = mGpButtons;
        gpAxisM.v<void*>(side) = mGpAxis;
        setEvents(side, {});
        auto fb = [](float v) {
            int i; std::memcpy(&i, &v, 4); return i;
        };
        if (kind == 0) { // OS_ApplicationInitialize gagal
            g_pre.appInitRet = 0;
            g_pre.boolSeq = {1};
            g_pre.intSeq = {1, 0};
            g_pre.timeSeq = {{1000, 500000}};
        } else if (kind == 1) { // startup gagal, wifi state=2
            g_pre.startupRet = 0;
            g_pre.boolSeq = {1, 1, 1};
            g_pre.intSeq = {1, 2};
            g_pre.timeSeq = {{1000, 500000}};
        } else if (kind == 2) { // loop penuh, QUIT, network state=1
            setEvents(side, {{7}});
            g_pre.boolSeq = {1, 0, 1, 1};
            g_pre.intSeq = {1, 16002, -1};
            g_pre.timeSeq = {{1000, 500000}, {1002, 0}, {1003, 250000}};
            g_pre.tickSeq = {0};
        } else if (kind == 3) { // 2 iterasi, mutasi tick sisip QUIT
            g_pre.boolSeq = {1, 1, 1};
            g_pre.intSeq = {1, 0, -1, -1};
            g_pre.timeSeq = {{1000, 0}, {1001, 0}, {1002, 0},
                             {1003, 0}};
            g_pre.tickSeq = {0, 0};
            g_pre.mutateMode = 752;
            g_mutateHook = [this, side](int) {
                insertEvent(side, 7);
                out("mutasi sisip QUIT");
            };
        } else if (kind == 4) { // RESUME/ACCEL/WINDOW di pre-loop
            isInit.v<unsigned char>(side) = 0;
            paused.v<int>(side) = 1;
            setEvents(side, {{9},
                             {5, fb(1.5f), fb(-2.5f), fb(9.75f)},
                             {6, 1920, 1080}});
            g_pre.boolSeq = {1, 1, 1, 1};
            g_pre.intSeq = {1, 0, -1};
            g_pre.timeSeq = {{1000, 0}, {1001, 0}, {1002, 0}};
            g_pre.tickSeq = {1};
        } else if (kind == 5) { // loop paused + usleep
            g_pre.boolSeq = {1, 1, 1};
            g_pre.intSeq = {1, 0, -1};
            g_pre.timeSeq = {{1000, 0}, {1001, 0}, {1002, 0}};
            g_pre.tickSeq = {0};
            g_pre.mutateMode = 750; // startup: paused=1
            g_mutateHook = [this, side](int) {
                paused.v<int>(side) = 1;
                out("mutasi paused=1");
            };
            g_pre.mutateMode2 = 709; // usleep: sisip RESUME+QUIT
            g_mutateHook2 = [this, side](int) {
                insertEvent(side, 9);
                insertEvent(side, 7);
                out("mutasi sisip RESUME+QUIT");
            };
        } else if (kind == 6) { // DoInitGraphics, EGL ctx dibuat
            doInit.v<unsigned char>(side) = 1;
            isInit.v<unsigned char>(side) = 0;
            eglCtx.v<void*>(side) = nullptr;
            setEvents(side, {{7}});
            g_pre.boolSeq = {1, 1, 1, 1};
            g_pre.intSeq = {1, 0, -1};
            g_pre.timeSeq = {{1000, 0}, {1001, 0}, {1002, 0}};
            g_pre.tickSeq = {0};
        } else if (kind == 7) { // OSQuit pre-loop, loop dilewati
            isInit.v<unsigned char>(side) = 0;
            setEvents(side, {{7}});
            g_pre.boolSeq = {1, 1, 1};
            g_pre.intSeq = {1, 0};
            g_pre.timeSeq = {{1000, 0}, {1001, 0}};
        } else { // kind 8: env null di MakeCurrent
            setEvents(side, {{7}});
            g_pre.specificSeq = {nullptr};
            g_pre.boolSeq = {1, 1};
            g_pre.intSeq = {1, 0, -1};
            g_pre.timeSeq = {{1000, 0}, {1001, 0}, {1002, 0}};
            g_pre.tickSeq = {0};
        }
        return argv;
    }
    std::string snapshot(int side) {
        unsigned char* q = (unsigned char*)queue.p[side];
        float acc[3];
        std::memcpy(acc, accel.p[side], 12);
        return "iter=" + num(iter.v<int>(side)) +
               " base=" + dbits(baseTime.v<double>(side)) +
               " initted=" + num(initted.v<unsigned char>(side)) +
               " key=" + num(storageKey.v<unsigned>(side)) +
               " fileM=" + ptrTag(fileMutex.v<void*>(side)) +
               " billingM=" + ptrTag(billingMutex.v<void*>(side)) +
               " gameM=" + ptrTag(gameServiceMutex.v<void*>(side)) +
               " egl=" + ptrTag(eglCtx.v<void*>(side)) +
               " lowMem=" + num(lowMem.v<unsigned char>(side)) +
               " appInitd=" + num(appInitialized.v<unsigned char>(side)) +
               " appStarted=" + num(appStarted.v<unsigned char>(side)) +
               " paused=" + num(paused.v<int>(side)) +
               " was=" + num(wasPaused.v<int>(side)) +
               " isInit=" + num(isInit.v<unsigned char>(side)) +
               " win=" + num(atc<int>(winSize.p[side], 0)) + "x" +
               num(atc<int>(winSize.p[side], 4)) +
               " accel=" + fbits(acc[0]) + "," + fbits(acc[1]) +
               "," + fbits(acc[2]) +
               " chip=" + num(chip.v<int>(side)) +
               " form=" + num(form.v<int>(side)) +
               " defined=" + num(defined.v<int>(side)) +
               " build=" + strTag((char*)buildinfo.p[side]) + "," +
               strTag((char*)buildinfo.p[side] + 256) + "," +
               strTag((char*)buildinfo.p[side] + 512) +
               " items=" + ptrTag(items.v<void*>(side)) +
               " numItems=" + num(numItems.v<int>(side)) +
               " qhead=" + num(atc<int>(q, 4)) +
               " qnext=" + num(atc<int>(q, 0)) +
               " qcount=" + num(atc<int>(q, 0xa0)) +
               " qblock=" + num(q[0x94]) +
               " finishing=" +
               num(alreadyFinishing.v<unsigned char>(side)) +
               " conflict=" + ptrTag(conflict.v<void*>(side)) +
               " lastCur=" + dbits(lastCurrent.v<double>(side)) +
               " lastPrint=" + dbits(lastPrint.v<double>(side)) +
               " axisHash=" +
               hashBytes((unsigned char*)lastAxis.p[side], 0x60) +
               " kbHash=" +
               hashBytes((unsigned char*)nvToKk.p[side], 0x3FC) +
               "/" + hashBytes((unsigned char*)kkChar.p[side], 100) +
               " appCtrl=" + num(appControlled.v<unsigned char>(side)) +
               " appUses=" + num(appUses.v<unsigned char>(side)) +
               " achCount=" + num(achievementCount.v<int>(side));
    }
};
void case_batch7_appmain(dt::Ctx& c) {
    void *oFn, *rFn;
    bool ok = claimFn(c, "_Z14NVEventAppMainiPPc", 0x31EF78, oFn,
                      rFn);
    if (!ok) return;
    using Fn = int (*)(int, char**);
    Fn fn[2] = {(Fn)oFn, (Fn)rFn};
    AppSetup setup;
    if (!setup.init(c, oFn, rFn)) return;
    auto scr = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side}; g_fab = &fab;
            char** argv = setup.seed(kind, side, fab);
            int r = callClaim([&] { return fn[side](2, argv); });
            out("appmain kind=" + num(kind) + " ret=" + num(r) +
                " " + setup.snapshot(side));
        };
    };
    const char* wantApp[9] = {"OS_ApplicationInitialize",
                              "state=2",
                              "OS_ApplicationTick",
                              "mutasi sisip QUIT",
                              "OS_ApplicationEvent(type=4",
                              "usleep(25000)",
                              "pthread_mutex_init",
                              "appmain kind=7",
                              "Error: No valid JNI env in MakeCurrent"};
    for (int k = 0; k < 9; ++k)
        script(c, {"appmain kind=" + num(k), wantApp[k],
                   "OS_ApplicationPreinit"},
               k == 0 ? std::vector<std::string>{"OS_ApplicationStartup",
                                                 "OS_ApplicationTick"}
               : k == 1 ? std::vector<std::string>{"OS_ApplicationTick"}
               : k == 7 ? std::vector<std::string>{"OS_ApplicationTick"}
                        : std::vector<std::string>{},
               "NVEventAppMain " + num(k), scr(k));
}
void case_batch7_threadfunc(dt::Ctx& c) {
    void *oFn, *rFn;
    bool ok = claimFn(c, "_ZL25NVEventMainLoopThreadFuncPv", 0x334FEC,
                      oFn, rFn);
    if (!ok) return;
    using Fn = void* (*)(void*);
    Fn fn[2] = {(Fn)oFn, (Fn)rFn};
    AppSetup setup;
    if (!setup.init(c, oFn, rFn)) return;
    auto scr = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side}; g_fab = &fab;
            setup.seed(kind, side, fab);
            unsigned char* q = (unsigned char*)setup.queue.p[side];
            q[0x94] = 1; // m_javaSync.m_block
            void* r = callClaim([&] { return fn[side](nullptr); });
            out("threadfunc kind=" + num(kind) + " ret=" + ptrTag(r) +
                " " + setup.snapshot(side));
        };
    };
    // kind 0 = AppMain exit cepat, kind 2 = loop penuh QUIT
    for (int k : {0, 2})
        script(c, {"threadfunc kind=" + num(k),
                   "pthread_cond_broadcast(fn:s_eventQueue+100)",
                   "CallVoidMethod", "finishing=1", "qblock=0"},
               {}, "NVEventMainLoopThreadFunc " + num(k), scr(k));
}
} // namespace batch7sisa

DT_TEST(batch7, case_batch7_collision,
        "_ZL24ClumpCollisionStreamReadP8RwStreamiPvii",
        "_ZN14CTempColModels8ShutdownEv") {
    batch7sisa::case_batch7_collision(c);
}
DT_TEST(batch7, case_batch7_rx,
        "_Z46RxRenderStateVectorGetDefaultRenderStateVectorv") {
    batch7sisa::case_batch7_rx(c);
}
DT_TEST(batch7, case_batch7_loadfile, "_Z9load_filePKc") {
    batch7sisa::case_batch7_loadfile(c);
}
DT_TEST(batch7, case_batch7_appmain, "_Z14NVEventAppMainiPPc") {
    batch7sisa::case_batch7_appmain(c);
}
DT_TEST(batch7, case_batch7_threadfunc,
        "_ZL25NVEventMainLoopThreadFuncPv") {
    batch7sisa::case_batch7_threadfunc(c);
}
