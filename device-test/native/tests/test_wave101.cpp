// Differential A/B wave 101: upgrade parsial gelombang 71 --
// kantong blanket-avoid CHandObject yang terlewat: 5 simbol,
// 1408 byte (ctor C1 400 + C2 400 di 0x53B414,
// ProcessControl 112, PreRender 404, Render 92). D0 36
// SENGAJA tidak diambil (daftar hindari D0 deleting-dtor
// wave39-100 tetap berlaku untuknya). HEAD a3209f3
// (wave100), verified 12.636/18.265 (69,18%).
//
// Audit ulang (ledger + regex DT_TEST gen_includes.py,
// klaim qualified mangled@alamat dihitung per baris, +
// status-overrides.csv saat file ini ditulis): sisa
// belum-terklaim 1.447 baris / 1.423 nama unik, semuanya
// `reversed`; sesudah file ini 1.442 / 1.418. Worker
// wave100 menunjuk nilai ulang CFont 7/1920 atau
// CHandObject/ProcObjectMan_c per simbol sebelum
// CCredits::RenderCredits 24804. Penilaian ulang per
// simbol memilih CHandObject: 5 simbol/1408 byte, dan
// seluruh sink badannya adalah panggilan PLT biasa atau
// dispatch virtual slot 5/6 yang bisa diganti perekam,
// tanpa mesin internal tak-diklaim di seberangnya.
// ProcObjectMan_c 5/1280 dinilai dan ditolak gelombang
// ini: Init memanggil LoadDataFile internal + pool
// AddItem 512x, Exit mengiterasi ProcSurfaceInfo_c::Exit
// internal, ProcessTriangleAdded/Removed menjalankan
// AddObjects/list/destroyEntity internal -- permukaan
// internal tak-diklaimnya jauh lebih besar per simbol
// daripada CHandObject, jadi total byte yang sedikit
// lebih kecil tidak membuatnya lebih murah secara jujur;
// ia tetap kandidat berikutnya bersama CFont 7/1920.
// Asal parsial: proposals/saveloadetc/
// 05-entity-cobject-b.md §4.4 memberi kelima simbol tier
// P ("butuh owner ped ber-clump skin, virtual
// SetModelIndex membuat clump, RpAnimBlendClumpInit,
// SetCurrentTxd + RwTextureRead TXD/file, retry lewat
// tabel fungsi RwEngineInstance"; PreRender "walk subtree
// node-info butuh hierarchy yang diterima
// GetAnimHierarchyFromSkinClump, plus UpdateRwFrame/
// UpdateRpHAnim RW"; ProcessControl "CPhysical::
// RemoveAndAdd menyentuh world sector list"; Render
// "GetFirstAtomic->geometry->materials[0]->
// RpMaterialSetTexture->CObject::Render RW"); daftar
// hindari wave39-100 memuatnya sebagai blanket-avoid
// "HandObject". Alasan itu gugur per simbol oleh infra
// GOT-recorder/fake-VM wave37-100, dengan alasan baru
// eksplisit: badan kelimanya hanya membaca field
// fabrikasi (owner +0x1F8, boneIndex +0x200, texture
// +0x208, firstFrame +0x210, m_pMat +0x18, m_pRwObject
// +0x20, flags +0x28, m_info +0x5A, ObjectCreatedBy
// +0x1A0, lighting +0x188; owner clump +0x20/flags
// +0x28/modelIndex +0x32/lighting +0x188; hierarchy
// nodeInfo +0x18 stride 0x18 flags +8; atomic geometry
// +0x30, geometry materials +0x28; modelInfo nama +0x0C/
// txdIndex +0x24/alpha +0x26), bercabang atas
// guard/preset sink, dan memanggil sink PLT/virtual.
// Hal yang dulu tampak menghalangi dinilai ulang
// eksplisit: (1) ctor bukan clump/TXD hidup: ctor basis
// CObject adalah sink GOT perekam yang menanam vtable
// fabrikasi (slot 5 SetIsStatic + slot 6 SetModelIndex
// perekam, slot lain BadVirtual) + preset basis, jadi
// dispatch virtual badan terbukti lewat log slot tanpa
// mengklaim implementasi SetModelIndex/SetIsStatic asli;
// GetAnimHierarchyFromSkinClump/RpHAnimIDGetIndex (id
// tulang 23 kanan vs 33 kiri adalah oracle persis)/
// RpAnimBlendClumpInit/CTxdStore::SetCurrentTxd/
// RwTextureRead perekam preset, global ms_modelInfoPtrs
// + RwEngineInstance dialihkan lewat slot GOT ke storage
// fabrikasi per sisi, dan retry texture-null berjalan
// lewat tabel fungsi engine fabrikasi (slot +0x230
// perekam yang memutasi nama secara deterministik, jadi
// nama hasil transform yang diteruskan ke RwTextureRead
// kedua terbukti; perilaku transform asli di seberang
// slot itu tidak diklaim); store owner/bone/info-status/
// flags bit0-clear+bit10+bit28/ObjectCreatedBy=5/alpha
// model 0xFF/firstFrame adalah state persis; (2) salin
// matriks tulang ProcessControl/PreRender bukan skin
// hidup: RpHAnimHierarchyGetMatrixArray perekam
// mengembalikan array RwMatrix fabrikasi berpola,
// CMatrix(RwMatrixTag*,bool) perekam adalah model persis
// penyalinan lane basis/posisi (lane pad sentinel
// deterministik karena pad ctor asli tak terinisialisasi
// -- lihat Matrix.h -- jadi pad bukan oracle), operator=
// perekam model salin blok 0x40, ~CMatrix perekam
// mencatat owner flag + pointer RwMatrix; indeks tulang
// yang dipilih badan terbukti dari argumen + isi mat
// hasil; CPhysical::RemoveAndAdd perekam membuktikan
// world sector list tidak disentuh; (3) walk subtree
// PreRender bukan hierarchy hidup: nodeInfo fabrikasi
// berflag preset menggerakkan aritmetika depth persis
// (bit1 naik, bit0 turun, tanpa bit = inner scan), dan
// mask basis-nol per matriks + lane posisi yang utuh
// adalah oracle persis; firstFrame, flag owner bit23,
// salin lighting, cabang m_pRwObject null, dan cabang
// m_pMat vs m_transform (CMatrix::UpdateRwMatrix vs
// CSimpleTransform::UpdateRwMatrix perekam) semuanya
// terjangkau; UpdateRwFrame/UpdateRpHAnim perekam;
// (4) Render bukan RW hidup: global CMirrors::
// TypeOfMirror dialihkan per sisi (guard spheremap ==3
// plus nilai non-3), GetFirstAtomic perekam preset,
// rantai atomic->geometry->materials[0] fabrikasi,
// RpMaterialSetTexture + CObject::Render perekam. Sink
// wajib lain diganti perekam preset lewat slot GOT di
// kedua DSO (kandidat nama mangled ledger + awalan
// "rev_" untuk sisi rev; varian C1/C2 dan D1/D2 dicoba
// dua-duanya sebagai kandidat nama sink yang sama;
// semua slot yang ditemukan dipatch). Setup per case
// hanya mematch sink/global mask case itu, jadi slot
// yang hilang hanya menggagalkan case terkait. Klaim
// hanya simbol yang dipanggil literal pada cabang
// pembentuk badannya.
//
// Yang ditolak gelombang ini: sisa daftar hindari
// wave39-100 utuh (CCheat, NVEvent, RwIm2D/CFont sebagai
// klaim, deflate/trees, NvAPKInit/Size/Close, RQ draw/
// texture-target-shader/rqInit/SwapBuffers, CdStream/
// CStreaming sebagai klaim, EmuRenderTarget/barstate/
// ImplShader/EmuShader/ES2Shader, InteriorShop/clouds/
// fluff, baintogl/basprigl, RQES2Texture/Shader,
// C3dMarkers sebagai klaim, im3dpipe sebagai klaim,
// CustomBuilding di luar wave100, RwRenderState sebagai
// klaim, OpenGLLights, CShadowCamera/RealTimeShadow/
// specialfx sebagai klaim, TextureDatabaseRuntime/
// Entry, PlantMgr sebagai klaim, CarPlate/Grass/
// BreakObject/CCollision/FileMgrInit di luar wave99,
// CAEAudioHardware sebagai klaim, p2core, ProcObjects,
// MP3Bank, AEStream sebagai klaim, ColStore/IplStore,
// Shopping, CRope/CRopes, CAEPedSpeech, CPlayerInfo,
// Fire/Projectile/Coronas sebagai klaim, Main/Entity/
// Renderer/World sebagai klaim, PedModelInfo/Roadsign/
// MobileMenu, nested Init/Fx Init, loader Init_overlay,
// sisa besar CObject/CCarCtrl/CCamera/CCam/
// CVehicleModelInfo/Vehicle/Audio/Radio, LoadPathSplines,
// CWeapon/CPhysical/CAEVehicleAudioEntity mahal,
// CopyObjectsCB, CMemoryMgr::InternalRealloc, CGridRef::
// Init, CPad::UpdatePads/Update, TexelToColor8888,
// SecuromStateDisplay, DoGameState,
// AND_SystemInitialize, CAEStreamingChannel,
// CAESoundManager::Service, nvGetSystemCapabilities,
// gate/skeleton kecil wave61-100, dtor 4/8-byte + D0/
// gate Shutdown termasuk CHandObject D0 36,
// __cxx_global_array_dtor/_GLOBAL__sub_I/fragmen
// e843419/Java_ JNI, Rs*/skeleton ret, RQ/emu/ES2/
// OpenGL GL hidup, jpeg/png_image/mpg123/OpenAL/OAL
// state mesin, NvAPK/NVEvent JNI/EGL hidup, CStreaming/
// CFileLoader loader gate/cache, Interior_c/Group,
// CPostEffects/CWaterLevel/CGlass/CMirrors/CShadows
// render hidup, callback traversal Ped/Models lain).
// Yang setara/lebih murah dari kantong ini ditolak per
// simbol: CCustomBuildingRenderer::Initialise 36/
// Shutdown 20 (delegasi gate CustomBuilding),
// MenuScreen::OnBack 80 (MobileMenu), CProjectile
// ctor/D0 + CTaskComplexProstituteSolicit dtor
// (dtor/Projectile), CTaskComplexPlayHandSignalAnim
// hanya dtor, CPed 4/1076 (D0 + pickup/lighting
// blanket Ped), OALBuffer/OALSource (OpenAL state),
// CIdleCam (Camera), RenderQueue (RQ), CAEStreamThread
// (AEStream), CCheat, TextureDatabaseEntry, ES2Texture,
// ProcObjectMan_c + CFont (dinilai di atas, kandidat
// berikutnya), CShadowCamera. Penolakan "HandObject"
// sebagai keluarga gugur hanya per simbol dengan alasan
// di atas; D0-nya tetap ditolak. CCredits::
// RenderCredits 24804 tetap jauh lebih mahal per simbol
// -- kandidat berikutnya nilai ulang CFont 7/1920 atau
// ProcObjectMan_c 5/1280 per simbol sebelum CCredits.
//
// Semantik perekam yang memutasi dinyatakan eksplisit:
// ctor basis CObject perekam menanam vtable fabrikasi +
// preset basis (flags/info/ObjectCreatedBy/modelIndex/
// m_pRwObject null/m_pMat) pada self; SetModelIndex
// perekam (slot 6) menanam m_nModelIndex + m_pRwObject
// fabrikasi; SetIsStatic perekam (slot 5) hanya
// mencatat; GetAnimHierarchyFromSkinClump/
// RpHAnimHierarchyGetMatrixArray/GetFirstAtomic perekam
// mengembalikan hierarchy/array matriks/atomic
// fabrikasi; RpHAnimIDGetIndex perekam mengembalikan
// indeks preset; RwTextureRead perekam mengembalikan
// texture fabrikasi atau null preset per urutan
// panggilan; transform engine perekam mencatat nama lalu
// mengganti huruf pertamanya jadi 'Z' secara
// deterministik; CMatrix ctor perekam menyalin lane
// non-pad RwMatrix sumber + sentinel pad + m_pRwMat/
// m_owner, operator= perekam menyalin blok 0x40 ke
// tujuan. Perekam lain hanya mencatat argumen persis
// (pointer ditag nama fabrikasinya, isi matriks dicatat)
// dan mengembalikan preset. Tidak ada ped/clump/skin/
// TXD/texture/world/RW hidup: semua yang disentuh badan
// adalah log perekam + storage fabrikasi. Perilaku di
// seberang sink (isi ctor basis/SetModelIndex/
// SetIsStatic, hierarchy skin, registry TXD/texture,
// transform nama asli, isi CMatrix/RemoveAndAdd/
// UpdateRwFrame/UpdateRpHAnim, render CObject) bukan
// badan fungsi-fungsi ini dan tidak diklaim; model-check
// hadir+absen per skrip memastikan kedua sisi yang
// sama-sama no-op tidak lulus diam-diam. Cabang yang
// sengaja tidak dibandingkan: owner/clump/hierarchy null
// (deref tanpa guard di kedua sisi), boneIndex negatif/
// di luar array fabrikasi, walk PreRender tanpa
// terminator flag (loop asli), rantai material null pada
// Render, modelIndex di luar array ms_modelInfoPtrs
// fabrikasi, nama model melebihi buffer nama ctor,
// m_pMat null pada ProcessControl (deref tanpa guard).
//
// Klaim file ini: 5 simbol, 4 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger +
// ledger/status-overrides.csv + seluruh
// native/tests/*.cpp dengan regex gen_includes.py saat
// file ini ditulis: sisa belum-terklaim 1.447 baris /
// 1.423 nama unik; sesudah file ini 1.442 baris /
// 1.418 nama), dipanggil literal di body case-nya pada
// cabang pembentuk badannya:
//   w101_hand_ctor     CHandObject::CHandObject C1
//                      0x53B414
//                      CHandObject::CHandObject C2
//                      0x53B414
//   w101_hand_process  CHandObject::ProcessControl
//                      0x53B5A4
//   w101_hand_prerender CHandObject::PreRender
//                      0x53B614
//   w101_hand_render   CHandObject::Render 0x53B7A8
//
// Cakupan cabang:
// - Ctor: C1 kanan texture langsung ketemu, C1 kiri
//   texture null lalu retry transform ketemu, C2 kanan
//   dua-duanya null (texture tetap null quirk), C2 kiri
//   langsung ketemu; id tulang 23/33, txd owner, alpha,
//   flags/info/ObjectCreatedBy/firstFrame persis.
// - Process: tulang 3 flag bit5 naik dari bersih, tulang
//   0 flag penuh bit5 sudah set; isi mat hasil salin
//   persis + RemoveAndAdd.
// - PreRender: firstFrame (tanpa walk) + m_pMat,
//   walk sederhana satu node bit0 + m_pRwObject null,
//   walk bersarang bit1/bit0/inner-scan + m_transform;
//   flag owner bit23 + lighting + mask basis-nol persis.
// - Render: TypeOfMirror 3 skip total, 0 jalur penuh
//   texture, 2 texture null.
//
// Kalau slot GOT sink/global wajib mana pun tidak ada di
// salah satu DSO (panggilan langsung / nama slot di luar
// kandidat, termasuk ctor basis CObject, CMatrix
// ctor/assign/dtor, dan global berkelas), setup case
// terkait gagal eksplisit: klaim tidak diturunkan ke
// bukti state-akhir saja dan simbol tetap reversed.
//
// BELUM TERBUKTI: belum di-build/dijalankan di perangkat
// (tugas worker: tulis saja, jangan build/run/commit);
// keberadaan slot GOT sink wajib + global di kedua DSO dan
// nama slot rev-nya belum terverifikasi tanpa run.
// Integrator: regen cases.inc/ledger.inc lewat
// device-test/tools/gen_includes.py. Case yang lulus
// menaikkan tepat simbol daftarnya; tidak ada yang
// verified karena ditulis.
#define _GNU_SOURCE 1
#include "../framework.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>
#include <elf.h>
#include <string>
#include <sys/mman.h>
#include <unistd.h>
#include <utility>
#include <vector>

namespace wave101 {

// ---------------------------------------------------- outcome + fake
std::vector<std::string> g_out;
void out(const std::string& s) { g_out.push_back(s); }
std::string num(long long v) { return std::to_string(v); }
template <typename T> T rd(const void* p, size_t off) {
    T v;
    std::memcpy(&v, static_cast<const char*>(p) + off, sizeof v);
    return v;
}
template <typename T> void wr(void* p, size_t off, T v) {
    std::memcpy(static_cast<char*>(p) + off, &v, sizeof v);
}
std::string fnum(float v) {
    if (std::isnan(v)) return "nan";
    if (std::isinf(v)) return v > 0 ? "inf" : "-inf";
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.6f", (double)v);
    return buf;
}
std::string hexnum(unsigned long long v) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "0x%llx", v);
    return buf;
}
std::string matDump(const void* p) {
    std::string s = "[";
    for (int i = 0; i < 16; ++i) {
        if (i) s += ",";
        s += fnum(rd<float>(p, (size_t)i * 4));
    }
    return s + "]";
}

struct Fixture {
    alignas(16) unsigned char self[0x218];
    alignas(16) unsigned char owner[0x1A0];
    alignas(16) unsigned char ownerClump[0x20];
    alignas(16) unsigned char selfClump[0x20];
    alignas(16) unsigned char hierarchy[0x40];
    alignas(16) unsigned char nodeInfo[16][0x18];
    alignas(16) unsigned char matrices[16][0x40];
    alignas(16) unsigned char mat[0x50];
    alignas(16) unsigned char frame[0x60];
    alignas(16) unsigned char atomic[0x40];
    alignas(16) unsigned char geometry[0x40];
    void* materials[2];
    alignas(16) unsigned char material[0x20];
    alignas(16) unsigned char texture[0x20];
    alignas(16) unsigned char ownerModel[0x40];
    alignas(16) unsigned char handModel[0x40];
    void* modelPtrs[64];
    alignas(16) unsigned char engineTable[0x240];
    // Global berkelas yang dialihkan per sisi.
    void* enginePtr;
    int32_t typeOfMirror;
    void* vtable[24];
};
Fixture g_fix[2];
int g_side = 0;

struct Preset {
    int32_t boneIndex = 5;
    int32_t textureNulls = 0;
    int32_t textureCalls = 0;
};
Preset g_pre;

std::string tagPtr(const void* p) {
    if (!p) return "null";
    Fixture& F = g_fix[g_side];
    if (p == F.self) return "self";
    if (p == F.self + 0x08) return "selfTransform";
    if (p == F.owner) return "owner";
    if (p == F.ownerClump) return "ownerClump";
    if (p == F.selfClump) return "selfClump";
    if (p == F.hierarchy) return "hierarchy";
    for (int i = 0; i < 16; ++i)
        if (p == F.matrices[i]) return "matrices" + num(i);
    if (p == F.mat) return "mat";
    if (p == F.frame) return "frame";
    if (p == F.frame + 0x20) return "rwMatrix";
    if (p == F.atomic) return "atomic";
    if (p == F.geometry) return "geometry";
    if (p == F.material) return "material";
    if (p == F.texture) return "texture";
    if (p == F.ownerModel) return "ownerModel";
    if (p == F.handModel) return "handModel";
    return "other";
}
std::string tagTemp(const void* p) {
    std::string t = tagPtr(p);
    return t == "other" ? "tempMatrix" : t;
}

void resetRun() { g_out.clear(); }

// ---------------------------------------------------------- recorders
int32_t rec_BadVirtual(void* self) {
    out("BadVirtual(" + tagPtr(self) + ")");
    return 0;
}
void* rec_BaseCtor(void* self) {
    Fixture& F = g_fix[g_side];
    out("CObject::CObject(" + tagPtr(self) + ")");
    wr<void*>(self, 0x00, F.vtable);
    wr<void*>(self, 0x18, F.mat);
    wr<void*>(self, 0x20, nullptr);
    wr<uint64_t>(self, 0x28, 0x1122334400000001ull);
    wr<int16_t>(self, 0x32, -7);
    wr<uint8_t>(self, 0x5A, 0xE4);
    wr<uint8_t>(self, 0x1A0, 0xEE);
    return self;
}
void rec_SetIsStatic(void* self, int32_t isStatic) {
    out("CObject::SetIsStatic[vtable5](" + tagPtr(self) + "," +
        num(isStatic & 1) + ")");
}
void rec_SetModelIndex(void* self, uint32_t index) {
    Fixture& F = g_fix[g_side];
    out("CEntity::SetModelIndex[vtable6](" + tagPtr(self) + "," +
        num(index) + ")");
    wr<int16_t>(self, 0x32, (int16_t)index);
    wr<void*>(self, 0x20, F.selfClump);
}
void* rec_GetHierarchy(void* clump) {
    Fixture& F = g_fix[g_side];
    out("GetAnimHierarchyFromSkinClump(" + tagPtr(clump) +
        ")->hierarchy");
    return F.hierarchy;
}
int32_t rec_BoneIndex(void* hierarchy, int32_t id) {
    out("RpHAnimIDGetIndex(" + tagPtr(hierarchy) + "," + num(id) +
        ")->" + num(g_pre.boneIndex));
    return g_pre.boneIndex;
}
void rec_UpdateRpHAnim(void* self) {
    out("CEntity::UpdateRpHAnim(" + tagPtr(self) + ")");
}
void rec_AnimBlendInit(void* clump) {
    out("RpAnimBlendClumpInit(" + tagPtr(clump) + ")");
}
void rec_SetCurrentTxd(int32_t slot, const char* name) {
    out("CTxdStore::SetCurrentTxd(" + num(slot) + "," +
        (name ? std::string("\"") + name + "\""
              : std::string("null")) +
        ")");
}
void* rec_TextureRead(const char* name, const char* mask) {
    Fixture& F = g_fix[g_side];
    void* r = g_pre.textureCalls++ < g_pre.textureNulls
                  ? nullptr
                  : (void*)F.texture;
    out("RwTextureRead(\"" + std::string(name ? name : "null") +
        "\"," +
        (mask ? std::string("\"") + mask + "\""
              : std::string("null")) +
        ")->" + tagPtr(r));
    return r;
}
void rec_EngineTransform(char* name) {
    std::string before = name ? name : "null";
    if (name && name[0]) name[0] = 'Z';
    out("engineTransform(" + before + "->" +
        std::string(name ? name : "null") + ")");
}
void* rec_GetMatrixArray(void* hierarchy) {
    Fixture& F = g_fix[g_side];
    out("RpHAnimHierarchyGetMatrixArray(" + tagPtr(hierarchy) +
        ")->matrices0");
    return F.matrices[0];
}
void* rec_CMatrixCtor(void* self, void* rwMat, int32_t owner) {
    out("CMatrix::CMatrix(" + tagTemp(self) + "," + tagPtr(rwMat) +
        "," + num(owner & 1) + ")");
    for (int i = 0; i < 16; ++i) {
        float v = (i % 4 == 3)
                      ? -777.0f - (float)i
                      : rd<float>(rwMat, (size_t)i * 4);
        wr<float>(self, (size_t)i * 4, v);
    }
    wr<void*>(self, 0x40, rwMat);
    wr<uint32_t>(self, 0x48, owner & 1 ? 1u : 0u);
    return self;
}
void* rec_CMatrixAssign(void* dst, const void* src) {
    out("CMatrix::operator=(" + tagPtr(dst) + "," + tagTemp(src) +
        "=" + matDump(src) + ")");
    std::memcpy(dst, src, 0x40);
    return dst;
}
void rec_CMatrixDtor(void* self) {
    out("CMatrix::~CMatrix(" + tagTemp(self) + ",owner=" +
        num(rd<uint32_t>(self, 0x48)) +
        ",rw=" + tagPtr(rd<void*>(self, 0x40)) + ")");
}
void rec_RemoveAndAdd(void* self) {
    out("CPhysical::RemoveAndAdd(" + tagPtr(self) + ")");
}
void rec_MatrixUpdateRw(void* self, void* rwMat) {
    out("CMatrix::UpdateRwMatrix(" + tagPtr(self) + "," +
        tagPtr(rwMat) + ")");
}
void rec_TransformUpdateRw(void* self, void* rwMat) {
    out("CSimpleTransform::UpdateRwMatrix(" + tagPtr(self) + "," +
        tagPtr(rwMat) + ")");
}
void rec_UpdateRwFrame(void* self) {
    out("CEntity::UpdateRwFrame(" + tagPtr(self) + ")");
}
void* rec_GetFirstAtomic(void* clump) {
    Fixture& F = g_fix[g_side];
    out("GetFirstAtomic(" + tagPtr(clump) + ")->atomic");
    return F.atomic;
}
void rec_MaterialSetTexture(void* material, void* texture) {
    out("RpMaterialSetTexture(" + tagPtr(material) + "," +
        tagPtr(texture) + ")");
}
void rec_ObjectRender(void* self) {
    out("CObject::Render(" + tagPtr(self) + ")");
}

// ------------------------------------------------------------- seeding
void seedBase(int side) {
    Fixture& F = g_fix[side];
    std::memset(&F, 0, sizeof F);
    g_pre = Preset{};
    for (int i = 0; i < 24; ++i)
        F.vtable[i] = reinterpret_cast<void*>(&rec_BadVirtual);
    F.vtable[5] = reinterpret_cast<void*>(&rec_SetIsStatic);
    F.vtable[6] = reinterpret_cast<void*>(&rec_SetModelIndex);
    wr<void*>(F.owner, 0x20, F.ownerClump);
    wr<uint32_t>(F.owner, 0x28, 0x01020304u);
    wr<int16_t>(F.owner, 0x32, 11);
    wr<float>(F.owner, 0x188, 0.625f);
    wr<void*>(F.self, 0x00, F.vtable);
    wr<void*>(F.self, 0x18, F.mat);
    wr<void*>(F.self, 0x20, F.selfClump);
    wr<uint64_t>(F.self, 0x28, 0x1122334400000000ull);
    wr<uint8_t>(F.self, 0x5A, 0xE4);
    wr<float>(F.self, 0x188, -1.5f);
    wr<uint8_t>(F.self, 0x1A0, 0xEE);
    wr<void*>(F.self, 0x1F8, F.owner);
    wr<int32_t>(F.self, 0x200, 2);
    wr<void*>(F.self, 0x208, F.texture);
    wr<uint8_t>(F.self, 0x210, 1);
    for (int i = 0; i < 16; ++i) {
        wr<uint32_t>(F.nodeInfo[i], 8, 1);
        for (int j = 0; j < 16; ++j)
            wr<float>(F.matrices[i], (size_t)j * 4,
                      (float)(i * 100 + j));
    }
    wr<void*>(F.hierarchy, 0x18, F.nodeInfo[0]);
    for (int i = 0; i < 16; ++i)
        wr<float>(F.mat, (size_t)i * 4, 1000.0f + (float)i);
    wr<void*>(F.mat, 0x40, F.frame);
    wr<uint32_t>(F.mat, 0x48, 9);
    wr<void*>(F.selfClump, 0x08, F.frame);
    wr<void*>(F.atomic, 0x30, F.geometry);
    wr<void*>(F.geometry, 0x28, F.materials);
    F.materials[0] = F.material;
    F.materials[1] = nullptr;
    std::strncpy(reinterpret_cast<char*>(F.ownerModel) + 0x0C,
                 "handmodel", 20);
    wr<int16_t>(F.ownerModel, 0x24, 77);
    F.ownerModel[0x26] = 0x34;
    std::strncpy(reinterpret_cast<char*>(F.handModel) + 0x0C,
                 "handobj", 20);
    F.handModel[0x26] = 0x12;
    F.modelPtrs[11] = F.ownerModel;
    F.modelPtrs[13] = F.handModel;
    F.modelPtrs[17] = F.handModel;
    F.enginePtr = F.engineTable;
    wr<void*>(F.engineTable, 0x230,
              reinterpret_cast<void*>(&rec_EngineTransform));
    F.typeOfMirror = 0;
}
void dumpCtorState() {
    Fixture& F = g_fix[g_side];
    out("state owner=" + tagPtr(rd<void*>(F.self, 0x1F8)) +
        " bone=" + num(rd<int32_t>(F.self, 0x200)) +
        " texture=" + tagPtr(rd<void*>(F.self, 0x208)) +
        " firstFrame=" + num(F.self[0x210]) +
        " info=" + hexnum(F.self[0x5A]) +
        " flags=" + hexnum(rd<uint64_t>(F.self, 0x28)) +
        " createdBy=" + num(F.self[0x1A0]) +
        " modelIdx=" + num(rd<int16_t>(F.self, 0x32)) +
        " rwObject=" + tagPtr(rd<void*>(F.self, 0x20)) +
        " handAlpha=" + hexnum(F.handModel[0x26]));
}
void dumpMatState() {
    Fixture& F = g_fix[g_side];
    out("state mat=" + matDump(F.mat) +
        " matRw=" + tagPtr(rd<void*>(F.mat, 0x40)) +
        " matOwner=" + num(rd<uint32_t>(F.mat, 0x48)) +
        " flags=" + hexnum(rd<uint64_t>(F.self, 0x28)));
}
void dumpPreRenderState() {
    Fixture& F = g_fix[g_side];
    std::string mask;
    for (int i = 0; i < 16; ++i) {
        bool zero = true;
        const int lanes[9] = {0, 1, 2, 4, 5, 6, 8, 9, 10};
        for (int lane : lanes)
            if (rd<float>(F.matrices[i], (size_t)lane * 4) != 0.0f)
                zero = false;
        mask += zero ? '1' : '0';
    }
    out("state firstFrame=" + num(F.self[0x210]) +
        " ownerFlags=" + hexnum(rd<uint32_t>(F.owner, 0x28)) +
        " lighting=" + fnum(rd<float>(F.self, 0x188)) +
        " basisZero=" + mask +
        " m3pos=" + fnum(rd<float>(F.matrices[3], 12 * 4)));
    dumpMatState();
}

// ------------------------------------------------------------ GOT patch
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

constexpr uint32_t kM_ctor = 1u << 0;
constexpr uint32_t kM_process = 1u << 1;
constexpr uint32_t kM_prerender = 1u << 2;
constexpr uint32_t kM_render = 1u << 3;
constexpr uint32_t kM_bone = kM_process | kM_prerender;

struct Sink {
    const char* name;
    const char* alt;
    void* fn;
    uint32_t mask;
};
const Sink kSinks[] = {
    {"_ZN7CObjectC1Ev", "_ZN7CObjectC2Ev",
     reinterpret_cast<void*>(&rec_BaseCtor), kM_ctor},
    {"_Z29GetAnimHierarchyFromSkinClumpP7RpClump", nullptr,
     reinterpret_cast<void*>(&rec_GetHierarchy),
     kM_ctor | kM_bone},
    {"_Z17RpHAnimIDGetIndexP16RpHAnimHierarchyi", nullptr,
     reinterpret_cast<void*>(&rec_BoneIndex), kM_ctor},
    {"_ZN7CEntity13UpdateRpHAnimEv", nullptr,
     reinterpret_cast<void*>(&rec_UpdateRpHAnim),
     kM_ctor | kM_prerender},
    {"_Z20RpAnimBlendClumpInitP7RpClump", nullptr,
     reinterpret_cast<void*>(&rec_AnimBlendInit), kM_ctor},
    {"_ZN9CTxdStore13SetCurrentTxdEiPKc", nullptr,
     reinterpret_cast<void*>(&rec_SetCurrentTxd), kM_ctor},
    {"_Z13RwTextureReadPKcS0_", nullptr,
     reinterpret_cast<void*>(&rec_TextureRead), kM_ctor},
    {"_Z30RpHAnimHierarchyGetMatrixArrayP16RpHAnimHierarchy",
     nullptr, reinterpret_cast<void*>(&rec_GetMatrixArray),
     kM_bone},
    {"_ZN7CMatrixC1EP11RwMatrixTagb",
     "_ZN7CMatrixC2EP11RwMatrixTagb",
     reinterpret_cast<void*>(&rec_CMatrixCtor), kM_bone},
    {"_ZN7CMatrixaSERKS_", nullptr,
     reinterpret_cast<void*>(&rec_CMatrixAssign), kM_bone},
    {"_ZN7CMatrixD1Ev", "_ZN7CMatrixD2Ev",
     reinterpret_cast<void*>(&rec_CMatrixDtor), kM_bone},
    {"_ZN9CPhysical12RemoveAndAddEv", nullptr,
     reinterpret_cast<void*>(&rec_RemoveAndAdd), kM_process},
    {"_ZNK7CMatrix14UpdateRwMatrixEP11RwMatrixTag", nullptr,
     reinterpret_cast<void*>(&rec_MatrixUpdateRw), kM_prerender},
    {"_ZNK16CSimpleTransform14UpdateRwMatrixEP11RwMatrixTag",
     nullptr, reinterpret_cast<void*>(&rec_TransformUpdateRw),
     kM_prerender},
    {"_ZN7CEntity13UpdateRwFrameEv", nullptr,
     reinterpret_cast<void*>(&rec_UpdateRwFrame), kM_prerender},
    {"_Z14GetFirstAtomicP7RpClump", nullptr,
     reinterpret_cast<void*>(&rec_GetFirstAtomic), kM_render},
    {"_Z20RpMaterialSetTextureP10RpMaterialP9RwTexture", nullptr,
     reinterpret_cast<void*>(&rec_MaterialSetTexture), kM_render},
    {"_ZN7CObject6RenderEv", nullptr,
     reinterpret_cast<void*>(&rec_ObjectRender), kM_render},
};

struct Fns {
    void* fn[5][2];
};
const char* const kClaimNames[5] = {
    "_ZN11CHandObjectC1EiP4CPedb",
    "_ZN11CHandObjectC2EiP4CPedb",
    "_ZN11CHandObject14ProcessControlEv",
    "_ZN11CHandObject9PreRenderEv",
    "_ZN11CHandObject6RenderEv",
};

bool setup(dt::Ctx& c, Sides& s, Fns& f, uint32_t want) {
    for (int i = 0; i < 5; ++i) {
        f.fn[i][0] = c.origFn(kClaimNames[i]);
        f.fn[i][1] = c.revFn(kClaimNames[i]);
        if (!f.fn[i][0] || !f.fn[i][1]) {
            c.check(false, kClaimNames[i]);
            return false;
        }
    }
    bool ok = true;
    auto patchSlots = [&](int side, const std::string& name,
                          void* value, bool& found) {
        void* anchor = f.fn[0][side];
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
    auto patchName = [&](int side, const char* name, void* value,
                         bool& found) {
        if (!name) return;
        if (side)
            patchSlots(side, std::string("rev_") + name, value,
                       found);
        patchSlots(side, name, value, found);
    };
    for (int side = 0; side < 2; ++side) {
        for (const Sink& sink : kSinks) {
            if (!(sink.mask & want)) continue;
            bool found = false;
            patchName(side, sink.name, sink.fn, found);
            patchName(side, sink.alt, sink.fn, found);
            c.check(found,
                    (std::string("w101 slot GOT ") +
                     (side ? "rev " : "orig ") + sink.name)
                        .c_str());
            if (!found) ok = false;
        }
        struct Global {
            const char* name;
            void* value;
            uint32_t mask;
        };
        Fixture& F = g_fix[side];
        const Global globals[] = {
            {"_ZN10CModelInfo16ms_modelInfoPtrsE",
             (void*)F.modelPtrs, kM_ctor},
            {"RwEngineInstance", (void*)&F.enginePtr, kM_ctor},
            {"_ZN8CMirrors12TypeOfMirrorE",
             (void*)&F.typeOfMirror, kM_render},
        };
        for (const Global& g : globals) {
            if (!(g.mask & want)) continue;
            bool found = false;
            patchName(side, g.name, g.value, found);
            c.check(found,
                    (std::string("w101 slot GOT data ") +
                     (side ? "rev " : "orig ") + g.name)
                        .c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w101 GOT patch sink+global CHandObject");
    return ok;
}

template <typename Fn>
void script(dt::Ctx& c, const std::vector<std::string>& want,
            const std::vector<std::string>& absent, const char* what,
            Fn&& fn) {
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

} // namespace wave101

// ------------------------------------------------------------- cases
DT_TEST(wave101, w101_hand_ctor,
        "_ZN11CHandObjectC1EiP4CPedb",
        "_ZN11CHandObjectC2EiP4CPedb") {
    using namespace wave101;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_ctor)) return;
    using CtorFn = void (*)(void*, int32_t, void*, int32_t);
    auto call = [&](int side, int idx, int32_t model, int32_t left) {
        Fixture& F = g_fix[side];
        reinterpret_cast<CtorFn>(f.fn[idx][side])(F.self, model,
                                                  F.owner, left);
        dumpCtorState();
    };
    script(c,
           {"CObject::CObject(self)",
            "GetAnimHierarchyFromSkinClump(ownerClump)->hierarchy",
            "CEntity::UpdateRpHAnim(owner)",
            "RpHAnimIDGetIndex(hierarchy,23)->5",
            "CEntity::SetModelIndex[vtable6](self,13)",
            "RpAnimBlendClumpInit(selfClump)",
            "CTxdStore::SetCurrentTxd(77,null)",
            "RwTextureRead(\"handmodel\",null)->texture",
            "CObject::SetIsStatic[vtable5](self,0)",
            "state owner=owner bone=5 texture=texture "
            "firstFrame=1 info=0x14 "
            "flags=0x1122334410000400 createdBy=5 modelIdx=13 "
            "rwObject=selfClump handAlpha=0xff"},
           {"engineTransform", "BadVirtual"},
           "w101 ctor c1 kanan texture ketemu", [&](int side) {
               call(side, 0, 13, 0);
           });
    script(c,
           {"RpHAnimIDGetIndex(hierarchy,33)->2",
            "CEntity::SetModelIndex[vtable6](self,17)",
            "RwTextureRead(\"handmodel\",null)->null\n"
            "engineTransform(handmodel->Zandmodel)\n"
            "RwTextureRead(\"Zandmodel\",null)->texture",
            "state owner=owner bone=2 texture=texture",
            "modelIdx=17", "handAlpha=0xff"},
           {"BadVirtual"},
           "w101 ctor c1 kiri retry transform ketemu",
           [&](int side) {
               g_pre.boneIndex = 2;
               g_pre.textureNulls = 1;
               call(side, 0, 17, 1);
           });
    script(c,
           {"RpHAnimIDGetIndex(hierarchy,23)->5",
            "RwTextureRead(\"handmodel\",null)->null",
            "engineTransform(handmodel->Zandmodel)",
            "RwTextureRead(\"Zandmodel\",null)->null",
            "state owner=owner bone=5 texture=null",
            "firstFrame=1", "handAlpha=0xff"},
           {"BadVirtual"},
           "w101 ctor c2 kanan texture dua null quirk",
           [&](int side) {
               g_pre.textureNulls = 2;
               call(side, 1, 13, 0);
           });
    script(c,
           {"RpHAnimIDGetIndex(hierarchy,33)->7",
            "RwTextureRead(\"handmodel\",null)->texture",
            "state owner=owner bone=7 texture=texture",
            "flags=0x1122334410000400"},
           {"engineTransform", "BadVirtual"},
           "w101 ctor c2 kiri texture ketemu", [&](int side) {
               g_pre.boneIndex = 7;
               call(side, 1, 13, 1);
           });
}

DT_TEST(wave101, w101_hand_process,
        "_ZN11CHandObject14ProcessControlEv") {
    using namespace wave101;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_process)) return;
    using Fn = void (*)(void*);
    auto call = [&](int side) {
        Fixture& F = g_fix[side];
        reinterpret_cast<Fn>(f.fn[2][side])(F.self);
        dumpMatState();
    };
    script(c,
           {"GetAnimHierarchyFromSkinClump(ownerClump)->hierarchy",
            "RpHAnimHierarchyGetMatrixArray(hierarchy)->matrices0",
            "CMatrix::CMatrix(tempMatrix,matrices3,0)",
            "CMatrix::operator=(mat,tempMatrix=[300.000000,"
            "301.000000,302.000000,-780.000000,304.000000,"
            "305.000000,306.000000,-784.000000,308.000000,"
            "309.000000,310.000000,-788.000000,312.000000,"
            "313.000000,314.000000,-792.000000])",
            "CMatrix::~CMatrix(tempMatrix,owner=0,rw=matrices3)",
            "CPhysical::RemoveAndAdd(self)",
            "matRw=frame matOwner=9 "
            "flags=0x1122334400000020"},
           {"BadVirtual"},
           "w101 process tulang3 flag bit5 naik", [&](int side) {
               Fixture& F = g_fix[side];
               wr<int32_t>(F.self, 0x200, 3);
               call(side);
           });
    script(c,
           {"CMatrix::CMatrix(tempMatrix,matrices0,0)",
            "CMatrix::~CMatrix(tempMatrix,owner=0,rw=matrices0)",
            "CPhysical::RemoveAndAdd(self)",
            "state mat=[0.000000,1.000000,2.000000,-780.000000,"
            "4.000000,5.000000,6.000000,-784.000000,8.000000,"
            "9.000000,10.000000,-788.000000,12.000000,13.000000,"
            "14.000000,-792.000000]",
            "flags=0xffffffff"},
           {"BadVirtual"},
           "w101 process tulang0 flag penuh", [&](int side) {
               Fixture& F = g_fix[side];
               wr<int32_t>(F.self, 0x200, 0);
               wr<uint64_t>(F.self, 0x28, 0x00000000FFFFFFFFull);
               call(side);
           });
}

DT_TEST(wave101, w101_hand_prerender,
        "_ZN11CHandObject9PreRenderEv") {
    using namespace wave101;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_prerender)) return;
    using Fn = void (*)(void*);
    auto call = [&](int side) {
        Fixture& F = g_fix[side];
        reinterpret_cast<Fn>(f.fn[3][side])(F.self);
        dumpPreRenderState();
    };
    script(c,
           {"GetAnimHierarchyFromSkinClump(ownerClump)->hierarchy",
            "CEntity::UpdateRpHAnim(owner)",
            "CMatrix::CMatrix(tempMatrix,matrices2,0)",
            "CMatrix::UpdateRwMatrix(mat,rwMatrix)",
            "CEntity::UpdateRwFrame(self)",
            "CEntity::UpdateRpHAnim(self)",
            "state firstFrame=0 ownerFlags=0x1820304 "
            "lighting=0.625000 basisZero=0000000000000000 "
            "m3pos=312.000000"},
           {"CSimpleTransform::UpdateRwMatrix", "BadVirtual"},
           "w101 prerender firstframe mat", [&](int side) {
               call(side);
           });
    script(c,
           {"state firstFrame=0 ownerFlags=0x1820304 "
            "lighting=0.625000 basisZero=0001000000000000 "
            "m3pos=312.000000",
            "CEntity::UpdateRwFrame(self)",
            "CEntity::UpdateRpHAnim(self)"},
           {"UpdateRwMatrix", "BadVirtual"},
           "w101 prerender walk sederhana rwobject null",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<uint8_t>(F.self, 0x210, 0);
               wr<void*>(F.self, 0x20, nullptr);
               call(side);
           });
    script(c,
           {"CSimpleTransform::UpdateRwMatrix(selfTransform,"
            "rwMatrix)",
            "state firstFrame=0 ownerFlags=0x1820304 "
            "lighting=0.625000 basisZero=0001111111000000 "
            "m3pos=312.000000",
            "CEntity::UpdateRwFrame(self)"},
           {"CMatrix::UpdateRwMatrix", "BadVirtual"},
           "w101 prerender walk bersarang transform",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<uint8_t>(F.self, 0x210, 0);
               wr<void*>(F.self, 0x18, nullptr);
               wr<uint32_t>(F.nodeInfo[3], 8, 2);
               wr<uint32_t>(F.nodeInfo[4], 8, 0);
               wr<uint32_t>(F.nodeInfo[5], 8, 0);
               wr<uint32_t>(F.nodeInfo[6], 8, 2);
               wr<uint32_t>(F.nodeInfo[7], 8, 1);
               wr<uint32_t>(F.nodeInfo[8], 8, 1);
               wr<uint32_t>(F.nodeInfo[9], 8, 1);
               call(side);
           });
}

DT_TEST(wave101, w101_hand_render,
        "_ZN11CHandObject6RenderEv") {
    using namespace wave101;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_render)) return;
    using Fn = void (*)(void*);
    auto call = [&](int side) {
        Fixture& F = g_fix[side];
        reinterpret_cast<Fn>(f.fn[4][side])(F.self);
        out("state typeOfMirror=" + num(F.typeOfMirror) +
            " texture=" + tagPtr(rd<void*>(F.self, 0x208)));
    };
    script(c, {"state typeOfMirror=3 texture=texture"},
           {"GetFirstAtomic", "RpMaterialSetTexture",
            "CObject::Render"},
           "w101 render mirror spheremap skip", [&](int side) {
               g_fix[side].typeOfMirror = 3;
               call(side);
           });
    script(c,
           {"GetFirstAtomic(selfClump)->atomic\n"
            "RpMaterialSetTexture(material,texture)\n"
            "CObject::Render(self)",
            "state typeOfMirror=0 texture=texture"},
           {"BadVirtual"}, "w101 render jalur penuh",
           [&](int side) { call(side); });
    script(c,
           {"GetFirstAtomic(selfClump)->atomic",
            "RpMaterialSetTexture(material,null)",
            "CObject::Render(self)",
            "state typeOfMirror=2 texture=null"},
           {"BadVirtual"}, "w101 render mirror dua texture null",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.typeOfMirror = 2;
               wr<void*>(F.self, 0x208, nullptr);
               call(side);
           });
}
