// Differential A/B wave 132: kandidat wave131
// SetAtomicRendererCB_BigVehicle 212 0x45F63C dan
// SetAtomicRendererCB_Train 212 0x45F884 GUGUR audit
// (lihat bawah); yang diambil saudara Models
// CVehicleModelInfo::GetWheelPosn 216 byte 0x45FB68
// (TU ModelInfo/VehicleModelInfo.cpp) = 1 simbol,
// 216 byte, 1 badan, 1 case. HEAD 5feb7b8
// (wave131), verified 12.636/18.265 (69,18%),
// cases 15.300.
//
// Audit (ledger + regex DT_TEST gen_includes.py, klaim
// qualified mangled@alamat per baris, +
// status-overrides.csv saat file ini ditulis): sisa
// belum-terklaim 1.364 baris / 1.340 nama unik /
// 894.608 byte, semuanya `reversed`; sesudah file ini
// 1.363 / 1.339 / 894.392, cases 15.300 -> 15.301.
// Rekonsiliasi: klaim DT_TEST menutup 16.901 baris
// (12.636 verified + 4.265 reversed menunggu lulus
// perangkat); sesudah file ini 16.902 (12.636 +
// 4.266). Models 26/6.352 -> 25/6.136. Kantong
// wave92-131 tuntas per simbol diambil.
//
// Kenapa BigVehicle/Train gugur (TERAMATI disasm
// libGTASA.so ab39a4ce di samptest + kompilasi NDK
// clang -O2 -fPIC TU rev VehicleModelInfo.cpp):
// ekor HideDamaged orig memanggil GetFrameNodeName
// DUA kali pada jalur bukan-_dam: nama diambil,
// strstr(name,"_dam") cbz -> GetFrameNodeName(frame)
// lagi (frame disimpan x20), strstr(name,"_ok").
// Rev HideDamaged (helper anonim TU) mengambil nama
// SEKALI dan memakai buffer yang sama untuk kedua
// strstr, jadi log sink A/B pasti beda pada jalur
// _ok/nama lain: menulis case-nya sekarang berarti
// case yang diketahui gagal, atau menyembunyikan
// jumlah panggilan sink dari oracle -- keduanya
// tidak jujur. Divergensi yang sama sudah ada di
// oracle w58_hide_damaged (HideDamagedAtomicCB
// 0x45F358 orig juga refetch, oracle wave58 hanya
// satu GetFrameNodeName; simbolnya masih reversed).
// Tambahan: label asm callback di TU rev salah
// panjang mangle -- 42RenderVehicleReallyLowDetail
// CB_BigVehicle/41RenderVehicleHiDetailAlphaCB_Big
// Vehicle/36RenderVehicleHiDetailCB_BigVehicle/
// 29RenderTrainHiDetailAlphaCB/24RenderTrainHi
// DetailCB, sedangkan orig 41/39/34/26/21 -- jadi
// ref rev tidak mengikat definisi VisibilityPlugins
// .cpp dan jatuh ke stub gen_stubs. Perbaikan rev
// (di luar wewenang worker ini, file lain tidak
// disentuh): HideDamaged mengambil nama per strstr
// seperti orig + betulkan lima label asm; sesudah
// itu BigVehicle/Train (dan penilaian ulang saudara
// SetAtomicRendererCB 240/SetAtomicRendererCB_Boat
// 244/SetAtomicRendererCB_RealHeli 304 yang memakai
// helper yang sama) jadi kandidat jujur berikutnya.
//
// Kenapa GetWheelPosn jujur, bukan traversal/gate
// murni: dipanggil literal langsung, seluruh badan
// teramati persis di sink GOT kedua DSO + state
// fabrikasi. id = wheelIds[index] (rodata orig
// 0x745FDC = {5,7,2,4} TERAMATI; index di luar
// 0..3 tidak diskrip, lihat unchecked), clump lane
// this+0x40, frame = CClumpModelInfo::GetFrameFromId
// (clump,id). vehicleType lane this+0x6C dibaca
// SESUDAH sink itu, cmp w8,#4 kata penuh; arg bit0
// saja (tbnz): bukan-plane atau arg bit0=1 ->
// posn = frame modelling pos (frame+0x50..0x5B)
// bit-persis, selesai. Plane (type==4) dan arg
// bit0=0 -> matrix = RwMatrixCreate(), modelling
// frame+0x20..0x5F disalin utuh 0x40 byte ke
// matrix+0x00..0x3F SESUDAH Create kembali, lalu
// rantai parent frame+0x08: tiap parent bukan-null
// RwMatrixTransform(matrix,parent+0x20,2), parent
// berikutnya dibaca dari lane parent yang baru saja
// dipakai sesudah sink kembali; terakhir posn =
// matrix+0x30..0x3B, tail-call RwMatrixDestroy
// (matrix) (hasilnya dibuang pemanggil void).
// Perekam Transform menulis preset pos ke
// matrix+0x30 supaya asal posn terbukti dari matrix
// pasca-transform, bukan dari frame. Perilaku di
// seberang sink (pencarian frame by id, alokasi/
// transform/destroy matrix sungguhan) tidak diklaim.
//
// Bukti badan (TERAMATI disasm orig alamat+ukuran
// sama ledger; hash terkunci 12527bfd BELUM TERBUKTI
// untuk rincian slot ini + kompilasi rev di atas,
// jadwal rev identik orig modulo prolog/pengelompokan
// salinan qword):
// - Orig: adrp/add wheelIds 0x745FDC, ldr x0,
//   [this,#0x40], ldr w1,[x8,w1,sxtw #2], bl PLT
//   0x21D120 GetFrameFromId (JUMP_SLOT 0x83F940
//   _ZN15CClumpModelInfo14GetFrameFromIdEP7RpClumpi);
//   ldr w8,[this,#0x6C], cmp w8,#4 b.ne akhir,
//   tbnz w20,#0 akhir; bl PLT 0x22F880 RwMatrixCreate
//   (JUMP_SLOT 0x848CF0 _Z14RwMatrixCreatev); empat
//   ldr/str q0 frame+0x50/0x40/0x30/0x20 ->
//   matrix+0x30/0x20/0x10/0x00; ldr x21,[frame,#8],
//   loop cbz -> add x1,parent,#0x20, w2=2, bl PLT
//   0x225550 RwMatrixTransform (JUMP_SLOT 0x843B58
//   _Z17RwMatrixTransformP11RwMatrixTagPKS_
//   15RwOpCombineType), ldr x21,[parent,#8] cbnz
//   ulang; ldr w8,[matrix,#0x38] + ldr x9,
//   [matrix,#0x30] -> posn+0x08/+0x00; b PLT
//   0x21E4C0 RwMatrixDestroy (JUMP_SLOT 0x840310
//   _Z15RwMatrixDestroyP11RwMatrixTag). Cabang akhir:
//   ldr/str w8 frame+0x50/0x54/0x58 -> posn+0/4/8.
// - Rev sama persis: wheelIds statis lokal {5,7,2,4}
//   (rodata TU), lane clump/type, CALL26
//   GetFrameFromId/RwMatrixCreate/RwMatrixTransform,
//   JUMP26 RwMatrixDestroy, cmp #4 + tbnz bit0,
//   salinan modelling ldp/stp q, loop parent+0x20
//   combine 2, posn matrix+0x30 / frame+0x50. Tanpa
//   helper inline/direct-bl selain lane mentah
//   GetClump/FrameParent. Tidak ada divergensi
//   jadwal/reload yang perlu dinyatakan: urutan
//   muat lane terhadap sink identik kedua sisi.
// - Rev klaim: definisi global tunggal
//   VehicleModelInfo.cpp -> rev__ZN17...; tidak ada
//   duplikat nama qualified/pairAt. Keempat sink
//   terdefinisi di libdtrev (GetFrameFromId
//   ClumpModelInfo.cpp, RwMatrixCreate/Destroy
//   RwMatrix.cpp, RwMatrixTransform RwFrame.cpp)
//   jadi slot rev bernama rev_ + mangled; nama
//   polos sisi rev ikut dicoba. Setup gagal
//   eksplisit bila ekspor rev_ klaim, orig bukan
//   base+0x45FB68 persis (origFn nama global,
//   terverifikasi dynsym T di alamat ledger), atau
//   slot GOT wajib hilang di salah satu DSO: tiap
//   sink wajib >=1 slot per DSO (orig tepat 1
//   JUMP_SLOT per sink di atas; semua slot bernama
//   itu di kedua DSO dipatch ke perekam dan
//   dipulihkan sesudah case, kode lain yang memakai
//   slot itu tidak jalan selama case). Tidak ada
//   global fabrikasi: wheelIds rodata kedua sisi
//   hanya dibaca lewat id yang dilog perekam.
//
// Fabrikasi per sisi: info[2] 0x80 (clump +0x40,
// type +0x6C), clump[2] 0x40, frame[3] 0x80
// (parent +0x08, modelling +0x20..0x5F pola bit
// float berbeda per frame termasuk -0.0/NaN),
// matrix[2] 0x50, posn[2] 0x20; seed pola sama
// kedua sisi (info_i clump=CLUMP_i, rantai
// FRAME0->FRAME1->FRAME2->null), oracle log+state
// persis (hash lane penunjuk dimask, tag
// lane/posn-bit dilog terpisah) + model-check
// hadir/absen per skrip. Perekam GetFrameFromId/
// RwMatrixCreate kembali antrean penunjuk preset;
// Transform menulis preset pos bila diminta skrip;
// Destroy kembali int preset yang dibuang klaim.
//
// Semantik perekam yang memutasi dinyatakan eksplisit
// (sekali per skrip): 11 GetFrameFromId mengganti
// lane type INFO0 0->4 (gate dibaca sesudah sink);
// 12 GetFrameFromId mengganti lane type 4->0;
// 13 GetFrameFromId mengganti lane clump INFO0
// (lane tidak dibaca ulang); 14 RwMatrixCreate
// mengganti lane parent FRAME0 FRAME1->FRAME2
// (parent dibaca sesudah Create+salinan);
// 15 RwMatrixCreate mengganti modelling pos FRAME0
// (salinan sesudah Create); 16 RwMatrixTransform
// pertama mengosongkan lane parent FRAME1 (parent
// berikutnya dibaca sesudah sink, loop berhenti);
// 17 RwMatrixDestroy menimpa posn sesudah posn
// ditulis klaim (urutan tail-call terbukti);
// 18 GetFrameFromId reentransi klaim bersarang
// INFO1; 19 RwMatrixCreate reentransi klaim
// bersarang INFO1 cabang akhir. Jadwal/reload/gate
// lain tidak diskrip; preset sink hanya penunjuk/
// int fabrikasi yang dibuang/dibaca klaim apa adanya.
//
// Yang ditolak gelombang ini: BigVehicle/Train
// (divergensi refetch + label asm salah mangle di
// atas), saudara Models SetRenderPipelines 124
// 0x45E334 / SetAtomicRenderCallbacks 140 0x45E2A8 /
// SetCarCustomPlate 140 0x45EC44 (orkestrasi/gate
// clump, bukan termurah jujur), ReduceMaterialsIn
// Vehicle 344 / FindEditableMaterialList 344
// (orkestrasi traversal ForAllAtomics + xtra +
// global maxNumMat*, lebih mahal dari klaim ini),
// Im2DRenderQuad 120 0x6DBE74 (RwIm2D hindari),
// CShadowCamera D1/D2 4 byte alias satu badan (dtor
// hindari), DrawBorderAroundTexture 8 (gate stub),
// saudara traversal SetCustomCarPlateCB 56 /
// SetCustomCarPlateAfterUpgradeCB 52 (traversal
// murni, tetap ditolak), dan sisa daftar hindari
// wave39-131 utuh (CCheat, NVEvent/AppEventHandler/
// RsEventHandler, RwIm2D/CFont render-print, jpeg
// controller/wrapper, deflate/trees, png_image,
// mpg123, OpenAL/OAL, NvAPKInit/Size/Close, RQ draw/
// texture-target-shader/rqInit/SwapBuffers, CdStream/
// CStreaming sebagai klaim, EmuRenderTarget/barstate/
// ImplShader/EmuShader/ES2Shader, InteriorShop/
// BreakObject/clouds/fluff, Rs*/skeleton, baintogl/
// basprigl, RQES2Texture/Shader sebagai klaim,
// CGlass/C3dMarkers/CMirrors, im3dpipe sebagai
// klaim, callback traversal Clump/Ped/Models lain,
// CustomBuilding renderer gate, RwRenderState
// sebagai klaim, OpenGLLights, CShadowCamera D1/D2,
// TextureDatabaseRuntime/Entry, PlantMgr/PostEffects/
// WaterLevel, CFileLoader, CAEAudioHardware sebagai
// klaim, p2core, MP3Bank, AEStream, ColStore/
// IplStore, Shopping, D0 deleting-dtor, CRope/CRopes,
// CCollision sisa, CAEPedSpeech, Interior_c/Group,
// CPlayerInfo, Fire/Projectile/Coronas/InteriorOffice,
// Main/Entity/Renderer/World, Roadsign/MobileMenu,
// nested Init/Fx Init, loader Init_overlay, sisa
// besar CObject/CCarCtrl/CCamera/CCam/
// CVehicleModelInfo/Models/Vehicle/Audio/Radio,
// LoadPathSplines, CWeapon/CShadows/CPhysical/
// CAEVehicleAudioEntity mahal, CopyObjectsCB,
// CMemoryMgr::InternalRealloc, CGridRef::Init,
// CPad::UpdatePads/Update, TexelToColor8888,
// SecuromStateDisplay, DoGameState,
// AND_SystemInitialize, CAEStreamingChannel,
// CAESoundManager::Service, nvGetSystemCapabilities,
// MenuScreen, CPlayerSkin, CAEStreamThread,
// TextureDatabaseEntry, CPlantColEntEntry, C3dMarker,
// DrawBorderAroundTexture/GetShadowRwTexture,
// StalacAlloc/textureCompare, CSpecialFX::Render/
// Render2DFXs, CCoronas reflections, CUserDisplay::
// Process, CTempColModels::Shutdown, HandleSwimWake,
// FlowScreen::OnBack, CFileMgr::CloseFile gate,
// CAEStaticChannel::SetAudioBuffer, IsOnScreen,
// CGrassRenderer::FlushTriPlantBuffer gate,
// DrawTriPlants sebagai klaim, ES2BindActiveTextures,
// customCarPipelineSetupAtomicCB, IdleThread/
// Render_BeforeClouds, RxHeapGetGlobalHeap,
// RwRasterSetKeepCPU, ResetBlend/InvalidateRState,
// PerformanceWarning, Breakable*, HasLoadTask/
// AddLoaderTask, RenderStuffInBuffer/CPlaneTrails::
// Render, CSkidmarks::Shutdown, SurfaceInfos_c::Init,
// Fx_c::Init, GetModelFromName, CCollisionPlugin::
// SetModelInfo, CCustomBuildingRenderer gate,
// emu_Shutdown, RQ_CheckError/OS_DebugBreak,
// pluginSpecMatStreamReadCB, CreateCustomOpenGLObjPipe,
// RemoveEscalatorsForEntity, _rwRenderPipelineOpen/
// Close, gate/skeleton/orkestrasi murni, dtor/ctor
// keluarga hindari, kantong wave92-131 tuntas per
// simbol diambil).
// Kandidat berikutnya: sesudah perbaikan rev
// HideDamaged refetch + lima label asm callback,
// SetAtomicRendererCB_BigVehicle 212 0x45F63C dan/
// atau SetAtomicRendererCB_Train 212 0x45F884
// (sink HasAlpha/HideDamaged dinilai per sink/
// global), lalu saudara HideDamaged lain dinilai
// ulang; SetRenderPipelines 124 /
// SetAtomicRenderCallbacks 140 / SetCarCustomPlate
// 140 kemungkinan orkestrasi/gate, jangan paksa;
// saudara traversal 56/52 tetap ditolak.
// Simbol besar berikut tetap keluarga hindari:
// CCamera::CamControl 13048, NVEventJNIInit 8912,
// CCarCtrl::GenerateOneRandomCar 7656,
// CPlayerInfo::Process 7420, CCam::
// Process_FollowPed_SA 7152, CEscalator::Update 1988.
//
// Unchecked: index di luar 0..3 (baca wheelIds di
// luar batas, isi rodata tetangga beda per DSO),
// frame null dari GetFrameFromId (deref modelling/
// parent tanpa guard kedua cabang), matrix null
// dari RwMatrixCreate (salinan modelling tanpa
// guard), rantai parent siklik (loop tak berhenti),
// isi seberang sink tidak diklaim. Slot GOT di DSO
// terkunci 12527bfd belum teruji (setup gagal
// eksplisit bila hilang), dynamic-init libdtrev
// dineuter infra, fabrikasi di-seed per skrip jadi
// tidak bergantung padanya.
//
// Klaim file ini: 1 simbol, 1 case, `reversed`,
// dipanggil literal di body case-nya:
//   w132_getwheelposn  CVehicleModelInfo::
//                      GetWheelPosn 0x45FB68
//
// BELUM TERBUKTI: file ini belum dijalankan di
// perangkat (ADB offline saat ditulis); verified
// tidak naik karena file ini ditulis. Integrator:
// regen cases.inc/ledger.inc lewat
// device-test/tools/gen_includes.py; case yang lulus
// menaikkan tepat simbol daftarnya.
#define _GNU_SOURCE 1
#include "../framework.h"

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

namespace wave132 {

// ---------------------------------------------------- outcome + fake
std::vector<std::string> g_out;
void out(const std::string& s) { g_out.push_back(s); }
std::string num(long long v) { return std::to_string(v); }
std::string hex64(uint64_t v) {
    char buf[24];
    std::snprintf(buf, sizeof buf, "%016llx",
                  (unsigned long long)v);
    return buf;
}
std::string hex32(uint32_t v) {
    char buf[16];
    std::snprintf(buf, sizeof buf, "%08x", v);
    return buf;
}
template <typename T> void wr(void* p, size_t off, T v) {
    std::memcpy(static_cast<unsigned char*>(p) + off, &v, sizeof v);
}
template <typename T> T rd(const void* p, size_t off) {
    T v;
    std::memcpy(&v, static_cast<const unsigned char*>(p) + off,
                sizeof v);
    return v;
}
std::string hashBytes(const unsigned char* p, size_t n) {
    uint64_t h = 1469598103934665603ull;
    for (size_t i = 0; i < n; ++i) {
        h ^= p[i];
        h *= 1099511628211ull;
    }
    return hex64(h);
}
template <size_t N>
std::string hashMasked(const unsigned char (&a)[N],
                       std::initializer_list<size_t> lanes) {
    unsigned char buf[N];
    std::memcpy(buf, a, N);
    for (size_t off : lanes) std::memset(buf + off, 0, sizeof(void*));
    return hashBytes(buf, N);
}

struct Fixture {
    alignas(8) unsigned char info[2][0x80];
    alignas(8) unsigned char clump[2][0x40];
    alignas(8) unsigned char frame[3][0x80];
    alignas(8) unsigned char matrix[2][0x50];
    alignas(8) unsigned char posn[2][0x20];
};
alignas(8) static Fixture g_fix[2];
int g_side = 0;
void* g_claimFn[2] = {nullptr, nullptr};

// tag: 0 null, 1/2 INFO, 3/4 CLUMP, 5/6/7 FRAME,
// 8/9 MATRIX, 10/11 POSN, 12 SENTINEL
void* ptrByTag(int tag) {
    Fixture& F = g_fix[g_side];
    switch (tag) {
    case 1: return F.info[0];
    case 2: return F.info[1];
    case 3: return F.clump[0];
    case 4: return F.clump[1];
    case 5: return F.frame[0];
    case 6: return F.frame[1];
    case 7: return F.frame[2];
    case 8: return F.matrix[0];
    case 9: return F.matrix[1];
    case 10: return F.posn[0];
    case 11: return F.posn[1];
    case 12: return reinterpret_cast<void*>(uintptr_t(0x1000));
    default: return nullptr;
    }
}
std::string tagPtr(const void* p) {
    if (!p) return "null";
    if (p == reinterpret_cast<const void*>(uintptr_t(0x1000)))
        return "SENTINEL";
    Fixture& F = g_fix[g_side];
    const unsigned char* q = static_cast<const unsigned char*>(p);
    auto inside = [&](const unsigned char* base, size_t n,
                      const char* name) -> std::string {
        if (q >= base && q < base + n) {
            if (q == base) return name;
            char buf[32];
            std::snprintf(buf, sizeof buf, "%s+0x%zx", name,
                          (size_t)(q - base));
            return buf;
        }
        return "";
    };
    std::string s;
    for (int i = 0; i < 2; ++i) {
        if (!(s = inside(F.info[i], sizeof F.info[i],
                         ("INFO" + num(i)).c_str()))
                 .empty())
            return s;
        if (!(s = inside(F.clump[i], sizeof F.clump[i],
                         ("CLUMP" + num(i)).c_str()))
                 .empty())
            return s;
        if (!(s = inside(F.matrix[i], sizeof F.matrix[i],
                         ("MATRIX" + num(i)).c_str()))
                 .empty())
            return s;
        if (!(s = inside(F.posn[i], sizeof F.posn[i],
                         ("POSN" + num(i)).c_str()))
                 .empty())
            return s;
    }
    for (int i = 0; i < 3; ++i)
        if (!(s = inside(F.frame[i], sizeof F.frame[i],
                         ("FRAME" + num(i)).c_str()))
                 .empty())
            return s;
    return "BADPTR";
}

struct Preset {
    int mutateMode = 0;
    bool mutated = false;
    int frameTag[8] = {5, 5, 5, 5, 5, 5, 5, 5};
    int frameLen = 0;
    int framePos = 0;
    int matrixTag[8] = {8, 8, 8, 8, 8, 8, 8, 8};
    int matrixLen = 0;
    int matrixPos = 0;
    bool transformWritesPos = false;
    uint32_t transformPos[3] = {0, 0, 0};
    int32_t destroyRet = 0;
};
Preset g_pre;
int g_getFrameCount = 0, g_createCount = 0;
int g_transformCount = 0, g_destroyCount = 0;

void seedBase(int side) {
    Fixture& F = g_fix[side];
    for (int i = 0; i < 2; ++i) {
        std::memset(F.info[i], 0x40 + i, sizeof F.info[i]);
        wr<void*>(F.info[i], 0x40, F.clump[i]);
        wr<int32_t>(F.info[i], 0x6C, 0);
        std::memset(F.clump[i], 0x50 + i, sizeof F.clump[i]);
        std::memset(F.matrix[i], 0xA0 + i, sizeof F.matrix[i]);
        std::memset(F.posn[i], 0xB0 + i, sizeof F.posn[i]);
    }
    for (int i = 0; i < 3; ++i) {
        std::memset(F.frame[i], 0x60 + i, sizeof F.frame[i]);
        wr<void*>(F.frame[i], 0x08,
                  i < 2 ? static_cast<void*>(F.frame[i + 1])
                        : nullptr);
        // Modelling +0x20..0x5F: pola bit float
        // berbeda per frame/lane, termasuk -0.0/NaN.
        for (int j = 0; j < 16; ++j) {
            uint32_t bits = 0x3F800000u +
                            (uint32_t)(i * 0x01000000 + j * 0x00010000);
            if (j == 12) bits = 0x80000000u; // pos.x -0.0
            if (j == 13) bits = 0x7FC00001u; // pos.y NaN
            if (j == 14)
                bits = 0xC0200000u + (uint32_t)(i << 16); // pos.z
            wr<uint32_t>(F.frame[i], 0x20 + j * 4, bits);
        }
    }
}
void setType(int infoIdx, int32_t type) {
    wr<int32_t>(g_fix[g_side].info[infoIdx], 0x6C, type);
}
void setClumpLane(int infoIdx, int tag) {
    wr<void*>(g_fix[g_side].info[infoIdx], 0x40, ptrByTag(tag));
}
void setParent(int frameIdx, int tag) {
    wr<void*>(g_fix[g_side].frame[frameIdx], 0x08, ptrByTag(tag));
}
void queueFrame(int tag) {
    if (g_pre.frameLen < 8)
        g_pre.frameTag[g_pre.frameLen++] = tag;
}
void queueMatrix(int tag) {
    if (g_pre.matrixLen < 8)
        g_pre.matrixTag[g_pre.matrixLen++] = tag;
}
std::string posnBits(int idx) {
    Fixture& F = g_fix[g_side];
    return hex32(rd<uint32_t>(F.posn[idx], 0x00)) + "/" +
           hex32(rd<uint32_t>(F.posn[idx], 0x04)) + "/" +
           hex32(rd<uint32_t>(F.posn[idx], 0x08));
}
void dumpState() {
    Fixture& F = g_fix[g_side];
    out("state getframe=" + num(g_getFrameCount) +
        " create=" + num(g_createCount) +
        " transform=" + num(g_transformCount) +
        " destroy=" + num(g_destroyCount) +
        " clump0=" + tagPtr(rd<void*>(F.info[0], 0x40)) +
        " type0=" + num(rd<int32_t>(F.info[0], 0x6C)) +
        " clump1=" + tagPtr(rd<void*>(F.info[1], 0x40)) +
        " type1=" + num(rd<int32_t>(F.info[1], 0x6C)) +
        " parent0=" + tagPtr(rd<void*>(F.frame[0], 0x08)) +
        " parent1=" + tagPtr(rd<void*>(F.frame[1], 0x08)) +
        " parent2=" + tagPtr(rd<void*>(F.frame[2], 0x08)) +
        " posn0=" + posnBits(0) + " posn1=" + posnBits(1) +
        " hash=" + hashMasked(F.info[0], {0x40}) + "/" +
        hashMasked(F.info[1], {0x40}) + "/" +
        hashMasked(F.frame[0], {0x08}) + "/" +
        hashMasked(F.frame[1], {0x08}) + "/" +
        hashMasked(F.frame[2], {0x08}) + "/" +
        hashBytes(F.matrix[0], sizeof F.matrix[0]) + "/" +
        hashBytes(F.matrix[1], sizeof F.matrix[1]) + "/" +
        hashBytes(F.posn[0], sizeof F.posn[0]) + "/" +
        hashBytes(F.posn[1], sizeof F.posn[1]));
}

// ------------------------------------------------------------ recorders
// Mode mutasi (sekali per skrip, lihat header):
// 11 GetFrameFromId: type INFO0 0->4
// 12 GetFrameFromId: type INFO0 4->0
// 13 GetFrameFromId: lane clump INFO0=CLUMP1
// 14 RwMatrixCreate: parent FRAME0=FRAME2
// 15 RwMatrixCreate: modelling pos FRAME0 diganti
// 16 RwMatrixTransform: parent FRAME1=null
// 17 RwMatrixDestroy: posn0 ditimpa
// 18 GetFrameFromId: reentransi klaim INFO1
// 19 RwMatrixCreate: reentransi klaim INFO1
void callClaim(int side, int infoIdx, int32_t index, int posnIdx,
               int32_t arg);
void maybeMutate(int atMode) {
    if (g_pre.mutated || g_pre.mutateMode != atMode) return;
    g_pre.mutated = true;
    Fixture& F = g_fix[g_side];
    out("mutasi(mode=" + num(atMode) + ")");
    if (atMode == 11) {
        wr<int32_t>(F.info[0], 0x6C, 4);
    } else if (atMode == 12) {
        wr<int32_t>(F.info[0], 0x6C, 0);
    } else if (atMode == 13) {
        wr<void*>(F.info[0], 0x40, ptrByTag(4));
    } else if (atMode == 14) {
        wr<void*>(F.frame[0], 0x08, ptrByTag(7));
    } else if (atMode == 15) {
        wr<uint32_t>(F.frame[0], 0x50, 0x40400000u);
        wr<uint32_t>(F.frame[0], 0x54, 0x40800000u);
        wr<uint32_t>(F.frame[0], 0x58, 0x40A00000u);
    } else if (atMode == 16) {
        wr<void*>(F.frame[1], 0x08, nullptr);
    } else if (atMode == 17) {
        wr<uint32_t>(F.posn[0], 0x00, 0xDEADBEEFu);
        wr<uint32_t>(F.posn[0], 0x04, 0xCAFEBABEu);
        wr<uint32_t>(F.posn[0], 0x08, 0x0BADF00Du);
    } else if (atMode == 18 || atMode == 19) {
        callClaim(g_side, 1, 0, 1, 1);
        out("reentransi-selesai");
    }
}
void* rec_GetFrameFromId(void* clump, int32_t id) {
    ++g_getFrameCount;
    int tag = 5;
    if (g_pre.framePos < g_pre.frameLen)
        tag = g_pre.frameTag[g_pre.framePos++];
    out("CClumpModelInfo::GetFrameFromId[sink](clump=" +
        tagPtr(clump) + ",id=" + num(id) +
        ")->" + tagPtr(ptrByTag(tag)));
    maybeMutate(11);
    maybeMutate(12);
    maybeMutate(13);
    maybeMutate(18);
    return ptrByTag(tag);
}
void* rec_RwMatrixCreate() {
    ++g_createCount;
    int tag = 8;
    if (g_pre.matrixPos < g_pre.matrixLen)
        tag = g_pre.matrixTag[g_pre.matrixPos++];
    out("RwMatrixCreate[sink]()->" + tagPtr(ptrByTag(tag)));
    maybeMutate(14);
    maybeMutate(15);
    maybeMutate(19);
    return ptrByTag(tag);
}
void* rec_RwMatrixTransform(void* matrix, const void* src,
                            int32_t combine) {
    ++g_transformCount;
    out("RwMatrixTransform[sink](matrix=" + tagPtr(matrix) +
        ",src=" + tagPtr(src) +
        ",combine=" + num(combine) + ",srchash=" +
        hashBytes(static_cast<const unsigned char*>(src), 0x40) +
        ",mathash=" +
        hashBytes(static_cast<const unsigned char*>(matrix),
                  0x40) +
        ")");
    if (g_pre.transformWritesPos) {
        for (int j = 0; j < 3; ++j)
            wr<uint32_t>(matrix, 0x30 + j * 4,
                         g_pre.transformPos[j] +
                             (uint32_t)(g_transformCount << 16));
    }
    maybeMutate(16);
    return matrix;
}
int32_t rec_RwMatrixDestroy(void* matrix) {
    ++g_destroyCount;
    out("RwMatrixDestroy[sink](matrix=" + tagPtr(matrix) +
        ",mathash=" +
        hashBytes(static_cast<const unsigned char*>(matrix),
                  0x40) +
        ")");
    maybeMutate(17);
    return g_pre.destroyRet;
}
void callClaim(int side, int infoIdx, int32_t index, int posnIdx,
               int32_t arg) {
    Fixture& F = g_fix[side];
    reinterpret_cast<void (*)(void*, int32_t, void*, int32_t)>(
        g_claimFn[side])(F.info[infoIdx], index, F.posn[posnIdx],
                         arg);
    out("kembali posn" + num(posnIdx) + "=" + posnBits(posnIdx));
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
    ~Sides() {
        for (auto& p : patches) p.restore();
    }
};

bool setup(dt::Ctx& c, Sides& s, void* fn[2]) {
    const char* mangled =
        "_ZN17CVehicleModelInfo12GetWheelPosnEiR7CVectorb";
    fn[0] = c.origFn(mangled);
    fn[1] = c.revFn(mangled);
    if (!fn[0] || !fn[1]) {
        c.check(false, mangled);
        return false;
    }
    g_claimFn[0] = fn[0];
    g_claimFn[1] = fn[1];
    Dl_info info{};
    uintptr_t base = 0;
    if (dladdr(fn[0], &info) && info.dli_fbase)
        base = reinterpret_cast<uintptr_t>(info.dli_fbase);
    c.check(base != 0 &&
                reinterpret_cast<uintptr_t>(fn[0]) == base + 0x45FB68u,
            "w132 orig base+alamat ledger");
    if (!base || reinterpret_cast<uintptr_t>(fn[0]) != base + 0x45FB68u)
        return false;
    bool ok = true;
    auto patchName = [&](int side, const std::string& name,
                         void* value, int& found) {
        for (void** slot : findGotSlots(fn[side], name.c_str())) {
            ++found;
            bool dup = false;
            for (auto& p : s.patches)
                if (p.slot == slot) dup = true;
            if (dup) continue;
            s.patches.emplace_back();
            if (!s.patches.back().apply(slot, value)) ok = false;
        }
    };
    auto patchBoth = [&](const char* name, void* value,
                         const char* what) {
        for (int side = 0; side < 2; ++side) {
            int found = 0;
            if (side)
                patchName(side, std::string("rev_") + name, value,
                          found);
            patchName(side, name, value, found);
            c.check(found >= 1, what);
            if (found < 1) ok = false;
        }
    };
    patchBoth("_ZN15CClumpModelInfo14GetFrameFromIdEP7RpClumpi",
              reinterpret_cast<void*>(&rec_GetFrameFromId),
              "w132 slot GOT GetFrameFromId");
    patchBoth("_Z14RwMatrixCreatev",
              reinterpret_cast<void*>(&rec_RwMatrixCreate),
              "w132 slot GOT RwMatrixCreate");
    patchBoth("_Z17RwMatrixTransformP11RwMatrixTagPKS_"
              "15RwOpCombineType",
              reinterpret_cast<void*>(&rec_RwMatrixTransform),
              "w132 slot GOT RwMatrixTransform");
    patchBoth("_Z15RwMatrixDestroyP11RwMatrixTag",
              reinterpret_cast<void*>(&rec_RwMatrixDestroy),
              "w132 slot GOT RwMatrixDestroy");
    c.check(ok, "w132 GOT patch getwheelposn");
    return ok;
}

template <typename Fn>
void script(dt::Ctx& c, const std::vector<std::string>& want,
            const std::vector<std::string>& absent, const char* what,
            Fn&& fn) {
    std::vector<std::string> logs[2];
    for (int side = 0; side < 2; ++side) {
        g_side = side;
        g_out.clear();
        g_pre = Preset{};
        g_getFrameCount = g_createCount = 0;
        g_transformCount = g_destroyCount = 0;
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

void runGetWheelPosn(dt::Ctx& c, void* fn[2]) {
    (void)fn;
    auto call = [&](int side, int infoIdx, int32_t index,
                    int posnIdx, int32_t arg) {
        callClaim(side, infoIdx, index, posnIdx, arg);
        dumpState();
    };
    // Bukan plane, index0: id5, posn dari frame,
    // sink matrix absen.
    script(c,
           {"GetFrameFromId[sink](clump=CLUMP0,id=5)->FRAME0",
            "kembali posn0=80000000/7fc00001/c0200000",
            "getframe=1 create=0 transform=0 destroy=0"},
           {"BADPTR", "RwMatrixCreate[sink]",
            "RwMatrixTransform[sink]", "RwMatrixDestroy[sink]"},
           "w132 wheel bukan-plane index0",
           [&](int side) {
               queueFrame(5);
               call(side, 0, 0, 0, 0);
           });
    // wheelIds lengkap: index1/2/3 -> id7/2/4,
    // frame preset berbeda per panggilan.
    script(c,
           {"id=7)->FRAME1", "id=2)->FRAME2", "id=4)->FRAME0",
            "posn0=c0300000", "getframe=3 create=0"},
           {"BADPTR", "RwMatrixCreate[sink]"},
           "w132 wheel ids 7/2/4",
           [&](int side) {
               queueFrame(6);
               queueFrame(7);
               queueFrame(5);
               call(side, 0, 1, 0, 0);
               call(side, 0, 2, 0, 0);
               call(side, 0, 3, 0, 0);
           });
    // Plane arg1: cabang akhir, matrix absen.
    script(c,
           {"id=5)->FRAME0", "type0=4",
            "kembali posn0=80000000/7fc00001/c0200000",
            "create=0 transform=0 destroy=0"},
           {"BADPTR", "RwMatrixCreate[sink]"},
           "w132 wheel plane arg1",
           [&](int side) {
               setType(0, 4);
               queueFrame(5);
               call(side, 0, 0, 0, 1);
           });
    // Plane arg2 (bit0=0): cabang matrix, rantai
    // dua parent, transform menulis pos preset.
    script(c,
           {"RwMatrixCreate[sink]()->MATRIX0",
            "RwMatrixTransform[sink](matrix=MATRIX0,"
            "src=FRAME1+0x20,combine=2",
            "src=FRAME2+0x20,combine=2",
            "RwMatrixDestroy[sink](matrix=MATRIX0",
            "kembali posn0=3f820000/40020000/40420000",
            "create=1 transform=2 destroy=1"},
           {"BADPTR", "src=FRAME0+0x20"},
           "w132 wheel plane arg2 rantai",
           [&](int side) {
               setType(0, 4);
               queueFrame(5);
               queueMatrix(8);
               g_pre.transformWritesPos = true;
               g_pre.transformPos[0] = 0x3F800000u;
               g_pre.transformPos[1] = 0x40000000u;
               g_pre.transformPos[2] = 0x40400000u;
               call(side, 0, 0, 0, 2);
           });
    // Plane arg-2 (bit0=0), parent null: salinan
    // modelling saja, transform absen, posn=frame pos.
    script(c,
           {"RwMatrixCreate[sink]()->MATRIX0",
            "kembali posn0=80000000/7fc00001/c0200000",
            "transform=0 destroy=1", "parent0=null"},
           {"BADPTR", "RwMatrixTransform[sink]"},
           "w132 wheel plane arg-2 parent null",
           [&](int side) {
               setType(0, 4);
               setParent(0, 0);
               queueFrame(5);
               queueMatrix(8);
               call(side, 0, 0, 0, -2);
           });
    // Plane arg3/arg-1 (bit0=1): cabang akhir.
    script(c,
           {"getframe=2 create=0 transform=0 destroy=0"},
           {"BADPTR", "RwMatrixCreate[sink]"},
           "w132 wheel plane arg3/-1",
           [&](int side) {
               setType(0, 4);
               queueFrame(5);
               queueFrame(5);
               call(side, 0, 0, 0, 3);
               call(side, 0, 0, 0, -1);
           });
    // Type 3/5/-1 bukan plane persis kata penuh.
    script(c,
           {"getframe=3 create=0", "type0=-1"},
           {"BADPTR", "RwMatrixCreate[sink]"},
           "w132 wheel type 3/5/-1",
           [&](int side) {
               queueFrame(5);
               queueFrame(5);
               queueFrame(5);
               setType(0, 3);
               call(side, 0, 0, 0, 0);
               setType(0, 5);
               call(side, 0, 0, 0, 0);
               setType(0, -1);
               call(side, 0, 0, 0, 0);
           });
    // Plane frame=FRAME1: parent FRAME2 saja.
    script(c,
           {"id=7)->FRAME1", "src=FRAME2+0x20,combine=2",
            "transform=1", "posn0=c0300000"},
           {"BADPTR", "src=FRAME1+0x20"},
           "w132 wheel plane frame1",
           [&](int side) {
               setType(0, 4);
               queueFrame(6);
               queueMatrix(8);
               call(side, 0, 1, 0, 0);
           });
    // Lane clump SENTINEL/null diteruskan apa adanya.
    script(c,
           {"clump=SENTINEL,id=5", "clump=null,id=5",
            "getframe=2 create=0"},
           {"BADPTR", "RwMatrixCreate[sink]"},
           "w132 wheel clump sentinel/null",
           [&](int side) {
               queueFrame(5);
               queueFrame(5);
               setClumpLane(0, 12);
               call(side, 0, 0, 0, 0);
               setClumpLane(0, 0);
               call(side, 0, 0, 0, 0);
           });
    // INFO1/POSN1/MATRIX1, hasil Destroy preset
    // dibuang.
    script(c,
           {"clump=CLUMP1,id=4)->FRAME2",
            "RwMatrixCreate[sink]()->MATRIX1",
            "RwMatrixDestroy[sink](matrix=MATRIX1",
            "posn1=80000000/7fc00001/c0400000"},
           {"BADPTR"},
           "w132 wheel info1 matrix1",
           [&](int side) {
               setType(1, 4);
               queueFrame(7);
               queueMatrix(9);
               g_pre.destroyRet = -7;
               call(side, 1, 3, 1, 0);
           });
    // Mutasi type 0->4 di GetFrameFromId: gate
    // dibaca sesudah sink, cabang matrix jalan.
    script(c,
           {"mutasi(mode=11)", "RwMatrixCreate[sink]",
            "type0=4", "create=1"},
           {"BADPTR"},
           "w132 wheel mutasi type naik",
           [&](int side) {
               queueFrame(5);
               queueMatrix(8);
               g_pre.mutateMode = 11;
               call(side, 0, 0, 0, 0);
           });
    // Mutasi type 4->0: cabang akhir.
    script(c,
           {"mutasi(mode=12)", "type0=0", "create=0"},
           {"BADPTR", "RwMatrixCreate[sink]"},
           "w132 wheel mutasi type turun",
           [&](int side) {
               setType(0, 4);
               queueFrame(5);
               g_pre.mutateMode = 12;
               call(side, 0, 0, 0, 0);
           });
    // Mutasi lane clump sesudah dibaca: state akhir
    // CLUMP1, panggilan tetap CLUMP0.
    script(c,
           {"mutasi(mode=13)", "clump=CLUMP0,id=5",
            "clump0=CLUMP1"},
           {"BADPTR", "clump=CLUMP1,id=5"},
           "w132 wheel mutasi lane clump",
           [&](int side) {
               queueFrame(5);
               g_pre.mutateMode = 13;
               call(side, 0, 0, 0, 0);
           });
    // Mutasi parent di Create: parent dibaca sesudah
    // Create+salinan, langsung FRAME2.
    script(c,
           {"mutasi(mode=14)", "src=FRAME2+0x20,combine=2",
            "transform=1", "parent0=FRAME2"},
           {"BADPTR", "src=FRAME1+0x20"},
           "w132 wheel mutasi parent create",
           [&](int side) {
               setType(0, 4);
               queueFrame(5);
               queueMatrix(8);
               g_pre.mutateMode = 14;
               call(side, 0, 0, 0, 0);
           });
    // Mutasi modelling pos di Create: salinan
    // sesudah Create, posn preset mutasi.
    script(c,
           {"mutasi(mode=15)",
            "kembali posn0=40400000/40800000/40a00000",
            "transform=0"},
           {"BADPTR", "RwMatrixTransform[sink]"},
           "w132 wheel mutasi modelling create",
           [&](int side) {
               setType(0, 4);
               setParent(0, 0);
               queueFrame(5);
               queueMatrix(8);
               g_pre.mutateMode = 15;
               call(side, 0, 0, 0, 0);
           });
    // Mutasi parent FRAME1=null di Transform
    // pertama: loop berhenti, transform=1.
    script(c,
           {"mutasi(mode=16)", "src=FRAME1+0x20,combine=2",
            "transform=1", "parent1=null"},
           {"BADPTR", "src=FRAME2+0x20"},
           "w132 wheel mutasi parent transform",
           [&](int side) {
               setType(0, 4);
               queueFrame(5);
               queueMatrix(8);
               g_pre.mutateMode = 16;
               call(side, 0, 0, 0, 0);
           });
    // Mutasi Destroy menimpa posn sesudah klaim
    // menulisnya: state akhir preset mutasi.
    script(c,
           {"mutasi(mode=17)",
            "kembali posn0=deadbeef/cafebabe/0badf00d",
            "destroy=1"},
           {"BADPTR"},
           "w132 wheel mutasi destroy posn",
           [&](int side) {
               setType(0, 4);
               setParent(0, 0);
               queueFrame(5);
               queueMatrix(8);
               g_pre.mutateMode = 17;
               call(side, 0, 0, 0, 0);
           });
    // Reentransi GetFrameFromId: dalam INFO1
    // arg1 cabang akhir sebelum luar lanjut.
    script(c,
           {"mutasi(mode=18)", "clump=CLUMP1,id=5)->FRAME1",
            "reentransi-selesai", "getframe=2 create=0",
            "posn1=80000000/7fc00001/c0300000"},
           {"BADPTR", "RwMatrixCreate[sink]"},
           "w132 wheel reentransi getframe",
           [&](int side) {
               queueFrame(5);
               queueFrame(6);
               g_pre.mutateMode = 18;
               call(side, 0, 0, 0, 0);
           });
    // Reentransi Create: dalam INFO1 arg1 cabang
    // akhir, luar plane lanjut salinan+rantai.
    script(c,
           {"mutasi(mode=19)", "clump=CLUMP1,id=5)->FRAME1",
            "reentransi-selesai", "getframe=2 create=1",
            "transform=2 destroy=1"},
           {"BADPTR"},
           "w132 wheel reentransi create",
           [&](int side) {
               setType(0, 4);
               queueFrame(5);
               queueFrame(6);
               queueMatrix(8);
               g_pre.mutateMode = 19;
               call(side, 0, 0, 0, 0);
           });
    // Dua panggilan berurutan: plane lalu
    // bukan-plane, antrean frame/matrix berurutan.
    script(c,
           {"getframe=2 create=1 transform=2 destroy=1",
            "posn0=80000000/7fc00001/c0200000"},
           {"BADPTR"},
           "w132 wheel dua panggilan",
           [&](int side) {
               setType(0, 4);
               queueFrame(5);
               queueFrame(5);
               queueMatrix(8);
               call(side, 0, 0, 0, 0);
               setType(0, 0);
               call(side, 0, 0, 0, 0);
           });
}

} // namespace wave132

DT_TEST(wave132, w132_getwheelposn,
        "_ZN17CVehicleModelInfo12GetWheelPosnEiR7CVectorb") {
    void* fn[2] = {nullptr, nullptr};
    wave132::Sides sides;
    if (!wave132::setup(c, sides, fn)) return;
    wave132::runGetWheelPosn(c, fn);
}
