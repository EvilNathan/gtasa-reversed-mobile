// Differential A/B wave 57: upgrade parsial gelombang 27 --
// cluster CVehicleModelInfo kecil (8 simbol, 404 byte:
// DisableEnvMap/SetEnvMapCoeff/FindTextureCB/
// SetEnvironmentMapAtomicCB/SetEnvMapCoeffAtomicCB/
// GetEditableMaterialListCB(RpAtomic*)/
// SetEditableMaterials/GetMatFXEffectMaterialCB).
// HEAD 5763d19 (wave56), verified 12.636/18.265.
//
// Asal parsial: proposals/fclass/models.md memberi
// kedelapan simbol ini kelas parsial (B) (pohon
// RwFrame/clump/material RW + plugin offset atau
// TXD/file). Alasan itu gugur dengan perekam GOT pola
// wave37-56: 10 sink diganti perekam preset/queue lewat
// slot GOT di kedua DSO (kandidat nama: mangled ledger,
// nama polos extern-"C" MatFX di rev, dan awalan
// "rev_" untuk sisi rev; semua slot yang ditemukan
// dipatch), dan 4 global data (gpWhiteTexture,
// pMatFxIdentityFrame, gStoredMaterials,
// RwEngineInstance) dialihkan lewat slot GOT-nya ke
// storage fabrikasi per sisi (kandidat nama global
// anonim _ZL.../_ZN12_GLOBAL__N_1.../polos). Setup per
// case hanya mematch sink/global mask case itu, jadi
// slot yang hilang hanya menggagalkan case terkait.
// Tidak ada clump/material/TXD hidup: semua yang
// disentuh badan adalah log perekam + storage
// fabrikasi (info 0x6B0, clump/atomic/geometry/
// material/texture, stored-material array, engine
// table dengan compare perekam di +0x210). Panggilan
// self yang menjadi sink TIDAK ada; callback material
// tak-terklaim (SetEnvironmentMapCB/SetEnvMapCoeffCB/
// GetEditableMaterialListCB(RpMaterial*)) dijalankan
// sungguhan sekali oleh perekam ForAll (mode invoke
// eksplisit per skrip) dan TIDAK diklaim file ini --
// identitas callback terbukti dari perilakunya, bukan
// hanya label pointer (label tetap dicatat dari alamat
// pair kedua sisi). SetEditableMaterialsCB(RpAtomic*)
// TIDAK dijalankan perekam (badannya 96 byte +
// material CB 752 byte + global remap/lights di luar
// cluster ini): perekam ClumpForAll hanya memajukan
// cursor preset (0/1/2 entri) persis seperti
// StoreMaterial akan, dan badan teramati dari
// argumen (clump, label callback, cursor awal =
// gStoredMaterials fabrikasi) + penulisan
// cursor->ptr=nullptr sesudahnya. Semantik perekam
// yang memutasi dinyatakan eksplisit:
// RpMaterialSetTexture menulis texture ke material+0x0,
// RpClumpForAllAtomics memajukan cursor editable,
// compare engine adalah strcmp ternormalisasi
// -1/0/1 (badan hanya menguji ==0). Perekam lain hanya
// mengembalikan preset (effects queue, database/
// texture TXD) atau mencatat saja. Perilaku di
// seberang sink (traversal RW, MatFX, database TXD
// sungguhan) bukan badan fungsi-fungsi ini dan tidak
// diklaim; model-check hadir+absen per skrip
// memastikan kedua sisi yang sama-sama no-op/gagal
// seeding tidak lulus diam-diam.
//
// Ditolak: seluruh daftar hindari wave39-56 tetap:
// CCheat, NVEvent, RwIm2D/CFont, jpeg, deflate,
// png_image, mpg123, OpenAL/OAL, NvAPK, RQ,
// CdStream/CStreaming, EmuRenderTarget/barstate/
// ImplShader, InteriorShop/BreakObject/clouds/fluff,
// Rs*/skeleton, baintogl, RQES2, CGlass/C3dMarkers/
// CMirrors, im3dpipe, callback traversal
// CClumpModelInfo/VehicleFree/Vehicle (pohon
// RwFrame/RwObject + plugin offset -- cluster ini
// bukan itu: callback dispatch/material satu fixture
// info/clump/material, tanpa traversal), CustomBuilding,
// RwRenderState, OpenGLLights, CShadowCamera/
// RealTimeShadow/specialfx, TextureDatabaseRuntime
// (sebagai klaim; di sini hanya sink perekam
// FindTextureCB), PlantMgr/PostEffects/WaterLevel,
// Grass, CarPlate, CFileLoader, CAEAudioHardware,
// p2core, ProcObjects, MP3Bank, AEStream,
// ColStore/IplStore, Shopping, D0 (termasuk
// CVehicleModelInfo::~D0 4 byte di cluster ini),
// CRope, CCollision, CAEPedSpeech, Interior_c/Group,
// CPlayerInfo, Fire/Projectile/Coronas/InteriorOffice,
// Events/Main/Entity/Renderer/World, HandObject/
// PedModelInfo/ClumpLoad/Roadsign/MobileMenu, nested
// Init, loader Init_overlay, sisa CObject/CCarCtrl/
// CCamera/CCam besar, LoadPathSplines, subset mahal
// CWeapon/CShadows/CPhysical/CAEVehicleAudioEntity.
// Pembanding termurah dinilai ulang dari ledger
// (subset 8 simbol terkecil per class, di luar daftar
// hindari): CVehicleModelInfo 8/348 termasuk D0, atau
// 8/404 tanpa D0 seperti file ini -- berikutnya
// semuanya daftar hindari (CPostEffects 440,
// CClumpModelInfo 460, CAEAudioHardware 752,
// CStreaming 760, EmuShader 828, CObject 864,
// CFileLoader 924, CWaterLevel 960, CEntity 1.000,
// CPlayerInfo 1.064, OALSource 1.100, Interior 1.240+)
// sampai CAERadioTrackManager 8/5.212 yang badannya
// besar per simbol. Sisa CVehicleModelInfo yang TIDAK
// diambil: CollapseFramesCB/HideDamagedAtomicCB/
// SetAtomicRendererCB*/GetWheelPosn/
// GetOriginalCompPosition/Load+ShutdownEnvironmentMaps/
// SetRenderPipelines/SetAtomicRenderCallbacks/
// ReduceMaterials/FindEditableMaterialList/
// SetCarCustomPlate/SetClump/PreprocessHierarchy/
// CreateInstance/loader colours/upgrades -- gelombang
// berikutnya. Simbol CVehicleModelInfo kelas langsung
// proposal sudah diklaim gelombang sebelumnya, tidak
// diambil ulang.
//
// Klaim file ini: 8 simbol, 8 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger +
// status-overrides.csv + seluruh native/tests/*.cpp
// dengan regex gen_includes.py saat file ini ditulis:
// sisa belum-terklaim 1.794 baris / 1.770 nama unik,
// klaim qualified hanya menutup baris alamatnya;
// sesudah file ini 1.786 baris / 1.762 nama), dipanggil
// literal di body case-nya pada cabang pembentuk
// badannya:
//   w57_disable_env
//     CVehicleModelInfo::DisableEnvMap 0x45F19C
//   w57_env_coeff
//     CVehicleModelInfo::SetEnvMapCoeff 0x45F1B8
//   w57_find_texture
//     CVehicleModelInfo::FindTextureCB 0x45DED0
//   w57_env_atomic
//     CVehicleModelInfo::SetEnvironmentMapAtomicCB
//       0x45F164
//   w57_coeff_atomic
//     CVehicleModelInfo::SetEnvMapCoeffAtomicCB
//       0x45F1E0
//   w57_editable_list_atomic
//     CVehicleModelInfo::GetEditableMaterialListCB
//       (RpAtomic*) 0x46049C
//   w57_set_editable
//     CVehicleModelInfo::SetEditableMaterials 0x4603B0
//   w57_matfx_effect
//     CVehicleModelInfo::GetMatFXEffectMaterialCB
//       0x460800
//
// Cakupan cabang:
// - DisableEnvMap: clump ada -> ForAll(clump,
//   SetEnvironmentMapAtomicCB, 0xFFFF) rantai invoke
//   sampai SetEffects(material,0) tanpa GetEffects;
//   clump null -> tanpa sink.
// - SetEnvMapCoeff: coeff 0,25 -> data 250 rantai
//   invoke effects=2 -> SetEnvMapCoefficient 0,25;
//   effects=1 -> tanpa coefficient; coeff 0,0015 ->
//   data 1 (floor); clump null -> tanpa sink.
// - FindTextureCB: urutan GetDatabase("txd") ->
//   Register(database) -> GetTexture(name), ret
//   texture preset vs null, nama kosong.
// - SetEnvironmentMapAtomicCB: data 0xFFFF ->
//   SetEffects 0; data 0 effects=2 texture null ->
//   SetEnvMapFrame(identity)+SetTexture(white)+
//   coefficient 0,25; texture ada -> tanpa SetTexture;
//   effects=3 -> berhenti sesudah GetEffects; ret
//   atomic selalu.
// - SetEnvMapCoeffAtomicCB: data 250/1/0 effects=2 ->
//   coefficient data/1000 eksak bit; effects=0 ->
//   tanpa coefficient; ret atomic.
// - GetEditableMaterialListCB(atomic): geometry dari
//   atomic+0x30, nama texture "vehiclegrunge256" ->
//   compare 0, dirt[dirtCount++]=material (indeks 0
//   dan 2); nama lain -> compare !=0 tanpa simpan;
//   texture null -> tanpa compare; ret atomic.
// - SetEditableMaterials: cursor awal
//   gStoredMaterials, advance perekam 0/2 ->
//   stored[advance].ptr=nullptr, entri lain utuh;
//   clump null tetap memanggil ForAll(null,...).
// - GetMatFXEffectMaterialCB: effects=0 -> ret
//   material, out utuh, GetEffects sekali; effects
//   nonzero -> GetEffects dua kali, out = nilai
//   panggilan kedua (2 lalu 5->7), ret null.
//
// Kalau slot GOT sink/global wajib mana pun tidak ada
// di salah satu DSO (panggilan/akses langsung / nama
// slot di luar kandidat), setup case terkait gagal
// eksplisit: klaim tidak diturunkan ke bukti
// state-akhir saja dan simbol tetap reversed.
//
// BELUM TERBUKTI: belum di-build/dijalankan di
// perangkat (tugas worker: tulis saja, jangan
// build/run/commit); keberadaan slot GOT ke-10 sink
// + 4 global di kedua DSO dan nama slot rev-nya
// belum terverifikasi tanpa run. Integrator: regen
// cases.inc/ledger.inc lewat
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

namespace wave57 {

// ---------------------------------------------------- outcome + fake
std::vector<std::string> g_out;
void out(const std::string& s) { g_out.push_back(s); }
std::string num(long long v) { return std::to_string(v); }
std::string hexOff(long long v) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "0x%llx", v);
    return buf;
}
std::string fbits(float f) {
    uint32_t u;
    std::memcpy(&u, &f, 4);
    char buf[32];
    std::snprintf(buf, sizeof buf, "0x%x", u);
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
    kPRwObject = 0x40,   // CBaseModelInfo::m_pRwObject
    kDirt = 0x438,       // CVehicleModelInfo::m_aDirtMaterials
    kAtomicGeom = 0x30,  // RpAtomic::geometry
    kMatTexture = 0x00,  // RpMaterial texture
    kMatColor = 0x08,    // RpMaterial color
    kTexName = 0x20,     // RwTexture name ptr
};

struct Stored {
    void* ptr;
    uint64_t size;
    uint64_t value;
};
struct ListData {
    void* info;
    int32_t count[4];
    int32_t dirtCount;
    int32_t pad;
};

struct Fixture {
    alignas(16) unsigned char info[0x6B0];
    alignas(16) unsigned char clump[0x40];
    alignas(16) unsigned char atomic[0x80];
    alignas(16) unsigned char geometry[0x40];
    alignas(16) unsigned char material[0x40];
    alignas(16) unsigned char texture[0x80];
    alignas(16) unsigned char whiteTex[0x40];
    alignas(16) unsigned char database[0x40];
    alignas(16) unsigned char identityFrame[0x40];
    alignas(16) unsigned char engine[0x300];
    Stored stored[4];
    ListData listData;
    void* whitePtr = nullptr;
    void* identityPtr = nullptr;
    int32_t outInt = 0;
    char texName[64];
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
        {F.info, sizeof F.info, "INFO"},
        {F.clump, sizeof F.clump, "CLUMP"},
        {F.atomic, sizeof F.atomic, "ATOMIC"},
        {F.geometry, sizeof F.geometry, "GEOMETRY"},
        {F.material, sizeof F.material, "MATERIAL"},
        {F.texture, sizeof F.texture, "TEXTURE"},
        {F.whiteTex, sizeof F.whiteTex, "WHITETEX"},
        {F.database, sizeof F.database, "DATABASE"},
        {F.identityFrame, sizeof F.identityFrame, "IDENTITYFRAME"},
        {F.engine, sizeof F.engine, "ENGINE"},
        {reinterpret_cast<const unsigned char*>(F.stored),
         sizeof F.stored, "STORED"},
        {reinterpret_cast<const unsigned char*>(&F.listData),
         sizeof F.listData, "LISTDATA"},
        {reinterpret_cast<const unsigned char*>(F.texName),
         sizeof F.texName, "TEXNAME"},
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

// ------------------------------------------------------- preset sink
struct Queue {
    std::vector<int> v;
    size_t i = 0;
    bool armed = false;
    void set(std::vector<int> vals) { v = vals; i = 0; armed = true; }
    int next(int def, std::string& mark) {
        if (!armed) return def;
        if (i >= v.size()) { mark = ":EMPTY"; return def; }
        return v[i++];
    }
};
struct Preset {
    Queue effects;
    bool invokeClump = true;
    bool invokeGeom = true;
    int cursorAdvance = 0;
    int texMode = 1;  // 0 null, 1 TEXTURE
};
Preset g_pre;
void resetRun() {
    g_out.clear();
    g_pre = Preset{};
}

using VoidFn = void (*)(void*);
using CoeffFn = void (*)(void*, float);
using FindTexFn = void* (*)(const char*);
using AtomicCbFn = void* (*)(void*, void*);
using MaterialCbFn = void* (*)(void*, void*);
struct Fns {
    VoidFn disable[2];
    CoeffFn coeff[2];
    FindTexFn findTex[2];
    AtomicCbFn envAtomic[2];
    AtomicCbFn coeffAtomic[2];
    AtomicCbFn listAtomic[2];
    VoidFn setEditable[2];
    MaterialCbFn matfxEffect[2];
    // Callback tak-terklaim: hanya label identitas.
    AtomicCbFn editableAtomicCb[2];
    MaterialCbFn envMatCb[2];
    MaterialCbFn coeffMatCb[2];
    MaterialCbFn listMatCb[2];
};
Fns* g_fns = nullptr;

std::string tagCb(void* cb) {
    if (!cb) return "null";
    if (!g_fns) return "BADCB";
    struct Named {
        void* fn[2];
        const char* name;
    };
    const Named named[] = {
        {{reinterpret_cast<void*>(g_fns->envAtomic[0]),
          reinterpret_cast<void*>(g_fns->envAtomic[1])},
         "SetEnvironmentMapAtomicCB"},
        {{reinterpret_cast<void*>(g_fns->coeffAtomic[0]),
          reinterpret_cast<void*>(g_fns->coeffAtomic[1])},
         "SetEnvMapCoeffAtomicCB"},
        {{reinterpret_cast<void*>(g_fns->listAtomic[0]),
          reinterpret_cast<void*>(g_fns->listAtomic[1])},
         "GetEditableMaterialListCB(atomic)"},
        {{reinterpret_cast<void*>(g_fns->editableAtomicCb[0]),
          reinterpret_cast<void*>(g_fns->editableAtomicCb[1])},
         "SetEditableMaterialsCB(atomic)"},
        {{reinterpret_cast<void*>(g_fns->envMatCb[0]),
          reinterpret_cast<void*>(g_fns->envMatCb[1])},
         "SetEnvironmentMapCB"},
        {{reinterpret_cast<void*>(g_fns->coeffMatCb[0]),
          reinterpret_cast<void*>(g_fns->coeffMatCb[1])},
         "SetEnvMapCoeffCB"},
        {{reinterpret_cast<void*>(g_fns->listMatCb[0]),
          reinterpret_cast<void*>(g_fns->listMatCb[1])},
         "GetEditableMaterialListCB(material)"},
        {{reinterpret_cast<void*>(g_fns->matfxEffect[0]),
          reinterpret_cast<void*>(g_fns->matfxEffect[1])},
         "GetMatFXEffectMaterialCB"},
    };
    for (const Named& n : named)
        if (cb == n.fn[g_side]) return n.name;
    return "BADCB";
}

std::string dataDesc(void* cb, void* data) {
    std::string label = tagCb(cb);
    if (label == "SetEditableMaterialsCB(atomic)")
        return "cursor=" + tagPtr(*static_cast<void**>(data));
    if (label == "GetEditableMaterialListCB(atomic)" ||
        label == "GetEditableMaterialListCB(material)")
        return tagPtr(data);
    return hexOff((long long)reinterpret_cast<uintptr_t>(data));
}

// ---------------------------------------------------------- perekam
void* rec_ClumpForAllAtomics(void* clump, AtomicCbFn cb, void* data) {
    Fixture& F = g_fix[g_side];
    out("RpClumpForAllAtomics(" + tagPtr(clump) + ",cb=" +
        tagCb(reinterpret_cast<void*>(cb)) + ",data=" +
        dataDesc(reinterpret_cast<void*>(cb), data) + ")");
    if (tagCb(reinterpret_cast<void*>(cb)) ==
        "SetEditableMaterialsCB(atomic)") {
        // Tidak dijalankan (di luar cluster): majukan cursor
        // preset persis StoreMaterial.
        void** cursor = static_cast<void**>(data);
        *cursor = F.stored + g_pre.cursorAdvance;
        out("cursorAdvance=" + num(g_pre.cursorAdvance) + "->" +
            tagPtr(*cursor));
    } else if (g_pre.invokeClump) {
        void* ret = cb(F.atomic, data);
        out("invokeAtomicCb->" + tagPtr(ret));
    }
    return clump;
}
void* rec_GeometryForAllMaterials(void* geometry, MaterialCbFn cb,
                                  void* data) {
    Fixture& F = g_fix[g_side];
    out("RpGeometryForAllMaterials(" + tagPtr(geometry) + ",cb=" +
        tagCb(reinterpret_cast<void*>(cb)) + ",data=" +
        dataDesc(reinterpret_cast<void*>(cb), data) + ")");
    if (g_pre.invokeGeom) {
        void* ret = cb(F.material, data);
        out("invokeMaterialCb->" + tagPtr(ret));
    }
    return geometry;
}
int32_t rec_MatFXGetEffects(const void* material) {
    std::string mark;
    int ret = g_pre.effects.next(0, mark);
    out("RpMatFXMaterialGetEffects(" + tagPtr(material) + ")->" +
        num(ret) + mark);
    return ret;
}
void* rec_MatFXSetEffects(void* material, int32_t effects) {
    out("RpMatFXMaterialSetEffects(" + tagPtr(material) + "," +
        num(effects) + ")");
    return material;
}
void* rec_MatFXSetEnvMapFrame(void* material, void* frame) {
    out("RpMatFXMaterialSetEnvMapFrame(" + tagPtr(material) + "," +
        tagPtr(frame) + ")");
    return material;
}
void* rec_MatFXSetEnvMapCoefficient(void* material, float coeff) {
    out("RpMatFXMaterialSetEnvMapCoefficient(" + tagPtr(material) +
        "," + fbits(coeff) + ")");
    return material;
}
void* rec_MaterialSetTexture(void* material, void* texture) {
    out("RpMaterialSetTexture(" + tagPtr(material) + "," +
        tagPtr(texture) + ")");
    wr<void*>(material, kMatTexture, texture);
    return material;
}
void* rec_TxdGetDatabase(const char* name) {
    out(std::string("TextureDatabaseRuntime::GetDatabase(\"") + name +
        "\")->DATABASE");
    return g_fix[g_side].database;
}
void rec_TxdRegister(void* database) {
    out("TextureDatabaseRuntime::Register(" + tagPtr(database) + ")");
}
void* rec_TxdGetTexture(const char* name) {
    void* ret = g_pre.texMode ? (void*)g_fix[g_side].texture : nullptr;
    out(std::string("TextureDatabaseRuntime::GetTexture(\"") + name +
        "\")->" + tagPtr(ret));
    return ret;
}
int rec_EngineCompare(const char* a, const char* b) {
    int cmp = std::strcmp(a, b);
    int ret = (cmp > 0) - (cmp < 0);
    out(std::string("EngineCompare(\"") + a + "\",\"" + b + "\")->" +
        num(ret));
    return ret;
}

void seedBase(int side) {
    g_side = side;
    Fixture& F = g_fix[side];
    std::memset(static_cast<void*>(&F), 0x5A, sizeof F);
    wr<void*>(F.info, kPRwObject, F.clump);
    for (int i = 0; i < 64; ++i)
        wr<void*>(F.info, kDirt + i * 8, F.geometry);
    wr<void*>(F.atomic, kAtomicGeom, F.geometry);
    wr<void*>(F.material, kMatTexture, nullptr);
    wr<uint32_t>(F.material, kMatColor, 0xFF112233u);
    std::strncpy(F.texName, "vehiclegrunge256", sizeof F.texName - 1);
    F.texName[sizeof F.texName - 1] = '\0';
    wr<const char*>(F.texture, kTexName, F.texName);
    for (int i = 0; i < 4; ++i) {
        F.stored[i].ptr = F.geometry;
        F.stored[i].size = 100 + i;
        F.stored[i].value = 200 + i;
    }
    F.listData.info = F.info;
    for (int i = 0; i < 4; ++i) F.listData.count[i] = 10 + i;
    F.listData.dirtCount = 0;
    F.listData.pad = 77;
    F.whitePtr = F.whiteTex;
    F.identityPtr = F.identityFrame;
    std::memset(F.engine, 0, sizeof F.engine);
    wr<void*>(F.engine, 0x210,
              reinterpret_cast<void*>(&rec_EngineCompare));
    F.outInt = -7;
}

// ------------------------------------------------------- GOT perekam
std::vector<void**> findGotSlots(void* fnPtr, const char* name) {
    std::vector<void**> slots;
    Dl_info info{};
    if (!fnPtr || !dladdr(fnPtr, &info) || !info.dli_fbase) return slots;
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

constexpr uint32_t kM_disable = 1u << 0;
constexpr uint32_t kM_coeff = 1u << 1;
constexpr uint32_t kM_findTex = 1u << 2;
constexpr uint32_t kM_envAtomic = 1u << 3;
constexpr uint32_t kM_coeffAtomic = 1u << 4;
constexpr uint32_t kM_listAtomic = 1u << 5;
constexpr uint32_t kM_setEditable = 1u << 6;
constexpr uint32_t kM_matfx = 1u << 7;
constexpr uint32_t kM_envChain = kM_disable | kM_coeff | kM_envAtomic;
constexpr uint32_t kM_coeffChain = kM_coeff | kM_coeffAtomic;

struct Sink {
    const char* names[2];
    void* fn;
    uint32_t mask;
};
const Sink kSinks[] = {
    {{"_Z20RpClumpForAllAtomicsP7RpClumpPFP8RpAtomicS2_PvES3_",
      nullptr},
     reinterpret_cast<void*>(&rec_ClumpForAllAtomics),
     kM_disable | kM_coeff | kM_setEditable},
    {{"_Z25RpGeometryForAllMaterialsP10RpGeometryPFP10RpMaterialS2_PvES3_",
      nullptr},
     reinterpret_cast<void*>(&rec_GeometryForAllMaterials),
     kM_envChain | kM_coeffAtomic | kM_listAtomic},
    {{"_Z25RpMatFXMaterialGetEffectsPK10RpMaterial",
      "RpMatFXMaterialGetEffects"},
     reinterpret_cast<void*>(&rec_MatFXGetEffects),
     kM_envChain | kM_coeffAtomic | kM_matfx},
    {{"_Z25RpMatFXMaterialSetEffectsP10RpMaterial20RpMatFXMaterialFlags",
      "RpMatFXMaterialSetEffects"},
     reinterpret_cast<void*>(&rec_MatFXSetEffects), kM_envChain},
    {{"_Z29RpMatFXMaterialSetEnvMapFrameP10RpMaterialP7RwFrame",
      "RpMatFXMaterialSetEnvMapFrame"},
     reinterpret_cast<void*>(&rec_MatFXSetEnvMapFrame), kM_envChain},
    {{"_Z35RpMatFXMaterialSetEnvMapCoefficientP10RpMaterialf",
      "RpMatFXMaterialSetEnvMapCoefficient"},
     reinterpret_cast<void*>(&rec_MatFXSetEnvMapCoefficient),
     kM_envChain | kM_coeffAtomic},
    {{"_Z20RpMaterialSetTextureP10RpMaterialP9RwTexture", nullptr},
     reinterpret_cast<void*>(&rec_MaterialSetTexture), kM_envChain},
    {{"_ZN22TextureDatabaseRuntime11GetDatabaseEPKc", nullptr},
     reinterpret_cast<void*>(&rec_TxdGetDatabase), kM_findTex},
    {{"_ZN22TextureDatabaseRuntime8RegisterEPS_", nullptr},
     reinterpret_cast<void*>(&rec_TxdRegister), kM_findTex},
    {{"_ZN22TextureDatabaseRuntime10GetTextureEPKc", nullptr},
     reinterpret_cast<void*>(&rec_TxdGetTexture), kM_findTex},
};

struct DataSlot {
    const char* names[3];
    void* value[2];
    uint32_t mask;
};
const DataSlot kData[] = {
    {{"gpWhiteTexture", nullptr, nullptr},
     {&g_fix[0].whitePtr, &g_fix[1].whitePtr}, kM_envChain},
    {{"_ZL19pMatFxIdentityFrame",
      "_ZN12_GLOBAL__N_119pMatFxIdentityFrameE",
      "pMatFxIdentityFrame"},
     {&g_fix[0].identityPtr, &g_fix[1].identityPtr}, kM_envChain},
    {{"_ZL16gStoredMaterials",
      "_ZN12_GLOBAL__N_116gStoredMaterialsE", "gStoredMaterials"},
     {g_fix[0].stored, g_fix[1].stored}, kM_setEditable},
    {{"RwEngineInstance", nullptr, nullptr},
     {g_fix[0].engine, g_fix[1].engine}, kM_listAtomic},
};

bool setup(dt::Ctx& c, Sides& s, Fns& f, uint32_t want) {
    if (!c.pair("_ZN17CVehicleModelInfo13DisableEnvMapEv",
                f.disable[0], f.disable[1]) ||
        !c.pair("_ZN17CVehicleModelInfo14SetEnvMapCoeffEf",
                f.coeff[0], f.coeff[1]) ||
        !c.pair("_ZN17CVehicleModelInfo13FindTextureCBEPKc",
                f.findTex[0], f.findTex[1]) ||
        !c.pair("_ZN17CVehicleModelInfo25SetEnvironmentMapAtomicCBEP8RpAtomicPv",
                f.envAtomic[0], f.envAtomic[1]) ||
        !c.pair("_ZN17CVehicleModelInfo22SetEnvMapCoeffAtomicCBEP8RpAtomicPv",
                f.coeffAtomic[0], f.coeffAtomic[1]) ||
        !c.pair("_ZN17CVehicleModelInfo25GetEditableMaterialListCBEP8RpAtomicPv",
                f.listAtomic[0], f.listAtomic[1]) ||
        !c.pair("_ZN17CVehicleModelInfo20SetEditableMaterialsEP7RpClump",
                f.setEditable[0], f.setEditable[1]) ||
        !c.pair("_ZN17CVehicleModelInfo24GetMatFXEffectMaterialCBEP10RpMaterialPv",
                f.matfxEffect[0], f.matfxEffect[1]) ||
        !c.pair("_ZN17CVehicleModelInfo22SetEditableMaterialsCBEP8RpAtomicPv",
                f.editableAtomicCb[0], f.editableAtomicCb[1]) ||
        !c.pair("_ZN17CVehicleModelInfo19SetEnvironmentMapCBEP10RpMaterialPv",
                f.envMatCb[0], f.envMatCb[1]) ||
        !c.pair("_ZN17CVehicleModelInfo16SetEnvMapCoeffCBEP10RpMaterialPv",
                f.coeffMatCb[0], f.coeffMatCb[1]) ||
        !c.pair("_ZN17CVehicleModelInfo25GetEditableMaterialListCBEP10RpMaterialPv",
                f.listMatCb[0], f.listMatCb[1]))
        return false;
    g_fns = &f;
    bool ok = true;
    auto patchSlots = [&](int side, const std::string& name, void* value,
                          bool& found) {
        void* anchor = reinterpret_cast<void*>(f.disable[side]);
        for (void** slot : findGotSlots(anchor, name.c_str())) {
            found = true;
            bool dup = false;
            for (auto& p : s.patches) if (p.slot == slot) dup = true;
            if (dup) continue;
            s.patches.emplace_back();
            if (!s.patches.back().apply(slot, value)) ok = false;
        }
    };
    for (int side = 0; side < 2; ++side) {
        for (const Sink& sink : kSinks) {
            if (!(sink.mask & want)) continue;
            bool found = false;
            for (const char* name : sink.names) {
                if (!name) continue;
                if (side)
                    patchSlots(side, std::string("rev_") + name, sink.fn,
                               found);
                patchSlots(side, name, sink.fn, found);
            }
            c.check(found, (std::string("w57 slot GOT ") +
                            (side ? "rev " : "orig ") + sink.names[0])
                               .c_str());
            if (!found) ok = false;
        }
        for (const DataSlot& d : kData) {
            if (!(d.mask & want)) continue;
            bool found = false;
            for (const char* name : d.names) {
                if (!name) continue;
                if (side)
                    patchSlots(side, std::string("rev_") + name,
                               d.value[side], found);
                patchSlots(side, name, d.value[side], found);
            }
            c.check(found, (std::string("w57 slot GOT data ") +
                            (side ? "rev " : "orig ") + d.names[0])
                               .c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w57 GOT patch sink+global vehiclemodelinfo");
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
    for (const auto& line : logs[0]) joined += line + "\n";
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
    std::string s =
        "state(rwObject=" + tagPtr(rd<void*>(F.info, kPRwObject)) +
        ",matTexture=" + tagPtr(rd<void*>(F.material, kMatTexture)) +
        ",matColor=" + hexOff(rd<uint32_t>(F.material, kMatColor)) +
        ",dirt0=" + tagPtr(rd<void*>(F.info, kDirt)) +
        ",dirt1=" + tagPtr(rd<void*>(F.info, kDirt + 8)) +
        ",dirt2=" + tagPtr(rd<void*>(F.info, kDirt + 16)) +
        ",dirtCount=" + num(F.listData.dirtCount) +
        ",counts=" + num(F.listData.count[0]) + "/" +
        num(F.listData.count[1]) + "/" + num(F.listData.count[2]) +
        "/" + num(F.listData.count[3]) +
        ",stored0=" + tagPtr(F.stored[0].ptr) + "/" +
        num((long long)F.stored[0].size) + "/" +
        num((long long)F.stored[0].value) +
        ",stored1=" + tagPtr(F.stored[1].ptr) +
        ",stored2=" + tagPtr(F.stored[2].ptr) +
        ",stored3=" + tagPtr(F.stored[3].ptr) +
        ",white=" + tagPtr(F.whitePtr) +
        ",identity=" + tagPtr(F.identityPtr) +
        ",outInt=" + num(F.outInt) + ")";
    return s;
}

} // namespace wave57

// ------------------------------------------------------------- cases
DT_TEST(wave57, w57_disable_env,
        "_ZN17CVehicleModelInfo13DisableEnvMapEv") {
    using namespace wave57;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_disable)) return;
    auto run = [&](int side) {
        f.disable[side](g_fix[side].info);
        out(stateLine(side));
    };
    script(c,
           {"RpClumpForAllAtomics(CLUMP,cb=SetEnvironmentMapAtomicCB,"
            "data=0xffff)",
            "RpGeometryForAllMaterials(GEOMETRY,cb="
            "SetEnvironmentMapCB,data=0xffff)",
            "RpMatFXMaterialSetEffects(MATERIAL,0)",
            "invokeMaterialCb->MATERIAL", "invokeAtomicCb->ATOMIC"},
           {"RpMatFXMaterialGetEffects", "RpMaterialSetTexture"},
           "w57 disable rantai ffff", [&](int side) { run(side); });
    script(c, {"rwObject=null"}, {"RpClumpForAllAtomics"},
           "w57 disable clump null", [&](int side) {
               wr<void*>(g_fix[side].info, kPRwObject, nullptr);
               run(side);
           });
}

DT_TEST(wave57, w57_env_coeff,
        "_ZN17CVehicleModelInfo14SetEnvMapCoeffEf") {
    using namespace wave57;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_coeff)) return;
    auto run = [&](int side, float coeff) {
        f.coeff[side](g_fix[side].info, coeff);
        out(stateLine(side));
    };
    script(c,
           {"RpClumpForAllAtomics(CLUMP,cb=SetEnvMapCoeffAtomicCB,"
            "data=0xfa)",
            "RpMatFXMaterialGetEffects(MATERIAL)->2",
            "RpMatFXMaterialSetEnvMapCoefficient(MATERIAL," +
                fbits(0.25f) + ")"},
           {"RpMatFXMaterialSetEffects"},
           "w57 coeff 025 effects2", [&](int side) {
               g_pre.effects.set({2});
               run(side, 0.25f);
           });
    script(c, {"data=0xfa", "RpMatFXMaterialGetEffects(MATERIAL)->1"},
           {"SetEnvMapCoefficient"}, "w57 coeff effects1",
           [&](int side) {
               g_pre.effects.set({1});
               run(side, 0.25f);
           });
    script(c, {"data=0x1"}, {"SetEnvMapCoefficient"},
           "w57 coeff floor 00015", [&](int side) {
               g_pre.effects.set({0});
               run(side, 0.0015f);
           });
    script(c, {"rwObject=null"}, {"RpClumpForAllAtomics"},
           "w57 coeff clump null", [&](int side) {
               wr<void*>(g_fix[side].info, kPRwObject, nullptr);
               run(side, 0.25f);
           });
}

DT_TEST(wave57, w57_find_texture,
        "_ZN17CVehicleModelInfo13FindTextureCBEPKc") {
    using namespace wave57;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_findTex)) return;
    auto run = [&](int side, const char* name) {
        void* ret = f.findTex[side](name);
        out("ret=" + tagPtr(ret));
        out(stateLine(side));
    };
    script(c,
           {"TextureDatabaseRuntime::GetDatabase(\"txd\")->DATABASE",
            "TextureDatabaseRuntime::Register(DATABASE)",
            "TextureDatabaseRuntime::GetTexture(\"vehiclegrunge256\")"
            "->TEXTURE",
            "ret=TEXTURE"},
           {}, "w57 findtex ada",
           [&](int side) { run(side, "vehiclegrunge256"); });
    script(c, {"GetTexture(\"tidakada\")->null", "ret=null"}, {},
           "w57 findtex null", [&](int side) {
               g_pre.texMode = 0;
               run(side, "tidakada");
           });
    script(c, {"GetTexture(\"\")->TEXTURE", "ret=TEXTURE"}, {},
           "w57 findtex nama kosong",
           [&](int side) { run(side, ""); });
}

DT_TEST(wave57, w57_env_atomic,
        "_ZN17CVehicleModelInfo25SetEnvironmentMapAtomicCBEP8RpAtomicPv") {
    using namespace wave57;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_envAtomic)) return;
    auto run = [&](int side, void* data) {
        void* ret = f.envAtomic[side](g_fix[side].atomic, data);
        out("ret=" + tagPtr(ret));
        out(stateLine(side));
    };
    script(c,
           {"RpGeometryForAllMaterials(GEOMETRY,cb="
            "SetEnvironmentMapCB,data=0xffff)",
            "RpMatFXMaterialSetEffects(MATERIAL,0)", "ret=ATOMIC"},
           {"RpMatFXMaterialGetEffects"}, "w57 envatomic ffff",
           [&](int side) {
               run(side, reinterpret_cast<void*>(
                             static_cast<uintptr_t>(0xFFFF)));
           });
    script(c,
           {"RpMatFXMaterialGetEffects(MATERIAL)->2",
            "RpMatFXMaterialSetEnvMapFrame(MATERIAL,IDENTITYFRAME)",
            "RpMaterialSetTexture(MATERIAL,WHITETEX)",
            "RpMatFXMaterialSetEnvMapCoefficient(MATERIAL," +
                fbits(0.25f) + ")",
            "matTexture=WHITETEX", "ret=ATOMIC"},
           {}, "w57 envatomic effects2 texture null",
           [&](int side) {
               g_pre.effects.set({2});
               run(side, nullptr);
           });
    script(c,
           {"RpMatFXMaterialSetEnvMapFrame(MATERIAL,IDENTITYFRAME)",
            "matTexture=TEXTURE"},
           {"RpMaterialSetTexture"},
           "w57 envatomic effects2 texture ada", [&](int side) {
               wr<void*>(g_fix[side].material, kMatTexture,
                         g_fix[side].texture);
               g_pre.effects.set({2});
               run(side, nullptr);
           });
    script(c, {"RpMatFXMaterialGetEffects(MATERIAL)->3", "ret=ATOMIC"},
           {"SetEnvMapFrame", "SetEnvMapCoefficient",
            "RpMaterialSetTexture"},
           "w57 envatomic effects3", [&](int side) {
               g_pre.effects.set({3});
               run(side, nullptr);
           });
}

DT_TEST(wave57, w57_coeff_atomic,
        "_ZN17CVehicleModelInfo22SetEnvMapCoeffAtomicCBEP8RpAtomicPv") {
    using namespace wave57;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_coeffAtomic)) return;
    auto run = [&](int side, uintptr_t data) {
        void* ret = f.coeffAtomic[side](
            g_fix[side].atomic, reinterpret_cast<void*>(data));
        out("ret=" + tagPtr(ret));
        out(stateLine(side));
    };
    script(c,
           {"RpGeometryForAllMaterials(GEOMETRY,cb="
            "SetEnvMapCoeffCB,data=0xfa)",
            "RpMatFXMaterialSetEnvMapCoefficient(MATERIAL," +
                fbits(250.0f / 1000.0f) + ")",
            "ret=ATOMIC"},
           {}, "w57 coeffatomic 250", [&](int side) {
               g_pre.effects.set({2});
               run(side, 250);
           });
    script(c,
           {"RpMatFXMaterialSetEnvMapCoefficient(MATERIAL," +
            fbits(1.0f / 1000.0f) + ")"},
           {}, "w57 coeffatomic 1", [&](int side) {
               g_pre.effects.set({2});
               run(side, 1);
           });
    script(c,
           {"RpMatFXMaterialSetEnvMapCoefficient(MATERIAL," +
            fbits(0.0f) + ")"},
           {}, "w57 coeffatomic 0", [&](int side) {
               g_pre.effects.set({2});
               run(side, 0);
           });
    script(c, {"RpMatFXMaterialGetEffects(MATERIAL)->0", "ret=ATOMIC"},
           {"SetEnvMapCoefficient"}, "w57 coeffatomic effects0",
           [&](int side) {
               g_pre.effects.set({0});
               run(side, 250);
           });
}

DT_TEST(wave57, w57_editable_list_atomic,
        "_ZN17CVehicleModelInfo25GetEditableMaterialListCBEP8RpAtomicPv") {
    using namespace wave57;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_listAtomic)) return;
    auto run = [&](int side) {
        void* ret = f.listAtomic[side](g_fix[side].atomic,
                                       &g_fix[side].listData);
        out("ret=" + tagPtr(ret));
        out(stateLine(side));
    };
    script(c,
           {"RpGeometryForAllMaterials(GEOMETRY,cb="
            "GetEditableMaterialListCB(material),data=LISTDATA)",
            "EngineCompare(\"vehiclegrunge256\","
            "\"vehiclegrunge256\")->0",
            "dirt0=MATERIAL", "dirtCount=1", "ret=ATOMIC"},
           {}, "w57 listatomic grunge", [&](int side) {
               wr<void*>(g_fix[side].material, kMatTexture,
                         g_fix[side].texture);
               run(side);
           });
    script(c,
           {"EngineCompare(\"lainnya\",\"vehiclegrunge256\")->-1",
            "dirt0=GEOMETRY", "dirtCount=0"},
           {}, "w57 listatomic nama lain", [&](int side) {
               std::strncpy(g_fix[side].texName, "lainnya",
                            sizeof g_fix[side].texName - 1);
               wr<void*>(g_fix[side].material, kMatTexture,
                         g_fix[side].texture);
               run(side);
           });
    script(c, {"dirt0=GEOMETRY", "dirtCount=0", "ret=ATOMIC"},
           {"EngineCompare"}, "w57 listatomic texture null",
           [&](int side) { run(side); });
    script(c, {"dirt2=MATERIAL", "dirtCount=3"}, {},
           "w57 listatomic dirt indeks2", [&](int side) {
               g_fix[side].listData.dirtCount = 2;
               wr<void*>(g_fix[side].material, kMatTexture,
                         g_fix[side].texture);
               run(side);
           });
}

DT_TEST(wave57, w57_set_editable,
        "_ZN17CVehicleModelInfo20SetEditableMaterialsEP7RpClump") {
    using namespace wave57;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_setEditable)) return;
    auto run = [&](int side, void* clump) {
        f.setEditable[side](clump);
        out(stateLine(side));
    };
    script(c,
           {"RpClumpForAllAtomics(CLUMP,cb="
            "SetEditableMaterialsCB(atomic),data=cursor=STORED)",
            "cursorAdvance=0->STORED", "stored0=null/100/200",
            "stored1=GEOMETRY"},
           {}, "w57 seteditable advance0",
           [&](int side) { run(side, g_fix[side].clump); });
    script(c,
           {"cursorAdvance=2->STORED+0x30", "stored0=GEOMETRY",
            "stored1=GEOMETRY", "stored2=null", "stored3=GEOMETRY"},
           {}, "w57 seteditable advance2", [&](int side) {
               g_pre.cursorAdvance = 2;
               run(side, g_fix[side].clump);
           });
    script(c,
           {"RpClumpForAllAtomics(null,cb="
            "SetEditableMaterialsCB(atomic),data=cursor=STORED)",
            "cursorAdvance=1->STORED+0x18", "stored1=null"},
           {}, "w57 seteditable clump null", [&](int side) {
               g_pre.cursorAdvance = 1;
               run(side, nullptr);
           });
}

DT_TEST(wave57, w57_matfx_effect,
        "_ZN17CVehicleModelInfo24GetMatFXEffectMaterialCBEP10RpMaterialPv") {
    using namespace wave57;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_matfx)) return;
    auto run = [&](int side) {
        void* ret = f.matfxEffect[side](g_fix[side].material,
                                        &g_fix[side].outInt);
        out("ret=" + tagPtr(ret));
        out(stateLine(side));
    };
    script(c,
           {"RpMatFXMaterialGetEffects(MATERIAL)->0", "ret=MATERIAL",
            "outInt=-7"},
           {}, "w57 matfx effects0", [&](int side) {
               g_pre.effects.set({0});
               run(side);
           });
    script(c,
           {"RpMatFXMaterialGetEffects(MATERIAL)->2", "ret=null",
            "outInt=2"},
           {}, "w57 matfx effects2 dua kali", [&](int side) {
               g_pre.effects.set({2, 2});
               run(side);
           });
    script(c,
           {"RpMatFXMaterialGetEffects(MATERIAL)->5",
            "RpMatFXMaterialGetEffects(MATERIAL)->7", "outInt=7"},
           {}, "w57 matfx out panggilan kedua", [&](int side) {
               g_pre.effects.set({5, 7});
               run(side);
           });
}
