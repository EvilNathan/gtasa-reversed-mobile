// Batch2 Game/Other + Platform/Input — sudut callee direct-bl
// jalan asli + sink seberang direkam (pengungkapan penuh).
//
// Basis audit: HEAD 3bdd362 (verified 12.636/18.265, ADB
// offline). Pool reversed belum terklaim regex DT_TEST di slice
// ini saat audit: Game/Other 63 baris, Platform/Input 72 baris.
// File ini mengklaim 68 simbol: 17 CCheat, 4 Rs, 2 CdStream,
// 3 CShopping, 2 gdtor Events, 1 CPathFind, 39 CCarCtrl.
// Semua status reversed, tepat 1 baris ledger, literal di
// DT_TEST. Verified TIDAK naik dari file ini; hanya A/B
// perangkat yang menaikkannya.
//
// Sudut baru (alasan klaim yang dulu ditolak batch1):
// fungsi yang direct-bl/b ke callee yang sudah terklaim
// batch1 / terklaim di file ini / verified, callee itu jalan
// ASLI di kedua sisi (orig di libGTASA.so, rev_ di
// libdtrev.so), dan semua sink PLT/GOT seberang batas
// direkam identik di kedua sisi. Isi sink TIDAK diklaim.
// Kebenaran callee tidak diasumsikan: perbandingan end-to-end
// log sink + state; argumen salah dari caller atau isi callee
// rev yang menyimpang membuat log/state beda selama skrip
// sensitif (mutasi + reentransi + variasi input di tiap grup).
//
// CCheat wrapper (penilaian eksplisit): 16 wrapper 8 byte
// (mov w0,#model; b VehicleCheat) ditolak batch1 sebagai
// thunk. Di sini diklaim HANYA karena VehicleCheat terklaim
// batch1 (test_batch_platform.cpp, belum verified perangkat)
// jalan asli kedua sisi dan sink-nya (RequestModel(model,2),
// ctor model, streaming info) direkam, sehingga konstanta
// model tiap wrapper terbedakan di log. Tanpa sudut itu
// wrapper tetap ditolak. TankerCheat direct-bl VehicleCheat
// lalu trailer 0x248; sama perlakuannya.
//
// Callee same-batch (belum verified, diklaim di file ini,
// jalan asli): LoadShop->LoadPrices; CCarCtrl saling panggil
// (GenerateEmergencyServicesCar->GenerateOneEmergencyServicesCar
// ->GenerateCarCreationCoors2/FindLinksToGoWithTheseNodes,
// CreatePoliceChase/CreateConvoy->SetUpDriverAndPassengers,
// JoinCarWithRoadSystem->FindLinks, RemoveDistantCars->
// PossiblyRemoveVehicle, PickNextNode*->FindPathDirection/
// IsThisAnAppropriateNode/JoinGotoCoors/Strategy, ScanForPed
// Danger/FindMaximumSpeed->SlowCarDownForPedsSectorList,
// Steer*->FindAngle/FindMaximumSpeed/Heading/DealWithBend/
// Clip/FlyAIPlane/PossiblyFire/FireHeli, ReconsiderRoute->
// FindNodes/FindLinks). Diungkap; oracle tidak mengasumsikan
// callee benar.
//
// Tetap TIDAK diklaim: __on_dlclose, atexit, 27 fragmen
// e843419@, SetIfInteriorIplIsRequired, GetModelFromName,
// GetGTA3ImgSize, CdStreamShutdown/Read/RemoveImages/Open,
// DoGameState, DoGameRestart, FindSectionInSection,
// GetAIPlaneToFlyInDirection (thunk b, callee belum terklaim
// sebelum batch ini), D0 brk/delete-only (CWidgetList,
// CBugstarInterface, CNetworkPC, CHID/CHIDJoystick/
// CHIDKeyboard), Rs thunk 4 byte (RsTimer, RsWindowSetText,
// RsCameraShowRaster/BeginUpdate, RsPathnameDestroy/Create),
// gdtor bare-ret gamelogic, gdtor tanpa body rev beralamat
// eksplisit (TempColModels, garages, PedGroup, TaskBasic,
// Vehicle, fluff, glass, watercannon), dan CCarCtrl closure
// terlalu besar untuk seeding jujur batch ini
// (GenerateRandomCars, GenerateOneRandomCar, UpdateCarOnRails,
// SteerAICarWithPhysics, SteerAICarWithPhysics_OnlyMission,
// SteerPlayerWhilstCruising).
//
// Fix source terbukti disasm ab39a4ce + host test
// (tests/test_car_ctrl.cpp hijau): PossiblyFireHSMissile
// (bucket timer 2000, dist (30,160), dot>0.8, AddProjectile
// weapon 20 spawn pos+forward*4-up*3), FireHeliRocketsAtTarget
// (byte +0x6A3, bucket 250, dist<80, garis<7, weapon 19,
// spawn +-right*1.5), GetAIHeliToAttackPlayer (slowDown
// false + tail FireHeli), GetAIPlaneToDoDogFight (tail
// PossiblyFire). Detail slot GOT/alamat dibuktikan di
// ab39a4ce; BELUM TERBUKTI sama di target terkunci 12527bfd.
//
// Recorder: trampoline naked per sink menyimpan x0-x8/d0-d7,
// log argumen sesuai spec (int/float sequence terpisah, HFA
// CVector 3 s-reg, sret x8), preset return per label, efek
// tulis-tembus dinyatakan (LoadLine antrean baris, strtok/
// atoi/strcmp/strcpy semantik libc asli, RwStreamRead isi
// pola, DoPathSearch tulis node+count, ctor kendaraan seed
// field, malloc arena, guard, dll). Pseudo-sink untuk
// vtable/file-interface/engine-string/keyboard handler.
// Setup gagal eksplisit bila fn/global/GOT tidak sesuai.
// Mutasi: hook mengubah state sesudah log sink ke-n sebelum
// return ke claim. Reentransi: hook memanggil claim bersarang
// sekali. Daun murni FindPathDirection: mutasi antar panggilan
// (tanpa sink untuk hook reentransi, diungkap).
//
// BELUM TERBUKTI: belum dibangun APK, belum jalan perangkat
// (ADB offline), verified tetap 12.636. Banyak body CCarCtrl
// INFERENSI (steering gains, PickNextNode*, DealWithBend,
// GenerateCarCreationCoors2 walk, PreRecorded playback) —
// skrip sensitif bisa gagal A/B; itu temuan, bukan klaim
// lulus. Cabang tak terjangkau skrip dan isi sink tidak
// diklaim. Integrator: regen cases/ledger lalu run batch.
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

extern "C" void b2_sinkLog(Regs* r, int idx);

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
        "bl b2_sinkLog\n"
        "ldp x0, x1, [sp, #0]\n"
        "ldr d0, [sp, #72]\n"
        "ldp x29, x30, [sp, #136]\n"
        "add sp, sp, #160\n"
        "ret\n"
        :
        : "i"(N));
}

template <int... Is>
void fillTramps(void** table, std::integer_sequence<int, Is...>) {
    ((table[Is] = reinterpret_cast<void*>(&sinkTramp<Is>)), ...);
}

void* trampFor(int idx) {
    static void* table[kSinkCount];
    static bool init = false;
    if (!init) {
        fillTramps(table,
                   std::make_integer_sequence<int, kSinkCount>{});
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

extern "C" void b2_sinkLog(Regs* r, int idx) {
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
        // 7 sink: StopPlaybackWithIndex, WeaveForObject, FindX/YCoorsForRegion, FindLinkBetweenNodes, ThisNodeWillLeadIntoADeadEnd, isprint) sebelumnya hanya orig yang direkam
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

// ---------- CCheat wrapper + Tanker ----------
struct CheatCfg {
    int model;
    int infoType;
    int vehType;
    bool pedBlock;
    bool poolFull;
    int streamStatus;
    bool withMat;
};
CheatCfg g_cheat{0, 0, 0, false, false, 1, true};

void seedCheat(Case& c, Script&) {
    // ped fab0 mat fab1
    seedEntity(c, 0, 1, 10, 20, 30);
    at<u8>(c.fabAt(0), 0x4B) = g_cheat.pedBlock ? 1 : 0;
    at<float>(c.fabAt(0), 0x6C4) = 0.25f;
    at<void*>(c.fabAt(0), 0x538) = c.fabAt(51);
    at<void*>(c.fabAt(0), 0x540) = c.fabAt(33);
    // pool fab8 objects fab9 flags fab10
    void* pool = c.fabAt(8);
    at<void*>(pool, 0) = c.fabAt(9);
    at<void*>(pool, 8) = c.fabAt(10);
    at<i32>(pool, 0x10) = 60;
    u8* flags = static_cast<u8*>(c.fabAt(10));
    for (int i = 0; i < 60; ++i)
        flags[i] = g_cheat.poolFull ? 0 : 0x80;
    at<void*>(c.glob("_ZN6CPools15ms_pVehiclePoolE"), 0) = pool;
    // streaming info: status 1, flags 0 untuk semua model
    char* info = static_cast<char*>(
        c.glob("_ZN10CStreaming16ms_aInfoForModelE"));
    std::memset(info, 0, 20 * 720);
    for (int i = 0; i < 720; ++i) info[i * 20 + 0x10] =
        static_cast<char>(g_cheat.streamStatus);
    // model info ptrs -> fab55 array info 0x80 stride
    void** ptrs = static_cast<void**>(
        c.glob("_ZN10CModelInfo16ms_modelInfoPtrsE"));
    for (int i = 0; i < 720; ++i) ptrs[i] = nullptr;
    for (int m = 400; m < 650; ++m) {
        char* mi = static_cast<char*>(c.fabAt(55)) +
                   (m - 400) * 0x80;
        at<void*>(mi, 0x30) = c.fabAt(12);
        at<i32>(mi, 0x6C) = g_cheat.infoType;
        ptrs[m] = mi;
    }
    at<float>(c.fabAt(12), 0x24) = 2.5f;  // col radius
    at<float>(c.fabAt(12), 0x0C) = 1.0f;
    at<float>(c.fabAt(12), 0x10) = 2.0f;
    // template ctor fab43
    void* t = c.fabAt(43);
    at<i32>(t, 0x734) = g_cheat.vehType;
    at<i32>(t, 0x738) = g_cheat.vehType;
    if (g_cheat.withMat) {
        seedMatrix(c.fabAt(3), 0, 0, 0);
        at<void*>(t, 0x18) = c.fabAt(3);
    }
    seedVec(t, 0x08, 1, 2, 3);
    seedVtable(c, 31);
}

void snapCheat(Case& c, Script&) {
    void* veh = c.fabAt(2);
    snapVec(c, "vehPos", veh, 0x08);
    snapF32(c, "vehHeading", veh, 0x14);
    snapBytes(c, "veh5A", veh, 0x5A, 1);
    snapI32(c, "veh684", veh, 0x684);
    if (at<void*>(veh, 0x18))
        snapVec(c, "vehMatPos", c.fabAt(3), 0x30);
}

std::vector<Script> cheatScripts(int model, bool tanker) {
    std::vector<Script> out;
    std::string req = "RequestModel(" + std::to_string(model) +
                      ",2)";
    auto base = [&](const char* name) {
        Script sc;
        sc.name = name;
        sc.presets = {
            {"FindPlayerPed", {{0, 0, 0}}},
            {"CVehicle_operator_new", {{0, 0, 2}, {0, 0, 4}}},
            {"CAutomobile", {{0, 0, 43}}},
            {"CMonsterTruck", {{0, 0, 43}}},
            {"CQuadBike", {{0, 0, 43}}},
            {"CHeli", {{0, 0, 43}}},
            {"CPlane", {{0, 0, 43}}},
            {"CBoat", {{0, 0, 43}}},
            {"CBike", {{0, 0, 43}}},
            {"CBmx", {{0, 0, 43}}},
            {"CTrailer", {{0, 0, 43}}},
            {"vtHeight", {{0, 1.5f, -1}}},
        };
        return sc;
    };
    {
        Script sc = base("normal");
        sc.want = {req.c_str()};
        out.push_back(sc);
    }
    {
        Script sc = base("ped-block");
        sc.want = {"FindPlayerPed(-1)"};
        sc.absent = {"RequestModel"};
        out.push_back(sc);
    }
    {
        Script sc = base("pool-full");
        sc.absent = {"RequestModel"};
        out.push_back(sc);
    }
    {
        Script sc = base("stream-gagal");
        sc.want = {req.c_str()};
        sc.absent = {"CAutomobile"};
        out.push_back(sc);
    }
    {
        Script sc = base("tanpa-matrix");
        sc.want = {req.c_str(), "SetRotate"};
        out.push_back(sc);
    }
    {
        Script sc = base("mutasi-loadall");
        sc.want = {req.c_str()};
        sc.mutate = {"LoadAllRequestedModels", 1,
                     [](Case& c, Script&) {
                         char* info = static_cast<char*>(c.glob(
                             "_ZN10CStreaming16ms_aInfoForModelE"));
                         for (int i = 0; i < 720; ++i)
                             info[i * 20 + 0x10] = 0;
                     }};
        out.push_back(sc);
    }
    if (tanker) {
        Script sc = base("tanker-trailer");
        sc.want = {"RequestModel(584,0)", "vtAttachTrailer"};
        out.push_back(sc);
    }
    return out;
}

void runCheat(dt::Ctx& ctx, const char* mangled, u32 addr,
              int model, bool tanker) {
    Case c(ctx);
    std::string rev = std::string("rev_") + mangled;
    if (!setupCase(c, mangled, addr, rev.c_str())) return;
    c.seed = seedCheat;
    c.snapshot = snapCheat;
    c.invoke = [](Case& cc, Script&) {
        auto fn = reinterpret_cast<void (*)()>(cc.fn[cc.side]);
        fn();
    };
    // Konfigurasi per skrip lewat urutan nama.
    auto scripts = cheatScripts(model, tanker);
    for (Script& sc : scripts) {
        g_cheat = {model, 0, 0, false, false, 1, true};
        if (std::strcmp(sc.name, "ped-block") == 0)
            g_cheat.pedBlock = true;
        if (std::strcmp(sc.name, "pool-full") == 0)
            g_cheat.poolFull = true;
        if (std::strcmp(sc.name, "stream-gagal") == 0)
            g_cheat.streamStatus = 0;
        if (std::strcmp(sc.name, "tanpa-matrix") == 0)
            g_cheat.withMat = false;
        std::vector<Script> one = {sc};
        runScripts(c, one);
    }
    teardownCase(c);
}

}  // namespace

DT_TEST(batch2_gameplatform, cheat_tank, "_ZN6CCheat9TankCheatEv") {
    runCheat(c, "_ZN6CCheat9TankCheatEv", 0x3C21D8, 0x1B0,
             false);
}
DT_TEST(batch2_gameplatform, cheat_stockcar, "_ZN6CCheat13StockCarCheatEv") {
    runCheat(c, "_ZN6CCheat13StockCarCheatEv", 0x3C21E0, 0x1F8,
             false);
}
DT_TEST(batch2_gameplatform, cheat_stockcar2, "_ZN6CCheat14StockCar2CheatEv") {
    runCheat(c, "_ZN6CCheat14StockCar2CheatEv", 0x3C21E8,
             0x1F9, false);
}
DT_TEST(batch2_gameplatform, cheat_stockcar3, "_ZN6CCheat14StockCar3CheatEv") {
    runCheat(c, "_ZN6CCheat14StockCar3CheatEv", 0x3C21F0,
             0x1F6, false);
}
DT_TEST(batch2_gameplatform, cheat_stockcar4, "_ZN6CCheat14StockCar4CheatEv") {
    runCheat(c, "_ZN6CCheat14StockCar4CheatEv", 0x3C21F8,
             0x1F7, false);
}
DT_TEST(batch2_gameplatform, cheat_hearse, "_ZN6CCheat11HearseCheatEv") {
    runCheat(c, "_ZN6CCheat11HearseCheatEv", 0x3C2200, 0x1BA,
             false);
}
DT_TEST(batch2_gameplatform, cheat_lovefist, "_ZN6CCheat13LovefistCheatEv") {
    runCheat(c, "_ZN6CCheat13LovefistCheatEv", 0x3C2208, 0x199,
             false);
}
DT_TEST(batch2_gameplatform, cheat_trashmaster, "_ZN6CCheat16TrashmasterCheatEv") {
    runCheat(c, "_ZN6CCheat16TrashmasterCheatEv", 0x3C2210,
             0x198, false);
}
DT_TEST(batch2_gameplatform, cheat_golfcart, "_ZN6CCheat13GolfcartCheatEv") {
    runCheat(c, "_ZN6CCheat13GolfcartCheatEv", 0x3C2218, 0x1C9,
             false);
}
DT_TEST(batch2_gameplatform, cheat_flyboy, "_ZN6CCheat11FlyboyCheatEv") {
    runCheat(c, "_ZN6CCheat11FlyboyCheatEv", 0x3C2914, 0x208,
             false);
}
DT_TEST(batch2_gameplatform, cheat_vortex, "_ZN6CCheat11VortexCheatEv") {
    runCheat(c, "_ZN6CCheat11VortexCheatEv", 0x3C291C, 0x21B,
             false);
}
DT_TEST(batch2_gameplatform, cheat_apache, "_ZN6CCheat11ApacheCheatEv") {
    runCheat(c, "_ZN6CCheat11ApacheCheatEv", 0x3C2F7C, 0x1A9,
             false);
}
DT_TEST(batch2_gameplatform, cheat_quad, "_ZN6CCheat9QuadCheatEv") {
    runCheat(c, "_ZN6CCheat9QuadCheatEv", 0x3C2F84, 0x1D7,
             false);
}
DT_TEST(batch2_gameplatform, cheat_tanker, "_ZN6CCheat11TankerCheatEv") {
    runCheat(c, "_ZN6CCheat11TankerCheatEv", 0x3C2F8C, 0x202,
             true);
}
DT_TEST(batch2_gameplatform, cheat_dozer, "_ZN6CCheat10DozerCheatEv") {
    runCheat(c, "_ZN6CCheat10DozerCheatEv", 0x3C30E0, 0x1E6,
             false);
}
DT_TEST(batch2_gameplatform, cheat_stuntplane, "_ZN6CCheat15StuntPlaneCheatEv") {
    runCheat(c, "_ZN6CCheat15StuntPlaneCheatEv", 0x3C30E8,
             0x201, false);
}
DT_TEST(batch2_gameplatform, cheat_monstertruck, "_ZN6CCheat17MonsterTruckCheatEv") {
    runCheat(c, "_ZN6CCheat17MonsterTruckCheatEv", 0x3C30F0,
             0x22C, false);
}

namespace {

// ---------- Rs preset/event ----------
struct RsCfg {
    int numViews = 3;
    int current = 0;
    bool camera = true;
    int event = 0;
    const char* param = nullptr;
    int appRet = 2;  // NOTPROCESSED
};
RsCfg g_rs;

void seedRs(Case& c, Script&) {
    // preset nodes fab19 stride 0x30, desc fab20
    char* nodes = static_cast<char*>(c.fabAt(19));
    const float vals[3][7] = {{1, 2, 3, 10, 20, 0.5f, 500},
                              {4, 5, 6, 30, 40, 1.5f, 600},
                              {7, 8, 9, 50, 60, 2.5f, 700}};
    for (int i = 0; i < 3; ++i) {
        char* n = nodes + i * 0x30;
        seedVec(n, 0, vals[i][0], vals[i][1], vals[i][2]);
        at<float>(n, 0x0C) = vals[i][3];
        at<float>(n, 0x10) = vals[i][4];
        at<float>(n, 0x14) = vals[i][5];
        at<float>(n, 0x18) = vals[i][6];
        char* desc = static_cast<char*>(c.fabAt(20)) + i * 64;
        std::snprintf(desc, 64, "View%d", i);
        at<void*>(n, 0x20) = desc;
        at<void*>(n, 0x28) =
            i < 2 ? static_cast<void*>(nodes + (i + 1) * 0x30)
                  : nullptr;
    }
    at<void*>(c.glob("PresetViews"), 0) =
        g_rs.numViews ? static_cast<void*>(nodes) : nullptr;
    at<i32>(c.glob("NumPresetViews"), 0) = g_rs.numViews;
    at<i32>(c.glob("CurrentPresetView"), 0) = g_rs.current;
    seedVec(c.glob("Xaxis"), 0, 1, 0, 0);
    seedVec(c.glob("Yaxis"), 0, 0, 1, 0);
    std::strcpy(static_cast<char*>(c.glob("ViewsFileName")),
                "./views.txt");
    // camera fab14 frame fab15
    at<void*>(c.fabAt(14), 8) = c.fabAt(15);
    at<float>(c.fabAt(14), 0xA8) = 0.5f;
    at<float>(c.fabAt(14), 0xAC) = 500.0f;
    // LTM fab16: at = +Y, pos (10,20,30)
    seedMatrix(c.fabAt(16), 10, 20, 30);
    // file interface fab82
    void** fi = static_cast<void**>(c.fabAt(82));
    fi[1] = trampLabel("fiFopen");
    fi[2] = trampLabel("fiFclose");
    fi[5] = trampLabel("fiFgets");
    fi[6] = trampLabel("fiFputs");
    // engine fab18 string fns
    char* eng = static_cast<char*>(c.fabAt(18));
    at<void*>(eng, 0x1D0) = trampLabel("engSprintf");
    at<void*>(eng, 0x1E0) = trampLabel("engStrcpy");
    at<void*>(eng, 0x1F0) = trampLabel("engStrcat");
    at<void*>(eng, 0x220) = trampLabel("engStrlen");
    at<void*>(eng, 0x240) = trampLabel("engSscanf");
    at<void*>(c.glob("RwEngineInstance"), 0) = c.fabAt(18);
    // RsGlobal
    char* g = static_cast<char*>(c.glob("RsGlobal"));
    std::memset(g, 0, 0x50);
    at<i32>(g, 8) = 800;
    at<i32>(g, 12) = 600;
    at<void*>(g, 0x28) = trampLabel("kbHandler");
}

void snapRs(Case& c, Script&) {
    snapI32(c, "current", c.glob("CurrentPresetView"), 0);
    snapI32(c, "numViews", c.glob("NumPresetViews"), 0);
    snapI32(c, "quit", c.glob("RsGlobal"), 20);
    void* head = at<void*>(c.glob("PresetViews"), 0);
    c.logLine("snap presetHead=" + c.tagOf(head));
    if (head) {
        snapVec(c, "headPos", head, 0);
        snapF32(c, "headNear", head, 0x14);
    }
}

std::vector<Script> rsPresetScripts(bool next) {
    std::vector<Script> out;
    auto mk = [&](const char* name, int current, int num,
                  bool cam) {
        Script sc;
        sc.name = name;
        sc.presets = {{"RwFrameRotate", {{1, 0, -1}}}};
        sc.want = {"RwFrameRotate"};
        (void)current; (void)num; (void)cam;
        out.push_back(sc);
    };
    mk("dari-0", 0, 3, true);
    mk("dari-1", 1, 3, true);
    mk("dari-terakhir", 2, 3, true);
    mk("dari-minus1", -1, 3, true);
    {
        Script sc;
        sc.name = "tanpa-view";
        sc.absent = {"RwFrameRotate"};
        out.push_back(sc);
    }
    {
        Script sc;
        sc.name = "tanpa-camera";
        sc.absent = {"RwFrameRotate"};
        out.push_back(sc);
    }
    {
        Script sc;
        sc.name = "mutasi-rotate";
        sc.want = {"RwFrameRotate"};
        sc.mutate = {"RwFrameRotate", 1, [](Case& c, Script&) {
                         at<i32>(c.glob("CurrentPresetView"), 0) =
                             99;
                     }};
        out.push_back(sc);
    }
    (void)next;
    return out;
}

void runRsPreset(dt::Ctx& ctx, const char* mangled, u32 addr,
                 bool next) {
    Case c(ctx);
    std::string rev = std::string("rev_") + mangled;
    if (!setupCase(c, mangled, addr, rev.c_str())) return;
    c.seed = seedRs;
    c.snapshot = snapRs;
    c.invoke = [](Case& cc, Script&) {
        auto fn = reinterpret_cast<i32 (*)(void*)>(
            cc.fn[cc.side]);
        i32 r = fn(g_rs.camera ? cc.fabAt(14) : nullptr);
        cc.logLine("ret=" + std::to_string(r));
    };
    struct Cfg { int cur, num; bool cam; };
    Cfg cfgs[] = {{0, 3, true}, {1, 3, true}, {2, 3, true},
                  {-1, 3, true}, {0, 0, true}, {0, 3, false},
                  {1, 3, true}};
    auto scripts = rsPresetScripts(next);
    for (size_t i = 0; i < scripts.size(); ++i) {
        g_rs = RsCfg{};
        g_rs.current = cfgs[i].cur;
        g_rs.numViews = cfgs[i].num;
        g_rs.camera = cfgs[i].cam;
        std::vector<Script> one = {scripts[i]};
        runScripts(c, one);
    }
    teardownCase(c);
}

}  // namespace

DT_TEST(batch2_gameplatform, rs_next_preset, "_Z19RsSetNextPresetViewP8RwCamera") {
    runRsPreset(c, "_Z19RsSetNextPresetViewP8RwCamera", 0x5D4E6C, true);
}
DT_TEST(batch2_gameplatform, rs_prev_preset, "_Z23RsSetPreviousPresetViewP8RwCamera") {
    runRsPreset(c, "_Z23RsSetPreviousPresetViewP8RwCamera", 0x5D4EB8, false);
}

namespace {

void runRsSave(dt::Ctx& ctx) {
    Case c(ctx);
    if (!setupCase(c, "_Z16RsSavePresetViewP8RwCamera", 0x5D52C0,
                   "rev__Z16RsSavePresetViewP8RwCamera"))
        return;
    c.seed = seedRs;
    c.snapshot = snapRs;
    c.invoke = [](Case& cc, Script&) {
        auto fn = reinterpret_cast<i32 (*)(void*)>(
            cc.fn[cc.side]);
        i32 r = fn(cc.fabAt(14));
        cc.logLine("ret=" + std::to_string(r));
    };
    auto base = [&](const char* name) {
        Script sc;
        sc.name = name;
        sc.presets = {
            {"RwOsGetFileInterface", {{0, 0, 82}}},
            {"fiFopen", {{0, 0, 91}}},
            {"fiFputs", {{1, 0, -1}}},
            {"fiFclose", {{0, 0, -1}}},
            {"RwFrameGetLTM", {{0, 0, 16}}},
        };
        return sc;
    };
    {
        Script sc = base("sukses-reload");
        sc.lines = {"1 2 3 10 20 0.5 500 View0\n",
                    "4 5 6 30 40 1.5 600 View1\n"};
        sc.want = {"fiFputs", "fiFopen"};
        g_rs = RsCfg{};
        std::vector<Script> one = {sc};
        runScripts(c, one);
    }
    {
        Script sc = base("fopen-gagal");
        sc.presets[1] = {"fiFopen", {{-1, 0, -1}}};
        sc.want = {"psErrorMessage"};
        g_rs = RsCfg{};
        std::vector<Script> one = {sc};
        runScripts(c, one);
    }
    {
        Script sc = base("fputs-gagal");
        sc.presets[2] = {"fiFputs", {{0, 0, -1}}};
        sc.want = {"psErrorMessage"};
        g_rs = RsCfg{};
        std::vector<Script> one = {sc};
        runScripts(c, one);
    }
    {
        Script sc = base("tanpa-file-interface");
        sc.presets[0] = {"RwOsGetFileInterface", {{-1, 0, -1}}};
        sc.absent = {"fiFopen"};
        g_rs = RsCfg{};
        std::vector<Script> one = {sc};
        runScripts(c, one);
    }
    {
        Script sc = base("mutasi-fputs");
        sc.lines = {"1 2 3 10 20 0.5 500 View0\n"};
        sc.mutate = {"fiFputs", 1, [](Case& cc, Script&) {
                         at<float>(cc.fabAt(14), 0xA8) = 9.0f;
                     }};
        g_rs = RsCfg{};
        std::vector<Script> one = {sc};
        runScripts(c, one);
    }
    teardownCase(c);
}

void runRsEvent(dt::Ctx& ctx) {
    Case c(ctx);
    if (!setupCase(c, "_Z14RsEventHandler7RsEventPv", 0x5D49A4,
                   "rev__Z14RsEventHandler7RsEventPv"))
        return;
    c.seed = seedRs;
    c.snapshot = snapRs;
    c.invoke = [](Case& cc, Script&) {
        auto fn = reinterpret_cast<i32 (*)(i32, void*)>(
            cc.fn[cc.side]);
        void* param = g_rs.param
                          ? static_cast<void*>(cc.fabAt(39))
                          : nullptr;
        if (g_rs.param)
            std::strcpy(static_cast<char*>(cc.fabAt(39)),
                        g_rs.param);
        i32 r = fn(g_rs.event, param);
        cc.logLine("ret=" + std::to_string(r));
    };
    struct Ev { const char* name; int ev; int appRet;
                const char* param; const char* want; };
    Ev evs[] = {
        {"quit-processed", 30, 1, nullptr, "AppEventHandler"},
        {"quit-notprocessed", 30, 2, nullptr, "AppEventHandler"},
        {"input-attach", 1, 2, nullptr, "AppEventHandler(2"},
        {"plugin-attach", 2, 2, nullptr, "AppEventHandler"},
        {"register-loader", 3, 2, nullptr, "AppEventHandler"},
        {"frontend-idle", 10, 2, nullptr, "AppEventHandler"},
        {"rw-initialize", 21, 2, nullptr, "RwEngineInit"},
        {"rw-terminate", 22, 2, nullptr, "RwEngineStop"},
        {"select-device", 23, 2, nullptr, "psSelectDevice"},
        {"initialize", 24, 2, nullptr, "psInitialize"},
        {"terminate", 25, 2, nullptr, "psTerminate"},
        {"cmdline-vms", 37, 2, "-vms", "strcmp"},
        {"cmdline-lain", 37, 2, "-x", "strcmp"},
        {"unknown", 99, 2, nullptr, "AppEventHandler"},
        {"error-awal", 9, 0, nullptr, "AppEventHandler"},
    };
    for (auto& e : evs) {
        Script sc;
        sc.name = e.name;
        sc.presets = {
            {"AppEventHandler",
             {{e.appRet, 0, -1}, {2, 0, -1}, {1, 0, -1},
              {1, 0, -1}, {2, 0, -1}, {1, 0, -1}}},
            {"RwEngineInit", {{1, 0, -1}}},
            {"RwEngineOpen", {{1, 0, -1}}},
            {"RwEngineStart", {{1, 0, -1}}},
            {"psSelectDevice", {{1, 0, -1}}},
            {"psInitialize", {{1, 0, -1}}},
        };
        sc.want = {e.want};
        g_rs = RsCfg{};
        g_rs.event = e.ev;
        g_rs.param = e.param;
        std::vector<Script> one = {sc};
        runScripts(c, one);
    }
    // RWINITIALIZE gagal di EngineOpen + mutasi.
    {
        Script sc;
        sc.name = "rw-init-gagal-mutasi";
        sc.presets = {
            {"AppEventHandler",
             {{2, 0, -1}, {1, 0, -1}, {1, 0, -1}}},
            {"RwEngineInit", {{1, 0, -1}}},
            {"RwEngineOpen", {{0, 0, -1}}},
        };
        sc.want = {"RwEngineTerm"};
        sc.mutate = {"RwEngineInit", 1, [](Case& cc, Script&) {
                         at<i32>(cc.glob("RsGlobal"), 20) = 7;
                     }};
        g_rs = RsCfg{};
        g_rs.event = 21;
        std::vector<Script> one = {sc};
        runScripts(c, one);
    }
    teardownCase(c);
}

}  // namespace

DT_TEST(batch2_gameplatform, rs_save_preset, "_Z16RsSavePresetViewP8RwCamera") {
    runRsSave(c);
}
DT_TEST(batch2_gameplatform, rs_event_handler, "_Z14RsEventHandler7RsEventPv") {
    runRsEvent(c);
}

namespace {

// ---------- CdStream ----------
void seedCd(Case& c, Script&) {
    std::memset(c.glob("gCdImageNames"), 'A', 2048);
    at<void*>(c.glob("cdSemaphore"), 0) = c.fabAt(59);
    at<i32>(c.glob("gNumChannels"), 0) = 99;
    at<void*>(c.glob("gpReadInfo"), 0) = c.fabAt(22);
    // queue fab21 mem
    at<void*>(c.glob("gChannelRequestQ.pMem"), 0) =
        c.fabAt(21);
    at<i32>(c.glob("gChannelRequestQ.first"), 0) = 0;
    at<i32>(c.glob("gChannelRequestQ.last"), 0) = 3;
    at<i32>(c.glob("gChannelRequestQ.size"), 0) = 4;
    i32* qm = static_cast<i32*>(c.fabAt(21));
    qm[0] = 1; qm[1] = 0; qm[2] = 2; qm[3] = 0;
    // read infos fab22 stride 0x30
    for (int i = 0; i < 3; ++i) {
        char* in = static_cast<char*>(c.fabAt(22)) + i * 0x30;
        at<u32>(in, 0) = static_cast<u32>(i + 2);   // posn
        at<u32>(in, 4) = static_cast<u32>(i + 1);   // size
        at<void*>(in, 8) = c.fabAt(60 + i);         // buffer
        at<u8>(in, 0x11) = i == 1 ? 1 : 0;          // sync
        at<i32>(in, 0x14) = i == 2 ? 5 : 0;         // error
        at<void*>(in, 0x18) = c.fabAt(63 + i);      // semaphore
        at<void*>(in, 0x20) = c.fabAt(66 + i);      // mutex
        at<void*>(in, 0x28) = c.fabAt(69 + i);      // file
    }
}

void snapCd(Case& c, Script&) {
    snapI32(c, "numChannels", c.glob("gNumChannels"), 0);
    snapPtr(c, "gpReadInfo", c.glob("gpReadInfo"), 0);
    snapPtr(c, "cdSemaphore", c.glob("cdSemaphore"), 0);
    snapPtr(c, "cdThread", c.glob("cdThread"), 0);
    snapI32(c, "qFirst", c.glob("gChannelRequestQ.first"),
            0);
    snapI32(c, "qLast", c.glob("gChannelRequestQ.last"), 0);
    snapI32(c, "qSize", c.glob("gChannelRequestQ.size"), 0);
    snapBytes(c, "name0", c.glob("gCdImageNames"), 0, 4);
    for (int i = 0; i < 3; ++i) {
        char* in = static_cast<char*>(c.fabAt(22)) + i * 0x30;
        char nm[32];
        std::snprintf(nm, sizeof nm, "info%dsize", i);
        snapI32(c, nm, in, 4);
        std::snprintf(nm, sizeof nm, "info%d err", i);
        snapI32(c, nm, in, 0x14);
    }
}

void runCdInit(dt::Ctx& ctx) {
    Case c(ctx);
    if (!setupCase(c, "_Z12CdStreamIniti", 0x38AB1C,
                   "rev__Z12CdStreamIniti"))
        return;
    c.seed = seedCd;
    c.snapshot = snapCd;
    static int numCh = 3;
    c.invoke = [](Case& cc, Script&) {
        auto fn = reinterpret_cast<i32 (*)(i32)>(cc.fn[cc.side]);
        i32 r = fn(numCh);
        cc.logLine("ret=" + std::to_string(r));
    };
    auto base = [&](const char* name, int n) {
        Script sc;
        sc.name = name;
        sc.presets = {
            {"OS_SemaphoreCreate",
             {{0, 0, 59}, {0, 0, 59}, {0, 0, 59}, {0, 0, 59}}},
            {"OS_MutexCreate",
             {{0, 0, 66}, {0, 0, 67}, {0, 0, 68}}},
            {"OS_ThreadLaunch", {{0, 0, 72}}},
        };
        numCh = n;
        return sc;
    };
    {
        Script sc = base("tiga-channel", 3);
        sc.want = {"OS_ThreadLaunch", "StartTexdbThread"};
        std::vector<Script> one = {sc};
        runScripts(c, one);
    }
    {
        Script sc = base("satu-channel", 1);
        sc.want = {"OS_ThreadLaunch"};
        std::vector<Script> one = {sc};
        runScripts(c, one);
    }
    {
        Script sc = base("mutex-gagal", 3);
        sc.presets[1] = {"OS_MutexCreate",
                         {{0, 0, 66}, {-1, 0, -1}}};
        sc.absent = {"OS_ThreadLaunch"};
        std::vector<Script> one = {sc};
        runScripts(c, one);
    }
    {
        Script sc = base("thread-gagal-mutasi", 2);
        sc.presets[2] = {"OS_ThreadLaunch", {{-1, 0, -1}}};
        sc.mutate = {"OS_MutexCreate", 1, [](Case& cc, Script&) {
                         at<i32>(cc.glob("gNumChannels"), 0) = 7;
                     }};
        std::vector<Script> one = {sc};
        runScripts(c, one);
    }
    teardownCase(c);
}

void runCdThread(dt::Ctx& ctx) {
    Case c(ctx);
    if (!setupCase(c, "_Z14CdStreamThreadPv", 0x38AA00,
                   "rev__Z14CdStreamThreadPv"))
        return;
    c.seed = seedCd;
    c.snapshot = snapCd;
    c.invoke = [](Case& cc, Script&) {
        auto fn = reinterpret_cast<void (*)(void*)>(
            cc.fn[cc.side]);
        sigjmp_buf jb;
        cc.jump = &jb;
        cc.jumpAtWait = 4;  // 3 iterasi lalu longjmp
        cc.waitCount = 0;
        if (sigsetjmp(jb, 1) == 0) fn(nullptr);
        cc.jump = nullptr;
        cc.logLine("thread-interrupted");
    };
    {
        Script sc;
        sc.name = "tiga-iterasi";
        sc.presets = {{"OS_FileRead", {{0, 0, -1}, {9, 0, -1}}}};
        sc.want = {"OS_FileSetPosition", "OS_SemaphorePost",
                   "thread-interrupted"};
        sc.mutate = {"OS_FileRead", 1, [](Case& cc, Script&) {
                         char* in = static_cast<char*>(
                                        cc.fabAt(22)) +
                                    0;
                         at<i32>(in, 0x14) = 3;
                     }};
        std::vector<Script> one = {sc};
        runScripts(c, one);
    }
    teardownCase(c);
}

}  // namespace

DT_TEST(batch2_gameplatform, cdstream_init, "_Z12CdStreamIniti") {
    runCdInit(c);
}
DT_TEST(batch2_gameplatform, cdstream_thread, "_Z14CdStreamThreadPv") {
    runCdThread(c);
}

namespace {

// ---------- CShopping ----------
void seedShop(Case& c, Script&) {
    // section names fab56 stride 64
    const char* names[11] = {"None",    "CarMods", "CarPaintJobs",
                             "Furniture", "Clothes", "Haircuts",
                             "Tattoos", "Gifts",   "Food",
                             "Weapons", "Property"};
    void** sn = static_cast<void**>(
        c.glob("_ZN9CShopping15ms_sectionNamesE"));
    for (int i = 0; i < 11; ++i) {
        char* s = static_cast<char*>(c.fabAt(56)) + i * 64;
        std::strcpy(s, names[i]);
        sn[i] = s;
    }
    // sentinel keys/bought/prices
    u32* keys = static_cast<u32*>(c.glob("_ZN9CShopping7ms_keysE"));
    for (int i = 0; i < 560; ++i) keys[i] = 0xDEAD0000 + i;
    u8* bought = static_cast<u8*>(
        c.glob("_ZN9CShopping13ms_bHasBoughtE"));
    for (int i = 0; i < 560; ++i) bought[i] = 1;
    std::memset(c.glob("_ZN9CShopping9ms_pricesE"), 0, 300 * 0x18);
    std::memset(c.glob("_ZN9CShopping17ms_priceModifiersE"), 0,
                20 * 8);
    at<i32>(c.glob("_ZN9CShopping21ms_priceSectionLoadedE"), 0) =
        0;
    at<i32>(c.glob("_ZN9CShopping12ms_numPricesE"), 0) = 0;
    at<i32>(c.glob("_ZN9CShopping20ms_numPriceModifiersE"), 0) =
        0;
    at<i32>(c.glob("_ZN9CShopping17ms_numItemsInShopE"), 0) = 0;
    at<u32>(c.glob("_ZN9CShopping18ms_numBuyableItemsE"), 0) = 0;
    std::strcpy(static_cast<char*>(
                    c.glob("_ZN9CShopping13ms_shopLoadedE")),
                "none");
    // model info untuk IsValidMod
    void** ptrs = static_cast<void**>(
        c.glob("_ZN10CModelInfo16ms_modelInfoPtrsE"));
    for (int i = 0; i < 720; ++i) ptrs[i] = nullptr;
    for (int m = 400; m < 650; ++m) {
        char* mi = static_cast<char*>(c.fabAt(55)) +
                   (m - 400) * 0x80;
        std::memset(mi, 0, 0x80);
        at<void*>(mi, 0x30) = c.fabAt(12);
        ptrs[m] = mi;
    }
    seedEntity(c, 2, 3, 10, 20, 30);
    at<i16>(c.fabAt(2), 0x32) = 400;
}

void snapShop(Case& c, Script&) {
    snapI32(c, "numBuyable",
            c.glob("_ZN9CShopping18ms_numBuyableItemsE"), 0);
    snapI32(c, "numPrices", c.glob("_ZN9CShopping12ms_numPricesE"),
            0);
    snapI32(c, "sectionLoaded",
            c.glob("_ZN9CShopping21ms_priceSectionLoadedE"), 0);
    snapI32(c, "numItems",
            c.glob("_ZN9CShopping17ms_numItemsInShopE"), 0);
    c.logLine(std::string("snap shopLoaded=") +
              static_cast<const char*>(
                  c.glob("_ZN9CShopping13ms_shopLoadedE")));
    u32* keys = static_cast<u32*>(c.glob("_ZN9CShopping7ms_keysE"));
    for (int i = 0; i < 6; ++i)
        c.logLine("snap key" + std::to_string(i) + "=" +
                  std::to_string(keys[i]));
    char* prices =
        static_cast<char*>(c.glob("_ZN9CShopping9ms_pricesE"));
    for (int i = 0; i < 4; ++i) {
        char* p = prices + i * 0x18;
        c.logLine("snap price" + std::to_string(i) +
                  " key=" + std::to_string(atc<i32>(p, 0)) +
                  " price=" + std::to_string(atc<i32>(p, 4)) +
                  " extra=" + std::to_string(atc<i32>(p, 8)) +
                  "/" + std::to_string(atc<i32>(p, 0xC)) +
                  " tag=" + std::string(p + 0x10, 8));
    }
    u32* contents = static_cast<u32*>(
        c.glob("_ZN9CShopping15ms_shopContentsE"));
    for (int i = 0; i < 6; ++i)
        c.logLine("snap content" + std::to_string(i) + "=" +
                  std::to_string(contents[i]));
    u8* bought = static_cast<u8*>(
        c.glob("_ZN9CShopping13ms_bHasBoughtE"));
    snapBytes(c, "bought0-5", bought, 0, 6);
    char* mods =
        static_cast<char*>(c.glob("_ZN9CShopping16ms_statModifiersE"));
    snapBytes(c, "statMod0", mods, 0, 16);
}

Script shopBase(const char* name) {
    Script sc;
    sc.name = name;
    sc.presets = {
        {"OpenFile", {{0, 0, 91}, {0, 0, 91}}},
        {"GetUppercaseKey", {{111, 0, -1}, {222, 0, -1},
                             {333, 0, -1}, {444, 0, -1}}},
        {"FindWeaponType", {{31, 0, -1}, {32, 0, -1}}},
        {"GetModelInfo", {{410, 0, 11}, {411, 0, 11}}},
        {"GetAnimationBlockIndex", {{-1, 0, -1}}},
        {"FindPlayerVehicle", {{0, 0, 2}}},
    };
    return sc;
}

}  // namespace

namespace {

void runLoadStats(dt::Ctx& ctx) {
    Case c(ctx);
    if (!setupCase(c, "_ZN9CShopping9LoadStatsEv", 0x42E06C,
                   "rev__ZN9CShopping9LoadStatsEv"))
        return;
    c.seed = seedShop;
    c.snapshot = snapShop;
    c.invoke = [](Case& cc, Script&) {
        auto fn = reinterpret_cast<void (*)()>(cc.fn[cc.side]);
        fn();
    };
    {
        Script sc = shopBase("clothes-weapons");
        sc.lines = {"prices", "Clothes", "shirt a b c 1 2 3 4",
                    "# comment", "", "end", "Weapons",
                    "pistol a b 5 6 7 8", "end", "end"};
        sc.want = {"OpenFile", "GetUppercaseKey",
                   "FindWeaponType"};
        std::vector<Script> one = {sc};
        runScripts(c, one);
    }
    {
        Script sc = shopBase("paintjobs-model");
        sc.lines = {"prices", "CarPaintJobs", "paint a 1 2 3 4",
                    "end", "Furniture", "chair a 5 6 7 8",
                    "end", "end"};
        sc.want = {"GetModelInfo"};
        sc.mutate = {"LoadLine", 3, [](Case& cc, Script&) {
                         at<u32>(cc.glob("_ZN9CShopping18ms_"
                                         "numBuyableItemsE"),
                                 0) = 0;
                     }};
        std::vector<Script> one = {sc};
        runScripts(c, one);
    }
    teardownCase(c);
}

void runLoadPrices(dt::Ctx& ctx) {
    Case c(ctx);
    if (!setupCase(c, "_ZN9CShopping10LoadPricesEPKc", 0x42E6C0,
                   "rev__ZN9CShopping10LoadPricesEPKc"))
        return;
    c.seed = seedShop;
    c.snapshot = snapShop;
    static const char* section = "Clothes";
    c.invoke = [](Case& cc, Script&) {
        auto fn = reinterpret_cast<void (*)(const char*)>(
            cc.fn[cc.side]);
        std::strcpy(static_cast<char*>(cc.fabAt(39)), section);
        fn(static_cast<const char*>(cc.fabAt(39)));
    };
    {
        Script sc = shopBase("clothes");
        section = "Clothes";
        sc.lines = {"prices", "Clothes",
                    "shirt TAG model 2 0 0 0 0 150", "end"};
        sc.want = {"OpenFile", "Suspend", "Resume"};
        std::vector<Script> one = {sc};
        runScripts(c, one);
    }
    {
        Script sc = shopBase("weapons-modifier");
        section = "Weapons";
        sc.lines = {"prices", "Weapons",
                    "pistol TAG 100 0 0 0 0 500", "end"};
        sc.mutate = {"LoadLine", 2, [](Case& cc, Script&) {
                         char* mods = static_cast<char*>(cc.glob(
                             "_ZN9CShopping17ms_priceModifiersE"));
                         at<i32>(mods, 0) = 31;
                         at<i32>(mods, 4) = 999;
                         at<i32>(cc.glob("_ZN9CShopping20ms_"
                                         "numPriceModifiersE"),
                                 0) = 1;
                     }};
        sc.want = {"FindWeaponType"};
        std::vector<Script> one = {sc};
        runScripts(c, one);
    }
    {
        Script sc = shopBase("tattoos");
        section = "Tattoos";
        sc.lines = {"prices", "Tattoos",
                    "tat TAG - texkey 0 0 0 0 75", "end"};
        std::vector<Script> one = {sc};
        runScripts(c, one);
    }
    teardownCase(c);
}

void runLoadShop(dt::Ctx& ctx) {
    Case c(ctx);
    if (!setupCase(c, "_ZN9CShopping8LoadShopEPKc", 0x42EB04,
                   "rev__ZN9CShopping8LoadShopEPKc"))
        return;
    c.seed = seedShop;
    c.snapshot = snapShop;
    static const char* shop = "clothesshop";
    c.invoke = [](Case& cc, Script&) {
        auto fn = reinterpret_cast<void (*)(const char*)>(
            cc.fn[cc.side]);
        std::strcpy(static_cast<char*>(cc.fabAt(39)), shop);
        fn(static_cast<const char*>(cc.fabAt(39)));
    };
    {
        Script sc = shopBase("type-clothes-item");
        shop = "clothesshop";
        sc.lines = {"shops", "clothesshop", "type Clothes",
                    "prices", "Clothes",
                    "shirt TAG model 2 0 0 0 0 150", "end",
                    "item shirt", "end"};
        sc.want = {"OpenFile"};
        std::vector<Script> one = {sc};
        runScripts(c, one);
    }
    {
        Script sc = shopBase("bought");
        shop = "bought";
        sc.mutate = {"Suspend", 1, [](Case& cc, Script&) {
                         u32* keys = static_cast<u32*>(
                             cc.glob("_ZN9CShopping7ms_keysE"));
                         keys[0] = 111;
                         keys[1] = 222;
                         at<u32>(cc.glob("_ZN9CShopping18ms_"
                                         "numBuyableItemsE"),
                                 0) = 2;
                         char* prices = static_cast<char*>(
                             cc.glob("_ZN9CShopping9ms_pricesE"));
                         at<i32>(prices, 0) = 111;
                         at<i32>(prices + 0x18, 0) = 222;
                         at<i32>(cc.glob("_ZN9CShopping12ms_"
                                         "numPricesE"),
                                 0) = 2;
                     }};
        std::vector<Script> one = {sc};
        runScripts(c, one);
    }
    {
        Script sc = shopBase("sudah-loaded");
        shop = "none";
        sc.absent = {"OpenFile"};
        std::vector<Script> one = {sc};
        runScripts(c, one);
    }
    teardownCase(c);
}

}  // namespace

DT_TEST(batch2_gameplatform, shopping_load_stats, "_ZN9CShopping9LoadStatsEv") {
    runLoadStats(c);
}
DT_TEST(batch2_gameplatform, shopping_load_prices, "_ZN9CShopping10LoadPricesEPKc") {
    runLoadPrices(c);
}
DT_TEST(batch2_gameplatform, shopping_load_shop, "_ZN9CShopping8LoadShopEPKc") {
    runLoadShop(c);
}

namespace {

// ---------- Events gdtor ----------
void seedEvents(Case& c, Script&) {
    seedVtable(c, 31);
    char* fr = static_cast<char*>(
        c.glob("_ZN24CInformFriendsEventQueue22ms_informFriends"
               "EventsE"));
    for (int i = 0; i < 8; ++i) {
        char* e = fr + i * 0x18;
        at<void*>(e, 0) = i % 3 ? c.fabAt(0) : nullptr;
        void* ev = c.fabAt(37) ;
        at<void*>(ev, 0) = c.fabAt(31);
        at<void*>(e, 8) = i % 2 ? ev : nullptr;
        at<i32>(e, 0x10) = 100 + i;
    }
    char* gr = static_cast<char*>(
        c.glob("_ZN22CInformGroupEventQueue20ms_informGroup"
               "EventsE"));
    for (int i = 0; i < 8; ++i) {
        char* e = gr + i * 0x20;
        at<void*>(e, 0) = i % 2 ? c.fabAt(0) : nullptr;
        at<void*>(e, 8) = c.fabAt(44);  // sentinel tak disentuh
        void* ev = c.fabAt(37);
        at<void*>(ev, 0) = c.fabAt(31);
        at<void*>(e, 0x10) = i % 3 ? ev : nullptr;
        at<i32>(e, 0x18) = 200 + i;
    }
}

void snapEvents(Case& c, Script&) {
    char* fr = static_cast<char*>(
        c.glob("_ZN24CInformFriendsEventQueue22ms_informFriends"
               "EventsE"));
    for (int i = 0; i < 8; ++i) {
        char* e = fr + i * 0x18;
        c.logLine("snap fr" + std::to_string(i) + " ped=" +
                  c.tagOf(at<void*>(e, 0)) + " ev=" +
                  c.tagOf(at<void*>(e, 8)) + " t=" +
                  std::to_string(atc<i32>(e, 0x10)));
    }
    char* gr = static_cast<char*>(
        c.glob("_ZN22CInformGroupEventQueue20ms_informGroup"
               "EventsE"));
    for (int i = 0; i < 8; ++i) {
        char* e = gr + i * 0x20;
        c.logLine("snap gr" + std::to_string(i) + " ped=" +
                  c.tagOf(at<void*>(e, 0)) + " ped2=" +
                  c.tagOf(at<void*>(e, 8)) + " ev=" +
                  c.tagOf(at<void*>(e, 0x10)) + " t=" +
                  std::to_string(atc<i32>(e, 0x18)));
    }
}

void runEventsGdtor(dt::Ctx& ctx, const char* claim, u32 addr,
                    const char* revName) {
    Case c(ctx);
    if (!setupCase(c, claim, addr, revName)) return;
    c.seed = seedEvents;
    c.snapshot = snapEvents;
    c.invoke = [](Case& cc, Script&) {
        auto fn = reinterpret_cast<void (*)()>(cc.fn[cc.side]);
        fn();
    };
    {
        Script sc;
        sc.name = "destroy-semua";
        sc.want = {"CleanUpOldReference", "vtEventDelete"};
        sc.mutate = {"CleanUpOldReference", 1,
                     [](Case& cc, Script&) {
                         // Tulis ulang slot ped; body tetap
                         // men-null-kan sesudah cleanup.
                         char* fr = static_cast<char*>(cc.glob(
                             "_ZN24CInformFriendsEventQueue22ms_"
                             "informFriendsEventsE"));
                         at<void*>(fr + 7 * 0x18, 0) =
                             cc.fabAt(44);
                         char* gr = static_cast<char*>(cc.glob(
                             "_ZN22CInformGroupEventQueue20ms_"
                             "informGroupEventsE"));
                         at<void*>(gr + 7 * 0x20, 0) =
                             cc.fabAt(44);
                     }};
        std::vector<Script> one = {sc};
        runScripts(c, one);
    }
    teardownCase(c);
}

}  // namespace

DT_TEST(batch2_gameplatform, events_gdtor_friends, "__cxx_global_array_dtor@0x233CD4") {
    runEventsGdtor(c, "__cxx_global_array_dtor", 0x233CD4,
                   "rev___cxx_global_array_dtor.EventsFree");
}
DT_TEST(batch2_gameplatform, events_gdtor_group, "__cxx_global_array_dtor.2@0x233E94") {
    runEventsGdtor(c, "__cxx_global_array_dtor.2", 0x233E94,
                   "rev___cxx_global_array_dtor.2.EventsFree");
}

namespace {

// ---------- CPathFind::LoadPathFindData ----------
void seedPathsEmpty(Case& c, Script&) {
    std::memset(c.glob("ThePaths"), 0, 0x4CA8);
    at<i32>(c.glob("ThePaths"), 0x458C) = 0;
}

void snapPaths(Case& c, Script&) {
    char* tp = static_cast<char*>(c.glob("ThePaths"));
    int region = 1;
    snapI32(c, "numNodes", tp, 0x1FC8 + region * 4);
    snapPtr(c, "pNodes", tp, 0x1008 + region * 8);
    snapPtr(c, "pLinks", tp, 0x1248 + region * 8);
    snapPtr(c, "pAdj", tp, 0x1488 + region * 8);
    snapI32(c, "oldAdj0", tp, 0x2568 + region * 64);
    snapI32(c, "newAdj0", tp, 0x3568 + region * 64);
    void* nodes = at<void*>(tp, 0x1008 + region * 8);
    if (nodes) snapBytes(c, "node0", nodes, 0, 0x28);
}

void runLoadPathFind(dt::Ctx& ctx) {
    Case c(ctx);
    if (!setupCase(c, "_ZN9CPathFind16LoadPathFindDataEP8RwStreami", 0x3DB4EC,
                   "rev__ZN9CPathFind16LoadPathFindDataEP8RwStreami"))
        return;
    c.seed = seedPathsEmpty;
    c.snapshot = snapPaths;
    c.invoke = [](Case& cc, Script&) {
        auto fn = reinterpret_cast<void (*)(void*, void*, i32)>(
            cc.fn[cc.side]);
        fn(cc.glob("ThePaths"), cc.fabAt(58), 1);
    };
    {
        Script sc;
        sc.name = "semua-nol";
        sc.presets = {{"RwStreamReadInt32",
                       {{0, 0, -1}, {0, 0, -1}, {0, 0, -1},
                        {0, 0, -1}, {0, 0, -1}}}};
        sc.want = {"RwStreamReadInt32", "Malloc"};
        std::vector<Script> one = {sc};
        runScripts(c, one);
    }
    {
        Script sc;
        sc.name = "node-link-adj";
        sc.presets = {{"RwStreamReadInt32",
                       {{3, 0, -1}, {2, 0, -1}, {1, 0, -1},
                        {2, 0, -1}, {4, 0, -1}}}};
        sc.want = {"RwStreamRead", "Malloc"};
        sc.mutate = {"RwStreamRead", 1, [](Case& cc, Script&) {
                         at<i32>(cc.glob("ThePaths"), 0x458C) =
                             0;
                     }};
        std::vector<Script> one = {sc};
        runScripts(c, one);
    }
    teardownCase(c);
}

}  // namespace

DT_TEST(batch2_gameplatform, pathfind_load_data, "_ZN9CPathFind16LoadPathFindDataEP8RwStreami") {
    runLoadPathFind(c);
}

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
void runCar(dt::Ctx& ctx, const char* mangled, u32 addr,
            InvokeFn invoke, std::vector<Script> scripts) {
    Case c(ctx);
    std::string rev = std::string("rev_") + mangled;
    if (!setupCase(c, mangled, addr, rev.c_str())) return;
    c.seed = seedCarCtrl;
    c.snapshot = snapCarCtrl;
    c.invoke = invoke;
    runScripts(c, scripts);
    teardownCase(c);
}

void* vehOf(Case& c) { return c.fabAt(2); }
float* outF(Case& c, int i) {
    return static_cast<float*>(c.fabAt(40)) + i;
}

}  // namespace

DT_TEST(batch2_gameplatform, car_gen_coors2, "_ZN8CCarCtrl25GenerateCarCreationCoors2E7CVectorfffbffPS0_P12CNodeAddressS3_Pfbb") {
    auto invoke = [](Case& c, Script&) {
        struct Vec { float x, y, z; };
        auto fn = reinterpret_cast<bool (*)(
            Vec, float, float, float, bool, float, float, Vec*,
            i32*, i32*, float*, bool, bool)>(c.fn[c.side]);
        Vec center{0, 0, 30};
        bool r = fn(center, 50, 10, 100, true, 0, 1,
                    reinterpret_cast<Vec*>(c.fabAt(40)),
                    reinterpret_cast<i32*>(c.fabAt(40)) + 4,
                    reinterpret_cast<i32*>(c.fabAt(40)) + 5,
                    outF(c, 6), true, false);
        c.logLine("ret=" + std::to_string(r));
    };
    Script a = carBase("update-node");
    a.want = {"Find2NodesForCarCreation"};
    Script b = carBase("mutasi-rand");
    b.mutate = {"rand", 1, [](Case& c, Script&) {
                    at<i32>(c.glob("StoredNearestNode"), 0) =
                        (1 << 16) | 4;
                }};
    runCar(c,
           "_ZN8CCarCtrl25GenerateCarCreationCoors2E7CVectorfffb"
           "ffPS0_P12CNodeAddressS3_Pfbb",
           0x3AAFCC, invoke, {a, b});
}
DT_TEST(batch2_gameplatform, car_gen_emergency, "_ZN8CCarCtrl28GenerateEmergencyServicesCarEv") {
    auto invoke = [](Case& c, Script&) {
        reinterpret_cast<void (*)()>(c.fn[c.side])();
    };
    Script a = carBase("ambulans");
    a.want = {"StreamAmbulanceAndMedic"};
    Script b = carBase("mutasi-gangwar");
    b.presets.push_back({"GangWarFightingGoingOn", {{1, 0, -1}}});
    b.absent = {"StreamAmbulanceAndMedic"};
    runCar(c, "_ZN8CCarCtrl28GenerateEmergencyServicesCarEv", 0x3ADA7C, invoke, {a, b});
}
DT_TEST(batch2_gameplatform, car_gen_one_emergency, "_ZN8CCarCtrl31GenerateOneEmergencyServicesCarEj7CVector") {
    auto invoke = [](Case& c, Script&) {
        struct Vec { float x, y, z; };
        auto fn = reinterpret_cast<void (*)(u32, Vec)>(
            c.fn[c.side]);
        fn(416, Vec{10, 20, 30});
    };
    Script a = carBase("ambulans-416");
    a.want = {"CAutomobile", "AddAmbulanceOccupants"};
    Script b = carBase("model-lain");
    b.want = {"CAutomobile"};
    runCar(c,
           "_ZN8CCarCtrl31GenerateOneEmergencyServicesCarEj7CVect"
           "or",
           0x3BF388, invoke, {a, b});
}
DT_TEST(batch2_gameplatform, car_pick_random, "_ZN8CCarCtrl20PickNextNodeRandomlyEP8CVehicle") {
    auto invoke = [](Case& c, Script&) {
        reinterpret_cast<void (*)(void*)>(c.fn[c.side])(vehOf(c));
    };
    Script a = carBase("pilih");
    a.want = {"rand"};
    Script b = carBase("mutasi-node");
    b.mutate = {"rand", 1, [](Case& c, Script&) {
                    at<i32>(c.fabAt(2), 0x4C4) = (1 << 16) | 5;
                }};
    runCar(c, "_ZN8CCarCtrl20PickNextNodeRandomlyEP8CVehicle", 0x3AE158, invoke, {a, b});
}
DT_TEST(batch2_gameplatform, car_create_police, "_ZN8CCarCtrl17CreatePoliceChaseEP8CVehiclei12CNodeAddress") {
    auto invoke = [](Case& c, Script&) {
        auto fn = reinterpret_cast<void (*)(void*, i32, i32)>(
            c.fn[c.side]);
        fn(vehOf(c), 1, (1 << 16) | 1);
    };
    Script a = carBase("sukses");
    a.want = {"AddPoliceCarOccupants"};
    Script b = carBase("ground-gagal");
    b.presets.push_back(
        {"ProcessVerticalLine", {{0, 0, -1}}});
    runCar(c,
           "_ZN8CCarCtrl17CreatePoliceChaseEP8CVehiclei12CNodeA"
           "ddress",
           0x3AEFB4, invoke, {a, b});
}
DT_TEST(batch2_gameplatform, car_create_convoy, "_ZN8CCarCtrl12CreateConvoyEP8CVehiclei") {
    auto invoke = [](Case& c, Script&) {
        auto fn = reinterpret_cast<void (*)(void*, i32)>(
            c.fn[c.side]);
        fn(vehOf(c), 1);
    };
    Script a = carBase("konvoi");
    a.want = {"rand", "CAutomobile"};
    Script b = carBase("mutasi-rand");
    b.mutate = {"rand", 1, [](Case& c, Script&) {
                    at<i16>(c.fabAt(2), 0x32) = 401;
                }};
    runCar(c, "_ZN8CCarCtrl12CreateConvoyEP8CVehiclei", 0x3AF450, invoke, {a, b});
}
DT_TEST(batch2_gameplatform, car_setup_occupants, "_ZN8CCarCtrl34SetUpDriverAndPassengersForVehicleEP8CVehicleiibbi") {
    auto invoke = [](Case& c, Script&) {
        auto fn = reinterpret_cast<void (*)(void*, i32, i32,
                                            bool, bool, i32)>(
            c.fn[c.side]);
        fn(vehOf(c), 1, 2, true, false, 0);
    };
    Script a = carBase("driver-passenger");
    a.want = {"SetUpDriver", "SetupPassenger"};
    Script b = carBase("passenger-null");
    b.presets.push_back({"SetupPassenger", {{-1, 0, -1}}});
    runCar(c,
           "_ZN8CCarCtrl34SetUpDriverAndPassengersForVehicleEP8"
           "CVehicleiibbi",
           0x3AF8B8, invoke, {a, b});
}
DT_TEST(batch2_gameplatform, car_join_road, "_ZN8CCarCtrl21JoinCarWithRoadSystemEP8CVehicle") {
    auto invoke = [](Case& c, Script&) {
        reinterpret_cast<void (*)(void*)>(c.fn[c.side])(vehOf(c));
    };
    Script a = carBase("join");
    a.want = {"FindNodeClosestToCoorsFavourDirection"};
    Script b = carBase("node-kosong");
    b.presets.push_back(
        {"FindNodeClosestToCoorsFavourDirection",
         {{0xFFFFFFFFLL, 0, -1}}});
    runCar(c, "_ZN8CCarCtrl21JoinCarWithRoadSystemEP8CVehicle", 0x3AFDD8, invoke, {a, b});
}
DT_TEST(batch2_gameplatform, car_remove_distant, "_ZN8CCarCtrl17RemoveDistantCarsEv") {
    auto invoke = [](Case& c, Script&) {
        reinterpret_cast<void (*)()>(c.fn[c.side])();
    };
    Script a = carBase("pool-isi");
    Script b = carBase("mutasi-pool");
    b.mutate = {"FindPlayerCentreOfWorld", 1,
                [](Case& c, Script&) {
                    u8* f = static_cast<u8*>(c.fabAt(10));
                    f[3] = 0x80;
                }};
    runCar(c, "_ZN8CCarCtrl17RemoveDistantCarsEv", 0x3B02F4,
           invoke, {a, b});
}
DT_TEST(batch2_gameplatform, car_possibly_remove, "_ZN8CCarCtrl21PossiblyRemoveVehicleEP8CVehicle") {
    auto invoke = [](Case& c, Script&) {
        reinterpret_cast<void (*)(void*)>(c.fn[c.side])(vehOf(c));
    };
    Script a = carBase("dekat");
    Script b = carBase("tidak-bisa-hapus");
    b.presets.push_back({"CanBeDeleted", {{0, 0, -1}}});
    runCar(c, "_ZN8CCarCtrl21PossiblyRemoveVehicleEP8CVehicle", 0x3B0410, invoke, {a, b});
}
DT_TEST(batch2_gameplatform, car_remove_pool_full, "_ZN8CCarCtrl27RemoveCarsIfThePoolGetsFullEv") {
    auto invoke = [](Case& c, Script&) {
        reinterpret_cast<void (*)()>(c.fn[c.side])();
    };
    Script a = carBase("frame-3");
    Script b = carBase("mutasi-frame");
    b.mutate = {"CanBeDeleted", 1, [](Case& c, Script&) {
                    at<u32>(c.glob("_ZN6CTimer14m_FrameCounterE"),
                            0) = 4;
                }};
    runCar(c, "_ZN8CCarCtrl27RemoveCarsIfThePoolGetsFullEv", 0x3B0920, invoke, {a, b});
}
DT_TEST(batch2_gameplatform, car_pick_strategy, "_ZN8CCarCtrl29PickNextNodeAccordingStrategyEP8CVehicle") {
    auto invoke = [](Case& c, Script&) {
        at<u8>(c.fabAt(2), 0x4EA) = 2;
        auto r = reinterpret_cast<i32 (*)(void*)>(c.fn[c.side])(
            vehOf(c));
        c.logLine("ret=" + std::to_string(r));
    };
    Script a = carBase("mode-chase");
    Script b = carBase("mode-default");
    b.mutate = {"rand", 1, [](Case& c, Script&) {
                    at<u8>(c.fabAt(2), 0x4EA) = 0;
                }};
    runCar(c,
           "_ZN8CCarCtrl29PickNextNodeAccordingStrategyEP8CVehi"
           "cle",
           0x3B1188, invoke, {a, b});
}
DT_TEST(batch2_gameplatform, car_drag_point, "_ZN8CCarCtrl14DragCarToPointEP8CVehicleP7CVector") {
    auto invoke = [](Case& c, Script&) {
        seedVec(c.fabAt(40), 0, 30, 40, 30);
        reinterpret_cast<void (*)(void*, void*)>(c.fn[c.side])(
            vehOf(c), c.fabAt(40));
    };
    Script a = carBase("drag");
    a.presets.push_back(
        {"ProcessLineSphere", {{1, 1.0f, -1}}});
    Script b = carBase("sphere-miss");
    b.presets.push_back(
        {"ProcessLineSphere", {{0, 0, -1}}});
    runCar(c, "_ZN8CCarCtrl14DragCarToPointEP8CVehicleP7CVector", 0x3B12C8, invoke, {a, b});
}
DT_TEST(batch2_gameplatform, car_max_speed, "_ZN8CCarCtrl35FindMaximumSpeedForThisCarInTrafficEP8CVehicle") {
    auto invoke = [](Case& c, Script&) {
        auto r = reinterpret_cast<float (*)(void*)>(
            c.fn[c.side])(vehOf(c));
        c.logLine("ret=" + fmtF(r));
    };
    Script a = carBase("sektor-isi");
    Script b = carBase("mutasi-scan");
    b.mutate = {"ClearScanCodes", 1, [](Case& c, Script&) {
                    at<u16>(c.glob("_ZN6CWorld19ms_nCurrentScan"
                                   "CodeE"),
                            0) = 11;
                }};
    runCar(c,
           "_ZN8CCarCtrl35FindMaximumSpeedForThisCarInTrafficEP"
           "8CVehicle",
           0x3B17A8, invoke, {a, b});
}
DT_TEST(batch2_gameplatform, car_slow_peds, "_ZN8CCarCtrl28SlowCarDownForPedsSectorListER8CPtrListP8CVehicleffffPff") {
    auto invoke = [](Case& c, Script&) {
        void* list = static_cast<char*>(c.glob(
                         "_ZN6CWorld17ms_aRepeatSectorsE")) +
                     0;
        // cari list ped terisi: pakai fab50 langsung
        void* head = c.fabAt(50);
        (void)list;
        auto fn = reinterpret_cast<void (*)(void*, void*, float,
                                            float, float, float,
                                            float*, float)>(
            c.fn[c.side]);
        *outF(c, 0) = 20.0f;
        fn(head, vehOf(c), 10, 20, 0, 1, outF(c, 0), 5.0f);
        c.logLine("speed=" + fmtF(*outF(c, 0)));
    };
    Script a = carBase("ped-depan");
    Script b = carBase("speed-nol");
    runCar(c,
           "_ZN8CCarCtrl28SlowCarDownForPedsSectorListER8CPtrLi"
           "stP8CVehicleffffPff",
           0x3B1B9C, invoke, {a, b});
}
DT_TEST(batch2_gameplatform, car_scan_ped, "_ZN8CCarCtrl16ScanForPedDangerEP8CVehicle") {
    auto invoke = [](Case& c, Script&) {
        reinterpret_cast<void (*)(void*)>(c.fn[c.side])(vehOf(c));
    };
    Script a = carBase("scan");
    Script b = carBase("mutasi-driver");
    b.mutate = {"FindPlayerVehicle", 1, [](Case& c, Script&) {
                    at<void*>(c.fabAt(2), 0x5A0) = nullptr;
                }};
    runCar(c, "_ZN8CCarCtrl16ScanForPedDangerEP8CVehicle", 0x3B237C, invoke, {a, b});
}
DT_TEST(batch2_gameplatform, car_slow_other, "_ZN8CCarCtrl22SlowCarDownForOtherCarEP7CEntityP8CVehiclePff") {
    auto invoke = [](Case& c, Script&) {
        auto fn = reinterpret_cast<void (*)(void*, void*,
                                            float*, float)>(
            c.fn[c.side]);
        *outF(c, 0) = 20.0f;
        fn(c.fabAt(4), vehOf(c), outF(c, 0), 5.0f);
        c.logLine("speed=" + fmtF(*outF(c, 0)));
    };
    Script a = carBase("mobil-depan");
    Script b = carBase("mutasi-speed");
    b.mutate = {"FindPlayerVehicle", 1, [](Case& c, Script&) {
                    seedVec(c.fabAt(4), 0x08, 500, 20, 30);
                }};
    runCar(c,
           "_ZN8CCarCtrl22SlowCarDownForOtherCarEP7CEntityP8CVe"
           "hiclePff",
           0x3B256C, invoke, {a, b});
}
DT_TEST(batch2_gameplatform, car_weave_angle, "_ZN8CCarCtrl30FindAngleToWeaveThroughTrafficEP8CVehicleP9CPhysicalfff") {
    auto invoke = [](Case& c, Script&) {
        auto fn = reinterpret_cast<float (*)(void*, void*,
                                             float, float, float)>(
            c.fn[c.side]);
        float r = fn(vehOf(c), c.fabAt(4), 0.0f, -0.5f, 0.5f);
        c.logLine("ret=" + fmtF(r));
    };
    Script a = carBase("weave");
    Script b = carBase("mutasi-sector");
    b.mutate = {"ClearScanCodes", 1, [](Case& c, Script&) {
                    std::memset(c.glob("_ZN6CWorld17ms_aRepeat"
                                       "SectorsE"),
                                0, 256 * 0x18);
                }};
    runCar(c,
           "_ZN8CCarCtrl30FindAngleToWeaveThroughTrafficEP8CVeh"
           "icleP9CPhysicalfff",
           0x3B2E3C, invoke, {a, b});
}
DT_TEST(batch2_gameplatform, car_pick_chase, "_ZN8CCarCtrl22PickNextNodeToChaseCarEP8CVehiclefffS1_") {
    auto invoke = [](Case& c, Script&) {
        auto fn = reinterpret_cast<void (*)(void*, float, float,
                                            float, void*)>(
            c.fn[c.side]);
        fn(vehOf(c), 200, 20, 30, c.fabAt(4));
    };
    Script a = carBase("chase");
    Script b = carBase("mutasi-target");
    b.mutate = {"rand", 1, [](Case& c, Script&) {
                    at<i32>(c.fabAt(2), 0x4C4) = (1 << 16) | 6;
                }};
    runCar(c,
           "_ZN8CCarCtrl22PickNextNodeToChaseCarEP8CVehiclefffS"
           "1_",
           0x3B3A5C, invoke, {a, b});
}
DT_TEST(batch2_gameplatform, car_pick_follow, "_ZN8CCarCtrl24PickNextNodeToFollowPathEP8CVehicle") {
    auto invoke = [](Case& c, Script&) {
        at<i16>(c.fabAt(2), 0x548) = 2;
        at<i32>(c.fabAt(2), 0x528) = (1 << 16) | 2;
        at<i32>(c.fabAt(2), 0x52C) = (1 << 16) | 3;
        reinterpret_cast<void (*)(void*)>(c.fn[c.side])(vehOf(c));
    };
    Script a = carBase("path-ada");
    Script b = carBase("path-kosong");
    b.mutate = {"RemoveOnePathNode", 1, [](Case& c, Script&) {
                    at<i16>(c.fabAt(2), 0x548) = 0;
                }};
    runCar(c, "_ZN8CCarCtrl24PickNextNodeToFollowPathEP8CVehicle", 0x3B41E0, invoke, {a, b});
}
DT_TEST(batch2_gameplatform, car_appropriate_node, "_ZN8CCarCtrl23IsThisAnAppropriateNodeEP8CVehicle12CNodeAddressS2_S2_bb") {
    auto invoke = [](Case& c, Script&) {
        auto fn = reinterpret_cast<bool (*)(void*, i32, i32,
                                            i32, bool, bool)>(
            c.fn[c.side]);
        bool r = fn(vehOf(c), (1 << 16) | 0, (1 << 16) | 1,
                    (1 << 16) | 2, false, true);
        c.logLine("ret=" + std::to_string(r));
    };
    Script a = carBase("node-lurus");
    Script b = carBase("law-enforcement");
    b.presets.push_back(
        {"IsLawEnforcementVehicle", {{1, 0, -1}}});
    runCar(c,
           "_ZN8CCarCtrl23IsThisAnAppropriateNodeEP8CVehicle12C"
           "NodeAddressS2_S2_bb",
           0x3B47E0, invoke, {a, b});
}
DT_TEST(batch2_gameplatform, car_path_direction, "_ZN8CCarCtrl17FindPathDirectionE12CNodeAddressS0_S0_Pb") {
    auto invoke = [](Case& c, Script&) {
        auto fn = reinterpret_cast<i32 (*)(i32, i32, i32,
                                           bool*)>(c.fn[c.side]);
        bool uturn = false;
        i32 r = fn((1 << 16) | 0, (1 << 16) | 1, (1 << 16) | 2,
                   &uturn);
        c.logLine("ret=" + std::to_string(r) +
                  " uturn=" + std::to_string(uturn));
        // Mutasi antar panggilan (daun tanpa sink).
        char* n = static_cast<char*>(c.fabAt(23)) + 2 * 0x28;
        at<i16>(n, 0x10) = 0;
        at<i16>(n, 0x12) = static_cast<i16>(80 * 8);
        r = fn((1 << 16) | 0, (1 << 16) | 1, (1 << 16) | 2,
               &uturn);
        c.logLine("ret2=" + std::to_string(r) +
                  " uturn=" + std::to_string(uturn));
        r = fn(0xFFFFFFFF, (1 << 16) | 1, (1 << 16) | 2,
               &uturn);
        c.logLine("ret3=" + std::to_string(r));
    };
    Script a = carBase("arah");
    runCar(c,
           "_ZN8CCarCtrl17FindPathDirectionE12CNodeAddressS0_S0"
           "_Pb",
           0x3B4E00, invoke, {a});
}
DT_TEST(batch2_gameplatform, car_pick_player, "_ZN8CCarCtrl21PickNextNodeForPlayerEP8CVehicle") {
    auto invoke = [](Case& c, Script&) {
        reinterpret_cast<void (*)(void*)>(c.fn[c.side])(vehOf(c));
    };
    Script a = carBase("player");
    a.want = {"rand"};
    Script b = carBase("mutasi-node");
    b.mutate = {"rand", 1, [](Case& c, Script&) {
                    at<i32>(c.fabAt(2), 0x4C4) = (1 << 16) | 3;
                }};
    runCar(c, "_ZN8CCarCtrl21PickNextNodeForPlayerEP8CVehicle", 0x3B4FA8, invoke, {a, b});
}
DT_TEST(batch2_gameplatform, car_join_goto, "_ZN8CCarCtrl30JoinCarWithRoadSystemGotoCoorsEP8CVehicleRK7CVectorbb") {
    auto invoke = [](Case& c, Script&) {
        seedVec(c.fabAt(40), 0, 200, 20, 30);
        auto fn = reinterpret_cast<bool (*)(void*, void*, bool,
                                            bool)>(c.fn[c.side]);
        bool r = fn(vehOf(c), c.fabAt(40), true, false);
        c.logLine("ret=" + std::to_string(r));
    };
    Script a = carBase("pathsearch-3");
    a.want = {"DoPathSearch"};
    Script b = carBase("pathsearch-0");
    b.presets.push_back({"DoPathSearch", {{0, 0, -1}}});
    runCar(c,
           "_ZN8CCarCtrl30JoinCarWithRoadSystemGotoCoorsEP8CVeh"
           "icleRK7CVectorbb",
           0x3B5E00, invoke, {a, b});
}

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

DT_TEST(batch2_gameplatform, car_steer_heading, "_ZN8CCarCtrl37SteerAICarWithPhysicsHeadingForTargetEP8CVehicleP9CPhysicalffPfS4_S4_Pb") {
    auto invoke = [](Case& c, Script&) {
        *outF(c, 0) = 0; *outF(c, 1) = 0; *outF(c, 2) = 0;
        bool hand = false;
        auto fn = reinterpret_cast<void (*)(void*, void*, float,
                                            float, float*,
                                            float*, float*,
                                            bool*)>(c.fn[c.side]);
        fn(vehOf(c), c.fabAt(4), 0.5f, 10.0f, outF(c, 0),
           outF(c, 1), outF(c, 2), &hand);
        c.logLine("steer=" + fmtF(*outF(c, 0)) +
                  " gas=" + fmtF(*outF(c, 1)));
    };
    Script a = carBase("heading");
    Script b = carBase("mutasi-target");
    b.mutate = {"GetATanOfXY", 1, [](Case& c, Script&) {
                    seedVec(c.fabAt(4), 0x08, 10, 200, 30);
                }};
    runCar(c,
           "_ZN8CCarCtrl37SteerAICarWithPhysicsHeadingForTarget"
           "EP8CVehicleP9CPhysicalffPfS4_S4_Pb",
           0x3B7884, invoke, {a, b});
}
DT_TEST(batch2_gameplatform, car_steer_follow, "_ZN8CCarCtrl31SteerAICarWithPhysicsFollowPathEP8CVehiclePfS2_S2_Pb") {
    Script a = carBase("follow");
    Script b = carBase("lampu-merah");
    b.presets.push_back({"ShouldCarStopForLight", {{1, 0, -1}}});
    runCar(c,
           "_ZN8CCarCtrl31SteerAICarWithPhysicsFollowPathEP8CVe"
           "hiclePfS2_S2_Pb",
           0x3B7E90, steerInvoke, {a, b});
}
DT_TEST(batch2_gameplatform, car_steer_racing, "_ZN8CCarCtrl38SteerAICarWithPhysicsFollowPath_RacingEP8CVehiclePfS2_S2_Pb") {
    Script a = carBase("racing");
    Script b = carBase("mutasi-node");
    b.mutate = {"DoPathSearch", 1, [](Case& c, Script&) {
                    at<i32>(c.fabAt(2), 0x4C4) = (1 << 16) | 4;
                }};
    runCar(c,
           "_ZN8CCarCtrl38SteerAICarWithPhysicsFollowPath_Racin"
           "gEP8CVehiclePfS2_S2_Pb",
           0x3B8A24, steerInvoke, {a, b});
}
DT_TEST(batch2_gameplatform, car_steer_prerecorded, "_ZN8CCarCtrl42SteerAICarWithPhysicsFollowPreRecordedPathEP8CVehiclePfS2_S2_Pb") {
    auto invoke = [](Case& c, Script&) {
        at<i8>(c.fabAt(2), 0x560) = 0;
        steerInvoke(c, const_cast<Script&>(*c.script));
    };
    Script a = carBase("playback");
    Script b = carBase("tanpa-recording");
    b.mutate = {"GetATanOfXY", 1, [](Case& c, Script&) {
                    at<i8>(c.fabAt(2), 0x560) = -1;
                }};
    runCar(c,
           "_ZN8CCarCtrl42SteerAICarWithPhysicsFollowPreRecorde"
           "dPathEP8CVehiclePfS2_S2_Pb",
           0x3B972C, invoke, {a, b});
}
DT_TEST(batch2_gameplatform, car_steer_escort, "_ZN8CCarCtrl30SteerAICarTowardsPointInEscortEP8CVehicleS1_ffPfS2_S2_Pb") {
    auto invoke = [](Case& c, Script&) {
        *outF(c, 0) = 0; *outF(c, 1) = 0; *outF(c, 2) = 0;
        bool hand = false;
        auto fn = reinterpret_cast<void (*)(void*, void*, float,
                                            float, float*,
                                            float*, float*,
                                            bool*)>(c.fn[c.side]);
        fn(vehOf(c), c.fabAt(4), 5.0f, -5.0f, outF(c, 0),
           outF(c, 1), outF(c, 2), &hand);
        c.logLine("steer=" + fmtF(*outF(c, 0)));
    };
    Script a = carBase("escort");
    Script b = carBase("mutasi-offset");
    b.mutate = {"operator*", 1, [](Case& c, Script&) {
                    seedVec(c.fabAt(4), 0x08, 100, 100, 30);
                }};
    runCar(c,
           "_ZN8CCarCtrl30SteerAICarTowardsPointInEscortEP8CVeh"
           "icleS1_ffPfS2_S2_Pb",
           0x3BA3F0, invoke, {a, b});
}
DT_TEST(batch2_gameplatform, car_heli_attack, "_ZN8CCarCtrl23GetAIHeliToAttackPlayerEP11CAutomobile") {
    auto invoke = [](Case& c, Script&) {
        reinterpret_cast<void (*)(void*)>(c.fn[c.side])(vehOf(c));
    };
    Script a = carBase("heli-serang");
    a.want = {"FindPlayerCoors"};
    Script b = carBase("mutasi-player");
    b.mutate = {"FindPlayerCoors", 1, [](Case& c, Script&) {
                    at<u8>(c.fabAt(2), 0x4EA) = 56;
                }};
    runCar(c, "_ZN8CCarCtrl23GetAIHeliToAttackPlayerEP11CAutomobile",
           0x3BA92C, invoke, {a, b});
}
DT_TEST(batch2_gameplatform, car_plane_dogfight, "_ZN8CCarCtrl22GetAIPlaneToDoDogFightEP11CAutomobile") {
    auto invoke = [](Case& c, Script&) {
        reinterpret_cast<void (*)(void*)>(c.fn[c.side])(vehOf(c));
    };
    Script a = carBase("dogfight");
    Script b = carBase("tanpa-target");
    b.mutate = {"rand", 1, [](Case& c, Script&) {
                    at<void*>(c.fabAt(2), 0x550) = nullptr;
                }};
    runCar(c, "_ZN8CCarCtrl22GetAIPlaneToDoDogFightEP11CAutomobile",
           0x3BB918, invoke, {a, b});
}
DT_TEST(batch2_gameplatform, car_deal_bend, "_ZN8CCarCtrl19DealWithBend_RacingEP8CVehicle12CLinkAddressS2_S2_S2_aaaafPfS3_S3_S3_P7CVector") {
    auto invoke = [](Case& c, Script&) {
        *outF(c, 0) = 0; *outF(c, 1) = 0; *outF(c, 2) = 0;
        seedVec(c.fabAt(40), 0x10, 0, 0, 0);
        auto fn = reinterpret_cast<void (*)(void*, i16, i16, i16,
                                            i16, i8, i8, i8, i8,
                                            float, float*, float*,
                                            float*, void*)>(
            c.fn[c.side]);
        fn(vehOf(c), (1 << 10) | 0, (1 << 10) | 1, (1 << 10) | 2,
           (1 << 10) | 3, 0, 0, 0, 0, 20.0f, outF(c, 0),
           outF(c, 1), outF(c, 2),
           static_cast<char*>(c.fabAt(40)) + 0x10);
        c.logLine("bend=" + fmtF(*outF(c, 0)) + "," +
                  fmtF(*outF(c, 1)) + "," + fmtF(*outF(c, 2)));
    };
    Script a = carBase("bend");
    a.want = {"OneWayLaneOffset"};
    Script b = carBase("invert");
    runCar(c,
           "_ZN8CCarCtrl19DealWithBend_RacingEP8CVehicle12CLink"
           "AddressS2_S2_S2_aaaafPfS3_S3_S3_P7CVector",
           0x3BC674, invoke, {a, b});
}
DT_TEST(batch2_gameplatform, car_clip_orientation, "_ZN8CCarCtrl27ClipTargetOrientationToLinkEP8CVehicle12CLinkAddressaPfff") {
    auto invoke = [](Case& c, Script&) {
        *outF(c, 0) = 0.5f;
        auto fn = reinterpret_cast<void (*)(void*, i16, i8,
                                            float*, float, float)>(
            c.fn[c.side]);
        fn(vehOf(c), (1 << 10) | 1, 0, outF(c, 0), 10.0f, 20.0f);
        c.logLine("orient=" + fmtF(*outF(c, 0)));
    };
    Script a = carBase("clip");
    Script b = carBase("invert");
    b.mutate = {"GetATanOfXY", 1, [](Case& c, Script&) {
                    *outF(c, 0) = -2.0f;
                }};
    runCar(c,
           "_ZN8CCarCtrl27ClipTargetOrientationToLinkEP8CVehicl"
           "e12CLinkAddressaPfff",
           0x3BCE0C, invoke, {a, b});
}
DT_TEST(batch2_gameplatform, car_fly_plane, "_ZN8CCarCtrl28FlyAIPlaneInCertainDirectionEP6CPlane") {
    auto invoke = [](Case& c, Script&) {
        at<float>(c.fabAt(2), 0xBF4) = 1.0f;
        seedVec(c.fabAt(2), 0x08, 10, 20, 80);
        seedMatrix(c.fabAt(3), 10, 20, 80);
        reinterpret_cast<void (*)(void*)>(c.fn[c.side])(vehOf(c));
    };
    Script a = carBase("terbang-tinggi");
    a.want = {"SetGearUp"};
    Script b = carBase("mutasi-heading");
    b.mutate = {"GetATanOfXY", 1, [](Case& c, Script&) {
                    at<float>(c.fabAt(2), 0xBF4) = -1.0f;
                }};
    runCar(c, "_ZN8CCarCtrl28FlyAIPlaneInCertainDirectionEP6CPlane",
           0x3BD3F8, invoke, {a, b});
}
DT_TEST(batch2_gameplatform, car_fire_missile, "_ZN8CCarCtrl21PossiblyFireHSMissileEP8CVehicleP7CEntity") {
    auto invoke = [](Case& c, Script&) {
        seedVec(c.fabAt(6), 0x08, 10, 120, 30);
        seedMatrix(c.fabAt(7), 10, 120, 30);
        auto fn = reinterpret_cast<void (*)(void*, void*)>(
            c.fn[c.side]);
        fn(vehOf(c), c.fabAt(6));
    };
    Script a = carBase("tembak");
    a.want = {"AddProjectile"};
    Script b = carBase("bucket-sama");
    b.mutate = {"Normalise", 1, [](Case& c, Script&) {
                    at<u32>(c.glob("_ZN6CTimer30m_snPrevious"
                                   "TimeInMillisecondsE"),
                            0) = 99000;
                }};
    runCar(c,
           "_ZN8CCarCtrl21PossiblyFireHSMissileEP8CVehicleP7CEn"
           "tity",
           0x3BDD08, invoke, {a, b});
}
DT_TEST(batch2_gameplatform, car_fire_heli, "_ZN8CCarCtrl23FireHeliRocketsAtTargetEP11CAutomobileP7CEntity") {
    auto invoke = [](Case& c, Script&) {
        seedVec(c.fabAt(6), 0x08, 10, 70, 30);
        seedMatrix(c.fabAt(7), 10, 70, 30);
        auto fn = reinterpret_cast<void (*)(void*, void*)>(
            c.fn[c.side]);
        fn(vehOf(c), c.fabAt(6));
    };
    Script a = carBase("roket");
    a.want = {"AddProjectile"};
    Script b = carBase("byte-gate");
    b.mutate = {"DistToMathematicalLine", 1,
                [](Case& c, Script&) {
                    at<u8>(c.fabAt(2), 0x6A3) = 1;
                }};
    runCar(c,
           "_ZN8CCarCtrl23FireHeliRocketsAtTargetEP11CAutomobil"
           "eP7CEntity",
           0x3BEAE8, invoke, {a, b});
}
DT_TEST(batch2_gameplatform, car_find_links, "_ZN8CCarCtrl27FindLinksToGoWithTheseNodesEP8CVehicle") {
    auto invoke = [](Case& c, Script&) {
        reinterpret_cast<void (*)(void*)>(c.fn[c.side])(vehOf(c));
    };
    Script a = carBase("links");
    Script b = carBase("mutasi-adj");
    b.mutate = {"DistToLine", 1, [](Case& c, Script&) {
                    at<i32>(c.fabAt(2), 0x4C4) = (1 << 16) | 5;
                }};
    runCar(c, "_ZN8CCarCtrl27FindLinksToGoWithTheseNodesEP8CVehicle",
           0x3BEE0C, invoke, {a, b});
}
DT_TEST(batch2_gameplatform, car_reconsider, "_ZN8CCarCtrl15ReconsiderRouteEP8CVehicle") {
    auto invoke = [](Case& c, Script&) {
        reinterpret_cast<void (*)(void*)>(c.fn[c.side])(vehOf(c));
    };
    Script a = carBase("rute-jauh");
    Script b = carBase("pathsearch-0");
    b.presets.push_back({"DoPathSearch", {{0, 0, -1}}});
    runCar(c, "_ZN8CCarCtrl15ReconsiderRouteEP8CVehicle",
           0x3BF9E8, invoke, {a, b});
}
DT_TEST(batch2_gameplatform, car_find_nearest, "_ZN8CCarCtrl27FindNodesThisCarIsNearestToEP8CVehicleR12CNodeAddressS3_") {
    auto invoke = [](Case& c, Script&) {
        auto fn = reinterpret_cast<void (*)(void*, i32*, i32*)>(
            c.fn[c.side]);
        i32 a = 0, b = 0;
        fn(vehOf(c), &a, &b);
        c.logLine("nearest=" + std::to_string(a) + "," +
                  std::to_string(b));
    };
    Script a = carBase("nearest");
    Script b = carBase("mutasi-pos");
    b.mutate = {"FindXRegionForCoors", 1, [](Case& c, Script&) {
                    seedVec(c.fabAt(2), 0x08, 300, 20, 30);
                    seedMatrix(c.fabAt(3), 300, 20, 30);
                }};
    runCar(c,
           "_ZN8CCarCtrl27FindNodesThisCarIsNearestToEP8CVehicl"
           "eR12CNodeAddressS3_",
           0x3BFDC4, invoke, {a, b});
}
