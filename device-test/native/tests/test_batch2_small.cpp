// Differential A/B batch2 kecil: slice eksklusif
// Collision+Models+Ped+Tasks+HUD/UI+FX, HEAD
// 3bdd362, verified 12.636/18.265, ADB offline
// saat file ditulis. Audit ledger + regex
// DT_TEST gen_includes.py: sisa pool 36
// (Collision 16, Models 7, Ped 5, Tasks 4,
// HUD/UI 2, FX 2). File ini mengklaim 22
// simbol, 22 case, semuanya `reversed`, tepat
// 1 baris ledger, belum terklaim regex,
// dipanggil literal (mangled+alamat ledger di
// body case-nya); alamat orig dicek
// base+alamat persis, log sink/state memuat
// tag klaim, model-check hadir per skrip.
//
// Sudut baru terhadap batch_small: callee
// direct-bl yang verified/terklaim (atau
// diklaim di file ini) JALAN SUNGGUHAN di
// kedua sisi; sink PLT/GOT di seberangnya
// direkam perekam GOT kedua DSO + fabrikasi +
// seed global in-place. Isi seberang sink
// tidak diklaim; gate/skeleton tidak diklaim:
// tiap skrip utama menembus badan penuh
// (loop/sektor/pool/struktur/material/dtor
// berantai), varian tepi hanya tambahan.
// Bukti disasm libGTASA.so ab39a4ce (hash
// terverifikasi sha256sum di samptest,
// baca-saja; alamat+ukuran sama ledger).
// Target terkunci docs 12527bfd berbeda:
// kesetaraan di target terkunci BELUM
// TERBUKTI.
//
// Klaim (22): Collision x11 (SphereCastVs
// Entity/Caches, CheckCameraCollision
// Buildings/Vehicles/Objects/Peds,
// BuildCacheOfCameraCollision, CheckPeds,
// CameraConeCastVsWorldCollision,
// CColStore::LoadCollision/
// EnsureCollisionIsInMemory), Models x7
// (CVehicleModelInfo SetClump/
// SetRenderPipelines/PreprocessHierarchy/
// ReduceMaterialsInVehicle/
// FindEditableMaterialList/CreateInstance/
// SetEditableMaterialsCB -- dua terakhir
// yang belum diambil batch_small, dinilai
// ulang: badan PLT-saja/daun, layak),
// Ped D0 x3 (CCopPed/CPed/CPlayerPed),
// Tasks D0 x1 (CTaskComplexPlayHandSignal
// Anim).
//
// Fix terbukti disasm ab39a4ce (satu-satunya
// perubahan source): SetRenderPipelines
// orig 124 B tidak memanggil
// RpClumpForAllAtomics; baris ekstra rev
// dihapus dari VehicleModelInfo.cpp.
// Host test test_vehicle dijalankan sesudah
// fix: 3 FAIL yang sama persis tanpa fix
// (IsDoorClosed/GetNumContactWheels/rot,
// pohon kerja kotor pekerja lain), bukan
// regresi fix ini.
//
// Yang TIDAK diklaim dari pool 36 (14):
// __cxx_global_array_dtor x4 (0x2329C4,
// 0x232C34, 0x236B80, 0x237320; ditolak per
// simbol wave30, tetap ditolak), ditolak per
// simbol wave171 x5 (SortOutCollisionAfter
// Load 0x39C3DC, ClumpCollisionStreamRead
// 0x3A3C98, CCollisionPlugin::SetModelInfo
// 0x3A3DB4, CTempColModels::Shutdown
// 0x3A67A4, Fx_c::Init 0x433AB4; tetap
// ditolak), D0 trap divergen rev x4
// (FxPrimBP_c 0x43EA70, CTaskSimple
// 0x5D74FC, CTaskComplexEnterCar 0x5FD8E8,
// CTaskSimpleGoTo 0x6316D8; dinilai ulang:
// TU rev NDK android26 -O2 tetap mengemit D0
// normal, bukan brk #1 orig -- konflik
// header kanonis non-pure vs abstrak orig,
// perbaikan menyentuh banyak TU, tidak
// dipaksa), SphereVsEntity 0x3A3934 (badan
// orig tidak membaca argumen sphere, menguji
// sisa register/stack = UB; rev menerapkan
// maksud terbaca, kesetaraan A/B tidak bisa
// diklaim jujur di luar gate).
//
// Asimetri perekam dinyatakan: CColLine ctor/
// CColSphere::Set/CColBox::Set (orig saja,
// rev inline) diam-mengemulasi tulisan;
// Invert orig out-param vs rev sret, tag log
// sama; GetFrameFromId diam di
// PreprocessHierarchy (orig inline lewat
// RwFrameForAllChildren+FindFrameFromIdCB
// yang juga diam-menulis found, rev PLT),
// terlog di CreateInstance/SetClump;
// CPed::operator delete TIDAK dipatch di
// CPedD0 (orig pool-free inline, rev delete
// sungguhan atas pool fabrikasi yang sama),
// terlog di CCopPed/CPlayerPed D0;
// callback ForAll* tidak diinvoke kecuali
// ForAllMatching ColStore (callback
// SetIfCollisionIsRequired[/ReducedBB]
// diinvoke perekam atas ColDef fabrikasi
// preset, efek required-nya teramati --
// isi callback tidak diklaim); callback
// lain identitasnya diverifikasi
// alamat orig/rev-nya dan data stack-nya
// diisi preset perekam (found/okDamaged/
// material-list), isi seberang sink tidak
// diklaim. RemoveRef perekam mengemulasi
// decrement u16+0x22 karena logika D1
// membaca hitungan sesudahnya. memset/
// strncmp/strcmp: memset sungguhan kedua
// sisi, strncmp/strcmp perekam menghitung
// sungguhan dan melog string.
//
// Perekam GOT: slot bernama sink di kedua
// DSO dipatch sesuai sisi wajibnya; setup
// gagal eksplisit bila fn orig bukan
// base+alamat ledger, callee direct-bl
// orig/rev hilang atau alamatnya beda,
// slot sink wajib hilang, slot fungsi orig
// tidak menunjuk target ledger sink, storage
// global rev hilang, slot data GOT yang ada
// tidak menunjuk storage yang di-seed,
// vtable/callback rev hilang, atau rentang
// global tumpang-tindih. Slot dipulihkan
// sesudah case. Perekam di luar klaim
// meneruskan operator delete/new sungguhan
// (dlsym sebelum patch). Global di-seed
// in-place (orig base+alamat+jendela, rev
// rev_<nama>+jendela), nilai lama disimpan
// dan dipulihkan utuh. Flag reentransi
// g_inClaim disimpan/dipulihkan di
// invokeClaim (pelajaran wave167-171).
// Mutasi eksplisit sekali per skrip di sink
// terlog pertama: mode1 mutasi fabrikasi/
// global, mode2 reentransi klaim yang sama
// argumen sama, mode3 mutasi preset/aux.
// Hasil sink ditangkap sebelum mutasi.
// Oracle log+state (hitungan sink per tag +
// hash ternormalisasi obj/aux/global) persis
// + model-check hadir.
//
// Unchecked: isi seberang sink, sink
// memutasi slot GOT itu sendiri, alias
// fabrikasi/global satu sama lain (fabrikasi
// terpisah, global dicek tidak tumpang-
// tindih), reentransi lintas klaim, jadwal
// reload lain tidak diskrip, dynamic-init
// libdtrev dineuter infra (fabrikasi
// di-seed per skrip), nama global anon rev
// diasumsikan tunggal hasil globalisasi
// (setup gagal eksplisit bila hilang).
//
// BELUM TERBUKTI: file ini belum dijalankan
// di perangkat (ADB offline); verified tidak
// naik karena file ini ditulis. Integrator:
// regen cases.inc/ledger.inc lewat
// device-test/tools/gen_includes.py; case
// yang lulus menaikkan tepat simbol
// daftarnya.

#define _GNU_SOURCE 1
#include "../framework.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <dlfcn.h>
#include <elf.h>
#include <initializer_list>
#include <string>
#include <sys/mman.h>
#include <unistd.h>
#include <utility>
#include <vector>

namespace batch2_small {

constexpr size_t kObjSize = 0x1000;
constexpr size_t kAuxSize = 0x3000;
constexpr int kNumAux = 12;

enum Kind {
    kSphereEnt, kSphereCaches, kCheckBuild,
    kCheckVeh, kCheckObj, kCheckPedsCam,
    kBuildCache, kCheckPeds, kConeCast,
    kLoadCol, kEnsureCol, kSetClump,
    kSetRender, kPreprocess, kReduceMat,
    kFindEditable, kCreateInst, kSetEditCb,
    kCopD0, kPedD0, kPlayerD0, kHandD0
};

struct ClaimInfo {
    const char* mangled;
    uint32_t addr;
    Kind kind;
};
const ClaimInfo kClaims[] = {
    {"_ZN10CCollision18SphereCastVsEntityEP10CColSphereS1_P7CEntity", 0x3A1660, kSphereEnt},
    {"_ZN10CCollision18SphereCastVsCachesEP10CColSphereP7CVectoriP14CColCacheEntryPiS5_", 0x3A29E0, kSphereCaches},
    {"_ZN10CCollision29CheckCameraCollisionBuildingsEiiP7CColBoxP10CColSphereS3_S3_", 0x3A14C0, kCheckBuild},
    {"_ZN10CCollision28CheckCameraCollisionVehiclesEiiP7CColBoxP10CColSphereS3_S3_P7CVector", 0x3A1E64, kCheckVeh},
    {"_ZN10CCollision27CheckCameraCollisionObjectsEiiP7CColBoxP10CColSphereS3_S3_", 0x3A20C8, kCheckObj},
    {"_ZN10CCollision24CheckCameraCollisionPedsEiiP7CVectorS1_Pf", 0x3A2230, kCheckPedsCam},
    {"_ZN10CCollision27BuildCacheOfCameraCollisionEP10CColSphereS1_", 0x3A23D8, kBuildCache},
    {"_ZN10CCollision9CheckPedsEP7CVectorS1_Pf", 0x3A271C, kCheckPeds},
    {"_ZN10CCollision30CameraConeCastVsWorldCollisionEP10CColSphereS1_Pff", 0x3A2868, kConeCast},
    {"_ZN9CColStore13LoadCollisionE7CVectorb", 0x3A5AFC, kLoadCol},
    {"_ZN9CColStore25EnsureCollisionIsInMemoryERK7CVector", 0x3A5EA4, kEnsureCol},
    {"_ZN17CVehicleModelInfo8SetClumpEP7RpClump", 0x45E07C, kSetClump},
    {"_ZN17CVehicleModelInfo18SetRenderPipelinesEv", 0x45E334, kSetRender},
    {"_ZN17CVehicleModelInfo19PreprocessHierarchyEv", 0x45E3B0, kPreprocess},
    {"_ZN17CVehicleModelInfo24ReduceMaterialsInVehicleEv", 0x45E994, kReduceMat},
    {"_ZN17CVehicleModelInfo24FindEditableMaterialListEv", 0x45EAEC, kFindEditable},
    {"_ZN17CVehicleModelInfo14CreateInstanceEv", 0x45ECD0, kCreateInst},
    {"_ZN17CVehicleModelInfo22SetEditableMaterialsCBEP10RpMaterialPv", 0x460010, kSetEditCb},
    {"_ZN7CCopPedD0Ev", 0x5943F8, kCopD0},
    {"_ZN4CPedD0Ev", 0x5956B0, kPedD0},
    {"_ZN10CPlayerPedD0Ev", 0x5C0FB0, kPlayerD0},
    {"_ZN30CTaskComplexPlayHandSignalAnimD0Ev", 0x5D89D0, kHandD0},
};

std::vector<std::string> g_out;
void out(const std::string& s) { g_out.push_back(s); }
std::string num(long long v) { return std::to_string(v); }
std::string hex32(uint32_t v) {
    char buf[16];
    std::snprintf(buf, sizeof buf, "%08x", v);
    return buf;
}
std::string fbits(float f) {
    uint32_t v;
    std::memcpy(&v, &f, 4);
    return hex32(v);
}

alignas(8) static unsigned char g_obj[2][kObjSize];
alignas(8) static unsigned char g_aux[2][kNumAux][kAuxSize];
int g_side = 0;
const ClaimInfo* g_claim = nullptr;
void* g_claimFn[2] = {};
uintptr_t g_origBase = 0;
uintptr_t g_revBase = 0;
uintptr_t g_stackMark = 0;
bool g_inClaim = false;
bool g_inRecorder = false;
int g_depth = 0;

struct GlobalSlot {
    const char* label;
    const char* origName;
    const char* revName; // nullptr = origName
    uint32_t origAddr;
    size_t windowOff;
    size_t size;
    size_t hashOff;
    size_t hashSize;
    bool noSeed;
    void* storage[2] = {};
    std::vector<unsigned char> saved[2];
};
std::vector<GlobalSlot> g_globals;
struct KnownFn {
    const char* role;
    const char* origName;
    uint32_t origAddr;
    const char* revName; // nullptr = origName
    bool isVtable;
    void* ptr[2] = {};
};
std::vector<KnownFn> g_known;

struct Preset {
    int mutateMode = 0;
    bool mutated = false;
    int findPedAux = -1;
    int findVehAux = -1;
    int findWantedAux = 3;
    int taskAux = -1;
    int avoidAux = -1;
    int holdAux = -1;
    int boolSeq[32] = {};
    int boolIdx = 0;
    int intSeq[32] = {};
    int intIdx = 0;
    int ptrSeq[32] = {};
    int ptrIdx = 0;
    float floatSeq[16] = {};
    int floatIdx = 0;
    float bound[4][3] = {};
    int boundIdx = 0;
    int matchIdx[8] = {};
    int matchCount = 0;
    int frameFoundAux = 4;
    const char* plateText = "AB12CDE";
};
Preset g_pre;
struct Args {
    int x = 60;
    int y = 60;
    float f1 = 1.0f;
    float vec[3] = {0, 0, 0};
    int flag = 0;
};
Args g_args;
int g_sinkTotal = 0;

enum SinkTag {
    kTagFindPed, kTagFindVeh, kTagFindSpeed,
    kTagFindWanted, kTagIsExtra, kTagAllocMat,
    kTagUpdateMat, kTagGetColModel,
    kTagDoesNotCollide, kTagCameraIgnore,
    kTagNormalise, kTagIsPlayer, kTagRegisterRef,
    kTagGetTaskHold, kTagClearScan, kTagFindTask,
    kTagAvoidVeh, kTagForAllMatch, kTagRequestModel,
    kTagRemoveModel, kTagLoadAllReq, kTagFade,
    kTagMessage, kTagSuspend, kTagResume,
    kTagCarFx, kTagFrameCreate, kTagFrameUpdate,
    kTagFrameLtm, kTagGenPlate, kTagSetupClump,
    kTagBaseSetClump, kTagSetFrameIds,
    kTagForAllChildren, kTagForAllObjects,
    kTagFirstObject, kTagSecondObject,
    kTagRemoveAtomic, kTagTransformPoints,
    kTagFrameDestroy, kTagHierarchyId,
    kTagRemoveChild, kTagFirstChild, kTagAtomicClone,
    kTagAtomicSetFrame, kTagClumpAddAtomic,
    kTagSetAtomicRenderCb, kTagFrameAddChild,
    kTagGetFrameFromId, kTagLockScratch,
    kTagInitScratch, kTagMalloc, kTagReleaseScratch,
    kTagCycles, kTagCyclesPerMs, kTagClumpForAll,
    kTagAtomicId, kTagAppendMat, kTagDeinitMat,
    kTagClearClumpFlag, kTagGeomForAll,
    kTagBaseCreateInst, kTagFrameTransform,
    kTagCleanUp, kTagRemovePursuit, kTagPedDelete,
    kTagPedDtor, kTagTaskComplexDtor,
    kTagPhysicalDtor, kTagRemoveAnimRef,
    kTagRemoveGroup, kTagRemoveRef, kTagSetMission,
    kTagRemoveBrain, kTagWorldRemove, kTagClearBlip,
    kTagRemoveConv, kTagExtinguish, kTagReleaseCover,
    kTagUpdatePedCount, kTagSpeechTerm,
    kTagWeaponAudioTerm, kTagPedAudioTerm,
    kTagPedIntelDtor, kTagPedIntelDelete,
    kTagSoundDtor, kTagTwinDtor, kTagWeaponShutdown,
    kTagWeaponInfo, kTagClumpModelInfo,
    kTagFirstAtomic, kTagSkin, kTagClumpDestroy,
    kTagGetLink, kTagSetLink, kTagTaskDelete,
    kTagMatrixDtor, kTagColLineCtor, kTagColBoxSet,
    kTagQuatSet, kTagStructCtor, kTagDelete,
    kTagNew, kTagRand, kTagBoundCentre, kTagNearest,
    kTagInvert, kTagMatVec, kTagMatrixRotate,
    kTagColSphereSet, kTagStrncmp, kTagStrcmp,
    kNumTags
};
const char* kTagName[kNumTags] = {
    "findPlayerPedSink", "findPlayerVehicleSink",
    "findPlayerSpeedSink", "findPlayerWantedSink",
    "isExtraEntitySink", "allocateMatrixSink",
    "updateMatrixSink", "getColModelSink",
    "doesNotCollideSink", "cameraIgnoreSink",
    "normaliseSink", "isPlayerSink",
    "registerReferenceSink", "getTaskHoldSink",
    "clearScanCodesSink", "findActiveTaskSink",
    "getCameraAvoidSink", "forAllMatchingSink",
    "requestModelSink", "removeModelSink",
    "loadAllRequestedSink", "screenFadeSink",
    "messageScreenSink", "timerSuspendSink",
    "timerResumeSink", "carFxSetupSink",
    "rwFrameCreateSink", "rwFrameUpdateSink",
    "rwFrameGetLtmSink", "generatePlateTextSink",
    "setupClumpSink", "baseSetClumpSink",
    "setFrameIdsSink", "rwFrameForAllChildrenSink",
    "rwFrameForAllObjectsSink", "getFirstObjectSink",
    "getSecondObjectSink", "rpClumpRemoveAtomicSink",
    "rwV3dTransformSink", "rwFrameDestroySink",
    "getFrameHierarchyIdSink", "rwFrameRemoveChildSink",
    "getFirstChildSink", "rpAtomicCloneSink",
    "rpAtomicSetFrameSink", "rpClumpAddAtomicSink",
    "setAtomicRenderCallbackSink", "rwFrameAddChildSink",
    "getFrameFromIdSink", "lockScratchPadSink",
    "initScratchPadSink", "mallocSink",
    "releaseScratchPadSink", "timerCyclesSink",
    "timerCyclesPerMsSink", "rpClumpForAllAtomicsSink",
    "getAtomicIdSink", "appendMaterialSink",
    "deinitMaterialListSink", "clearClumpFlagSink",
    "rpGeometryForAllMaterialsSink",
    "baseCreateInstanceSink", "rwFrameTransformSink",
    "cleanUpOldRefSink", "removePursuitCopSink",
    "pedDeleteSink", "pedDtorSink",
    "taskComplexDtorSink", "physicalDtorSink",
    "removeAnimBlockRefSink", "removeGroupSink",
    "removeRefSink", "setMissionModelSink",
    "removeBrainSink", "worldRemoveSink",
    "clearBlipSink", "removeConversationSink",
    "extinguishSink", "releaseCoverSink",
    "updatePedCountSink", "speechTerminateSink",
    "weaponAudioTerminateSink", "pedAudioTerminateSink",
    "pedIntelDtorSink", "pedIntelDeleteSink",
    "soundDtorSink", "twinLoopDtorSink",
    "weaponShutdownSink", "getWeaponInfoSink",
    "getClumpModelInfoSink", "getFirstAtomicSink",
    "rpSkinGeometryGetSkinSink", "rpClumpDestroySink",
    "getLinkPtrSink", "setLinkPtrSink",
    "taskDeleteSink", "matrixDtorSink",
    "colLineCtorSink", "colBoxSetSink",
    "quaternionSetSink", "vehicleStructureCtorSink",
    "deleteSink", "newSink", "randSink",
    "getBoundCentreSink", "nearestDistanceSink",
    "invertSink", "matrixVecSink", "rwMatrixRotateSink",
    "colSphereSetSink", "strncmpSink", "strcmpSink"};
int g_tagCount[kNumTags] = {};

void fillPattern(unsigned char* p, size_t n, int seed) {
    for (size_t j = 0; j < n; ++j)
        p[j] = (unsigned char)((j * 17 + seed * 41 + 9) & 0xFF);
}
template <typename T> T& fieldAt(unsigned char* base, size_t off) {
    return *reinterpret_cast<T*>(base + off);
}
template <typename T> T& fieldAt(void* base, size_t off) {
    return fieldAt<T>(reinterpret_cast<unsigned char*>(base), off);
}
unsigned char* aux(int i) { return g_aux[g_side][i]; }
unsigned char* objp() { return g_obj[g_side]; }
GlobalSlot* glob(const char* label) {
    for (auto& g : g_globals)
        if (std::strcmp(g.label, label) == 0) return &g;
    return nullptr;
}
unsigned char* globp(const char* label) {
    GlobalSlot* g = glob(label);
    return g ? reinterpret_cast<unsigned char*>(g->storage[g_side])
             : nullptr;
}
void setVec(unsigned char* p, size_t off, float x, float y, float z) {
    fieldAt<float>(p, off) = x;
    fieldAt<float>(p, off + 4) = y;
    fieldAt<float>(p, off + 8) = z;
}
void setIdentityMat(unsigned char* p, size_t off) {
    std::memset(p + off, 0, 0x50);
    fieldAt<float>(p, off) = 1.0f;
    fieldAt<float>(p, off + 0x14) = 1.0f;
    fieldAt<float>(p, off + 0x28) = 1.0f;
}

std::string ptrTag(const void* p) {
    if (!p) return "NULL";
    const unsigned char* q =
        reinterpret_cast<const unsigned char*>(p);
    if (q >= g_obj[g_side] && q < g_obj[g_side] + kObjSize)
        return "OBJ+" + num(q - g_obj[g_side]);
    for (int i = 0; i < kNumAux; ++i)
        if (q >= g_aux[g_side][i] &&
            q < g_aux[g_side][i] + kAuxSize)
            return "AUX" + num(i) + "+" +
                   num(q - g_aux[g_side][i]);
    for (auto& g : g_globals) {
        const unsigned char* s =
            reinterpret_cast<const unsigned char*>(g.storage[g_side]);
        if (s && q >= s && q < s + g.size)
            return std::string("GLOB:") + g.label + "+" +
                   num(q - s);
    }
    for (auto& k : g_known) {
        if (p == k.ptr[g_side])
            return std::string(k.isVtable ? "VT:" : "CB:") + k.role;
        if (k.isVtable && k.ptr[g_side] &&
            q == reinterpret_cast<const unsigned char*>(k.ptr[g_side]) + 0x10)
            return std::string("VT:") + k.role + "+16";
    }
    if (p == g_claimFn[g_side]) return "CLAIMFN";
    uintptr_t v = reinterpret_cast<uintptr_t>(p);
    if (g_stackMark && v >= g_stackMark - 0x20000 &&
        v < g_stackMark + 0x2000)
        return "STACK";
    if ((g_origBase && v >= g_origBase &&
         v < g_origBase + 0x1000000) ||
        (g_revBase && v >= g_revBase &&
         v < g_revBase + 0x1000000))
        return "DSO";
    return "asing";
}

std::string normHash(const unsigned char* p, size_t n) {
    if (!p || n == 0) return "kosong";
    std::vector<unsigned char> buf(p, p + n);
    for (size_t off = 0; off + 8 <= n; off += 8) {
        uint64_t v;
        std::memcpy(&v, buf.data() + off, 8);
        std::string tag = ptrTag(reinterpret_cast<const void*>(
            static_cast<uintptr_t>(v)));
        if (tag != "asing" && tag != "NULL") {
            uint64_t h = 1469598103934665603ull;
            for (char ch : tag) {
                h ^= (unsigned char)ch;
                h *= 1099511628211ull;
            }
            std::memcpy(buf.data() + off, &h, 8);
        }
    }
    uint64_t h = 1469598103934665603ull;
    for (unsigned char b : buf) {
        h ^= b;
        h *= 1099511628211ull;
    }
    char tmp[24];
    std::snprintf(tmp, sizeof tmp, "%016llx",
                  (unsigned long long)h);
    return tmp;
}

std::string snap() {
    std::string s = "objHash=" + normHash(g_obj[g_side], kObjSize);
    for (int i = 0; i < kNumAux; ++i)
        s += ",auxHash" + num(i) + "=" +
             normHash(g_aux[g_side][i], kAuxSize);
    for (auto& g : g_globals)
        if (g.hashSize)
            s += std::string(",globHash:") + g.label + "=" +
                 normHash(reinterpret_cast<const unsigned char*>(
                              g.storage[g_side]) +
                              g.hashOff,
                          g.hashSize);
    return s;
}
void dumpState() {
    std::string s = "state sinks=" + num(g_sinkTotal);
    for (int t = 0; t < kNumTags; ++t)
        if (g_tagCount[t])
            s += std::string(" ") + kTagName[t] + "=" +
                 num(g_tagCount[t]);
    out(s + " " + snap());
}

// ------------------------------------------------------------ seed
void seedEntity(unsigned char* e, float px, float py, float pz) {
    std::memset(e, 0, 0x400);
    setVec(e, 0x8, px, py, pz);
    fieldAt<void*>(e, 0x18) = aux(7);
    e[0x28] = 0x81;
    fieldAt<int16_t>(e, 0x32) = 7;
    e[0x4B] = 0;
    fieldAt<uint16_t>(e, 0x48) = 0;
    e[0x67] = 0;
    setVec(e, 0x68, 1.0f, 0.0f, 0.0f);
}
void seedCollisionCommon() {
    setIdentityMat(aux(7), 0);
    seedEntity(aux(0), 0, 0, 0);
    seedEntity(aux(3), 10, 0, 0);
    seedEntity(objp() + 0x600, -10, 0, 0);
    // modelInfo aux10 -> colModel aux4 -> data aux5
    std::memset(aux(10), 0, 0x100);
    fieldAt<void*>(aux(10), 0x30) = aux(4);
    fieldAt<uint16_t>(aux(10), 0x22) = 3;
    if (globp("modelInfoPtrs"))
        fieldAt<void*>(globp("modelInfoPtrs"), 7 * 8) = aux(10);
    std::memset(aux(4), 0, 0x100);
    setVec(aux(4), 0, -2, -2, -2);
    setVec(aux(4), 0xC, 2, 2, 2);
    setVec(aux(4), 0x18, 0, 0, 0);
    fieldAt<float>(aux(4), 0x24) = 3.0f;
    fieldAt<void*>(aux(4), 0x30) = aux(5);
    std::memset(aux(5), 0, 0x100);
    fieldAt<int16_t>(aux(5), 0) = 2;  // spheres
    fieldAt<int16_t>(aux(5), 2) = 1;  // boxes
    fieldAt<int16_t>(aux(5), 4) = 1;  // tris
    aux(5)[6] = 0;
    aux(5)[7] = 0;
    fieldAt<void*>(aux(5), 0x8) = aux(6);
    fieldAt<void*>(aux(5), 0x10) = aux(6) + 0x40;
    fieldAt<void*>(aux(5), 0x18) = aux(6) + 0x60;
    fieldAt<void*>(aux(5), 0x20) = aux(6) + 0x100;
    fieldAt<void*>(aux(5), 0x28) = aux(6) + 0x80;
    fieldAt<void*>(aux(5), 0x30) = aux(6) + 0xC0;
    std::memset(aux(6), 0, 0x200);
    setVec(aux(6), 0, 0, 0, 0);
    fieldAt<float>(aux(6), 0xC) = 1.0f;
    setVec(aux(6), 0x14, 1, 0, 0);
    fieldAt<float>(aux(6), 0x20) = 1.0f;
    setVec(aux(6), 0x40, -1, -1, -1);
    setVec(aux(6), 0x4C, 1, 1, 1);
    fieldAt<int32_t>(aux(6), 0x80) = 0;
    fieldAt<int32_t>(aux(6), 0x84) = 1;
    fieldAt<int32_t>(aux(6), 0x88) = 2;
    setVec(aux(6), 0xC0, 0, 0, 1);
    fieldAt<float>(aux(6), 0xCC) = 0.0f;
    aux(6)[0xD0] = 4;
    setVec(aux(6), 0x100, 0, 0, 0);
    setVec(aux(6), 0x10C, 2, 0, 0);
    setVec(aux(6), 0x118, 0, 2, 0);
    // cache aux8/aux9 kosong, invisible di aux9+0x1000
    std::memset(aux(8), 0, 100 * 0x18);
    std::memset(aux(9), 0, 100 * 0x18 + 0x100);
    std::memset(aux(9) + 0x1000, 0, 0x100);
    if (globp("gpColCache"))
        fieldAt<void*>(globp("gpColCache"), 0) = aux(8);
    if (globp("gpColCache2"))
        fieldAt<void*>(globp("gpColCache2"), 0) = aux(9);
    if (globp("numCache"))
        fieldAt<int32_t>(globp("numCache"), 0) = 0;
    if (globp("numInvisible"))
        fieldAt<int32_t>(globp("numInvisible"), 0) = 0;
    if (globp("invisiblePtr"))
        fieldAt<void*>(globp("invisiblePtr"), 0) = aux(9) + 0x1000;
    if (globp("scanCode"))
        fieldAt<uint16_t>(globp("scanCode"), 0) = 5;
    if (globp("ignoreEnt"))
        fieldAt<void*>(globp("ignoreEnt"), 0) = nullptr;
    if (globp("gbDouble")) globp("gbDouble")[0] = 0;
    if (globp("gnLeft")) {
        fieldAt<int32_t>(globp("gnLeft"), 0) = 60;
        fieldAt<int32_t>(globp("gnBottom"), 0) = 60;
        fieldAt<int32_t>(globp("gnRight"), 0) = 61;
        fieldAt<int32_t>(globp("gnTop"), 0) = 61;
    }
    for (const char* b : {"bCamBuild", "bCamVeh", "bCamObj",
                          "bCamPeds"})
        if (globp(b)) globp(b)[0] = 1;
    if (globp("relVel"))
        fieldAt<float>(globp("relVel"), 0) = 0.01f;
    if (globp("limitPrec"))
        fieldAt<float>(globp("limitPrec"), 0) = 0.001f;
    if (globp("pedWidth"))
        fieldAt<float>(globp("pedWidth"), 0) = 1.0f;
    if (globp("lastRadius"))
        fieldAt<float>(globp("lastRadius"), 0) = 0.0f;
    // ms_colModelCache: sentinel self-link + free aux10+0x100
    if (globp("colModelCache")) {
        unsigned char* c = globp("colModelCache");
        std::memset(c, 0, 0x68);
        fieldAt<void*>(c, 0x20) = c;
        fieldAt<void*>(c, 0x28) = c;
        fieldAt<void*>(c, 0x40) = c + 0x38;
        fieldAt<void*>(c, 0x48) = c + 0x38;
        fieldAt<void*>(c, 0x60) = aux(10) + 0x100;
        std::memset(aux(10) + 0x100, 0, 0x40);
        fieldAt<void*>(aux(10) + 0x100, 0x8) = c + 0x38;
        fieldAt<void*>(aux(10) + 0x100, 0x10) = c + 0x38;
    }
    // sektor (60,60): buildings node aux1->entity0,
    // repeat vehicles/peds/objects node terpisah.
    std::memset(aux(1), 0, 0x100);
    std::memset(aux(2), 0, 0x100);
    fieldAt<void*>(aux(1), 0) = aux(0);
    fieldAt<void*>(aux(1), 8) = nullptr;
    fieldAt<void*>(aux(2), 0) = aux(3);
    fieldAt<void*>(aux(2), 8) = nullptr;
    fieldAt<void*>(objp() + 0x500, 0) = objp() + 0x600;
    fieldAt<void*>(objp() + 0x500, 8) = nullptr;
    if (globp("sectors")) {
        unsigned char* s = globp("sectors") + 960;
        fieldAt<void*>(s, 0) = aux(1);
        fieldAt<void*>(s, 8) = nullptr;
        // (61,60) dan (60,61)/(61,61) kosong
        for (int i = 1; i <= 3; ++i) {
            fieldAt<void*>(s + i * 0x10, 0) = nullptr;
            fieldAt<void*>(s + i * 0x10, 8) = nullptr;
        }
        fieldAt<void*>(s + 120 * 0x10, 0) = nullptr;
        fieldAt<void*>(s + 121 * 0x10, 0) = nullptr;
    }
    if (globp("repeatSectors")) {
        unsigned char* s = globp("repeatSectors") + 4896;
        fieldAt<void*>(s, 0) = aux(2);          // vehicles
        fieldAt<void*>(s, 8) = aux(2);          // peds
        fieldAt<void*>(s, 0x10) = objp() + 0x500; // objects
    }
    // sphere/box/pos/dir di aux11 + obj
    std::memset(aux(11), 0, 0x100);
    setVec(aux(11), 0, 0, 0, 0);
    fieldAt<float>(aux(11), 0xC) = 1.0f;
    std::memset(objp() + 0x100, 0, 0x300);
    setVec(objp() + 0x100, 0, 2, 0, 0); // sphereB/box max
    fieldAt<float>(objp() + 0x100, 0xC) = 1.0f;
    setVec(objp() + 0x100, 0xC, 2, 2, 2);
    setVec(objp() + 0x200, 0, 0, 0, 0); // big sphere
    fieldAt<float>(objp() + 0x200, 0xC) = 5.0f;
    setVec(objp() + 0x300, 0, 0, 0, 0);
    fieldAt<float>(objp() + 0x300, 0xC) = 1.0f;
    setVec(objp() + 0x340, 0, 1, 0, 0);
    fieldAt<float>(objp() + 0x380, 0) = -7.0f;
    g_pre.bound[0][0] = 0; g_pre.bound[0][1] = 0;
    g_pre.bound[0][2] = 0;
    g_pre.bound[1][0] = 10; g_pre.bound[1][1] = 0;
    g_pre.bound[1][2] = 0;
    g_pre.bound[2][0] = -10; g_pre.bound[2][1] = 0;
    g_pre.bound[2][2] = 0;
    g_pre.bound[3][0] = 0; g_pre.bound[3][1] = 0;
    g_pre.bound[3][2] = 0;
}

void seedVehicleInfo(int vehicleType) {
    unsigned char* o = objp();
    std::memset(o, 0, 0x700);
    fieldAt<void*>(o, 0x40) = aux(0); // clump
    fieldAt<void*>(o, 0x50) = nullptr;
    std::memset(o + 0x58, 0, 8);
    o[0x61] = 0xFF;
    fieldAt<int32_t>(o, 0x6C) = vehicleType;
    fieldAt<int16_t>(o, 0x7A) = 2;
    o[0x7C] = 0;
    fieldAt<uint32_t>(o, 0x84) = 0;
    fieldAt<void*>(o, 0x90) = aux(1); // structure
    for (int i = 0; i < 32; ++i) {
        fieldAt<void*>(o, 0x98 + i * 8) = aux(2);
        fieldAt<void*>(o, 0x220 + i * 8) = aux(2);
        fieldAt<void*>(o, 0x328 + i * 8) = aux(2);
        fieldAt<void*>(o, 0x3B0 + i * 8) = aux(2);
    }
    for (int i = 0; i < 64; ++i)
        fieldAt<void*>(o, 0x438 + i * 8) = aux(2);
    std::memset(o + 0x638, 0, 0x20);
    o[0x658] = 0;
    o[0x659] = 0;
    for (int i = 0; i < 4; ++i) o[0x65A + i] = 0x11;
    for (int i = 0; i < 4; ++i)
        fieldAt<int16_t>(o, 0x65E + i * 2) = -1;
    for (int i = 0; i < 4; ++i)
        fieldAt<int16_t>(o, 0x688 + i * 2) = -1;
    fieldAt<int16_t>(o, 0x6A8) = -1;
    // clump aux0: frame aux4
    std::memset(aux(0), 0, 0x100);
    fieldAt<void*>(aux(0), 0) = aux(4);
    fieldAt<void*>(aux(0), 8) = aux(4);
    // structure aux1
    std::memset(aux(1), 0, 0x360);
    for (int i = 0; i < 12; ++i)
        fieldAt<int32_t>(aux(1), 0xD0 + i * 0x20) = -1;
    aux(1)[0x358] = 0;
    aux(1)[0x35C] = 0;
    // frame aux4: parent null, matrix di +0x20
    std::memset(aux(4), 0, 0x100);
    setIdentityMat(aux(4), 0x20);
    // atomic aux2: geometry aux3
    std::memset(aux(2), 0, 0x100);
    fieldAt<void*>(aux(2), 0x30) = aux(3);
    fieldAt<void*>(aux(2), 0x10) = aux(4);
    std::memset(aux(3), 0, 0x200);
    fieldAt<void*>(aux(3), 0x90) = aux(3) + 0x100;
    fieldAt<uint16_t>(aux(3) + 0x100, 4) = 1;
    fieldAt<void*>(aux(3) + 0x100, 0x28) = aux(2) + 0x80;
    // handling window: record byte2
    if (globp("handling")) {
        unsigned char* h = globp("handling");
        std::memset(h, 0, 0x600);
        fieldAt<uint32_t>(h, 2 * 0xE0 + 0xE0) = 0;
        h[2 * 0xE0 + 0xE0 + 3] = 0;
    }
    if (globp("pMatFx"))
        fieldAt<void*>(globp("pMatFx"), 0) = nullptr;
    for (const char* m : {"maxMat1", "maxMat2", "maxMat3",
                          "maxMat4", "maxDirt"})
        if (globp(m)) fieldAt<int32_t>(globp(m), 0) = -1;
    if (globp("compsUsed")) {
        globp("compsUsed")[0] = 0;
        globp("compsUsed")[1] = 0;
    }
    if (globp("compsToUse")) {
        globp("compsToUse")[0] = (unsigned char)-2;
        globp("compsToUse")[1] = (unsigned char)-2;
    }
    if (globp("weatherOld"))
        fieldAt<uint16_t>(globp("weatherOld"), 0) = 0;
    if (globp("weatherNew"))
        fieldAt<uint16_t>(globp("weatherNew"), 0) = 0;
    // info pool: objects aux5 (4 struktur), flags aux6
    if (globp("infoPool")) {
        std::memset(aux(5), 0, 4 * 0x360);
        std::memset(aux(6), 0x80, 0x100);
        std::memset(aux(10), 0, 0x100);
        fieldAt<void*>(aux(10), 0) = aux(5);
        fieldAt<void*>(aux(10), 8) = aux(6);
        fieldAt<int32_t>(aux(10), 0x10) = 4;
        fieldAt<int32_t>(aux(10), 0x14) = 0;
        fieldAt<void*>(globp("infoPool"), 0) = aux(10);
    }
    for (int i = 0; i < 32; ++i) g_pre.ptrSeq[i] = 4;
    g_pre.frameFoundAux = 4;
}

void seedColStore() {
    // defs aux0 (255 x 0x2C), byteMap aux1, pool aux10
    std::memset(aux(0), 0, 255 * 0x2C);
    std::memset(aux(1), 0xFF, 0x200);
    for (int i = 1; i < 255; ++i) {
        unsigned char* d = aux(0) + i * 0x2C;
        fieldAt<float>(d, 0) = -100.0f;
        fieldAt<float>(d, 4) = 100.0f;
        fieldAt<float>(d, 8) = 100.0f;
        fieldAt<float>(d, 0xC) = -100.0f;
        fieldAt<int16_t>(d, 0x22) = 0;
        fieldAt<int16_t>(d, 0x24) = 0;
        fieldAt<int16_t>(d, 0x26) = 0;
        d[0x28] = 0; d[0x29] = 0; d[0x2A] = 0; d[0x2B] = 0;
    }
    auto def = [&](int i) { return aux(0) + i * 0x2C; };
    aux(1)[1] = 0; aux(1)[2] = 0; aux(1)[3] = 0; aux(1)[4] = 0;
    def(1)[0x29] = 1;              // required, belum loaded
    def(2)[0x28] = 1;              // loaded, tidak required
    def(3)[0x28] = 1; def(3)[0x29] = 1; def(3)[0x2A] = 1;
    fieldAt<int16_t>(def(3), 0x26) = 1;
    def(4)[0x29] = 1; def(4)[0x2B] = 1; // interior required
    std::memset(aux(10), 0, 0x100);
    fieldAt<void*>(aux(10), 0) = aux(0);
    fieldAt<void*>(aux(10), 8) = aux(1);
    fieldAt<int32_t>(aux(10), 0x10) = 255;
    fieldAt<int32_t>(aux(10), 0x14) = 5;
    if (globp("colPool"))
        fieldAt<void*>(globp("colPool"), 0) = aux(10);
    std::memset(aux(2), 0, 0x100); // quad tree
    if (globp("quadTree"))
        fieldAt<void*>(globp("quadTree"), 0) = aux(2);
    if (globp("currArea"))
        fieldAt<int32_t>(globp("currArea"), 0) = 0;
    if (globp("disableStreaming")) globp("disableStreaming")[0] = 0;
    if (globp("infoForModel"))
        std::memset(globp("infoForModel"), 0, 255 * 0x14);
    if (globp("entityArea"))
        fieldAt<int32_t>(globp("entityArea"), 0) = 0;
    if (globp("collisionPosn")) setVec(globp("collisionPosn"), 0, 5, 5, 0);
    if (globp("checkPosn")) globp("checkPosn")[0] = 0;
    // mission cleanup: entri 0 ped, 1 vehicle, sisanya 0
    if (globp("missionCleanUp")) {
        unsigned char* m = globp("missionCleanUp");
        std::memset(m, 0, 75 * 8);
        m[0] = 2; fieldAt<int32_t>(m, 4) = (1 << 8) | 7;
        m[8] = 1; fieldAt<int32_t>(m, 12) = (1 << 8) | 9;
    }
    // ped pool aux3 objects (2 ped), flags aux4;
    // vehicle pool aux5, flags aux6
    std::memset(aux(3), 0, 2 * 0x9C8 > kAuxSize ? kAuxSize : 2 * 0x9C8);
    seedEntity(aux(3) + 0x9C8, 1, 2, 0);
    fieldAt<int32_t>(aux(3) + 0x9C8, 0x54C) = 0;
    std::memset(aux(4), 0xFF, 0x100);
    aux(4)[1] = 7;
    std::memset(aux(11), 0, 0x100);
    fieldAt<void*>(aux(11), 0) = aux(3);
    fieldAt<void*>(aux(11), 8) = aux(4);
    fieldAt<int32_t>(aux(11), 0x10) = 16;
    fieldAt<int32_t>(aux(11), 0x14) = 2;
    if (globp("pedPool"))
        fieldAt<void*>(globp("pedPool"), 0) = aux(11);
    std::memset(aux(5), 0, 0xC68 + 0x100);
    seedEntity(aux(5) + 0xC68, 3, 4, 0);
    std::memset(aux(6), 0xFF, 0x100);
    aux(6)[1] = 9;
    std::memset(objp() + 0x800, 0, 0x100);
    fieldAt<void*>(objp() + 0x800, 0) = aux(5);
    fieldAt<void*>(objp() + 0x800, 8) = aux(6);
    fieldAt<int32_t>(objp() + 0x800, 0x10) = 16;
    fieldAt<int32_t>(objp() + 0x800, 0x14) = 2;
    if (globp("vehPool"))
        fieldAt<void*>(globp("vehPool"), 0) = objp() + 0x800;
    // player ped aux7, vehicle aux8
    seedEntity(aux(7), 0, 0, 0);
    setVec(aux(7), 0x68, 1, 0, 0);
    seedEntity(aux(8), 0, 0, 0);
    setVec(aux(8), 0x68, 2, 0, 0);
    g_pre.findPedAux = 7;
    g_pre.findVehAux = 8;
    g_pre.matchIdx[0] = 1;
    g_pre.matchIdx[1] = 4;
    g_pre.matchCount = 2;
    g_args.vec[0] = 0; g_args.vec[1] = 0; g_args.vec[2] = 0;
    g_args.flag = 0;
}

void seedPedObj(bool player) {
    unsigned char* o = objp();
    std::memset(o, 0, kObjSize);
    seedEntity(o, 0, 0, 0);
    fieldAt<void*>(o, 0x18) = aux(7);
    setIdentityMat(aux(7), 0);
    // audio subobjek di dalam obj
    fieldAt<void*>(o, 0x538) = aux(3); // intelligence
    std::memset(aux(3), 0, 0x100);
    fieldAt<void*>(o, 0x540) = player ? aux(4) : nullptr;
    fieldAt<int32_t>(o, 0x54C) = 0;
    std::memset(o + 0x584, 0, 0x20);
    fieldAt<void*>(o, 0x650) = nullptr; // weapon clump
    fieldAt<void*>(o, 0x708) = nullptr; // my vehicle
    fieldAt<int32_t>(o, 0x720) = 5;     // ped type
    std::memset(o + 0x730, 0, 13 * 0x38);
    for (int i = 0; i < 13; ++i) {
        unsigned char* w = o + 0x730 + i * 0x38;
        fieldAt<int32_t>(w, 0) = 0;
        fieldAt<void*>(w, 0x10) = nullptr;
    }
    fieldAt<int32_t>(o, 0x8DC) = 0;
    fieldAt<void*>(o, 0x900) = nullptr;
    fieldAt<void*>(o, 0x910) = nullptr;
    fieldAt<int32_t>(o, 0x91C) = -1;
    fieldAt<void*>(o, 0x968) = nullptr;
    fieldAt<float>(o, 0x978) = 1.0f;
    fieldAt<int16_t>(o, 0x97C) = 0;
    if (player) {
        std::memset(aux(4), 0, 0x100);
        fieldAt<int32_t>(aux(4), 0x4C) = 2;
        fieldAt<int32_t>(aux(4), 0x5C) = 1;
        fieldAt<int32_t>(aux(4), 0x60) = 1;
        if (globp("assocGroups")) {
            unsigned char* a = globp("assocGroups");
            std::memset(a, 0, 0x100);
            if (globp("animBlocks"))
                fieldAt<void*>(a + 2 * 0x20, 0) =
                    globp("animBlocks") + 3 * 0x20;
        }
        if (globp("animBlocks")) {
            std::memset(globp("animBlocks"), 0, 0x200);
            fieldAt<int16_t>(globp("animBlocks") + 3 * 0x20,
                             0x12) = 2;
        }
    }
    // ped pool: obj di indeks 2
    std::memset(aux(10), 0, 0x100);
    std::memset(aux(11), 0, 0x100);
    aux(11)[2] = 2;
    fieldAt<void*>(aux(10), 0) = o - 2 * 0x9C8;
    fieldAt<void*>(aux(10), 8) = aux(11);
    fieldAt<int32_t>(aux(10), 0x10) = 16;
    fieldAt<int32_t>(aux(10), 0x14) = 5;
    if (globp("pedPool"))
        fieldAt<void*>(globp("pedPool"), 0) = aux(10);
    if (globp("scriptsForBrains")) {
        unsigned char* s = globp("scriptsForBrains");
        std::memset(s, 0, 0x200);
        fieldAt<int16_t>(s, 0) = 3;
    }
    if (globp("numMiami"))
        fieldAt<int32_t>(globp("numMiami"), 0) = 1;
    if (globp("timeMs"))
        fieldAt<uint32_t>(globp("timeMs"), 0) = 123456;
    std::memset(aux(8), 0, 0x100); // weapon info / model info
    fieldAt<uint16_t>(aux(8), 0x22) = 2;
}

void seedAll(int side) {
    g_side = side;
    fillPattern(g_obj[side], kObjSize, 71);
    for (int i = 0; i < kNumAux; ++i)
        fillPattern(g_aux[side][i], kAuxSize, 80 + i);
    for (auto& g : g_globals)
        if (!g.noSeed)
            fillPattern(reinterpret_cast<unsigned char*>(
                            g.storage[side]),
                        g.size, 99);
    for (int i = 0; i < 32; ++i) g_pre.ptrSeq[i] = 4;
    switch (g_claim->kind) {
    case kSphereEnt: case kSphereCaches: case kCheckBuild:
    case kCheckVeh: case kCheckObj: case kCheckPedsCam:
    case kBuildCache: case kCheckPeds: case kConeCast:
        seedCollisionCommon();
        g_pre.findVehAux = 3;
        g_pre.findPedAux = 3;
        g_pre.taskAux = -1;
        g_pre.avoidAux = -1;
        g_pre.holdAux = -1;
        g_args.x = 60; g_args.y = 60; g_args.f1 = 1.0f;
        if (g_claim->kind == kSphereCaches) {
            // cacheIn aux8: entri sphere + box + tri
            unsigned char* c = aux(8);
            c[0] = 2; fieldAt<void*>(c, 8) = aux(0);
            fieldAt<uint16_t>(c, 0x12) = 0;
            c[0x18] = 3; fieldAt<void*>(c + 0x18, 8) = aux(0);
            fieldAt<uint16_t>(c + 0x18, 0x14) = 0;
            c[0x30] = 1; fieldAt<void*>(c + 0x30, 8) = aux(0);
            fieldAt<uint16_t>(c + 0x30, 0x10) = 0;
            fieldAt<int32_t>(objp() + 0x390, 0) = 3;
        }
        if (g_claim->kind == kCheckPedsCam ||
            g_claim->kind == kCheckPeds) {
            // ped entity aux0 dengan intelligence aux3
            fieldAt<void*>(aux(0), 0x538) = aux(3);
            std::memset(aux(3), 0, 0x100);
            seedEntity(aux(3) + 0x200, 1, 0, 0);
            g_pre.holdAux = -1;
            g_pre.floatSeq[0] = 0.5f;
        }
        if (g_claim->kind == kBuildCache ||
            g_claim->kind == kConeCast) {
            seedEntity(aux(3), 10, 0, 0);
            fieldAt<void*>(aux(2), 0) = aux(3);
            g_pre.findPedAux = 3;
            fieldAt<void*>(aux(3), 0x538) = aux(10);
            std::memset(aux(10), 0, 0x100);
            fieldAt<void*>(aux(10), 0x20) = aux(10) + 0x100;
        }
        break;
    case kLoadCol: case kEnsureCol:
        seedColStore();
        break;
    case kSetClump: case kSetRender: case kPreprocess:
    case kReduceMat: case kFindEditable: case kCreateInst:
        seedVehicleInfo(g_claim->kind == kPreprocess ? 7 : 0);
        if (g_claim->kind == kReduceMat ||
            g_claim->kind == kFindEditable) {
            aux(1)[0x358] = 1;
            fieldAt<void*>(aux(1), 0x2F8) = aux(2);
            fieldAt<void*>(aux(1), 0x328) = aux(2);
            g_pre.intSeq[0] = 0x2000;
            g_pre.intSeq[1] = 0;
        }
        if (g_claim->kind == kCreateInst) {
            aux(1)[0x358] = 1;
            fieldAt<void*>(aux(1), 0x2F8) = aux(2);
            fieldAt<void*>(aux(1), 0x328) = nullptr;
            if (globp("compsToUse")) {
                globp("compsToUse")[0] = 0;
                globp("compsToUse")[1] = (unsigned char)-1;
            }
            for (int i = 0; i < 32; ++i) g_pre.ptrSeq[i] = 0;
        }
        break;
    case kSetEditCb: {
        seedVehicleInfo(0);
        // material aux0, texture aux1, cursor aux7->aux8
        std::memset(aux(0), 0, 0x100);
        std::memset(aux(1), 0, 0x100);
        std::memcpy(aux(1) + 0x40, "remapbody", 10);
        fieldAt<void*>(aux(1), 0x20) = aux(1) + 0x40;
        fieldAt<void*>(aux(0), 0) = aux(1);
        fieldAt<uint32_t>(aux(0), 8) = 0xFF00FF3C;
        fieldAt<uint64_t>(aux(0), 0x18) = 0x1122334455667788ull;
        fieldAt<uint32_t>(aux(0), 0x20) = 0xAABBCCDD;
        std::memset(aux(8), 0, 0x200);
        fieldAt<void*>(aux(7), 0) = aux(8);
        std::memset(aux(2), 0, 0x100);
        std::memcpy(aux(2) + 0x40, "lights", 7);
        fieldAt<void*>(aux(2), 0x20) = aux(2) + 0x40;
        std::memset(aux(3), 0, 0x100);
        std::memcpy(aux(3) + 0x40, "lightson", 9);
        fieldAt<void*>(aux(3), 0x20) = aux(3) + 0x40;
        if (globp("remapTex"))
            fieldAt<void*>(globp("remapTex"), 0) = aux(2) + 0x80;
        if (globp("lightsTex"))
            fieldAt<void*>(globp("lightsTex"), 0) = aux(2);
        if (globp("lightsOnTex"))
            fieldAt<void*>(globp("lightsOnTex"), 0) = aux(3);
        if (globp("lightsOn"))
            for (int i = 0; i < 4; ++i)
                globp("lightsOn")[i] = 1;
        if (globp("currentCol"))
            for (int i = 0; i < 4; ++i)
                globp("currentCol")[i] = (unsigned char)(10 + i);
        if (globp("colourTable"))
            for (int i = 0; i < 128; ++i)
                fieldAt<uint32_t>(globp("colourTable"), i * 4) =
                    0xFF000000u | (uint32_t)(i * 257);
        if (globp("lightSurf"))
            std::memset(globp("lightSurf"), 0x5A, 0x20);
        break;
    }
    case kCopD0: {
        seedPedObj(false);
        unsigned char* o = objp();
        seedEntity(aux(0), 1, 0, 0); // partner
        fieldAt<void*>(o, 0x990) = aux(0);
        seedEntity(aux(1), 2, 0, 0); // criminal 0
        seedEntity(aux(2), 3, 0, 0); // criminal 1
        fieldAt<void*>(o, 0x998) = aux(1);
        fieldAt<void*>(o, 0x9A0) = nullptr;
        fieldAt<void*>(o, 0x9A8) = aux(2);
        fieldAt<void*>(o, 0x9B0) = nullptr;
        fieldAt<void*>(o, 0x9B8) = nullptr;
        for (int i : {1, 2}) {
            fieldAt<uint32_t>(aux(i), 0x6B8) = 0;
            fieldAt<uint32_t>(aux(i), 0x588) = 0x40;
            fieldAt<float>(aux(i), 0x978) = 2.0f;
        }
        g_pre.findPedAux = 3;
        std::memset(aux(3), 0, 0x100);
        break;
    }
    case kPedD0:
        seedPedObj(false);
        break;
    case kPlayerD0:
        seedPedObj(true);
        break;
    case kHandD0: {
        unsigned char* o = objp();
        std::memset(o, 0, 0x100);
        fieldAt<int32_t>(o, 0x18) = 5;
        fieldAt<float>(o, 0x1C) = 0.5f;
        o[0x20] = 0x07;
        if (globp("modelInfoPtrs")) {
            for (int i = 394; i <= 397; ++i) {
                unsigned char* mi = aux(0) + (i - 394) * 0x100;
                std::memset(mi, 0, 0x100);
                fieldAt<uint16_t>(mi, 0x22) = 1;
                fieldAt<void*>(globp("modelInfoPtrs"), i * 8) = mi;
            }
        }
        if (globp("animBlock"))
            fieldAt<int32_t>(globp("animBlock"), 0) = 2;
        if (globp("animBlocks")) {
            std::memset(globp("animBlocks"), 0, 0x200);
            fieldAt<int16_t>(globp("animBlocks") + 2 * 0x20,
                             0x12) = 1;
        }
        break;
    }
    }
}

void invokeClaim() {
    bool saved = g_inClaim;
    g_inClaim = true;
    ++g_depth;
    volatile char mark = 0;
    g_stackMark = reinterpret_cast<uintptr_t>(&mark);
    void* fn = g_claimFn[g_side];
    unsigned char* o = objp();
    std::string ret = "void";
    switch (g_claim->kind) {
    case kSphereEnt: {
        using Fn = bool (*)(void*, void*, void*);
        bool r = reinterpret_cast<Fn>(fn)(aux(11), o + 0x100, aux(0));
        ret = r ? "1" : "0";
        break;
    }
    case kSphereCaches: {
        using Fn = bool (*)(void*, void*, int, void*, int*, void*);
        bool r = reinterpret_cast<Fn>(fn)(
            aux(11), o + 0x300, 3, aux(8),
            reinterpret_cast<int*>(o + 0x390), o + 0x340);
        ret = r ? "1" : "0";
        break;
    }
    case kCheckBuild: case kCheckObj: {
        using Fn = bool (*)(int, int, void*, void*, void*, void*);
        bool r = reinterpret_cast<Fn>(fn)(g_args.x, g_args.y,
                                          o + 0x100, aux(11),
                                          o + 0x200, o + 0x300);
        ret = r ? "1" : "0";
        break;
    }
    case kCheckVeh: {
        using Fn = bool (*)(int, int, void*, void*, void*, void*,
                            void*);
        bool r = reinterpret_cast<Fn>(fn)(g_args.x, g_args.y,
                                          o + 0x100, aux(11),
                                          o + 0x200, o + 0x300,
                                          o + 0x340);
        ret = r ? "1" : "0";
        break;
    }
    case kCheckPedsCam: {
        using Fn = bool (*)(int, int, void*, void*, float*);
        bool r = reinterpret_cast<Fn>(fn)(
            g_args.x, g_args.y, aux(11), o + 0x340,
            reinterpret_cast<float*>(o + 0x380));
        ret = r ? "1" : "0";
        break;
    }
    case kBuildCache: {
        using Fn = bool (*)(void*, void*);
        bool r = reinterpret_cast<Fn>(fn)(aux(11), o + 0x100);
        ret = r ? "1" : "0";
        break;
    }
    case kCheckPeds: {
        using Fn = bool (*)(void*, void*, float*);
        bool r = reinterpret_cast<Fn>(fn)(
            aux(11), o + 0x340,
            reinterpret_cast<float*>(o + 0x380));
        ret = r ? "1" : "0";
        break;
    }
    case kConeCast: {
        using Fn = bool (*)(void*, void*, float*, float);
        bool r = reinterpret_cast<Fn>(fn)(
            aux(11), o + 0x100,
            reinterpret_cast<float*>(o + 0x380), g_args.f1);
        ret = r ? "1" : "0";
        break;
    }
    case kLoadCol: {
        struct Vec { float x, y, z; };
        using Fn = void (*)(Vec, bool);
        reinterpret_cast<Fn>(fn)(
            Vec{g_args.vec[0], g_args.vec[1], g_args.vec[2]},
            g_args.flag != 0);
        break;
    }
    case kEnsureCol: {
        using Fn = void (*)(const void*);
        setVec(o + 0x300, 0, g_args.vec[0], g_args.vec[1],
               g_args.vec[2]);
        reinterpret_cast<Fn>(fn)(o + 0x300);
        break;
    }
    case kSetClump: {
        using Fn = void (*)(void*, void*);
        reinterpret_cast<Fn>(fn)(o, aux(0));
        break;
    }
    case kSetEditCb: {
        using Fn = void* (*)(void*, void*);
        void* r = reinterpret_cast<Fn>(fn)(aux(0), aux(7));
        ret = ptrTag(r);
        break;
    }
    case kCreateInst: {
        using Fn = void* (*)(void*);
        void* r = reinterpret_cast<Fn>(fn)(o);
        ret = ptrTag(r);
        break;
    }
    default: {
        using Fn = void (*)(void*);
        reinterpret_cast<Fn>(fn)(o);
        break;
    }
    }
    --g_depth;
    g_inClaim = saved;
    bool wasRecorder = g_inRecorder;
    g_inRecorder = true;
    out(std::string("ret[") + g_claim->mangled + "]=" + ret +
        " depth=" + num(g_depth + 1));
    g_inRecorder = wasRecorder;
}

// ---------------------------------------------------------- perekam
bool recActive() { return g_inClaim && !g_inRecorder; }
void* g_realDelete = nullptr;
void* g_realNew = nullptr;

void doMutate(int mode) {
    g_pre.mutated = true;
    g_inRecorder = true;
    out("mutasi(mode=" + num(mode) + ")");
    g_inRecorder = false;
    unsigned char* o = objp();
    switch (mode) {
    case 1:
        fieldAt<uint64_t>(o, 0x18) ^= 0x1122334455667788ull;
        o[0x47] ^= 0x40;
        aux(0)[0x28] ^= 0x01;
        if (globp("numCache"))
            fieldAt<int32_t>(globp("numCache"), 0) ^= 1;
        if (globp("bCamPeds")) globp("bCamPeds")[0] ^= 1;
        break;
    case 2:
        invokeClaim();
        g_inRecorder = true;
        out("reentransi-selesai");
        g_inRecorder = false;
        break;
    case 3:
        fillPattern(aux(9), kAuxSize, 123);
        g_pre.findPedAux = -1;
        g_pre.findVehAux = -1;
        g_pre.boolSeq[g_pre.boolIdx & 31] ^= 1;
        g_pre.intSeq[g_pre.intIdx & 31] += 7;
        g_pre.plateText = "MUTASI9";
        break;
    default:
        break;
    }
    g_inRecorder = true;
}

struct Guard {
    bool saved;
    ~Guard() { g_inRecorder = saved; }
};

bool tagSilent(int tag) {
    if (tag == kTagColLineCtor || tag == kTagColBoxSet ||
        tag == kTagColSphereSet)
        return true;
    if (tag == kTagGetFrameFromId &&
        g_claim->kind == kPreprocess)
        return true;
    if ((tag == kTagStructCtor || tag == kTagNew) &&
        g_claim->kind == kSetClump)
        return true;
    return false;
}

void* presetPtr(int tag, void* a) {
    switch (tag) {
    case kTagFindPed:
        return g_pre.findPedAux < 0 ? nullptr : aux(g_pre.findPedAux);
    case kTagFindVeh:
        return g_pre.findVehAux < 0 ? nullptr : aux(g_pre.findVehAux);
    case kTagFindSpeed:
        return aux(11);
    case kTagFindWanted:
        return aux(g_pre.findWantedAux);
    case kTagFindTask:
        return g_pre.taskAux < 0 ? nullptr : aux(g_pre.taskAux);
    case kTagAvoidVeh:
        return g_pre.avoidAux < 0 ? nullptr : aux(g_pre.avoidAux);
    case kTagGetTaskHold:
        return g_pre.holdAux < 0 ? nullptr : aux(g_pre.holdAux);
    case kTagGetColModel:
        return aux(4);
    case kTagGetLink:
        return aux(10) + 0x100;
    case kTagWeaponInfo: case kTagClumpModelInfo:
        return aux(8);
    case kTagGetFrameFromId:
        return aux(g_pre.frameFoundAux);
    case kTagMalloc:
        return aux(9);
    case kTagNew:
        return g_claim->kind == kSetClump ? aux(5) : aux(9) + 0x100;
    case kTagFrameCreate: case kTagAtomicClone:
    case kTagFirstObject: case kTagSecondObject:
    case kTagFirstChild: case kTagFrameLtm:
    case kTagBaseCreateInst: case kTagSetupClump:
    case kTagFirstAtomic: {
        int idx = g_pre.ptrSeq[g_pre.ptrIdx++ & 31];
        return idx < 0 ? nullptr : aux(idx);
    }
    case kTagForAllChildren: case kTagForAllObjects:
    case kTagClumpForAll: case kTagGeomForAll:
    case kTagRemoveChild: case kTagFrameAddChild:
    case kTagAtomicSetFrame: case kTagClumpAddAtomic:
    case kTagRemoveAtomic: case kTagFrameUpdate:
    case kTagFrameTransform: case kTagAppendMat:
        return a;
    default:
        return nullptr;
    }
}

void* recImpl(int tag, void* a, void* b, void* c, void* d) {
    if (!recActive()) {
        if (tag == kTagDelete && g_realDelete) {
            using Fn = void (*)(void*);
            reinterpret_cast<Fn>(g_realDelete)(a);
        } else if (tag == kTagNew && g_realNew) {
            using Fn = void* (*)(size_t);
            return reinterpret_cast<Fn>(g_realNew)(
                reinterpret_cast<size_t>(a));
        }
        return nullptr;
    }
    Guard guard{g_inRecorder};
    g_inRecorder = true;
    // Hasil preset ditangkap sebelum mutasi/efek.
    void* ret = presetPtr(tag, a);
    long long retNum = 0;
    bool hasRetNum = false;
    switch (tag) {
    case kTagDoesNotCollide: case kTagCameraIgnore:
    case kTagIsPlayer: case kTagIsExtra: case kTagFade:
        retNum = g_pre.boolSeq[g_pre.boolIdx++ & 31];
        hasRetNum = true;
        ret = reinterpret_cast<void*>(static_cast<uintptr_t>(retNum));
        break;
    case kTagRand: case kTagAtomicId: case kTagHierarchyId:
        retNum = g_pre.intSeq[g_pre.intIdx++ & 31];
        hasRetNum = true;
        ret = reinterpret_cast<void*>(static_cast<uintptr_t>(retNum));
        break;
    case kTagCycles:
        retNum = 1000 + g_tagCount[tag] * 100;
        hasRetNum = true;
        ret = reinterpret_cast<void*>(static_cast<uintptr_t>(retNum));
        break;
    case kTagCyclesPerMs:
        retNum = 1000;
        hasRetNum = true;
        ret = reinterpret_cast<void*>(static_cast<uintptr_t>(retNum));
        break;
    default:
        break;
    }
    bool silent = tagSilent(tag);
    bool first = g_sinkTotal == 0;
    if (!silent) {
        ++g_sinkTotal;
        ++g_tagCount[tag];
    }
    // Efek perekam yang dinyatakan.
    switch (tag) {
    case kTagAllocMat:
        if (a) fieldAt<void*>(a, 0x18) = aux(7);
        setIdentityMat(aux(7), 0);
        break;
    case kTagUpdateMat:
        if (b) {
            setIdentityMat(reinterpret_cast<unsigned char*>(b), 0);
            if (a)
                setVec(reinterpret_cast<unsigned char*>(b), 0x30,
                       fieldAt<float>(a, 0), fieldAt<float>(a, 4),
                       fieldAt<float>(a, 8));
        }
        break;
    case kTagNormalise:
        if (a) {
            float x = fieldAt<float>(a, 0);
            float y = fieldAt<float>(a, 4);
            float z = fieldAt<float>(a, 8);
            float m = std::sqrt(x * x + y * y + z * z);
            if (m > 0) {
                fieldAt<float>(a, 0) = x / m;
                fieldAt<float>(a, 4) = y / m;
                fieldAt<float>(a, 8) = z / m;
            } else {
                fieldAt<float>(a, 0) = 1.0f;
                fieldAt<float>(a, 4) = 0;
                fieldAt<float>(a, 8) = 0;
            }
        }
        break;
    case kTagColLineCtor:
        if (a && b && c) {
            std::memcpy(a, b, 12);
            std::memcpy(reinterpret_cast<unsigned char*>(a) + 0xC,
                        c, 12);
            setVec(reinterpret_cast<unsigned char*>(a), 0x18,
                   fieldAt<float>(c, 0) - fieldAt<float>(b, 0),
                   fieldAt<float>(c, 4) - fieldAt<float>(b, 4),
                   fieldAt<float>(c, 8) - fieldAt<float>(b, 8));
        }
        break;
    case kTagColBoxSet:
        if (a && b && c) {
            std::memcpy(a, b, 12);
            std::memcpy(reinterpret_cast<unsigned char*>(a) + 0xC,
                        c, 12);
            reinterpret_cast<unsigned char*>(a)[0x18] =
                (unsigned char)reinterpret_cast<uintptr_t>(d);
        }
        break;
    case kTagBaseSetClump:
        if (a) fieldAt<void*>(a, 0x40) = b;
        break;
    case kTagGenPlate:
        if (a) {
            char* buf = reinterpret_cast<char*>(a);
            std::strncpy(buf, g_pre.plateText, 8);
            buf[8] = '\0';
        }
        break;
    case kTagRemoveRef:
        if (a) {
            uint16_t& rc = fieldAt<uint16_t>(a, 0x22);
            rc = (uint16_t)(rc - 1);
        }
        break;
    case kTagForAllMatch: {
        // Invoke callback ColStore atas ColDef preset.
        if (b && c) {
            using Cb = void (*)(const void*, void*);
            for (int i = 0; i < g_pre.matchCount; ++i)
                reinterpret_cast<Cb>(c)(
                    b, aux(0) + g_pre.matchIdx[i] * 0x2C);
        }
        break;
    }
    case kTagForAllChildren: {
        // Tulis found preset untuk pencarian nama/id;
        // CollapseFramesCB data=frame, tidak ditulis.
        std::string cb = ptrTag(b);
        if (c && (cb.find("FindFrame") != std::string::npos ||
                  cb.find("lambda") != std::string::npos))
            fieldAt<void*>(c, 8) = aux(g_pre.frameFoundAux);
        if (cb.find("FindFrameFromIdCB") != std::string::npos)
            silent = true;
        break;
    }
    case kTagForAllObjects: {
        std::string cb = ptrTag(b);
        if (c && cb.find("GetOkAndDamaged") != std::string::npos) {
            fieldAt<void*>(c, 0) = aux(2);
            fieldAt<void*>(c, 8) = aux(2);
        }
        break;
    }
    default:
        break;
    }
    if (silent) return ret;
    std::string line = std::string(kTagName[tag]) +
                       "[sink](depth=" + num(g_depth);
    auto argPtr = [&](const char* n, void* p) {
        line += std::string(",") + n + "=" + ptrTag(p);
    };
    auto argNum = [&](const char* n, void* p) {
        line += std::string(",") + n + "=" +
                num(static_cast<long long>(
                    reinterpret_cast<intptr_t>(p)));
    };
    auto argStr = [&](const char* n, void* p) {
        const char* s = reinterpret_cast<const char*>(p);
        line += std::string(",") + n + "=" +
                (s ? std::string(s, strnlen(s, 32))
                   : std::string("NULL"));
    };
    switch (tag) {
    case kTagFindPed: case kTagFindVeh: case kTagFindSpeed:
    case kTagFindWanted:
        argNum("a", a); argPtr("ret", ret);
        break;
    case kTagFindTask:
        argPtr("a", a); argNum("type", b); argPtr("ret", ret);
        break;
    case kTagForAllMatch:
        argPtr("quad", a);
        if (b)
            line += ",point=" + fbits(fieldAt<float>(b, 0)) +
                    "/" + fbits(fieldAt<float>(b, 4));
        argPtr("cb", c);
        break;
    case kTagRequestModel:
        argNum("a", a); argNum("b", b);
        break;
    case kTagRemoveModel: case kTagLoadAllReq:
    case kTagRemoveAnimRef: case kTagRemoveGroup:
    case kTagSetMission: case kTagFade:
        argNum("a", a);
        if (hasRetNum) line += ",ret=" + num(retNum);
        break;
    case kTagMessage:
        argPtr("mgr", a); argStr("msg", b);
        argNum("c", c); argNum("d", d);
        break;
    case kTagGenPlate:
        argNum("size", b);
        break;
    case kTagSetupClump:
        argPtr("clump", a); argStr("buf", b);
        argNum("design", c); argPtr("ret", ret);
        break;
    case kTagSetFrameIds: {
        argPtr("a", a);
        // Nama entri assoc pertama (pointer DSO berbeda
        // per sisi, stringnya sama).
        if (b) {
            const char* name = fieldAt<const char*>(b, 0);
            line += std::string(",assoc0=") +
                    (name ? std::string(name, strnlen(name, 32))
                          : std::string("NULL"));
        }
        break;
    }
    case kTagForAllChildren: case kTagForAllObjects: {
        argPtr("frame", a); argPtr("cb", b); argPtr("data", c);
        std::string cb = ptrTag(b);
        if (c && (cb.find("FindFrameFromName") !=
                      std::string::npos ||
                  cb.find("lambda") != std::string::npos)) {
            const char* name = fieldAt<const char*>(c, 0);
            line += std::string(",name=") +
                    (name ? std::string(name, strnlen(name, 32))
                          : std::string("NULL"));
        }
        if (tag == kTagForAllObjects && c &&
            ptrTag(c) == "STACK")
            line += ",dataNum=" +
                    num(static_cast<long long>(
                        reinterpret_cast<intptr_t>(
                            fieldAt<void*>(c, 0))));
        break;
    }
    case kTagClumpForAll: case kTagGeomForAll: {
        argPtr("a", a); argPtr("cb", b); argPtr("data", c);
        std::string cb = ptrTag(b);
        if (c && cb.find("UseReduced") != std::string::npos)
            line += ",listNum=" +
                    num(fieldAt<int32_t>(c, 8)) +
                    ",listSpace=" + num(fieldAt<int32_t>(c, 0xC));
        if (c && cb.find("GetEditable") != std::string::npos)
            line += ",counts=" +
                    num(fieldAt<int32_t>(c, 8)) + "/" +
                    num(fieldAt<int32_t>(c, 0xC)) + "/" +
                    num(fieldAt<int32_t>(c, 0x10)) + "/" +
                    num(fieldAt<int32_t>(c, 0x14)) + "/" +
                    num(fieldAt<int32_t>(c, 0x18));
        break;
    }
    case kTagAppendMat: case kTagDeinitMat:
        argPtr("list", a); argPtr("mat", b);
        if (a && ptrTag(a) == "STACK")
            line += ",listNum=" + num(fieldAt<int32_t>(a, 8));
        break;
    case kTagClearClumpFlag: case kTagAtomicSetFrame:
    case kTagClumpAddAtomic: case kTagRemoveAtomic:
    case kTagFrameAddChild: case kTagSetAtomicRenderCb:
    case kTagCleanUp: case kTagRegisterRef:
    case kTagRemovePursuit: case kTagUpdateMat:
        argPtr("a", a); argPtr("b", b);
        break;
    case kTagTransformPoints:
        argPtr("out", a); argPtr("in", b); argNum("n", c);
        argPtr("mat", d);
        break;
    case kTagFrameTransform:
        argPtr("frame", a); argPtr("mat", b); argNum("combine", c);
        break;
    case kTagMalloc: case kTagNew:
        argNum("size", a); argPtr("ret", ret);
        break;
    case kTagCycles: case kTagCyclesPerMs: case kTagRand:
    case kTagAtomicId: case kTagHierarchyId:
        argPtr("a", a);
        line += ",ret=" + num(retNum);
        break;
    case kTagDoesNotCollide: case kTagCameraIgnore:
    case kTagIsPlayer: case kTagIsExtra:
        argPtr("a", a);
        if (b) argPtr("b", b);
        line += ",ret=" + num(retNum);
        break;
    case kTagGetColModel: case kTagGetFrameFromId:
    case kTagFrameCreate: case kTagAtomicClone:
    case kTagFirstObject: case kTagSecondObject:
    case kTagFirstChild: case kTagFrameLtm:
    case kTagBaseCreateInst: case kTagFirstAtomic:
    case kTagGetLink: case kTagWeaponInfo:
    case kTagClumpModelInfo: case kTagGetTaskHold:
    case kTagAvoidVeh:
        argPtr("a", a);
        if (tag == kTagGetFrameFromId) argNum("id", b);
        if (tag == kTagGetTaskHold) argNum("b", b);
        argPtr("ret", ret);
        break;
    case kTagNormalise:
        argPtr("a", a);
        if (a)
            line += ",vec=" + fbits(fieldAt<float>(a, 0)) + "/" +
                    fbits(fieldAt<float>(a, 4)) + "/" +
                    fbits(fieldAt<float>(a, 8));
        break;
    case kTagClearScan: case kTagSuspend: case kTagResume:
    case kTagLockScratch: case kTagInitScratch:
    case kTagReleaseScratch:
        break;
    default:
        argPtr("a", a);
        if (b) argPtr("b", b);
        break;
    }
    line += "," + snap() + ")";
    out(line);
    if (first && g_pre.mutateMode && !g_pre.mutated)
        doMutate(g_pre.mutateMode);
    return ret;
}

#define REC_FN(name, tag)                                              \
    void* rec_##name(void* a, void* b, void* c, void* d) {             \
        return recImpl(tag, a, b, c, d);                               \
    }
REC_FN(findPed, kTagFindPed)
REC_FN(findVeh, kTagFindVeh)
REC_FN(findSpeed, kTagFindSpeed)
REC_FN(findWanted, kTagFindWanted)
REC_FN(isExtra, kTagIsExtra)
REC_FN(allocMat, kTagAllocMat)
REC_FN(updateMat, kTagUpdateMat)
REC_FN(getColModel, kTagGetColModel)
REC_FN(doesNotCollide, kTagDoesNotCollide)
REC_FN(cameraIgnore, kTagCameraIgnore)
REC_FN(normalise, kTagNormalise)
REC_FN(isPlayer, kTagIsPlayer)
REC_FN(registerRef, kTagRegisterRef)
REC_FN(getTaskHold, kTagGetTaskHold)
REC_FN(clearScan, kTagClearScan)
REC_FN(findTask, kTagFindTask)
REC_FN(avoidVeh, kTagAvoidVeh)
REC_FN(forAllMatch, kTagForAllMatch)
REC_FN(requestModel, kTagRequestModel)
REC_FN(removeModel, kTagRemoveModel)
REC_FN(loadAllReq, kTagLoadAllReq)
REC_FN(fade, kTagFade)
REC_FN(message, kTagMessage)
REC_FN(suspend, kTagSuspend)
REC_FN(resume, kTagResume)
REC_FN(carFx, kTagCarFx)
REC_FN(frameCreate, kTagFrameCreate)
REC_FN(frameUpdate, kTagFrameUpdate)
REC_FN(frameLtm, kTagFrameLtm)
REC_FN(genPlate, kTagGenPlate)
REC_FN(setupClump, kTagSetupClump)
REC_FN(baseSetClump, kTagBaseSetClump)
REC_FN(setFrameIds, kTagSetFrameIds)
REC_FN(forAllChildren, kTagForAllChildren)
REC_FN(forAllObjects, kTagForAllObjects)
REC_FN(firstObject, kTagFirstObject)
REC_FN(secondObject, kTagSecondObject)
REC_FN(removeAtomic, kTagRemoveAtomic)
REC_FN(transformPoints, kTagTransformPoints)
REC_FN(frameDestroy, kTagFrameDestroy)
REC_FN(hierarchyId, kTagHierarchyId)
REC_FN(removeChild, kTagRemoveChild)
REC_FN(firstChild, kTagFirstChild)
REC_FN(atomicClone, kTagAtomicClone)
REC_FN(atomicSetFrame, kTagAtomicSetFrame)
REC_FN(clumpAddAtomic, kTagClumpAddAtomic)
REC_FN(setAtomicRenderCb, kTagSetAtomicRenderCb)
REC_FN(frameAddChild, kTagFrameAddChild)
REC_FN(getFrameFromId, kTagGetFrameFromId)
REC_FN(lockScratch, kTagLockScratch)
REC_FN(initScratch, kTagInitScratch)
REC_FN(mallocSink, kTagMalloc)
REC_FN(releaseScratch, kTagReleaseScratch)
REC_FN(cycles, kTagCycles)
REC_FN(cyclesPerMs, kTagCyclesPerMs)
REC_FN(clumpForAll, kTagClumpForAll)
REC_FN(atomicId, kTagAtomicId)
REC_FN(appendMat, kTagAppendMat)
REC_FN(deinitMat, kTagDeinitMat)
REC_FN(clearClumpFlag, kTagClearClumpFlag)
REC_FN(geomForAll, kTagGeomForAll)
REC_FN(baseCreateInst, kTagBaseCreateInst)
REC_FN(frameTransform, kTagFrameTransform)
REC_FN(cleanUp, kTagCleanUp)
REC_FN(removePursuit, kTagRemovePursuit)
REC_FN(pedDelete, kTagPedDelete)
REC_FN(pedDtor, kTagPedDtor)
REC_FN(taskComplexDtor, kTagTaskComplexDtor)
REC_FN(physicalDtor, kTagPhysicalDtor)
REC_FN(removeAnimRef, kTagRemoveAnimRef)
REC_FN(removeGroup, kTagRemoveGroup)
REC_FN(removeRef, kTagRemoveRef)
REC_FN(setMission, kTagSetMission)
REC_FN(removeBrain, kTagRemoveBrain)
REC_FN(worldRemove, kTagWorldRemove)
REC_FN(clearBlip, kTagClearBlip)
REC_FN(removeConv, kTagRemoveConv)
REC_FN(extinguish, kTagExtinguish)
REC_FN(releaseCover, kTagReleaseCover)
REC_FN(updatePedCount, kTagUpdatePedCount)
REC_FN(speechTerm, kTagSpeechTerm)
REC_FN(weaponAudioTerm, kTagWeaponAudioTerm)
REC_FN(pedAudioTerm, kTagPedAudioTerm)
REC_FN(pedIntelDtor, kTagPedIntelDtor)
REC_FN(pedIntelDelete, kTagPedIntelDelete)
REC_FN(soundDtor, kTagSoundDtor)
REC_FN(twinDtor, kTagTwinDtor)
REC_FN(weaponShutdown, kTagWeaponShutdown)
REC_FN(weaponInfo, kTagWeaponInfo)
REC_FN(clumpModelInfo, kTagClumpModelInfo)
REC_FN(firstAtomic, kTagFirstAtomic)
REC_FN(skin, kTagSkin)
REC_FN(clumpDestroy, kTagClumpDestroy)
REC_FN(getLink, kTagGetLink)
REC_FN(setLink, kTagSetLink)
REC_FN(taskDelete, kTagTaskDelete)
REC_FN(matrixDtor, kTagMatrixDtor)
REC_FN(colLineCtor, kTagColLineCtor)
REC_FN(colBoxSet, kTagColBoxSet)
REC_FN(quatSet, kTagQuatSet)
REC_FN(structCtor, kTagStructCtor)
REC_FN(deleteSink, kTagDelete)
REC_FN(newSink, kTagNew)
REC_FN(randSink, kTagRand)
#undef REC_FN

struct Vec3 { float x, y, z; };
struct Mat50 { unsigned char b[0x50]; };

Vec3 rec_boundCentre(void* a) {
    if (!recActive()) return Vec3{0, 0, 0};
    Guard guard{g_inRecorder};
    g_inRecorder = true;
    int idx = g_pre.boundIdx++ & 3;
    Vec3 r{g_pre.bound[idx][0], g_pre.bound[idx][1],
           g_pre.bound[idx][2]};
    bool first = g_sinkTotal == 0;
    ++g_sinkTotal;
    ++g_tagCount[kTagBoundCentre];
    out(std::string(kTagName[kTagBoundCentre]) +
        "[sink](depth=" + num(g_depth) + ",a=" + ptrTag(a) +
        ",ret=" + fbits(r.x) + "/" + fbits(r.y) + "/" +
        fbits(r.z) + "," + snap() + ")");
    if (first && g_pre.mutateMode && !g_pre.mutated)
        doMutate(g_pre.mutateMode);
    return r;
}
float rec_nearest(void* a) {
    if (!recActive()) return 0;
    Guard guard{g_inRecorder};
    g_inRecorder = true;
    float r = g_pre.floatSeq[g_pre.floatIdx++ & 15];
    bool first = g_sinkTotal == 0;
    ++g_sinkTotal;
    ++g_tagCount[kTagNearest];
    out(std::string(kTagName[kTagNearest]) +
        "[sink](depth=" + num(g_depth) + ",a=" + ptrTag(a) +
        ",ret=" + fbits(r) + "," + snap() + ")");
    if (first && g_pre.mutateMode && !g_pre.mutated)
        doMutate(g_pre.mutateMode);
    return r;
}
Vec3 rec_matVec(const void* mat, const Vec3* v) {
    if (!recActive()) return v ? *v : Vec3{0, 0, 0};
    Guard guard{g_inRecorder};
    g_inRecorder = true;
    Vec3 r = v ? *v : Vec3{0, 0, 0};
    bool first = g_sinkTotal == 0;
    ++g_sinkTotal;
    ++g_tagCount[kTagMatVec];
    out(std::string(kTagName[kTagMatVec]) +
        "[sink](depth=" + num(g_depth) + ",mat=" + ptrTag(mat) +
        ",vec=" + fbits(r.x) + "/" + fbits(r.y) + "/" +
        fbits(r.z) + "," + snap() + ")");
    if (first && g_pre.mutateMode && !g_pre.mutated)
        doMutate(g_pre.mutateMode);
    return r;
}
void rec_invertOrig(const void* in, void* outp) {
    if (!recActive()) return;
    Guard guard{g_inRecorder};
    g_inRecorder = true;
    if (outp)
        setIdentityMat(reinterpret_cast<unsigned char*>(outp), 0);
    bool first = g_sinkTotal == 0;
    ++g_sinkTotal;
    ++g_tagCount[kTagInvert];
    out(std::string(kTagName[kTagInvert]) +
        "[sink](depth=" + num(g_depth) + ",in=" + ptrTag(in) +
        "," + snap() + ")");
    if (first && g_pre.mutateMode && !g_pre.mutated)
        doMutate(g_pre.mutateMode);
}
Mat50 rec_invertRev(const void* in) {
    Mat50 m;
    std::memset(m.b, 0, sizeof m.b);
    setIdentityMat(m.b, 0);
    if (!recActive()) return m;
    Guard guard{g_inRecorder};
    g_inRecorder = true;
    bool first = g_sinkTotal == 0;
    ++g_sinkTotal;
    ++g_tagCount[kTagInvert];
    out(std::string(kTagName[kTagInvert]) +
        "[sink](depth=" + num(g_depth) + ",in=" + ptrTag(in) +
        "," + snap() + ")");
    if (first && g_pre.mutateMode && !g_pre.mutated)
        doMutate(g_pre.mutateMode);
    return m;
}
void rec_matrixRotate(void* mat, const float* axis, float angle,
                      int combine) {
    if (!recActive()) return;
    Guard guard{g_inRecorder};
    g_inRecorder = true;
    bool first = g_sinkTotal == 0;
    ++g_sinkTotal;
    ++g_tagCount[kTagMatrixRotate];
    std::string line = std::string(kTagName[kTagMatrixRotate]) +
                       "[sink](depth=" + num(g_depth) +
                       ",mat=" + ptrTag(mat);
    if (axis)
        line += ",axis=" + fbits(axis[0]) + "/" + fbits(axis[1]) +
                "/" + fbits(axis[2]);
    line += ",angle=" + fbits(angle) +
            ",combine=" + num(combine) + "," + snap() + ")";
    out(line);
    if (first && g_pre.mutateMode && !g_pre.mutated)
        doMutate(g_pre.mutateMode);
}
void rec_colSphereSet(void* a, float radius, const void* centre,
                      int surface, int piece, int lighting) {
    if (!recActive() || !a) return;
    Guard guard{g_inRecorder};
    g_inRecorder = true;
    if (centre) std::memcpy(a, centre, 12);
    fieldAt<float>(a, 0xC) = radius;
    unsigned char* p = reinterpret_cast<unsigned char*>(a);
    p[0x10] = (unsigned char)surface;
    p[0x11] = (unsigned char)piece;
    p[0x12] = (unsigned char)lighting;
}
int rec_strncmp(const char* a, const char* b, size_t n) {
    int r = (a && b) ? std::strncmp(a, b, n) : -1;
    if (!recActive()) return r;
    Guard guard{g_inRecorder};
    g_inRecorder = true;
    bool first = g_sinkTotal == 0;
    ++g_sinkTotal;
    ++g_tagCount[kTagStrncmp];
    out(std::string(kTagName[kTagStrncmp]) +
        "[sink](depth=" + num(g_depth) + ",a=" +
        (a ? std::string(a, strnlen(a, 32)) : std::string("NULL")) +
        ",b=" +
        (b ? std::string(b, strnlen(b, 32)) : std::string("NULL")) +
        ",n=" + num((long long)n) + ",ret=" + num(r) + "," +
        snap() + ")");
    if (first && g_pre.mutateMode && !g_pre.mutated)
        doMutate(g_pre.mutateMode);
    return r;
}
int rec_strcmp(const char* a, const char* b) {
    int r = (a && b) ? std::strcmp(a, b) : -1;
    if (!recActive()) return r;
    Guard guard{g_inRecorder};
    g_inRecorder = true;
    bool first = g_sinkTotal == 0;
    ++g_sinkTotal;
    ++g_tagCount[kTagStrcmp];
    out(std::string(kTagName[kTagStrcmp]) +
        "[sink](depth=" + num(g_depth) + ",a=" +
        (a ? std::string(a, strnlen(a, 32)) : std::string("NULL")) +
        ",b=" +
        (b ? std::string(b, strnlen(b, 32)) : std::string("NULL")) +
        ",ret=" + num(r) + "," + snap() + ")");
    if (first && g_pre.mutateMode && !g_pre.mutated)
        doMutate(g_pre.mutateMode);
    return r;
}

// ------------------------------------------------------------ GOT patch
std::vector<void**> findGotSlots(void* fnPtr, const char* name) {
    std::vector<void**> slots;
    Dl_info info{};
    if (!fnPtr || !dladdr(fnPtr, &info) || !info.dli_fbase)
        return slots;
    uintptr_t base = reinterpret_cast<uintptr_t>(info.dli_fbase);
    const auto* eh = reinterpret_cast<const Elf64_Ehdr*>(base);
    if (std::memcmp(eh->e_ident, ELFMAG, SELFMAG) != 0)
        return slots;
    const Elf64_Dyn* dyn = nullptr;
    for (int i = 0; i < eh->e_phnum; ++i) {
        const auto* ph = reinterpret_cast<const Elf64_Phdr*>(
            base + eh->e_phoff + i * eh->e_phentsize);
        if (ph->p_type == PT_DYNAMIC)
            dyn = reinterpret_cast<const Elf64_Dyn*>(base +
                                                     ph->p_vaddr);
    }
    if (!dyn) return slots;
    uintptr_t ranges[2] = {0, 0};
    size_t sizes[2] = {0, 0};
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
            const auto* rel =
                reinterpret_cast<const Elf64_Rela*>(ranges[r] + off);
            unsigned sym = ELF64_R_SYM(rel->r_info);
            if (!sym) continue;
            const auto* s = reinterpret_cast<const Elf64_Sym*>(
                symtab + sym * sizeof(Elf64_Sym));
            const char* symName =
                reinterpret_cast<const char*>(strtab + s->st_name);
            if (std::strcmp(symName, name) == 0)
                slots.push_back(
                    reinterpret_cast<void**>(norm(rel->r_offset)));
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
    void** slot = nullptr;
    void* old = nullptr;
    bool ok = false;
    bool apply(void** s, void* value) {
        slot = s;
        long ps = sysconf(_SC_PAGESIZE);
        if (!slot || ps <= 0) return false;
        uintptr_t page = reinterpret_cast<uintptr_t>(slot) &
                         ~(uintptr_t)(ps - 1);
        if (mprotect(reinterpret_cast<void*>(page),
                     (size_t)ps + sizeof(void*),
                     PROT_READ | PROT_WRITE) != 0)
            return false;
        old = *slot;
        *slot = value;
        ok = true;
        return true;
    }
    void restore() {
        if (ok && slot) *slot = old;
        ok = false;
    }
};
struct Sides {
    std::vector<GotPatch> patches;
    ~Sides() {
        for (auto& p : patches) p.restore();
    }
};
struct SinkDef {
    int tag;
    const char* origName;
    const char* revName;
    uint32_t origAddr;
    void* rec;
    int sides; // 1 orig, 2 rev
};

bool setup(dt::Ctx& c, Sides& s) {
    g_claimFn[0] = c.origFn(g_claim->mangled);
    g_claimFn[1] = c.revFn(g_claim->mangled);
    if (!g_claimFn[0] || !g_claimFn[1]) {
        c.check(false, "batch2_small fn orig/rev");
        return false;
    }
    g_origBase = dsoBase(g_claimFn[0]);
    g_revBase = dsoBase(g_claimFn[1]);
    bool ok = g_origBase != 0 &&
              reinterpret_cast<uintptr_t>(g_claimFn[0]) ==
                  g_origBase + g_claim->addr;
    c.check(ok, "batch2_small orig alamat ledger");
    if (!ok) return false;
    if (!g_realDelete) g_realDelete = dlsym(RTLD_DEFAULT, "_ZdlPv");
    if (!g_realNew) g_realNew = dlsym(RTLD_DEFAULT, "_Znwm");

    g_globals.clear();
    g_known.clear();
    auto addG = [&](const char* label, const char* origName,
                    const char* revName, uint32_t addr,
                    size_t windowOff, size_t size, size_t hashOff,
                    size_t hashSize, bool noSeed = false) {
        GlobalSlot g;
        g.label = label;
        g.origName = origName;
        g.revName = revName;
        g.origAddr = addr;
        g.windowOff = windowOff;
        g.size = size;
        g.hashOff = hashOff;
        g.hashSize = hashSize;
        g.noSeed = noSeed;
        g_globals.push_back(std::move(g));
    };
    auto addK = [&](const char* role, const char* origName,
                    uint32_t addr, const char* revName = nullptr,
                    bool isVtable = false) {
        KnownFn k;
        k.role = role;
        k.origName = origName;
        k.origAddr = addr;
        k.revName = revName;
        k.isVtable = isVtable;
        g_known.push_back(k);
    };
    Kind kind = g_claim->kind;
    bool collision = kind <= kConeCast;
    bool models = kind >= kSetClump && kind <= kSetEditCb;
    if (collision) {
        addG("modelInfoPtrs", "_ZN10CModelInfo16ms_modelInfoPtrsE",
             nullptr, 0xB666E0, 0, 512, 0, 128);
        addG("sectors", "_ZN6CWorld11ms_aSectorsE", nullptr,
             0xBDCB20, 115200, 8192, 960, 2048);
        addG("repeatSectors", "_ZN6CWorld17ms_aRepeatSectorsE",
             nullptr, 0xC14F20, 0, 6144, 4896, 24);
        addG("scanCode", "_ZN6CWorld19ms_nCurrentScanCodeE",
             nullptr, 0xC18350, 0, 2, 0, 2);
        addG("ignoreEnt", "_ZN6CWorld13pIgnoreEntityE", nullptr,
             0xBDCAF8, 0, 8, 0, 8);
        addG("gpColCache", "gpColCache", nullptr, 0x975FF0, 0, 8,
             0, 8);
        addG("gpColCache2", "gpColCache2", nullptr, 0x975FF8, 0,
             8, 0, 8);
        addG("numCache", "gNumColCacheEntries", nullptr, 0x976000,
             0, 4, 0, 4);
        addG("numInvisible", "gNumEntitiesSetInvisible", nullptr,
             0x976004, 0, 4, 0, 4);
        addG("invisiblePtr", "gpMadeInvisibleEntities", nullptr,
             0x976008, 0, 8, 0, 8);
        addG("gnLeft", "gnLeft", nullptr, 0x976058, 0, 4, 0, 4);
        addG("gnBottom", "gnBottom", nullptr, 0x97605C, 0, 4, 0,
             4);
        addG("gnRight", "gnRight", nullptr, 0x976060, 0, 4, 0, 4);
        addG("gnTop", "gnTop", nullptr, 0x976064, 0, 4, 0, 4);
        addG("gbDouble", "_ZL25gbTryDoubleSidedCollision",
             "gbTryDoubleSidedCollision", 0x976080, 0, 1, 0, 1);
        addG("bCamVeh", "_ZN10CCollision23bCamCollideWithVehiclesE",
             nullptr, 0x85EBEC, 0, 1, 0, 1);
        addG("bCamObj", "_ZN10CCollision22bCamCollideWithObjectsE",
             nullptr, 0x85EBED, 0, 1, 0, 1);
        addG("bCamBuild",
             "_ZN10CCollision24bCamCollideWithBuildingsE", nullptr,
             0x85EBEE, 0, 1, 0, 1);
        addG("bCamPeds", "_ZN10CCollision19bCamCollideWithPedsE",
             nullptr, 0x85EBEF, 0, 1, 0, 1);
        addG("relVel",
             "_ZN10CCollision29relVelCamCollisionVehiclesSqrE",
             nullptr, 0x85EBF0, 0, 4, 0, 4);
        addG("limitPrec", "gLimitPrecisionOfBinarySearch", nullptr,
             0x85EBE8, 0, 4, 0, 4);
        addG("pedWidth", "gPedCylinderWidth", nullptr, 0x885C38, 0,
             4, 0, 4);
        addG("lastRadius",
             "gLastRadiusUsedInCollisionPreventionOfCamera", nullptr,
             0xBBBA2C, 0, 4, 0, 4);
        addG("theCamera", "TheCamera", nullptr, 0xBBA8D0, 0, 256,
             0, 64);
        addG("colModelCache", "_ZN10CCollision16ms_colModelCacheE",
             nullptr, 0x972EC0, 0, 0x68, 0, 0x68);
        if (kind == kCheckVeh || kind == kBuildCache ||
            kind == kConeCast) {
            addG("gpLastSitting",
                 "_ZZN10CCollision28CheckCameraCollisionVehiclesEiiP7CColBoxP10CColSphereS3_S3_P7CVectorE21gpLastSittingOnEntity",
                 nullptr, 0x976068, 0, 8, 0, 8);
            addG("gFramesSitting",
                 "_ZZN10CCollision28CheckCameraCollisionVehiclesEiiP7CColBoxP10CColSphereS3_S3_P7CVectorE23gFramesSittingOnTimeOut",
                 nullptr, 0x976070, 0, 4, 0, 4);
        }
    }
    if (kind == kLoadCol || kind == kEnsureCol) {
        addG("colPool", "_ZN9CColStore11ms_pColPoolE", nullptr,
             0x976090, 0, 8, 0, 8);
        addG("quadTree", "_ZN9CColStore12ms_pQuadTreeE", nullptr,
             0x9760A0, 0, 8, 0, 8);
        addG("entityArea", "_ZL14entityAreaCode",
             "_ZN12_GLOBAL__N_114entityAreaCodeE", 0x9760BC, 0, 4,
             0, 4);
        addG("collisionPosn", "_ZL14gCollisionPosn",
             "_ZN12_GLOBAL__N_114gCollisionPosnE", 0x9760AC, 0, 12,
             0, 12);
        addG("checkPosn", "_ZL19gCheckCollisionPosn",
             "_ZN12_GLOBAL__N_119gCheckCollisionPosnE", 0x9760B8, 0,
             1, 0, 1);
        addG("currArea", "_ZN5CGame8currAreaE", nullptr, 0xBC2418,
             0, 4, 0, 4);
        addG("disableStreaming",
             "_ZN10CStreaming19ms_disableStreamingE", nullptr,
             0x8F2180, 0, 1, 0, 1);
        addG("infoForModel", "_ZN10CStreaming16ms_aInfoForModelE",
             nullptr, 0x8F2184, 25000 * 0x14, 255 * 0x14, 0, 1024);
        addG("missionCleanUp", "_ZN11CTheScripts14MissionCleanUpE",
             nullptr, 0x9F5C70, 0, 600, 0, 600);
        addG("pedPool", "_ZN6CPools11ms_pPedPoolE", nullptr,
             0xBC3BB8, 0, 8, 0, 8);
        addG("vehPool", "_ZN6CPools15ms_pVehiclePoolE", nullptr,
             0xBC3BC0, 0, 8, 0, 8);
        addG("theCamera", "TheCamera", nullptr, 0xBBA8D0, 0, 256,
             0, 64);
        addG("frontEnd", "FrontEndMenuManager", nullptr, 0xC1DE40,
             0, 64, 0, 64);
        addK("SetIfCollisionIsRequired",
             "_Z24SetIfCollisionIsRequiredRK9CVector2DPv", 0x3A592C);
        addK("SetIfCollisionIsRequiredReducedBB",
             "_Z33SetIfCollisionIsRequiredReducedBBRK9CVector2DPv",
             0x3A59D4);
    }
    if (models) {
        addG("descs", "_ZN17CVehicleModelInfo15ms_vehicleDescsE",
             nullptr, 0x8614C0, 0, 192, 0, 0, true);
        addG("handling", "mod_HandlingManager", nullptr, 0xCA6844,
             0, 0x600, 0, 0x600);
        addG("pMatFx", "_ZL19pMatFxIdentityFrame",
             "_ZN12_GLOBAL__N_119pMatFxIdentityFrameE", 0xB8EB68, 0,
             8, 0, 8);
        addG("maxMat1", "_ZL10maxNumMat1",
             "_ZN12_GLOBAL__N_110maxNumMat1E", 0xB8EB50, 0, 4, 0, 4);
        addG("maxMat2", "_ZL10maxNumMat2",
             "_ZN12_GLOBAL__N_110maxNumMat2E", 0xB8EB54, 0, 4, 0, 4);
        addG("maxMat3", "_ZL10maxNumMat3",
             "_ZN12_GLOBAL__N_110maxNumMat3E", 0xB8EB58, 0, 4, 0, 4);
        addG("maxMat4", "_ZL10maxNumMat4",
             "_ZN12_GLOBAL__N_110maxNumMat4E", 0xB8EB5C, 0, 4, 0, 4);
        addG("maxDirt", "_ZL10maxNumDirt",
             "_ZN12_GLOBAL__N_110maxNumDirtE", 0xB8EB60, 0, 4, 0, 4);
        addG("compsUsed", "_ZN17CVehicleModelInfo12ms_compsUsedE",
             nullptr, 0xB8DAA8, 0, 2, 0, 2);
        addG("compsToUse", "_ZN17CVehicleModelInfo13ms_compsToUseE",
             nullptr, 0x85FBA0, 0, 2, 0, 2);
        addG("weatherOld", "_ZN8CWeather14OldWeatherTypeE", nullptr,
             0xD216F0, 0, 2, 0, 2);
        addG("weatherNew", "_ZN8CWeather14NewWeatherTypeE", nullptr,
             0xD216F2, 0, 2, 0, 2);
        addG("infoPool",
             "_ZN17CVehicleModelInfo17CVehicleStructure11m_pInfoPoolE",
             nullptr, 0xB8D810, 0, 8, 0, 8);
        addG("remapTex", "_ZN17CVehicleModelInfo16ms_pRemapTextureE",
             nullptr, 0xB8DAB0, 0, 8, 0, 8);
        addG("lightsTex",
             "_ZN17CVehicleModelInfo17ms_pLightsTextureE", nullptr,
             0xB8DA18, 0, 8, 0, 8);
        addG("lightsOnTex",
             "_ZN17CVehicleModelInfo19ms_pLightsOnTextureE", nullptr,
             0xB8DA20, 0, 8, 0, 8);
        addG("lightsOn", "_ZN17CVehicleModelInfo11ms_lightsOnE",
             nullptr, 0xB8DB40, 0, 4, 0, 4);
        addG("currentCol", "_ZN17CVehicleModelInfo13ms_currentColE",
             nullptr, 0xB8DAAA, 0, 4, 0, 4);
        addG("colourTable",
             "_ZN17CVehicleModelInfo21ms_vehicleColourTableE",
             nullptr, 0xB8D818, 0, 512, 0, 512);
        addG("lightSurf", "gLightSurfProps", nullptr, 0x85FBA4, 0,
             32, 0, 32);
        addK("SetAtomicRendererCB",
             "_ZN17CVehicleModelInfo19SetAtomicRendererCBEP8RpAtomicPv",
             0x45F41C);
        addK("SetAtomicRendererCB_RealHeli",
             "_ZN17CVehicleModelInfo28SetAtomicRendererCB_RealHeliEP8RpAtomicPv",
             0x45F50C);
        addK("SetAtomicRendererCB_BigVehicle",
             "_ZN17CVehicleModelInfo30SetAtomicRendererCB_BigVehicleEP8RpAtomicPv",
             0x45F63C);
        addK("SetAtomicRendererCB_Boat",
             "_ZN17CVehicleModelInfo24SetAtomicRendererCB_BoatEP8RpAtomicPv",
             0x45F710);
        addK("SetAtomicRendererCB_Train",
             "_ZN17CVehicleModelInfo25SetAtomicRendererCB_TrainEP8RpAtomicPv",
             0x45F884);
        addK("CollapseFramesCB",
             "_ZN17CVehicleModelInfo16CollapseFramesCBEP7RwFramePv",
             0x45F2E4);
        addK("GetOkAndDamagedAtomicCB",
             "_Z23GetOkAndDamagedAtomicCBP8RwObjectPv", 0x45F9A0);
        addK("SetAtomicFlagCB",
             "_ZN17CVehicleModelInfo15SetAtomicFlagCBEP8RwObjectPv",
             0x45F958);
        addK("SetEnvironmentMapAtomicCB",
             "_ZN17CVehicleModelInfo25SetEnvironmentMapAtomicCBEP8RpAtomicPv",
             0x45F164);
        addK("FindFrameFromNameWithoutIdCB",
             "_ZN15CClumpModelInfo28FindFrameFromNameWithoutIdCBEP7RwFramePv",
             0x45BD18,
             "_ZZN17CVehicleModelInfo19PreprocessHierarchyEvEN3$_08__invokeEP7RwFramePv");
        addK("FindFrameFromIdCB",
             "_ZN15CClumpModelInfo17FindFrameFromIdCBEP7RwFramePv",
             0x45BD90);
        addK("UseReducedMaterialListCB",
             "_ZL24UseReducedMaterialListCBP8RpAtomicPv", 0x460A84);
        addK("GetEditableMaterialListCBAtomic",
             "_ZN17CVehicleModelInfo25GetEditableMaterialListCBEP8RpAtomicPv",
             0x46049C);
        addK("GetEditableMaterialListCBMaterial",
             "_ZN17CVehicleModelInfo25GetEditableMaterialListCBEP10RpMaterialPv",
             0x460434);
        addK("AtomicDefaultRenderCallBack",
             "_Z27AtomicDefaultRenderCallBackP8RpAtomic", 0x2B9B08);
        addK("RenderWheelAtomicCB",
             "_ZN18CVisibilityPlugins19RenderWheelAtomicCBEP8RpAtomic",
             0x6F9EA0);
    }
    if (kind == kCopD0 || kind == kPedD0 || kind == kPlayerD0) {
        addG("pedPool", "_ZN6CPools11ms_pPedPoolE", nullptr,
             0xBC3BB8, 0, 8, 0, 8);
        addG("scriptsForBrains",
             "_ZN11CTheScripts16ScriptsForBrainsE", nullptr,
             0x9F613C, 0, 512, 0, 128);
        addG("numMiami", "_ZN11CPopulation16NumMiamiViceCopsE",
             nullptr, 0xC90AE0, 0, 4, 0, 4);
        addG("timeMs", "_ZN6CTimer22m_snTimeInMillisecondsE",
             nullptr, 0xBDC558, 0, 4, 0, 4);
        addG("animBlocks", "_ZN12CAnimManager14ms_aAnimBlocksE",
             nullptr, 0xBA7220, 0, 512, 0, 512);
        addG("assocGroups", "_ZN12CAnimManager12ms_animCacheE",
             nullptr, 0xBA88A8, 0, 256, 0, 256);
        addK("CCopPed", "_ZTV7CCopPed", 0x831C80, nullptr, true);
        addK("CPed", "_ZTV4CPed", 0x831F20, nullptr, true);
        addK("CPlayerPed", "_ZTV10CPlayerPed", 0x8330E8, nullptr,
             true);
        addK("CPhysical", "_ZTV9CPhysical", 0x82FFB8, nullptr,
             true);
        addK("CAEAudioEntity", "_ZTV12CAEAudioEntity", 0x82F580,
             nullptr, true);
        addK("CAEPedAudioEntity", "_ZTV17CAEPedAudioEntity",
             0x82F628, nullptr, true);
        addK("CAETwinLoopSoundEntity",
             "_ZTV22CAETwinLoopSoundEntity", 0x82F830, nullptr,
             true);
        addK("CAEPedWeaponAudioEntity",
             "_ZTV23CAEPedWeaponAudioEntity", 0x8322B8, nullptr,
             true);
    }
    if (kind == kHandD0) {
        addG("modelInfoPtrs", "_ZN10CModelInfo16ms_modelInfoPtrsE",
             nullptr, 0xB666E0, 394 * 8, 64, 0, 64);
        addG("animBlock",
             "_ZN30CTaskComplexPlayHandSignalAnim12ms_animBlockE",
             nullptr, 0x88CD54, 0, 4, 0, 4);
        addG("animBlocks", "_ZN12CAnimManager14ms_aAnimBlocksE",
             nullptr, 0xBA7220, 0, 512, 0, 512);
        addK("CTaskComplexPlayHandSignalAnim",
             "_ZTV30CTaskComplexPlayHandSignalAnim", 0x833780,
             nullptr, true);
        addK("CTaskComplex", "_ZTV12CTaskComplex", 0x833498,
             nullptr, true);
        addK("CTask", "_ZTV5CTask", 0x8333D8, nullptr, true);
    }

    for (auto& g : g_globals) {
        g.storage[0] = reinterpret_cast<void*>(
            g_origBase + g.origAddr + g.windowOff);
        const char* revBase = g.revName ? g.revName : g.origName;
        std::string revName = std::string("rev_") + revBase;
        void* revStorage = c.revNamedFn(revName.c_str());
        if (!revStorage) ok = false;
        g.storage[1] = revStorage
                           ? reinterpret_cast<unsigned char*>(
                                 revStorage) +
                                 g.windowOff
                           : nullptr;
        for (void** slot : findGotSlots(g_claimFn[0], g.origName))
            if (*slot != reinterpret_cast<void*>(
                             g_origBase + g.origAddr))
                ok = false;
        for (const std::string& n :
             {revName, std::string(revBase),
              std::string(g.origName)}) {
            for (void** slot : findGotSlots(g_claimFn[1], n.c_str()))
                if (revStorage && *slot != revStorage) ok = false;
        }
        for (int side = 0; side < 2; ++side)
            if (g.storage[side])
                g.saved[side].assign(
                    reinterpret_cast<unsigned char*>(g.storage[side]),
                    reinterpret_cast<unsigned char*>(g.storage[side]) +
                        g.size);
    }
    for (int side = 0; side < 2 && ok; ++side)
        for (size_t i = 0; i < g_globals.size(); ++i)
            for (size_t j = i + 1; j < g_globals.size(); ++j) {
                uintptr_t a = reinterpret_cast<uintptr_t>(
                    g_globals[i].storage[side]);
                uintptr_t b = reinterpret_cast<uintptr_t>(
                    g_globals[j].storage[side]);
                if (a && b && a < b + g_globals[j].size &&
                    b < a + g_globals[i].size)
                    ok = false;
            }
    c.check(ok, "batch2_small global orig/rev + slot GOT data");
    if (!ok) return false;

    for (auto& k : g_known) {
        k.ptr[0] = reinterpret_cast<void*>(g_origBase + k.origAddr);
        const char* revBase = k.revName ? k.revName : k.origName;
        k.ptr[1] = c.revFn(revBase);
        if (!k.ptr[1]) {
            // Callback/vtable yang tidak dirujuk klaim ini
            // boleh hilang di rev; identitasnya lalu tidak
            // pernah muncul di log. Yang dirujuk dan hilang
            // membuat log beda (asing) dan case gagal.
            k.ptr[1] = nullptr;
        }
        for (void** slot : findGotSlots(g_claimFn[0], k.origName))
            if (*slot != k.ptr[0]) ok = false;
        std::string revName = std::string("rev_") + revBase;
        for (const std::string& n :
             {revName, std::string(revBase)}) {
            for (void** slot : findGotSlots(g_claimFn[1], n.c_str()))
                if (k.ptr[1] && *slot != k.ptr[1]) ok = false;
        }
    }
    c.check(ok, "batch2_small callback/vtable + slot GOT");
    if (!ok) return false;

    // Callee direct-bl: identitas diverifikasi, badan
    // jalan sungguhan kedua sisi.
    std::vector<std::pair<const char*, uint32_t>> direct;
    auto addDirect = [&](const char* n, uint32_t a) {
        direct.push_back({n, a});
    };
    if (collision) {
        addDirect("_ZN10CCollision14TestLineBox_DWERK8CColLineRK4CBox", 0x39DA3C);
        addDirect("_ZN10CCollision18SphereCastVsSphereEP10CColSphereS1_S1_", 0x3A2E40);
        addDirect("_ZN10CCollision22SphereCastVersusVsPolyEP10CColSphereS1_P12CColTriangleP17CColTrianglePlaneP7CVector", 0x3A3724);
        addDirect("_ZN10CCollision23CalculateTrianglePlanesEP14CCollisionData", 0x39C41C);
        addDirect("_ZN10CCollision18SphereCastVsEntityEP10CColSphereS1_P7CEntity", 0x3A1660);
    }
    if (kind == kBuildCache || kind == kConeCast) {
        addDirect("_ZN10CCollision29CheckCameraCollisionBuildingsEiiP7CColBoxP10CColSphereS3_S3_", 0x3A14C0);
        addDirect("_ZN10CCollision28CheckCameraCollisionVehiclesEiiP7CColBoxP10CColSphereS3_S3_P7CVector", 0x3A1E64);
        addDirect("_ZN10CCollision27CheckCameraCollisionObjectsEiiP7CColBoxP10CColSphereS3_S3_", 0x3A20C8);
    }
    if (kind == kCheckPeds)
        addDirect("_ZN10CCollision24CheckCameraCollisionPedsEiiP7CVectorS1_Pf", 0x3A2230);
    if (kind == kConeCast) {
        addDirect("_ZN10CCollision27BuildCacheOfCameraCollisionEP10CColSphereS1_", 0x3A23D8);
        addDirect("_ZN10CCollision18SphereCastVsCachesEP10CColSphereP7CVectoriP14CColCacheEntryPiS5_", 0x3A29E0);
    }
    if (kind == kSetClump) {
        addDirect("_ZN17CVehicleModelInfo24SetAtomicRenderCallbacksEv", 0x45E2A8);
        addDirect("_ZN17CVehicleModelInfo19PreprocessHierarchyEv", 0x45E3B0);
        addDirect("_ZN17CVehicleModelInfo24ReduceMaterialsInVehicleEv", 0x45E994);
        addDirect("_ZN17CVehicleModelInfo24FindEditableMaterialListEv", 0x45EAEC);
    }
    if (kind == kPreprocess || kind == kSetClump)
        addDirect("_ZN17CVehicleModelInfo24SetVehicleComponentFlagsEP7RwFramej", 0x45F9E8);
    if (kind == kCreateInst) {
        addDirect("_ZN17CVehicleModelInfo15ChooseComponentEv", 0x45EEDC);
        addDirect("_ZN17CVehicleModelInfo21ChooseSecondComponentEv", 0x45EFFC);
    }
    if (kind == kCopD0)
        addDirect("_ZN7CCopPed20ClearCriminalsToKillEv", 0x59424C);
    if (kind == kPedD0) {
        addDirect("_ZN4CPedD1Ev", 0x59541C);
        addDirect("_ZN4CPed12ClearWeaponsEv", 0x595604);
        addDirect("_ZN4CPed17RemoveWeaponModelEi", 0x59B2B4);
        addDirect("_ZN4CPed18RemoveGogglesModelEv", 0x59B400);
    }
    if (kind == kPlayerD0)
        addDirect("_ZN10CPlayerPedD1Ev", 0x5C0EFC);
    if (kind == kHandD0)
        addDirect("_ZN30CTaskComplexPlayHandSignalAnimD1Ev", 0x5D889C);
    for (auto& d : direct) {
        void* o = c.origFn(d.first);
        void* r = c.revFn(d.first);
        if (!o || !r ||
            reinterpret_cast<uintptr_t>(o) != g_origBase + d.second)
            ok = false;
    }
    c.check(ok, "batch2_small callee direct-bl orig/rev");
    if (!ok) return false;

    std::vector<SinkDef> sinks;
    auto addSink = [&](int tag, const char* orig,
                       const char* rev, uint32_t addr, void* rec,
                       int sides = 3) {
        sinks.push_back({tag, orig, rev, addr, rec, sides});
    };
#define SINK(tag, name, addr, rec)                                     \
    addSink(tag, name, nullptr, addr,                                  \
            reinterpret_cast<void*>(&rec))
    auto collisionSinks = [&]() {
        SINK(kTagIsExtra,
             "_ZN7CCamera21IsExtraEntityToIgnoreEP7CEntity",
             0x4BF8B0, rec_isExtra);
        SINK(kTagAllocMat, "_ZN10CPlaceable14AllocateMatrixEv",
             0x4EBFD8, rec_allocMat);
        SINK(kTagUpdateMat,
             "_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix",
             0x4EBCA8, rec_updateMat);
        SINK(kTagGetColModel, "_ZN7CEntity11GetColModelEv",
             0x4CDCDC, rec_getColModel);
        addSink(kTagInvert, "_Z6InvertRK7CMatrixRS_", nullptr,
                0x538150, reinterpret_cast<void*>(&rec_invertOrig),
                1);
        addSink(kTagInvert, "_Z6InvertRK7CMatrix", nullptr,
                0x5380B8, reinterpret_cast<void*>(&rec_invertRev), 2);
        SINK(kTagMatVec, "_ZmlRK7CMatrixRK7CVector", 0x53906C,
             rec_matVec);
        SINK(kTagColLineCtor, "_ZN8CColLineC1ERK7CVectorS2_",
             0x39C278, rec_colLineCtor);
        SINK(kTagColSphereSet, "_ZN10CColSphere3SetEfRK7CVectorhhh",
             0x3A4D0C, rec_colSphereSet);
        addSink(kTagColBoxSet, "_ZN7CColBox3SetERK7CVectorS2_hhh",
                nullptr, 0x39C214,
                reinterpret_cast<void*>(&rec_colBoxSet), 1);
        SINK(kTagMatrixDtor, "_ZN7CMatrixD1Ev", 0x537438,
             rec_matrixDtor);
        SINK(kTagGetLink, "_ZN14CCollisionData10GetLinkPtrEv",
             0x3A4584, rec_getLink);
        SINK(kTagSetLink,
             "_ZN14CCollisionData10SetLinkPtrEP5CLinkIPS_E",
             0x3A4564, rec_setLink);
        SINK(kTagBoundCentre, "_ZNK7CEntity14GetBoundCentreEv",
             0x4CB9F8, rec_boundCentre);
    };
    if (collision) collisionSinks();
    if (kind == kCheckBuild || kind == kBuildCache ||
        kind == kConeCast) {
        SINK(kTagFindVeh, "_Z17FindPlayerVehicleib", 0x4EFDEC,
             rec_findVeh);
        SINK(kTagDoesNotCollide,
             "_ZN7CEntity24DoesNotCollideWithFlyersEv", 0x4CBD30,
             rec_doesNotCollide);
    }
    if (kind == kCheckObj || kind == kBuildCache ||
        kind == kConeCast)
        SINK(kTagCameraIgnore,
             "_ZN6CWorld24CameraToIgnoreThisObjectEP7CEntity",
             0x50A688, rec_cameraIgnore);
    if (kind == kCheckPedsCam || kind == kCheckPeds) {
        SINK(kTagNormalise, "_ZN7CVector9NormaliseEv", 0x5390C8,
             rec_normalise);
        SINK(kTagIsPlayer, "_ZNK4CPed8IsPlayerEv", 0x595400,
             rec_isPlayer);
        SINK(kTagNearest,
             "_Z45GetNearestDistanceOfPedSphereToCameraNearClipP4CPed",
             0x4C0218, rec_nearest);
        SINK(kTagRegisterRef, "_ZN7CEntity17RegisterReferenceEPPS_",
             0x4F3B58, rec_registerRef);
        SINK(kTagGetTaskHold,
             "_ZNK16CPedIntelligence11GetTaskHoldEb", 0x5BCC40,
             rec_getTaskHold);
        SINK(kTagCleanUp, "_ZN7CEntity19CleanUpOldReferenceEPPS_",
             0x4F3E0C, rec_cleanUp);
    }
    if (kind == kBuildCache || kind == kConeCast) {
        SINK(kTagClearScan, "_ZN6CWorld14ClearScanCodesEv",
             0x50CE20, rec_clearScan);
        SINK(kTagFindPed, "_Z13FindPlayerPedi", 0x4EFAE0,
             rec_findPed);
        SINK(kTagFindTask,
             "_ZNK12CTaskManager20FindActiveTaskByTypeEi", 0x64E348,
             rec_findTask);
        SINK(kTagAvoidVeh,
             "_ZN20CTaskComplexEnterCar21GetCameraAvoidVehicleEv",
             0x5FDDB4, rec_avoidVeh);
        SINK(kTagFindSpeed, "_Z15FindPlayerSpeedi", 0x4F0378,
             rec_findSpeed);
    }
    if (kind == kLoadCol || kind == kEnsureCol) {
        SINK(kTagFindPed, "_Z13FindPlayerPedi", 0x4EFAE0,
             rec_findPed);
        SINK(kTagFindVeh, "_Z17FindPlayerVehicleib", 0x4EFDEC,
             rec_findVeh);
        SINK(kTagForAllMatch,
             "_ZN13CQuadTreeNode14ForAllMatchingERK9CVector2DPFvS2_PvE",
             0x4F32F0, rec_forAllMatch);
        SINK(kTagRequestModel, "_ZN10CStreaming12RequestModelEii",
             0x3949E0, rec_requestModel);
        SINK(kTagRemoveModel, "_ZN10CStreaming11RemoveModelEi",
             0x391FF0, rec_removeModel);
    }
    if (kind == kEnsureCol) {
        SINK(kTagLoadAllReq,
             "_ZN10CStreaming22LoadAllRequestedModelsEb", 0x396B28,
             rec_loadAllReq);
        SINK(kTagFade, "_ZN7CCamera19GetScreenFadeStatusEv",
             0x4B9D58, rec_fade);
        SINK(kTagMessage, "_ZN12CMenuManager13MessageScreenEPcbb",
             0x5163D8, rec_message);
        SINK(kTagSuspend, "_ZN6CTimer7SuspendEv", 0x5047A4,
             rec_suspend);
        SINK(kTagResume, "_ZN6CTimer6ResumeEv", 0x5047F4,
             rec_resume);
    }
    auto identityFrameSinks = [&]() {
        SINK(kTagCarFx,
             "_ZN14CCarFXRenderer23CustomCarPipeClumpSetupEP7RpClump",
             0x38B1E0, rec_carFx);
        SINK(kTagFrameCreate, "_Z13RwFrameCreatev", 0x26F9E0,
             rec_frameCreate);
        SINK(kTagMatrixRotate,
             "_Z14RwMatrixRotateP11RwMatrixTagPK5RwV3df15RwOpCombineType",
             0x27E710, rec_matrixRotate);
        SINK(kTagFrameUpdate, "_Z20RwFrameUpdateObjectsP7RwFrame",
             0x26F7B4, rec_frameUpdate);
        SINK(kTagFrameLtm, "_Z13RwFrameGetLTMP7RwFrame", 0x26FE10,
             rec_frameLtm);
    };
    if (kind == kSetClump || kind == kSetRender)
        identityFrameSinks();
    if (kind == kSetClump) {
        SINK(kTagBaseSetClump, "_ZN15CClumpModelInfo8SetClumpEP7RpClump",
             0x45B7F8, rec_baseSetClump);
        SINK(kTagSetFrameIds,
             "_ZN15CClumpModelInfo11SetFrameIdsEP24RwObjectNameIdAssocation",
             0x45BEC8, rec_setFrameIds);
        SINK(kTagGenPlate,
             "_ZN18CCustomCarPlateMgr17GeneratePlateTextEPci",
             0x6C8720, rec_genPlate);
        SINK(kTagSetupClump,
             "_ZN18CCustomCarPlateMgr10SetupClumpEP7RpClumpPch",
             0x6C892C, rec_setupClump);
        addSink(kTagStructCtor,
                "_ZN17CVehicleModelInfo17CVehicleStructureC1Ev",
                nullptr, 0x45DD34,
                reinterpret_cast<void*>(&rec_structCtor), 2);
        addSink(kTagNew,
                "_ZN17CVehicleModelInfo17CVehicleStructureNwEm",
                nullptr, 0, reinterpret_cast<void*>(&rec_newSink),
                2);
    }
    auto preprocessSinks = [&]() {
        SINK(kTagForAllChildren,
             "_Z21RwFrameForAllChildrenP7RwFramePFS0_S0_PvES1_",
             0x26FFCC, rec_forAllChildren);
        SINK(kTagForAllObjects,
             "_Z20RwFrameForAllObjectsP7RwFramePFP8RwObjectS2_PvES3_",
             0x2703BC, rec_forAllObjects);
        SINK(kTagFirstObject, "_Z14GetFirstObjectP7RwFrame",
             0x6F5108, rec_firstObject);
        SINK(kTagSecondObject, "_Z15GetSecondObjectP7RwFrame",
             0x6F5150, rec_secondObject);
        SINK(kTagRemoveAtomic,
             "_Z19RpClumpRemoveAtomicP7RpClumpP8RpAtomic", 0x2BAC94,
             rec_removeAtomic);
        SINK(kTagTransformPoints,
             "_Z20RwV3dTransformPointsP5RwV3dPKS_iPK11RwMatrixTag",
             0x28235C, rec_transformPoints);
        SINK(kTagFrameDestroy, "_Z14RwFrameDestroyP7RwFrame",
             0x26FD08, rec_frameDestroy);
        SINK(kTagHierarchyId,
             "_ZN18CVisibilityPlugins19GetFrameHierarchyIdEP7RwFrame",
             0x6FB770, rec_hierarchyId);
        SINK(kTagQuatSet, "_ZN11CQuaternion3SetERK11RwMatrixTag",
             0x538680, rec_quatSet);
        SINK(kTagRemoveChild, "_Z18RwFrameRemoveChildP7RwFrame",
             0x26FC48, rec_removeChild);
        SINK(kTagFirstChild, "_Z13GetFirstChildP7RwFrame",
             0x6F518C, rec_firstChild);
        SINK(kTagFrameUpdate, "_Z20RwFrameUpdateObjectsP7RwFrame",
             0x26F7B4, rec_frameUpdate);
        SINK(kTagAtomicClone, "_Z13RpAtomicCloneP8RpAtomic",
             0x2BA76C, rec_atomicClone);
        SINK(kTagAtomicSetFrame,
             "_Z16RpAtomicSetFrameP8RpAtomicP7RwFrame", 0x2BA5C8,
             rec_atomicSetFrame);
        SINK(kTagClumpAddAtomic,
             "_Z16RpClumpAddAtomicP7RpClumpP8RpAtomic", 0x2BA680,
             rec_clumpAddAtomic);
        SINK(kTagSetAtomicRenderCb,
             "_ZN18CVisibilityPlugins23SetAtomicRenderCallbackEP8RpAtomicPFS1_S1_E",
             0x6FB5A4, rec_setAtomicRenderCb);
        SINK(kTagFrameCreate, "_Z13RwFrameCreatev", 0x26F9E0,
             rec_frameCreate);
        SINK(kTagFrameAddChild, "_Z15RwFrameAddChildP7RwFrameS0_",
             0x26FE48, rec_frameAddChild);
        SINK(kTagGetFrameFromId,
             "_ZN15CClumpModelInfo14GetFrameFromIdEP7RpClumpi",
             0x45BE40, rec_getFrameFromId);
        SINK(kTagStrcmp, "strcmp", 0, rec_strcmp);
    };
    if (kind == kPreprocess || kind == kSetClump)
        preprocessSinks();
    auto reduceSinks = [&]() {
        SINK(kTagLockScratch, "_ZN10CMemoryMgr14LockScratchPadEv",
             0x6F7C48, rec_lockScratch);
        SINK(kTagInitScratch, "_ZN10CMemoryMgr14InitScratchPadEv",
             0x6F7A74, rec_initScratch);
        SINK(kTagMalloc, "_ZN10CMemoryMgr6MallocEm", 0x6F7A68,
             rec_mallocSink);
        SINK(kTagReleaseScratch,
             "_ZN10CMemoryMgr17ReleaseScratchPadEv", 0x6F7C4C,
             rec_releaseScratch);
        SINK(kTagCycles, "_ZN6CTimer22GetCurrentTimeInCyclesEv",
             0x504888, rec_cycles);
        SINK(kTagCyclesPerMs,
             "_ZN6CTimer23GetCyclesPerMillisecondEv", 0x504858,
             rec_cyclesPerMs);
        SINK(kTagClumpForAll,
             "_Z20RpClumpForAllAtomicsP7RpClumpPFP8RpAtomicS2_PvES3_",
             0x2BA020, rec_clumpForAll);
        SINK(kTagAtomicId, "_ZN18CVisibilityPlugins11GetAtomicIdEP8RpAtomic",
             0x6F9D68, rec_atomicId);
        SINK(kTagAppendMat,
             "_Z29_rpMaterialListAppendMaterialP14RpMaterialListP10RpMaterial",
             0x2BEF40, rec_appendMat);
        SINK(kTagDeinitMat,
             "_Z27_rpMaterialListDeinitializeP14RpMaterialList",
             0x2BECC0, rec_deinitMat);
        SINK(kTagClearClumpFlag,
             "_ZN18CVisibilityPlugins27ClearClumpForAllAtomicsFlagEP7RpClumpi",
             0x6F9D38, rec_clearClumpFlag);
    };
    if (kind == kReduceMat || kind == kSetClump) reduceSinks();
    if (kind == kFindEditable || kind == kSetClump) {
        SINK(kTagClumpForAll,
             "_Z20RpClumpForAllAtomicsP7RpClumpPFP8RpAtomicS2_PvES3_",
             0x2BA020, rec_clumpForAll);
        SINK(kTagGeomForAll,
             "_Z25RpGeometryForAllMaterialsP10RpGeometryPFP10RpMaterialS2_PvES3_",
             0x2BCE78, rec_geomForAll);
    }
    if (kind == kCreateInst) {
        SINK(kTagBaseCreateInst,
             "_ZN15CClumpModelInfo14CreateInstanceEv", 0x45BAF0,
             rec_baseCreateInst);
        SINK(kTagGetFrameFromId,
             "_ZN15CClumpModelInfo14GetFrameFromIdEP7RpClumpi",
             0x45BE40, rec_getFrameFromId);
        SINK(kTagAtomicClone, "_Z13RpAtomicCloneP8RpAtomic",
             0x2BA76C, rec_atomicClone);
        SINK(kTagFrameCreate, "_Z13RwFrameCreatev", 0x26F9E0,
             rec_frameCreate);
        SINK(kTagFrameTransform,
             "_Z16RwFrameTransformP7RwFramePK11RwMatrixTag15RwOpCombineType",
             0x270178, rec_frameTransform);
        SINK(kTagAtomicSetFrame,
             "_Z16RpAtomicSetFrameP8RpAtomicP7RwFrame", 0x2BA5C8,
             rec_atomicSetFrame);
        SINK(kTagClumpAddAtomic,
             "_Z16RpClumpAddAtomicP7RpClumpP8RpAtomic", 0x2BA680,
             rec_clumpAddAtomic);
        SINK(kTagFrameAddChild, "_Z15RwFrameAddChildP7RwFrameS0_",
             0x26FE48, rec_frameAddChild);
        SINK(kTagClumpForAll,
             "_Z20RpClumpForAllAtomicsP7RpClumpPFP8RpAtomicS2_PvES3_",
             0x2BA020, rec_clumpForAll);
        SINK(kTagRand, "rand", 0, rec_randSink);
    }
    if (kind == kSetEditCb)
        SINK(kTagStrncmp, "strncmp", 0, rec_strncmp);
    if (kind == kCopD0) {
        SINK(kTagFindPed, "_Z13FindPlayerPedi", 0x4EFAE0,
             rec_findPed);
        SINK(kTagFindWanted, "_Z16FindPlayerWantedi", 0x4F0454,
             rec_findWanted);
        SINK(kTagRemovePursuit,
             "_ZN7CWanted16RemovePursuitCopEP7CCopPed", 0x506A80,
             rec_removePursuit);
        SINK(kTagCleanUp, "_ZN7CEntity19CleanUpOldReferenceEPPS_",
             0x4F3E0C, rec_cleanUp);
        SINK(kTagPedDtor, "_ZN4CPedD2Ev", 0x59541C, rec_pedDtor);
        SINK(kTagPedDelete, "_ZN4CPeddlEPv", 0x59571C,
             rec_pedDelete);
    }
    if (kind == kPedD0) {
        SINK(kTagSetMission,
             "_ZN10CStreaming28SetMissionDoesntRequireModelEi",
             0x391ED0, rec_setMission);
        SINK(kTagRemoveBrain,
             "_ZN11CTheScripts36RemoveFromWaitingForScriptBrainArrayEP7CEntitys",
             0x3F98B8, rec_removeBrain);
        SINK(kTagWorldRemove, "_ZN6CWorld6RemoveEP7CEntity",
             0x5073A0, rec_worldRemove);
        SINK(kTagClearBlip, "_ZN6CRadar18ClearBlipForEntityE9eBlipTypei",
             0x527C00, rec_clearBlip);
        SINK(kTagRemoveConv,
             "_ZN14CConversations24RemoveConversationForPedEP4CPed",
             0x3C6774, rec_removeConv);
        SINK(kTagCleanUp, "_ZN7CEntity19CleanUpOldReferenceEPPS_",
             0x4F3E0C, rec_cleanUp);
        SINK(kTagExtinguish, "_ZN5CFire10ExtinguishEv", 0x4D31FC,
             rec_extinguish);
        SINK(kTagReleaseCover,
             "_ZN11CCoverPoint23ReleaseCoverPointForPedEP4CPed",
             0x5D6B48, rec_releaseCover);
        SINK(kTagUpdatePedCount,
             "_ZN11CPopulation14UpdatePedCountEP4CPedh", 0x5D0600,
             rec_updatePedCount);
        SINK(kTagSpeechTerm,
             "_ZN23CAEPedSpeechAudioEntity9TerminateEv", 0x4788BC,
             rec_speechTerm);
        SINK(kTagWeaponAudioTerm,
             "_ZN23CAEPedWeaponAudioEntity9TerminateEv", 0x479958,
             rec_weaponAudioTerm);
        SINK(kTagPedAudioTerm,
             "_ZN17CAEPedAudioEntity9TerminateEv", 0x474EF4,
             rec_pedAudioTerm);
        SINK(kTagPedIntelDtor, "_ZN16CPedIntelligenceD1Ev",
             0x5BC714, rec_pedIntelDtor);
        SINK(kTagPedIntelDelete, "_ZN16CPedIntelligencedlEPv",
             0x5BF240, rec_pedIntelDelete);
        SINK(kTagSoundDtor, "_ZN8CAESoundD1Ev", 0x483524,
             rec_soundDtor);
        SINK(kTagTwinDtor, "_ZN22CAETwinLoopSoundEntityD1Ev",
             0x487184, rec_twinDtor);
        SINK(kTagPhysicalDtor, "_ZN9CPhysicalD2Ev", 0x4E051C,
             rec_physicalDtor);
        SINK(kTagWeaponShutdown, "_ZN7CWeapon8ShutdownEv",
             0x700BF0, rec_weaponShutdown);
        SINK(kTagWeaponInfo,
             "_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea",
             0x709BA8, rec_weaponInfo);
        SINK(kTagClumpModelInfo,
             "_ZN18CVisibilityPlugins17GetClumpModelInfoEP7RpClump",
             0x6FB58C, rec_clumpModelInfo);
        SINK(kTagRemoveRef, "_ZN14CBaseModelInfo9RemoveRefEv",
             0x45B53C, rec_removeRef);
        SINK(kTagFirstAtomic, "_Z14GetFirstAtomicP7RpClump",
             0x6F5070, rec_firstAtomic);
        SINK(kTagSkin, "RpSkinGeometryGetSkin", 0x25DEA0, rec_skin);
        SINK(kTagClumpForAll,
             "_Z20RpClumpForAllAtomicsP7RpClumpPFP8RpAtomicS2_PvES3_",
             0x2BA020, rec_clumpForAll);
        SINK(kTagClumpDestroy, "_Z14RpClumpDestroyP7RpClump",
             0x2BAAB0, rec_clumpDestroy);
    }
    if (kind == kPlayerD0) {
        SINK(kTagRemoveAnimRef,
             "_ZN12CAnimManager18RemoveAnimBlockRefEi", 0x4688D4,
             rec_removeAnimRef);
        SINK(kTagRemoveGroup, "_ZN10CPedGroups11RemoveGroupEi",
             0x5B2454, rec_removeGroup);
        SINK(kTagPedDtor, "_ZN4CPedD2Ev", 0x59541C, rec_pedDtor);
        SINK(kTagPedDelete, "_ZN4CPeddlEPv", 0x59571C,
             rec_pedDelete);
    }
    if (kind == kHandD0) {
        SINK(kTagRemoveModel, "_ZN10CStreaming11RemoveModelEi",
             0x391FF0, rec_removeModel);
        SINK(kTagRemoveRef, "_ZN14CBaseModelInfo9RemoveRefEv",
             0x45B53C, rec_removeRef);
        SINK(kTagRemoveAnimRef,
             "_ZN12CAnimManager18RemoveAnimBlockRefEi", 0x4688D4,
             rec_removeAnimRef);
        SINK(kTagTaskComplexDtor, "_ZN12CTaskComplexD2Ev",
             0x5D7518, rec_taskComplexDtor);
        SINK(kTagTaskDelete, "_ZN5CTaskdlEPv", 0x5D7498,
             rec_taskDelete);
    }
#undef SINK
    for (const SinkDef& sd : sinks) {
        int found[2] = {0, 0};
        if (sd.sides & 1) {
            for (void** slot : findGotSlots(g_claimFn[0], sd.origName)) {
                ++found[0];
                if (sd.origAddr &&
                    *slot != reinterpret_cast<void*>(g_origBase +
                                                    sd.origAddr))
                    ok = false;
                bool dup = false;
                for (auto& p : s.patches)
                    if (p.slot == slot) dup = true;
                if (dup) continue;
                s.patches.emplace_back();
                if (!s.patches.back().apply(slot, sd.rec)) ok = false;
            }
        }
        if (sd.sides & 2) {
            const char* revBase = sd.revName ? sd.revName : sd.origName;
            for (const std::string& n :
                 {std::string(revBase),
                  std::string("rev_") + revBase}) {
                for (void** slot :
                     findGotSlots(g_claimFn[1], n.c_str())) {
                    ++found[1];
                    bool dup = false;
                    for (auto& p : s.patches)
                        if (p.slot == slot) dup = true;
                    if (dup) continue;
                    s.patches.emplace_back();
                    if (!s.patches.back().apply(slot, sd.rec))
                        ok = false;
                }
            }
        }
        bool sidesOk = (!(sd.sides & 1) || found[0] >= 1) &&
                       (!(sd.sides & 2) || found[1] >= 1);
        if (!sidesOk) ok = false;
        c.check(sidesOk, (std::string("batch2_small slot GOT sink ") +
                          sd.origName)
                             .c_str());
    }
    c.check(ok, "batch2_small GOT patch");
    return ok;
}

void restoreGlobals() {
    for (auto& g : g_globals)
        for (int side = 0; side < 2; ++side)
            if (!g.saved[side].empty() && g.storage[side])
                std::memcpy(g.storage[side], g.saved[side].data(),
                            g.size);
}

template <typename Fn>
void script(dt::Ctx& c, const std::vector<std::string>& want,
            const std::vector<std::string>& absent,
            const char* what, Fn&& fn) {
    std::vector<std::string> logs[2];
    for (int side = 0; side < 2; ++side) {
        g_side = side;
        g_out.clear();
        g_pre = Preset{};
        g_args = Args{};
        g_sinkTotal = 0;
        std::memset(g_tagCount, 0, sizeof g_tagCount);
        g_inClaim = false;
        g_inRecorder = false;
        g_depth = 0;
        seedAll(side);
        fn(side);
        logs[side] = g_out;
    }
    std::string tag = std::string(g_claim->mangled) + " " + what;
    if (logs[0] != logs[1]) {
        size_t i = 0;
        while (i < logs[0].size() && i < logs[1].size() &&
               logs[0][i] == logs[1][i])
            ++i;
        std::string msg =
            tag + " log beda @" + num((long long)i) + " orig=" +
            (i < logs[0].size() ? logs[0][i] : "<habis>") +
            " rev=" + (i < logs[1].size() ? logs[1][i] : "<habis>");
        c.check(false, msg.c_str());
        return;
    }
    std::string joined;
    for (const std::string& line : logs[0]) joined += line + "\n";
    for (const std::string& w : want) {
        if (joined.find(w) == std::string::npos) {
            c.check(false, (tag + " model hilang: " + w).c_str());
            return;
        }
    }
    for (const std::string& w : absent) {
        if (joined.find(w) != std::string::npos) {
            c.check(false,
                    (tag + " model absen dilanggar: " + w).c_str());
            return;
        }
    }
    c.check(true, tag.c_str());
}

void runScripts(dt::Ctx& c) {
    auto invoke = [&](int side) {
        (void)side;
        invokeClaim();
        dumpState();
    };
    script(c, {"state sinks="}, {"asing"}, "dasar dua kali",
           [&](int side) {
               invoke(side);
               invoke(side);
           });
    for (int mode : {1, 2, 3}) {
        script(c, {"mutasi(mode=" + num(mode) + ")"}, {"asing"},
               mode == 1 ? "mutasi fabrikasi"
                         : mode == 2 ? "reentransi"
                                     : "mutasi preset",
               [&](int side) {
                   g_pre.mutateMode = mode;
                   invoke(side);
                   invoke(side);
               });
    }
    switch (g_claim->kind) {
    case kSphereEnt:
        script(c, {"invertSink", "matrixVecSink", "getColModelSink"},
               {"asing"}, "hit sphere box tri",
               [&](int side) { invoke(side); });
        script(c, {"ret[", "]=0"}, {"asing"}, "flags mati",
               [&](int side) {
                   aux(0)[0x28] = 0;
                   invoke(side);
               });
        script(c, {"isExtraEntitySink"}, {"asing"}, "extra ignore",
               [&](int side) {
                   g_pre.boolSeq[0] = 1;
                   invoke(side);
               });
        script(c, {"state sinks="}, {"asing"}, "cache cap",
               [&](int side) {
                   fieldAt<int32_t>(globp("numCache"), 0) = 0x63;
                   invoke(side);
               });
        script(c, {"state sinks="}, {"asing"}, "double sided",
               [&](int side) {
                   globp("gbDouble")[0] = 1;
                   invoke(side);
               });
        break;
    case kSphereCaches:
        script(c, {"invertSink", "getColModelSink"}, {"asing"},
               "cache sphere box tri",
               [&](int side) { invoke(side); });
        script(c, {"ret[", "]=0"}, {"asing"}, "cache kosong",
               [&](int side) {
                   fieldAt<int32_t>(objp() + 0x390, 0) = 0;
                   invoke(side);
               });
        break;
    case kCheckBuild:
        script(c, {"findPlayerVehicleSink", "getBoundCentreSink"},
               {"asing"}, "sektor bangunan",
               [&](int side) { invoke(side); });
        script(c, {"doesNotCollideSink"}, {"asing"}, "flyer",
               [&](int side) {
                   aux(3)[0x67] = 1;
                   g_pre.boolSeq[0] = 1;
                   invoke(side);
               });
        script(c, {"state sinks="}, {"asing"}, "sektor kosong",
               [&](int side) {
                   g_args.x = 61; g_args.y = 61;
                   invoke(side);
               });
        break;
    case kCheckVeh:
        script(c, {"getBoundCentreSink"}, {"asing"},
               "sektor kendaraan",
               [&](int side) { invoke(side); });
        script(c, {"state sinks="}, {"asing"}, "relvel besar",
               [&](int side) {
                   setVec(aux(3), 0x68, 100, 0, 0);
                   invoke(side);
               });
        break;
    case kCheckObj:
        script(c, {"cameraIgnoreSink", "getBoundCentreSink"},
               {"asing"}, "sektor objek",
               [&](int side) { invoke(side); });
        script(c, {"cameraIgnoreSink"}, {"asing"}, "objek diabaikan",
               [&](int side) {
                   g_pre.boolSeq[0] = 1;
                   invoke(side);
               });
        break;
    case kCheckPedsCam:
        script(c, {"normaliseSink", "isPlayerSink",
                   "getBoundCentreSink"},
               {"asing"}, "sektor ped",
               [&](int side) { invoke(side); });
        script(c, {"nearestDistanceSink", "registerReferenceSink"},
               {"asing"}, "ped dekat",
               [&](int side) {
                   g_pre.floatSeq[0] = 0.1f;
                   invoke(side);
               });
        break;
    case kBuildCache:
        script(c, {"clearScanCodesSink", "findPlayerPedSink",
                   "findActiveTaskSink"},
               {"asing"}, "bangun cache",
               [&](int side) { invoke(side); });
        script(c, {"state sinks="}, {"asing"}, "semua flag mati",
               [&](int side) {
                   globp("bCamBuild")[0] = 0;
                   globp("bCamVeh")[0] = 0;
                   globp("bCamObj")[0] = 0;
                   invoke(side);
               });
        script(c, {"getCameraAvoidSink"}, {"asing"},
               "task enter car",
               [&](int side) {
                   g_pre.taskAux = 3;
                   g_pre.avoidAux = 0;
                   invoke(side);
               });
        break;
    case kCheckPeds:
        script(c, {"normaliseSink"}, {"asing"}, "cek ped sektor",
               [&](int side) { invoke(side); });
        script(c, {"ret[", "]=0"}, {"asing"}, "flag ped mati",
               [&](int side) {
                   globp("bCamPeds")[0] = 0;
                   invoke(side);
               });
        break;
    case kConeCast:
        script(c, {"clearScanCodesSink"}, {"asing"},
               "cone cast cache",
               [&](int side) { invoke(side); });
        script(c, {"state sinks="}, {"asing"}, "ratio kecil",
               [&](int side) {
                   g_args.f1 = 0.1f;
                   invoke(side);
               });
        break;
    case kLoadCol:
        script(c, {"forAllMatchingSink", "requestModelSink"},
               {"asing"}, "load collision",
               [&](int side) { invoke(side); });
        script(c, {"state sinks=0"}, {"asing"}, "streaming mati",
               [&](int side) {
                   globp("disableStreaming")[0] = 1;
                   invoke(side);
               });
        script(c, {"forAllMatchingSink"}, {"asing"},
               "check posn dan arg2",
               [&](int side) {
                   globp("checkPosn")[0] = 1;
                   g_args.flag = 1;
                   invoke(side);
               });
        script(c, {"state sinks="}, {"asing"}, "ped null",
               [&](int side) {
                   g_pre.findPedAux = -1;
                   g_pre.findVehAux = -1;
                   invoke(side);
               });
        break;
    case kEnsureCol:
        script(c, {"forAllMatchingSink"}, {"asing"},
               "ensure in memory",
               [&](int side) { invoke(side); });
        script(c, {"messageScreenSink", "timerSuspendSink",
                   "loadAllRequestedSink", "timerResumeSink"},
               {"asing"}, "fade nol load all",
               [&](int side) {
                   g_pre.boolSeq[0] = 0;
                   invoke(side);
               });
        script(c, {"state sinks=0"}, {"asing"}, "streaming mati",
               [&](int side) {
                   globp("disableStreaming")[0] = 1;
                   invoke(side);
               });
        break;
    case kSetClump:
        script(c, {"baseSetClumpSink", "setFrameIdsSink",
                   "carFxSetupSink"},
               {"asing"}, "set clump penuh",
               [&](int side) { invoke(side); });
        script(c, {"state sinks="}, {"asing"}, "type heli",
               [&](int side) {
                   fieldAt<int32_t>(objp(), 0x6C) = 3;
                   invoke(side);
               });
        break;
    case kSetRender:
        script(c, {"carFxSetupSink", "rwFrameCreateSink",
                   "rwMatrixRotateSink"},
               {"rpClumpForAllAtomicsSink", "asing"},
               "identity frame dibuat",
               [&](int side) { invoke(side); });
        script(c, {"carFxSetupSink"}, {"rwFrameCreateSink", "asing"},
               "identity frame ada",
               [&](int side) {
                   fieldAt<void*>(globp("pMatFx"), 0) = aux(4);
                   invoke(side);
               });
        break;
    case kPreprocess:
        script(c, {"rwFrameForAllChildrenSink"}, {"asing"},
               "type not used",
               [&](int side) { invoke(side); });
        script(c, {"state sinks="}, {"asing"}, "type car",
               [&](int side) {
                   fieldAt<int32_t>(objp(), 0x6C) = 0;
                   invoke(side);
               });
        script(c, {"state sinks="}, {"asing"}, "type train",
               [&](int side) {
                   fieldAt<int32_t>(objp(), 0x6C) = 6;
                   invoke(side);
               });
        break;
    case kReduceMat:
        script(c, {"lockScratchPadSink", "rpClumpForAllAtomicsSink",
                   "getAtomicIdSink"},
               {"asing"}, "reduce xtra",
               [&](int side) { invoke(side); });
        script(c, {"state sinks="}, {"asing"}, "xtra nol",
               [&](int side) {
                   aux(1)[0x358] = 0;
                   invoke(side);
               });
        script(c, {"appendMaterialSink"}, {"asing"},
               "atomic id tanpa flag",
               [&](int side) {
                   g_pre.intSeq[0] = 0;
                   g_pre.intSeq[1] = 0;
                   invoke(side);
               });
        break;
    case kFindEditable:
        script(c, {"rpClumpForAllAtomicsSink",
                   "rpGeometryForAllMaterialsSink"},
               {"asing"}, "find editable xtra",
               [&](int side) { invoke(side); });
        script(c, {"state sinks="}, {"asing"}, "max positif",
               [&](int side) {
                   for (const char* m : {"maxMat1", "maxMat2",
                                         "maxMat3", "maxMat4",
                                         "maxDirt"})
                       fieldAt<int32_t>(globp(m), 0) = 99;
                   invoke(side);
               });
        break;
    case kCreateInst:
        script(c, {"baseCreateInstanceSink", "getFrameFromIdSink",
                   "rpClumpForAllAtomicsSink"},
               {"asing"}, "create instance comp",
               [&](int side) { invoke(side); });
        script(c, {"randSink"}, {"asing"}, "comp dari rules",
               [&](int side) {
                   globp("compsToUse")[0] = (unsigned char)-2;
                   globp("compsToUse")[1] = (unsigned char)-2;
                   g_pre.intSeq[0] = 1;
                   g_pre.intSeq[1] = 2;
                   invoke(side);
               });
        script(c, {"state sinks="}, {"asing"}, "xtra nol",
               [&](int side) {
                   aux(1)[0x358] = 0;
                   invoke(side);
               });
        break;
    case kSetEditCb:
        script(c, {"strncmpSink"}, {"asing"}, "remap prefix",
               [&](int side) { invoke(side); });
        script(c, {"state sinks="}, {"asing"}, "warna lights",
               [&](int side) {
                   fieldAt<void*>(aux(0), 0) = aux(2);
                   fieldAt<uint32_t>(aux(0), 8) = 0xFF00AFFF;
                   invoke(side);
                   fieldAt<uint32_t>(aux(0), 8) = 0xFFC8FF00;
                   invoke(side);
                   globp("lightsOn")[0] = 0;
                   fieldAt<uint32_t>(aux(0), 8) = 0xFF00FFB9;
                   invoke(side);
               });
        script(c, {"state sinks="}, {"asing"}, "warna indeks",
               [&](int side) {
                   std::memcpy(aux(1) + 0x40, "body", 5);
                   fieldAt<uint32_t>(aux(0), 8) = 0xFFAF00FF;
                   invoke(side);
                   fieldAt<uint32_t>(aux(0), 8) = 0xFF123456;
                   invoke(side);
               });
        break;
    case kCopD0:
        script(c, {"findPlayerPedSink", "findPlayerWantedSink",
                   "removePursuitCopSink", "cleanUpOldRefSink",
                   "pedDtorSink", "pedDeleteSink"},
               {"asing"}, "cop partner criminals",
               [&](int side) { invoke(side); });
        script(c, {"pedDeleteSink"}, {"removePursuitCopSink",
                                       "asing"},
               "ped null partner null",
               [&](int side) {
                   g_pre.findPedAux = -1;
                   fieldAt<void*>(objp(), 0x990) = nullptr;
                   invoke(side);
               });
        break;
    case kPedD0:
        script(c, {"worldRemoveSink", "physicalDtorSink"},
               {"pedDeleteSink", "asing"}, "ped dtor penuh",
               [&](int side) { invoke(side); });
        script(c, {"state sinks="}, {"asing"},
               "vehicle fire cover intel",
               [&](int side) {
                   fieldAt<void*>(objp(), 0x708) = aux(0);
                   fieldAt<void*>(objp(), 0x900) = aux(1);
                   fieldAt<void*>(objp(), 0x968) = aux(2);
                   fieldAt<void*>(objp(), 0x910) = aux(0);
                   fieldAt<void*>(objp(), 0x650) = aux(0);
                   fieldAt<int32_t>(objp(), 0x91C) = 3;
                   fieldAt<uint32_t>(objp(), 0x588) = 1u << 16;
                   fieldAt<uint32_t>(objp(), 0x58C) = 1u << 24;
                   invoke(side);
               });
        break;
    case kPlayerD0:
        script(c, {"removeAnimBlockRefSink", "removeGroupSink",
                   "pedDtorSink", "pedDeleteSink"},
               {"asing"}, "player dtor",
               [&](int side) { invoke(side); });
        script(c, {"pedDeleteSink"}, {"asing"}, "player data null",
               [&](int side) {
                   fieldAt<void*>(objp(), 0x540) = nullptr;
                   invoke(side);
               });
        break;
    case kHandD0:
        script(c, {"removeModelSink", "removeRefSink",
                   "removeAnimBlockRefSink", "taskComplexDtorSink",
                   "taskDeleteSink"},
               {"asing"}, "hand signal referenced",
               [&](int side) { invoke(side); });
        script(c, {"taskDeleteSink"}, {"removeModelSink", "asing"},
               "tidak referenced",
               [&](int side) {
                   objp()[0x20] = 0;
                   fieldAt<int32_t>(globp("animBlock"), 0) = -1;
                   invoke(side);
               });
        script(c, {"removeModelSink"}, {"asing"}, "fat hands",
               [&](int side) {
                   objp()[0x20] = 0x0F;
                   invoke(side);
               });
        break;
    }
}

void runClaim(dt::Ctx& c, const char* mangled, uint32_t addr) {
    g_claim = nullptr;
    for (const ClaimInfo& info : kClaims)
        if (std::strcmp(info.mangled, mangled) == 0 &&
            info.addr == addr)
            g_claim = &info;
    if (!g_claim) {
        c.check(false, "batch2_small klaim tak dikenal");
        return;
    }
    Sides sides;
    if (!setup(c, sides)) {
        restoreGlobals();
        return;
    }
    runScripts(c);
    restoreGlobals();
}

} // namespace batch2_small

DT_TEST(batch2_small, b2_sphere_cast_vs_entity, "_ZN10CCollision18SphereCastVsEntityEP10CColSphereS1_P7CEntity") {
    batch2_small::runClaim(c, "_ZN10CCollision18SphereCastVsEntityEP10CColSphereS1_P7CEntity", 0x3A1660);
}
DT_TEST(batch2_small, b2_sphere_cast_vs_caches, "_ZN10CCollision18SphereCastVsCachesEP10CColSphereP7CVectoriP14CColCacheEntryPiS5_") {
    batch2_small::runClaim(c, "_ZN10CCollision18SphereCastVsCachesEP10CColSphereP7CVectoriP14CColCacheEntryPiS5_", 0x3A29E0);
}
DT_TEST(batch2_small, b2_check_camera_buildings, "_ZN10CCollision29CheckCameraCollisionBuildingsEiiP7CColBoxP10CColSphereS3_S3_") {
    batch2_small::runClaim(c, "_ZN10CCollision29CheckCameraCollisionBuildingsEiiP7CColBoxP10CColSphereS3_S3_", 0x3A14C0);
}
DT_TEST(batch2_small, b2_check_camera_vehicles, "_ZN10CCollision28CheckCameraCollisionVehiclesEiiP7CColBoxP10CColSphereS3_S3_P7CVector") {
    batch2_small::runClaim(c, "_ZN10CCollision28CheckCameraCollisionVehiclesEiiP7CColBoxP10CColSphereS3_S3_P7CVector", 0x3A1E64);
}
DT_TEST(batch2_small, b2_check_camera_objects, "_ZN10CCollision27CheckCameraCollisionObjectsEiiP7CColBoxP10CColSphereS3_S3_") {
    batch2_small::runClaim(c, "_ZN10CCollision27CheckCameraCollisionObjectsEiiP7CColBoxP10CColSphereS3_S3_", 0x3A20C8);
}
DT_TEST(batch2_small, b2_check_camera_peds, "_ZN10CCollision24CheckCameraCollisionPedsEiiP7CVectorS1_Pf") {
    batch2_small::runClaim(c, "_ZN10CCollision24CheckCameraCollisionPedsEiiP7CVectorS1_Pf", 0x3A2230);
}
DT_TEST(batch2_small, b2_build_cache_camera, "_ZN10CCollision27BuildCacheOfCameraCollisionEP10CColSphereS1_") {
    batch2_small::runClaim(c, "_ZN10CCollision27BuildCacheOfCameraCollisionEP10CColSphereS1_", 0x3A23D8);
}
DT_TEST(batch2_small, b2_check_peds, "_ZN10CCollision9CheckPedsEP7CVectorS1_Pf") {
    batch2_small::runClaim(c, "_ZN10CCollision9CheckPedsEP7CVectorS1_Pf", 0x3A271C);
}
DT_TEST(batch2_small, b2_camera_cone_cast, "_ZN10CCollision30CameraConeCastVsWorldCollisionEP10CColSphereS1_Pff") {
    batch2_small::runClaim(c, "_ZN10CCollision30CameraConeCastVsWorldCollisionEP10CColSphereS1_Pff", 0x3A2868);
}
DT_TEST(batch2_small, b2_load_collision, "_ZN9CColStore13LoadCollisionE7CVectorb") {
    batch2_small::runClaim(c, "_ZN9CColStore13LoadCollisionE7CVectorb", 0x3A5AFC);
}
DT_TEST(batch2_small, b2_ensure_collision, "_ZN9CColStore25EnsureCollisionIsInMemoryERK7CVector") {
    batch2_small::runClaim(c, "_ZN9CColStore25EnsureCollisionIsInMemoryERK7CVector", 0x3A5EA4);
}
DT_TEST(batch2_small, b2_vehicle_set_clump, "_ZN17CVehicleModelInfo8SetClumpEP7RpClump") {
    batch2_small::runClaim(c, "_ZN17CVehicleModelInfo8SetClumpEP7RpClump", 0x45E07C);
}
DT_TEST(batch2_small, b2_vehicle_set_render_pipelines, "_ZN17CVehicleModelInfo18SetRenderPipelinesEv") {
    batch2_small::runClaim(c, "_ZN17CVehicleModelInfo18SetRenderPipelinesEv", 0x45E334);
}
DT_TEST(batch2_small, b2_vehicle_preprocess_hierarchy, "_ZN17CVehicleModelInfo19PreprocessHierarchyEv") {
    batch2_small::runClaim(c, "_ZN17CVehicleModelInfo19PreprocessHierarchyEv", 0x45E3B0);
}
DT_TEST(batch2_small, b2_vehicle_reduce_materials, "_ZN17CVehicleModelInfo24ReduceMaterialsInVehicleEv") {
    batch2_small::runClaim(c, "_ZN17CVehicleModelInfo24ReduceMaterialsInVehicleEv", 0x45E994);
}
DT_TEST(batch2_small, b2_vehicle_find_editable, "_ZN17CVehicleModelInfo24FindEditableMaterialListEv") {
    batch2_small::runClaim(c, "_ZN17CVehicleModelInfo24FindEditableMaterialListEv", 0x45EAEC);
}
DT_TEST(batch2_small, b2_vehicle_create_instance, "_ZN17CVehicleModelInfo14CreateInstanceEv") {
    batch2_small::runClaim(c, "_ZN17CVehicleModelInfo14CreateInstanceEv", 0x45ECD0);
}
DT_TEST(batch2_small, b2_vehicle_set_editable_cb, "_ZN17CVehicleModelInfo22SetEditableMaterialsCBEP10RpMaterialPv") {
    batch2_small::runClaim(c, "_ZN17CVehicleModelInfo22SetEditableMaterialsCBEP10RpMaterialPv", 0x460010);
}
DT_TEST(batch2_small, b2_ccop_ped_d0, "_ZN7CCopPedD0Ev") {
    batch2_small::runClaim(c, "_ZN7CCopPedD0Ev", 0x5943F8);
}
DT_TEST(batch2_small, b2_cped_d0, "_ZN4CPedD0Ev") {
    batch2_small::runClaim(c, "_ZN4CPedD0Ev", 0x5956B0);
}
DT_TEST(batch2_small, b2_cplayer_ped_d0, "_ZN10CPlayerPedD0Ev") {
    batch2_small::runClaim(c, "_ZN10CPlayerPedD0Ev", 0x5C0FB0);
}
DT_TEST(batch2_small, b2_hand_signal_d0, "_ZN30CTaskComplexPlayHandSignalAnimD0Ev") {
    batch2_small::runClaim(c, "_ZN30CTaskComplexPlayHandSignalAnimD0Ev", 0x5D89D0);
}
