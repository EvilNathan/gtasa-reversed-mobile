// Batch3 Game/Other + Platform/Input — sudut callee direct-bl
// jalan asli + sink seberang direkam (pengungkapan penuh).
//
// Basis audit: HEAD 33c6557 (verified 12.636/18.265, ADB
// offline). Pool reversed belum terklaim regex DT_TEST di
// slice ini saat audit: Game/Other 55 baris, Platform/Input
// 12 baris (total 67; angka slice tugas +-72/+-14 tidak cocok
// dengan ledger+regex di HEAD ini, dicatat apa adanya).
// File ini mengklaim 17 simbol: 6 CCarCtrl besar
// (GenerateRandomCars, GenerateOneRandomCar, UpdateCarOnRails,
// SteerAICarWithPhysics, SteerAICarWithPhysics_OnlyMission,
// SteerPlayerWhilstCruising), GetAIPlaneToFlyInDirection,
// 5 CdStream (GetGTA3ImgSize, CdStreamShutdown, CdStreamRead,
// CdStreamRemoveImages, CdStreamOpen), DoGameState,
// DoGameRestart, SetIfInteriorIplIsRequired, GetModelFromName,
// CShopping::FindSectionInSection. Semua status reversed,
// tepat 1 baris ledger, literal di DT_TEST. Verified TIDAK
// naik dari file ini; hanya A/B perangkat yang menaikkannya.
//
// Sudut baru (alasan klaim yang dulu ditolak batch1/2):
// callee direct-bl/b yang sudah verified/terklaim batch1/2
// jalan ASLI di kedua sisi (orig di libGTASA.so, rev_ di
// libdtrev.so) — GenerateRandomCars->GenerateOneRandomCar
// (klaim file ini)+GenerateEmergencyServicesCar (batch2);
// GenerateOneRandomCar->ChooseModel (verified),
// ChoosePoliceCarModel (terklaim), GenerateCarCreationCoors2/
// PickNextNodeRandomly/CreatePoliceChase/CreateConvoy/
// SetUpDriverAndPassengersForVehicle (batch2),
// GetNewVehicleDependingOnCarModel (batch1);
// UpdateCarOnRails->SlowCarOnRailsDownForTrafficAndLights
// (terklaim), PickNextNodeAccordingStrategy/DragCarToPoint
// (batch2); SteerAICarWithPhysics->SwitchBetweenPhysicsAndGhost
// (batch1), JoinCarWithRoadAccordingToMission (terklaim),
// SteerAICarWithPhysics_OnlyMission (klaim file ini);
// OnlyMission->FollowPath/HeadingForTarget/FollowPath_Racing/
// FollowPreRecordedPath/TowardsPointInEscort/GetAIHeliToAttack
// Player/GetAIPlaneToDoDogFight/FlyAIPlaneInCertainDirection
// (batch2) + heli/boat/park/block-stop callee terklaim wave17;
// SteerPlayerWhilstCruising->PickNextNodeAccordingStrategy/
// FindAngleToWeaveThroughTraffic/FindMaximumSpeedForThisCarIn
// Traffic/HeadingForTarget (batch2);
// GetAIPlaneToFlyInDirection thunk b->FlyAIPlaneInCertain
// Direction (batch2, kini terklaim — alasan penolakan batch2
// gugur); FindSectionInSection->FindSection x2 (batch1).
// Semua sink PLT/GOT seberang batas (closure transitif lewat
// callee direct-bl: 193 label PLT, 74 sink baru di file ini)
// direkam identik di kedua sisi; isi sink TIDAK diklaim.
// Kebenaran callee tidak diasumsikan: perbandingan end-to-end
// log sink + state; argumen salah dari caller atau isi callee
// rev yang menyimpang membuat log/state beda selama skrip
// sensitif (mutasi + reentransi + variasi input di tiap grup).
// CdStream/DoGame/SetIfInterior/GetModelFromName: badan daun
// PLT (TERAMATI disasm ab39a4ce, tanpa direct-bl ke badan tak
// terintersepsi selain yang disebut), global di-seed in-place
// per sisi, sink OS/game-state direkam; isi seberang sink
// (OS file/semaphore/thread, MobileMenu, CGame init/shutdown,
// audio, loading screen) tidak diklaim.
//
// Tetap TIDAK diklaim (ditolak per simbol tetap ditolak):
// __on_dlclose, atexit, 27 fragmen e843419@ (bukan fungsi),
// D0 brk/delete-only (CWidgetList, CBugstarInterface,
// CNetworkPC, CHID, CHIDJoystick, CHIDKeyboard), Rs thunk
// 4 byte skeleton (RsTimer, RsWindowSetText,
// RsCameraShowRaster, RsCameraBeginUpdate, RsPathnameDestroy,
// RsPathnameCreate), gdtor bare-ret gamelogic 0x2332A0 dan
// 8 gdtor tanpa body rev beralamat eksplisit (TempColModels
// 0x232E84, garages 0x2333EC, 0x236ED8, 0x23755C, 0x237F7C,
// 0x238EB4, glass 0x239240, watercannon 0x239BCC).
// Gate/skeleton/seberang sink tidak diklaim.
//
// Recorder: trampoline naked per sink menyimpan x0-x8/d0-d7,
// log argumen sesuai spec (int/float sequence terpisah, HFA
// CVector 3 s-reg, sret x8), preset return per label, efek
// tulis-tembus dinyatakan (OS_FileOpen handle fabrikasi,
// CalcCurvePoint titik tengah+tangen selisih, GetWaterLevel
// level+vec preset, ChooseVehicleColour 4 byte tetap,
// GetZoneInfo ptr preset, FindPlayerSpeed vec preset,
// LoadLine antrean baris, strtok/strncmp/strcasecmp semantik
// libc asli, ctor kendaraan seed field, malloc arena, guard,
// dll dari infrastruktur batch2). Setup gagal eksplisit bila
// fn/global/GOT tidak sesuai (orig fn = base+alamat ledger,
// slot GOT data orig menunjuk storage orig, slot sink orig
// menunjuk alamat ledger sink). Global disimpan/dipulihkan
// utuh sesudah case. Mutasi: hook mengubah state sesudah log
// sink ke-n sebelum return ke claim. Reentransi: hook
// memanggil claim bersarang sekali. Daun murni
// SetIfInteriorIplIsRequired: mutasi antar panggilan +
// panggilan bersarang eksplisit di invoke (tanpa sink untuk
// hook, diungkap). Return leftover-register
// CdStreamShutdown/CdStreamRemoveImages TIDAK dibandingkan
// (source: BELUM TERBUKTI sebagai kontrak); sink+state tetap
// dibandingkan persis.
//
// BELUM TERBUKTI: belum dibangun APK, belum jalan perangkat
// (ADB offline), verified tetap 12.636. Body rev
// GenerateOneRandomCar/OnlyMission/SteerPlayerWhilstCruising/
// SteerAICarWithPhysics INFERENSI/disederhanakan terhadap
// badan orig 7656/4200/2912/2160 byte — skrip sensitif bisa
// gagal A/B; itu temuan, bukan klaim lulus. Cabang tak
// terjangkau skrip dan isi sink tidak diklaim. Integrator:
// regen cases/ledger lalu run batch batch3_gameplatform.
#include "../framework.h"

#include <csetjmp>
#include <csignal>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>
#include <elf.h>
#include <algorithm>
#include <initializer_list>
#include <string>
#include <utility>
#include <sys/mman.h>
#include <unistd.h>
#include <vector>

namespace {

using u8 = uint8_t;
using u16 = uint16_t;
using u32 = uint32_t;
using u64 = uint64_t;
using i8 = int8_t;
using i16 = int16_t;
using i32 = int32_t;

template <typename T> T& at(void* p, size_t off) {
    return *reinterpret_cast<T*>(static_cast<char*>(p) + off);
}
template <typename T> T atc(const void* p, size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(p) + off);
}

uintptr_t dsoBase(const void* fn) {
    Dl_info info{};
    if (!dladdr(fn, &info) || !info.dli_fbase) return 0;
    return reinterpret_cast<uintptr_t>(info.dli_fbase);
}

// Slot GOT (JMPREL+RELA) untuk simbol bernama `name` di DSO
// ber-base `base`. Pola sama test_batch_platform.cpp.
std::vector<void**> findGotSlots(uintptr_t base,
                                 const char* name) {
    std::vector<void**> out;
    if (!base) return out;
    const auto* ehdr = reinterpret_cast<const Elf64_Ehdr*>(base);
    const auto* phdr = reinterpret_cast<const Elf64_Phdr*>(
        base + ehdr->e_phoff);
    const Elf64_Dyn* dyn = nullptr;
    for (int i = 0; i < ehdr->e_phnum; ++i)
        if (phdr[i].p_type == PT_DYNAMIC)
            dyn = reinterpret_cast<const Elf64_Dyn*>(
                base + phdr[i].p_vaddr);
    if (!dyn) return out;
    uintptr_t jmprel = 0, rela = 0, symtab = 0, strtab = 0;
    size_t pltrelsz = 0, relasz = 0;
    for (const Elf64_Dyn* d = dyn; d->d_tag != DT_NULL; ++d) {
        switch (d->d_tag) {
        case DT_JMPREL: jmprel = base + d->d_un.d_ptr; break;
        case DT_PLTRELSZ: pltrelsz = d->d_un.d_val; break;
        case DT_RELA: rela = base + d->d_un.d_ptr; break;
        case DT_RELASZ: relasz = d->d_un.d_val; break;
        case DT_SYMTAB: symtab = base + d->d_un.d_ptr; break;
        case DT_STRTAB: strtab = base + d->d_un.d_ptr; break;
        default: break;
        }
    }
    if (!symtab || !strtab) return out;
    auto scan = [&](uintptr_t tab, size_t sz) {
        if (!tab) return;
        size_t n = sz / sizeof(Elf64_Rela);
        for (size_t i = 0; i < n; ++i) {
            const auto* r =
                reinterpret_cast<const Elf64_Rela*>(tab) + i;
            // Hanya slot GOT asli; ABS64 .data.rel.ro (mis.
            // RsGlobal+addend) bukan slot GOT. Pola
            // test_batch4_world.cpp:1507.
            unsigned type = ELF64_R_TYPE(r->r_info);
            if (type != R_AARCH64_JUMP_SLOT &&
                type != R_AARCH64_GLOB_DAT)
                continue;
            uint32_t sym = ELF64_R_SYM(r->r_info);
            const auto* s =
                reinterpret_cast<const Elf64_Sym*>(symtab) + sym;
            const char* sn = reinterpret_cast<const char*>(
                strtab + s->st_name);
            if (std::strcmp(sn, name) == 0)
                out.push_back(reinterpret_cast<void**>(
                    base + r->r_offset));
        }
    };
    scan(jmprel, pltrelsz);
    scan(rela, relasz);
    return out;
}

bool patchSlot(void** slot, void* value) {
    long ps = sysconf(_SC_PAGESIZE);
    uintptr_t page = reinterpret_cast<uintptr_t>(slot) &
                     ~static_cast<uintptr_t>(ps - 1);
    if (mprotect(reinterpret_cast<void*>(page), ps,
                 PROT_READ | PROT_WRITE) != 0)
        return false;
    *slot = value;
    __builtin___clear_cache(reinterpret_cast<char*>(slot),
                            reinterpret_cast<char*>(slot) + 8);
    return true;
}

struct SinkDef {
    const char* mangled;  // "" = pseudo-sink
    u32 origAddr;
    const char* label;
    const char* spec;
    char ret;  // 0 void, i int, p ptr, f float, v vec sret
};

struct GlobDef {
    const char* key;
    const char* revName;
    u32 origAddr;
    u32 size;
    bool got;  // slot GOT harus menunjuk storage sisi itu
    // rev tidak punya simbol ini (guard static trivial yang
    // teroptimasi / komponen mati SRA): sisi rev nullptr,
    // hanya orig di-seed/save-restore. Asimetri dinyatakan,
    // bukan ditutupi (batch35 lapis-2).
    bool revOptional = false;
    // RO kedua DSO (.rodata/vtable RELRO): tidak
    // di-seed/dimutasi, save/restore memcpy ke halaman
    // RO = SIGSEGV (cluster B crash-lapis2; batch36:
    // ms_fMinAvoidSpeed + _ZTV25CEventAcquaintancePedHate
    // lolos audit dynsym, belum pernah terjangkau karena
    // setup berhenti di resolusi global).
    bool keep = false;
};

struct Preset {
    long long i = 0;
    float f = 0.0f;
    int fab = -1;  // indeks fab per sisi; -1 = i sebagai ptr
};

struct Regs {
    u64 x[9];
    double d[8];
};

struct Script;
struct Case;

struct Hook {
    const char* label = nullptr;
    int occurrence = 1;
    void (*fn)(Case&, Script&) = nullptr;
};

struct Script {
    const char* name = "";
    std::vector<std::pair<const char*, std::vector<Preset>>>
        presets;
    std::vector<const char*> lines;  // antrean LoadLine/fgets
    Hook mutate;
    Hook reenter;
    std::vector<const char*> want;
    std::vector<const char*> absent;
    bool forbidAsing = true;
};

constexpr int kMaxFab = 96;
constexpr size_t kFabSize = 0x10000;
constexpr size_t kArenaSize = 0x400000;

struct Case {
    dt::Ctx& ctx;
    // claim fn per sisi
    void* fn[2] = {nullptr, nullptr};
    uintptr_t base[2] = {0, 0};
    // global storage per sisi: key -> ptr
    std::vector<std::pair<const GlobDef*, void*>> globs[2];
    std::vector<std::pair<void**, void*>> patched;
    // fab per sisi
    char* fab[2] = {nullptr, nullptr};
    char* arena[2] = {nullptr, nullptr};
    size_t arenaUsed[2] = {0, 0};
    std::vector<std::pair<void*, std::string>> tags[2];
    // run state
    int side = 0;
    int depth = 0;
    bool inClaim = false;
    std::vector<std::string>* log = nullptr;
    const Script* script = nullptr;
    std::vector<std::pair<std::string, size_t>> presetPos;
    size_t linePos = 0;
    std::vector<std::pair<std::string, int>> sinkCount;
    char* strtokSave = nullptr;
    int mallocSeq = 0;
    sigjmp_buf* jump = nullptr;
    int jumpAtWait = -1;
    int waitCount = 0;
    // seed callback per grup
    void (*seed)(Case&, Script&) = nullptr;
    void (*invoke)(Case&, Script&) = nullptr;
    void (*snapshot)(Case&, Script&) = nullptr;

    explicit Case(dt::Ctx& c) : ctx(c) {}

    void* glob(const char* key) {
        for (auto& kv : globs[side])
            if (std::strcmp(kv.first->key, key) == 0)
                return kv.second;
        ctx.check(false, "global tidak terdaftar");
        return nullptr;
    }
    void* fabAt(int idx) {
        return fab[side] + static_cast<size_t>(idx) * kFabSize;
    }
    void tag(void* p, const std::string& name) {
        tags[side].push_back({p, name});
    }
    std::string tagOf(const void* p) {
        if (!p) return "null";
        uintptr_t v = reinterpret_cast<uintptr_t>(p);
        // fn claim / callee dikenal
        for (int s = 0; s < 2; ++s)
            if (p == fn[s]) return "claimfn";
        const char* best = nullptr;
        long bestOff = 0;
        for (auto& kv : tags[side]) {
            long off = static_cast<long>(v) -
                       static_cast<long>(
                           reinterpret_cast<uintptr_t>(kv.first));
            if (off >= 0 && off < 0x200000 &&
                (!best || off < bestOff)) {
                best = kv.second.c_str();
                bestOff = off;
            }
        }
        if (best) {
            char buf[96];
            std::snprintf(buf, sizeof buf, "%s+%ld", best,
                          bestOff);
            return buf;
        }
        // storage global sisi ini
        for (auto& kv : globs[side]) {
            long off = static_cast<long>(v) -
                       static_cast<long>(reinterpret_cast<
                                         uintptr_t>(kv.second));
            if (off >= 0 && off < static_cast<long>(kv.first->size)) {
                char buf[96];
                std::snprintf(buf, sizeof buf, "G:%s+%ld",
                              kv.first->key, off);
                return buf;
            }
        }
        // arena malloc
        uintptr_t a = reinterpret_cast<uintptr_t>(arena[side]);
        if (v >= a && v < a + kArenaSize) {
            char buf[64];
            std::snprintf(buf, sizeof buf, "arena+%ld",
                          static_cast<long>(v - a));
            return buf;
        }
        return "asing";
    }
    void logLine(const std::string& s) {
        if (!log) return;
        std::string pre;
        for (int i = 0; i < depth; ++i) pre += "  ";
        log->push_back(pre + s);
    }
    Preset nextPreset(const char* label) {
        for (auto& kv : presetPos)
            if (kv.first == label) {
                for (auto& pr : script->presets)
                    if (std::strcmp(pr.first, label) == 0) {
                        if (kv.second < pr.second.size())
                            return pr.second[kv.second++];
                        ++kv.second;
                        return pr.second.empty()
                                   ? Preset{}
                                   : pr.second.back();
                    }
                return Preset{};
            }
        presetPos.push_back({label, 0});
        return nextPreset(label);
    }
    int bumpSink(const char* label) {
        for (auto& kv : sinkCount)
            if (kv.first == label) return ++kv.second;
        sinkCount.push_back({label, 1});
        return 1;
    }
    void* arenaAlloc(size_t n) {
        n = (n + 15) & ~size_t(15);
        if (arenaUsed[side] + n > kArenaSize) return nullptr;
        void* p = arena[side] + arenaUsed[side];
        arenaUsed[side] += n;
        std::memset(p, 0, n);
        return p;
    }
};

Case* g_case = nullptr;

std::string fmtF(float v) {
    char buf[64];
    u32 bits;
    std::memcpy(&bits, &v, 4);
    std::snprintf(buf, sizeof buf, "%g[%08x]",
                  static_cast<double>(v), bits);
    return buf;
}
std::string fmtVec(const float* v) {
    return "(" + fmtF(v[0]) + "," + fmtF(v[1]) + "," +
           fmtF(v[2]) + ")";
}

}  // namespace

namespace {

// Sink PLT seberang batas (closure klaim). Isi tidak diklaim.
const SinkDef kSinks[] = {
    {"_Z11OS_FileReadPvS_i", 0x31C190, "OS_FileRead", "ppi", 'i'},
    {"_Z11psTerminatev", 0x70AB20, "psTerminate", "", '0'},
    {"_Z12CrossProductRK7CVectorS1_", 0x538EC4, "CrossProduct", "ww", 'v'},
    {"_Z12RwEngineInitPK17RwMemoryFunctionsjj", 0x26F19C, "RwEngineInit", "puu", 'i'},
    {"_Z12RwEngineOpenP18RwEngineOpenParams", 0x26EF70, "RwEngineOpen", "p", 'i'},
    {"_Z12RwEngineStopv", 0x26ED28, "RwEngineStop", "", '0'},
    {"_Z12RwEngineTermv", 0x26F150, "RwEngineTerm", "", '0'},
    {"_Z12RwStreamReadP8RwStreamPvj", 0x28091C, "RwStreamRead", "ppu", 'i'},
    {"_Z12psInitializev", 0x70A944, "psInitialize", "", 'i'},
    {"_Z13FindPlayerPedi", 0x4EFAE0, "FindPlayerPed", "i", 'p'},
    {"_Z13RwEngineClosev", 0x26EEB0, "RwEngineClose", "", '0'},
    {"_Z13RwEngineStartv", 0x26EDC8, "RwEngineStart", "", 'i'},
    {"_Z13RwFrameGetLTMP7RwFrame", 0x26FE10, "RwFrameGetLTM", "p", 'p'},
    {"_Z13RwFrameRotateP7RwFramePK5RwV3df15RwOpCombineType", 0x270204, "RwFrameRotate", "pwfi", 'p'},
    {"_Z14OS_MutexCreatePKc", 0x31B4C0, "OS_MutexCreate", "s", 'p'},
    {"_Z14OS_MutexObtainPv", 0x31B5A0, "OS_MutexObtain", "p", '0'},
    {"_Z14RwV3dNormalizeP5RwV3dPKS_", 0x281F68, "RwV3dNormalize", "ww", 'p'},
    {"_Z14psErrorMessagePKc", 0x70A804, "psErrorMessage", "s", '0'},
    {"_Z14psSelectDevicev", 0x70AB90, "psSelectDevice", "", 'i'},
    {"_Z15AppEventHandler7RsEventPv", 0x4D9438, "AppEventHandler", "ip", 'i'},
    {"_Z15FindPlayerCoorsi", 0x4EFEA8, "FindPlayerCoors", "i", 'v'},
    {"_Z15OS_MutexReleasePv", 0x31B5B4, "OS_MutexRelease", "p", '0'},
    {"_Z15OS_ThreadLaunchPFjPvES_jPKci16OSThreadPriority", 0x321B78, "OS_ThreadLaunch", "upusii", 'p'},
    {"_Z16FindPlayerEntityi", 0x4F0414, "FindPlayerEntity", "i", 'p'},
    {"_Z16FindPlayerWantedi", 0x4F0454, "FindPlayerWanted", "i", 'p'},
    {"_Z16OS_SemaphorePostPv", 0x321EFC, "OS_SemaphorePost", "p", '0'},
    {"_Z16OS_SemaphoreWaitPv", 0x321F00, "OS_SemaphoreWait", "p", '0'},
    {"_Z16RwFrameTranslateP7RwFramePK5RwV3d15RwOpCombineType", 0x270060, "RwFrameTranslate", "pwi", 'p'},
    {"_Z16StartTexdbThreadv", 0x285128, "StartTexdbThread", "", '0'},
    {"_Z16psPathnameCreatePKc", 0x70A868, "psPathnameCreate", "s", 'p'},
    {"_Z17FindPlayerVehicleib", 0x4EFDEC, "FindPlayerVehicle", "ib", 'p'},
    {"_Z17RwStreamReadInt32P8RwStreamPij", 0x27CCBC, "RwStreamReadInt32", "pIu", 'i'},
    {"_Z17psPathnameDestroyPc", 0x70A900, "psPathnameDestroy", "s", '0'},
    {"_Z18GetAccidentManagerv", 0x49E940, "GetAccidentManager", "", 'p'},
    {"_Z18OS_FileSetPositionPvi", 0x31BF34, "OS_FileSetPosition", "pi", '0'},
    {"_Z18OS_SemaphoreCreatev", 0x321EC0, "OS_SemaphoreCreate", "", 'p'},
    {"_Z18RwFrameSetIdentityP7RwFrame", 0x270290, "RwFrameSetIdentity", "p", 'p'},
    {"_Z19psInstallFileSystemv", 0x70A930, "psInstallFileSystem", "", '0'},
    {"_Z20RwFrameUpdateObjectsP7RwFrame", 0x26F7B4, "RwFrameUpdateObjects", "p", 'p'},
    {"_Z20RwOsGetFileInterfacev", 0x27D334, "RwOsGetFileInterface", "", 'p'},
    {"_Z20psGetMemoryFunctionsv", 0x70A924, "psGetMemoryFunctions", "", 'p'},
    {"_Z22RwTextureSetMipmappingi", 0x273B44, "RwTextureSetMipmapping", "i", '0'},
    {"_Z22psNativeTextureSupportv", 0x70A938, "psNativeTextureSupport", "", '0'},
    {"_Z23FindPlayerCentreOfWorldi", 0x4F0480, "FindPlayerCentreOfWorld", "i", 'v'},
    {"_Z23RwCameraSetFarClipPlaneP8RwCameraf", 0x26D034, "RwCameraSetFarClipPlane", "pf", 'p'},
    {"_Z24RwCameraSetNearClipPlaneP8RwCameraf", 0x26CF8C, "RwCameraSetNearClipPlane", "pf", 'p'},
    {"_Z26RwTextureSetAutoMipmappingi", 0x273B8C, "RwTextureSetAutoMipmapping", "i", '0'},
    {"_ZN10CAutoPilot11ModifySpeedEf", 0x3A68F0, "ModifySpeed", "pf", '0'},
    {"_ZN10CAutoPilot17RemoveOnePathNodeEv", 0x3A6B68, "RemoveOnePathNode", "p", '0'},
    {"_ZN10CCollision10DistToLineEPK7CVectorS2_S2_", 0x39D6D0, "DistToLine", "www", 'f'},
    {"_ZN10CCollision15DistAlongLine2DEffffff", 0x39D8D4, "DistAlongLine2D", "ffffff", 'f'},
    {"_ZN10CCollision17ProcessLineSphereERK8CColLineRK10CColSphereR9CColPointRf", 0x39D8E8, "ProcessLineSphere", "pppF", 'i'},
    {"_ZN10CCollision22DistToMathematicalLineEPK7CVectorS2_S2_", 0x39D830, "DistToMathematicalLine", "www", 'f'},
    {"_ZN10CCollision34IsStoredPolyStillValidVerticalLineERK7CVectorfR9CColPointP15CStoredCollPoly", 0x39F5C0, "IsStoredPolyStillValidVerticalLine", "wfpp", 'i'},
    {"_ZN10CMemoryMgr4FreeEPv", 0x6F7A64, "Free", "p", '0'},
    {"_ZN10CMemoryMgr6MallocEm", 0x6F7A68, "Malloc", "q", 'p'},
    {"_ZN10CModelInfo10IsCarModelEi", 0x45CCE4, "IsCarModel", "i", 'i'},
    {"_ZN10CModelInfo12GetModelInfoEPKcPi", 0x45C6CC, "GetModelInfo", "sp", 'p'},
    {"_ZN10CPlaceable14AllocateMatrixEv", 0x4EBFD8, "AllocateMatrix", "p", '0'},
    {"_ZN10CStreaming12RequestModelEii", 0x3949E0, "RequestModel", "ii", '0'},
    {"_ZN10CStreaming19SetModelIsDeletableEi", 0x399090, "SetModelIsDeletable", "i", '0'},
    {"_ZN10CStreaming21GetDefaultCopCarModelEj", 0x399718, "GetDefaultCopCarModel", "u", 'i'},
    {"_ZN10CStreaming22LoadAllRequestedModelsEb", 0x396B28, "LoadAllRequestedModels", "b", '0'},
    {"_ZN10CStreaming22SetModelTxdIsDeletableEi", 0x399150, "SetModelTxdIsDeletable", "i", '0'},
    {"_ZN10CStreaming23StreamAmbulanceAndMedicEb", 0x39991C, "StreamAmbulanceAndMedic", "b", 'i'},
    {"_ZN10CStreaming24GetDefaultAmbulanceModelEv", 0x39983C, "GetDefaultAmbulanceModel", "", 'i'},
    {"_ZN10CStreaming25GetDefaultFireEngineModelEv", 0x399900, "GetDefaultFireEngineModel", "", 'i'},
    {"_ZN10CStreaming26StreamFireEngineAndFiremanEb", 0x399DD0, "StreamFireEngineAndFireman", "b", 'i'},
    {"_ZN11CAutomobile19PlaceOnRoadProperlyEv", 0x67F698, "CAutomobile_PlaceOnRoadProperly", "p", '0'},
    {"_ZN11CAutomobileC1Eihh", 0x66E500, "CAutomobile", "piuu", '0'},
    {"_ZN11CEventGroup3AddER6CEventb", 0x4409A4, "CEventGroup_Add", "ppb", '0'},
    {"_ZN11CFileLoader8LoadLineEy", 0x4D007C, "LoadLine", "q", 'p'},
    {"_ZN11CRoadBlocks27GenerateRoadBlockPedsForCarEP8CVehiclei8ePedType", 0x3EEAF0, "GenerateRoadBlockPedsForCar", "pii", '0'},
    {"_ZN11CTheScripts26ClearSpaceForMissionEntityERK7CVectorP7CEntity", 0x419BE0, "ClearSpaceForMissionEntity", "wp", '0'},
    {"_ZN11CWeaponInfo14FindWeaponTypeEPKc", 0x709C24, "FindWeaponType", "s", 'i'},
    {"_ZN12CAnimManager22GetAnimationBlockIndexEPKc", 0x46695C, "GetAnimationBlockIndex", "s", 'i'},
    {"_ZN12CCarPathLink16OneWayLaneOffsetEv", 0x3E0074, "OneWayLaneOffset", "p", 'f'},
    {"_ZN12CFireManager15FindNearestFireERK7CVectorbb", 0x4D47A4, "FindNearestFire", "pwbb", 'p'},
    {"_ZN12CFireManager22GetNumOfNonScriptFiresEv", 0x4D3380, "GetNumOfNonScriptFires", "p", 'i'},
    {"_ZN12CTaskManager7SetTaskEP5CTaskib", 0x64E084, "SetTask", "ppib", '0'},
    {"_ZN13CMonsterTruckC1Eih", 0x697D68, "CMonsterTruck", "piu", '0'},
    {"_ZN14CTrafficLights21ShouldCarStopForLightEP8CVehicleb", 0x4323E4, "ShouldCarStopForLight", "pb", 'i'},
    {"_ZN14CTrafficLights22ShouldCarStopForBridgeEP8CVehicle", 0x43384C, "ShouldCarStopForBridge", "p", 'i'},
    {"_ZN15CProjectileInfo13AddProjectileEP7CEntity11eWeaponType7CVectorfPS3_S1_", 0x6FE51C, "AddProjectile", "pivfwp", '0'},
    {"_ZN16CAccidentManager22GetNearestFreeAccidentERK7CVectorb", 0x49ECF0, "GetNearestFreeAccident", "pwb", 'p'},
    {"_ZN17CVehicleModelInfo15GetWheelUpgradeEii", 0x460740, "GetWheelUpgrade", "pii", 'i'},
    {"_ZN17CVehicleModelInfo19GetNumWheelUpgradesEi", 0x460730, "GetNumWheelUpgrades", "pi", 'i'},
    {"_ZN17CVehicleRecording21StopPlaybackWithIndexEi", 0x3EB1F0, "StopPlaybackWithIndex", "i", '0'},
    {"_ZN18CVisibilityPlugins13GetClumpAlphaEP7RpClump", 0x6FA290, "GetClumpAlpha", "p", 'i'},
    {"_ZN21CEventAcquaintancePedC2EP4CPed", 0x448124, "CEventAcquaintancePed", "pp", '0'},
    {"_ZN21CEventAcquaintancePedD2Ev", 0x44C2E0, "~CEventAcquaintancePed", "p", '0'},
    {"_ZN25CEventPotentialGetRunOverC1EP8CVehicle", 0x446820, "CEventPotentialGetRunOver", "pp", '0'},
    {"_ZN25CEventPotentialGetRunOverD1Ev", 0x44685C, "~CEventPotentialGetRunOver", "p", '0'},
    {"_ZN26CTaskComplexCarDriveWanderC1EP8CVehicleif", 0x6070E8, "CTaskComplexCarDriveWander", "ppif", '0'},
    {"_ZN4CBmxC1Eih", 0x68A7D8, "CBmx", "piu", '0'},
    {"_ZN4CPed21GiveObjectToPedToHoldEih", 0x59EE30, "GiveObjectToPedToHold", "piu", '0'},
    {"_ZN4CPed25UpdateStatEnteringVehicleEv", 0x59ECFC, "UpdateStatEnteringVehicle", "p", '0'},
    {"_ZN5CBike19PlaceOnRoadProperlyEv", 0x6881F0, "CBike_PlaceOnRoadProperly", "p", '0'},
    {"_ZN5CBikeC1Eih", 0x681404, "CBike", "piu", '0'},
    {"_ZN5CBoatC1Eih", 0x68CC18, "CBoat", "piu", '0'},
    {"_ZN5CHeliC1Eih", 0x693764, "CHeli", "piu", '0'},
    {"_ZN5CTasknwEm", 0x5D7414, "CTask_operator_new", "q", 'p'},
    {"_ZN6CCarAI18CarHasReasonToStopEP8CVehicle", 0x3A9A64, "CarHasReasonToStop", "p", 'i'},
    {"_ZN6CCarAI21AddAmbulanceOccupantsEP8CVehicle", 0x3AA31C, "AddAmbulanceOccupants", "p", '0'},
    {"_ZN6CCarAI21AddFiretruckOccupantsEP8CVehicle", 0x3AA444, "AddFiretruckOccupants", "p", '0'},
    {"_ZN6CCarAI21AddPoliceCarOccupantsEP8CVehicleb", 0x3A9F24, "AddPoliceCarOccupants", "pb", '0'},
    {"_ZN6CDebug8DebugLogEPKcz", 0x3C0654, "DebugLog", "sV", '0'},
    {"_ZN6CPlane9SetGearUpEv", 0x699EFC, "SetGearUp", "p", '0'},
    {"_ZN6CPlaneC1Eih", 0x698F58, "CPlane", "piu", '0'},
    {"_ZN6CTimer6ResumeEv", 0x5047F4, "Resume", "", '0'},
    {"_ZN6CTimer7SuspendEv", 0x5047A4, "Suspend", "", '0'},
    {"_ZN6CTrainC1Eih", 0x69FDF8, "CTrain", "piu", '0'},
    {"_ZN6CWorld14ClearScanCodesEv", 0x50CE20, "ClearScanCodes", "", '0'},
    {"_ZN6CWorld18ProcessLineOfSightERK7CVectorS2_R9CColPointRP7CEntitybbbbbbbb", 0x508C7C, "ProcessLineOfSight", "wwppbbbbbbbb", 'i'},
    {"_ZN6CWorld19ProcessVerticalLineERK7CVectorfR9CColPointRP7CEntitybbbbbbP15CStoredCollPoly", 0x50A700, "ProcessVerticalLine", "wfppbbbbbbp", 'i'},
    {"_ZN6CWorld25FindObjectsKindaCollidingERK7CVectorfbPssPP7CEntitybbbbb", 0x50DD40, "FindObjectsKindaColliding", "wfbpipbbbbb", 'i'},
    {"_ZN6CWorld3AddEP7CEntity", 0x507518, "CWorld_Add", "p", '0'},
    {"_ZN6CWorld6RemoveEP7CEntity", 0x5073A0, "Remove", "p", 'i'},
    {"_ZN7CCamera15IsSphereVisibleERK7CVectorf", 0x3C0430, "IsSphereVisible", "pwf", 'i'},
    {"_ZN7CCamera16GetLookDirectionEv", 0x4B9DC0, "GetLookDirection", "p", 'i'},
    {"_ZN7CCranes33IsThisCarBeingTargettedByAnyCraneEP8CVehicle", 0x690890, "IsThisCarBeingTargettedByAnyCrane", "p", 'i'},
    {"_ZN7CCurves20CalcSpeedScaleFactorERK7CVectorS2_ffff", 0x3C8010, "CalcSpeedScaleFactor", "wwffff", 'f'},
    {"_ZN7CEntity13GetIsOnScreenEv", 0x4CBC98, "GetIsOnScreen", "p", 'i'},
    {"_ZN7CEntity17RegisterReferenceEPPS_", 0x4F3B58, "RegisterReference", "pp", '0'},
    {"_ZN7CEntity40GetDistanceFromCentreOfMassToBaseOfModelEv", 0x4CDC90, "GetDistanceFromCentreOfMassToBaseOfModel", "p", 'f'},
    {"_ZN7CKeyGen15GetUppercaseKeyEPKc", 0x4D7280, "GetUppercaseKey", "s", 'i'},
    {"_ZN7CMatrix9SetRotateEfff", 0x537AD8, "SetRotate", "pfff", '0'},
    {"_ZN7CMatrixaSERKS_", 0x5371B0, "operator=", "pp", 'p'},
    {"_ZN7CVector9NormaliseEv", 0x5390C8, "Normalise", "p", '0'},
    {"_ZN7CWanted14AreFbiRequiredEv", 0x506090, "AreFbiRequired", "p", 'i'},
    {"_ZN7CWanted15AreArmyRequiredEv", 0x5060B0, "AreArmyRequired", "p", 'i'},
    {"_ZN7CWanted15AreSwatRequiredEv", 0x506070, "AreSwatRequired", "p", 'i'},
    {"_ZN8CCarCtrl11WeaveForPedEP7CEntityP8CVehiclePfS4_", 0x3C0BDC, "WeaveForPed", "ppFF", '0'},
    {"_ZN8CCarCtrl14WeaveForObjectEP7CEntityP8CVehiclePfS4_", 0x3C0DD4, "WeaveForObject", "ppFF", '0'},
    {"_ZN8CCarCtrl16WeaveForOtherCarEP7CEntityP8CVehiclePfS4_", 0x3C0680, "WeaveForOtherCar", "ppFF", '0'},
    {"_ZN8CFileMgr8OpenFileEPKcS1_", 0x4D2B74, "OpenFile", "ss", 'p'},
    {"_ZN8CFileMgr9CloseFileEy", 0x4D2F4C, "CloseFile", "q", '0'},
    {"_ZN8CGarages26IsPointWithinHideOutGarageER7CVector", 0x3DA5DC, "IsPointWithinHideOutGarage", "w", 'i'},
    {"_ZN8CGeneral11GetATanOfXYEff", 0x4D6EB0, "GetATanOfXY", "ff", 'f'},
    {"_ZN8CTrailerC1Eih", 0x69E6A4, "CTrailer", "piu", '0'},
    {"_ZN8CVehicle11SetUpDriverEibb", 0x6A8578, "SetUpDriver", "pibb", 'p'},
    {"_ZN8CVehicle14SetupPassengerEiibb", 0x6A85D4, "SetupPassenger", "piibb", 'p'},
    {"_ZN8CVehicle22ChangeLawEnforcerStateEh", 0x6A9410, "ChangeLawEnforcerState", "pu", '0'},
    {"_ZN8CVehicle29UpdateLightingFromStoredPolysEv", 0x6A5AE0, "UpdateLightingFromStoredPolys", "p", '0'},
    {"_ZN8CVehiclenwEm", 0x6A5858, "CVehicle_operator_new", "q", 'p'},
    {"_ZN9CGangWars22GangWarFightingGoingOnEv", 0x3D3CF0, "GangWarFightingGoingOn", "", 'i'},
    {"_ZN9CPathFind12DoPathSearchEh7CVector12CNodeAddressS0_PS1_PsiPffS2_fbS1_bb", 0x3DBC30, "DoPathSearch", "puvivppiFfpfbibb", '0'},
    {"_ZN9CPathFind18RemoveBadStartNodeE7CVectorP12CNodeAddressPs", 0x3DC8A0, "RemoveBadStartNode", "pvpp", '0'},
    {"_ZN9CPathFind19FindXCoorsForRegionEi", 0x3DDEDC, "FindXCoorsForRegion", "pi", 'f'},
    {"_ZN9CPathFind19FindXRegionForCoorsEf", 0x3DDE7C, "FindXRegionForCoors", "pf", 'i'},
    {"_ZN9CPathFind19FindYCoorsForRegionEi", 0x3DDEF8, "FindYCoorsForRegion", "pi", 'f'},
    {"_ZN9CPathFind19FindYRegionForCoorsEf", 0x3DDEAC, "FindYRegionForCoors", "pf", 'i'},
    {"_ZN9CPathFind20FindLinkBetweenNodesE12CNodeAddressS0_", 0x3E22C4, "FindLinkBetweenNodes", "pii", 'i'},
    {"_ZN9CPathFind22FindNodeClosestToCoorsE7CVectorhfbbbbb", 0x3DC270, "FindNodeClosestToCoors", "pvufbbbbb", 'i'},
    {"_ZN9CPathFind24Find2NodesForCarCreationE7CVectorP12CNodeAddressS2_b", 0x3DE0FC, "Find2NodesForCarCreation", "pvppb", '0'},
    {"_ZN9CPathFind28ThisNodeWillLeadIntoADeadEndEP9CPathNodeS1_", 0x3DEF90, "ThisNodeWillLeadIntoADeadEnd", "ppp", 'i'},
    {"_ZN9CPathFind37FindNodeClosestToCoorsFavourDirectionE7CVectorhff", 0x3DE940, "FindNodeClosestToCoorsFavourDirection", "pvuff", 'i'},
    {"_ZN9CQuadBikeC1Eih", 0x69DA18, "CQuadBike", "piu", '0'},
    {"_ZNK16CAccidentManager24ComputeNoOfFreeAccidentsEv", 0x49EC80, "ComputeNoOfFreeAccidents", "p", 'i'},
    {"_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix", 0x4EBCA8, "UpdateMatrix", "pp", '0'},
    {"_ZNK4CPed8IsPlayerEv", 0x595400, "IsPlayer", "p", 'i'},
    {"_ZNK7CEntity14GetBoundCentreEv", 0x4CB9F8, "GetBoundCentre", "p", 'v'},
    {"_ZNK8CVehicle12CanBeDeletedEv", 0x6A67F8, "CanBeDeleted", "p", 'i'},
    {"_ZNK8CVehicle23IsLawEnforcementVehicleEv", 0x6A8BB4, "IsLawEnforcementVehicle", "p", 'i'},
    {"_ZmlRK7CMatrixRK7CVector", 0x53906C, "operator*", "pw", 'v'},
    {"__cxa_guard_acquire", 0x0, "__cxa_guard_acquire", "p", 'i'},
    {"__cxa_guard_release", 0x0, "__cxa_guard_release", "p", '0'},
    {"__stack_chk_fail", 0x0, "__stack_chk_fail", "", 'i'},
    {"acosf", 0x0, "acosf", "f", 'f'},
    {"asinf", 0x0, "asinf", "f", 'f'},
    {"atan2f", 0x0, "atan2f", "ff", 'f'},
    {"atanf", 0x0, "atanf", "f", 'f'},
    {"atoi", 0x0, "atoi", "s", 'i'},
    {"cosf", 0x0, "cosf", "f", 'f'},
    {"free", 0x0, "free", "p", '0'},
    {"isprint", 0x0, "isprint", "i", 'i'},
    {"malloc", 0x0, "malloc", "q", 'p'},
    {"memset", 0x0, "memset", "pui", 'p'},
    {"rand", 0x0, "rand", "", 'i'},
    {"sinf", 0x0, "sinf", "f", 'f'},
    {"sprintf", 0x0, "sprintf", "sV", 'i'},
    {"srand", 0x0, "srand", "i", '0'},
    {"strcasecmp", 0x0, "strcasecmp", "ss", 'i'},
    {"strcmp", 0x0, "strcmp", "ss", 'i'},
    {"strcpy", 0x0, "strcpy", "ps", 'p'},
    {"strncmp", 0x0, "strncmp", "ssu", 'i'},
    {"strncpy", 0x0, "strncpy", "psu", 'p'},
    {"strtok", 0x0, "strtok", "ss", 'p'},

    // Batch3 sink seberang (PLT closure klaim + callee direct-bl).
    {"_Z10CheckAnisov", 0x70AB98, "CheckAniso", "", '0'},
    {"_Z11OS_FileOpen14OSFileDataAreaPPvPKc16OSFileAccessType", 0x31B7CC, "OS_FileOpen", "ipsi", 'i'},
    {"_Z11OS_FileSizePv", 0x31C680, "OS_FileSize", "p", 'i'},
    {"_Z11UpdateInputv", 0x70ABA8, "UpdateInput", "", '0'},
    {"_Z13RsKeyToOSWKey10RsKeyCodes", 0x70B7B0, "RsKeyToOSWKey", "i", 'i'},
    {"_Z14InitialiseGamev", 0x4D93F4, "InitialiseGame", "", '0'},
    {"_Z14OS_MutexDeletePv", 0x31B550, "OS_MutexDelete", "p", '0'},
    {"_Z14OS_ThreadClosePv", 0x321E6C, "OS_ThreadClose", "p", '0'},
    {"_Z14OS_ThreadSleepi", 0x31FE08, "OS_ThreadSleep", "i", '0'},
    {"_Z14RsEventHandler7RsEventPv", 0x5D49A4, "RsEventHandler", "ip", 'i'},
    {"_Z15FindPlayerSpeedi", 0x4F0378, "FindPlayerSpeed", "i", 'v'},
    {"_Z15StopTexdbThreadv", 0x28512C, "StopTexdbThread", "", '0'},
    {"_Z16SendLanguageToSCv", 0x367B20, "SendLanguageToSC", "", '0'},
    {"_Z18OS_SemaphoreDeletePv", 0x321EF8, "OS_SemaphoreDelete", "p", '0'},
    {"_Z19LIB_KeyboardPressed13OSKeyboardKey", 0x327114, "LIB_KeyboardPressed", "i", 'i'},
    {"_Z19NeedsAmazonDownloadv", 0x35250C, "NeedsAmazonDownload", "", 'i'},
    {"_Z19ProcessDataDownloadv", 0x353054, "ProcessDataDownload", "", 'i'},
    {"_ZN10CCullZones9FewerCarsEv", 0x6F452C, "FewerCars", "", 'i'},
    {"_ZN10CGameLogic17LaRiotsActiveHereEv", 0x3CF7C4, "LaRiotsActiveHere", "", 'i'},
    {"_ZN10CModelInfo11IsBoatModelEi", 0x45CC80, "IsBoatModel", "i", 'i'},
    {"_ZN10CStreaming33PossiblyStreamCarOutAfterCreationEi", 0x39B6C4, "PossiblyStreamCarOutAfterCreation", "i", '0'},
    {"_ZN10MobileMenu10InitializeEv", 0x355B74, "MobileMenu_Initialize", "p", '0'},
    {"_ZN10MobileMenu12InitForTitleEv", 0x357588, "MobileMenu_InitForTitle", "p", '0'},
    {"_ZN10MobileMenu15InitForDownloadEv", 0x3575F0, "MobileMenu_InitForDownload", "p", '0'},
    {"_ZN11CAutomobile15SetRandomDamageEb", 0x6736BC, "SetRandomDamage", "pb", '0'},
    {"_ZN11CPopulation11PickGangCarEi", 0x5D0F50, "PickGangCar", "i", 'i'},
    {"_ZN11CPopulation25FindCarMultiplierMotorwayEv", 0x5D134C, "FindCarMultiplierMotorway", "", 'f'},
    {"_ZN11CWaterLevel13GetWaterLevelEfffPfbP7CVector", 0x6BA834, "GetWaterLevel", "fffFbp", 'i'},
    {"_ZN12CAudioEngine16StartLoadingTuneEv", 0x49BAE8, "Audio_StartLoadingTune", "p", '0'},
    {"_ZN12CAudioEngine21InitialisePostLoadingEv", 0x49AC38, "Audio_InitialisePostLoading", "p", '0'},
    {"_ZN12CAudioEngine8ShutdownEv", 0x49B180, "Audio_Shutdown", "p", '0'},
    {"_ZN12CMenuManager14UnloadTexturesEv", 0x5137B8, "UnloadTextures", "p", '0'},
    {"_ZN12CTaskComplexC2Ev", 0x5D7500, "CTaskComplex", "p", '0'},
    {"_ZN14CDamageManager14SetWheelStatusEij", 0x6909B8, "SetWheelStatus", "piu", '0'},
    {"_ZN14CLoadingScreen15SetChunksToLoadEib", 0x520718, "SetChunksToLoad", "ib", '0'},
    {"_ZN14CLoadingScreen16DoPCScreenChangeEjj", 0x520734, "DoPCScreenChange", "uu", '0'},
    {"_ZN14CLoadingScreen8ShutdownEb", 0x520208, "LoadingScreen_Shutdown", "b", '0'},
    {"_ZN15CLoadedCarGroup13PickRandomCarEbb", 0x5D0F6C, "PickRandomCar", "pbb", 'i'},
    {"_ZN15CLoadedCarGroup18PickLeastUsedModelEi", 0x5D18F0, "PickLeastUsedModel", "pi", 'i'},
    {"_ZN16CControllerState13CheckForInputEv", 0x4DAB20, "CheckForInput", "p", 'i'},
    {"_ZN17CVehicleModelInfo19ChooseVehicleColourERhS0_S0_S0_i", 0x460500, "ChooseVehicleColour", "pppppi", '0'},
    {"_ZN18CVisibilityPlugins13SetClumpAlphaEP7RpClumpi", 0x6FB9C0, "SetClumpAlpha", "pi", '0'},
    {"_ZN24CControllerConfigManager20GetJoyButtonJustDownEv", 0x4C2670, "GetJoyButtonJustDown", "p", 'i'},
    {"_ZN4CPad10UpdatePadsEv", 0x4DB464, "UpdatePads", "", '0'},
    {"_ZN4CPad15StopPadsShakingEv", 0x4DC3BC, "StopPadsShaking", "", '0'},
    {"_ZN4CPad6GetPadEi", 0x4DB628, "GetPad", "i", 'p'},
    {"_ZN4CPed3SayEtjfhhh", 0x5A57C4, "Say", "piufuuu", '0'},
    {"_ZN5CGame18ShutDownForRestartEv", 0x4D5EF4, "Game_ShutDownForRestart", "", '0'},
    {"_ZN5CGame24InitialiseWhenRestartingEv", 0x4D6108, "Game_InitialiseWhenRestarting", "", '0'},
    {"_ZN5CGame25InitialiseCoreDataAfterRWEv", 0x55C318, "Game_InitialiseCoreDataAfterRW", "", '0'},
    {"_ZN5CGame27InitialiseEssentialsAfterRWEv", 0x55C2C4, "Game_InitialiseEssentialsAfterRW", "", 'i'},
    {"_ZN5CGame8ShutdownEv", 0x4D5B00, "Game_Shutdown", "", '0'},
    {"_ZN6CCarAI23TellOccupantsToLeaveCarEP8CVehicle", 0x3A95DC, "TellOccupantsToLeaveCar", "p", '0'},
    {"_ZN6CCarAI32FindPoliceCarSpeedForWantedLevelEP8CVehicle", 0x3A94E4, "FindPoliceCarSpeedForWantedLevel", "p", 'f'},
    {"_ZN6CCarAI34FindPoliceCarMissionForWantedLevelEv", 0x3A99D4, "FindPoliceCarMissionForWantedLevel", "", 'i'},
    {"_ZN6CCarAI35FindPoliceBikeMissionForWantedLevelEv", 0x3A99CC, "FindPoliceBikeMissionForWantedLevel", "", 'i'},
    {"_ZN6CCarAI35FindPoliceBoatMissionForWantedLevelEv", 0x3A9978, "FindPoliceBoatMissionForWantedLevel", "", 'i'},
    {"_ZN6CCheat11ResetCheatsEv", 0x3C36C8, "ResetCheats", "", '0'},
    {"_ZN6CPlane27DoPlaneGenerationAndRemovalEv", 0x69C8F4, "DoPlaneGenerationAndRemoval", "", '0'},
    {"_ZN6CTimer22GetCurrentTimeInCyclesEv", 0x504888, "GetCurrentTimeInCycles", "", 'i'},
    {"_ZN6CTimer23GetCyclesPerMillisecondEv", 0x504858, "GetCyclesPerMillisecond", "", 'i'},
    {"_ZN6CTimer4StopEv", 0x5048B8, "Timer_Stop", "", '0'},
    {"_ZN6CTrain27DoTrainGenerationAndRemovalEv", 0x6A3B94, "DoTrainGenerationAndRemoval", "", '0'},
    {"_ZN7CCurves14CalcCurvePointERK7CVectorS2_S2_S2_fiRS0_S3_", 0x3C817C, "CalcCurvePoint", "wwwwfipp", '0'},
    {"_ZN8CVehicle17AddVehicleUpgradeEi", 0x6AFF4C, "AddVehicleUpgrade", "pi", '0'},
    {"_ZN8CVehicle19PickRandomPassengerEv", 0x6AE0FC, "PickRandomPassenger", "p", 'p'},
    {"_ZN8CVehicle20FireFixedMachineGunsEv", 0x708448, "FireFixedMachineGuns", "p", '0'},
    {"_ZN9CColStore18HasCollisionLoadedERK7CVectori", 0x3A625C, "HasCollisionLoaded", "wi", 'i'},
    {"_ZN9CGangWars19DontCreateCiviliansEv", 0x3D3A50, "DontCreateCivilians", "", 'i'},
    {"_ZN9CPathFind21AreNodesLoadedForAreaEffff", 0x3E09AC, "AreNodesLoadedForArea", "pffff", 'i'},
    {"_ZN9CTheZones11GetZoneInfoEPK7CVectorPP5CZone", 0x513034, "GetZoneInfo", "wp", '0'},
    {"_ZNK12CTaskManager13GetActiveTaskEv", 0x64E274, "GetActiveTask", "p", 'p'},
    {"_ZNK8CVehicle12IsUpsideDownEv", 0x6A8C1C, "IsUpsideDown", "p", 'i'},
    {"_ZNK8CVehicle20GetVehicleAppearanceEv", 0x6A65DC, "GetVehicleAppearance", "p", 'i'},
    // Pseudo-sink: vtable / file-interface / engine-string.
    {"", 0, "vtDelete", "p", '0'},
    {"", 0, "vtHeight", "p", 'f'},
    {"", 0, "vtAttachTrailer", "ppb", '0'},
    {"", 0, "vtAnimBlock", "p", 'p'},
    {"", 0, "vtEventDelete", "p", '0'},
    {"", 0, "fiFopen", "ss", 'p'},
    {"", 0, "fiFclose", "p", 'i'},
    {"", 0, "fiFgets", "pip", 'p'},
    {"", 0, "fiFputs", "sp", 'i'},
    {"", 0, "engSprintf", "psV", 'i'},
    {"", 0, "engStrcpy", "ps", 'p'},
    {"", 0, "engStrcat", "ps", 'p'},
    {"", 0, "engStrlen", "s", 'q'},
    {"", 0, "engSscanf", "ssV", 'i'},
    {"", 0, "kbHandler", "pip", 'i'},
};
constexpr int kSinkCount =
    static_cast<int>(sizeof(kSinks) / sizeof(kSinks[0]));

int sinkIndex(const char* label) {
    for (int i = 0; i < kSinkCount; ++i)
        if (std::strcmp(kSinks[i].label, label) == 0) return i;
    return -1;
}

extern "C" void b3_sinkLog(Regs* r, int idx);

template <int N>
__attribute__((naked)) void sinkTramp() {
    __asm__ volatile(
        "sub sp, sp, #160\n"
        "stp x0, x1, [sp, #0]\n"
        "stp x2, x3, [sp, #16]\n"
        "stp x4, x5, [sp, #32]\n"
        "stp x6, x7, [sp, #48]\n"
        "str x8, [sp, #64]\n"
        "stp d0, d1, [sp, #72]\n"
        "stp d2, d3, [sp, #88]\n"
        "stp d4, d5, [sp, #104]\n"
        "stp d6, d7, [sp, #120]\n"
        "stp x29, x30, [sp, #136]\n"
        "mov x0, sp\n"
        "mov w1, %w0\n"
        "bl b3_sinkLog\n"
        "ldp x0, x1, [sp, #0]\n"
        "ldr d0, [sp, #72]\n"
        "ldp x29, x30, [sp, #136]\n"
        "add sp, sp, #160\n"
        "ret\n"
        :
        : "i"(N));
}

// 277 sink > batas fold-expression clang (256): isi per potong.
template <int Base, int... Is>
void fillTramps(void** table, std::integer_sequence<int, Is...>) {
    ((table[Base + Is] =
          reinterpret_cast<void*>(&sinkTramp<Base + Is>)),
     ...);
}

void* trampFor(int idx) {
    static void* table[kSinkCount];
    static bool init = false;
    if (!init) {
        fillTramps<0>(table,
                      std::make_integer_sequence<int, 128>{});
        fillTramps<128>(table,
                        std::make_integer_sequence<int, 128>{});
        fillTramps<256>(
            table,
            std::make_integer_sequence<int, kSinkCount - 256>{});
        init = true;
    }
    return table[idx];
}
void* trampLabel(const char* label) {
    return trampFor(sinkIndex(label));
}

}  // namespace

namespace {

// Global yang di-seed/save-restore per kasus. got=true: slot
// GOT kedua DSO diverifikasi menunjuk storage sisi itu.
const GlobDef kGlobs[] = {
    {"ThePaths", "rev_ThePaths", 0x9869C0, 0x4CA8, true},
    {"TheCamera", "rev_TheCamera", 0xBBA8D0, 0xDB0, true},
    {"RsGlobal", "rev_RsGlobal", 0xC9B320, 0x50, true},
    {"RwEngineInstance", "rev_RwEngineInstance", 0x89A358, 0x8, true},
    {"EmptyNodeAddress", "rev_EmptyNodeAddress", 0x98B688, 0x4, true},
    {"MI_GANG_SMOKE", "rev_MI_GANG_SMOKE", 0x8862EE, 0x2, true},
    {"MI_ROADBLOCKFUCKEDCAR1", "rev_MI_ROADBLOCKFUCKEDCAR1", 0x886206, 0x2, true},
    {"MI_ROADBLOCKFUCKEDCAR2", "rev_MI_ROADBLOCKFUCKEDCAR2", 0x886208, 0x2, true},
    {"MI_ROADWORKBARRIER1", "rev_MI_ROADWORKBARRIER1", 0x886204, 0x2, true},
    {"SequenceElements", "rev__ZL16SequenceElements", 0x976878, 0x4, false},
    {"SequenceRandomOffset", "rev__ZL20SequenceRandomOffset", 0x97687C, 0x4, false},
    {"bSequenceOtherWay", "rev__ZL17bSequenceOtherWay", 0x976880, 0x1, false},
    {"apCarsToKeep", "rev__ZL12apCarsToKeep", 0x976860, 0x10, false},
    {"gFireManager", "rev_gFireManager", 0xBC12D8, 0xD28, true},
    {"gString", "rev_gString", 0xBC0CE8, 0x160, true},
    {"cdSemaphore", "rev_cdSemaphore", 0x8EAA08, 0x8, true},
    {"gCdImageNames", "rev_gCdImageNames", 0x8EA208, 0x800, true},
    {"LastUpdateCoors", "rev_LastUpdateCoors", 0xBBA4D8, 0xC, true},
    {"lastUpdateTime", "rev_lastUpdateTime", 0x8D2000, 0x4, true},
    {"_ZN10CModelInfo16ms_modelInfoPtrsE", "rev__ZN10CModelInfo16ms_modelInfoPtrsE", 0xB666E0, 0x27100, true},
    {"_ZN10CStreaming16ms_aInfoForModelE", "rev__ZN10CStreaming16ms_aInfoForModelE", 0x8F2184, 0x807F0, true},
    {"_ZN11CPopulation23m_bMoreCarsAndFewerPedsE", "rev__ZN11CPopulation23m_bMoreCarsAndFewerPedsE", 0xC90AB5, 0x1, true},
    {"_ZN17CVehicleRecording13PlaybackIndexE", "rev__ZN17CVehicleRecording13PlaybackIndexE", 0x9975E0, 0x40, true},
    {"_ZN17CVehicleRecording13PlaybackSpeedE", "rev__ZN17CVehicleRecording13PlaybackSpeedE", 0x9976A0, 0x40, true},
    {"_ZN17CVehicleRecording15bPlaybackPausedE", "rev__ZN17CVehicleRecording15bPlaybackPausedE", 0x997700, 0x10, true},
    {"_ZN17CVehicleRecording15pPlaybackBufferE", "rev__ZN17CVehicleRecording15pPlaybackBufferE", 0x997560, 0x80, true},
    {"_ZN17CVehicleRecording18PlaybackBufferSizeE", "rev__ZN17CVehicleRecording18PlaybackBufferSizeE", 0x997620, 0x40, true},
    {"_ZN33CVehiclePotentialCollisionScanner17ms_fMinAvoidSpeedE", "rev__ZN33CVehiclePotentialCollisionScanner17ms_fMinAvoidSpeedE", 0x75D75C, 0x4, true, false, true},  // keep RO
    {"_ZN5CGame8currAreaE", "rev__ZN5CGame8currAreaE", 0xBC2418, 0x4, true},
    {"_ZN6CPools15ms_pVehiclePoolE", "rev__ZN6CPools15ms_pVehiclePoolE", 0xBC3BC0, 0x8, true},
    {"_ZN6CTimer12ms_fTimeStepE", "rev__ZN6CTimer12ms_fTimeStepE", 0xBDC580, 0x4, true},
    {"_ZN6CTimer14m_FrameCounterE", "rev__ZN6CTimer14m_FrameCounterE", 0xBDC590, 0x4, true},
    {"_ZN6CTimer22m_snTimeInMillisecondsE", "rev__ZN6CTimer22m_snTimeInMillisecondsE", 0xBDC558, 0x4, true},
    {"_ZN6CTimer30m_snPreviousTimeInMillisecondsE", "rev__ZN6CTimer30m_snPreviousTimeInMillisecondsE", 0xBDC564, 0x4, true},
    {"_ZN6CWorld13PlayerInFocusE", "rev__ZN6CWorld13PlayerInFocusE", 0xBDCAE8, 0x1, true},
    {"_ZN6CWorld17ms_aRepeatSectorsE", "rev__ZN6CWorld17ms_aRepeatSectorsE", 0xC14F20, 0x1800, true},
    {"_ZN6CWorld19ms_nCurrentScanCodeE", "rev__ZN6CWorld19ms_nCurrentScanCodeE", 0xC18350, 0x2, true},
    {"_ZN6CWorld7PlayersE", "rev__ZN6CWorld7PlayersE", 0xBDC738, 0x3B0, true},
    {"_ZN8CCarCtrl13NumParkedCarsE", "rev__ZN8CCarCtrl13NumParkedCarsE", 0x97682C, 0x4, true},
    {"_ZN8CCarCtrl13NumRandomCarsE", "rev__ZN8CCarCtrl13NumRandomCarsE", 0x976820, 0x4, true},
    {"_ZN8CCarCtrl14NumMissionCarsE", "rev__ZN8CCarCtrl14NumMissionCarsE", 0x976828, 0x4, true},
    {"_ZN8CCarCtrl18NumLawEnforcerCarsE", "rev__ZN8CCarCtrl18NumLawEnforcerCarsE", 0x976824, 0x4, true},
    {"_ZN8CCarCtrl19NumAmbulancesOnDutyE", "rev__ZN8CCarCtrl19NumAmbulancesOnDutyE", 0x976834, 0x4, true},
    {"_ZN8CCarCtrl19NumFireTrucksOnDutyE", "rev__ZN8CCarCtrl19NumFireTrucksOnDutyE", 0x976838, 0x4, true},
    {"_ZN8CCarCtrl20MaxNumberOfCarsInUseE", "rev__ZN8CCarCtrl20MaxNumberOfCarsInUseE", 0x85EBF8, 0x4, true},
    {"_ZN8CCarCtrl24LastTimeAmbulanceCreatedE", "rev__ZN8CCarCtrl24LastTimeAmbulanceCreatedE", 0x97683C, 0x4, true},
    {"_ZN8CCarCtrl24LastTimeFireTruckCreatedE", "rev__ZN8CCarCtrl24LastTimeFireTruckCreatedE", 0x976840, 0x4, true},
    {"_ZN8CCarCtrl34bAllowEmergencyServicesToBeCreatedE", "rev__ZN8CCarCtrl34bAllowEmergencyServicesToBeCreatedE", 0x85EBFC, 0x1, true},
    {"_ZN8CCarCtrl20CarDensityMultiplierE", "rev__ZN8CCarCtrl20CarDensityMultiplierE", 0x85EBF4, 0x4, true},
    {"_ZN8CWeather13WeatherRegionE", "rev__ZN8CWeather13WeatherRegionE", 0xD216F6, 0x2, true},
    {"_ZN9CPopCycle15m_NumGangs_CarsE", "rev__ZN9CPopCycle15m_NumGangs_CarsE", 0xC90A44, 0x4, true},
    {"_ZN9CShopping12ms_numPricesE", "rev__ZN9CShopping12ms_numPricesE", 0xA0229C, 0x4, true},
    {"_ZN9CShopping13ms_bHasBoughtE", "rev__ZN9CShopping13ms_bHasBoughtE", 0xA050E8, 0x230, true},
    {"_ZN9CShopping13ms_shopLoadedE", "rev__ZN9CShopping13ms_shopLoadedE", 0xA0531C, 0x18, true},
    {"_ZN9CShopping15ms_sectionNamesE", "rev__ZN9CShopping15ms_sectionNamesE", 0x85F8A8, 0x58, true},
    {"_ZN9CShopping15ms_shopContentsE", "rev__ZN9CShopping15ms_shopContentsE", 0xA05338, 0x4B0, true},
    {"_ZN9CShopping16ms_statModifiersE", "rev__ZN9CShopping16ms_statModifiersE", 0xA04828, 0x8C0, true},
    {"_ZN9CShopping17ms_numItemsInShopE", "rev__ZN9CShopping17ms_numItemsInShopE", 0xA05334, 0x4, true},
    {"_ZN9CShopping17ms_priceModifiersE", "rev__ZN9CShopping17ms_priceModifiersE", 0xA03EC8, 0xA0, true},
    {"_ZN9CShopping18ms_numBuyableItemsE", "rev__ZN9CShopping18ms_numBuyableItemsE", 0xA022A4, 0x4, true},
    {"_ZN9CShopping20ms_numPriceModifiersE", "rev__ZN9CShopping20ms_numPriceModifiersE", 0xA022A0, 0x4, true},
    {"_ZN9CShopping21ms_priceSectionLoadedE", "rev__ZN9CShopping21ms_priceSectionLoadedE", 0xA02298, 0x4, true},
    {"_ZN9CShopping7ms_keysE", "rev__ZN9CShopping7ms_keysE", 0xA03F68, 0x8C0, true},
    {"_ZN9CShopping9ms_pricesE", "rev__ZN9CShopping9ms_pricesE", 0xA022A8, 0x1C20, true},
    {"_ZN9CTheZones11m_CurrLevelE", "rev__ZN9CTheZones11m_CurrLevelE", 0xC1DE24, 0x4, true},
    {"_ZTV25CEventAcquaintancePedHate", "rev__ZTV25CEventAcquaintancePedHate", 0x82B758, 0xA0, true, false, true},  // keep RO
    {"_ZN6CWorld11ms_aSectorsE", "rev__ZN6CWorld11ms_aSectorsE", 0xBDCB20, 0x38400, true},
    {"_ZN12CCutsceneMgr10ms_runningE", "rev__ZN12CCutsceneMgr10ms_runningE", 0xBA8925, 0x1, true},
    {"_ZN24CInformFriendsEventQueue22ms_informFriendsEventsE", "rev__ZN24CInformFriendsEventQueue22ms_informFriendsEventsE", 0xA064A0, 0xC0, true},
    {"_ZN22CInformGroupEventQueue20ms_informGroupEventsE", "rev__ZN22CInformGroupEventQueue20ms_informGroupEventsE", 0xA06560, 0x100, true},
    {"Xaxis", "rev__ZL5Xaxis", 0x88CD30, 0xC, false},
    {"Yaxis", "rev__ZL5Yaxis", 0x88CD3C, 0xC, false},
    {"ViewsFileName", "rev__ZL13ViewsFileName", 0x88CD48, 0x8, false},
    {"PresetViews", "rev__ZL11PresetViews", 0xC9B388, 0x8, false},
    {"NumPresetViews", "rev__ZL14NumPresetViews", 0xC9B380, 0x4, false},
    {"CurrentPresetView", "rev__ZL17CurrentPresetView", 0x88CD2C, 0x4, false},
    // gChannelRequestQ rev terbelah SRA (batch35): seed/
    // snapshot per potongan, pemetaan field terbukti disasm
    // rev CdStreamInitThread/Thread/Read: .0=pMem(8B),
    // .1=first, .2=last, .3=size. Orig kontigu Queue 0x18
    // (pMem+0, first+8, last+0xC, size+0x10; pad+0x14 mati).
    {"gChannelRequestQ.pMem", "rev__ZL16gChannelRequestQ.0", 0x8EAA20, 0x8, false},
    {"gChannelRequestQ.first", "rev__ZL16gChannelRequestQ.1", 0x8EAA28, 0x4, false},
    {"gChannelRequestQ.last", "rev__ZL16gChannelRequestQ.2", 0x8EAA2C, 0x4, false},
    {"gChannelRequestQ.size", "rev__ZL16gChannelRequestQ.3", 0x8EAA30, 0x4, false},
    {"gImgHandleArray", "rev__ZL15gImgHandleArray", 0x8EAA40, 0x100, false},
    {"gNumChannels", "rev__ZL12gNumChannels", 0x8EAA10, 0x4, false},
    {"gpReadInfo", "rev__ZL10gpReadInfo", 0x8EAA18, 0x8, false},
    {"cdThread", "rev__ZL8cdThread", 0x8EAA38, 0x8, false},
    {"StoredNearestNode", "rev__ZZN8CCarCtrl25GenerateCarCreationCoors2E7CVectorfffbffPS0_P12CNodeAddressS3_PfbbE17StoredNearestNode", 0x976884, 0x4, false},
    {"guardStoredNearestNode", "rev__ZGVZN8CCarCtrl25GenerateCarCreationCoors2E7CVectorfffbffPS0_P12CNodeAddressS3_PfbbE17StoredNearestNode", 0x976888, 0x8, false, true},
    {"StoredSecondNearestNode", "rev__ZZN8CCarCtrl25GenerateCarCreationCoors2E7CVectorfffbffPS0_P12CNodeAddressS3_PfbbE23StoredSecondNearestNode", 0x976890, 0x4, false},
    {"guardStoredSecondNearestNode", "rev__ZGVZN8CCarCtrl25GenerateCarCreationCoors2E7CVectorfffbffPS0_P12CNodeAddressS3_PfbbE23StoredSecondNearestNode", 0x976898, 0x8, false, true},
    {"StoredNearestNodeIncl", "rev__ZZN8CCarCtrl25GenerateCarCreationCoors2E7CVectorfffbffPS0_P12CNodeAddressS3_PfbbE38StoredNearestNode_IncludingSwitchedOff", 0x9768A0, 0x4, false},
    {"guardStoredNearestNodeIncl", "rev__ZGVZN8CCarCtrl25GenerateCarCreationCoors2E7CVectorfffbffPS0_P12CNodeAddressS3_PfbbE38StoredNearestNode_IncludingSwitchedOff", 0x9768A8, 0x8, false, true},
    {"StoredSecondNearestNodeIncl", "rev__ZZN8CCarCtrl25GenerateCarCreationCoors2E7CVectorfffbffPS0_P12CNodeAddressS3_PfbbE44StoredSecondNearestNode_IncludingSwitchedOff", 0x9768B0, 0x4, false},
    {"guardStoredSecondNearestNodeIncl", "rev__ZGVZN8CCarCtrl25GenerateCarCreationCoors2E7CVectorfffbffPS0_P12CNodeAddressS3_PfbbE44StoredSecondNearestNode_IncludingSwitchedOff", 0x9768B8, 0x8, false, true},
    // UpdateCoors rev terbelah SRA (batch35): terbukti
    // disasm rev GenerateCarCreationCoors2 .0=x, .1=y
    // (dx/dy + store Center.x/y); z tidak pernah dibaca/
    // ditulis rev, jadi .z orig-only revOptional.
    {"UpdateCoors.x", "rev__ZZN8CCarCtrl25GenerateCarCreationCoors2E7CVectorfffbffPS0_P12CNodeAddressS3_PfbbE11UpdateCoors.0", 0x9768C0, 0x4, false},
    {"UpdateCoors.y", "rev__ZZN8CCarCtrl25GenerateCarCreationCoors2E7CVectorfffbffPS0_P12CNodeAddressS3_PfbbE11UpdateCoors.1", 0x9768C4, 0x4, false},
    {"UpdateCoors.z", "rev__ZZN8CCarCtrl25GenerateCarCreationCoors2E7CVectorfffbffPS0_P12CNodeAddressS3_PfbbE11UpdateCoors", 0x9768C8, 0x4, false, true},
    {"guardUpdateCoors", "rev__ZGVZN8CCarCtrl25GenerateCarCreationCoors2E7CVectorfffbffPS0_P12CNodeAddressS3_PfbbE11UpdateCoors", 0x9768D0, 0x8, false, true},
};
constexpr int kGlobCount =
    static_cast<int>(sizeof(kGlobs) / sizeof(kGlobs[0]));


bool labelIs(const char* a, const char* b) {
    return std::strcmp(a, b) == 0;
}
bool labelIn(const char* a, std::initializer_list<const char*> bs) {
    for (const char* b : bs)
        if (labelIs(a, b)) return true;
    return false;
}

}  // namespace

extern "C" void b3_sinkLog(Regs* r, int idx) {
    Case& c = *g_case;
    const SinkDef& def = kSinks[idx];
    const char* label = def.label;
    int occ = c.bumpSink(label);
    Preset pr = c.nextPreset(label);
    // Format argumen sesuai spec.
    std::string args;
    int xi = 0, fi = 0;
    auto nextX = [&]() -> u64 { return xi < 8 ? r->x[xi++] : 0; };
    auto nextF = [&]() -> float {
        float v = 0;
        if (fi < 8) {
            double d = r->d[fi++];
            std::memcpy(&v, &d, 4);
        }
        return v;
    };
    for (const char* s = def.spec; *s; ++s) {
        if (!args.empty()) args += ",";
        switch (*s) {
        case 'i': {
            i32 v = static_cast<i32>(nextX());
            args += std::to_string(v);
            break;
        }
        case 'u': {
            u32 v = static_cast<u32>(nextX());
            args += std::to_string(v);
            break;
        }
        case 'q': {
            u64 v = nextX();
            args += std::to_string(v);
            break;
        }
        case 'b': {
            u64 v = nextX();
            args += (v & 0xFF) ? "1" : "0";
            break;
        }
        case 'p': {
            void* v = reinterpret_cast<void*>(nextX());
            args += c.tagOf(v);
            break;
        }
        case 's': {
            const char* v =
                reinterpret_cast<const char*>(nextX());
            args += v ? std::string("\"") + v + "\"" : "null";
            break;
        }
        case 'f': args += fmtF(nextF()); break;
        case 'd': {
            double v = fi < 8 ? r->d[fi++] : 0;
            char buf[64];
            std::snprintf(buf, sizeof buf, "%g", v);
            args += buf;
            break;
        }
        case 'v': {
            float v[3] = {nextF(), nextF(), nextF()};
            args += fmtVec(v);
            break;
        }
        case 'w': {
            const float* v =
                reinterpret_cast<const float*>(nextX());
            args += v ? fmtVec(v) : "null";
            break;
        }
        case 'F': {
            const float* v =
                reinterpret_cast<const float*>(nextX());
            args += c.tagOf(v) + "=" +
                    (v ? fmtF(*v) : std::string("null"));
            break;
        }
        case 'I': {
            const i32* v =
                reinterpret_cast<const i32*>(nextX());
            args += c.tagOf(v) + "=" +
                    (v ? std::to_string(*v)
                       : std::string("null"));
            break;
        }
        case 'V': args += "..."; break;
        default: args += "?"; break;
        }
    }
    std::string line = std::string(label) + "(" + args + ")";
    // Efek tulis-tembus + return. Efek dinyatakan di header.
    auto argX = [&](int n) -> u64 {
        // argumen int-sequence ke-n (0-based) dari spec
        int seen = -1;
        for (const char* s = def.spec; *s; ++s) {
            if (*s == 'f' || *s == 'd' || *s == 'v') continue;
            ++seen;
            if (seen == n) {
                int pos = 0, cnt = -1;
                for (const char* t = def.spec; *t; ++t) {
                    if (*t == 'f' || *t == 'd' || *t == 'v')
                        continue;
                    ++cnt;
                    if (cnt == n) return r->x[pos];
                    ++pos;
                }
            }
        }
        return 0;
    };
    auto argF = [&](int n) -> float {
        int pos = 0, cnt = -1;
        for (const char* s = def.spec; *s; ++s) {
            if (*s == 'f') {
                ++cnt;
                if (cnt == n) {
                    float v;
                    double d = r->d[pos];
                    std::memcpy(&v, &d, 4);
                    return v;
                }
                ++pos;
            } else if (*s == 'v') {
                cnt += 3;
                pos += 3;
            } else if (*s == 'd') {
                ++cnt;
                ++pos;
            }
        }
        return 0;
    };
    (void)argF;
    long long retI = pr.i;
    float retF = pr.f;
    void* retP = pr.fab >= 0 ? c.fabAt(pr.fab)
                              : reinterpret_cast<void*>(
                                    static_cast<uintptr_t>(pr.i));
    bool retSet = false;

    if (labelIn(label, {"rand"})) {
        retI = pr.i;
    } else if (labelIn(label, {"srand", "free", "CMemoryMgr_Free",
                               "Free"})) {
    } else if (labelIn(label, {"malloc", "Malloc"})) {
        size_t n = static_cast<size_t>(argX(0));
        if (pr.i < 0) {
            retP = nullptr;
        } else {
            retP = c.arenaAlloc(n ? n : 16);
        }
        retSet = true;
        line += " -> " + c.tagOf(retP);
    } else if (labelIn(label, {"memset"})) {
        void* dst = reinterpret_cast<void*>(argX(0));
        int v = static_cast<int>(argX(1));
        size_t n = static_cast<size_t>(argX(2));
        if (dst && n < 0x100000) std::memset(dst, v, n);
        retP = dst;
        retSet = true;
    } else if (labelIn(label, {"strcpy", "engStrcpy"})) {
        char* dst = reinterpret_cast<char*>(argX(0));
        const char* src =
            reinterpret_cast<const char*>(argX(1));
        if (dst && src) std::strcpy(dst, src);
        retP = dst;
        retSet = true;
    } else if (labelIn(label, {"strncpy"})) {
        char* dst = reinterpret_cast<char*>(argX(0));
        const char* src =
            reinterpret_cast<const char*>(argX(1));
        size_t n = static_cast<size_t>(argX(2));
        if (dst && src) std::strncpy(dst, src, n);
        retP = dst;
        retSet = true;
    } else if (labelIn(label, {"engStrcat"})) {
        char* dst = reinterpret_cast<char*>(argX(0));
        const char* src =
            reinterpret_cast<const char*>(argX(1));
        if (dst && src) std::strcat(dst, src);
        retP = dst;
        retSet = true;
    } else if (labelIn(label, {"strcmp", "strcasecmp",
                               "strncmp"})) {
        const char* a = reinterpret_cast<const char*>(argX(0));
        const char* b = reinterpret_cast<const char*>(argX(1));
        int v = 0;
        if (a && b) {
            v = labelIs(label, "strcmp")
                    ? std::strcmp(a, b)
                    : labelIs(label, "strcasecmp")
                          ? strcasecmp(a, b)
                          : std::strncmp(
                                a, b,
                                static_cast<size_t>(argX(2)));
        }
        retI = (v > 0) - (v < 0);
    } else if (labelIn(label, {"atoi"})) {
        const char* a = reinterpret_cast<const char*>(argX(0));
        retI = a ? std::atoi(a) : 0;
    } else if (labelIn(label, {"isprint"})) {
        retI = std::isprint(static_cast<int>(argX(0))) ? 1 : 0;
    } else if (labelIn(label, {"strtok"})) {
        char* str = reinterpret_cast<char*>(argX(0));
        const char* delim =
            reinterpret_cast<const char*>(argX(1));
        char* tok = strtok_r(str, delim, &c.strtokSave);
        retP = tok;
        retSet = true;
        line += " -> " +
                (tok ? std::string("\"") + tok + "\""
                     : std::string("null"));
    } else if (labelIn(label, {"sprintf", "engSprintf"})) {
        // Format ditulis apa adanya + argumen vararg pertama
        // generik; pemakaian nyata: baris preset view.
        char* dst = reinterpret_cast<char*>(argX(0));
        const char* fmt =
            reinterpret_cast<const char*>(argX(1));
        int n = 0;
        if (dst && fmt) {
            if (std::strstr(fmt, "%0.6f")) {
                float v[7];
                for (int i = 0; i < 7; ++i) {
                    double d = r->d[i];
                    std::memcpy(&v[i], &d, 4);
                }
                const char* s =
                    reinterpret_cast<const char*>(r->x[2]);
                long long num = static_cast<long long>(r->x[3]);
                n = std::snprintf(
                    dst, 256,
                    "%0.6f %0.6f %0.6f %0.6f %0.6f %0.6f "
                    "%0.6f %s%lld\n",
                    v[0], v[1], v[2], v[3], v[4], v[5], v[6],
                    s ? s : "", num);
            } else if (std::strstr(fmt, "View")) {
                n = std::snprintf(
                    dst, 64, "View%lld",
                    static_cast<long long>(r->x[2]));
            } else {
                n = std::snprintf(dst, 64, "%s", fmt);
            }
        }
        retI = n;
        line += " dst=\"" + std::string(dst ? dst : "") + "\"";
    } else if (labelIn(label, {"engStrlen"})) {
        const char* a = reinterpret_cast<const char*>(argX(0));
        retI = a ? static_cast<long long>(std::strlen(a)) : 0;
    } else if (labelIn(label, {"engSscanf"})) {
        // Format preset view: 7 float + %[^...]
        const char* str =
            reinterpret_cast<const char*>(argX(0));
        int conv = 0;
        if (str) {
            float v[7];
            char desc[128] = {0};
            conv = std::sscanf(str, "%f%f%f%f%f%f%f %127[^\n]",
                               &v[0], &v[1], &v[2], &v[3], &v[4],
                               &v[5], &v[6], desc);
            if (conv > 0) {
                int nv = conv < 7 ? conv : 7;
                for (int i = 0; i < nv; ++i) {
                    float* p = reinterpret_cast<float*>(
                        r->x[2 + i]);
                    if (p) *p = v[i];
                }
                if (conv >= 8) {
                    char* p =
                        reinterpret_cast<char*>(r->x[9]);
                    if (p) std::strcpy(p, desc);
                }
            }
            if (conv < 0) conv = 0;
        }
        retI = conv;
    } else if (labelIn(label, {"acosf", "asinf", "atanf", "cosf",
                               "sinf"})) {
        float a = argF(0);
        retF = labelIs(label, "acosf")   ? std::acos(a)
               : labelIs(label, "asinf") ? std::asin(a)
               : labelIs(label, "atanf") ? std::atan(a)
               : labelIs(label, "cosf")  ? std::cos(a)
                                         : std::sin(a);
    } else if (labelIn(label, {"atan2f"})) {
        retF = std::atan2(argF(0), argF(1));
    } else if (labelIn(label, {"GetATanOfXY"})) {
        // Semantik dinyatakan: atan2(-x, y) gaya GTA; preset
        // f != 0 menimpa.
        retF = pr.f != 0.0f ? pr.f
                            : std::atan2(-argF(0), argF(1));
    } else if (labelIn(label, {"__cxa_guard_acquire"})) {
        retI = pr.i;
        if (retI == 1) {
            u8* g = reinterpret_cast<u8*>(argX(0));
            if (g) *g = 1;
        }
    } else if (labelIn(label, {"OS_SemaphoreWait"})) {
        if (c.jump && ++c.waitCount >= c.jumpAtWait) {
            c.logLine(line + " [longjmp]");
            siglongjmp(*c.jump, 1);
        }
    } else if (labelIn(label, {"LoadLine"})) {
        if (c.linePos < c.script->lines.size()) {
            const char* src = c.script->lines[c.linePos++];
            char* buf = static_cast<char*>(c.fabAt(90));
            std::strncpy(buf, src, kFabSize - 1);
            buf[kFabSize - 1] = 0;
            retP = buf;
            line += " -> \"" + std::string(src) + "\"";
        } else {
            retP = nullptr;
            line += " -> null";
        }
        retSet = true;
    } else if (labelIn(label, {"fiFgets"})) {
        char* buf = reinterpret_cast<char*>(argX(0));
        if (c.linePos < c.script->lines.size() && buf) {
            const char* src = c.script->lines[c.linePos++];
            std::strcpy(buf, src);
            retP = buf;
            line += " -> \"" + std::string(src) + "\"";
        } else {
            retP = nullptr;
            line += " -> null";
        }
        retSet = true;
    } else if (labelIn(label, {"OpenFile", "fiFopen"})) {
        retP = pr.i < 0 ? nullptr : c.fabAt(91);
        retSet = true;
        line += " -> " + c.tagOf(retP);
    } else if (labelIn(label, {"GetModelInfo"})) {
        i32* id = reinterpret_cast<i32*>(argX(1));
        if (id) *id = static_cast<i32>(pr.i);
        retP = pr.fab >= 0 ? c.fabAt(pr.fab) : nullptr;
        retSet = true;
        line += " id=" + std::to_string(pr.i);
    } else if (labelIn(label, {"RwStreamReadInt32"})) {
        i32* dst = reinterpret_cast<i32*>(argX(1));
        if (dst) *dst = static_cast<i32>(pr.i);
        retI = 4;
    } else if (labelIn(label, {"RwStreamRead"})) {
        u8* dst = reinterpret_cast<u8*>(argX(1));
        u32 n = static_cast<u32>(argX(2));
        if (dst) {
            for (u32 i = 0; i < n; ++i)
                dst[i] = static_cast<u8>((i * 37 + 11) & 0xFF);
        }
        retI = n;
    } else if (labelIn(label, {"RwV3dNormalize"})) {
        float* out = reinterpret_cast<float*>(argX(0));
        const float* in =
            reinterpret_cast<const float*>(argX(1));
        if (out && in) {
            float m = std::sqrt(in[0] * in[0] + in[1] * in[1] +
                                in[2] * in[2]);
            if (m > 0) {
                out[0] = in[0] / m;
                out[1] = in[1] / m;
                out[2] = in[2] / m;
            }
        }
        retP = out;
        retSet = true;
    } else if (labelIn(label, {"Normalise"})) {
        float* v = reinterpret_cast<float*>(argX(0));
        if (v) {
            float m = std::sqrt(v[0] * v[0] + v[1] * v[1] +
                                v[2] * v[2]);
            if (m > 0) {
                v[0] /= m;
                v[1] /= m;
                v[2] /= m;
            }
        }
    } else if (labelIn(label, {"CrossProduct"})) {
        const float* a =
            reinterpret_cast<const float*>(argX(0));
        const float* b =
            reinterpret_cast<const float*>(argX(1));
        float* out = reinterpret_cast<float*>(r->x[8]);
        if (out && a && b) {
            out[0] = a[1] * b[2] - a[2] * b[1];
            out[1] = a[2] * b[0] - a[0] * b[2];
            out[2] = a[0] * b[1] - a[1] * b[0];
        }
    } else if (labelIn(label, {"operator*"})) {
        const float* m =
            reinterpret_cast<const float*>(argX(0));
        const float* v =
            reinterpret_cast<const float*>(argX(1));
        float* out = reinterpret_cast<float*>(r->x[8]);
        if (out && m && v) {
            out[0] = m[0] * v[0] + m[4] * v[1] + m[8] * v[2] +
                     m[12];
            out[1] = m[1] * v[0] + m[5] * v[1] + m[9] * v[2] +
                     m[13];
            out[2] = m[2] * v[0] + m[6] * v[1] + m[10] * v[2] +
                     m[14];
        }
    } else if (labelIn(label, {"FindPlayerCoors",
                               "FindPlayerCentreOfWorld",
                               "GetBoundCentre"})) {
        float* out = reinterpret_cast<float*>(r->x[8]);
        if (out) {
            // preset fab menunjuk vec seed; default (10,20,30)
            if (pr.fab >= 0) {
                const float* v =
                    static_cast<const float*>(c.fabAt(pr.fab));
                out[0] = v[0];
                out[1] = v[1];
                out[2] = v[2];
            } else {
                out[0] = 10.0f;
                out[1] = 20.0f;
                out[2] = 30.0f;
            }
        }
        line += " -> " + (out ? fmtVec(out) : std::string("?"));
    } else if (labelIn(label, {"FindObjectsKindaColliding"})) {
        i16* count = reinterpret_cast<i16*>(argX(3));
        void** ents = reinterpret_cast<void**>(argX(5));
        i32 n = static_cast<i32>(pr.i);
        if (count) *count = static_cast<i16>(n);
        if (ents && pr.fab >= 0 && n > 0) ents[0] = c.fabAt(pr.fab);
        retI = n;
    } else if (labelIn(label, {"ProcessVerticalLine",
                               "ProcessLineOfSight"})) {
        // colpoint arg int-seq 2 (w f p p...): z = preset f
        float* col = reinterpret_cast<float*>(argX(2));
        void** ent = reinterpret_cast<void**>(argX(3));
        if (col) {
            col[0] = 0;
            col[1] = 0;
            col[2] = pr.f;
        }
        if (ent) *ent = pr.fab >= 0 ? c.fabAt(pr.fab) : nullptr;
        retI = pr.i;
    } else if (labelIn(label, {"ProcessLineSphere"})) {
        float* col = reinterpret_cast<float*>(argX(2));
        float* dist = reinterpret_cast<float*>(argX(3));
        if (col) {
            col[0] = pr.f;
            col[1] = pr.f;
            col[2] = pr.f;
        }
        if (dist) *dist = pr.f;
        retI = pr.i;
    } else if (labelIn(label, {"IsStoredPolyStillValidVerticalLine"})) {
        float* col = reinterpret_cast<float*>(argX(2));
        if (col) col[2] = pr.f;
        retI = pr.i;
    } else if (labelIn(label, {"DoPathSearch"})) {
        // spec puvivppiFfpfbibb: nodes* int-seq 4, count* 5
        i32* nodes = reinterpret_cast<i32*>(argX(4));
        i16* count = reinterpret_cast<i16*>(argX(5));
        i32 n = static_cast<i32>(pr.i);
        if (count) *count = static_cast<i16>(n);
        if (nodes) {
            for (i32 i = 0; i < n && i < 32; ++i)
                nodes[i] = (1 << 16) | (100 + i);
        }
    } else if (labelIn(label, {"Find2NodesForCarCreation"})) {
        i32* a = reinterpret_cast<i32*>(argX(1));
        i32* b = reinterpret_cast<i32*>(argX(2));
        if (a) *a = static_cast<i32>(pr.i);
        if (b) *b = static_cast<i32>(pr.i) + 1;
    } else if (labelIn(label, {"DistToLine",
                               "DistToMathematicalLine"})) {
        // Semantik asli: jarak titik ke garis.
        const float* p =
            reinterpret_cast<const float*>(argX(0));
        const float* a =
            reinterpret_cast<const float*>(argX(1));
        const float* b =
            reinterpret_cast<const float*>(argX(2));
        if (p && a && b && pr.f == 0.0f) {
            float ab[3] = {b[0] - a[0], b[1] - a[1],
                           b[2] - a[2]};
            float ap[3] = {p[0] - a[0], p[1] - a[1],
                           p[2] - a[2]};
            float cx = ab[1] * ap[2] - ab[2] * ap[1];
            float cy = ab[2] * ap[0] - ab[0] * ap[2];
            float cz = ab[0] * ap[1] - ab[1] * ap[0];
            float lab = std::sqrt(ab[0] * ab[0] + ab[1] * ab[1] +
                                  ab[2] * ab[2]);
            retF = lab > 0 ? std::sqrt(cx * cx + cy * cy +
                                       cz * cz) /
                                 lab
                           : 0.0f;
        } else {
            retF = pr.f;
        }
    } else if (labelIn(label, {"DistAlongLine2D"})) {
        retF = pr.f;
    } else if (labelIn(label, {"AllocateMatrix"})) {
        void* veh = reinterpret_cast<void*>(argX(0));
        if (veh) at<void*>(veh, 0x18) = c.fabAt(80);
    } else if (labelIn(label, {"UpdateMatrix"})) {
        // this=transform, arg matrix: salin pos
        const float* t =
            reinterpret_cast<const float*>(argX(0));
        float* m = reinterpret_cast<float*>(argX(1));
        if (t && m) {
            m[12] = t[0];
            m[13] = t[1];
            m[14] = t[2];
        }
    } else if (labelIn(label, {"WeaveForPed", "WeaveForObject",
                               "WeaveForOtherCar"})) {
        float* left = reinterpret_cast<float*>(argX(2));
        float* right = reinterpret_cast<float*>(argX(3));
        if (left && pr.f != 0) *left = pr.f;
        if (right && pr.i != 0)
            *right = static_cast<float>(pr.i);
    } else if (labelIn(label, {"psPathnameCreate"})) {
        const char* src =
            reinterpret_cast<const char*>(argX(0));
        char* buf = static_cast<char*>(c.fabAt(92));
        if (src) std::strcpy(buf, src);
        retP = buf;
        retSet = true;
    } else if (labelIn(label, {"RwFrameGetLTM"})) {
        retP = pr.fab >= 0 ? c.fabAt(pr.fab) : c.fabAt(81);
        retSet = true;
        line += " -> " + c.tagOf(retP);
    } else if (labelIn(label, {"RwOsGetFileInterface"})) {
        retP = pr.i < 0 ? nullptr : c.fabAt(82);
        retSet = true;
    } else if (labelIn(label, {"psGetMemoryFunctions"})) {
        retP = c.fabAt(83);
        retSet = true;

    } else if (labelIn(label, {"OS_FileOpen"})) {
        void** out = reinterpret_cast<void**>(argX(1));
        if (out) *out = pr.i < 0 ? nullptr : c.fabAt(93);
        line += " handle=" + c.tagOf(out ? *out : nullptr);
    } else if (labelIn(label, {"CalcCurvePoint"})) {
        const float* a = reinterpret_cast<const float*>(argX(0));
        const float* b = reinterpret_cast<const float*>(argX(2));
        float* out = reinterpret_cast<float*>(argX(5));
        float* tan = reinterpret_cast<float*>(argX(6));
        if (a && b && out) {
            out[0] = (a[0] + b[0]) * 0.5f;
            out[1] = (a[1] + b[1]) * 0.5f;
            out[2] = (a[2] + b[2]) * 0.5f + pr.f;
        }
        if (a && b && tan) {
            tan[0] = b[0] - a[0];
            tan[1] = b[1] - a[1];
            tan[2] = b[2] - a[2];
        }
        if (out) line += " out=" + fmtVec(out);
    } else if (labelIn(label, {"GetWaterLevel"})) {
        float* lvl = reinterpret_cast<float*>(argX(0));
        float* vec = reinterpret_cast<float*>(argX(2));
        if (lvl) *lvl = pr.f;
        if (vec) { vec[0] = pr.f; vec[1] = pr.f + 1; vec[2] = pr.f + 2; }
    } else if (labelIn(label, {"ChooseVehicleColour"})) {
        for (int i = 1; i <= 4; ++i) {
            u8* p = reinterpret_cast<u8*>(argX(i));
            if (p) *p = static_cast<u8>(10 * i + 1);
        }
    } else if (labelIn(label, {"GetZoneInfo"})) {
        void** out = reinterpret_cast<void**>(argX(1));
        if (out) *out = pr.fab >= 0 ? c.fabAt(pr.fab) : nullptr;
    } else if (labelIn(label, {"FindPlayerSpeed"})) {
        float* out = reinterpret_cast<float*>(r->x[8]);
        if (out) {
            if (pr.fab >= 0) {
                const float* v = static_cast<const float*>(c.fabAt(pr.fab));
                out[0] = v[0]; out[1] = v[1]; out[2] = v[2];
            } else { out[0] = 0; out[1] = 5; out[2] = 0; }
        }
        line += " -> " + (out ? fmtVec(out) : std::string("?"));
    } else if (std::strstr(label, "C1") == nullptr &&
               (std::strstr(def.mangled, "C1E") ||
                std::strstr(def.mangled, "C2E"))) {
        // ctor kendaraan/event/task: seed field dasar di this.
        void* self = reinterpret_cast<void*>(argX(0));
        if (self) {
            i32 model = static_cast<i32>(argX(1));
            if (model > 0 && model < 2000)
                at<i16>(self, 0x32) = static_cast<i16>(model);
            at<u8>(self, 0x5A) = 0xAB;
            at<u8>(self, 0x800) = 0x05;
            at<i32>(self, 0x684) = -99;
            if (pr.fab >= 0) {
                // fab menunjuk template field (vehType dll)
                const char* t =
                    static_cast<const char*>(c.fabAt(pr.fab));
                at<i32>(self, 0x734) = atc<i32>(t, 0x734);
                at<i32>(self, 0x738) = atc<i32>(t, 0x738);
                at<void*>(self, 0x18) = atc<void*>(t, 0x18);
                at<float>(self, 0x08) = atc<float>(t, 0x08);
                at<float>(self, 0x0C) = atc<float>(t, 0x0C);
                at<float>(self, 0x10) = atc<float>(t, 0x10);
            }
        }
    } else if (labelIn(label, {"CVehicle_operator_new",
                               "CTask_operator_new"}) ||
               std::strstr(def.mangled, "nwEm")) {
        if (pr.i < 0) {
            retP = nullptr;
        } else if (pr.fab >= 0) {
            retP = c.fabAt(pr.fab);
            std::memset(retP, 0, 0xD00);
        } else {
            retP = c.arenaAlloc(0xD00);
        }
        retSet = true;
        line += " -> " + c.tagOf(retP);
    }
    // Return regs.
    if (def.ret == 'i') {
        r->x[0] = static_cast<u64>(retI);
        line += " -> " + std::to_string(retI);
    } else if (def.ret == 'p') {
        if (!retSet && pr.fab >= 0) retP = c.fabAt(pr.fab);
        r->x[0] = reinterpret_cast<u64>(retP);
        if (line.find(" -> ") == std::string::npos)
            line += " -> " + c.tagOf(retP);
    } else if (def.ret == 'f') {
        double d;
        u64 bits = 0;
        std::memcpy(&bits, &retF, 4);
        std::memcpy(&d, &bits, 8);
        r->d[0] = d;
        line += " -> " + fmtF(retF);
    } else if (def.ret == 'v') {
        float* out = reinterpret_cast<float*>(r->x[8]);
        if (out) line += " = " + fmtVec(out);
    }
    c.logLine(line);
    // Hook mutasi/reentransi sesudah log, sebelum return.
    const Script& sc = *c.script;
    if (sc.mutate.fn && labelIs(label, sc.mutate.label) &&
        occ == sc.mutate.occurrence) {
        c.logLine("[mutasi]");
        sc.mutate.fn(c, const_cast<Script&>(sc));
    }
    if (sc.reenter.fn && labelIs(label, sc.reenter.label) &&
        occ == sc.reenter.occurrence && c.depth == 0) {
        c.logLine("[reentransi]");
        ++c.depth;
        sc.reenter.fn(c, const_cast<Script&>(sc));
        --c.depth;
        c.logLine("[/reentransi]");
    }
}

namespace {

// Setup: resolve claim fn + global + patch sink GOT kedua DSO.
// Gagal eksplisit (check false) bila asumsi tidak cocok.
bool setupCase(Case& c, const char* mangled, u32 origAddr,
               const char* revName) {
    if (!c.ctx.pairAt<void*>(origAddr, revName, c.fn[0],
                             c.fn[1])) {
        c.ctx.check(false, "claim fn tidak resolve");
        return false;
    }
    if (!c.fn[0] || !c.fn[1]) {
        c.ctx.check(false, "claim fn tidak resolve");
        return false;
    }
    c.base[0] = dsoBase(c.fn[0]);
    c.base[1] = dsoBase(c.fn[1]);
    if (reinterpret_cast<uintptr_t>(c.fn[0]) !=
        c.base[0] + origAddr) {
        c.ctx.check(false, "orig fn != base+ledger addr");
        return false;
    }
    (void)mangled;
    for (int s = 0; s < 2; ++s) {
        c.fab[s] = static_cast<char*>(
            std::calloc(kMaxFab, kFabSize));
        c.arena[s] = static_cast<char*>(std::calloc(1, kArenaSize));
        if (!c.fab[s] || !c.arena[s]) {
            c.ctx.check(false, "calloc fab gagal");
            return false;
        }
        for (int i = 0; i < kMaxFab; ++i) {
            char buf[32];
            std::snprintf(buf, sizeof buf, "fab%d", i);
            c.tags[s].push_back(
                {c.fab[s] + static_cast<size_t>(i) * kFabSize,
                 buf});
        }
    }
    // Global storage.
    for (int i = 0; i < kGlobCount; ++i) {
        const GlobDef& g = kGlobs[i];
        void* orig = reinterpret_cast<void*>(c.base[0] +
                                             g.origAddr);
        void* rev = c.ctx.revNamed<void*>(g.revName);
        if (!rev && !g.revOptional) {
            c.ctx.check(
                false,
                (std::string("rev global tidak resolve: ") +
                 g.key + " (" + g.revName + ")")
                    .c_str());
            std::fprintf(stderr, "global hilang: %s (%s)\n",
                         g.key, g.revName);
            return false;
        }
        c.globs[0].push_back({&g, orig});
        c.globs[1].push_back({&g, rev});
        if (g.got && rev) {
            // Slot GOT orig menunjuk orig storage; slot rev_
            // di libdtrev menunjuk rev storage.
            for (void** slot : findGotSlots(c.base[0], g.key)) {
                if (*slot != orig) {
                    c.ctx.check(false,
                                "GOT orig global tidak cocok");
                    std::fprintf(stderr, "got orig %s\n", g.key);
                    return false;
                }
            }
            std::string revGot = std::string("rev_") + g.key;
            for (void** slot :
                 findGotSlots(c.base[1], revGot.c_str())) {
                if (*slot != rev) {
                    c.ctx.check(false,
                                "GOT rev global tidak cocok");
                    std::fprintf(stderr, "got rev %s\n", g.key);
                    return false;
                }
            }
        }
    }
    // Patch sink GOT kedua DSO (plain + rev_ di libdtrev).
    for (int i = 0; i < kSinkCount; ++i) {
        const SinkDef& def = kSinks[i];
        if (!def.mangled[0]) continue;
        void* tramp = trampFor(i);
        std::vector<void**> slots0 =
            findGotSlots(c.base[0], def.mangled);
        std::vector<void**> slots1 =
            findGotSlots(c.base[1], def.mangled);
        std::string revName = std::string("rev_") + def.mangled;
        auto slots1r = findGotSlots(c.base[1], revName.c_str());
        slots1.insert(slots1.end(), slots1r.begin(),
                      slots1r.end());
        // batch37: sink tanpa slot GOT rev (direct/inline
        // di libdtrev; TERAMATI reloc audit orig 1 / rev 0:
        // 10 sink: 7 batch2 + FewerCars, SetRandomDamage, FindPoliceBikeMissionForWantedLevel) sebelumnya hanya orig yang direkam
        // sedangkan rev menjalankan badan asli = asimetri
        // log/preset (preset FindX/Y/Link dkk hanya
        // berlaku orig). Skip patch kedua sisi: badan
        // asli simetris, sink seberangnya tetap direkam.
        // Tidak ada want untuk label sink ini.
        if (slots1.empty() && !slots0.empty()) continue;
        if (def.origAddr && slots0.empty()) {
            // Sink mungkin tidak dirujuk orig claim ini; hanya
            // gagal bila dirujuk rev tapi tidak orig? Tetap
            // catat: patch yang ada saja. Setup eksplisit di
            // log kasus via want.
        }
        for (void** slot : slots0) {
            if (def.origAddr &&
                *slot != reinterpret_cast<void*>(c.base[0] +
                                                 def.origAddr)) {
                c.ctx.check(false, "GOT orig sink tidak cocok");
                std::fprintf(stderr, "sink got %s\n", def.label);
                return false;
            }
            c.patched.push_back({slot, *slot});
            if (!patchSlot(slot, tramp)) return false;
        }
        // Dedupe slot rev.
        std::sort(slots1.begin(), slots1.end());
        slots1.erase(std::unique(slots1.begin(), slots1.end()),
                     slots1.end());
        for (void** slot : slots1) {
            c.patched.push_back({slot, *slot});
            if (!patchSlot(slot, tramp)) return false;
        }
    }
    g_case = &c;
    return true;
}

void teardownCase(Case& c) {
    for (auto& kv : c.patched) patchSlot(kv.first, kv.second);
    c.patched.clear();
    for (int s = 0; s < 2; ++s) {
        std::free(c.fab[s]);
        std::free(c.arena[s]);
    }
    g_case = nullptr;
}

// Simpan/pulihkan semua global terdaftar.
struct GlobSave {
    std::vector<std::vector<char>> data[2];
    void save(Case& c) {
        for (int s = 0; s < 2; ++s)
            for (auto& kv : c.globs[s]) {
                std::vector<char> buf(kv.first->size);
                if (kv.second && !kv.first->keep)
                    std::memcpy(buf.data(), kv.second,
                                kv.first->size);
                data[s].push_back(std::move(buf));
            }
    }
    void restore(Case& c) {
        for (int s = 0; s < 2; ++s)
            for (size_t i = 0; i < c.globs[s].size(); ++i)
                if (c.globs[s][i].second &&
                    !c.globs[s][i].first->keep)
                    std::memcpy(c.globs[s][i].second,
                                data[s][i].data(),
                                c.globs[s][i].first->size);
    }
};

void runScripts(Case& c, std::vector<Script>& scripts) {
    GlobSave save;
    save.save(c);
    for (Script& sc : scripts) {
        std::vector<std::string> logs[2];
        for (int s = 0; s < 2; ++s) {
            save.restore(c);
            c.side = s;
            c.script = &sc;
            c.log = &logs[s];
            c.depth = 0;
            c.presetPos.clear();
            c.sinkCount.clear();
            c.linePos = 0;
            c.strtokSave = nullptr;
            c.arenaUsed[s] = 0;
            std::memset(c.fab[s], 0,
                        static_cast<size_t>(kMaxFab) * kFabSize);
            std::memset(c.arena[s], 0, kArenaSize);
            c.logLine(std::string("== ") + sc.name);
            if (c.seed) c.seed(c, sc);
            if (c.invoke) c.invoke(c, sc);
            if (c.snapshot) c.snapshot(c, sc);
        }
        c.log = nullptr;
        bool same = logs[0] == logs[1];
        if (!same) {
            std::fprintf(stderr, "skrip %s beda:\n", sc.name);
            size_t n = std::max(logs[0].size(), logs[1].size());
            for (size_t i = 0; i < n; ++i) {
                const char* a =
                    i < logs[0].size() ? logs[0][i].c_str() : "-";
                const char* b =
                    i < logs[1].size() ? logs[1][i].c_str() : "-";
                if (std::strcmp(a, b) != 0)
                    std::fprintf(stderr, "  orig: %s\n  rev : %s\n",
                                 a, b);
            }
        }
        c.ctx.check(same, "log orig vs rev identik");
        std::string joined;
        for (auto& l : logs[0]) joined += l + "\n";
        for (const char* w : sc.want)
            c.ctx.check(joined.find(w) != std::string::npos,
                        "want ada di log");
        for (const char* a : sc.absent)
            c.ctx.check(joined.find(a) == std::string::npos,
                        "absent tidak ada di log");
        if (sc.forbidAsing)
            c.ctx.check(joined.find("asing") ==
                            std::string::npos,
                        "tidak ada pointer asing");
    }
    save.restore(c);
}

// ---- helper seeding bersama ----
void seedVec(void* p, size_t off, float x, float y, float z) {
    at<float>(p, off) = x;
    at<float>(p, off + 4) = y;
    at<float>(p, off + 8) = z;
}
// Matrix identitas + pos; forward = +Y.
void seedMatrix(void* mat, float x, float y, float z) {
    std::memset(mat, 0, 0x50);
    at<float>(mat, 0x00) = 1;  // xx
    at<float>(mat, 0x14) = 1;  // yy
    at<float>(mat, 0x28) = 1;  // zz
    seedVec(mat, 0x30, x, y, z);
}
void seedEntity(Case& c, int fabIdx, int matIdx, float x,
                float y, float z) {
    void* e = c.fabAt(fabIdx);
    seedVec(e, 0x08, x, y, z);
    if (matIdx >= 0) {
        seedMatrix(c.fabAt(matIdx), x, y, z);
        at<void*>(e, 0x18) = c.fabAt(matIdx);
    }
}
// Vtable fab: slot delete/height/attach/anim/event.
void seedVtable(Case& c, int fabIdx) {
    void** vt = static_cast<void**>(c.fabAt(fabIdx));
    for (int i = 0; i < 80; ++i)
        vt[i] = trampLabel("vtDelete");
    vt[1] = trampLabel("vtDelete");
    vt[15] = trampLabel("vtAnimBlock");
    vt[54] = trampLabel("vtHeight");
    vt[0x1F0 / 8] = trampLabel("vtAttachTrailer");
}
void snapBytes(Case& c, const char* name, const void* p,
               size_t off, size_t n) {
    const u8* b = static_cast<const u8*>(p) + off;
    std::string s = std::string("snap ") + name + "=";
    char buf[8];
    for (size_t i = 0; i < n; ++i) {
        std::snprintf(buf, sizeof buf, "%02x", b[i]);
        s += buf;
    }
    c.logLine(s);
}
void snapI32(Case& c, const char* name, const void* p,
             size_t off) {
    c.logLine(std::string("snap ") + name + "=" +
              std::to_string(atc<i32>(p, off)));
}
void snapF32(Case& c, const char* name, const void* p,
             size_t off) {
    c.logLine(std::string("snap ") + name + "=" +
              fmtF(atc<float>(p, off)));
}
void snapPtr(Case& c, const char* name, const void* p,
             size_t off) {
    c.logLine(std::string("snap ") + name + "=" +
              c.tagOf(atc<void*>(p, off)));
}
void snapVec(Case& c, const char* name, const void* p,
             size_t off) {
    const float* v =
        reinterpret_cast<const float*>(
            static_cast<const char*>(p) + off);
    c.logLine(std::string("snap ") + name + "=" + fmtVec(v));
}

}  // namespace

namespace {

// ---------- CCarCtrl bersama ----------
void seedCarCtrl(Case& c, Script&) {
    // Timer
    at<u32>(c.glob("_ZN6CTimer22m_snTimeInMillisecondsE"), 0) =
        100000;
    at<u32>(c.glob("_ZN6CTimer30m_snPreviousTimeInMillisecondsE"),
            0) = 0;
    at<u32>(c.glob("_ZN6CTimer14m_FrameCounterE"), 0) = 3;
    at<float>(c.glob("_ZN6CTimer12ms_fTimeStepE"), 0) = 1.0f;
    at<u16>(c.glob("_ZN6CWorld19ms_nCurrentScanCodeE"), 0) = 10;
    at<i32>(c.glob("_ZN6CWorld13PlayerInFocusE"), 0) = 0;
    at<i32>(c.glob("SequenceElements"), 0) = 8;
    at<i32>(c.glob("SequenceRandomOffset"), 0) = 2;
    at<u8>(c.glob("bSequenceOtherWay"), 0) = 0;
    at<i32>(c.glob("_ZN8CCarCtrl20MaxNumberOfCarsInUseE"), 0) =
        12;
    at<u8>(c.glob("_ZN8CCarCtrl34bAllowEmergencyServicesToBe"
                  "CreatedE"),
           0) = 1;
    at<float>(c.glob("_ZN8CCarCtrl20CarDensityMultiplierE"), 0) =
        1.0f;
    at<i16>(c.glob("MI_GANG_SMOKE"), 0) = 0;
    at<i16>(c.glob("MI_ROADBLOCKFUCKEDCAR1"), 0) = 0;
    at<i16>(c.glob("MI_ROADBLOCKFUCKEDCAR2"), 0) = 0;
    at<i16>(c.glob("MI_ROADWORKBARRIER1"), 0) = 0;
    // ped player fab0, veh fab2, veh2 fab4, target fab6
    seedEntity(c, 0, 1, 10, 20, 30);
    at<void*>(c.fabAt(0), 0x538) = c.fabAt(51);
    at<void*>(c.fabAt(0), 0x540) = c.fabAt(33);
    at<void*>(c.fabAt(33), 0) = c.fabAt(32);  // wanted
    at<i32>(c.fabAt(32), 0x2C) = 0;           // wanted level
    seedVtable(c, 31);
    for (int v : {2, 4, 6}) {
        seedEntity(c, v, v + 1, 10 + v * 5, 20, 30);
        at<void*>(c.fabAt(v), 0) = c.fabAt(31);
        at<i16>(c.fabAt(v), 0x32) = 400;
        at<u8>(c.fabAt(v), 0x5A) = 0;
        // AutoPilot
        char* ap = static_cast<char*>(c.fabAt(v)) + 0x4C0;
        at<i32>(ap, 0x00) = (1 << 16) | 0;  // OldNode
        at<i32>(ap, 0x04) = (1 << 16) | 1;  // NewNode
        at<i32>(ap, 0x08) = (1 << 16) | 2;  // VeryOld
        at<i16>(ap, 0x14) = (1 << 10) | 0;  // OldLink
        at<i16>(ap, 0x16) = (1 << 10) | 1;  // NewLink
        at<i16>(ap, 0x18) = (1 << 10) | 2;
        at<float>(ap, 0x38) = 1.0f;  // SpeedMultiplier 0x4F8
        at<u8>(ap, 0x40) = 10;       // CruiseSpeed 0x500
        at<float>(ap, 0x44) = 1.0f;  // 0x504
        seedVec(c.fabAt(v), 0x51C, 200, 20, 30);
        at<void*>(c.fabAt(v), 0x550) = c.fabAt(6);
        at<void*>(c.fabAt(v), 0x5A0) = c.fabAt(0);
        at<u8>(c.fabAt(v), 0x610) = 1;
        at<i32>(c.fabAt(v), 0x734) = 0;
        at<i32>(c.fabAt(v), 0x738) = 0;
        seedVec(c.fabAt(v), 0x68, 0, 5, 0);  // move speed
    }
    // pool
    void* pool = c.fabAt(8);
    at<void*>(pool, 0) = c.fabAt(9);
    at<void*>(pool, 8) = c.fabAt(10);
    at<i32>(pool, 0x10) = 4;
    u8* flags = static_cast<u8*>(c.fabAt(10));
    for (int i = 0; i < 4; ++i) flags[i] = 0;
    // pool objects stride 0xC68: salin veh template ringkas
    for (int i = 0; i < 4; ++i) {
        char* o = static_cast<char*>(c.fabAt(9)) + i * 0xC68;
        seedVec(o, 0x08, 10 + i * 100, 20, 30);
        at<void*>(o, 0) = c.fabAt(31);
        at<i16>(o, 0x32) = 400;
        at<u8>(o, 0x610) = 1;
    }
    at<void*>(c.glob("_ZN6CPools15ms_pVehiclePoolE"), 0) = pool;
    // streaming loaded
    char* sinfo = static_cast<char*>(
        c.glob("_ZN10CStreaming16ms_aInfoForModelE"));
    std::memset(sinfo, 0, 20 * 720);
    for (int i = 0; i < 720; ++i) sinfo[i * 20 + 0x10] = 1;
    // model infos
    void** ptrs = static_cast<void**>(
        c.glob("_ZN10CModelInfo16ms_modelInfoPtrsE"));
    for (int i = 0; i < 720; ++i) ptrs[i] = nullptr;
    for (int m = 400; m < 650; ++m) {
        char* mi = static_cast<char*>(c.fabAt(55)) +
                   (m - 400) * 0x80;
        std::memset(mi, 0, 0x80);
        at<void*>(mi, 0x30) = c.fabAt(12);
        at<void*>(mi, 0) = c.fabAt(31);
        ptrs[m] = mi;
    }
    at<float>(c.fabAt(12), 0x24) = 2.5f;
    at<float>(c.fabAt(12), 0x0C) = 1.0f;
    at<float>(c.fabAt(12), 0x10) = 2.0f;
    at<float>(c.fabAt(12), 0x04) = -2.0f;
    // ThePaths region 1 graph
    char* tp = static_cast<char*>(c.glob("ThePaths"));
    std::memset(tp, 0, 0x4CA8);
    at<void*>(tp, 0x1008 + 8) = c.fabAt(23);
    at<void*>(tp, 0x1248 + 8) = c.fabAt(24);
    at<void*>(tp, 0x1488 + 8) = c.fabAt(25);
    at<void*>(tp, 0x16C8 + 8) = c.fabAt(27);
    at<void*>(tp, 0x1908 + 8) = c.fabAt(28);
    at<void*>(tp, 0x1B48 + 8) = c.fabAt(26);
    at<i32>(tp, 0x1FC8 + 4) = 8;
    at<i32>(tp, 0x20E8 + 4) = 8;
    at<i32>(tp, 0x2328 + 4) = 8;
    at<i32>(tp, 0x2448 + 4) = 16;
    for (int i = 0; i < 8; ++i) {
        char* n = static_cast<char*>(c.fabAt(23)) + i * 0x28;
        at<i16>(n, 0x10) = static_cast<i16>(i * 80 * 8);
        at<i16>(n, 0x12) = static_cast<i16>((i % 3) * 40 * 8);
        at<i16>(n, 0x14) = 0;
        at<i16>(n, 0x18) = static_cast<i16>(i * 2);
        at<u16>(n, 0x1A) = 1;
        at<u16>(n, 0x1C) = static_cast<u16>(i);
        at<u8>(n, 0x1E) = 4;
        at<u8>(n, 0x20) = 2;              // numAdj
        at<u8>(n, 0x21) = static_cast<u8>(1 << 4);  // speed1
        at<u8>(n, 0x22) = 3;              // density
        i32* adj = static_cast<i32*>(c.fabAt(25));
        adj[i * 2] = (1 << 16) | ((i + 1) % 8);
        adj[i * 2 + 1] = (1 << 16) | ((i + 2) % 8);
        i16* adjL = static_cast<i16*>(c.fabAt(26));
        adjL[i * 2] = static_cast<i16>((1 << 10) | i);
        adjL[i * 2 + 1] = static_cast<i16>((1 << 10) | ((i + 1) % 8));
        char* lk = static_cast<char*>(c.fabAt(24)) + i * 0xE;
        at<i16>(lk, 0) = static_cast<i16>(i * 80 * 8);
        at<i16>(lk, 2) = static_cast<i16>((i % 3) * 40 * 8);
        at<u16>(lk, 4) = 1;
        at<u16>(lk, 6) = static_cast<u16>(i);
        at<i16>(lk, 8) = 0;
        at<i16>(lk, 9) = 127;
        at<u8>(lk, 0xA) = 4;
        at<u8>(lk, 0xB) = static_cast<u8>(1 | (1 << 3));
    }
    // repeat sectors: list node fab50 -> ped fab0 / veh fab4
    char* sectors = static_cast<char*>(
        c.glob("_ZN6CWorld17ms_aRepeatSectorsE"));
    std::memset(sectors, 0, 256 * 0x18);
    auto sectorIdx = [](float x, float y) {
        auto cl = [](float v) {
            int s = static_cast<int>(std::floor(v / 50.0f + 60));
            return s < 0 ? 0 : s > 119 ? 119 : s;
        };
        return ((cl(y) & 15) << 4) | (cl(x) & 15);
    };
    int si = sectorIdx(20, 20);
    void** node = static_cast<void**>(c.fabAt(50));
    node[0] = c.fabAt(0);
    node[1] = nullptr;
    void** node2 = reinterpret_cast<void**>(
        static_cast<char*>(c.fabAt(50)) + 0x40);
    node2[0] = c.fabAt(4);
    node2[1] = nullptr;
    at<void*>(sectors + si * 0x18, 8) = node;    // peds
    at<void*>(sectors + si * 0x18, 0) = node2;   // cars
    at<void*>(sectors + si * 0x18, 0x10) = node2;  // objects
    // TheCamera pos
    seedMatrix(c.fabAt(15), 10, 20, 30);
    at<void*>(c.glob("TheCamera"), 0x18) = c.fabAt(15);
    seedVec(c.glob("TheCamera"), 0x08, 10, 20, 30);
    // playback
    void** pb = static_cast<void**>(
        c.glob("_ZN17CVehicleRecording15pPlaybackBufferE"));
    pb[0] = c.fabAt(38);
    char* frame = static_cast<char*>(c.fabAt(38));
    at<float>(frame, 0x14) = 200;
    at<float>(frame, 0x18) = 20;
    at<float>(frame, 0x1C) = 30;
    // GenCoors statics
    at<i32>(c.glob("StoredNearestNode"), 0) = (1 << 16) | 0;
    at<i32>(c.glob("StoredSecondNearestNode"), 0) = (1 << 16) | 1;
    at<i32>(c.glob("StoredNearestNodeIncl"), 0) = (1 << 16) | 0;
    at<i32>(c.glob("StoredSecondNearestNodeIncl"), 0) =
        (1 << 16) | 1;
    for (const char* g :
         {"guardStoredNearestNode", "guardStoredSecondNearestNode",
          "guardStoredNearestNodeIncl",
          "guardStoredSecondNearestNodeIncl", "guardUpdateCoors"})
        if (void* gp = c.glob(g))  // guard rev tidak ada
            at<u8>(gp, 0) = 1;
    at<float>(c.glob("UpdateCoors.x"), 0) = 0;
    at<float>(c.glob("UpdateCoors.y"), 0) = 0;
    if (void* zp = c.glob("UpdateCoors.z"))  // orig saja
        at<float>(zp, 0) = 0;
    at<u32>(c.glob("lastUpdateTime"), 0) = 0;
    // template ctor
    void* t = c.fabAt(43);
    seedMatrix(c.fabAt(47), 10, 20, 30);
    at<void*>(t, 0x18) = c.fabAt(47);
    seedVec(t, 0x08, 10, 20, 30);
    // accident/fire
    at<void*>(c.fabAt(34), 0x10) = c.fabAt(0);
    at<float>(c.fabAt(35), 0x10) = 15;
}

void snapCarCtrl(Case& c, Script&) {
    void* veh = c.fabAt(2);
    snapVec(c, "vehPos", veh, 0x08);
    snapBytes(c, "apNodes", veh, 0x4C0, 12);
    snapBytes(c, "apLinks", veh, 0x4D4, 6);
    snapBytes(c, "apMode", veh, 0x4E9, 4);
    snapF32(c, "steer", veh, 0x600);
    snapI32(c, "numRandom",
            c.glob("_ZN8CCarCtrl13NumRandomCarsE"), 0);
    snapI32(c, "numLaw",
            c.glob("_ZN8CCarCtrl18NumLawEnforcerCarsE"), 0);
    snapI32(c, "numAmb",
            c.glob("_ZN8CCarCtrl19NumAmbulancesOnDutyE"), 0);
    snapI32(c, "numFire",
            c.glob("_ZN8CCarCtrl19NumFireTrucksOnDutyE"), 0);
    snapBytes(c, "out", c.fabAt(40), 0, 32);
}

Script carBase(const char* name) {
    Script sc;
    sc.name = name;
    sc.presets = {
        {"rand", {{1000, 0, -1}, {2000, 0, -1}, {3000, 0, -1},
                  {4000, 0, -1}, {5000, 0, -1}, {6000, 0, -1},
                  {7000, 0, -1}, {8000, 0, -1}}},
        {"FindPlayerPed", {{0, 0, 0}}},
        {"FindPlayerVehicle", {{0, 0, 4}}},
        {"FindPlayerEntity", {{0, 0, 6}}},
        {"FindPlayerWanted", {{0, 0, 32}}},
        {"GetAccidentManager", {{0, 0, 34}}},
        {"CVehicle_operator_new", {{0, 0, 4}, {0, 0, 46}}},
        {"CTask_operator_new", {{0, 0, 36}}},
        {"CAutomobile", {{0, 0, 43}}},
        {"CMonsterTruck", {{0, 0, 43}}},
        {"CQuadBike", {{0, 0, 43}}},
        {"CHeli", {{0, 0, 43}}},
        {"CPlane", {{0, 0, 43}}},
        {"CBoat", {{0, 0, 43}}},
        {"CBike", {{0, 0, 43}}},
        {"CBmx", {{0, 0, 43}}},
        {"CTrailer", {{0, 0, 43}}},
        {"CTrain", {{0, 0, 43}}},
        {"vtHeight", {{0, 1.5f, -1}}},
        {"ProcessVerticalLine", {{1, 30.0f, -1}}},
        {"ProcessLineOfSight", {{0, 0, -1}}},
        {"FindObjectsKindaColliding", {{0, 0, -1}}},
        {"IsSphereVisible", {{1, 0, -1}}},
        {"GetIsOnScreen", {{1, 0, -1}}},
        {"CanBeDeleted", {{1, 0, -1}}},
        {"IsLawEnforcementVehicle", {{0, 0, -1}}},
        {"OneWayLaneOffset", {{0, 2.0f, -1}}},
        {"CalcSpeedScaleFactor", {{0, 1.0f, -1}}},
        {"FindNodeClosestToCoorsFavourDirection",
         {{(1 << 16) | 3, 0, -1}}},
        {"Find2NodesForCarCreation", {{(1 << 16) | 0, 0, -1}}},
        {"DoPathSearch", {{3, 0, -1}}},
        {"SetupPassenger", {{0, 0, 54}}},
        {"SetUpDriver", {{0, 0, 53}}},
        {"GetAnimationBlockIndex", {{-1, 0, -1}}},
        {"IsCarModel", {{1, 0, -1}}},
        {"StreamAmbulanceAndMedic", {{1, 0, -1}}},
        {"StreamFireEngineAndFireman", {{1, 0, -1}}},
        {"GetDefaultAmbulanceModel", {{416, 0, -1}}},
        {"GetDefaultFireEngineModel", {{407, 0, -1}}},
        {"GetDefaultCopCarModel", {{596, 0, -1}}},
        {"ComputeNoOfFreeAccidents", {{1, 0, -1}}},
        {"GetNearestFreeAccident", {{0, 0, 34}}},
        {"CFireManager_GetNumOfNonScriptFires", {{1, 0, -1}}},
        {"FindNearestFire", {{0, 0, 35}}},
        {"GangWarFightingGoingOn", {{0, 0, -1}}},
        {"ShouldCarStopForLight", {{0, 0, -1}}},
        {"ShouldCarStopForBridge", {{0, 0, -1}}},
        {"CarHasReasonToStop", {{0, 0, -1}}},
        {"FindXRegionForCoors", {{1, 0, -1}}},
        {"FindYRegionForCoors", {{1, 0, -1}}},
        {"FindXCoorsForRegion", {{0, 0.0f, -1}}},
        {"FindYCoorsForRegion", {{0, 0.0f, -1}}},
        {"FindLinkBetweenNodes", {{(1 << 10) | 1, 0, -1}}},
        {"__cxa_guard_acquire", {{1, 0, -1}}},
    };
    return sc;
}

using InvokeFn = void (*)(Case&, Script&);
void* vehOf(Case& c) { return c.fabAt(2); }
float* outF(Case& c, int i) {
    return static_cast<float*>(c.fabAt(40)) + i;
}

}  // namespace

namespace {
void steerInvoke(Case& c, Script&) {
    *outF(c, 0) = 0; *outF(c, 1) = 0; *outF(c, 2) = 0;
    bool hand = false;
    auto fn = reinterpret_cast<void (*)(void*, float*, float*,
                                        float*, bool*)>(
        c.fn[c.side]);
    fn(vehOf(c), outF(c, 0), outF(c, 1), outF(c, 2), &hand);
    c.logLine("steer=" + fmtF(*outF(c, 0)) +
              " gas=" + fmtF(*outF(c, 1)) +
              " brake=" + fmtF(*outF(c, 2)) +
              " hand=" + std::to_string(hand));
}
}  // namespace


namespace {

// ---- seeding tambahan batch3 di atas seedCarCtrl batch2 ----
void seedCar3(Case& c, Script& sc) {
    seedCarCtrl(c, sc);
    at<i32>(c.glob("_ZN8CCarCtrl13NumRandomCarsE"), 0) = 0;
    at<i32>(c.glob("_ZN8CCarCtrl18NumLawEnforcerCarsE"), 0) = 0;
    at<i32>(c.glob("_ZN8CCarCtrl14NumMissionCarsE"), 0) = 0;
    at<i32>(c.glob("_ZN8CCarCtrl13NumParkedCarsE"), 0) = 0;
    at<i32>(c.glob("_ZN8CCarCtrl20NumPermanentVehiclesE"), 0) = 0;
    at<i32>(c.glob("_ZN8CCarCtrl19NumAmbulancesOnDutyE"), 0) = 0;
    at<i32>(c.glob("_ZN8CCarCtrl19NumFireTrucksOnDutyE"), 0) = 0;
    at<float>(c.glob("_ZN8CCarCtrl29TimeNextMadDriverChaseCreatedE"),
              0) = 500.0f;
    at<u8>(c.glob("_ZN8CCarCtrl22CountDownToCarsAtStartE"), 0) = 0;
    at<u8>(c.glob("_ZN8CCarCtrl26bCarsGeneratedAroundCameraE"), 0) = 0;
    at<i32>(c.glob("_ZN8CCarCtrl14MiamiViceCycleE"), 0) = 0;
    at<u32>(c.glob("_ZN8CCarCtrl26LastTimeMiamiViceGeneratedE"), 0) = 0;
    at<u32>(c.glob("_ZN8CCarCtrl26LastTimeLawEnforcerCreatedE"), 0) = 0;
    at<u8>(c.glob("_ZN8CCarCtrl18bCarIsBeingCreatedE"), 0) = 0;
    at<u8>(c.glob("_ZN17CTheCarGenerators34GenerateEvenIfPlayerIs"
                  "CloseCounterE"),
           0) = 0;
    at<u8>(c.glob("_ZN12CCutsceneMgr10ms_runningE"), 0) = 0;
    at<i32>(c.glob("_ZN5CGame8currAreaE"), 0) = 0;
    // PopCycle: jalur other-car saja secara default.
    at<float>(c.glob("_ZN9CPopCycle17m_NumDealers_CarsE"), 0) = 0.0f;
    at<float>(c.glob("_ZN9CPopCycle15m_NumGangs_CarsE"), 0) = 0.0f;
    at<float>(c.glob("_ZN9CPopCycle14m_NumCops_CarsE"), 0) = 0.0f;
    at<float>(c.glob("_ZN9CPopCycle15m_NumOther_CarsE"), 0) = 10.0f;
    std::memset(c.fabAt(44), 0, 0x40);
    at<u8>(c.fabAt(44), 0) = 5;  // gang counts zona
    at<u8>(c.fabAt(44), 1) = 3;
    at<void*>(c.glob("_ZN9CPopCycle15m_pCurrZoneInfoE"), 0) =
        c.fabAt(44);
    std::memset(c.glob("_ZN6CCheat15m_aCheatsActiveE"), 0, 0x80);
    at<i32>(c.glob("_ZN11CTheScripts19ForceRandomCarModelE"), 0) = -1;
    at<u8>(c.glob("_ZN11CPopulation30m_bDontCreateRandomGangMembersE"),
           0) = 0;
    at<u8>(c.glob("_ZN11CPopulation23m_bDontCreateRandomCopsE"), 0) = 0;
    // Loaded car groups + car groups: member 400 semua.
    for (const char* g :
         {"_ZN11CPopulation23m_AppropriateLoadedCarsE",
          "_ZN11CPopulation25m_InAppropriateLoadedCarsE",
          "_ZN11CPopulation13m_LoadedBoatsE"}) {
        i16* m = static_cast<i16*>(c.glob(g));
        for (int i = 0; i < 23; ++i) m[i] = 400;
    }
    {
        i16* m = static_cast<i16*>(
            c.glob("_ZN11CPopulation16m_LoadedGangCarsE"));
        for (int i = 0; i < 10 * 23; ++i) m[i] = 401;
        i16* cg = static_cast<i16*>(
            c.glob("_ZN11CPopulation11m_CarGroupsE"));
        for (int i = 0; i < 0x61C / 2; ++i) cg[i] = 400;
    }
    // Kendaraan utama: mission/mode/recording/timing autopilot.
    void* veh = c.fabAt(2);
    at<u8>(veh, 0x4EA) = 0;
    at<u8>(veh, 0x4EB) = 0;
    at<i8>(veh, 0x560) = -1;
    at<u32>(veh, 0x4CC) = 99000;
    at<u32>(veh, 0x4D0) = 2000;
    at<u32>(veh, 0x4DC) = 0;
    at<u32>(veh, 0x4E0) = 0;
    at<u32>(veh, 0x4EC) = 0;
    at<float>(veh, 0x600) = 0.0f;
    at<float>(veh, 0x608) = 0.0f;
    at<float>(veh, 0x60C) = 0.0f;
    seedVec(c.fabAt(48), 0, 0, 5, 0);  // player speed preset
}

void snapCar3(Case& c, Script& sc) {
    snapCarCtrl(c, sc);
    snapF32(c, "gas", c.fabAt(2), 0x608);
    snapF32(c, "brake", c.fabAt(2), 0x60C);
    snapBytes(c, "missionMode", c.fabAt(2), 0x4EA, 2);
    snapI32(c, "countDown",
            c.glob("_ZN8CCarCtrl22CountDownToCarsAtStartE"), 0);
    snapF32(c, "madTimer",
            c.glob("_ZN8CCarCtrl29TimeNextMadDriverChaseCreatedE"), 0);
    snapI32(c, "beingCreated",
            c.glob("_ZN8CCarCtrl18bCarIsBeingCreatedE"), 0);
    snapI32(c, "genCounter",
            c.glob("_ZN17CTheCarGenerators34GenerateEvenIfPlayerIs"
                   "CloseCounterE"),
            0);
    snapI32(c, "numPermanent",
            c.glob("_ZN8CCarCtrl20NumPermanentVehiclesE"), 0);
}

Script base3(const char* name) {
    Script sc = carBase(name);
    // rand lebih panjang + variasi untuk closure besar.
    sc.presets[0].second = {
        {1000, 0, -1}, {20000, 0, -1}, {3000, 0, -1},
        {40000, 0, -1}, {5000, 0, -1}, {60000, 0, -1},
        {7000, 0, -1}, {80000, 0, -1}, {9000, 0, -1},
        {100000, 0, -1}, {11000, 0, -1}, {120000, 0, -1},
        {13000, 0, -1}, {140000, 0, -1}, {15000, 0, -1},
        {160000, 0, -1}};
    auto add = [&](const char* label, std::vector<Preset> p) {
        sc.presets.push_back({label, std::move(p)});
    };
    add("DontCreateCivilians", {{0, 0, -1}});
    add("LaRiotsActiveHere", {{0, 0, -1}});
    add("FindPlayerSpeed", {{0, 0, 48}});
    add("FewerCars", {{0, 0, -1}});
    add("PickGangCar", {{401, 0, -1}});
    add("PickRandomCar", {{400, 0, -1}});
    add("PickLeastUsedModel", {{400, 0, -1}});
    add("FindCarMultiplierMotorway", {{0, 1.0f, -1}});
    add("GetWaterLevel", {{1, 10.0f, -1}});
    add("IsBoatModel", {{0, 0, -1}});
    add("GetZoneInfo", {{0, 0, 44}});
    add("FindPoliceCarMissionForWantedLevel", {{0, 0, -1}});
    add("FindPoliceBikeMissionForWantedLevel", {{0, 0, -1}});
    add("FindPoliceBoatMissionForWantedLevel", {{0, 0, -1}});
    add("FindPoliceCarSpeedForWantedLevel", {{0, 1.0f, -1}});
    add("AreNodesLoadedForArea", {{1, 0, -1}});
    add("PickRandomPassenger", {{0, 0, 54}});
    add("IsUpsideDown", {{0, 0, -1}});
    add("GetVehicleAppearance", {{0, 0, -1}});
    add("HasCollisionLoaded", {{1, 0, -1}});
    add("GetActiveTask", {{0, 0, 36}});
    add("AreSwatRequired", {{0, 0, -1}});
    add("AreFbiRequired", {{0, 0, -1}});
    add("AreArmyRequired", {{0, 0, -1}});
    return sc;
}

void runCar3(dt::Ctx& ctx, const char* mangled, u32 addr,
             InvokeFn invoke, std::vector<Script> scripts) {
    Case c(ctx);
    std::string rev = std::string("rev_") + mangled;
    if (!setupCase(c, mangled, addr, rev.c_str())) return;
    c.seed = seedCar3;
    c.snapshot = snapCar3;
    c.invoke = invoke;
    runScripts(c, scripts);
    teardownCase(c);
}

bool nameIs(Case& c, const char* n) {
    return std::strcmp(c.script->name, n) == 0;
}
void callVoid(Case& c) {
    reinterpret_cast<void (*)()>(c.fn[c.side])();
}
void callVeh(Case& c) {
    reinterpret_cast<void (*)(void*)>(c.fn[c.side])(vehOf(c));
}

}  // namespace

DT_TEST(batch3_gameplatform, car_gen_random_cars, "_ZN8CCarCtrl18GenerateRandomCarsEv") {
    auto invoke = [](Case& c, Script&) {
        if (nameIs(c, "cutscene"))
            at<u8>(c.glob("_ZN12CCutsceneMgr10ms_runningE"), 0) = 1;
        if (nameIs(c, "countdown"))
            at<u8>(c.glob("_ZN8CCarCtrl22CountDownToCarsAtStartE"),
                   0) = 2;
        if (nameIs(c, "area-lain"))
            at<i32>(c.glob("_ZN5CGame8currAreaE"), 0) = 3;
        if (nameIs(c, "riot"))
            at<float>(
                c.glob("_ZN8CCarCtrl29TimeNextMadDriverChaseCreatedE"),
                0) = 900.0f;
        callVoid(c);
    };
    Script a = base3("normal");
    a.want = {"DoTrainGenerationAndRemoval",
              "DoPlaneGenerationAndRemoval"};
    Script b = base3("cutscene");
    b.absent = {"DoTrainGenerationAndRemoval"};
    Script d = base3("countdown");
    Script e = base3("area-lain");
    e.absent = {"DoTrainGenerationAndRemoval"};
    Script f = base3("riot");
    f.presets.push_back({"LaRiotsActiveHere", {{1, 0, -1}}});
    Script g = base3("gangwar-dont");
    g.presets.push_back({"DontCreateCivilians", {{1, 0, -1}}});
    g.absent = {"DoTrainGenerationAndRemoval"};
    Script h = base3("mutasi-reentransi");
    h.mutate = {"DoTrainGenerationAndRemoval", 1,
                [](Case& c, Script&) {
                    at<i32>(c.glob("_ZN8CCarCtrl13NumRandomCarsE"),
                            0) = 99;
                }};
    h.reenter = {"DoPlaneGenerationAndRemoval", 1,
                 [](Case& c, Script&) { callVoid(c); }};
    runCar3(c, "_ZN8CCarCtrl18GenerateRandomCarsEv", 0x3ABB3C,
            invoke, {a, b, d, e, f, g, h});
}

DT_TEST(batch3_gameplatform, car_gen_one_random, "_ZN8CCarCtrl20GenerateOneRandomCarEv") {
    auto invoke = [](Case& c, Script&) {
        if (nameIs(c, "sedang-dibuat"))
            at<u8>(c.glob("_ZN8CCarCtrl18bCarIsBeingCreatedE"), 0) = 1;
        if (nameIs(c, "pool-penuh"))
            at<i32>(c.glob("_ZN8CCarCtrl13NumRandomCarsE"), 0) = 99;
        if (nameIs(c, "model-belum-load")) {
            char* sinfo = static_cast<char*>(
                c.glob("_ZN10CStreaming16ms_aInfoForModelE"));
            sinfo[400 * 20 + 0x10] = 0;
        }
        if (nameIs(c, "gang")) {
            at<float>(c.glob("_ZN9CPopCycle15m_NumGangs_CarsE"), 0) =
                10.0f;
            at<float>(c.glob("_ZN9CPopCycle15m_NumOther_CarsE"), 0) =
                0.0f;
        }
        if (nameIs(c, "polisi")) {
            at<float>(c.glob("_ZN9CPopCycle14m_NumCops_CarsE"), 0) =
                10.0f;
            at<float>(c.glob("_ZN9CPopCycle15m_NumOther_CarsE"), 0) =
                0.0f;
        }
        callVoid(c);
    };
    Script a = base3("normal");
    a.want = {"PickRandomCar"};
    Script b = base3("sedang-dibuat");
    b.absent = {"CAutomobile"};
    Script d = base3("pool-penuh");
    d.absent = {"CAutomobile"};
    Script e = base3("model-belum-load");
    Script f = base3("gang");
    Script g = base3("polisi");
    Script h = base3("mutasi-reentransi");
    h.mutate = {"FindCarMultiplierMotorway", 1,
                [](Case& c, Script&) {
                    at<i32>(c.glob("_ZN8CCarCtrl13NumRandomCarsE"),
                            0) = 99;
                }};
    h.reenter = {"FindPlayerCentreOfWorld", 1,
                 [](Case& c, Script&) { callVoid(c); }};
    runCar3(c, "_ZN8CCarCtrl20GenerateOneRandomCarEv", 0x3ABC94,
            invoke, {a, b, d, e, f, g, h});
}

DT_TEST(batch3_gameplatform, car_update_on_rails, "_ZN8CCarCtrl16UpdateCarOnRailsEP8CVehicle") {
    auto invoke = [](Case& c, Script&) {
        if (nameIs(c, "mission-24")) {
            at<u8>(c.fabAt(2), 0x4EB) = 24;
            at<u32>(c.fabAt(2), 0x4EC) = 99999;
        }
        if (nameIs(c, "mission-1")) {
            at<u8>(c.fabAt(2), 0x4EB) = 1;
            at<u32>(c.fabAt(2), 0x4EC) = 200000;
        }
        if (nameIs(c, "mission-12"))
            at<u8>(c.fabAt(2), 0x4EB) = 12;
        if (nameIs(c, "node-invalid"))
            at<i32>(c.fabAt(2), 0x4C4) = -1;
        if (nameIs(c, "pick-node")) {
            at<u32>(c.fabAt(2), 0x4CC) = 90000;
            at<u32>(c.fabAt(2), 0x4D0) = 1000;
        }
        callVeh(c);
    };
    Script a = base3("normal");
    a.want = {"CalcCurvePoint"};
    Script b = base3("mission-24");
    b.want = {"ModifySpeed"};
    Script d = base3("mission-1");
    Script e = base3("mission-12");
    Script f = base3("node-invalid");
    Script g = base3("pick-node");
    Script h = base3("mutasi-reentransi");
    h.mutate = {"OneWayLaneOffset", 1,
                [](Case& c, Script&) {
                    at<i32>(c.fabAt(2), 0x4C4) = (1 << 16) | 3;
                }};
    h.reenter = {"CalcCurvePoint", 1,
                 [](Case& c, Script&) { callVeh(c); }};
    runCar3(c, "_ZN8CCarCtrl16UpdateCarOnRailsEP8CVehicle",
            0x3B0B88, invoke, {a, b, d, e, f, g, h});
}

DT_TEST(batch3_gameplatform, car_steer_ai_physics, "_ZN8CCarCtrl21SteerAICarWithPhysicsEP8CVehicle") {
    auto invoke = [](Case& c, Script&) {
        if (nameIs(c, "mission-1"))
            at<u8>(c.fabAt(2), 0x4EB) = 1;
        if (nameIs(c, "mission-8"))
            at<u8>(c.fabAt(2), 0x4EB) = 8;
        callVeh(c);
    };
    Script a = base3("mission-0");
    a.want = {"AreNodesLoadedForArea"};
    Script b = base3("mission-1");
    Script d = base3("mission-8");
    Script e = base3("node-belum-load");
    e.presets.push_back({"AreNodesLoadedForArea", {{0, 0, -1}}});
    Script h = base3("mutasi-reentransi");
    h.mutate = {"AreNodesLoadedForArea", 1,
                [](Case& c, Script&) {
                    at<u8>(c.fabAt(2), 0x4EB) = 1;
                }};
    h.reenter = {"AreNodesLoadedForArea", 1,
                 [](Case& c, Script&) { callVeh(c); }};
    runCar3(c, "_ZN8CCarCtrl21SteerAICarWithPhysicsEP8CVehicle",
            0x3B5F68, invoke, {a, b, d, e, h});
}

DT_TEST(batch3_gameplatform, car_steer_only_mission, "_ZN8CCarCtrl33SteerAICarWithPhysics_OnlyMissionEP8CVehiclePfS2_S2_Pb") {
    auto invoke = [](Case& c, Script& sc) {
        int mission = 0;
        if (nameIs(c, "mission-1")) mission = 1;
        if (nameIs(c, "mission-2")) mission = 2;
        if (nameIs(c, "mission-8")) mission = 8;
        if (nameIs(c, "mission-15")) mission = 15;
        if (nameIs(c, "mission-21")) mission = 21;
        if (nameIs(c, "mission-33")) mission = 33;
        if (nameIs(c, "mission-45")) mission = 45;
        if (nameIs(c, "mission-49")) mission = 49;
        if (nameIs(c, "mission-60")) mission = 60;
        if (nameIs(c, "mission-99")) mission = 99;
        at<u8>(c.fabAt(2), 0x4EB) = static_cast<u8>(mission);
        steerInvoke(c, sc);
    };
    std::vector<Script> scripts;
    for (const char* n :
         {"mission-0", "mission-1", "mission-2", "mission-8",
          "mission-15", "mission-21", "mission-33", "mission-45",
          "mission-49", "mission-60", "mission-99"})
        scripts.push_back(base3(n));
    Script h = base3("mission-8");
    h.name = "mutasi-reentransi";
    h.mutate = {"FindPlayerCoors", 1,
                [](Case& c, Script&) {
                    seedVec(c.fabAt(2), 0x51C, 10, 200, 30);
                }};
    h.reenter = {"GetATanOfXY", 1,
                 [](Case& c, Script& sc) {
                     at<u8>(c.fabAt(2), 0x4EB) = 1;
                     steerInvoke(c, sc);
                 }};
    scripts.push_back(h);
    runCar3(c,
            "_ZN8CCarCtrl33SteerAICarWithPhysics_OnlyMissionEP8CVeh"
            "iclePfS2_S2_Pb",
            0x3B67D8, invoke, scripts);
}

DT_TEST(batch3_gameplatform, car_steer_player_cruising, "_ZN8CCarCtrl25SteerPlayerWhilstCruisingEP8CVehiclePfS2_S2_Pb") {
    auto invoke = [](Case& c, Script& sc) {
        if (nameIs(c, "pick-node")) {
            at<u32>(c.fabAt(2), 0x4CC) = 90000;
            at<u32>(c.fabAt(2), 0x4D0) = 1000;
        }
        steerInvoke(c, sc);
    };
    Script a = base3("normal");
    Script b = base3("lampu-merah");
    b.presets.push_back({"ShouldCarStopForLight", {{1, 0, -1}}});
    Script d = base3("jembatan");
    d.presets.push_back({"ShouldCarStopForBridge", {{1, 0, -1}}});
    Script e = base3("pick-node");
    Script h = base3("mutasi-reentransi");
    h.mutate = {"ShouldCarStopForLight", 1,
                [](Case& c, Script&) {
                    at<i32>(c.fabAt(2), 0x4C4) = (1 << 16) | 4;
                }};
    h.reenter = {"GetATanOfXY", 1,
                 [](Case& c, Script& sc) { steerInvoke(c, sc); }};
    runCar3(c,
            "_ZN8CCarCtrl25SteerPlayerWhilstCruisingEP8CVehiclePfS2"
            "_S2_Pb",
            0x3BBB14, invoke, {a, b, d, e, h});
}

DT_TEST(batch3_gameplatform, car_get_ai_plane_direction, "_ZN8CCarCtrl26GetAIPlaneToFlyInDirectionEP11CAutomobile") {
    auto invoke = [](Case& c, Script&) {
        at<float>(c.fabAt(2), 0xBF4) =
            nameIs(c, "heading-negatif") ? -1.0f : 1.0f;
        seedVec(c.fabAt(2), 0x08,
                10, 20, nameIs(c, "rendah") ? 30 : 80);
        seedMatrix(c.fabAt(3), 10, 20,
                   nameIs(c, "rendah") ? 30 : 80);
        callVeh(c);
        snapF32(c, "planeSteer", c.fabAt(2), 0xBC8);
        snapF32(c, "planePitch", c.fabAt(2), 0xBCC);
    };
    Script a = base3("terbang-tinggi");
    a.want = {"SetGearUp"};
    Script b = base3("rendah");
    b.absent = {"SetGearUp"};
    Script d = base3("heading-negatif");
    Script h = base3("mutasi-reentransi");
    h.mutate = {"GetATanOfXY", 1,
                [](Case& c, Script&) {
                    at<float>(c.fabAt(2), 0xBF4) = -1.0f;
                }};
    h.reenter = {"GetATanOfXY", 1,
                 [](Case& c, Script&) { callVeh(c); }};
    runCar3(c,
            "_ZN8CCarCtrl26GetAIPlaneToFlyInDirectionEP11CAutomobile",
            0x3BA830, invoke, {a, b, d, h});
}

namespace {

// ---- CdStream ----
void seedCd3(Case& c, Script&) {
    at<i32>(c.glob("gNumChannels"), 0) = 3;
    void* info = c.fabAt(60);
    std::memset(info, 0, 3 * 0x30);
    for (int i = 0; i < 3; ++i) {
        char* p = static_cast<char*>(info) + i * 0x30;
        at<void*>(p, 0x18) =
            static_cast<char*>(c.fabAt(61)) + i * 0x40;
        at<void*>(p, 0x20) =
            static_cast<char*>(c.fabAt(62)) + i * 0x40;
        at<void*>(p, 0x28) =
            static_cast<char*>(c.fabAt(66)) + i * 0x40;
        c.tag(at<void*>(p, 0x18),
              "sem" + std::to_string(i));
        c.tag(at<void*>(p, 0x20),
              "mutex" + std::to_string(i));
        c.tag(at<void*>(p, 0x28),
              "img" + std::to_string(i));
    }
    at<void*>(c.glob("gpReadInfo"), 0) = info;
    std::memset(c.fabAt(63), 0, 0x40);
    at<void*>(c.glob("gChannelRequestQ.pMem"), 0) =
        c.fabAt(63);
    at<i32>(c.glob("gChannelRequestQ.first"), 0) = 0;
    at<i32>(c.glob("gChannelRequestQ.last"), 0) = 0;
    at<i32>(c.glob("gChannelRequestQ.size"), 0) = 4;
    at<void*>(c.glob("cdSemaphore"), 0) = c.fabAt(64);
    at<void*>(c.glob("cdThread"), 0) = c.fabAt(65);
    void** handles =
        static_cast<void**>(c.glob("gImgHandleArray"));
    for (int i = 0; i < 32; ++i) handles[i] = nullptr;
    handles[0] = c.fabAt(66);
    handles[2] = static_cast<char*>(c.fabAt(66)) + 0x80;
    std::memset(c.glob("gCdImageNames"), 0, 0x800);
    std::strcpy(static_cast<char*>(c.glob("gCdImageNames")),
                "gta3.img");
    at<i32>(c.glob("lastPosnRead"), 0) = 7;
}

void snapCd3(Case& c, Script&) {
    for (int i = 0; i < 3; ++i) {
        char* p = static_cast<char*>(c.fabAt(60)) + i * 0x30;
        std::string pre = "info" + std::to_string(i);
        snapI32(c, (pre + "Posn").c_str(), p, 0);
        snapI32(c, (pre + "Size").c_str(), p, 4);
        snapBytes(c, (pre + "Flags").c_str(), p, 0x10, 4);
        snapI32(c, (pre + "Error").c_str(), p, 0x14);
        snapPtr(c, (pre + "Sem").c_str(), p, 0x18);
        snapPtr(c, (pre + "Mutex").c_str(), p, 0x20);
        snapPtr(c, (pre + "Img").c_str(), p, 0x28);
        snapPtr(c, (pre + "Buf").c_str(), p, 8);
    }
    snapI32(c, "qFirst", c.glob("gChannelRequestQ.first"),
            0);
    snapI32(c, "qLast", c.glob("gChannelRequestQ.last"), 0);
    snapBytes(c, "qMem", c.fabAt(63), 0, 16);
    snapI32(c, "lastPosn", c.glob("lastPosnRead"), 0);
    void** handles =
        static_cast<void**>(c.glob("gImgHandleArray"));
    for (int i = 0; i < 4; ++i)
        c.logLine("handle" + std::to_string(i) + "=" +
                  c.tagOf(handles[i]));
    const char* names =
        static_cast<const char*>(c.glob("gCdImageNames"));
    for (int i = 0; i < 4; ++i)
        c.logLine("name" + std::to_string(i) + "=\"" +
                  std::string(names + i * 64) + "\"");
}

void runCd3(dt::Ctx& ctx, const char* mangled, u32 addr,
            InvokeFn invoke, std::vector<Script> scripts) {
    Case c(ctx);
    std::string rev = std::string("rev_") + mangled;
    if (!setupCase(c, mangled, addr, rev.c_str())) return;
    c.seed = seedCd3;
    c.snapshot = snapCd3;
    c.invoke = invoke;
    runScripts(c, scripts);
    teardownCase(c);
}

Script cdBase(const char* name) {
    Script sc;
    sc.name = name;
    sc.presets = {
        {"OS_FileSize", {{12345, 0, -1}}},
        {"OS_FileOpen", {{0, 0, -1}}},
    };
    return sc;
}

// ---- DoGameState / DoGameRestart ----
void seedGame3(Case& c, Script&) {
    at<u32>(c.glob("gGameState"), 0) = 0;
    at<i32>(c.glob("startupDeactivate"), 0) = 0;
    at<i32>(c.glob("SkipBankLoader"), 0) = 1;
    at<i32>(c.glob("WasForegroundApp"), 0) = 0;
    at<i32>(c.glob("RwInitialized"), 0) = 0;
    at<u8>(c.glob("bFirstTime"), 0) = 1;
    at<u8>(c.glob("needsDownload"), 0) = 0;
    void* menu = c.glob("gMobileMenu");
    std::memset(menu, 0, 0xD0);
    void* front = c.glob("FrontEndMenuManager");
    at<u8>(front, 0xB9) = 1;
    void* rs = c.glob("RsGlobal");
    at<i32>(rs, 0x10) = 60;
    at<i32>(rs, 0x14) = 0;
    at<i32>(c.glob("_ZN14MobileSettings8settingsE"), 0x4C0) = 1;
    at<u8>(c.glob("_ZN4CPad23NewMouseControllerStateE"), 0) = 0;
    at<u8>(c.glob("_ZN4CPad23OldMouseControllerStateE"), 0) = 0;
}

void snapGame3(Case& c, Script&) {
    snapI32(c, "state", c.glob("gGameState"), 0);
    snapI32(c, "quit", c.glob("RsGlobal"), 0x14);
    snapI32(c, "maxFPS", c.glob("RsGlobal"), 0x10);
    snapI32(c, "skipBank", c.glob("SkipBankLoader"), 0);
    snapI32(c, "foreground", c.glob("WasForegroundApp"), 0);
    snapI32(c, "rwInit", c.glob("RwInitialized"), 0);
    snapI32(c, "firstTime", c.glob("bFirstTime"), 0);
    snapI32(c, "needsDownload", c.glob("needsDownload"), 0);
    snapBytes(c, "menuFlags", c.glob("gMobileMenu"), 0x6C, 2);
    snapI32(c, "mainMenu", c.glob("FrontEndMenuManager"), 0xB9);
}

void runGame3(dt::Ctx& ctx, const char* mangled, u32 addr,
              InvokeFn invoke, std::vector<Script> scripts) {
    Case c(ctx);
    std::string rev = std::string("rev_") + mangled;
    if (!setupCase(c, mangled, addr, rev.c_str())) return;
    c.seed = seedGame3;
    c.snapshot = snapGame3;
    c.invoke = invoke;
    runScripts(c, scripts);
    teardownCase(c);
}

Script gameBase(const char* name) {
    Script sc;
    sc.name = name;
    sc.presets = {
        {"GetPad", {{0, 0, 70}}},
        {"GetJoyButtonJustDown", {{0, 0, -1}}},
        {"CheckForInput", {{0, 0, -1}}},
        {"LIB_KeyboardPressed",
         {{0, 0, -1}, {0, 0, -1}, {0, 0, -1}, {0, 0, -1},
          {0, 0, -1}}},
        {"RsKeyToOSWKey", {{32, 0, -1}}},
        {"Game_InitialiseEssentialsAfterRW", {{1, 0, -1}}},
        {"NeedsAmazonDownload", {{0, 0, -1}}},
        {"ProcessDataDownload", {{0, 0, -1}}},
        {"GetCurrentTimeInCycles", {{1000, 0, -1}}},
        {"GetCyclesPerMillisecond", {{1000, 0, -1}}},
    };
    return sc;
}

}  // namespace

DT_TEST(batch3_gameplatform, cdstream_get_gta3_img_size, "_Z14GetGTA3ImgSizev") {
    auto invoke = [](Case& c, Script&) {
        auto r = reinterpret_cast<i32 (*)()>(c.fn[c.side])();
        c.logLine("ret=" + std::to_string(r));
    };
    Script a = cdBase("normal");
    a.want = {"OS_FileSize"};
    Script b = cdBase("handle-null");
    b.mutate = {"OS_FileSize", 1,
                [](Case& c, Script&) {
                    static_cast<void**>(
                        c.glob("gImgHandleArray"))[0] = nullptr;
                }};
    Script h = cdBase("mutasi-reentransi");
    h.mutate = {"OS_FileSize", 1,
                [](Case& c, Script&) {
                    at<i32>(c.glob("lastPosnRead"), 0) = 42;
                }};
    h.reenter = {"OS_FileSize", 1,
                 [](Case& c, Script&) {
                     auto r =
                         reinterpret_cast<i32 (*)()>(c.fn[c.side])();
                     c.logLine("nestedRet=" + std::to_string(r));
                 }};
    runCd3(c, "_Z14GetGTA3ImgSizev", 0x38AC00, invoke, {a, b, h});
}

DT_TEST(batch3_gameplatform, cdstream_shutdown, "_Z16CdStreamShutdownv") {
    auto invoke = [](Case& c, Script&) {
        if (nameIs(c, "nol-channel"))
            at<i32>(c.glob("gNumChannels"), 0) = 0;
        // Return leftover-register tidak dibandingkan.
        reinterpret_cast<i32 (*)()>(c.fn[c.side])();
    };
    Script a = cdBase("normal");
    a.want = {"OS_SemaphoreDelete", "OS_ThreadClose",
              "StopTexdbThread", "OS_MutexDelete", "free"};
    Script b = cdBase("nol-channel");
    Script h = cdBase("mutasi-reentransi");
    h.mutate = {"OS_SemaphoreDelete", 2,
                [](Case& c, Script&) {
                    char* p =
                        static_cast<char*>(c.fabAt(60)) + 2 * 0x30;
                    at<void*>(p, 0x18) = c.fabAt(68);
                }};
    h.reenter = {"OS_ThreadClose", 1,
                 [](Case& c, Script&) {
                     reinterpret_cast<i32 (*)()>(c.fn[c.side])();
                 }};
    runCd3(c, "_Z16CdStreamShutdownv", 0x38AC0C, invoke,
           {a, b, h});
}

DT_TEST(batch3_gameplatform, cdstream_read, "_Z12CdStreamReadiPvjj") {
    auto invoke = [](Case& c, Script&) {
        char* info = static_cast<char*>(c.fabAt(60)) + 1 * 0x30;
        if (nameIs(c, "sibuk-size"))
            at<u32>(info, 4) = 9;
        if (nameIs(c, "sibuk-loading"))
            at<u8>(info, 0x12) = 1;
        auto fn = reinterpret_cast<i32 (*)(i32, void*, u32, u32)>(
            c.fn[c.side]);
        i32 r = fn(1, c.fabAt(69), (2u << 24) | 100u, 5u);
        c.logLine("ret=" + std::to_string(r));
    };
    Script a = cdBase("sukses");
    a.want = {"OS_SemaphorePost"};
    Script b = cdBase("sibuk-size");
    b.absent = {"OS_SemaphorePost"};
    Script d = cdBase("sibuk-loading");
    d.absent = {"OS_SemaphorePost"};
    Script h = cdBase("mutasi-reentransi");
    h.mutate = {"OS_SemaphorePost", 1,
                [](Case& c, Script&) {
                    char* p =
                        static_cast<char*>(c.fabAt(60)) + 1 * 0x30;
                    at<i32>(p, 0x14) = 9;
                }};
    h.reenter = {"OS_SemaphorePost", 1,
                 [](Case& c, Script&) {
                     auto fn = reinterpret_cast<i32 (*)(
                         i32, void*, u32, u32)>(c.fn[c.side]);
                     i32 r = fn(2, c.fabAt(69), 50u, 3u);
                     c.logLine("nestedRet=" + std::to_string(r));
                 }};
    runCd3(c, "_Z12CdStreamReadiPvjj", 0x38ACB8, invoke,
           {a, b, d, h});
}

DT_TEST(batch3_gameplatform, cdstream_remove_images, "_Z20CdStreamRemoveImagesv") {
    auto invoke = [](Case& c, Script&) {
        char* base = static_cast<char*>(c.fabAt(60));
        at<u32>(base + 0 * 0x30, 4) = 5;       // size -> sync wait
        at<u8>(base + 1 * 0x30, 0x12) = 1;     // loading
        at<i32>(base + 2 * 0x30, 0x14) = 0xFE; // error dipertahankan
        if (nameIs(c, "nol-channel"))
            at<i32>(c.glob("gNumChannels"), 0) = 0;
        // Return leftover-register tidak dibandingkan.
        reinterpret_cast<i32 (*)()>(c.fn[c.side])();
    };
    Script a = cdBase("campuran");
    a.want = {"OS_MutexObtain", "OS_SemaphoreWait",
              "OS_MutexRelease"};
    Script b = cdBase("nol-channel");
    b.absent = {"OS_MutexObtain"};
    Script h = cdBase("mutasi-reentransi");
    h.mutate = {"OS_MutexObtain", 2,
                [](Case& c, Script&) {
                    char* p =
                        static_cast<char*>(c.fabAt(60)) + 2 * 0x30;
                    at<u32>(p, 4) = 7;
                }};
    h.reenter = {"OS_SemaphoreWait", 1,
                 [](Case& c, Script&) {
                     reinterpret_cast<i32 (*)()>(c.fn[c.side])();
                 }};
    runCd3(c, "_Z20CdStreamRemoveImagesv", 0x38AEE8, invoke,
           {a, b, h});
}

DT_TEST(batch3_gameplatform, cdstream_open, "_Z12CdStreamOpenPKcb") {
    auto invoke = [](Case& c, Script&) {
        if (nameIs(c, "slot-31")) {
            void** handles =
                static_cast<void**>(c.glob("gImgHandleArray"));
            for (int i = 0; i < 31; ++i)
                handles[i] = c.fabAt(66);
            handles[31] = nullptr;
        }
        auto fn = reinterpret_cast<i32 (*)(const char*, bool)>(
            c.fn[c.side]);
        i32 r = fn("data\\gta3.img", nameIs(c, "hard-drive"));
        c.logLine("ret=" + std::to_string(r));
    };
    Script a = cdBase("slot-1");
    a.want = {"OS_FileOpen", "strcpy"};
    Script b = cdBase("gagal");
    b.presets.push_back({"OS_FileOpen", {{-1, 0, -1}}});
    Script d = cdBase("slot-31");
    Script e = cdBase("hard-drive");
    Script h = cdBase("mutasi-reentransi");
    h.mutate = {"OS_FileOpen", 1,
                [](Case& c, Script&) {
                    static_cast<void**>(
                        c.glob("gImgHandleArray"))[3] = c.fabAt(67);
                }};
    h.reenter = {"OS_FileOpen", 1,
                 [](Case& c, Script&) {
                     auto fn = reinterpret_cast<i32 (*)(
                         const char*, bool)>(c.fn[c.side]);
                     i32 r = fn("data\\gta_int.img", false);
                     c.logLine("nestedRet=" + std::to_string(r));
                 }};
    runCd3(c, "_Z12CdStreamOpenPKcb", 0x38AF9C, invoke,
           {a, b, d, e, h});
}

DT_TEST(batch3_gameplatform, do_game_state, "_Z11DoGameStatev") {
    auto invoke = [](Case& c, Script&) {
        auto call = [&](u32 state) {
            at<u32>(c.glob("gGameState"), 0) = state;
            reinterpret_cast<void (*)()>(c.fn[c.side])();
            c.logLine(
                "state" + std::to_string(state) + "->" +
                std::to_string(
                    atc<u32>(c.glob("gGameState"), 0)) +
                " quit=" +
                std::to_string(atc<i32>(c.glob("RsGlobal"), 0x14)) +
                " fps=" +
                std::to_string(atc<i32>(c.glob("RsGlobal"), 0x10)));
        };
        if (nameIs(c, "awal")) {
            call(0); call(1); call(3); call(42);
        } else if (nameIs(c, "splash-tanpa-input")) {
            call(2); call(4);
        } else if (nameIs(c, "splash-input")) {
            call(2);
        } else if (nameIs(c, "init-rw")) {
            call(5);
        } else if (nameIs(c, "download")) {
            call(6); call(7);
        } else if (nameIs(c, "title-load")) {
            call(6);
            at<u8>(c.glob("gMobileMenu"), 0x6D) = 1;
            call(8);
        } else if (nameIs(c, "frontend-idle")) {
            at<u8>(c.glob("needsDownload"), 0) = 1;
            call(7);
        } else if (nameIs(c, "main-menu")) {
            call(9);
        } else if (nameIs(c, "main-game")) {
            at<i32>(c.glob("_ZN14MobileSettings8settingsE"),
                    0x4C0) = 0;
            call(9);
        } else if (nameIs(c, "main-rw")) {
            at<i32>(c.glob("RwInitialized"), 0) = 1;
            call(9);
        }
    };
    Script a = gameBase("awal");
    a.want = {"MobileMenu_Initialize"};
    Script b = gameBase("splash-tanpa-input");
    b.want = {"UpdatePads", "GetPad", "LIB_KeyboardPressed"};
    Script d = gameBase("splash-input");
    d.presets.push_back({"LIB_KeyboardPressed", {{1, 0, -1}}});
    Script e = gameBase("init-rw");
    e.want = {"Game_InitialiseEssentialsAfterRW", "CheckAniso"};
    Script f = gameBase("init-rw-gagal");
    f.name = "init-rw";
    f.presets.push_back(
        {"Game_InitialiseEssentialsAfterRW", {{0, 0, -1}}});
    Script g = gameBase("download");
    g.presets.push_back({"NeedsAmazonDownload", {{1, 0, -1}}});
    g.presets.push_back({"ProcessDataDownload", {{1, 0, -1}}});
    g.want = {"MobileMenu_InitForDownload", "SendLanguageToSC"};
    Script i = gameBase("title-load");
    i.want = {"MobileMenu_InitForTitle", "Audio_StartLoadingTune",
              "InitialiseGame"};
    Script j = gameBase("frontend-idle");
    j.want = {"RsEventHandler"};
    Script k = gameBase("main-menu");
    k.want = {"OS_ThreadSleep"};
    Script l = gameBase("main-game");
    Script m = gameBase("main-rw");
    m.presets.push_back(
        {"GetCurrentTimeInCycles", {{2000000000, 0, -1}}});
    m.want = {"UpdateInput", "RsEventHandler"};
    Script h = gameBase("mutasi-reentransi");
    h.name = "title-load";
    h.mutate = {"Audio_StartLoadingTune", 1,
                [](Case& c, Script&) {
                    at<u8>(c.glob("gMobileMenu"), 0x6D) = 0;
                }};
    h.reenter = {"InitialiseGame", 1,
                 [](Case& c, Script&) {
                     at<u32>(c.glob("gGameState"), 0) = 1;
                     reinterpret_cast<void (*)()>(c.fn[c.side])();
                 }};
    runGame3(c, "_Z11DoGameStatev", 0x70A208, invoke,
             {a, b, d, e, f, g, i, j, k, l, m, h});
}

DT_TEST(batch3_gameplatform, do_game_restart, "_Z13DoGameRestartv") {
    auto invoke = [](Case& c, Script&) {
        void* menu = c.glob("gMobileMenu");
        at<i32>(c.glob("RwInitialized"), 0) = 1;
        if (nameIs(c, "tidak-restart")) {
            at<u32>(c.glob("gGameState"), 0) = 9;
        } else if (nameIs(c, "restart-load")) {
            at<u8>(menu, 0x6C) = 1;
            at<u8>(menu, 0x6D) = 1;
        } else if (nameIs(c, "restart-pertama")) {
            at<u8>(menu, 0x6C) = 1;
            at<u8>(c.glob("bFirstTime"), 0) = 1;
        } else {
            at<u8>(menu, 0x6C) = 1;
            at<u8>(c.glob("bFirstTime"), 0) = 0;
        }
        bool r = reinterpret_cast<bool (*)()>(c.fn[c.side])();
        c.logLine("ret=" + std::to_string(r));
    };
    Script a = gameBase("tidak-restart");
    a.want = {"UnloadTextures", "Game_Shutdown", "Audio_Shutdown"};
    Script b = gameBase("restart-load");
    b.want = {"ResetCheats", "StopPadsShaking", "Timer_Stop",
              "Game_ShutDownForRestart",
              "Game_InitialiseWhenRestarting",
              "LoadingScreen_Shutdown"};
    Script d = gameBase("restart-pertama");
    Script e = gameBase("restart-normal");
    Script h = gameBase("mutasi-reentransi");
    h.name = "restart-normal";
    h.mutate = {"ResetCheats", 1,
                [](Case& c, Script&) {
                    at<u8>(c.glob("gMobileMenu"), 0x6D) = 1;
                }};
    h.reenter = {"Timer_Stop", 1,
                 [](Case& c, Script&) {
                     bool r =
                         reinterpret_cast<bool (*)()>(c.fn[c.side])();
                     c.logLine("nestedRet=" + std::to_string(r));
                 }};
    runGame3(c, "_Z13DoGameRestartv", 0x70A528, invoke,
             {a, b, d, e, h});
}

namespace {

// ---- daun murni / wrapper kecil ----
void seedMisc3(Case& c, Script&) {
    at<i32>(c.glob("_ZN10CModelInfo23ms_lastPositionSearchedE"), 0) =
        99;
}
void snapMisc3(Case& c, Script&) {
    snapI32(c, "lastPosSearched",
            c.glob("_ZN10CModelInfo23ms_lastPositionSearchedE"), 0);
    snapBytes(c, "def", c.fabAt(40), 0, 0x34);
}
void runMisc3(dt::Ctx& ctx, const char* mangled, u32 addr,
              InvokeFn invoke, std::vector<Script> scripts) {
    Case c(ctx);
    std::string rev = std::string("rev_") + mangled;
    if (!setupCase(c, mangled, addr, rev.c_str())) return;
    c.seed = seedMisc3;
    c.snapshot = snapMisc3;
    c.invoke = invoke;
    runScripts(c, scripts);
    teardownCase(c);
}

}  // namespace

DT_TEST(batch3_gameplatform, set_if_interior_ipl, "_Z26SetIfInteriorIplIsRequiredRK9CVector2DPv") {
    auto invoke = [](Case& c, Script&) {
        // IplDef fab40: bb left/top/right/bottom, interior +0x2C,
        // required +0x2E. Point fab41 (CVector2D).
        void* def = c.fabAt(40);
        std::memset(def, 0, 0x34);
        at<float>(def, 0x00) = 0.0f;    // left
        at<float>(def, 0x04) = 1000.0f; // top
        at<float>(def, 0x08) = 1000.0f; // right
        at<float>(def, 0x0C) = 0.0f;    // bottom
        at<u8>(def, 0x2C) = nameIs(c, "bukan-interior") ? 0 : 1;
        float px = 500.0f, py = 500.0f;
        if (nameIs(c, "di-luar-shrunk")) px = 100.0f;
        if (nameIs(c, "batas-shrunk")) px = 140.0f;
        if (nameIs(c, "nan")) px = std::nanf("");
        at<float>(c.fabAt(41), 0) = px;
        at<float>(c.fabAt(41), 4) = py;
        auto fn = reinterpret_cast<void (*)(void*, void*)>(
            c.fn[c.side]);
        fn(c.fabAt(41), def);
        c.logLine("required1=" +
                  std::to_string(atc<u8>(def, 0x2E)));
        // Mutasi antar panggilan + panggilan bersarang eksplisit
        // (daun tanpa sink untuk hook mutasi/reentransi).
        at<float>(c.fabAt(41), 0) = 500.0f;
        at<u8>(def, 0x2E) = 0;
        fn(c.fabAt(41), def);
        c.logLine("required2=" +
                  std::to_string(atc<u8>(def, 0x2E)));
        at<u8>(def, 0x2C) = 0;
        at<u8>(def, 0x2E) = 0;
        fn(c.fabAt(41), def);
        c.logLine("required3=" +
                  std::to_string(atc<u8>(def, 0x2E)));
    };
    Script a; a.name = "di-dalam";
    Script b; b.name = "di-luar-shrunk";
    Script d; d.name = "bukan-interior";
    Script e; e.name = "batas-shrunk";
    Script f; f.name = "nan";
    runMisc3(c, "_Z26SetIfInteriorIplIsRequiredRK9CVector2DPv",
             0x33C84C, invoke, {a, b, d, e, f});
}

DT_TEST(batch3_gameplatform, get_model_from_name, "_Z16GetModelFromNamePKc") {
    auto invoke = [](Case& c, Script&) {
        auto fn = reinterpret_cast<void* (*)(const char*)>(
            c.fn[c.side]);
        void* r = fn("infernus");
        c.logLine("ret=" + c.tagOf(r));
    };
    Script a; a.name = "ketemu";
    a.presets = {{"GetModelInfo", {{777, 0, 55}}}};
    a.want = {"GetModelInfo"};
    Script b; b.name = "tidak-ketemu";
    b.presets = {{"GetModelInfo", {{-1, 0, -1}}}};
    Script h; h.name = "mutasi-reentransi";
    h.presets = {{"GetModelInfo", {{777, 0, 55}}}};
    h.mutate = {"GetModelInfo", 1,
                [](Case& c, Script&) {
                    at<i32>(c.glob("_ZN10CModelInfo23ms_last"
                                   "PositionSearchedE"),
                            0) = 55;
                }};
    h.reenter = {"GetModelInfo", 1,
                 [](Case& c, Script&) {
                     auto fn = reinterpret_cast<void* (*)(
                         const char*)>(c.fn[c.side]);
                     void* r = fn("sultan");
                     c.logLine("nestedRet=" + c.tagOf(r));
                 }};
    runMisc3(c, "_Z16GetModelFromNamePKc", 0x460DCC, invoke,
             {a, b, h});
}

DT_TEST(batch3_gameplatform, shopping_find_section_in_section, "_ZN9CShopping20FindSectionInSectionEyPKcS1_") {
    auto invoke = [](Case& c, Script&) {
        auto fn = reinterpret_cast<bool (*)(u64, const char*,
                                            const char*)>(
            c.fn[c.side]);
        bool r = fn(0x1234, "prices", "food");
        c.logLine("ret=" + std::to_string(r));
    };
    Script a; a.name = "ketemu";
    a.lines = {"# komentar", "section prices", "section food",
               "end", "end"};
    a.want = {"LoadLine"};
    Script b; b.name = "section-hilang";
    b.lines = {"section other", "end"};
    Script d; b.name = "section-hilang";
    d.name = "sub-hilang";
    d.lines = {"section prices", "section clothes", "end", "end"};
    Script e; e.name = "bersarang";
    e.lines = {"section prices", "section x", "end",
               "section food", "end", "end"};
    Script h; h.name = "mutasi-reentransi";
    h.lines = {"section prices", "section food", "end", "end",
               "section prices", "section food", "end", "end"};
    // Mutasi antrean baris (input yang dibaca claim lewat sink
    // LoadLine) + reentransi claim di sink pertama.
    h.mutate = {"LoadLine", 2,
                [](Case& c, Script&) { ++c.linePos; }};
    h.reenter = {"LoadLine", 1,
                 [](Case& c, Script&) {
                     auto fn = reinterpret_cast<bool (*)(
                         u64, const char*, const char*)>(
                         c.fn[c.side]);
                     bool r = fn(0x1234, "prices", "food");
                     c.logLine("nestedRet=" + std::to_string(r));
                 }};
    runMisc3(c, "_ZN9CShopping20FindSectionInSectionEyPKcS1_",
             0x42EAC0, invoke, {a, b, d, e, h});
}
