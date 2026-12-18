// Differential A/B batch kecil: slice eksklusif
// Models+Collision+Tasks+HUD/UI+Ped+FX+Events+
// Animation, HEAD 19e95df (wave171), verified
// 12.636/18.265. Audit ledger + regex DT_TEST
// gen_includes.py (klaim qualified per baris):
// slice ini sisa 82 baris `reversed` belum
// terklaim; 2 di antaranya sudah terklaim
// qualified (__cxx_global_array_dtor@0x235F34
// HUD, __cxx_global_array_dtor.16@0x2375C0
// Tasks, wave30), pool 80. File ini mengklaim
// 44 simbol, 44 case, semuanya `reversed`,
// tepat 1 baris ledger, belum terklaim regex,
// tidak ada di 4 case tak-terlihat regex
// (jpeg_huffman_dct_helpers, wanted_crimes,
// generic_matrix_blend, w77_nv_texture --
// simbol tak-terlihatnya jpeg_fdct_float,
// jpeg_make_c_derived_tbl,
// NvCreateTextureFromHHDDSImage). Tiap simbol
// dipanggil literal (mangled+alamat ledger di
// body case-nya) dan dibedakan: alamat orig
// dicek base+alamat persis, log sink/state
// memuat tag klaim, model-check hadir/absen
// per skrip.
//
// Alasan baru terhadap label blanket D0/CCollision
// sisa/CVehicleModelInfo di daftar hindari
// wave39-171 (blanket, bukan ditolak per simbol
// untuk simbol di bawah; yang ditolak per simbol
// tetap ditolak, lihat bawah): badan-badan ini
// daun terbukti disasm libGTASA.so ab39a4ce
// (hash terverifikasi sha256sum di samptest,
// baca-saja; alamat+ukuran sama ledger) dan
// seluruh efek teramatinya tertangkap perekam
// GOT kedua DSO + fabrikasi + seed global
// in-place, atau -- untuk D0 trap -- penangkap
// sinyal. Isi seberang sink tidak diklaim;
// sink direct-bl tidak diklaim.
//
// Kelompok pola (44):
// (1) D0 trap 4 byte `brk #1` x18: MenuScreen,
//     CWidget, FxInfo_c, FxInterpInfo_c,
//     FxPrim_c, CEvent, CEventEditableResponse,
//     CEventAcquaintancePed, CEventVehicleDamage,
//     CEventPlayerCommandToGroup, CBaseModelInfo,
//     CPedAttractor, CTask, CTaskComplex,
//     CTaskSimpleAnim, CTaskComplexWander,
//     CTaskComplexPartner, CTaskAllocator.
//     Badan persis satu instruksi trap (kelas
//     abstrak). A/B: opcode kedua sisi dicek
//     0xD4200020 (setup gagal eksplisit bila
//     bukan), lalu fn DIPANGGIL dengan fabrikasi
//     pola A/B dan nullptr di bawah handler
//     SIGTRAP (sigsetjmp/siglongjmp, handler
//     lama dipulihkan); si_addr wajib == alamat
//     fn sisi itu, fabrikasi wajib utuh sesudah
//     trap. Itu cakupan badan penuh: tidak ada
//     instruksi lain yang bisa berefek. Rev TU
//     ke-18 dikompilasi NDK android26 -O2 saat
//     file ini ditulis: D0 rev semuanya brk #1.
// (2) D0 bare-delete 4 byte `b operator delete`
//     x8 Models: CAtomicModelInfo,
//     CDamageAtomicModelInfo, CClumpModelInfo,
//     CLodAtomicModelInfo, CTimeModelInfo,
//     CLodTimeModelInfo, CVehicleModelInfo,
//     CWeaponModelInfo. Perekam GOT _ZdlPv.
// (3) D0 36 byte bl dtor + tail delete x7:
//     GameScreen, AudioScreen::RadioSelection,
//     BriefScreen, StartGameScreen,
//     SaveSelectScreen, CCivilianPed, CDummyPed.
//     Asimetri dinyatakan: orig memanggil D2
//     base/kelas langsung (SelectScreenD2,
//     RadioSelectionD2, SelectScreenD2,
//     FlowScreenD2, SelectScreenD2, CPedD2,
//     CDummyD2), rev memanggil D1/D2 kelasnya
//     (SelectScreenD2, RadioSelectionD1,
//     CharSelectScreenD2, StartGameScreenD1,
//     SaveSelectScreenD1, CCivilianPedD1,
//     CDummyPedD1; relokasi TU rev -O2). Kedua
//     slot dipatch perekam bertag sama
//     dtorSink(this); identitas sink persis per
//     sisi diverifikasi setup (slot GOT orig
//     menunjuk target ledger sink-nya, slot rev
//     ada), isi seberang sink tidak diklaim.
//     Delete: _ZdlPv (HUD), CPed::operator
//     delete (Civilian), CDummy::operator delete
//     (Dummy).
// (4) D0 inline x5: CAnimatedBuilding 100
//     (bl CEntityD2 PLT + pool-free inline atas
//     CPools::ms_pBuildingPool: indeks
//     (this-objects)/0x60, flags[i]|=0x80,
//     firstFree=min), CPedModelInfo 72 (vtable
//     CPedModelInfo+0x10 ke [this], [this+0x60]
//     bukan-null -> CColModelD1 + CColModel
//     operator delete, tail _ZdlPv),
//     CAnimBlendStaticAssociation 60 (vtable,
//     [this+0x10] -> CMemoryMgr::Free, tail
//     delete), CAnimBlendAssociation 120
//     (vtable, [this+0x20] -> FreeAlign, unlink
//     list +0x8/+0x10, byte+0x47 bit6 ->
//     RemoveAnimBlockRef([ [this+0x28]+0x14 ]),
//     tail delete), CTaskComplexProstitute-
//     Solicit 112 (vtable, FindPlayerPed(-1)
//     -> [ped+0x540]+0xc8 ref -> CleanUpOld-
//     Reference + nolkan, u16+0x3c bit8 dibersih-
//     kan, CTaskComplexD2, tail CTask delete).
//     Rev D0 kelimanya memanggil D1 kelasnya;
//     D1 rev TIDAK dipatch (jalan sungguhan,
//     sub-sinknya yang direkam GOT), orig
//     meng-inline badan yang sama -- yang
//     dibandingkan efek teramati D0 utuh.
//     Vptr hasil dinormalisasi ke tag VT hanya
//     bila persis vtable+0x10 sisi itu (orig
//     base+alamat vtable ledger/symtab, rev
//     rev__ZTV...), selain itu hash mentah
//     membedakan.
// (5) Collision x3: CCollision::Init 180
//     (operator new[](0x4b0) perekam -> fabrikasi,
//     bangun list ms_colModelCache 0x30 entri
//     stride 0x18 di fabrikasi+global,
//     ms_collisionInMemory=0, tail
//     CColStore::Initialise), CCollision::
//     Shutdown 100 (jalan list cache dari
//     ms_colModelCache+0x20 sampai sentinel
//     &ms_colModelCache, data bukan-null ->
//     CCollisionData::RemoveTrianglePlanes,
//     [cache+0x60] -> operator delete[] + nolkan,
//     tail CColStore::Shutdown),
//     CColStore::LoadAllBoundingBoxes 132
//     (isCacheLoading preset bukan-nol -> tail
//     cacheLoadCol; selain itu i=1..254,
//     flags ms_pColPool byte[i]>=0 ->
//     RequestModel(i+0x61a8,16) +
//     LoadAllRequestedModels(1) +
//     RemoveModel(i+0x61a8)).
// (6) Models CVehicleModelInfo x3:
//     SetAtomicRenderCallbacks 140 (type+0x6c:
//     4/8 BigVehicle data null, 5 Boat data
//     clump, 6 Train data null, 3 RealHeli data
//     clump, lain SetAtomicRendererCB data clump;
//     tail RpClumpForAllAtomics(clump+0x40, cb,
//     data), identitas cb per sisi diverifikasi
//     alamat orig/rev-nya), SetCarCustomPlate
//     140 ([this+0x50]=null, byte+0x58=0,
//     byte+0x61=0xff, buffer stack "DEFAULT" ->
//     GeneratePlateText(buf,8) perekam menulis
//     teks preset, SetupClump(clump,buf,0xff)
//     hasil bukan-null -> [this+0x50]=hasil),
//     SetVehicleComponentFlags 384 (bit flags
//     argumen + handling mod_HandlingManager
//     [idx byte+0x7a] stride 0xe0 kata+0xe0 bit0/
//     bit31 -> urutan RwFrameForAllObjects(frame,
//     SetAtomicFlagCB, bit) persis disasm).
//
// Perekam GOT: semua slot bernama sink di kedua
// DSO dipatch (orig nama polos, rev nama polos +
// rev_ ; setup gagal eksplisit bila slot orig
// atau rev hilang, slot fungsi orig tidak
// menunjuk target ledger sink, slot data global
// orig/rev tidak menunjuk storage yang di-seed,
// vtable/callback rev hilang, atau fn orig bukan
// base+alamat ledger). Slot dipulihkan sesudah
// case. Perekam di luar klaim (recActive palsu)
// meneruskan operator delete/delete[]/new[]
// sungguhan (dlsym sebelum patch) agar kode test
// sendiri tidak rusak; sink lain mengembalikan
// default. Global di-seed in-place (orig
// base+alamat, rev rev_<nama>), nilai lama
// disimpan dan dipulihkan utuh sesudah case.
// Flag reentransi g_inClaim disimpan/dipulihkan
// di invokeClaim (pelajaran wave167-171).
// Semantik perekam memutasi eksplisit, sekali
// per skrip di sink pertama: mode1 mutasi
// fabrikasi objek (qword+0x18, byte+0x47,
// u16+0x3c, byte flags LoadAll), mode2
// reentransi klaim yang sama argumen sama,
// mode3 mutasi preset/aux (hasil sink berikutnya
// ditukar, aux ditukar). Hasil sink ditangkap
// sebelum mutasi. Oracle log+state (hitungan
// sink per tag + hash ternormalisasi obj/aux/
// global) persis + model-check hadir/absen.
//
// Yang TIDAK diklaim dari pool 80 (36):
// __cxx_global_array_dtor x4 (0x2329C4,
// 0x232C34, 0x236B80, 0x237320; ditolak per
// simbol wave30: badan rev callable tidak ada),
// D0 trap divergen rev x4 (FxPrimBP_c,
// CTaskSimple, CTaskComplexEnterCar,
// CTaskSimpleGoTo; TU rev -O2 mengemit D0
// normal bukan brk -- konflik header kanonis
// terdokumentasi di FxPrimBP.h/TaskSimple.h/
// TaskComplexEnterCar.h/TaskSimpleGoTo.h,
// tidak dipaksa), D0 direct-bl x4 (CCopPed
// ClearCriminalsToKill, CPed D2, CPlayerPed
// D1, CTaskComplexPlayHandSignalAnim D1),
// per-simbol ditolak wave171 x5
// (CCollision::SortOutCollisionAfterLoad,
// ClumpCollisionStreamRead,
// CCollisionPlugin::SetModelInfo,
// CTempColModels::Shutdown, Fx_c::Init --
// Fx_c juga direct-bl InitStaticSystems),
// Collision orkestrasi/direct-bl x12
// (CheckCameraCollisionBuildings/Vehicles/
// Objects/Peds, SphereCastVsEntity,
// BuildCacheOfCameraCollision, CheckPeds,
// CameraConeCastVsWorldCollision,
// SphereCastVsCaches, SphereVsEntity,
// CColStore::LoadCollision,
// EnsureCollisionIsInMemory), Models direct-bl
// x3 (SetClump, PreprocessHierarchy,
// CreateInstance), Models global-direct
// anon-namespace x2 (SetRenderPipelines,
// FindEditableMaterialList; pMatFxIdentityFrame/
// maxNum* diakses adrp, salinan rev tidak
// terbukti tunggal), Models belum diambil x2
// (ReduceMaterialsInVehicle,
// SetEditableMaterialsCB(RpMaterial*) -- bukan
// ditolak, fabrikasi struktur/material lebih
// besar, gelombang berikut). Models 20 tidak
// dipaksa: 13 diklaim di atas, 7 tidak.
//
// Unchecked: isi seberang sink, sink memutasi
// slot GOT itu sendiri, alias fabrikasi/global
// satu sama lain (fabrikasi terpisah, rentang
// dicek tidak tumpang-tindih untuk global),
// reentransi lintas klaim, jadwal reload lain
// tidak diskrip, dynamic-init libdtrev dineuter
// infra (fabrikasi di-seed per skrip).
//
// BELUM TERBUKTI: file ini belum dijalankan di
// perangkat; verified tidak naik karena file ini
// ditulis. Integrator: regen cases.inc/ledger.inc
// lewat device-test/tools/gen_includes.py; case
// yang lulus menaikkan tepat simbol daftarnya.

#define _GNU_SOURCE 1
#include "../framework.h"

#include <csetjmp>
#include <csignal>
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

namespace batch_small {

constexpr size_t kObjSize = 0x400;
constexpr size_t kAuxSize = 0x600;
constexpr int kNumAux = 4;

enum Kind {
    kTrap, kBareDelete, kD036, kAnimBuilding,
    kPedModel, kAnimStatic, kAnimAssoc,
    kProstitute, kColInit, kColShutdown,
    kLoadAll, kSetAtomicCB, kSetPlate,
    kSetCompFlags
};

struct ClaimInfo {
    const char* mangled;
    uint32_t addr;
    Kind kind;
    const char* origDtorSink; // kD036 saja
    const char* revDtorSink;
    uint32_t origDtorAddr;
    const char* deleteSink;   // nama sink delete
    const char* vtable;       // inline saja
    uint32_t vtableAddr;
};

const ClaimInfo kClaims[] = {
    // (1) trap
    {"_ZN10MenuScreenD0Ev", 0x35390C, kTrap, nullptr, nullptr, 0, nullptr, nullptr, 0},
    {"_ZN7CWidgetD0Ev", 0x371EF4, kTrap, nullptr, nullptr, 0, nullptr, nullptr, 0},
    {"_ZN8FxInfo_cD0Ev", 0x439BA4, kTrap, nullptr, nullptr, 0, nullptr, nullptr, 0},
    {"_ZN14FxInterpInfo_cD0Ev", 0x43CE54, kTrap, nullptr, nullptr, 0, nullptr, nullptr, 0},
    {"_ZN8FxPrim_cD0Ev", 0x43EC0C, kTrap, nullptr, nullptr, 0, nullptr, nullptr, 0},
    {"_ZN6CEventD0Ev", 0x441320, kTrap, nullptr, nullptr, 0, nullptr, nullptr, 0},
    {"_ZN22CEventEditableResponseD0Ev", 0x44222C, kTrap, nullptr, nullptr, 0, nullptr, nullptr, 0},
    {"_ZN21CEventAcquaintancePedD0Ev", 0x448160, kTrap, nullptr, nullptr, 0, nullptr, nullptr, 0},
    {"_ZN19CEventVehicleDamageD0Ev", 0x44AE08, kTrap, nullptr, nullptr, 0, nullptr, nullptr, 0},
    {"_ZN26CEventPlayerCommandToGroupD0Ev", 0x44BDA4, kTrap, nullptr, nullptr, 0, nullptr, nullptr, 0},
    {"_ZN14CBaseModelInfoD0Ev", 0x45B710, kTrap, nullptr, nullptr, 0, nullptr, nullptr, 0},
    {"_ZN13CPedAttractorD0Ev", 0x5A4E64, kTrap, nullptr, nullptr, 0, nullptr, nullptr, 0},
    {"_ZN5CTaskD0Ev", 0x5D734C, kTrap, nullptr, nullptr, 0, nullptr, nullptr, 0},
    {"_ZN12CTaskComplexD0Ev", 0x5D755C, kTrap, nullptr, nullptr, 0, nullptr, nullptr, 0},
    {"_ZN15CTaskSimpleAnimD0Ev", 0x5D75F0, kTrap, nullptr, nullptr, 0, nullptr, nullptr, 0},
    {"_ZN18CTaskComplexWanderD0Ev", 0x636C64, kTrap, nullptr, nullptr, 0, nullptr, nullptr, 0},
    {"_ZN19CTaskComplexPartnerD0Ev", 0x64F1B0, kTrap, nullptr, nullptr, 0, nullptr, nullptr, 0},
    {"_ZN14CTaskAllocatorD0Ev", 0x66AD1C, kTrap, nullptr, nullptr, 0, nullptr, nullptr, 0},
    // (2) bare delete
    {"_ZN16CAtomicModelInfoD0Ev", 0x45B374, kBareDelete, nullptr, nullptr, 0, "_ZdlPv", nullptr, 0},
    {"_ZN22CDamageAtomicModelInfoD0Ev", 0x45B3B4, kBareDelete, nullptr, nullptr, 0, "_ZdlPv", nullptr, 0},
    {"_ZN15CClumpModelInfoD0Ev", 0x45BF48, kBareDelete, nullptr, nullptr, 0, "_ZdlPv", nullptr, 0},
    {"_ZN19CLodAtomicModelInfoD0Ev", 0x45BF70, kBareDelete, nullptr, nullptr, 0, "_ZdlPv", nullptr, 0},
    {"_ZN14CTimeModelInfoD0Ev", 0x45D1A0, kBareDelete, nullptr, nullptr, 0, "_ZdlPv", nullptr, 0},
    {"_ZN17CLodTimeModelInfoD0Ev", 0x45D1B4, kBareDelete, nullptr, nullptr, 0, "_ZdlPv", nullptr, 0},
    {"_ZN17CVehicleModelInfoD0Ev", 0x460B2C, kBareDelete, nullptr, nullptr, 0, "_ZdlPv", nullptr, 0},
    {"_ZN16CWeaponModelInfoD0Ev", 0x460C1C, kBareDelete, nullptr, nullptr, 0, "_ZdlPv", nullptr, 0},
    // (3) D0 36 byte
    {"_ZN10GameScreenD0Ev", 0x36353C, kD036, "_ZN12SelectScreenD2Ev", "_ZN12SelectScreenD2Ev", 0x366B5C, "_ZdlPv", nullptr, 0},
    {"_ZN11AudioScreen14RadioSelectionD0Ev", 0x363CC4, kD036, "_ZN11AudioScreen14RadioSelectionD2Ev", "_ZN11AudioScreen14RadioSelectionD1Ev", 0x363BD8, "_ZdlPv", nullptr, 0},
    {"_ZN11BriefScreenD0Ev", 0x365AB4, kD036, "_ZN12SelectScreenD2Ev", "_ZN16CharSelectScreenD2Ev", 0x366B5C, "_ZdlPv", nullptr, 0},
    {"_ZN15StartGameScreenD0Ev", 0x36611C, kD036, "_ZN10FlowScreenD2Ev", "_ZN15StartGameScreenD1Ev", 0x359A10, "_ZdlPv", nullptr, 0},
    {"_ZN16SaveSelectScreenD0Ev", 0x36627C, kD036, "_ZN12SelectScreenD2Ev", "_ZN16SaveSelectScreenD1Ev", 0x366B5C, "_ZdlPv", nullptr, 0},
    {"_ZN12CCivilianPedD0Ev", 0x593FA0, kD036, "_ZN4CPedD2Ev", "_ZN12CCivilianPedD1Ev", 0x59541C, "_ZN4CPeddlEPv", nullptr, 0},
    {"_ZN9CDummyPedD0Ev", 0x594950, kD036, "_ZN6CDummyD2Ev", "_ZN9CDummyPedD1Ev", 0x4CA4AC, "_ZN6CDummydlEPv", nullptr, 0},
    // (4) inline
    {"_ZN17CAnimatedBuildingD0Ev", 0x33ACB0, kAnimBuilding, nullptr, nullptr, 0, nullptr, nullptr, 0},
    {"_ZN13CPedModelInfoD0Ev", 0x45DCE4, kPedModel, nullptr, nullptr, 0, "_ZdlPv", "_ZTV13CPedModelInfo", 0x82F300},
    {"_ZN27CAnimBlendStaticAssociationD0Ev", 0x4618D4, kAnimStatic, nullptr, nullptr, 0, "_ZdlPv", "_ZTV27CAnimBlendStaticAssociation", 0x82F4E0},
    {"_ZN21CAnimBlendAssociationD0Ev", 0x461EBC, kAnimAssoc, nullptr, nullptr, 0, "_ZdlPv", "_ZTV21CAnimBlendAssociation", 0x82F500},
    {"_ZN29CTaskComplexProstituteSolicitD0Ev", 0x62FB58, kProstitute, nullptr, nullptr, 0, "_ZN5CTaskdlEPv", "_ZTV29CTaskComplexProstituteSolicit", 0x838D60},
    // (5) collision
    {"_ZN10CCollision4InitEv", 0x39C2C0, kColInit, nullptr, nullptr, 0, nullptr, nullptr, 0},
    {"_ZN10CCollision8ShutdownEv", 0x39C374, kColShutdown, nullptr, nullptr, 0, nullptr, nullptr, 0},
    {"_ZN9CColStore20LoadAllBoundingBoxesEv", 0x3A6480, kLoadAll, nullptr, nullptr, 0, nullptr, nullptr, 0},
    // (6) models
    {"_ZN17CVehicleModelInfo24SetAtomicRenderCallbacksEv", 0x45E2A8, kSetAtomicCB, nullptr, nullptr, 0, nullptr, nullptr, 0},
    {"_ZN17CVehicleModelInfo17SetCarCustomPlateEv", 0x45EC44, kSetPlate, nullptr, nullptr, 0, nullptr, nullptr, 0},
    {"_ZN17CVehicleModelInfo24SetVehicleComponentFlagsEP7RwFramej", 0x45F9E8, kSetCompFlags, nullptr, nullptr, 0, nullptr, nullptr, 0},
};

// ---------------------------------------------------- outcome + fake
std::vector<std::string> g_out;
void out(const std::string& s) { g_out.push_back(s); }
std::string num(long long v) { return std::to_string(v); }
std::string hex32(uint32_t v) {
    char buf[16];
    std::snprintf(buf, sizeof buf, "%08x", v);
    return buf;
}

alignas(8) static unsigned char g_obj[2][kObjSize];
alignas(8) static unsigned char g_aux[2][kNumAux][kAuxSize];
int g_side = 0;
const ClaimInfo* g_claim = nullptr;
void* g_claimFn[2] = {};
uintptr_t g_origBase = 0;
bool g_inClaim = false;
bool g_inRecorder = false;
int g_depth = 0;
uint32_t g_argFlags = 0;

// Global per klaim: storage per sisi + ukuran.
struct GlobalSlot {
    const char* name;
    uint32_t origAddr;
    size_t size;
    void* storage[2] = {};
    std::vector<unsigned char> saved[2];
};
std::vector<GlobalSlot> g_globals;
void* g_vtablePoint[2] = {};
// Callback dikenal (SetAtomicCB/SetCompFlags).
struct KnownFn { const char* name; uint32_t origAddr; void* ptr[2] = {}; };
std::vector<KnownFn> g_known;

struct Preset {
    int mutateMode = 0;
    bool mutated = false;
    int findPedRet = 0;      // indeks aux, -1 null
    int setupClumpRet = 1;   // indeks aux, -1 null
    int cacheLoading[4] = {0, 0, 0, 0};
    const char* plateText = "PLATE42";
};
Preset g_pre;
int g_sinkTotal = 0;

enum SinkTag {
    kTagDtor, kTagDelete, kTagDeleteArr, kTagNewArr,
    kTagFree, kTagFreeAlign, kTagColModelDtor,
    kTagColModelDelete, kTagEntityDtor,
    kTagTaskComplexDtor, kTagRemoveTri,
    kTagCleanUp, kTagFindPed, kTagRemoveAnimRef,
    kTagColStoreInit, kTagColStoreShutdown,
    kTagCacheLoading, kTagCacheLoad,
    kTagRequestModel, kTagLoadAllReq, kTagRemoveModel,
    kTagClumpForAll, kTagFrameForAll,
    kTagGenPlate, kTagSetupClump, kNumTags
};
const char* kTagName[kNumTags] = {
    "dtorSink", "deleteSink", "deleteArrSink",
    "newArrSink", "freeSink", "freeAlignSink",
    "colModelDtorSink", "colModelDeleteSink",
    "entityDtorSink", "taskComplexDtorSink",
    "removeTriPlanesSink", "cleanUpOldRefSink",
    "findPlayerPedSink", "removeAnimBlockRefSink",
    "colStoreInitialiseSink", "colStoreShutdownSink",
    "isCacheLoadingSink", "cacheLoadColSink",
    "requestModelSink", "loadAllRequestedSink",
    "removeModelSink", "rpClumpForAllAtomicsSink",
    "rwFrameForAllObjectsSink", "generatePlateTextSink",
    "setupClumpSink"};
int g_tagCount[kNumTags] = {};

void fillPattern(unsigned char* p, size_t n, int seed) {
    for (size_t j = 0; j < n; ++j)
        p[j] = (unsigned char)((j * 17 + seed * 41 + 9) & 0xFF);
}
template <typename T> T& fieldAt(unsigned char* base, size_t off) {
    return *reinterpret_cast<T*>(base + off);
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
    for (size_t i = 0; i < g_globals.size(); ++i) {
        const unsigned char* s =
            reinterpret_cast<const unsigned char*>(
                g_globals[i].storage[g_side]);
        if (s && q >= s && q < s + g_globals[i].size)
            return "GLOB" + num((long long)i) + "+" +
                   num(q - s);
    }
    if (p == g_vtablePoint[g_side]) return "VT";
    for (size_t i = 0; i < g_known.size(); ++i)
        if (p == g_known[i].ptr[g_side])
            return std::string("CB:") + g_known[i].name;
    if (p == g_claimFn[g_side]) return "CLAIMFN";
    return "asing";
}

// Hash ternormalisasi: qword sejajar yang menunjuk
// fabrikasi/global/vtable/callback diganti token
// posisi, sisanya mentah.
std::string normHash(const unsigned char* p, size_t n) {
    std::vector<unsigned char> buf(p, p + n);
    for (size_t off = 0; off + 8 <= n; off += 8) {
        uint64_t v;
        std::memcpy(&v, buf.data() + off, 8);
        const void* q = reinterpret_cast<const void*>(
            static_cast<uintptr_t>(v));
        std::string tag = ptrTag(q);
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

void seedAll(int side) {
    fillPattern(g_obj[side], kObjSize, 71);
    for (int i = 0; i < kNumAux; ++i)
        fillPattern(g_aux[side][i], kAuxSize, 80 + i);
    for (auto& g : g_globals)
        fillPattern(reinterpret_cast<unsigned char*>(
                        g.storage[side]),
                    g.size, 99);
    unsigned char* obj = g_obj[side];
    switch (g_claim->kind) {
    case kAnimBuilding: {
        // pool aux0: objects=obj-2*0x60, flags=aux1,
        // firstFree(+0x14)=5; global ptr=aux0.
        fieldAt<void*>(g_aux[side][0], 0) = obj - 2 * 0x60;
        fieldAt<void*>(g_aux[side][0], 8) = g_aux[side][1];
        fieldAt<int32_t>(g_aux[side][0], 0x14) = 5;
        fieldAt<void*>(reinterpret_cast<unsigned char*>(
                           g_globals[0].storage[side]),
                       0) = g_aux[side][0];
        break;
    }
    case kPedModel:
        fieldAt<void*>(obj, 0x60) = g_aux[side][0];
        break;
    case kAnimStatic:
        fieldAt<void*>(obj, 0x10) = g_aux[side][0];
        break;
    case kAnimAssoc:
        fieldAt<void*>(obj, 0x20) = g_aux[side][0];
        fieldAt<void*>(obj, 0x8) = g_aux[side][1];
        fieldAt<void*>(obj, 0x10) = g_aux[side][2];
        obj[0x47] = 0x40;
        fieldAt<void*>(obj, 0x28) = g_aux[side][3];
        fieldAt<int32_t>(g_aux[side][3], 0x14) = 7;
        break;
    case kProstitute:
        fieldAt<uint16_t>(obj, 0x3c) = 0x1FF;
        fieldAt<void*>(g_aux[side][0], 0x540) =
            g_aux[side][1];
        fieldAt<void*>(g_aux[side][1], 0xc8) =
            g_aux[side][2];
        break;
    case kColInit:
        fieldAt<int32_t>(reinterpret_cast<unsigned char*>(
                             g_globals[1].storage[side]),
                         0) = 9;
        break;
    case kColShutdown: {
        unsigned char* cache =
            reinterpret_cast<unsigned char*>(
                g_globals[0].storage[side]);
        fieldAt<void*>(cache, 0x20) = cache; // kosong
        fieldAt<void*>(cache, 0x60) = g_aux[side][0];
        break;
    }
    case kLoadAll: {
        fieldAt<void*>(reinterpret_cast<unsigned char*>(
                           g_globals[0].storage[side]),
                       0) = g_aux[side][0];
        fieldAt<void*>(g_aux[side][0], 8) = g_aux[side][1];
        std::memset(g_aux[side][1], 0xFF, 0x100);
        g_aux[side][1][1] = 0;
        g_aux[side][1][2] = 5;
        g_aux[side][1][254] = 0x7F;
        break;
    }
    case kSetAtomicCB:
        fieldAt<void*>(obj, 0x40) = g_aux[side][0];
        fieldAt<int32_t>(obj, 0x6c) = 4;
        break;
    case kSetPlate:
        fieldAt<void*>(obj, 0x40) = g_aux[side][0];
        fieldAt<void*>(obj, 0x50) = g_aux[side][1];
        obj[0x58] = 0xAA;
        obj[0x61] = 0xBB;
        break;
    case kSetCompFlags: {
        obj[0x7a] = 2;
        unsigned char* handling =
            reinterpret_cast<unsigned char*>(
                g_globals[0].storage[side]);
        fieldAt<uint32_t>(handling, 2 * 0xE0 + 0xE0) = 0;
        g_argFlags = 0;
        break;
    }
    default:
        break;
    }
}

std::string snap() {
    std::string s = "objHash=" +
                    normHash(g_obj[g_side], kObjSize);
    for (int i = 0; i < kNumAux; ++i)
        s += ",auxHash" + num(i) + "=" +
             normHash(g_aux[g_side][i], kAuxSize);
    for (size_t i = 0; i < g_globals.size(); ++i)
        s += ",globHash" + num((long long)i) + "=" +
             normHash(reinterpret_cast<const unsigned char*>(
                          g_globals[i].storage[g_side]),
                      g_globals[i].size);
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

void invokeClaim() {
    bool saved = g_inClaim;
    g_inClaim = true;
    ++g_depth;
    if (g_claim->kind == kSetCompFlags) {
        using Fn = void (*)(void*, void*, uint32_t);
        reinterpret_cast<Fn>(g_claimFn[g_side])(
            g_obj[g_side], g_aux[g_side][0], g_argFlags);
    } else if (g_claim->kind == kColInit ||
               g_claim->kind == kColShutdown ||
               g_claim->kind == kLoadAll) {
        using Fn = void (*)();
        reinterpret_cast<Fn>(g_claimFn[g_side])();
    } else {
        using Fn = void (*)(void*);
        reinterpret_cast<Fn>(g_claimFn[g_side])(
            g_obj[g_side]);
    }
    --g_depth;
    g_inClaim = saved;
}

// ---------------------------------------------------------- perekam
bool recActive() { return g_inClaim && !g_inRecorder; }
void* g_realDelete = nullptr;
void* g_realDeleteArr = nullptr;
void* g_realNewArr = nullptr;

void doMutate(int mode) {
    g_pre.mutated = true;
    g_inRecorder = true;
    out("mutasi(mode=" + num(mode) + ")");
    g_inRecorder = false;
    unsigned char* obj = g_obj[g_side];
    switch (mode) {
    case 1:
        fieldAt<uint64_t>(obj, 0x18) ^= 0x1122334455667788ull;
        obj[0x47] ^= 0x40;
        fieldAt<uint16_t>(obj, 0x3c) ^= 0x100;
        if (g_claim->kind == kLoadAll) {
            g_aux[g_side][1][3] = 0;    // kini dimuat
            g_aux[g_side][1][1] = 0xFF; // kini dilewati
        }
        if (g_claim->kind == kSetCompFlags)
            fieldAt<uint32_t>(
                reinterpret_cast<unsigned char*>(
                    g_globals[0].storage[g_side]),
                2 * 0xE0 + 0xE0) = 0x80000001u;
        break;
    case 2:
        invokeClaim();
        g_inRecorder = true;
        out("reentransi-selesai");
        g_inRecorder = false;
        break;
    case 3:
        fillPattern(g_aux[g_side][3], kAuxSize, 123);
        g_pre.findPedRet = -1;
        g_pre.setupClumpRet = -1;
        g_pre.cacheLoading[1] = 1;
        g_pre.plateText = "MUTASI9";
        break;
    default:
        break;
    }
    g_inRecorder = true;
}

// Satu tanda tangan perekam untuk semua sink: argumen
// integer/pointer di x0-x3, hasil di x0 (ABI sama
// untuk sink-sink klaim ini; tidak ada argumen FP).
void* recImpl(int tag, void* a, void* b, void* c, void* d) {
    (void)d;
    if (!recActive()) {
        if (tag == kTagDelete && g_realDelete) {
            using Fn = void (*)(void*);
            reinterpret_cast<Fn>(g_realDelete)(a);
        } else if (tag == kTagDeleteArr && g_realDeleteArr) {
            using Fn = void (*)(void*);
            reinterpret_cast<Fn>(g_realDeleteArr)(a);
        } else if (tag == kTagNewArr && g_realNewArr) {
            using Fn = void* (*)(size_t);
            return reinterpret_cast<Fn>(g_realNewArr)(
                reinterpret_cast<size_t>(a));
        }
        return nullptr;
    }
    // Guard: alokasi/dealokasi kode perekam sendiri
    // (std::string/vector) tidak boleh terekam sebagai
    // sink klaim -- operator delete yang dipatch akan
    // meneruskan selama g_inRecorder menyala. Guard
    // dideklarasikan sebelum lokal lain agar lokal
    // hancur lebih dulu saat guard masih menyala.
    struct Guard {
        bool saved;
        ~Guard() { g_inRecorder = saved; }
    };
    Guard guard{g_inRecorder};
    g_inRecorder = true;
    // Hasil preset ditangkap sebelum mutasi.
    void* ret = nullptr;
    long long retNum = 0;
    bool hasRetNum = false;
    switch (tag) {
    case kTagFindPed:
        ret = g_pre.findPedRet < 0
                  ? nullptr
                  : g_aux[g_side][g_pre.findPedRet];
        break;
    case kTagSetupClump:
        ret = g_pre.setupClumpRet < 0
                  ? nullptr
                  : g_aux[g_side][g_pre.setupClumpRet];
        break;
    case kTagNewArr:
        ret = g_aux[g_side][0];
        break;
    case kTagCacheLoading: {
        int idx = g_tagCount[tag] > 3 ? 3 : g_tagCount[tag];
        retNum = g_pre.cacheLoading[idx];
        hasRetNum = true;
        ret = reinterpret_cast<void*>(
            static_cast<uintptr_t>(retNum));
        break;
    }
    case kTagClumpForAll:
    case kTagFrameForAll:
        ret = a;
        break;
    default:
        break;
    }
    bool first = g_sinkTotal == 0;
    ++g_sinkTotal;
    ++g_tagCount[tag];
    g_inRecorder = true;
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
    switch (tag) {
    case kTagCleanUp:
        argPtr("a", a);
        argPtr("b", b);
        break;
    case kTagFindPed:
        argNum("a", a);
        argPtr("ret", ret);
        break;
    case kTagRemoveAnimRef:
    case kTagLoadAllReq:
    case kTagRemoveModel:
        argNum("a", a);
        break;
    case kTagRequestModel:
        argNum("a", a);
        argNum("b", b);
        break;
    case kTagNewArr:
        argNum("size", a);
        argPtr("ret", ret);
        break;
    case kTagCacheLoading:
        line += ",ret=" + num(retNum);
        break;
    case kTagClumpForAll:
        argPtr("clump", a);
        argPtr("cb", b);
        argPtr("data", c);
        break;
    case kTagFrameForAll:
        argPtr("frame", a);
        argPtr("cb", b);
        line += ",flags=" + hex32(static_cast<uint32_t>(
                                reinterpret_cast<uintptr_t>(c)));
        break;
    case kTagGenPlate: {
        argNum("size", b);
        const char* buf = reinterpret_cast<const char*>(a);
        line += std::string(",buf=") +
                (buf ? std::string(buf, strnlen(buf, 16))
                     : std::string("NULL"));
        break;
    }
    case kTagSetupClump: {
        argPtr("clump", a);
        const char* buf = reinterpret_cast<const char*>(b);
        line += std::string(",buf=") +
                (buf ? std::string(buf, strnlen(buf, 16))
                     : std::string("NULL"));
        argNum("design", c);
        argPtr("ret", ret);
        break;
    }
    case kTagColStoreInit:
    case kTagColStoreShutdown:
    case kTagCacheLoad:
        break;
    default:
        argPtr("a", a);
        break;
    }
    (void)hasRetNum;
    line += "," + snap() + ")";
    out(line);
    if (tag == kTagGenPlate && a) {
        // Tulis teks preset (maks 8 + NUL).
        char* buf = reinterpret_cast<char*>(a);
        std::strncpy(buf, g_pre.plateText, 8);
        buf[8] = '\0';
    }
    if (first && g_pre.mutateMode && !g_pre.mutated)
        doMutate(g_pre.mutateMode);
    return ret;
}
#define REC_FN(name, tag)                                              \
    void* rec_##name(void* a, void* b, void* c, void* d) {             \
        return recImpl(tag, a, b, c, d);                               \
    }
REC_FN(dtor, kTagDtor)
REC_FN(del, kTagDelete)
REC_FN(delArr, kTagDeleteArr)
REC_FN(newArr, kTagNewArr)
REC_FN(freeSink, kTagFree)
REC_FN(freeAlign, kTagFreeAlign)
REC_FN(colModelDtor, kTagColModelDtor)
REC_FN(colModelDelete, kTagColModelDelete)
REC_FN(entityDtor, kTagEntityDtor)
REC_FN(taskComplexDtor, kTagTaskComplexDtor)
REC_FN(removeTri, kTagRemoveTri)
REC_FN(cleanUp, kTagCleanUp)
REC_FN(findPed, kTagFindPed)
REC_FN(removeAnimRef, kTagRemoveAnimRef)
REC_FN(colStoreInit, kTagColStoreInit)
REC_FN(colStoreShutdown, kTagColStoreShutdown)
REC_FN(cacheLoading, kTagCacheLoading)
REC_FN(cacheLoad, kTagCacheLoad)
REC_FN(requestModel, kTagRequestModel)
REC_FN(loadAllReq, kTagLoadAllReq)
REC_FN(removeModel, kTagRemoveModel)
REC_FN(clumpForAll, kTagClumpForAll)
REC_FN(frameForAll, kTagFrameForAll)
REC_FN(genPlate, kTagGenPlate)
REC_FN(setupClump, kTagSetupClump)
#undef REC_FN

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
            dyn = reinterpret_cast<const Elf64_Dyn*>(
                base + ph->p_vaddr);
    }
    if (!dyn) return slots;
    uintptr_t ranges[2] = {0, 0};
    size_t sizes[2] = {0, 0};
    uintptr_t symtab = 0, strtab = 0;
    auto norm = [&](uintptr_t p) {
        return p >= base ? p : base + p;
    };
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
    void** slot = nullptr;
    void* old = nullptr;
    bool ok = false;
    bool apply(void** s, void* value) {
        slot = s;
        long ps = sysconf(_SC_PAGESIZE);
        if (!slot || ps <= 0) return false;
        uintptr_t page = reinterpret_cast<uintptr_t>(slot) &
                         ~(uintptr_t)(ps - 1);
        size_t len = (size_t)ps + sizeof(void*);
        if (mprotect(reinterpret_cast<void*>(page), len,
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
    const char* origName;
    const char* revName; // nullptr = sama dengan orig
    uint32_t origAddr;   // 0 = eksternal (libc++)
    void* rec;
};

bool setup(dt::Ctx& c, Sides& s) {
    g_claimFn[0] = c.origFn(g_claim->mangled);
    g_claimFn[1] = c.revFn(g_claim->mangled);
    if (!g_claimFn[0] || !g_claimFn[1]) {
        c.check(false, "batch_small fn orig/rev");
        return false;
    }
    g_origBase = dsoBase(g_claimFn[0]);
    bool ok = g_origBase != 0 &&
              reinterpret_cast<uintptr_t>(g_claimFn[0]) ==
                  g_origBase + g_claim->addr;
    c.check(ok, "batch_small orig alamat ledger");
    if (!ok) return false;
    if (!g_realDelete)
        g_realDelete = dlsym(RTLD_DEFAULT, "_ZdlPv");
    if (!g_realDeleteArr)
        g_realDeleteArr = dlsym(RTLD_DEFAULT, "_ZdaPv");
    if (!g_realNewArr)
        g_realNewArr = dlsym(RTLD_DEFAULT, "_Znam");

    // Global + vtable + callback per jenis.
    g_globals.clear();
    g_known.clear();
    g_vtablePoint[0] = g_vtablePoint[1] = nullptr;
    auto addGlobal = [&](const char* name, uint32_t addr,
                         size_t size) {
        GlobalSlot g;
        g.name = name;
        g.origAddr = addr;
        g.size = size;
        g_globals.push_back(std::move(g));
    };
    switch (g_claim->kind) {
    case kAnimBuilding:
        addGlobal("_ZN6CPools16ms_pBuildingPoolE", 0xBC3BC8, 8);
        break;
    case kColInit:
    case kColShutdown:
        addGlobal("_ZN10CCollision16ms_colModelCacheE",
                  0x972EC0, 0x68);
        addGlobal("_ZN10CCollision20ms_collisionInMemoryE",
                  0x972F28, 4);
        break;
    case kLoadAll:
        addGlobal("_ZN9CColStore11ms_pColPoolE", 0x976090, 8);
        break;
    case kSetCompFlags:
        addGlobal("mod_HandlingManager", 0xCA6844, 0x600);
        g_known.push_back(
            {"_ZN17CVehicleModelInfo15SetAtomicFlagCBEP8RwObjectPv",
             0x45F958, {}});
        break;
    case kSetAtomicCB:
        g_known.push_back(
            {"_ZN17CVehicleModelInfo30SetAtomicRendererCB_BigVehicleEP8RpAtomicPv",
             0x45F63C, {}});
        g_known.push_back(
            {"_ZN17CVehicleModelInfo24SetAtomicRendererCB_BoatEP8RpAtomicPv",
             0x45F710, {}});
        g_known.push_back(
            {"_ZN17CVehicleModelInfo25SetAtomicRendererCB_TrainEP8RpAtomicPv",
             0x45F884, {}});
        g_known.push_back(
            {"_ZN17CVehicleModelInfo28SetAtomicRendererCB_RealHeliEP8RpAtomicPv",
             0x45F50C, {}});
        g_known.push_back(
            {"_ZN17CVehicleModelInfo19SetAtomicRendererCBEP8RpAtomicPv",
             0x45F41C, {}});
        break;
    default:
        break;
    }
    for (auto& g : g_globals) {
        g.storage[0] =
            reinterpret_cast<void*>(g_origBase + g.origAddr);
        std::string revName = std::string("rev_") + g.name;
        g.storage[1] = c.revNamedFn(revName.c_str());
        if (!g.storage[1]) ok = false;
        // Slot data orig wajib menunjuk storage orig;
        // slot rev (rev_/polos) wajib menunjuk storage
        // rev -- selain itu badan rev bisa membaca
        // global orig dan seed tidak membuktikan apa-apa.
        int foundOrig = 0, foundRev = 0;
        for (void** slot : findGotSlots(g_claimFn[0], g.name)) {
            ++foundOrig;
            if (*slot != g.storage[0]) ok = false;
        }
        for (const std::string& n :
             {revName, std::string(g.name)}) {
            for (void** slot :
                 findGotSlots(g_claimFn[1], n.c_str())) {
                ++foundRev;
                if (*slot != g.storage[1]) ok = false;
            }
        }
        if (foundOrig < 1 || foundRev < 1) ok = false;
        for (int side = 0; side < 2; ++side) {
            g.saved[side].assign(
                reinterpret_cast<unsigned char*>(g.storage[side]),
                reinterpret_cast<unsigned char*>(g.storage[side]) +
                    g.size);
        }
    }
    // Rentang global tidak tumpang-tindih per sisi.
    for (int side = 0; side < 2 && ok; ++side)
        for (size_t i = 0; i < g_globals.size(); ++i)
            for (size_t j = i + 1; j < g_globals.size(); ++j) {
                uintptr_t a = reinterpret_cast<uintptr_t>(
                    g_globals[i].storage[side]);
                uintptr_t b = reinterpret_cast<uintptr_t>(
                    g_globals[j].storage[side]);
                if (a < b + g_globals[j].size &&
                    b < a + g_globals[i].size)
                    ok = false;
            }
    c.check(ok, "batch_small global orig/rev + slot GOT data");
    if (!ok) return false;

    if (g_claim->vtable) {
        void* vtOrig = reinterpret_cast<void*>(
            g_origBase + g_claim->vtableAddr);
        std::string revName =
            std::string("rev_") + g_claim->vtable;
        void* vtRev = c.revNamedFn(revName.c_str());
        if (!vtRev) ok = false;
        g_vtablePoint[0] =
            reinterpret_cast<unsigned char*>(vtOrig) + 0x10;
        g_vtablePoint[1] =
            reinterpret_cast<unsigned char*>(vtRev) + 0x10;
        int foundOrig = 0, foundRev = 0;
        for (void** slot :
             findGotSlots(g_claimFn[0], g_claim->vtable)) {
            ++foundOrig;
            if (*slot != vtOrig) ok = false;
        }
        for (const std::string& n :
             {revName, std::string(g_claim->vtable)}) {
            for (void** slot :
                 findGotSlots(g_claimFn[1], n.c_str())) {
                ++foundRev;
                if (*slot != vtRev) ok = false;
            }
        }
        if (foundOrig < 1 || foundRev < 1) ok = false;
        c.check(ok, "batch_small vtable orig/rev + slot GOT");
        if (!ok) return false;
    }
    for (auto& k : g_known) {
        k.ptr[0] =
            reinterpret_cast<void*>(g_origBase + k.origAddr);
        k.ptr[1] = c.revFn(k.name);
        if (!k.ptr[1]) ok = false;
        int foundOrig = 0, foundRev = 0;
        for (void** slot : findGotSlots(g_claimFn[0], k.name)) {
            ++foundOrig;
            if (*slot != k.ptr[0]) ok = false;
        }
        std::string revName = std::string("rev_") + k.name;
        for (const std::string& n :
             {revName, std::string(k.name)}) {
            for (void** slot :
                 findGotSlots(g_claimFn[1], n.c_str())) {
                ++foundRev;
                if (*slot != k.ptr[1]) ok = false;
            }
        }
        if (foundOrig < 1 || foundRev < 1) ok = false;
    }
    if (!g_known.empty()) {
        c.check(ok, "batch_small callback orig/rev + slot GOT");
        if (!ok) return false;
    }

    // Sink per jenis.
    std::vector<SinkDef> sinks;
    auto addSink = [&](const char* orig, const char* rev,
                       uint32_t addr, void* rec) {
        sinks.push_back({orig, rev, addr, rec});
    };
    auto addDelete = [&]() {
        if (!g_claim->deleteSink) return;
        uint32_t addr = 0;
        if (std::strcmp(g_claim->deleteSink,
                        "_ZN4CPeddlEPv") == 0)
            addr = 0x59571C;
        else if (std::strcmp(g_claim->deleteSink,
                             "_ZN6CDummydlEPv") == 0)
            addr = 0x4CA514;
        else if (std::strcmp(g_claim->deleteSink,
                             "_ZN5CTaskdlEPv") == 0)
            addr = 0x5D7498;
        addSink(g_claim->deleteSink, nullptr, addr,
                reinterpret_cast<void*>(&rec_del));
    };
    switch (g_claim->kind) {
    case kTrap:
        break;
    case kBareDelete:
        addDelete();
        break;
    case kD036:
        addSink(g_claim->origDtorSink, g_claim->revDtorSink,
                g_claim->origDtorAddr,
                reinterpret_cast<void*>(&rec_dtor));
        addDelete();
        break;
    case kAnimBuilding:
        addSink("_ZN7CEntityD2Ev", nullptr, 0x4CA6D0,
                reinterpret_cast<void*>(&rec_entityDtor));
        break;
    case kPedModel:
        addSink("_ZN9CColModelD1Ev", nullptr, 0x3A45D4,
                reinterpret_cast<void*>(&rec_colModelDtor));
        addSink("_ZN9CColModeldlEPv", nullptr, 0x3A47CC,
                reinterpret_cast<void*>(&rec_colModelDelete));
        addDelete();
        break;
    case kAnimStatic:
        addSink("_ZN10CMemoryMgr4FreeEPv", nullptr, 0x6F7A64,
                reinterpret_cast<void*>(&rec_freeSink));
        addDelete();
        break;
    case kAnimAssoc:
        addSink("_ZN10CMemoryMgr9FreeAlignEPv", nullptr,
                0x6F7C88,
                reinterpret_cast<void*>(&rec_freeAlign));
        addSink("_ZN12CAnimManager18RemoveAnimBlockRefEi",
                nullptr, 0x4688D4,
                reinterpret_cast<void*>(&rec_removeAnimRef));
        addDelete();
        break;
    case kProstitute:
        addSink("_Z13FindPlayerPedi", nullptr, 0x4EFAE0,
                reinterpret_cast<void*>(&rec_findPed));
        addSink("_ZN7CEntity19CleanUpOldReferenceEPPS_",
                nullptr, 0x4F3E0C,
                reinterpret_cast<void*>(&rec_cleanUp));
        addSink("_ZN12CTaskComplexD2Ev", nullptr, 0x5D7518,
                reinterpret_cast<void*>(&rec_taskComplexDtor));
        addDelete();
        break;
    case kColInit:
        addSink("_Znam", nullptr, 0,
                reinterpret_cast<void*>(&rec_newArr));
        addSink("_ZN9CColStore10InitialiseEv", nullptr,
                0x3A50C8,
                reinterpret_cast<void*>(&rec_colStoreInit));
        break;
    case kColShutdown:
        addSink("_ZN14CCollisionData20RemoveTrianglePlanesEv",
                nullptr, 0x3A4538,
                reinterpret_cast<void*>(&rec_removeTri));
        addSink("_ZdaPv", nullptr, 0,
                reinterpret_cast<void*>(&rec_delArr));
        addSink("_ZN9CColStore8ShutdownEv", nullptr, 0x3A544C,
                reinterpret_cast<void*>(&rec_colStoreShutdown));
        break;
    case kLoadAll:
        addSink("_ZN9CColAccel14isCacheLoadingEv", nullptr,
                0x55151C,
                reinterpret_cast<void*>(&rec_cacheLoading));
        addSink("_ZN9CColAccel12cacheLoadColEv", nullptr,
                0x551760,
                reinterpret_cast<void*>(&rec_cacheLoad));
        addSink("_ZN10CStreaming12RequestModelEii", nullptr,
                0x3949E0,
                reinterpret_cast<void*>(&rec_requestModel));
        addSink("_ZN10CStreaming22LoadAllRequestedModelsEb",
                nullptr, 0x396B28,
                reinterpret_cast<void*>(&rec_loadAllReq));
        addSink("_ZN10CStreaming11RemoveModelEi", nullptr,
                0x391FF0,
                reinterpret_cast<void*>(&rec_removeModel));
        break;
    case kSetAtomicCB:
        addSink("_Z20RpClumpForAllAtomicsP7RpClumpPFP8RpAtomicS2_PvES3_",
                nullptr, 0x2BA020,
                reinterpret_cast<void*>(&rec_clumpForAll));
        break;
    case kSetPlate:
        addSink("_ZN18CCustomCarPlateMgr17GeneratePlateTextEPci",
                nullptr, 0x6C8720,
                reinterpret_cast<void*>(&rec_genPlate));
        addSink("_ZN18CCustomCarPlateMgr10SetupClumpEP7RpClumpPch",
                nullptr, 0x6C892C,
                reinterpret_cast<void*>(&rec_setupClump));
        break;
    case kSetCompFlags:
        addSink("_Z20RwFrameForAllObjectsP7RwFramePFP8RwObjectS2_PvES3_",
                nullptr, 0x2703BC,
                reinterpret_cast<void*>(&rec_frameForAll));
        break;
    }
    for (const SinkDef& sd : sinks) {
        int found[2] = {0, 0};
        // Orig: nama polos; slot wajib menunjuk target
        // ledger sink (bila alamat diketahui).
        for (void** slot : findGotSlots(g_claimFn[0],
                                        sd.origName)) {
            ++found[0];
            if (sd.origAddr &&
                *slot != reinterpret_cast<void*>(
                             g_origBase + sd.origAddr))
                ok = false;
            bool dup = false;
            for (auto& p : s.patches)
                if (p.slot == slot) dup = true;
            if (dup) continue;
            s.patches.emplace_back();
            if (!s.patches.back().apply(slot, sd.rec))
                ok = false;
        }
        const char* revBase = sd.revName ? sd.revName
                                         : sd.origName;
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
        if (found[0] < 1 || found[1] < 1) ok = false;
        c.check(found[0] >= 1 && found[1] >= 1,
                (std::string("batch_small slot GOT sink ") +
                 sd.origName)
                    .c_str());
    }
    c.check(ok, "batch_small GOT patch");
    return ok;
}

void restoreGlobals() {
    for (auto& g : g_globals)
        for (int side = 0; side < 2; ++side)
            if (!g.saved[side].empty())
                std::memcpy(g.storage[side],
                            g.saved[side].data(), g.size);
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
            tag + " log beda @" + num((long long)i) +
            " orig=" +
            (i < logs[0].size() ? logs[0][i] : "<habis>") +
            " rev=" +
            (i < logs[1].size() ? logs[1][i] : "<habis>");
        c.check(false, msg.c_str());
        return;
    }
    std::string joined;
    for (const std::string& line : logs[0]) joined += line + "\n";
    for (const std::string& w : want) {
        if (joined.find(w) == std::string::npos) {
            c.check(false,
                    (tag + " model hilang: " + w).c_str());
            return;
        }
    }
    for (const std::string& w : absent) {
        if (joined.find(w) != std::string::npos) {
            c.check(false,
                    (tag + " model absen dilanggar: " + w)
                        .c_str());
            return;
        }
    }
    c.check(true, tag.c_str());
}

// ------------------------------------------------------------ trap
sigjmp_buf g_trapJmp;
volatile sig_atomic_t g_trapArmed = 0;
void* volatile g_trapAddr = nullptr;
void trapHandler(int, siginfo_t* info, void*) {
    if (g_trapArmed) {
        g_trapAddr = info ? info->si_addr : nullptr;
        g_trapArmed = 0;
        siglongjmp(g_trapJmp, 1);
    }
    std::signal(SIGTRAP, SIG_DFL);
    std::raise(SIGTRAP);
}
// Panggil fn(thisPtr) di bawah handler SIGTRAP;
// kembalikan true bila trap di alamat fn persis.
bool callTrap(void* fn, void* thisPtr) {
    struct sigaction sa {};
    sa.sa_sigaction = &trapHandler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_SIGINFO;
    struct sigaction old {};
    if (sigaction(SIGTRAP, &sa, &old) != 0) return false;
    g_trapAddr = nullptr;
    bool trapped = false;
    if (sigsetjmp(g_trapJmp, 1) == 0) {
        g_trapArmed = 1;
        using Fn = void (*)(void*);
        reinterpret_cast<Fn>(fn)(thisPtr);
        g_trapArmed = 0;
    } else {
        trapped = true;
    }
    sigaction(SIGTRAP, &old, nullptr);
    return trapped && g_trapAddr == fn;
}

void runTrap(dt::Ctx& c) {
    // Opcode kedua sisi wajib brk #1 (setup eksplisit).
    for (int side = 0; side < 2; ++side) {
        uint32_t word;
        std::memcpy(&word, g_claimFn[side], 4);
        c.check(word == 0xD4200020u,
                (std::string(g_claim->mangled) +
                 " opcode brk sisi " + num(side))
                    .c_str());
    }
    auto invoke = [&](int side, void* thisPtr,
                      const char* label) {
        std::string before = normHash(g_obj[side], kObjSize);
        bool ok = callTrap(g_claimFn[side], thisPtr);
        std::string after = normHash(g_obj[side], kObjSize);
        out(std::string("trap(") + label +
            ",si=CLAIMFN,objUtuh=" +
            (before == after ? "1" : "0") + "," + snap() +
            ")");
        if (!ok) out("trap-gagal");
    };
    script(c, {"trap(objA,si=CLAIMFN,objUtuh=1",
               "trap(null,si=CLAIMFN,objUtuh=1",
               "trap(objB,si=CLAIMFN,objUtuh=1"},
           {"trap-gagal", "asing"}, "trap dasar",
           [&](int side) {
               invoke(side, g_obj[side], "objA");
               invoke(side, nullptr, "null");
               fillPattern(g_obj[side], kObjSize, 7);
               invoke(side, g_obj[side], "objB");
               dumpState();
           });
}

void runScripts(dt::Ctx& c) {
    if (g_claim->kind == kTrap) {
        runTrap(c);
        return;
    }
    auto invoke = [&](int side) {
        (void)side;
        invokeClaim();
        dumpState();
    };
    // Dasar dua kali + mutasi/reentransi generik.
    script(c, {"state sinks="}, {"asing"}, "dasar dua kali",
           [&](int side) {
               invoke(side);
               invoke(side);
           });
    for (int mode : {1, 2, 3}) {
        script(c,
               {"mutasi(mode=" + num(mode) + ")"},
               {"asing"},
               mode == 1 ? "mutasi fabrikasi"
                         : mode == 2 ? "reentransi"
                                     : "mutasi preset",
               [&](int side) {
                   g_pre.mutateMode = mode;
                   invoke(side);
                   invoke(side);
               });
    }
    unsigned char* obj = nullptr;
    switch (g_claim->kind) {
    case kBareDelete:
        script(c, {"deleteSink[sink](depth=1,a=OBJ+0,",
                   "deleteSink=2"},
               {"dtorSink", "asing"}, "bare delete dua kali",
               [&](int side) {
                   invoke(side);
                   invoke(side);
               });
        break;
    case kD036:
        script(c, {"dtorSink[sink](depth=1,a=OBJ+0,",
                   "deleteSink[sink](depth=1,a=OBJ+0,",
                   "dtorSink=2", "deleteSink=2"},
               {"asing"}, "dtor lalu delete",
               [&](int side) {
                   invoke(side);
                   invoke(side);
               });
        break;
    case kAnimBuilding:
        // Indeks pool lain (this di slot 0 / slot 5,
        // firstFree sudah lebih kecil).
        script(c, {"entityDtorSink=2"}, {"asing"},
               "pool indeks lain",
               [&](int side) {
                   obj = g_obj[side];
                   fieldAt<void*>(g_aux[side][0], 0) = obj;
                   fieldAt<int32_t>(g_aux[side][0], 0x14) = 0;
                   invoke(side);
                   fieldAt<void*>(g_aux[side][0], 0) =
                       obj - 5 * 0x60;
                   fieldAt<int32_t>(g_aux[side][0], 0x14) = 9;
                   g_aux[side][1][5] = 0x01;
                   invoke(side);
               });
        break;
    case kPedModel:
        script(c, {"colModelDtorSink[sink](depth=1,a=AUX0+0,",
                   "colModelDeleteSink[sink](depth=1,a=AUX0+0,",
                   "deleteSink=1"},
               {"asing"}, "colmodel ada",
               [&](int side) { invoke(side); });
        script(c, {"deleteSink=1"},
               {"colModelDtorSink", "asing"},
               "colmodel null",
               [&](int side) {
                   fieldAt<void*>(g_obj[side], 0x60) = nullptr;
                   invoke(side);
               });
        break;
    case kAnimStatic:
        script(c, {"freeSink[sink](depth=1,a=AUX0+0,",
                   "deleteSink=1"},
               {"asing"}, "sequence ada",
               [&](int side) { invoke(side); });
        script(c, {"deleteSink=1"}, {"freeSink", "asing"},
               "sequence null",
               [&](int side) {
                   fieldAt<void*>(g_obj[side], 0x10) = nullptr;
                   invoke(side);
               });
        break;
    case kAnimAssoc:
        script(c, {"freeAlignSink[sink](depth=1,a=AUX0+0,",
                   "removeAnimBlockRefSink[sink](depth=1,a=7,",
                   "deleteSink=1"},
               {"asing"}, "penuh",
               [&](int side) { invoke(side); });
        script(c, {"deleteSink=1"},
               {"freeAlignSink", "removeAnimBlockRefSink",
                "asing"},
               "null dan bit6 mati",
               [&](int side) {
                   fieldAt<void*>(g_obj[side], 0x20) = nullptr;
                   fieldAt<void*>(g_obj[side], 0x8) = nullptr;
                   fieldAt<void*>(g_obj[side], 0x10) = nullptr;
                   g_obj[side][0x47] = 0xBF;
                   invoke(side);
               });
        script(c, {"removeAnimBlockRefSink[sink](depth=1,a=-3,"},
               {"freeAlignSink", "asing"},
               "prev saja id negatif",
               [&](int side) {
                   fieldAt<void*>(g_obj[side], 0x20) = nullptr;
                   fieldAt<void*>(g_obj[side], 0x8) = nullptr;
                   fieldAt<int32_t>(g_aux[side][3], 0x14) = -3;
                   invoke(side);
               });
        break;
    case kProstitute:
        script(c, {"findPlayerPedSink[sink](depth=1,a=-1,ret=AUX0+0,",
                   "cleanUpOldRefSink[sink](depth=1,a=AUX2+0,b=AUX1+200,",
                   "taskComplexDtorSink=1", "deleteSink=1"},
               {"asing"}, "ped ada ref ada",
               [&](int side) { invoke(side); });
        script(c, {"findPlayerPedSink[sink](depth=1,a=-1,ret=NULL,",
                   "taskComplexDtorSink=1"},
               {"cleanUpOldRefSink", "asing"}, "ped null",
               [&](int side) {
                   g_pre.findPedRet = -1;
                   invoke(side);
               });
        script(c, {"taskComplexDtorSink=1"},
               {"cleanUpOldRefSink", "asing"}, "ref null",
               [&](int side) {
                   fieldAt<void*>(g_aux[side][1], 0xc8) =
                       nullptr;
                   g_obj[side][0x3c] = 0xFF;
                   g_obj[side][0x3d] = 0x00;
                   invoke(side);
               });
        break;
    case kColInit:
        script(c, {"newArrSink[sink](depth=1,size=1200,ret=AUX0+0,",
                   "colStoreInitialiseSink=1"},
               {"asing"}, "init",
               [&](int side) { invoke(side); });
        break;
    case kColShutdown:
        script(c, {"deleteArrSink[sink](depth=1,a=AUX0+0,",
                   "colStoreShutdownSink=1"},
               {"removeTriPlanesSink", "asing"},
               "list kosong",
               [&](int side) { invoke(side); });
        script(c, {"removeTriPlanesSink=2",
                   "deleteArrSink=1"},
               {"asing"}, "list dua node",
               [&](int side) {
                   unsigned char* cache =
                       reinterpret_cast<unsigned char*>(
                           g_globals[0].storage[side]);
                   // node aux1 -> node aux2 -> sentinel
                   fieldAt<void*>(cache, 0x20) = g_aux[side][1];
                   fieldAt<void*>(g_aux[side][1], 0) =
                       g_aux[side][3];
                   fieldAt<void*>(g_aux[side][1], 8) =
                       g_aux[side][2];
                   fieldAt<void*>(g_aux[side][2], 0) = nullptr;
                   fieldAt<void*>(g_aux[side][2], 8) = cache;
                   invoke(side);
                   // satu node data ada, array null
                   fieldAt<void*>(cache, 0x20) = g_aux[side][1];
                   fieldAt<void*>(g_aux[side][1], 8) = cache;
                   fieldAt<void*>(cache, 0x60) = nullptr;
                   invoke(side);
               });
        break;
    case kLoadAll:
        script(c, {"isCacheLoadingSink[sink](depth=1,ret=0,",
                   "requestModelSink=3", "loadAllRequestedSink=3",
                   "removeModelSink=3"},
               {"cacheLoadColSink", "asing"}, "loop flags",
               [&](int side) { invoke(side); });
        script(c, {"isCacheLoadingSink[sink](depth=1,ret=1,",
                   "cacheLoadColSink=1"},
               {"requestModelSink", "asing"}, "cache loading",
               [&](int side) {
                   g_pre.cacheLoading[0] = 1;
                   invoke(side);
               });
        script(c, {"requestModelSink=0"},
               {"cacheLoadColSink", "asing"}, "semua skip",
               [&](int side) {
                   std::memset(g_aux[side][1], 0xFF, 0x100);
                   invoke(side);
               });
        break;
    case kSetAtomicCB: {
        const int types[] = {4, 5, 6, 7, 8, 3, 0, -1};
        script(c,
               {"cb=CB:_ZN17CVehicleModelInfo30SetAtomicRendererCB_BigVehicleEP8RpAtomicPv,data=NULL",
                "cb=CB:_ZN17CVehicleModelInfo24SetAtomicRendererCB_BoatEP8RpAtomicPv,data=AUX0+0",
                "cb=CB:_ZN17CVehicleModelInfo25SetAtomicRendererCB_TrainEP8RpAtomicPv,data=NULL",
                "cb=CB:_ZN17CVehicleModelInfo28SetAtomicRendererCB_RealHeliEP8RpAtomicPv,data=AUX0+0",
                "cb=CB:_ZN17CVehicleModelInfo19SetAtomicRendererCBEP8RpAtomicPv,data=AUX0+0",
                "rpClumpForAllAtomicsSink=8"},
               {"asing"}, "semua type",
               [&](int side) {
                   for (int t : types) {
                       fieldAt<int32_t>(g_obj[side], 0x6c) = t;
                       invokeClaim();
                   }
                   dumpState();
               });
        script(c, {"rpClumpForAllAtomicsSink[sink](depth=1,clump=NULL,"},
               {"asing"}, "clump null",
               [&](int side) {
                   fieldAt<void*>(g_obj[side], 0x40) = nullptr;
                   invoke(side);
               });
        break;
    }
    case kSetPlate:
        script(c,
               {"generatePlateTextSink[sink](depth=1,size=8,buf=DEFAULT,",
                "setupClumpSink[sink](depth=1,clump=AUX0+0,buf=PLATE42,design=255,ret=AUX1+0,"},
               {"asing"}, "plate hasil ada",
               [&](int side) { invoke(side); });
        script(c, {"setupClumpSink[sink](depth=1,clump=AUX0+0,buf=PLATE42,design=255,ret=NULL,"},
               {"asing"}, "plate hasil null clump null",
               [&](int side) {
                   g_pre.setupClumpRet = -1;
                   fieldAt<void*>(g_obj[side], 0x40) = nullptr;
                   invoke(side);
               });
        break;
    case kSetCompFlags: {
        // Kombinasi bit: semua bit pemicu + handling
        // bit0/bit31 menyala/mati.
        script(c, {"rwFrameForAllObjectsSink=5",
                   "flags=00000080", "flags=00000400",
                   "flags=00002000", "flags=00000010",
                   "flags=00000020"},
               {"asing"}, "bit penuh handling nol",
               [&](int side) {
                   g_argFlags = 0x1000 | 0x400000 | 0x40000 |
                                0x80 | 0x100 | 0x8000;
                   invoke(side);
               });
        script(c, {"rwFrameForAllObjectsSink=3",
                   "flags=00000004", "flags=00000100",
                   "flags=00000040"},
               {"flags=00000020", "asing"},
               "bit bawah saja",
               [&](int side) {
                   g_argFlags = 0x20 | 0x2000 | 0x400;
                   invoke(side);
               });
        script(c, {"rwFrameForAllObjectsSink=2",
                   "flags=00000008", "flags=00000200"},
               {"asing"}, "bit 6 dan 14",
               [&](int side) {
                   g_argFlags = 0x40 | 0x4000;
                   invoke(side);
               });
        script(c, {"rwFrameForAllObjectsSink=1",
                   "flags=00000020"},
               {"flags=00000010", "asing"},
               "handling bit0 menyala",
               [&](int side) {
                   fieldAt<uint32_t>(
                       reinterpret_cast<unsigned char*>(
                           g_globals[0].storage[side]),
                       2 * 0xE0 + 0xE0) = 1;
                   g_argFlags = 0x100 | 0x20;
                   invoke(side);
               });
        script(c, {"rwFrameForAllObjectsSink=1",
                   "flags=00008000"},
               {"asing"}, "handling bit31 menyala",
               [&](int side) {
                   fieldAt<uint32_t>(
                       reinterpret_cast<unsigned char*>(
                           g_globals[0].storage[side]),
                       2 * 0xE0 + 0xE0) = 0x80000000u;
                   g_argFlags = 0x8000;
                   invoke(side);
               });
        script(c, {"state sinks=0"}, {"rwFrameForAllObjectsSink[sink]", "asing"},
               "flags nol",
               [&](int side) {
                   g_argFlags = 0;
                   invoke(side);
               });
        break;
    }
    default:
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
        c.check(false, "batch_small klaim tak dikenal");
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

} // namespace batch_small

DT_TEST(batch_small, bs_menu_screen_d0, "_ZN10MenuScreenD0Ev") {
    batch_small::runClaim(c, "_ZN10MenuScreenD0Ev", 0x35390C);
}
DT_TEST(batch_small, bs_cwidget_d0, "_ZN7CWidgetD0Ev") {
    batch_small::runClaim(c, "_ZN7CWidgetD0Ev", 0x371EF4);
}
DT_TEST(batch_small, bs_fxinfo_d0, "_ZN8FxInfo_cD0Ev") {
    batch_small::runClaim(c, "_ZN8FxInfo_cD0Ev", 0x439BA4);
}
DT_TEST(batch_small, bs_fxinterp_d0, "_ZN14FxInterpInfo_cD0Ev") {
    batch_small::runClaim(c, "_ZN14FxInterpInfo_cD0Ev", 0x43CE54);
}
DT_TEST(batch_small, bs_fxprim_d0, "_ZN8FxPrim_cD0Ev") {
    batch_small::runClaim(c, "_ZN8FxPrim_cD0Ev", 0x43EC0C);
}
DT_TEST(batch_small, bs_cevent_d0, "_ZN6CEventD0Ev") {
    batch_small::runClaim(c, "_ZN6CEventD0Ev", 0x441320);
}
DT_TEST(batch_small, bs_cevent_editable_d0, "_ZN22CEventEditableResponseD0Ev") {
    batch_small::runClaim(c, "_ZN22CEventEditableResponseD0Ev", 0x44222C);
}
DT_TEST(batch_small, bs_cevent_acquaintance_d0, "_ZN21CEventAcquaintancePedD0Ev") {
    batch_small::runClaim(c, "_ZN21CEventAcquaintancePedD0Ev", 0x448160);
}
DT_TEST(batch_small, bs_cevent_vehicle_damage_d0, "_ZN19CEventVehicleDamageD0Ev") {
    batch_small::runClaim(c, "_ZN19CEventVehicleDamageD0Ev", 0x44AE08);
}
DT_TEST(batch_small, bs_cevent_player_command_d0, "_ZN26CEventPlayerCommandToGroupD0Ev") {
    batch_small::runClaim(c, "_ZN26CEventPlayerCommandToGroupD0Ev", 0x44BDA4);
}
DT_TEST(batch_small, bs_cbase_model_info_d0, "_ZN14CBaseModelInfoD0Ev") {
    batch_small::runClaim(c, "_ZN14CBaseModelInfoD0Ev", 0x45B710);
}
DT_TEST(batch_small, bs_cped_attractor_d0, "_ZN13CPedAttractorD0Ev") {
    batch_small::runClaim(c, "_ZN13CPedAttractorD0Ev", 0x5A4E64);
}
DT_TEST(batch_small, bs_ctask_d0, "_ZN5CTaskD0Ev") {
    batch_small::runClaim(c, "_ZN5CTaskD0Ev", 0x5D734C);
}
DT_TEST(batch_small, bs_ctask_complex_d0, "_ZN12CTaskComplexD0Ev") {
    batch_small::runClaim(c, "_ZN12CTaskComplexD0Ev", 0x5D755C);
}
DT_TEST(batch_small, bs_ctask_simple_anim_d0, "_ZN15CTaskSimpleAnimD0Ev") {
    batch_small::runClaim(c, "_ZN15CTaskSimpleAnimD0Ev", 0x5D75F0);
}
DT_TEST(batch_small, bs_ctask_complex_wander_d0, "_ZN18CTaskComplexWanderD0Ev") {
    batch_small::runClaim(c, "_ZN18CTaskComplexWanderD0Ev", 0x636C64);
}
DT_TEST(batch_small, bs_ctask_complex_partner_d0, "_ZN19CTaskComplexPartnerD0Ev") {
    batch_small::runClaim(c, "_ZN19CTaskComplexPartnerD0Ev", 0x64F1B0);
}
DT_TEST(batch_small, bs_ctask_allocator_d0, "_ZN14CTaskAllocatorD0Ev") {
    batch_small::runClaim(c, "_ZN14CTaskAllocatorD0Ev", 0x66AD1C);
}
DT_TEST(batch_small, bs_catomic_model_info_d0, "_ZN16CAtomicModelInfoD0Ev") {
    batch_small::runClaim(c, "_ZN16CAtomicModelInfoD0Ev", 0x45B374);
}
DT_TEST(batch_small, bs_cdamage_atomic_model_info_d0, "_ZN22CDamageAtomicModelInfoD0Ev") {
    batch_small::runClaim(c, "_ZN22CDamageAtomicModelInfoD0Ev", 0x45B3B4);
}
DT_TEST(batch_small, bs_cclump_model_info_d0, "_ZN15CClumpModelInfoD0Ev") {
    batch_small::runClaim(c, "_ZN15CClumpModelInfoD0Ev", 0x45BF48);
}
DT_TEST(batch_small, bs_clod_atomic_model_info_d0, "_ZN19CLodAtomicModelInfoD0Ev") {
    batch_small::runClaim(c, "_ZN19CLodAtomicModelInfoD0Ev", 0x45BF70);
}
DT_TEST(batch_small, bs_ctime_model_info_d0, "_ZN14CTimeModelInfoD0Ev") {
    batch_small::runClaim(c, "_ZN14CTimeModelInfoD0Ev", 0x45D1A0);
}
DT_TEST(batch_small, bs_clod_time_model_info_d0, "_ZN17CLodTimeModelInfoD0Ev") {
    batch_small::runClaim(c, "_ZN17CLodTimeModelInfoD0Ev", 0x45D1B4);
}
DT_TEST(batch_small, bs_cvehicle_model_info_d0, "_ZN17CVehicleModelInfoD0Ev") {
    batch_small::runClaim(c, "_ZN17CVehicleModelInfoD0Ev", 0x460B2C);
}
DT_TEST(batch_small, bs_cweapon_model_info_d0, "_ZN16CWeaponModelInfoD0Ev") {
    batch_small::runClaim(c, "_ZN16CWeaponModelInfoD0Ev", 0x460C1C);
}
DT_TEST(batch_small, bs_game_screen_d0, "_ZN10GameScreenD0Ev") {
    batch_small::runClaim(c, "_ZN10GameScreenD0Ev", 0x36353C);
}
DT_TEST(batch_small, bs_radio_selection_d0, "_ZN11AudioScreen14RadioSelectionD0Ev") {
    batch_small::runClaim(c, "_ZN11AudioScreen14RadioSelectionD0Ev", 0x363CC4);
}
DT_TEST(batch_small, bs_brief_screen_d0, "_ZN11BriefScreenD0Ev") {
    batch_small::runClaim(c, "_ZN11BriefScreenD0Ev", 0x365AB4);
}
DT_TEST(batch_small, bs_start_game_screen_d0, "_ZN15StartGameScreenD0Ev") {
    batch_small::runClaim(c, "_ZN15StartGameScreenD0Ev", 0x36611C);
}
DT_TEST(batch_small, bs_save_select_screen_d0, "_ZN16SaveSelectScreenD0Ev") {
    batch_small::runClaim(c, "_ZN16SaveSelectScreenD0Ev", 0x36627C);
}
DT_TEST(batch_small, bs_ccivilian_ped_d0, "_ZN12CCivilianPedD0Ev") {
    batch_small::runClaim(c, "_ZN12CCivilianPedD0Ev", 0x593FA0);
}
DT_TEST(batch_small, bs_cdummy_ped_d0, "_ZN9CDummyPedD0Ev") {
    batch_small::runClaim(c, "_ZN9CDummyPedD0Ev", 0x594950);
}
DT_TEST(batch_small, bs_canimated_building_d0, "_ZN17CAnimatedBuildingD0Ev") {
    batch_small::runClaim(c, "_ZN17CAnimatedBuildingD0Ev", 0x33ACB0);
}
DT_TEST(batch_small, bs_cped_model_info_d0, "_ZN13CPedModelInfoD0Ev") {
    batch_small::runClaim(c, "_ZN13CPedModelInfoD0Ev", 0x45DCE4);
}
DT_TEST(batch_small, bs_canim_static_assoc_d0, "_ZN27CAnimBlendStaticAssociationD0Ev") {
    batch_small::runClaim(c, "_ZN27CAnimBlendStaticAssociationD0Ev", 0x4618D4);
}
DT_TEST(batch_small, bs_canim_assoc_d0, "_ZN21CAnimBlendAssociationD0Ev") {
    batch_small::runClaim(c, "_ZN21CAnimBlendAssociationD0Ev", 0x461EBC);
}
DT_TEST(batch_small, bs_ctask_prostitute_d0, "_ZN29CTaskComplexProstituteSolicitD0Ev") {
    batch_small::runClaim(c, "_ZN29CTaskComplexProstituteSolicitD0Ev", 0x62FB58);
}
DT_TEST(batch_small, bs_ccollision_init, "_ZN10CCollision4InitEv") {
    batch_small::runClaim(c, "_ZN10CCollision4InitEv", 0x39C2C0);
}
DT_TEST(batch_small, bs_ccollision_shutdown, "_ZN10CCollision8ShutdownEv") {
    batch_small::runClaim(c, "_ZN10CCollision8ShutdownEv", 0x39C374);
}
DT_TEST(batch_small, bs_cstore_load_all_bounding, "_ZN9CColStore20LoadAllBoundingBoxesEv") {
    batch_small::runClaim(c, "_ZN9CColStore20LoadAllBoundingBoxesEv", 0x3A6480);
}
DT_TEST(batch_small, bs_cvehicle_set_atomic_cb, "_ZN17CVehicleModelInfo24SetAtomicRenderCallbacksEv") {
    batch_small::runClaim(c, "_ZN17CVehicleModelInfo24SetAtomicRenderCallbacksEv", 0x45E2A8);
}
DT_TEST(batch_small, bs_cvehicle_set_plate, "_ZN17CVehicleModelInfo17SetCarCustomPlateEv") {
    batch_small::runClaim(c, "_ZN17CVehicleModelInfo17SetCarCustomPlateEv", 0x45EC44);
}
DT_TEST(batch_small, bs_cvehicle_set_comp_flags, "_ZN17CVehicleModelInfo24SetVehicleComponentFlagsEP7RwFramej") {
    batch_small::runClaim(c, "_ZN17CVehicleModelInfo24SetVehicleComponentFlagsEP7RwFramej", 0x45F9E8);
}
