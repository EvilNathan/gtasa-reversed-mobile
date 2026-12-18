// Differential A/B wave 58: upgrade parsial gelombang 28 --
// cluster CVehicleModelInfo kecil berikutnya (8 simbol,
// 696 byte: ShutdownEnvironmentMaps/
// GetOriginalCompPosition/SetEnvMapCoeffCB/
// CollapseFramesCB/SetEditableMaterialsCB(RpAtomic*)/
// LoadEnvironmentMaps/GetEditableMaterialListCB(RpMaterial*)/
// HideDamagedAtomicCB).
// HEAD c84b7db (wave57), verified 12.636/18.265.
//
// Asal parsial: proposals/fclass/models.md memberi
// kedelapan simbol ini kelas parsial (B) (pohon
// RwFrame/clump/material RW + plugin offset atau
// TXD/file). Alasan itu gugur dengan perekam GOT pola
// wave37-57: 16 sink diganti perekam preset/queue lewat
// slot GOT di kedua DSO (kandidat nama: mangled ledger,
// nama polos extern-"C" MatFX di rev, varian
// SetCurrentTxd EiPv/EiPKc, dan awalan "rev_" untuk sisi
// rev; semua slot yang ditemukan dipatch), dan 3 global
// data (gpWhiteTexture, pMatFxIdentityFrame,
// RwEngineInstance) dialihkan lewat slot GOT-nya ke
// storage fabrikasi per sisi (kandidat nama global
// anonim _ZL.../_ZN12_GLOBAL__N_1.../polos). Setup per
// case hanya mematch sink/global mask case itu, jadi
// slot yang hilang hanya menggagalkan case terkait.
// Tidak ada clump/frame/material/TXD hidup: semua yang
// disentuh badan adalah log perekam + storage
// fabrikasi (info 0x6B0, clump/atomic/geometry/
// material/texture/frame, engine table dengan compare
// perekam di +0x210). Callback tak-terklaim
// (MoveObjectsCB/RemoveWindowAlphaCB/
// SetEditableMaterialsCB(RpMaterial*) 752 byte) TIDAK
// dijalankan perekam: identitasnya terbukti dari label
// alamat pair kedua sisi pada argumen perekam, dan
// badan teramati dari argumen + state fabrikasi.
// CollapseFramesCB diteruskan sebagai callback ke
// perekam RwFrameForAllChildren dan TIDAK dijalankan
// ulang (rekursi traversal bukan badan case ini);
// labelnya membuktikan identitas self-callback.
// Semantik perekam yang memutasi: tidak ada -- semua
// perekam hanya mencatat + mengembalikan preset
// (frame GetFrameFromId, effects, atomic id, slot TXD,
// texture RwTextureRead, nama node, compare engine
// strcmp ternormalisasi -1/0/1; badan hanya menguji
// ==0). Perilaku di seberang sink (traversal RW,
// MatFX, TXD store, visibility plugin sungguhan)
// bukan badan fungsi-fungsi ini dan tidak diklaim;
// model-check hadir+absen per skrip memastikan kedua
// sisi yang sama-sama no-op/gagal seeding tidak lulus
// diam-diam.
//
// Ditolak: seluruh daftar hindari wave39-57 tetap:
// CCheat, NVEvent, RwIm2D/CFont, jpeg, deflate,
// png_image, mpg123, OpenAL/OAL, NvAPK, RQ,
// CdStream/CStreaming, EmuRenderTarget/barstate/
// ImplShader/EmuShader, InteriorShop/BreakObject/
// clouds/fluff, Rs*/skeleton, baintogl, RQES2,
// CGlass/C3dMarkers/CMirrors, im3dpipe, callback
// traversal CClumpModelInfo/VehicleFree/Vehicle
// (pohon RwFrame/RwObject + plugin offset -- cluster
// ini bukan itu: callback dispatch/material/frame
// satu fixture info/clump/material/frame, tanpa
// traversal), CustomBuilding, RwRenderState,
// OpenGLLights, CShadowCamera/RealTimeShadow/
// specialfx, TextureDatabaseRuntime, PlantMgr/
// PostEffects/WaterLevel, Grass, CarPlate,
// CFileLoader, CAEAudioHardware, p2core, ProcObjects,
// MP3Bank, AEStream, ColStore/IplStore, Shopping, D0
// (termasuk CVehicleModelInfo::~D0 4 byte di cluster
// ini), CRope, CCollision, CAEPedSpeech,
// Interior_c/Group, CPlayerInfo, Fire/Projectile/
// Coronas/InteriorOffice, Events/Main/Entity/
// Renderer/World (termasuk CEventHandler 8/1.612),
// HandObject/PedModelInfo/ClumpLoad/Roadsign/
// MobileMenu, nested Init, loader Init_overlay, sisa
// CObject/CCarCtrl/CCamera/CCam/CVehicleModelInfo
// besar, LoadPathSplines, subset mahal CWeapon/
// CShadows/CPhysical/CAEVehicleAudioEntity.
// Pembanding termurah dinilai ulang dari ledger
// (subset 8 simbol terkecil per class tanpa D0, di
// luar daftar hindari): CVehicleModelInfo berikutnya
// 8/696 -- pembanding lain semuanya daftar hindari
// (CPostEffects 440, CClumpModelInfo 460,
// CAEAudioHardware 752, CStreaming 760, EmuShader 828,
// CObject 864, CFileLoader 924, CWaterLevel 960,
// CEntity 1.000, CPlayerInfo 1.064, OALSource 1.100,
// InteriorGroup_c 1.240, Interior_c 1.280, CGlass
// 1.376, CRenderer 1.432, CEventHandler 1.612,
// CShadowCamera 1.628, CWorld 1.720,
// TextureDatabaseRuntime 1.796, CWeapon 1.880)
// sampai CAERadioTrackManager 8/5.212 yang badannya
// besar per simbol. Sisa CVehicleModelInfo yang TIDAK
// diambil: SetRenderPipelines/SetEnvironmentMapCB/
// SetAtomicRendererCB*/SetAtomicRenderCallbacks/
// SetCarCustomPlate/GetWheelPosn/ReduceMaterials/
// FindEditableMaterialList/SetVehicleComponentFlags/
// SetupCommonData/CreateInstance/SetClump/
// SetEditableMaterialsCB(RpMaterial*)/loader
// colours/upgrades/PreprocessHierarchy -- gelombang
// berikutnya. Simbol CVehicleModelInfo kelas langsung
// proposal dan klaim wave57 sudah diklaim gelombang
// sebelumnya, tidak diambil ulang.
//
// Klaim file ini: 8 simbol, 8 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger +
// status-overrides.csv + seluruh native/tests/*.cpp
// dengan regex gen_includes.py saat file ini ditulis:
// sisa belum-terklaim 1.786 baris / 1.762 nama unik,
// klaim qualified hanya menutup baris alamatnya;
// sesudah file ini 1.778 baris / 1.754 nama), dipanggil
// literal di body case-nya pada cabang pembentuk
// badannya:
//   w58_shutdown_env
//     CVehicleModelInfo::ShutdownEnvironmentMaps
//       0x4607C0
//   w58_orig_comp_pos
//     CVehicleModelInfo::GetOriginalCompPosition
//       0x45FC40
//   w58_coeff_cb
//     CVehicleModelInfo::SetEnvMapCoeffCB 0x4608B8
//   w58_collapse_frames
//     CVehicleModelInfo::CollapseFramesCB 0x45F2E4
//   w58_editable_atomic
//     CVehicleModelInfo::SetEditableMaterialsCB
//       (RpAtomic*) 0x460350
//   w58_load_env
//     CVehicleModelInfo::LoadEnvironmentMaps 0x46075C
//   w58_editable_list_mat
//     CVehicleModelInfo::GetEditableMaterialListCB
//       (RpMaterial*) 0x460434
//   w58_hide_damaged
//     CVehicleModelInfo::HideDamagedAtomicCB 0x45F358
//
// Cakupan cabang:
// - ShutdownEnvironmentMaps: white+identity ada ->
//   RwTextureDestroy(white) lalu RwFrameDestroy
//   (identity), kedua global null; identity null ->
//   tanpa RwFrameDestroy; white null tetap
//   RwTextureDestroy(null) (quirk tanpa null check).
// - GetOriginalCompPosition: GetFrameFromId(clump,id)
//   preset frame -> pos = frame modelling.pos
//   (frame+0x50) eksak bit, ret true; preset null ->
//   ret false, pos utuh; id lain diteruskan apa adanya.
// - SetEnvMapCoeffCB: effects=2 data 250/1/0 ->
//   coefficient data/1000 eksak bit; effects=0/1 ->
//   tanpa coefficient; ret material selalu.
// - CollapseFramesCB: urutan ForAllChildren(frame,
//   CollapseFramesCB, data) -> ForAllObjects(frame,
//   MoveObjectsCB, data) -> RwFrameDestroy(frame),
//   ret frame (quirk frame hancur); data null/penanda.
// - SetEditableMaterialsCB(atomic): flags&4=0 ->
//   tanpa sink; flags&4 id tanpa 0x1000 -> satu
//   GeometryForAll(SetEditableMaterialsCB(material));
//   id 0x1000 -> RemoveWindowAlphaCB dulu lalu
//   SetEditableMaterialsCB(material); data cursor
//   diteruskan; ret atomic.
// - LoadEnvironmentMaps: FindTxdSlot("particle") ->
//   Push -> SetCurrentTxd(slot,null); white null ->
//   RwTextureRead("white",null), global=white,
//   byte white+0x60=2; white ada -> tanpa Read,
//   byte utuh; Pop selalu terakhir.
// - GetEditableMaterialListCB(material): nama texture
//   "vehiclegrunge256" -> compare 0,
//   dirt[dirtCount++]=material (indeks 0 dan 2); nama
//   lain -> compare !=0 tanpa simpan; texture null ->
//   tanpa compare; ret material.
// - HideDamagedAtomicCB: nama "_dam" -> flags=0 +
//   SetAtomicFlag(atomic,2); "_ok" -> SetAtomicFlag
//   (atomic,1) flags utuh; nama lain -> tanpa
//   SetAtomicFlag; "_dam_ok" cabang _dam menang;
//   ret atomic.
//
// Kalau slot GOT sink/global wajib mana pun tidak ada
// di salah satu DSO (panggilan/akses langsung / nama
// slot di luar kandidat), setup case terkait gagal
// eksplisit: klaim tidak diturunkan ke bukti
// state-akhir saja dan simbol tetap reversed.
//
// BELUM TERBUKTI: belum di-build/dijalankan di
// perangkat (tugas worker: tulis saja, jangan
// build/run/commit); keberadaan slot GOT ke-16 sink
// + 3 global di kedua DSO dan nama slot rev-nya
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

namespace wave58 {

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
    kAtomicFlags = 0x02, // RpAtomic object flags (uint8)
    kAtomicFrame = 0x08, // RpAtomic frame
    kAtomicGeom = 0x30,  // RpAtomic::geometry
    kFramePos = 0x50,    // RwFrame modelling (0x20) + pos (0x30)
    kMatTexture = 0x00,  // RpMaterial texture
    kTexName = 0x20,     // RwTexture name ptr
    kWhiteByte = 0x60,   // byte LoadEnvironmentMaps tulis = 2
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
    alignas(16) unsigned char frame[0xC8];
    alignas(16) unsigned char geometry[0x40];
    alignas(16) unsigned char material[0x40];
    alignas(16) unsigned char texture[0x80];
    alignas(16) unsigned char whiteTex[0x80];
    alignas(16) unsigned char identityFrame[0xC8];
    alignas(16) unsigned char engine[0x300];
    ListData listData;
    void* cursor = nullptr;
    void* whitePtr = nullptr;
    void* identityPtr = nullptr;
    float pos[3];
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
        {F.frame, sizeof F.frame, "FRAME"},
        {F.geometry, sizeof F.geometry, "GEOMETRY"},
        {F.material, sizeof F.material, "MATERIAL"},
        {F.texture, sizeof F.texture, "TEXTURE"},
        {F.whiteTex, sizeof F.whiteTex, "WHITETEX"},
        {F.identityFrame, sizeof F.identityFrame, "IDENTITYFRAME"},
        {F.engine, sizeof F.engine, "ENGINE"},
        {reinterpret_cast<const unsigned char*>(&F.listData),
         sizeof F.listData, "LISTDATA"},
        {reinterpret_cast<const unsigned char*>(&F.cursor),
         sizeof F.cursor, "CURSOR"},
        {reinterpret_cast<const unsigned char*>(F.pos), sizeof F.pos,
         "POS"},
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
    uint32_t atomicId = 0;
    int32_t txdSlot = 7;
    bool frameFound = true;
    const char* nodeName = "chassis";
};
Preset g_pre;
void resetRun() {
    g_out.clear();
    g_pre = Preset{};
}

using VoidFn = void (*)();
using CompPosFn = bool (*)(void*, float*, int32_t);
using MaterialCbFn = void* (*)(void*, void*);
using FrameCbFn = void* (*)(void*, void*);
using AtomicCbFn = void* (*)(void*, void*);
struct Fns {
    VoidFn shutdownEnv[2];
    CompPosFn compPos[2];
    MaterialCbFn coeffCb[2];
    FrameCbFn collapse[2];
    AtomicCbFn editableAtomic[2];
    VoidFn loadEnv[2];
    MaterialCbFn listMat[2];
    AtomicCbFn hideDamaged[2];
    // Callback tak-terklaim: hanya label identitas.
    void* moveObjects[2];
    void* removeAlpha[2];
    void* editableMat[2];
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
        {{reinterpret_cast<void*>(g_fns->collapse[0]),
          reinterpret_cast<void*>(g_fns->collapse[1])},
         "CollapseFramesCB"},
        {{g_fns->moveObjects[0], g_fns->moveObjects[1]},
         "MoveObjectsCB"},
        {{g_fns->removeAlpha[0], g_fns->removeAlpha[1]},
         "RemoveWindowAlphaCB"},
        {{g_fns->editableMat[0], g_fns->editableMat[1]},
         "SetEditableMaterialsCB(material)"},
    };
    for (const Named& n : named)
        if (cb == n.fn[g_side]) return n.name;
    return "BADCB";
}

// ---------------------------------------------------------- perekam
void rec_TextureDestroy(void* texture) {
    out("RwTextureDestroy(" + tagPtr(texture) + ")");
}
void rec_FrameDestroy(void* frame) {
    out("RwFrameDestroy(" + tagPtr(frame) + ")");
}
void* rec_GetFrameFromId(void* clump, int32_t id) {
    void* ret = g_pre.frameFound ? (void*)g_fix[g_side].frame : nullptr;
    out("CClumpModelInfo::GetFrameFromId(" + tagPtr(clump) + "," +
        num(id) + ")->" + tagPtr(ret));
    return ret;
}
int32_t rec_MatFXGetEffects(const void* material) {
    std::string mark;
    int ret = g_pre.effects.next(0, mark);
    out("RpMatFXMaterialGetEffects(" + tagPtr(material) + ")->" +
        num(ret) + mark);
    return ret;
}
void* rec_MatFXSetEnvMapCoefficient(void* material, float coeff) {
    out("RpMatFXMaterialSetEnvMapCoefficient(" + tagPtr(material) +
        "," + fbits(coeff) + ")");
    return material;
}
void* rec_FrameForAllChildren(void* frame, FrameCbFn cb, void* data) {
    out("RwFrameForAllChildren(" + tagPtr(frame) + ",cb=" +
        tagCb(reinterpret_cast<void*>(cb)) + ",data=" +
        tagPtr(data) + ")");
    return frame;
}
void* rec_FrameForAllObjects(void* frame, void* cb, void* data) {
    out("RwFrameForAllObjects(" + tagPtr(frame) + ",cb=" + tagCb(cb) +
        ",data=" + tagPtr(data) + ")");
    return frame;
}
uint32_t rec_VPGetAtomicId(void* atomic) {
    out("CVisibilityPlugins::GetAtomicId(" + tagPtr(atomic) + ")->" +
        hexOff(g_pre.atomicId));
    return g_pre.atomicId;
}
void* rec_GeometryForAllMaterials(void* geometry, MaterialCbFn cb,
                                  void* data) {
    out("RpGeometryForAllMaterials(" + tagPtr(geometry) + ",cb=" +
        tagCb(reinterpret_cast<void*>(cb)) + ",data=" + tagPtr(data) +
        ")");
    return geometry;
}
int32_t rec_TxdFindSlot(const char* name) {
    out(std::string("CTxdStore::FindTxdSlot(\"") + name + "\")->" +
        num(g_pre.txdSlot));
    return g_pre.txdSlot;
}
void rec_TxdPush() { out("CTxdStore::PushCurrentTxd()"); }
void rec_TxdPop() { out("CTxdStore::PopCurrentTxd()"); }
void rec_TxdSetCurrent(int32_t slot, const void* name) {
    out("CTxdStore::SetCurrentTxd(" + num(slot) + "," +
        (name ? std::string("\"") + (const char*)name + "\""
              : std::string("null")) +
        ")");
}
void* rec_TextureRead(const char* name, const char* mask) {
    out(std::string("RwTextureRead(\"") + name + "\"," +
        (mask ? std::string("\"") + mask + "\"" : std::string("null")) +
        ")->WHITETEX");
    return g_fix[g_side].whiteTex;
}
const char* rec_GetFrameNodeName(void* frame) {
    out("GetFrameNodeName(" + tagPtr(frame) + ")->\"" +
        g_pre.nodeName + "\"");
    return g_pre.nodeName;
}
void rec_VPSetAtomicFlag(void* atomic, uint16_t flag) {
    out("CVisibilityPlugins::SetAtomicFlag(" + tagPtr(atomic) + "," +
        num(flag) + ")");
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
    wr<uint8_t>(F.atomic, kAtomicFlags, 0xFF);
    wr<void*>(F.atomic, kAtomicFrame, F.frame);
    wr<void*>(F.atomic, kAtomicGeom, F.geometry);
    wr<float>(F.frame, kFramePos, 1.5f);
    wr<float>(F.frame, kFramePos + 4, -2.25f);
    wr<float>(F.frame, kFramePos + 8, 3.75f);
    wr<void*>(F.material, kMatTexture, nullptr);
    std::strncpy(F.texName, "vehiclegrunge256", sizeof F.texName - 1);
    F.texName[sizeof F.texName - 1] = '\0';
    wr<const char*>(F.texture, kTexName, F.texName);
    wr<uint8_t>(F.whiteTex, kWhiteByte, 0x5A);
    std::memset(F.engine, 0, sizeof F.engine);
    wr<void*>(F.engine, 0x210,
              reinterpret_cast<void*>(&rec_EngineCompare));
    F.listData.info = F.info;
    for (int i = 0; i < 4; ++i) F.listData.count[i] = 10 + i;
    F.listData.dirtCount = 0;
    F.listData.pad = 77;
    F.cursor = F.geometry;
    F.whitePtr = F.whiteTex;
    F.identityPtr = F.identityFrame;
    F.pos[0] = 9.0f;
    F.pos[1] = 8.0f;
    F.pos[2] = 7.0f;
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

constexpr uint32_t kM_shutdown = 1u << 0;
constexpr uint32_t kM_compPos = 1u << 1;
constexpr uint32_t kM_coeffCb = 1u << 2;
constexpr uint32_t kM_collapse = 1u << 3;
constexpr uint32_t kM_editable = 1u << 4;
constexpr uint32_t kM_load = 1u << 5;
constexpr uint32_t kM_listMat = 1u << 6;
constexpr uint32_t kM_hide = 1u << 7;

struct Sink {
    const char* names[3];
    void* fn;
    uint32_t mask;
};
const Sink kSinks[] = {
    {{"_Z16RwTextureDestroyP9RwTexture", nullptr, nullptr},
     reinterpret_cast<void*>(&rec_TextureDestroy), kM_shutdown},
    {{"_Z14RwFrameDestroyP7RwFrame", nullptr, nullptr},
     reinterpret_cast<void*>(&rec_FrameDestroy),
     kM_shutdown | kM_collapse},
    {{"_ZN15CClumpModelInfo14GetFrameFromIdEP7RpClumpi", nullptr,
      nullptr},
     reinterpret_cast<void*>(&rec_GetFrameFromId), kM_compPos},
    {{"_Z25RpMatFXMaterialGetEffectsPK10RpMaterial",
      "RpMatFXMaterialGetEffects", nullptr},
     reinterpret_cast<void*>(&rec_MatFXGetEffects), kM_coeffCb},
    {{"_Z35RpMatFXMaterialSetEnvMapCoefficientP10RpMaterialf",
      "RpMatFXMaterialSetEnvMapCoefficient", nullptr},
     reinterpret_cast<void*>(&rec_MatFXSetEnvMapCoefficient),
     kM_coeffCb},
    {{"_Z21RwFrameForAllChildrenP7RwFramePFS0_S0_PvES1_", nullptr,
      nullptr},
     reinterpret_cast<void*>(&rec_FrameForAllChildren), kM_collapse},
    {{"_Z20RwFrameForAllObjectsP7RwFramePFP8RwObjectS2_PvES3_",
      nullptr, nullptr},
     reinterpret_cast<void*>(&rec_FrameForAllObjects), kM_collapse},
    {{"_ZN18CVisibilityPlugins11GetAtomicIdEP8RpAtomic", nullptr,
      nullptr},
     reinterpret_cast<void*>(&rec_VPGetAtomicId), kM_editable},
    {{"_Z25RpGeometryForAllMaterialsP10RpGeometryPFP10RpMaterialS2_PvES3_",
      nullptr, nullptr},
     reinterpret_cast<void*>(&rec_GeometryForAllMaterials),
     kM_editable},
    {{"_ZN9CTxdStore11FindTxdSlotEPKc", nullptr, nullptr},
     reinterpret_cast<void*>(&rec_TxdFindSlot), kM_load},
    {{"_ZN9CTxdStore14PushCurrentTxdEv", nullptr, nullptr},
     reinterpret_cast<void*>(&rec_TxdPush), kM_load},
    {{"_ZN9CTxdStore13PopCurrentTxdEv", nullptr, nullptr},
     reinterpret_cast<void*>(&rec_TxdPop), kM_load},
    {{"_ZN9CTxdStore13SetCurrentTxdEiPKc",
      "_ZN9CTxdStore13SetCurrentTxdEiPv", nullptr},
     reinterpret_cast<void*>(&rec_TxdSetCurrent), kM_load},
    {{"_Z13RwTextureReadPKcS0_", nullptr, nullptr},
     reinterpret_cast<void*>(&rec_TextureRead), kM_load},
    {{"_Z16GetFrameNodeNameP7RwFrame", nullptr, nullptr},
     reinterpret_cast<void*>(&rec_GetFrameNodeName), kM_hide},
    {{"_ZN18CVisibilityPlugins13SetAtomicFlagEP8RpAtomict", nullptr,
      nullptr},
     reinterpret_cast<void*>(&rec_VPSetAtomicFlag), kM_hide},
};

struct DataSlot {
    const char* names[3];
    void* value[2];
    uint32_t mask;
};
const DataSlot kData[] = {
    {{"gpWhiteTexture", nullptr, nullptr},
     {&g_fix[0].whitePtr, &g_fix[1].whitePtr},
     kM_shutdown | kM_load},
    {{"_ZL19pMatFxIdentityFrame",
      "_ZN12_GLOBAL__N_119pMatFxIdentityFrameE",
      "pMatFxIdentityFrame"},
     {&g_fix[0].identityPtr, &g_fix[1].identityPtr}, kM_shutdown},
    {{"RwEngineInstance", nullptr, nullptr},
     {g_fix[0].engine, g_fix[1].engine}, kM_listMat},
};

bool setup(dt::Ctx& c, Sides& s, Fns& f, uint32_t want) {
    if (!c.pair("_ZN17CVehicleModelInfo23ShutdownEnvironmentMapsEv",
                f.shutdownEnv[0], f.shutdownEnv[1]) ||
        !c.pair("_ZN17CVehicleModelInfo23GetOriginalCompPositionER7CVectori",
                f.compPos[0], f.compPos[1]) ||
        !c.pair("_ZN17CVehicleModelInfo16SetEnvMapCoeffCBEP10RpMaterialPv",
                f.coeffCb[0], f.coeffCb[1]) ||
        !c.pair("_ZN17CVehicleModelInfo16CollapseFramesCBEP7RwFramePv",
                f.collapse[0], f.collapse[1]) ||
        !c.pair("_ZN17CVehicleModelInfo22SetEditableMaterialsCBEP8RpAtomicPv",
                f.editableAtomic[0], f.editableAtomic[1]) ||
        !c.pair("_ZN17CVehicleModelInfo19LoadEnvironmentMapsEv",
                f.loadEnv[0], f.loadEnv[1]) ||
        !c.pair("_ZN17CVehicleModelInfo25GetEditableMaterialListCBEP10RpMaterialPv",
                f.listMat[0], f.listMat[1]) ||
        !c.pair("_ZN17CVehicleModelInfo19HideDamagedAtomicCBEP8RpAtomicPv",
                f.hideDamaged[0], f.hideDamaged[1]) ||
        !c.pair("_ZN17CVehicleModelInfo13MoveObjectsCBEP8RwObjectPv",
                f.moveObjects[0], f.moveObjects[1]) ||
        !c.pair("_Z19RemoveWindowAlphaCBP10RpMaterialPv",
                f.removeAlpha[0], f.removeAlpha[1]) ||
        !c.pair("_ZN17CVehicleModelInfo22SetEditableMaterialsCBEP10RpMaterialPv",
                f.editableMat[0], f.editableMat[1]))
        return false;
    g_fns = &f;
    bool ok = true;
    auto patchSlots = [&](int side, const std::string& name, void* value,
                          bool& found) {
        void* anchor = reinterpret_cast<void*>(f.shutdownEnv[side]);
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
            c.check(found, (std::string("w58 slot GOT ") +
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
            c.check(found, (std::string("w58 slot GOT data ") +
                            (side ? "rev " : "orig ") + d.names[0])
                               .c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w58 GOT patch sink+global vehiclemodelinfo");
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
        ",flags=" + num(rd<uint8_t>(F.atomic, kAtomicFlags)) +
        ",matTexture=" + tagPtr(rd<void*>(F.material, kMatTexture)) +
        ",dirt0=" + tagPtr(rd<void*>(F.info, kDirt)) +
        ",dirt1=" + tagPtr(rd<void*>(F.info, kDirt + 8)) +
        ",dirt2=" + tagPtr(rd<void*>(F.info, kDirt + 16)) +
        ",dirtCount=" + num(F.listData.dirtCount) +
        ",white=" + tagPtr(F.whitePtr) +
        ",identity=" + tagPtr(F.identityPtr) +
        ",whiteByte=" + num(rd<uint8_t>(F.whiteTex, kWhiteByte)) +
        ",pos=" + fbits(F.pos[0]) + "/" + fbits(F.pos[1]) + "/" +
        fbits(F.pos[2]) + ",cursor=" + tagPtr(F.cursor) + ")";
    return s;
}

} // namespace wave58

// ------------------------------------------------------------- cases
DT_TEST(wave58, w58_shutdown_env,
        "_ZN17CVehicleModelInfo23ShutdownEnvironmentMapsEv") {
    using namespace wave58;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_shutdown)) return;
    auto run = [&](int side) {
        f.shutdownEnv[side]();
        out(stateLine(side));
    };
    script(c,
           {"RwTextureDestroy(WHITETEX)",
            "RwFrameDestroy(IDENTITYFRAME)", "white=null",
            "identity=null"},
           {}, "w58 shutdown keduanya ada",
           [&](int side) { run(side); });
    script(c, {"RwTextureDestroy(WHITETEX)", "identity=null"},
           {"RwFrameDestroy"}, "w58 shutdown identity null",
           [&](int side) {
               g_fix[side].identityPtr = nullptr;
               run(side);
           });
    script(c,
           {"RwTextureDestroy(null)", "RwFrameDestroy(IDENTITYFRAME)",
            "white=null"},
           {}, "w58 shutdown white null quirk", [&](int side) {
               g_fix[side].whitePtr = nullptr;
               run(side);
           });
}

DT_TEST(wave58, w58_orig_comp_pos,
        "_ZN17CVehicleModelInfo23GetOriginalCompPositionER7CVectori") {
    using namespace wave58;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_compPos)) return;
    auto run = [&](int side, int32_t id) {
        bool ret = f.compPos[side](g_fix[side].info, g_fix[side].pos,
                                   id);
        out(std::string("ret=") + (ret ? "true" : "false"));
        out(stateLine(side));
    };
    script(c,
           {"CClumpModelInfo::GetFrameFromId(CLUMP,3)->FRAME",
            "ret=true",
            "pos=" + fbits(1.5f) + "/" + fbits(-2.25f) + "/" +
                fbits(3.75f)},
           {}, "w58 comppos frame ada",
           [&](int side) { run(side, 3); });
    script(c,
           {"CClumpModelInfo::GetFrameFromId(CLUMP,3)->null",
            "ret=false",
            "pos=" + fbits(9.0f) + "/" + fbits(8.0f) + "/" +
                fbits(7.0f)},
           {}, "w58 comppos frame null", [&](int side) {
               g_pre.frameFound = false;
               run(side, 3);
           });
    script(c, {"CClumpModelInfo::GetFrameFromId(CLUMP,-1)->FRAME",
               "ret=true"},
           {}, "w58 comppos id negatif",
           [&](int side) { run(side, -1); });
}

DT_TEST(wave58, w58_coeff_cb,
        "_ZN17CVehicleModelInfo16SetEnvMapCoeffCBEP10RpMaterialPv") {
    using namespace wave58;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_coeffCb)) return;
    auto run = [&](int side, uintptr_t data) {
        void* ret = f.coeffCb[side](g_fix[side].material,
                                    reinterpret_cast<void*>(data));
        out("ret=" + tagPtr(ret));
        out(stateLine(side));
    };
    script(c,
           {"RpMatFXMaterialGetEffects(MATERIAL)->2",
            "RpMatFXMaterialSetEnvMapCoefficient(MATERIAL," +
                fbits(250.0f / 1000.0f) + ")",
            "ret=MATERIAL"},
           {}, "w58 coeffcb 250", [&](int side) {
               g_pre.effects.set({2});
               run(side, 250);
           });
    script(c,
           {"RpMatFXMaterialSetEnvMapCoefficient(MATERIAL," +
            fbits(1.0f / 1000.0f) + ")"},
           {}, "w58 coeffcb 1", [&](int side) {
               g_pre.effects.set({2});
               run(side, 1);
           });
    script(c,
           {"RpMatFXMaterialSetEnvMapCoefficient(MATERIAL," +
            fbits(0.0f) + ")"},
           {}, "w58 coeffcb 0", [&](int side) {
               g_pre.effects.set({2});
               run(side, 0);
           });
    script(c, {"RpMatFXMaterialGetEffects(MATERIAL)->1",
               "ret=MATERIAL"},
           {"SetEnvMapCoefficient"}, "w58 coeffcb effects1",
           [&](int side) {
               g_pre.effects.set({1});
               run(side, 250);
           });
    script(c, {"RpMatFXMaterialGetEffects(MATERIAL)->0"},
           {"SetEnvMapCoefficient"}, "w58 coeffcb effects0",
           [&](int side) {
               g_pre.effects.set({0});
               run(side, 250);
           });
}

DT_TEST(wave58, w58_collapse_frames,
        "_ZN17CVehicleModelInfo16CollapseFramesCBEP7RwFramePv") {
    using namespace wave58;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_collapse)) return;
    auto run = [&](int side, void* data) {
        void* ret = f.collapse[side](g_fix[side].frame, data);
        out("ret=" + tagPtr(ret));
        out(stateLine(side));
    };
    script(c,
           {"RwFrameForAllChildren(FRAME,cb=CollapseFramesCB,"
            "data=CLUMP)",
            "RwFrameForAllObjects(FRAME,cb=MoveObjectsCB,data=CLUMP)",
            "RwFrameDestroy(FRAME)", "ret=FRAME"},
           {}, "w58 collapse data clump",
           [&](int side) { run(side, g_fix[side].clump); });
    script(c,
           {"RwFrameForAllChildren(FRAME,cb=CollapseFramesCB,"
            "data=null)",
            "RwFrameForAllObjects(FRAME,cb=MoveObjectsCB,data=null)",
            "RwFrameDestroy(FRAME)"},
           {}, "w58 collapse data null",
           [&](int side) { run(side, nullptr); });
}

DT_TEST(wave58, w58_editable_atomic,
        "_ZN17CVehicleModelInfo22SetEditableMaterialsCBEP8RpAtomicPv") {
    using namespace wave58;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_editable)) return;
    auto run = [&](int side) {
        void* ret = f.editableAtomic[side](g_fix[side].atomic,
                                           &g_fix[side].cursor);
        out("ret=" + tagPtr(ret));
        out(stateLine(side));
    };
    script(c, {"flags=251", "ret=ATOMIC"},
           {"RpGeometryForAllMaterials", "GetAtomicId"},
           "w58 editable flags tanpa 4", [&](int side) {
               wr<uint8_t>(g_fix[side].atomic, kAtomicFlags, 0xFB);
               run(side);
           });
    script(c,
           {"CVisibilityPlugins::GetAtomicId(ATOMIC)->0x200",
            "RpGeometryForAllMaterials(GEOMETRY,cb="
            "SetEditableMaterialsCB(material),data=CURSOR)",
            "ret=ATOMIC"},
           {"RemoveWindowAlphaCB"}, "w58 editable id tanpa 1000",
           [&](int side) {
               g_pre.atomicId = 0x200;
               run(side);
           });
    script(c,
           {"CVisibilityPlugins::GetAtomicId(ATOMIC)->0x1000",
            "RpGeometryForAllMaterials(GEOMETRY,cb="
            "RemoveWindowAlphaCB,data=CURSOR)",
            "RpGeometryForAllMaterials(GEOMETRY,cb="
            "SetEditableMaterialsCB(material),data=CURSOR)"},
           {}, "w58 editable id 1000", [&](int side) {
               g_pre.atomicId = 0x1000;
               run(side);
           });
    script(c,
           {"CVisibilityPlugins::GetAtomicId(ATOMIC)->0x1fff",
            "cb=RemoveWindowAlphaCB"},
           {}, "w58 editable id 1fff flags 4 saja", [&](int side) {
               wr<uint8_t>(g_fix[side].atomic, kAtomicFlags, 4);
               g_pre.atomicId = 0x1FFF;
               run(side);
           });
}

DT_TEST(wave58, w58_load_env,
        "_ZN17CVehicleModelInfo19LoadEnvironmentMapsEv") {
    using namespace wave58;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_load)) return;
    auto run = [&](int side) {
        f.loadEnv[side]();
        out(stateLine(side));
    };
    script(c,
           {"CTxdStore::FindTxdSlot(\"particle\")->7",
            "CTxdStore::PushCurrentTxd()",
            "CTxdStore::SetCurrentTxd(7,null)",
            "RwTextureRead(\"white\",null)->WHITETEX",
            "CTxdStore::PopCurrentTxd()", "white=WHITETEX",
            "whiteByte=2"},
           {}, "w58 load white null", [&](int side) {
               g_fix[side].whitePtr = nullptr;
               run(side);
           });
    script(c,
           {"CTxdStore::FindTxdSlot(\"particle\")->7",
            "CTxdStore::SetCurrentTxd(7,null)",
            "CTxdStore::PopCurrentTxd()", "white=WHITETEX",
            "whiteByte=90"},
           {"RwTextureRead"}, "w58 load white ada",
           [&](int side) { run(side); });
    script(c, {"CTxdStore::FindTxdSlot(\"particle\")->-1",
               "CTxdStore::SetCurrentTxd(-1,null)", "whiteByte=2"},
           {}, "w58 load slot negatif", [&](int side) {
               g_pre.txdSlot = -1;
               g_fix[side].whitePtr = nullptr;
               run(side);
           });
}

DT_TEST(wave58, w58_editable_list_mat,
        "_ZN17CVehicleModelInfo25GetEditableMaterialListCBEP10RpMaterialPv") {
    using namespace wave58;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_listMat)) return;
    auto run = [&](int side) {
        void* ret = f.listMat[side](g_fix[side].material,
                                    &g_fix[side].listData);
        out("ret=" + tagPtr(ret));
        out(stateLine(side));
    };
    script(c,
           {"EngineCompare(\"vehiclegrunge256\","
            "\"vehiclegrunge256\")->0",
            "dirt0=MATERIAL", "dirtCount=1", "ret=MATERIAL"},
           {}, "w58 listmat grunge", [&](int side) {
               wr<void*>(g_fix[side].material, kMatTexture,
                         g_fix[side].texture);
               run(side);
           });
    script(c,
           {"EngineCompare(\"lainnya\",\"vehiclegrunge256\")->-1",
            "dirt0=GEOMETRY", "dirtCount=0"},
           {}, "w58 listmat nama lain", [&](int side) {
               std::strncpy(g_fix[side].texName, "lainnya",
                            sizeof g_fix[side].texName - 1);
               wr<void*>(g_fix[side].material, kMatTexture,
                         g_fix[side].texture);
               run(side);
           });
    script(c, {"dirt0=GEOMETRY", "dirtCount=0", "ret=MATERIAL"},
           {"EngineCompare"}, "w58 listmat texture null",
           [&](int side) { run(side); });
    script(c, {"dirt2=MATERIAL", "dirtCount=3"}, {},
           "w58 listmat dirt indeks2", [&](int side) {
               g_fix[side].listData.dirtCount = 2;
               wr<void*>(g_fix[side].material, kMatTexture,
                         g_fix[side].texture);
               run(side);
           });
}

DT_TEST(wave58, w58_hide_damaged,
        "_ZN17CVehicleModelInfo19HideDamagedAtomicCBEP8RpAtomicPv") {
    using namespace wave58;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_hide)) return;
    auto run = [&](int side) {
        void* ret = f.hideDamaged[side](g_fix[side].atomic, nullptr);
        out("ret=" + tagPtr(ret));
        out(stateLine(side));
    };
    script(c,
           {"GetFrameNodeName(FRAME)->\"door_dam\"",
            "CVisibilityPlugins::SetAtomicFlag(ATOMIC,2)", "flags=0",
            "ret=ATOMIC"},
           {}, "w58 hide dam", [&](int side) {
               g_pre.nodeName = "door_dam";
               run(side);
           });
    script(c,
           {"GetFrameNodeName(FRAME)->\"door_ok\"",
            "CVisibilityPlugins::SetAtomicFlag(ATOMIC,1)",
            "flags=255"},
           {}, "w58 hide ok", [&](int side) {
               g_pre.nodeName = "door_ok";
               run(side);
           });
    script(c, {"GetFrameNodeName(FRAME)->\"chassis\"", "flags=255",
               "ret=ATOMIC"},
           {"SetAtomicFlag"}, "w58 hide nama lain",
           [&](int side) { run(side); });
    script(c,
           {"GetFrameNodeName(FRAME)->\"x_dam_ok\"",
            "CVisibilityPlugins::SetAtomicFlag(ATOMIC,2)", "flags=0"},
           {"SetAtomicFlag(ATOMIC,1)"}, "w58 hide dam menang",
           [&](int side) {
               g_pre.nodeName = "x_dam_ok";
               run(side);
           });
}
