// Differential A/B wave 60: upgrade parsial gelombang 30 --
// cluster callback Vehicle sisa (9 simbol, 780 byte:
// DisableMatFx/SetVehicleAtomicVisibilityCB x2/
// RemoveUpgradeCB/FindUpgradeCB/RemoveObjectsCB x2/
// FindReplacementUpgradeCB/RemoveAllUpgradesCB).
// HEAD cbf8f69 (wave59), verified 12.636/18.265.
//
// Asal parsial: proposals/pedvehicle/10-groups-scanners.md
// memberi kesembilan simbol ini kelas parsial (B) (plugin
// RpMatFX/visibility pada atomic/material/frame RW hidup).
// Alasan itu gugur dengan perekam GOT pola wave37-59: 11
// sink diganti perekam preset/queue lewat slot GOT di kedua
// DSO (kandidat nama mangled ledger + awalan "rev_" untuk
// sisi rev; semua slot yang ditemukan dipatch). Setup per
// case hanya mematch sink mask case itu, jadi slot yang
// hilang hanya menggagalkan case terkait. Tidak ada atomic/
// frame/clump/material hidup: semua yang disentuh badan
// adalah log perekam + storage fabrikasi (atomic/other
// 0x80 dengan type/flags/parent/clump, frame/frame2, clump,
// material, info/info2 dengan m_flags +0x2C, record assoc
// {upgrade,found}, int data RemoveObjects). Callback self
// yang diteruskan ke sink traversal RwFrameForAllObjects/
// RwFrameForAllChildren TIDAK dijalankan perekam: identitas
// overload RwObject/RwFrame-nya terbukti dari label alamat
// pair kedua sisi pada argumen perekam, sama seperti
// RpClumpForAllAtomics wave59. Ini dispatch frame Vehicle
// dua panggilan tak-bersyarat + return frame, bukan
// traversal Clump/Ped yang ditolak wave39-59 (tidak ada
// Fill/Find/GetFrame*, tidak ada rekursi badan sendiri yang
// diklaim dari gate). Semantik perekam dinyatakan eksplisit:
// GetAtomicId/GetModelInfoIndex/GetFrameHierarchyId
// mengembalikan queue preset, GetModelInfo mengembalikan
// pilihan queue null/INFO/INFO2 (flags-nya dibaca badan
// sungguhan dari fabrikasi), perekam lain hanya mencatat +
// mengembalikan argumennya. Perilaku di seberang sink
// (plugin MatFX/visibility, destroy/remove RW sungguhan,
// traversal frame sungguhan, RemoveRef sungguhan) bukan
// badan fungsi-fungsi ini dan tidak diklaim; model-check
// hadir+absen per skrip memastikan kedua sisi yang
// sama-sama no-op/gagal seeding tidak lulus diam-diam.
//
// Ditolak: seluruh daftar hindari wave39-59 tetap:
// CCheat, NVEvent, RwIm2D/CFont, jpeg, deflate,
// png_image, mpg123, OpenAL/OAL, NvAPK, RQ,
// CdStream/CStreaming, EmuRenderTarget/barstate/
// ImplShader/EmuShader, InteriorShop/BreakObject/
// clouds/fluff, Rs*/skeleton, baintogl, RQES2,
// CGlass/C3dMarkers/CMirrors, im3dpipe, callback
// traversal Clump/Ped (termasuk sisa Models
// CClumpModelInfo Fill/Find/GetFrame*/SetAtomicPipeCB/
// SetHierarchyForSkinAtomic + CPedModelInfo), CustomBuilding,
// RwRenderState, OpenGLLights, CShadowCamera/
// RealTimeShadow/specialfx, TextureDatabaseRuntime,
// PlantMgr/PostEffects/WaterLevel, Grass, CarPlate,
// CFileLoader, CAEAudioHardware, p2core, ProcObjects,
// MP3Bank, AEStream, ColStore/IplStore, Shopping, D0
// (termasuk CHID/Models D0), CRope, CCollision,
// CAEPedSpeech, Interior_c/Group, CPlayerInfo,
// Fire/Projectile/Coronas/InteriorOffice, Events/Main/
// Entity/Renderer/World, HandObject/PedModelInfo/
// ClumpLoad/Roadsign/MobileMenu, nested Init, loader
// Init_overlay, sisa CObject/CCarCtrl/CCamera/CCam/
// CVehicleModelInfo/Models besar, LoadPathSplines,
// CWeapon/CShadows/CPhysical/CAEVehicleAudioEntity mahal.
// Di subsistem Vehicle yang sama juga ditolak:
// CopyObjectsCB 100 (proposal tidak-bisa: gpClumpToAddTo
// file-static _ZL14gpClumpToAddTo tak bisa di-seed lewat
// GOT dan store setter-nya belum ada di Vehicle.cpp rev,
// jadi nilai global kedua sisi tak terkendali -- klaimnya
// akan parsial), DestroyVehicleAndDriverAndPassengers 196
// (delete + RegisterKill live), IsOnScreen 148 (seed
// Scene kamera), MarkSurroundingEntitiesForCollisionWithTrain
// 844, __cxx_global_array_dtor.
// Pembanding termurah dinilai ulang dari ledger: subset
// 8 simbol terkecil per class (>=8 sisa, tanpa D0, di luar
// daftar hindari) berikutnya tetap CAERadioTrackManager
// 8/5.212 yang badannya besar per simbol -- semua class
// di antaranya daftar hindari (CPostEffects 440,
// CClumpModelInfo 576, CAEAudioHardware 752, CStreaming
// 760, CFileLoader 924, CWaterLevel 960, CObject 1.028,
// CPlayerInfo 1.064, CEntity 1.180, InteriorGroup_c
// 1.240, Interior_c 1.280, CVehicleModelInfo 1.296,
// OALSource 1.324, CGlass 1.376, CRenderer 1.432,
// CEventHandler 1.612, CWorld 1.720, EmuShader 1.764,
// CWeapon 1.880, CCollision 2.108, CCarCtrl 2.380,
// TextureDatabaseRuntime 2.484, CPlantMgr 2.524,
// CShadowCamera 2.552, CAEPedSpeech 2.940, C3dMarkers
// 3.048, CShadows 3.428, CPhysical 4.180,
// CAEVehicleAudioEntity 4.288, CCamera 4.568, CCam
// 9.636, CClouds 10.488). Preseden wave50/59 menggabungan
// cluster kecil satu slice: di slice pedvehicle/10,
// callback Vehicle non-D0 termurah di luar yang ditolak
// di atas adalah cluster ini 9/780
// (40+72+72+72+76+80+84+140+144), jauh di bawah
// CAERadioTrackManager.
//
// Klaim file ini: 9 simbol, 9 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger +
// status-overrides.csv + seluruh native/tests/*.cpp
// dengan regex gen_includes.py saat file ini ditulis:
// sisa belum-terklaim 1.770 baris / 1.746 nama unik,
// klaim qualified hanya menutup baris alamatnya;
// sesudah file ini 1.761 baris / 1.737 nama), dipanggil
// literal di body case-nya pada cabang pembentuk
// badannya:
//   w60_disable_matfx    DisableMatFx 0x673B6C
//   w60_vis_object       SetVehicleAtomicVisibilityCB
//                          (RwObject*) 0x6AC20C
//   w60_vis_frame        SetVehicleAtomicVisibilityCB
//                          (RwFrame*) 0x6AC258
//   w60_remove_upgrade   RemoveUpgradeCB 0x6B0CC8
//   w60_find_upgrade     FindUpgradeCB 0x6B0D54
//   w60_remove_obj       RemoveObjectsCB(RwObject*)
//                          0x6B0DA4
//   w60_remove_frame     RemoveObjectsCB(RwFrame*)
//                          0x6B0E34
//   w60_find_replacement FindReplacementUpgradeCB
//                          0x6B0EE0
//   w60_remove_all       RemoveAllUpgradesCB 0x6B0F34
//
// Cakupan cabang:
// - DisableMatFx: RpMatFXMaterialSetEffects(material,0)
//   selalu, data diabaikan (null/pointer), ret material;
//   dua material fabrikasi.
// - Visibility object: id&3==0 -> ret tanpa panggilan
//   kedua, flags byte utuh; id&3==data -> flags=4;
//   id&3!=data -> flags=0 (byte penuh ditimpa); id
//   berbit 0x800 tetap jalur yang sama.
// - Visibility frame: RwFrameForAllObjects(frame,
//   overload RwObject, data) lalu RwFrameForAllChildren(
//   frame, overload RwFrame, data), ret frame; dua
//   frame/data (nilai kecil + pointer assoc).
// - RemoveUpgrade: id tanpa 0x800 -> tanpa GetModelInfo;
//   flags info bit 0x100 -> spare; indeks upgrade
//   (flags>>10)&0x1F != data -> spare; cocok ->
//   GetModelInfo kedua, RpClumpRemoveAtomic(clump,
//   atomic), RpAtomicDestroy, RwFrameDestroy(parent),
//   RemoveRef hanya bila model kedua non-null, ret
//   atomic yang sudah dihancurkan.
// - FindUpgrade: id tanpa 0x800 -> tanpa GetModelInfo;
//   (flags&0x7C00)>>10 == assoc.upgrade -> found=atomic,
//   ret null; beda -> found utuh, ret atomic.
// - RemoveObjects object: type!=1 -> tanpa sink, *pData
//   utuh; type 1 -> *pData=id selalu, id berbit 0x800
//   spare; id tanpa bit -> remove+destroy, frame hanya
//   dihancurkan bila hierarchy id 0, RemoveRef hanya
//   bila model non-null, ret object.
// - RemoveObjects frame: ForAllObjects(overload RwObject)
//   + ForAllChildren(overload RwFrame) dengan pData sama,
//   ret frame; pData pointer int + null.
// - FindReplacement: type!=1 / id berbit 0x800 / indeks
//   model -1 -> ret object, found utuh; indeks !=-1 ->
//   found=object, ret null; assoc.upgrade tak dibaca.
// - RemoveAllUpgrades: model null -> tanpa sink; model
//   ada -> remove+destroy+RemoveRef, frame TIDAK
//   dihancurkan, pData diabaikan, ret atomic.
//
// Kalau slot GOT sink wajib mana pun tidak ada di salah
// satu DSO (panggilan langsung / nama slot di luar
// kandidat), setup case terkait gagal eksplisit: klaim
// tidak diturunkan ke bukti state-akhir saja dan simbol
// tetap reversed.
//
// BELUM TERBUKTI: belum di-build/dijalankan di perangkat
// (tugas worker: tulis saja, jangan build/run/commit);
// keberadaan slot GOT ke-11 sink di kedua DSO dan nama
// slot rev-nya belum terverifikasi tanpa run. Integrator:
// regen cases.inc/ledger.inc lewat
// device-test/tools/gen_includes.py. Case yang lulus
// menaikkan tepat simbol daftarnya; tidak ada yang
// verified karena ditulis.
#define _GNU_SOURCE 1
#include "../framework.h"

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>
#include <elf.h>
#include <string>
#include <sys/mman.h>
#include <unistd.h>
#include <vector>

namespace wave60 {

// ---------------------------------------------------- outcome + fake
std::vector<std::string> g_out;
void out(const std::string& s) { g_out.push_back(s); }
std::string num(long long v) { return std::to_string(v); }
std::string hexOff(long long v) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "0x%llx", v);
    return buf;
}
template <typename T> T rd(const void* p, size_t off) {
    T v;
    std::memcpy(&v, static_cast<const char*>(p) + off, sizeof v);
    return v;
}
template <typename T> void wr(void* p, size_t off, T v) {
    std::memcpy(static_cast<char*>(p) + off, &v, sizeof v);
}

enum {
    kObjType = 0x00,   // RwObject::type
    kObjFlags = 0x02,  // RwObject::flags
    kObjParent = 0x08, // RwObject::parent (frame atomic)
    kAtomicClump = 0x58, // RpAtomic::clump
    kInfoFlags = 0x2C,   // CBaseModelInfo::m_flags (uint16)
    kAssocUpgrade = 0x00, // record {int32 upgrade, void* found}
    kAssocFound = 0x08,
};

struct Fixture {
    alignas(16) unsigned char atomic[0x80];
    alignas(16) unsigned char other[0x80];
    alignas(16) unsigned char frame[0xC8];
    alignas(16) unsigned char frame2[0xC8];
    alignas(16) unsigned char clump[0x40];
    alignas(16) unsigned char material[0x28];
    alignas(16) unsigned char info[0x58];
    alignas(16) unsigned char info2[0x58];
    alignas(16) unsigned char assoc[0x10];
    int32_t dataInt = 0;
};
Fixture g_fix[2];
int g_side = 0;

std::string tagPtr(const void* p) {
    if (!p) return "null";
    Fixture& F = g_fix[g_side];
    const unsigned char* q = static_cast<const unsigned char*>(p);
    struct Range {
        const unsigned char* base;
        size_t n;
        const char* name;
    };
    const Range ranges[] = {
        {F.atomic, sizeof F.atomic, "ATOMIC"},
        {F.other, sizeof F.other, "OTHER"},
        {F.frame, sizeof F.frame, "FRAME"},
        {F.frame2, sizeof F.frame2, "FRAME2"},
        {F.clump, sizeof F.clump, "CLUMP"},
        {F.material, sizeof F.material, "MATERIAL"},
        {F.info, sizeof F.info, "INFO"},
        {F.info2, sizeof F.info2, "INFO2"},
        {F.assoc, sizeof F.assoc, "ASSOC"},
        {reinterpret_cast<const unsigned char*>(&F.dataInt),
         sizeof F.dataInt, "DATAINT"},
    };
    for (const Range& r : ranges) {
        if (q < r.base || q >= r.base + r.n) continue;
        size_t sub = q - r.base;
        std::string t = r.name;
        if (sub) t += "+" + hexOff((long long)sub);
        return t;
    }
    return "BADPTR";
}
// data callback bisa nilai kecil yang disamarkan pointer
// (indeks upgrade / id&3) atau pointer fabrikasi sungguhan.
std::string tagData(const void* p) {
    uintptr_t v = reinterpret_cast<uintptr_t>(p);
    if (v < 0x1000) return num((long long)v);
    return tagPtr(p);
}

// ------------------------------------------------------- preset sink
struct Queue {
    std::vector<long long> v;
    size_t i = 0;
    bool armed = false;
    void set(std::vector<long long> vals) {
        v = vals;
        i = 0;
        armed = true;
    }
    long long next(long long def, std::string& mark) {
        if (!armed) return def;
        if (i >= v.size()) { mark = ":EMPTY"; return def; }
        return v[i++];
    }
};
struct Preset {
    Queue atomicId;
    Queue model; // 0=null, 1=INFO, 2=INFO2
    Queue modelIndex;
    Queue hierarchy;
};
Preset g_pre;
void resetRun() {
    g_out.clear();
    g_pre = Preset{};
}

using CbFn = void* (*)(void*, void*);
struct Fns {
    CbFn disableMatFx[2];
    CbFn visObject[2];
    CbFn visFrame[2];
    CbFn removeUpgrade[2];
    CbFn findUpgrade[2];
    CbFn removeObject[2];
    CbFn removeFrame[2];
    CbFn findReplacement[2];
    CbFn removeAll[2];
};
Fns* g_fns = nullptr;

std::string tagCb(void* cb) {
    if (!cb) return "null";
    if (!g_fns) return "BADCB";
    struct Named {
        CbFn fn[2];
        const char* name;
    };
    const Named named[] = {
        {{g_fns->visObject[0], g_fns->visObject[1]},
         "SetVehicleAtomicVisibilityCB(RwObject*)"},
        {{g_fns->visFrame[0], g_fns->visFrame[1]},
         "SetVehicleAtomicVisibilityCB(RwFrame*)"},
        {{g_fns->removeObject[0], g_fns->removeObject[1]},
         "RemoveObjectsCB(RwObject*)"},
        {{g_fns->removeFrame[0], g_fns->removeFrame[1]},
         "RemoveObjectsCB(RwFrame*)"},
    };
    for (const Named& n : named)
        if (cb == reinterpret_cast<void*>(n.fn[g_side]))
            return n.name;
    return "BADCB";
}

// ---------------------------------------------------------- perekam
void* rec_MatFxSetEffects(void* material, int32_t effects) {
    out("RpMatFXMaterialSetEffects(" + tagPtr(material) + "," +
        num(effects) + ")");
    return material;
}
int32_t rec_GetAtomicId(void* atomic) {
    std::string mark;
    long long ret = g_pre.atomicId.next(0, mark);
    out("CVisibilityPlugins::GetAtomicId(" + tagPtr(atomic) +
        ")->" + num(ret) + mark);
    return (int32_t)ret;
}
void* rec_GetModelInfo(void* atomic) {
    std::string mark;
    long long pick = g_pre.model.next(0, mark);
    Fixture& F = g_fix[g_side];
    void* ret = pick == 1 ? (void*)F.info
                : pick == 2 ? (void*)F.info2 : nullptr;
    out("CVisibilityPlugins::GetModelInfo(" + tagPtr(atomic) +
        ")->" + tagPtr(ret) + mark);
    return ret;
}
int32_t rec_GetModelInfoIndex(void* atomic) {
    std::string mark;
    long long ret = g_pre.modelIndex.next(-1, mark);
    out("CVisibilityPlugins::GetModelInfoIndex(" +
        tagPtr(atomic) + ")->" + num(ret) + mark);
    return (int32_t)ret;
}
int32_t rec_GetFrameHierarchyId(void* frame) {
    std::string mark;
    long long ret = g_pre.hierarchy.next(0, mark);
    out("CVisibilityPlugins::GetFrameHierarchyId(" +
        tagPtr(frame) + ")->" + num(ret) + mark);
    return (int32_t)ret;
}
void rec_RemoveRef(void* info) {
    out("CBaseModelInfo::RemoveRef(" + tagPtr(info) + ")");
}
void* rec_ClumpRemoveAtomic(void* clump, void* atomic) {
    out("RpClumpRemoveAtomic(" + tagPtr(clump) + "," +
        tagPtr(atomic) + ")");
    return clump;
}
void* rec_AtomicDestroy(void* atomic) {
    out("RpAtomicDestroy(" + tagPtr(atomic) + ")");
    return atomic;
}
void* rec_FrameDestroy(void* frame) {
    out("RwFrameDestroy(" + tagPtr(frame) + ")");
    return frame;
}
void* rec_ForAllObjects(void* frame, void* cb, void* data) {
    out("RwFrameForAllObjects(" + tagPtr(frame) + ",cb=" +
        tagCb(cb) + ",data=" + tagData(data) + ")");
    return frame;
}
void* rec_ForAllChildren(void* frame, void* cb, void* data) {
    out("RwFrameForAllChildren(" + tagPtr(frame) + ",cb=" +
        tagCb(cb) + ",data=" + tagData(data) + ")");
    return frame;
}

void seedBase(int side) {
    g_side = side;
    Fixture& F = g_fix[side];
    std::memset(static_cast<void*>(&F), 0x5A, sizeof F);
    wr<uint8_t>(F.atomic, kObjType, 1);
    wr<uint8_t>(F.atomic, kObjFlags, 0xA5);
    wr<void*>(F.atomic, kObjParent, F.frame);
    wr<void*>(F.atomic, kAtomicClump, F.clump);
    wr<uint8_t>(F.other, kObjType, 1);
    wr<uint8_t>(F.other, kObjFlags, 0x3C);
    wr<void*>(F.other, kObjParent, F.frame2);
    wr<void*>(F.other, kAtomicClump, F.clump);
    wr<uint16_t>(F.info, kInfoFlags, 0);
    wr<uint16_t>(F.info2, kInfoFlags, 0xFFFF);
    wr<int32_t>(F.assoc, kAssocUpgrade, -9);
    wr<void*>(F.assoc, kAssocFound, F.other);
    F.dataInt = -77;
}

// ------------------------------------------------------- GOT perekam
std::vector<void**> findGotSlots(void* fnPtr, const char* name) {
    std::vector<void**> slots;
    Dl_info info{};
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
    uintptr_t ranges[2] = {0, 0};
    size_t sizes[2] = {0, 0};
    uintptr_t symtab = 0, strtab = 0;
    for (const Elf64_Dyn* d = dyn; d->d_tag != DT_NULL; ++d) {
        if (d->d_tag == DT_JMPREL) ranges[0] = base + d->d_un.d_ptr;
        if (d->d_tag == DT_PLTRELSZ) sizes[0] = d->d_un.d_val;
        if (d->d_tag == DT_RELA) ranges[1] = base + d->d_un.d_ptr;
        if (d->d_tag == DT_RELASZ) sizes[1] = d->d_un.d_val;
        if (d->d_tag == DT_SYMTAB) symtab = base + d->d_un.d_ptr;
        if (d->d_tag == DT_STRTAB) strtab = base + d->d_un.d_ptr;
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
                    reinterpret_cast<void**>(base + rel->r_offset));
        }
    }
    return slots;
}

struct GotPatch {
    void** slot = nullptr;
    void* old = nullptr;
    bool ok = false;
    bool apply(void** s, void* value) {
        slot = s;
        long ps = sysconf(_SC_PAGESIZE);
        if (!slot || ps <= 0) return false;
        uintptr_t page =
            reinterpret_cast<uintptr_t>(slot) & ~(uintptr_t)(ps - 1);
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
    ~Sides() { for (auto& p : patches) p.restore(); }
};

constexpr uint32_t kM_matfx = 1u << 0;
constexpr uint32_t kM_visObj = 1u << 1;
constexpr uint32_t kM_visFrame = 1u << 2;
constexpr uint32_t kM_remUpgrade = 1u << 3;
constexpr uint32_t kM_findUpgrade = 1u << 4;
constexpr uint32_t kM_remObject = 1u << 5;
constexpr uint32_t kM_remFrame = 1u << 6;
constexpr uint32_t kM_findRepl = 1u << 7;
constexpr uint32_t kM_remAll = 1u << 8;
constexpr uint32_t kM_walk = kM_visFrame | kM_remFrame;
constexpr uint32_t kM_destroy =
    kM_remUpgrade | kM_remObject | kM_remAll;

struct Sink {
    const char* name;
    void* fn;
    uint32_t mask;
};
const Sink kSinks[] = {
    {"_Z25RpMatFXMaterialSetEffectsP10RpMaterial20RpMatFXMaterialFlags",
     reinterpret_cast<void*>(&rec_MatFxSetEffects), kM_matfx},
    {"_ZN18CVisibilityPlugins11GetAtomicIdEP8RpAtomic",
     reinterpret_cast<void*>(&rec_GetAtomicId),
     kM_visObj | kM_remUpgrade | kM_findUpgrade | kM_remObject |
         kM_findRepl},
    {"_ZN18CVisibilityPlugins12GetModelInfoEP8RpAtomic",
     reinterpret_cast<void*>(&rec_GetModelInfo),
     kM_remUpgrade | kM_findUpgrade | kM_remObject | kM_remAll},
    {"_ZN18CVisibilityPlugins17GetModelInfoIndexEP8RpAtomic",
     reinterpret_cast<void*>(&rec_GetModelInfoIndex), kM_findRepl},
    {"_ZN18CVisibilityPlugins19GetFrameHierarchyIdEP7RwFrame",
     reinterpret_cast<void*>(&rec_GetFrameHierarchyId), kM_remObject},
    {"_ZN14CBaseModelInfo9RemoveRefEv",
     reinterpret_cast<void*>(&rec_RemoveRef), kM_destroy},
    {"_Z19RpClumpRemoveAtomicP7RpClumpP8RpAtomic",
     reinterpret_cast<void*>(&rec_ClumpRemoveAtomic), kM_destroy},
    {"_Z15RpAtomicDestroyP8RpAtomic",
     reinterpret_cast<void*>(&rec_AtomicDestroy), kM_destroy},
    {"_Z14RwFrameDestroyP7RwFrame",
     reinterpret_cast<void*>(&rec_FrameDestroy),
     kM_remUpgrade | kM_remObject},
    {"_Z20RwFrameForAllObjectsP7RwFramePFP8RwObjectS2_PvES3_",
     reinterpret_cast<void*>(&rec_ForAllObjects), kM_walk},
    {"_Z21RwFrameForAllChildrenP7RwFramePFS0_S0_PvES1_",
     reinterpret_cast<void*>(&rec_ForAllChildren), kM_walk},
};

bool setup(dt::Ctx& c, Sides& s, Fns& f, uint32_t want) {
    if (!c.pair("_Z12DisableMatFxP10RpMaterialPv",
                f.disableMatFx[0], f.disableMatFx[1]) ||
        !c.pair("_Z28SetVehicleAtomicVisibilityCBP8RwObjectPv",
                f.visObject[0], f.visObject[1]) ||
        !c.pair("_Z28SetVehicleAtomicVisibilityCBP7RwFramePv",
                f.visFrame[0], f.visFrame[1]) ||
        !c.pair("_Z15RemoveUpgradeCBP8RpAtomicPv",
                f.removeUpgrade[0], f.removeUpgrade[1]) ||
        !c.pair("_Z13FindUpgradeCBP8RpAtomicPv",
                f.findUpgrade[0], f.findUpgrade[1]) ||
        !c.pair("_Z15RemoveObjectsCBP8RwObjectPv",
                f.removeObject[0], f.removeObject[1]) ||
        !c.pair("_Z15RemoveObjectsCBP7RwFramePv",
                f.removeFrame[0], f.removeFrame[1]) ||
        !c.pair("_Z24FindReplacementUpgradeCBP8RwObjectPv",
                f.findReplacement[0], f.findReplacement[1]) ||
        !c.pair("_Z19RemoveAllUpgradesCBP8RpAtomicPv",
                f.removeAll[0], f.removeAll[1]))
        return false;
    g_fns = &f;
    bool ok = true;
    auto patchSlots = [&](int side, const std::string& name,
                          void* value, bool& found) {
        void* anchor = reinterpret_cast<void*>(f.disableMatFx[side]);
        for (void** slot : findGotSlots(anchor, name.c_str())) {
            found = true;
            bool dup = false;
            for (auto& p : s.patches)
                if (p.slot == slot) dup = true;
            if (dup) continue;
            s.patches.emplace_back();
            if (!s.patches.back().apply(slot, value)) ok = false;
        }
    };
    for (int side = 0; side < 2; ++side) {
        for (const Sink& sink : kSinks) {
            if (!(sink.mask & want)) continue;
            bool found = false;
            if (side)
                patchSlots(side, std::string("rev_") + sink.name,
                           sink.fn, found);
            patchSlots(side, sink.name, sink.fn, found);
            c.check(found, (std::string("w60 slot GOT ") +
                            (side ? "rev " : "orig ") + sink.name)
                               .c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w60 GOT patch sink callback vehicle");
    return ok;
}

template <typename F>
void script(dt::Ctx& c, const std::vector<std::string>& want,
            const std::vector<std::string>& absent, const char* what,
            F&& fn) {
    std::vector<std::string> logs[2];
    for (int side = 0; side < 2; ++side) {
        g_side = side;
        resetRun();
        seedBase(side);
        fn(side);
        logs[side] = g_out;
    }
    if (logs[0] != logs[1]) {
        size_t i = 0;
        while (i < logs[0].size() && i < logs[1].size() &&
               logs[0][i] == logs[1][i])
            ++i;
        std::string msg =
            std::string(what) + " log beda @" + num((long long)i) +
            " orig=" + (i < logs[0].size() ? logs[0][i] : "<habis>") +
            " rev=" + (i < logs[1].size() ? logs[1][i] : "<habis>");
        c.check(false, msg.c_str());
        return;
    }
    std::string joined;
    for (const std::string& line : logs[0]) joined += line + "\n";
    for (const std::string& w : want) {
        if (joined.find(w) == std::string::npos) {
            c.check(false,
                    (std::string(what) + " model hilang: " + w).c_str());
            return;
        }
    }
    for (const std::string& w : absent) {
        if (joined.find(w) != std::string::npos) {
            c.check(false, (std::string(what) +
                            " model absen dilanggar: " + w)
                               .c_str());
            return;
        }
    }
    c.check(true, what);
}

std::string stateLine(int side) {
    Fixture& F = g_fix[side];
    char infoFlags[16];
    std::snprintf(infoFlags, sizeof infoFlags, "0x%x",
                  rd<uint16_t>(F.info, kInfoFlags));
    return "state(type=" + num(rd<uint8_t>(F.atomic, kObjType)) +
           ",flags=" + num(rd<uint8_t>(F.atomic, kObjFlags)) +
           ",parent=" + tagPtr(rd<void*>(F.atomic, kObjParent)) +
           ",clump=" + tagPtr(rd<void*>(F.atomic, kAtomicClump)) +
           ",infoFlags=" + infoFlags +
           ",assocUpgrade=" +
           num(rd<int32_t>(F.assoc, kAssocUpgrade)) +
           ",assocFound=" + tagPtr(rd<void*>(F.assoc, kAssocFound)) +
           ",dataInt=" + num(F.dataInt) + ")";
}
void* smallData(long long v) {
    return reinterpret_cast<void*>(static_cast<uintptr_t>(v));
}

} // namespace wave60

// ------------------------------------------------------------- cases
DT_TEST(wave60, w60_disable_matfx,
        "_Z12DisableMatFxP10RpMaterialPv") {
    using namespace wave60;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_matfx)) return;
    script(c,
           {"RpMatFXMaterialSetEffects(MATERIAL,0)", "ret=MATERIAL"},
           {}, "w60 matfx data null", [&](int side) {
               void* ret = f.disableMatFx[side](
                   g_fix[side].material, nullptr);
               out("ret=" + tagPtr(ret));
               out(stateLine(side));
           });
    script(c,
           {"RpMatFXMaterialSetEffects(OTHER,0)", "ret=OTHER"}, {},
           "w60 matfx data diabaikan", [&](int side) {
               void* ret = f.disableMatFx[side](g_fix[side].other,
                                                g_fix[side].assoc);
               out("ret=" + tagPtr(ret));
               out(stateLine(side));
           });
}

DT_TEST(wave60, w60_vis_object,
        "_Z28SetVehicleAtomicVisibilityCBP8RwObjectPv") {
    using namespace wave60;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_visObj)) return;
    auto run = [&](int side, long long data) {
        void* ret = f.visObject[side](g_fix[side].atomic,
                                      smallData(data));
        out("ret=" + tagPtr(ret));
        out(stateLine(side));
    };
    script(c,
           {"CVisibilityPlugins::GetAtomicId(ATOMIC)->0",
            "flags=165", "ret=ATOMIC"},
           {"GetAtomicId(ATOMIC)->2"}, "w60 vis id nol",
           [&](int side) {
               g_pre.atomicId.set({0});
               run(side, 2);
           });
    script(c,
           {"CVisibilityPlugins::GetAtomicId(ATOMIC)->2",
            "flags=4", "ret=ATOMIC"},
           {}, "w60 vis cocok", [&](int side) {
               g_pre.atomicId.set({2, 2});
               run(side, 2);
           });
    script(c,
           {"CVisibilityPlugins::GetAtomicId(ATOMIC)->3",
            "flags=0", "ret=ATOMIC"},
           {}, "w60 vis beda", [&](int side) {
               g_pre.atomicId.set({3, 3});
               run(side, 1);
           });
    script(c,
           {"CVisibilityPlugins::GetAtomicId(ATOMIC)->2049",
            "flags=4"},
           {}, "w60 vis bit upgrade", [&](int side) {
               g_pre.atomicId.set({0x801, 0x801});
               run(side, 1);
           });
}

DT_TEST(wave60, w60_vis_frame,
        "_Z28SetVehicleAtomicVisibilityCBP7RwFramePv") {
    using namespace wave60;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_visFrame)) return;
    script(c,
           {"RwFrameForAllObjects(FRAME,cb="
            "SetVehicleAtomicVisibilityCB(RwObject*),data=2)",
            "RwFrameForAllChildren(FRAME,cb="
            "SetVehicleAtomicVisibilityCB(RwFrame*),data=2)",
            "ret=FRAME"},
           {}, "w60 vis frame data kecil", [&](int side) {
               void* ret = f.visFrame[side](g_fix[side].frame,
                                            smallData(2));
               out("ret=" + tagPtr(ret));
               out(stateLine(side));
           });
    script(c,
           {"RwFrameForAllObjects(FRAME2,cb="
            "SetVehicleAtomicVisibilityCB(RwObject*),data=ASSOC)",
            "RwFrameForAllChildren(FRAME2,cb="
            "SetVehicleAtomicVisibilityCB(RwFrame*),data=ASSOC)",
            "ret=FRAME2"},
           {}, "w60 vis frame data pointer", [&](int side) {
               void* ret = f.visFrame[side](g_fix[side].frame2,
                                            g_fix[side].assoc);
               out("ret=" + tagPtr(ret));
               out(stateLine(side));
           });
}

DT_TEST(wave60, w60_remove_upgrade,
        "_Z15RemoveUpgradeCBP8RpAtomicPv") {
    using namespace wave60;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_remUpgrade)) return;
    auto run = [&](int side, long long data) {
        void* ret = f.removeUpgrade[side](g_fix[side].atomic,
                                          smallData(data));
        out("ret=" + tagPtr(ret));
        out(stateLine(side));
    };
    script(c, {"ret=ATOMIC"},
           {"GetModelInfo", "RpAtomicDestroy", "RemoveRef"},
           "w60 remup tanpa bit", [&](int side) {
               g_pre.atomicId.set({0x7FF});
               run(side, 5);
           });
    script(c,
           {"CVisibilityPlugins::GetModelInfo(ATOMIC)->INFO",
            "ret=ATOMIC"},
           {"RpClumpRemoveAtomic", "RpAtomicDestroy",
            "RwFrameDestroy", "RemoveRef"},
           "w60 remup flag spare", [&](int side) {
               g_pre.atomicId.set({0x800});
               g_pre.model.set({1});
               wr<uint16_t>(g_fix[side].info, kInfoFlags,
                            0x100 | (5 << 10));
               run(side, 5);
           });
    script(c, {"ret=ATOMIC"},
           {"RpClumpRemoveAtomic", "RpAtomicDestroy", "RemoveRef"},
           "w60 remup indeks beda", [&](int side) {
               g_pre.atomicId.set({0x800});
               g_pre.model.set({1});
               wr<uint16_t>(g_fix[side].info, kInfoFlags, 5 << 10);
               run(side, 3);
           });
    script(c,
           {"RpClumpRemoveAtomic(CLUMP,ATOMIC)",
            "RpAtomicDestroy(ATOMIC)", "RwFrameDestroy(FRAME)",
            "CBaseModelInfo::RemoveRef(INFO2)", "ret=ATOMIC"},
           {}, "w60 remup cocok model kedua", [&](int side) {
               g_pre.atomicId.set({0x800});
               g_pre.model.set({1, 2});
               wr<uint16_t>(g_fix[side].info, kInfoFlags, 5 << 10);
               run(side, 5);
           });
    script(c,
           {"RpAtomicDestroy(ATOMIC)", "RwFrameDestroy(FRAME)"},
           {"RemoveRef"}, "w60 remup model kedua null",
           [&](int side) {
               g_pre.atomicId.set({0x800});
               g_pre.model.set({1, 0});
               wr<uint16_t>(g_fix[side].info, kInfoFlags, 5 << 10);
               run(side, 5);
           });
}

DT_TEST(wave60, w60_find_upgrade,
        "_Z13FindUpgradeCBP8RpAtomicPv") {
    using namespace wave60;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_findUpgrade)) return;
    auto run = [&](int side) {
        void* ret = f.findUpgrade[side](g_fix[side].atomic,
                                        g_fix[side].assoc);
        out("ret=" + tagPtr(ret));
        out(stateLine(side));
    };
    script(c, {"ret=ATOMIC", "assocFound=OTHER"},
           {"GetModelInfo"}, "w60 findup tanpa bit",
           [&](int side) {
               g_pre.atomicId.set({0});
               run(side);
           });
    script(c,
           {"CVisibilityPlugins::GetModelInfo(ATOMIC)->INFO",
            "ret=null", "assocFound=ATOMIC"},
           {}, "w60 findup cocok", [&](int side) {
               g_pre.atomicId.set({0x800});
               g_pre.model.set({1});
               wr<uint16_t>(g_fix[side].info, kInfoFlags, 7 << 10);
               wr<int32_t>(g_fix[side].assoc, kAssocUpgrade, 7);
               run(side);
           });
    script(c, {"ret=ATOMIC", "assocFound=OTHER"}, {},
           "w60 findup beda", [&](int side) {
               g_pre.atomicId.set({0x800});
               g_pre.model.set({1});
               wr<uint16_t>(g_fix[side].info, kInfoFlags, 7 << 10);
               wr<int32_t>(g_fix[side].assoc, kAssocUpgrade, 6);
               run(side);
           });
}

DT_TEST(wave60, w60_remove_obj,
        "_Z15RemoveObjectsCBP8RwObjectPv") {
    using namespace wave60;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_remObject)) return;
    auto run = [&](int side) {
        void* ret = f.removeObject[side](g_fix[side].atomic,
                                         &g_fix[side].dataInt);
        out("ret=" + tagPtr(ret));
        out(stateLine(side));
    };
    script(c, {"ret=ATOMIC", "dataInt=-77"},
           {"GetAtomicId", "RpAtomicDestroy"},
           "w60 remobj type bukan atomic", [&](int side) {
               wr<uint8_t>(g_fix[side].atomic, kObjType, 2);
               run(side);
           });
    script(c,
           {"CVisibilityPlugins::GetAtomicId(ATOMIC)->2048",
            "dataInt=2048", "ret=ATOMIC"},
           {"GetModelInfo", "RpAtomicDestroy", "RemoveRef"},
           "w60 remobj bit upgrade spare", [&](int side) {
               g_pre.atomicId.set({0x800});
               run(side);
           });
    script(c,
           {"dataInt=291", "RpClumpRemoveAtomic(CLUMP,ATOMIC)",
            "RpAtomicDestroy(ATOMIC)",
            "CVisibilityPlugins::GetFrameHierarchyId(FRAME)->0",
            "RwFrameDestroy(FRAME)",
            "CBaseModelInfo::RemoveRef(INFO)", "ret=ATOMIC"},
           {}, "w60 remobj hierarchy nol", [&](int side) {
               g_pre.atomicId.set({0x123});
               g_pre.model.set({1});
               g_pre.hierarchy.set({0});
               run(side);
           });
    script(c,
           {"dataInt=5", "RpAtomicDestroy(ATOMIC)",
            "CVisibilityPlugins::GetFrameHierarchyId(FRAME)->9"},
           {"RwFrameDestroy", "RemoveRef"},
           "w60 remobj hierarchy ada model null", [&](int side) {
               g_pre.atomicId.set({5});
               g_pre.model.set({0});
               g_pre.hierarchy.set({9});
               run(side);
           });
}

DT_TEST(wave60, w60_remove_frame,
        "_Z15RemoveObjectsCBP7RwFramePv") {
    using namespace wave60;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_remFrame)) return;
    script(c,
           {"RwFrameForAllObjects(FRAME,cb="
            "RemoveObjectsCB(RwObject*),data=DATAINT)",
            "RwFrameForAllChildren(FRAME,cb="
            "RemoveObjectsCB(RwFrame*),data=DATAINT)",
            "ret=FRAME"},
           {}, "w60 remframe data int", [&](int side) {
               void* ret = f.removeFrame[side](
                   g_fix[side].frame, &g_fix[side].dataInt);
               out("ret=" + tagPtr(ret));
               out(stateLine(side));
           });
    script(c,
           {"RwFrameForAllObjects(FRAME2,cb="
            "RemoveObjectsCB(RwObject*),data=0)",
            "RwFrameForAllChildren(FRAME2,cb="
            "RemoveObjectsCB(RwFrame*),data=0)",
            "ret=FRAME2"},
           {}, "w60 remframe data null", [&](int side) {
               void* ret = f.removeFrame[side](g_fix[side].frame2,
                                               nullptr);
               out("ret=" + tagPtr(ret));
               out(stateLine(side));
           });
}

DT_TEST(wave60, w60_find_replacement,
        "_Z24FindReplacementUpgradeCBP8RwObjectPv") {
    using namespace wave60;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_findRepl)) return;
    auto run = [&](int side) {
        void* ret = f.findReplacement[side](g_fix[side].atomic,
                                            g_fix[side].assoc);
        out("ret=" + tagPtr(ret));
        out(stateLine(side));
    };
    script(c, {"ret=ATOMIC", "assocFound=OTHER"},
           {"GetAtomicId", "GetModelInfoIndex"},
           "w60 findrepl type bukan atomic", [&](int side) {
               wr<uint8_t>(g_fix[side].atomic, kObjType, 2);
               run(side);
           });
    script(c, {"ret=ATOMIC", "assocFound=OTHER"},
           {"GetModelInfoIndex"}, "w60 findrepl bit upgrade",
           [&](int side) {
               g_pre.atomicId.set({0x800});
               run(side);
           });
    script(c,
           {"CVisibilityPlugins::GetModelInfoIndex(ATOMIC)->-1",
            "ret=ATOMIC", "assocFound=OTHER"},
           {}, "w60 findrepl indeks -1", [&](int side) {
               g_pre.atomicId.set({0});
               g_pre.modelIndex.set({-1});
               run(side);
           });
    script(c,
           {"CVisibilityPlugins::GetModelInfoIndex(ATOMIC)->42",
            "ret=null", "assocFound=ATOMIC", "assocUpgrade=-9"},
           {}, "w60 findrepl cocok", [&](int side) {
               g_pre.atomicId.set({0});
               g_pre.modelIndex.set({42});
               run(side);
           });
}

DT_TEST(wave60, w60_remove_all,
        "_Z19RemoveAllUpgradesCBP8RpAtomicPv") {
    using namespace wave60;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_remAll)) return;
    script(c,
           {"CVisibilityPlugins::GetModelInfo(ATOMIC)->null",
            "ret=ATOMIC"},
           {"RpClumpRemoveAtomic", "RpAtomicDestroy", "RemoveRef"},
           "w60 remall model null", [&](int side) {
               g_pre.model.set({0});
               void* ret = f.removeAll[side](g_fix[side].atomic,
                                             nullptr);
               out("ret=" + tagPtr(ret));
               out(stateLine(side));
           });
    script(c,
           {"RpClumpRemoveAtomic(CLUMP,ATOMIC)",
            "RpAtomicDestroy(ATOMIC)",
            "CBaseModelInfo::RemoveRef(INFO)", "ret=ATOMIC"},
           {"RwFrameDestroy"}, "w60 remall model ada",
           [&](int side) {
               g_pre.model.set({1});
               void* ret = f.removeAll[side](g_fix[side].atomic,
                                             g_fix[side].assoc);
               out("ret=" + tagPtr(ret));
               out(stateLine(side));
           });
}
