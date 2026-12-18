// Differential A/B wave 138: dua kandidat yang
// disebut wave137 untuk dinilai ulang jujur, keduanya
// ternyata terjangkau pola GOT-recorder --
// RpClumpGtaCancelStream (TU ClumpLoadFree.cpp,
// pemetaan offset struct global selesai: gFrameList
// 0xD27E80 / gGeomList 0xD27E90, ptr+0x00 num+0x08
// pad+0x0C) + DestroyVehicleAndDriverAndPassengers
// (TU VehicleFree.cpp; delete+vtable ternyata hanya
// slot 22 FlagToDestroyWhenNextProcessed dan slot 1
// deleting-dtor di atas fabrikasi, bukan dtor
// sungguhan) = 2 simbol, 320 byte, 2 badan, 2 case.
// HEAD 65711b1 (wave137), verified 12.636/18.265
// (69,18%), cases 15.311.
//
// Audit (ledger + regex DT_TEST gen_includes.py,
// klaim qualified mangled@alamat per baris, +
// status-overrides.csv saat file ini ditulis): sisa
// belum-terklaim 1.353 baris / 1.329 nama unik /
// 892.648 byte, semuanya `reversed`; sesudah file
// ini 1.351 / 1.327 / 892.328, cases 15.311 ->
// 15.313. Rekonsiliasi: klaim DT_TEST menutup
// 16.912 baris (12.636 verified + 4.276 reversed
// menunggu lulus perangkat); sesudah file ini
// 16.914 (12.636 + 4.278). RenderWare 222 -> 221,
// Vehicle 31 -> 30. Kantong wave92-137 tuntas per
// simbol diambil; pemindaian ulang sisa 12-260 byte
// tidak menemukan kantong blanket-avoid/saudara TU
// terlewat lain di luar daftar hindari wave39-137
// (yang kecil semuanya D0 deleting-dtor, CCheat,
// Rs*/skeleton, e843419, jpeg/OpenAL/NVEvent/RQ/
// emu/CAEAudioHardware/CdStream dan keluarga hindari
// lain yang sudah dinilai berulang).
//
// Kenapa jujur, bukan gate/orkestrasi murni atau
// keluarga hindari: keduanya fungsi bebas yang
// dipanggil literal langsung dan seluruh badan
// teramati persis di sink perekam GOT kedua DSO +
// state fabrikasi/seed eksplisit. CancelStream bukan
// traversal callback Clump (loop geometri inline di
// badannya sendiri, sink destroy/free/deinit);
// DestroyVehicle bukan traversal Ped/Models (slot
// driver/passenger dibaca langsung dari fabrikasi
// kendaraan, vtable fabrikasi perekam).
// RpClumpGtaCancelStream: bila gGeomList.numGeoms
// != 0, geometri non-null [0..numGeoms) dihancurkan
// berurutan (numGeoms+geometries di-reload sesudah
// tiap destroy), lalu CMemoryMgr::Free(geometries)
// sekali -- termasuk numGeoms negatif (tanpa
// destroy); numGeoms=0 tanpa Free. Sesudah sink
// numGeoms=0 selalu (pointer array tertinggal
// menggantung, pad+0x0C tak disentuh), lalu
// _rwFrameListDeinitialize(&gFrameList) dan
// gFrameList.numFrames=0 sesudah sink (frames/pad
// tak ditimpa). Isi seberang sink (destroy/free/
// deinit sungguhan) tidak diklaim.
// DestroyVehicleAndDriverAndPassengers: driver
// non-null lalu passenger [0..m_nMaxPassengers)
// non-null masing-masing: bila !IsCoopGameGoingOn()
// (bit0 w0) RegisterKillByPlayer(ped, 55, false, 0),
// lalu vtable slot 22 (+0xB0) ped; slot ped di-reload
// sesudah tiap sink, m_nMaxPassengers di-reload hanya
// sesudah passenger non-null. Terakhir
// CWorld::Remove(vehicle) lalu tail deleting-dtor
// vtable slot 1 (+0x08) kendaraan (vtable dibaca
// sesudah Remove). Isi seberang sink/vtable
// (kill/flag/remove/dtor sungguhan) tidak diklaim.
//
// Bukti badan (TERAMATI disasm/dynsym/relokasi
// libGTASA.so ab39a4ce di samptest, alamat+ukuran
// sama ledger; hash terkunci 12527bfd BELUM
// TERBUKTI untuk rincian slot ini + kompilasi NDK
// clang -O2 -fPIC TU rev ClumpLoadFree.cpp cancel
// 144 byte dan VehicleFree.cpp destroy 200 byte,
// kedua badan setara modulo penjadwalan prolog):
// - cancel orig 0x6F4E38: x19=&gGeomList 0xD27E90,
//   ldr w9 numGeoms+0x8, cbz lewati semua; ldr x0
//   geometries, cmp w9,#1 b.lt langsung Free; loop
//   ldr x8 [x0,x20,lsl#3], cbz lewati, bl PLT
//   0x2191F0 RpGeometryDestroy (JUMP_SLOT 0x83D9A8),
//   reload w9 numGeoms + x0 geometries, cmp x20 vs
//   sxtw w9; bl PLT 0x223480 CMemoryMgr::Free
//   (JUMP_SLOT 0x842AF0); str wzr numGeoms; x19=
//   &gFrameList 0xD27E80, bl PLT 0x21C3B0
//   _rwFrameListDeinitialize (JUMP_SLOT 0x83F288);
//   str wzr numFrames+0x8. Rev: CALL26 sink sama,
//   reload sama, urutan sama; statik rev
//   _ZL10gFrameList/_ZL9gGeomList unik di source
//   (terglobalisasi build, pola wave125-137).
// - destroy orig 0x6A9220: ldr driver+0x5A0 cbz
//   lewati; bl PLT IsCoopGameGoingOn (JUMP_SLOT
//   0x842638), tbnz w0,#0 lewati kill; reload driver,
//   w1=0x37 w2=w3=0, bl PLT RegisterKillByPlayer
//   (JUMP_SLOT 0x840778); reload driver, ldr vtable,
//   ldr slot+0xB0, blr; ldrb m_nMaxPassengers+0x5EC
//   cbz lewati; loop passenger+0x5A8 stride 8 pola
//   sama, reload bound sesudah passenger non-null;
//   bl PLT CWorld::Remove (JUMP_SLOT 0x848400); ldr
//   vtable kendaraan, ldr slot+0x8, tail br. Rev
//   instruksi setara persis modulo prolog.
// State persisten cancel kedua sisi disimpan/
// dipulihkan utuh per case (orig base+0xD27E80/
// 0xD27E90 adrp langsung tanpa GOT di-seed in-place,
// rev revNamedFn rev__ZL10gFrameList /
// rev__ZL9gGeomList; setup gagal eksplisit bila
// hilang atau fn orig bukan base+alamat ledger
// persis). Asimetri dinyatakan: alamat &gFrameList
// yang diteruskan ke sink deinit berbeda antar sisi
// secara inheren, perekam menormalkannya ke label
// gFrameList dan membaca frames/numFrames/pad di
// alamat itu. Sink GOT lain diganti perekam kedua
// DSO (rev dicoba nama rev_ + nama polos, semua slot
// bernama itu dipatch dan dipulihkan sesudah case,
// kode lain pemakai slot tidak jalan selama case;
// setup gagal eksplisit bila slot hilang di salah
// satu sisi). Vtable fabrikasi: slot ped 22 dan
// slot kendaraan 1 perekam, slot lain perekam
// jebakan BADVT. Oracle log+state persis +
// model-check hadir/absen per skrip.
//
// Semantik perekam yang memutasi dinyatakan
// eksplisit (sekali per skrip): 11 destroy pertama
// numGeoms=1 (loop berhenti, Free tetap); 12
// destroy pertama numGeoms 2->4 (entri ekstra
// ter-seed ikut); 13 destroy pertama geometries=
// GEOMARR1 (indeks berikut + Free memakai array
// baru); 14 destroy pertama menolkan/mengganti
// entri berikut; 15 destroy pertama reentransi
// cancel (dalam menghancurkan semua termasuk
// geometri pertama lagi + Free, luar Free lagi +
// deinit lagi); 16 deinit frame numFrames=0x1234 +
// frames diganti (numFrames ditimpa 0 sesudah sink,
// frames bertahan); 17 deinit frame reentransi
// cancel; 18 Free numGeoms=7 + geometries=GEOMARR1
// (simpan 0 sesudah sink menimpa count, pointer
// bertahan); 19 destroy pertama memutasi state
// frame + byte data (sink deinit melihatnya); 21
// IsCoop pertama mengganti slot driver (kill+flag
// pada ped baru, reload terbukti); 22 RegisterKill
// pertama mengganti slot driver (flag pada ped
// baru); 23 flag driver m_nMaxPassengers=0
// (passenger dilewati); 24 flag passenger pertama
// bound menyusut 3->1 / tumbuh 1->3 (reload bound
// hanya sesudah passenger non-null); 25 flag
// passenger pertama menolkan passenger berikut +
// mengganti passenger sesudahnya; 26 CWorld::Remove
// mengganti vptr kendaraan (deleting-dtor alt);
// 27 IsCoop driver m_nMaxPassengers=1; 28 flag
// passenger mengganti slot driver (tak berpengaruh,
// driver sudah selesai) + byte data; 29 Remove
// menolkan driver/passenger (tak berpengaruh
// sesudahnya). Jadwal/reload lain tidak diskrip;
// preset sink hanya antrean nilai IsCoop (bit0 yang
// diuji kedua sisi) dan nilai kembali destroy yang
// diabaikan klaim.
//
// Yang ditolak gelombang ini: traversal carplate
// SetCustomCarPlateCB 56 /
// SetCustomCarPlateAfterUpgradeCB 52 (sudah ditolak
// wave136-137), RemoveRefsForAtomic 16 (traversal
// Clump callback literal), GetNearestDistanceOfPed
// SphereToCameraNearClip 204 (keluarga Camera),
// _CalcDistanceSqrToEntity 184 (PlantMgr),
// GetGTA3ImgSize 12 + CdStream* (CdStream sebagai
// klaim), CAEAudioHardware wrapper 20-32 (sebagai
// klaim), orkestrasi SetRenderPipelines 124 /
// SetAtomicRenderCallbacks 140 / SetCarCustomPlate
// 140, ReduceMaterialsInVehicle 344 /
// FindEditableMaterialList 344,
// SetVehicleComponentFlags 384,
// SetEditableMaterialsCB 752 (Models sisa 20 baris
// jangan paksa), HandleForceZOff 452 (keluarga
// RwRenderState), openglDefaultWorldSectorLightingCB
// 148 (pipeline/OpenGLLights), TheGame 48 /
// DoRWStuffEndOfFrame 72 / PluginAttach 184 (gate/
// orkestrasi Main), dan sisa daftar hindari
// wave39-137 utuh (CCheat, NVEvent/AppEventHandler/
// RsEventHandler, RwIm2D/CFont render-print, jpeg
// controller/wrapper, deflate/trees, png_image,
// mpg123, OpenAL/OAL, NvAPKInit/Size/Close, RQ
// draw/texture-target-shader/rqInit/SwapBuffers,
// CdStream/CStreaming sebagai klaim,
// EmuRenderTarget/barstate/ImplShader/EmuShader/
// ES2Shader, InteriorShop/BreakObject/clouds/
// fluff, Rs*/skeleton, baintogl/basprigl,
// RQES2Texture/Shader sebagai klaim, CGlass/
// C3dMarkers/CMirrors, im3dpipe sebagai klaim,
// callback traversal Clump/Ped/Models lain,
// CustomBuilding renderer gate, RwRenderState
// sebagai klaim, OpenGLLights, CShadowCamera
// D1/D2, TextureDatabaseRuntime/Entry, PlantMgr/
// PostEffects/WaterLevel, CFileLoader,
// CAEAudioHardware sebagai klaim, p2core, MP3Bank,
// AEStream, ColStore/IplStore, Shopping, D0
// deleting-dtor, CRope/CRopes, CCollision sisa,
// CAEPedSpeech, Interior_c/Group, CPlayerInfo,
// Fire/Projectile/Coronas/InteriorOffice, Main/
// Entity/Renderer/World, Roadsign/MobileMenu,
// nested Init/Fx Init, loader Init_overlay, sisa
// besar CObject/CCarCtrl/CCamera/CCam/
// CVehicleModelInfo/Models/Vehicle/Audio/Radio,
// LoadPathSplines, CWeapon/CShadows/CPhysical/
// CAEVehicleAudioEntity mahal, CopyObjectsCB,
// CMemoryMgr::InternalRealloc, CGridRef::Init,
// CPad::UpdatePads/Update, TexelToColor8888,
// SecuromStateDisplay, DoGameState,
// AND_SystemInitialize, CAEStreamingChannel,
// CAESoundManager::Service,
// nvGetSystemCapabilities, MenuScreen,
// CPlayerSkin, CAEStreamThread,
// TextureDatabaseEntry, CPlantColEntEntry,
// C3dMarker, DrawBorderAroundTexture/
// GetShadowRwTexture, StalacAlloc/textureCompare,
// CSpecialFX::Render/Render2DFXs, CCoronas
// reflections, CUserDisplay::Process,
// CTempColModels::Shutdown, HandleSwimWake,
// FlowScreen::OnBack, CFileMgr::CloseFile gate,
// CAEStaticChannel::SetAudioBuffer, IsOnScreen,
// CGrassRenderer::FlushTriPlantBuffer gate,
// DrawTriPlants sebagai klaim, ES2BindActive
// Textures, customCarPipelineSetupAtomicCB,
// IdleThread/Render_BeforeClouds, RxHeapGetGlobal
// Heap, RwRasterSetKeepCPU, ResetBlend/
// InvalidateRState, PerformanceWarning,
// Breakable*, HasLoadTask/AddLoaderTask,
// RenderStuffInBuffer/CPlaneTrails::Render,
// CSkidmarks::Shutdown, SurfaceInfos_c::Init,
// Fx_c::Init, GetModelFromName, CCollisionPlugin::
// SetModelInfo, CCustomBuildingRenderer gate,
// emu_Shutdown, RQ_CheckError/OS_DebugBreak,
// pluginSpecMatStreamReadCB, CreateCustomOpenGL
// ObjPipe, RemoveEscalatorsForEntity,
// _rwRenderPipelineOpen/Close, gate/skeleton/
// orkestrasi murni, dtor/ctor keluarga hindari,
// kantong wave92-137 tuntas per simbol diambil).
// Kandidat berikutnya: audit ulang sisa 1.351 ala
// wave92/111/114/117-138 (kedua kandidat bernama
// wave137 sudah diambil gelombang ini, tidak ada
// kandidat murah bernama tersisa dari pemindaian
// 12-260 byte); Models tersisa 20 baris orkestrasi/
// traversal/dtor/SetEditableMaterialsCB 752/
// SetVehicleComponentFlags 384, jangan paksa.
// Simbol besar berikut tetap keluarga hindari:
// CCamera::CamControl 13048, NVEventJNIInit 8912,
// CCarCtrl::GenerateOneRandomCar 7656,
// CPlayerInfo::Process 7420, CCam::
// Process_FollowPed_SA 7152, CEscalator::Update
// 1988.
//
// Unchecked: m_nMaxPassengers > 8 (membaca lewat
// pPassengers[8] yang tumpang tindih byte bound
// sendiri di +0x5EC; quirk asli, tak diskrip),
// numGeoms positif dengan geometries null (deref
// null asli), isi seberang sink/vtable tidak
// diklaim. Slot GOT di DSO terkunci 12527bfd belum
// teruji (setup gagal eksplisit bila hilang),
// dynamic-init libdtrev dineuter infra, fabrikasi
// di-seed per skrip jadi tidak bergantung padanya.
//
// Klaim file ini: 2 simbol, 2 case, `reversed`,
// dipanggil literal di body case-nya:
//   w138_rp_clump_gta_cancel_stream
//     _Z22RpClumpGtaCancelStreamv 0x6F4E38
//   w138_destroy_vehicle_and_driver_and_passengers
//     _Z36DestroyVehicleAndDriverAndPassengersP8CVehicle
//     0x6A9220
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
#include <string>
#include <sys/mman.h>
#include <unistd.h>
#include <utility>
#include <vector>

namespace wave138 {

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
    char buf[12];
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

struct Fixture {
    alignas(8) unsigned char data[2][64];
    alignas(8) void* geomArr[2][8];
    alignas(8) void* frameArr[8];
    alignas(8) unsigned char veh[0x620];
    alignas(8) unsigned char peds[10][0x40];
    alignas(8) void* pedVt[24];    // slot 22 = +0xB0
    alignas(8) void* pedVtAlt[24];
    alignas(8) void* vehVt[4];     // slot 1 = +0x08
    alignas(8) void* vehVtAlt[4];
};
alignas(8) static Fixture g_fix[2];
int g_side = 0;
int g_which = 0;
void* g_claimFn[2] = {nullptr, nullptr};
// State persisten CancelStream per sisi (bukan
// fabrikasi test): [0] asli base+vaddr, [1] rev
// revNamedFn. Struct 16 byte: ptr+0 num+8 pad+12.
unsigned char* g_frameList[2] = {nullptr, nullptr};
unsigned char* g_geomList[2] = {nullptr, nullptr};

std::string tagPtr(const void* p) {
    if (!p) return "null";
    uintptr_t v = reinterpret_cast<uintptr_t>(p);
    if (v < 0x1000) return "null+" + num((long long)v);
    if (v >= 0x1000 && v < 0x1100)
        return "SENTINEL+" + num((long long)(v - 0x1000));
    Fixture& F = g_fix[g_side];
    auto region = [&](const void* base, size_t n,
                      const char* name) -> std::string {
        uintptr_t b = reinterpret_cast<uintptr_t>(base);
        if (v >= b && v <= b + n)
            return std::string(name) + "+" +
                   num((long long)(v - b));
        return "";
    };
    std::string s;
    if (!(s = region(F.data[0], sizeof F.data[0], "DATA0")).empty())
        return s;
    if (!(s = region(F.data[1], sizeof F.data[1], "DATA1")).empty())
        return s;
    if (!(s = region(F.geomArr[0], sizeof F.geomArr[0],
                     "GEOMARR0"))
             .empty())
        return s;
    if (!(s = region(F.geomArr[1], sizeof F.geomArr[1],
                     "GEOMARR1"))
             .empty())
        return s;
    if (!(s = region(F.frameArr, sizeof F.frameArr, "FRAMEARR"))
             .empty())
        return s;
    for (int i = 0; i < 10; ++i) {
        std::string name = "PED" + num(i);
        if (!(s = region(F.peds[i], sizeof F.peds[i],
                         name.c_str()))
                 .empty())
            return s;
    }
    if (!(s = region(F.veh, sizeof F.veh, "VEH")).empty())
        return s;
    if (!(s = region(F.pedVt, sizeof F.pedVt, "PEDVT")).empty())
        return s;
    if (!(s = region(F.pedVtAlt, sizeof F.pedVtAlt, "PEDVTALT"))
             .empty())
        return s;
    if (!(s = region(F.vehVt, sizeof F.vehVt, "VEHVT")).empty())
        return s;
    if (!(s = region(F.vehVtAlt, sizeof F.vehVtAlt, "VEHVTALT"))
             .empty())
        return s;
    if (g_frameList[g_side] &&
        v == reinterpret_cast<uintptr_t>(g_frameList[g_side]))
        return "gFrameList";
    if (g_geomList[g_side] &&
        v == reinterpret_cast<uintptr_t>(g_geomList[g_side]))
        return "gGeomList";
    return "BADPTR";
}

struct Preset {
    int mutateMode = 0;
    bool mutated = false;
    int coopQueue[16] = {};
    int coopIdx = 0;
    int destroyRet = 1;
};
Preset g_pre;
int g_destroyCount = 0, g_freeCount = 0, g_deinitCount = 0;
int g_coopCount = 0, g_killCount = 0, g_flagCount = 0;
int g_removeCount = 0, g_deleteCount = 0;

void* pedPtr(int side, int i) {
    return i < 0 ? nullptr
                 : static_cast<void*>(g_fix[side].peds[i]);
}
void seedGeom(int side, void* ptr, int32_t numGeoms,
              uint32_t pad) {
    wr<void*>(g_geomList[side], 0, ptr);
    wr<int32_t>(g_geomList[side], 8, numGeoms);
    wr<uint32_t>(g_geomList[side], 12, pad);
}
void seedFrame(int side, void* ptr, int32_t numFrames,
               uint32_t pad) {
    wr<void*>(g_frameList[side], 0, ptr);
    wr<int32_t>(g_frameList[side], 8, numFrames);
    wr<uint32_t>(g_frameList[side], 12, pad);
}
void seedVeh(int side, int driver, const int* passengers,
             int nPass, unsigned char maxPass) {
    Fixture& F = g_fix[side];
    wr<void*>(F.veh, 0, F.vehVt);
    wr<void*>(F.veh, 0x5A0, pedPtr(side, driver));
    for (int i = 0; i < 8; ++i)
        wr<void*>(F.veh, 0x5A8 + 8 * i,
                  pedPtr(side, i < nPass ? passengers[i] : -1));
    F.veh[0x5EC] = maxPass;
}

// ---------------------------------------------------------- perekam
void rec_BadVt(void* self) {
    out("BADVT[sink](self=" + tagPtr(self) + ")");
}
void rec_Flag(void* self);
void rec_FlagAlt(void* self);
void rec_DeleteVeh(void* self);
void rec_DeleteVehAlt(void* self);

void seedBase(int side) {
    Fixture& F = g_fix[side];
    for (int i = 0; i < 2; ++i)
        for (size_t j = 0; j < sizeof F.data[i]; ++j)
            F.data[i][j] = (unsigned char)(0x10 * (i + 1) + j);
    for (int i = 0; i < 8; ++i) {
        F.geomArr[0][i] = F.data[i % 2] + 16 * (i / 2);
        F.geomArr[1][i] = F.data[1 - (i % 2)] + 8 + 16 * (i / 2);
        F.frameArr[i] = F.data[i % 2] + 4 * i;
    }
    std::memset(F.veh, 0x5A, sizeof F.veh);
    for (int i = 0; i < 10; ++i) {
        std::memset(F.peds[i], 0x40 + i, sizeof F.peds[i]);
        wr<void*>(F.peds[i], 0, F.pedVt);
        F.peds[i][8] = (unsigned char)i;
    }
    for (int i = 0; i < 24; ++i) {
        F.pedVt[i] = reinterpret_cast<void*>(&rec_BadVt);
        F.pedVtAlt[i] = reinterpret_cast<void*>(&rec_BadVt);
    }
    F.pedVt[22] = reinterpret_cast<void*>(&rec_Flag);
    F.pedVtAlt[22] = reinterpret_cast<void*>(&rec_FlagAlt);
    for (int i = 0; i < 4; ++i) {
        F.vehVt[i] = reinterpret_cast<void*>(&rec_BadVt);
        F.vehVtAlt[i] = reinterpret_cast<void*>(&rec_BadVt);
    }
    F.vehVt[1] = reinterpret_cast<void*>(&rec_DeleteVeh);
    F.vehVtAlt[1] = reinterpret_cast<void*>(&rec_DeleteVehAlt);
    wr<void*>(F.veh, 0, F.vehVt);
}
void dumpCancel() {
    Fixture& F = g_fix[g_side];
    std::string entries;
    for (int i = 0; i < 4; ++i)
        entries += (i ? "," : "") + tagPtr(F.geomArr[0][i]);
    out("state destroy=" + num(g_destroyCount) +
        " free=" + num(g_freeCount) +
        " deinit=" + num(g_deinitCount) + " geom=" +
        tagPtr(rd<void*>(g_geomList[g_side], 0)) + "/" +
        num(rd<int32_t>(g_geomList[g_side], 8)) + "/0x" +
        hex32(rd<uint32_t>(g_geomList[g_side], 12)) +
        " frame=" +
        tagPtr(rd<void*>(g_frameList[g_side], 0)) + "/" +
        num(rd<int32_t>(g_frameList[g_side], 8)) + "/0x" +
        hex32(rd<uint32_t>(g_frameList[g_side], 12)) +
        " entries=" + entries + " hash=" +
        hashBytes(F.data[0], sizeof F.data[0]) + "/" +
        hashBytes(F.data[1], sizeof F.data[1]));
}
void dumpVehicle() {
    Fixture& F = g_fix[g_side];
    std::string pass;
    for (int i = 0; i < 8; ++i)
        pass += (i ? "," : "") +
                tagPtr(rd<void*>(F.veh, 0x5A8 + 8 * i));
    out("state coop=" + num(g_coopCount) +
        " kill=" + num(g_killCount) +
        " flag=" + num(g_flagCount) +
        " remove=" + num(g_removeCount) +
        " delete=" + num(g_deleteCount) + " vptr=" +
        tagPtr(rd<void*>(F.veh, 0)) + " driver=" +
        tagPtr(rd<void*>(F.veh, 0x5A0)) + " pass=" + pass +
        " max=" + num(F.veh[0x5EC]) + " hash=" +
        hashBytes(F.data[0], sizeof F.data[0]) + "/" +
        hashBytes(F.data[1], sizeof F.data[1]));
}

// Mutasi perekam eksplisit per mode (sekali): lihat
// header 11-19 (cancel) dan 21-29 (vehicle).
void maybeMutate(int atMode) {
    if (g_pre.mutated || g_pre.mutateMode != atMode) return;
    g_pre.mutated = true;
    Fixture& F = g_fix[g_side];
    out("mutasi(mode=" + num(atMode) + ")");
    switch (atMode) {
    case 11:
        wr<int32_t>(g_geomList[g_side], 8, 1);
        break;
    case 12:
        wr<int32_t>(g_geomList[g_side], 8, 4);
        break;
    case 13:
        wr<void*>(g_geomList[g_side], 0, F.geomArr[1]);
        break;
    case 14:
        F.geomArr[0][1] = nullptr;
        F.geomArr[0][2] = F.data[1] + 48;
        break;
    case 15:
    case 17:
        reinterpret_cast<void (*)()>(g_claimFn[g_side])();
        out("reentransi-kembali");
        break;
    case 16:
        wr<int32_t>(g_frameList[g_side], 8, 0x1234);
        wr<void*>(g_frameList[g_side], 0, F.geomArr[1]);
        break;
    case 18:
        wr<int32_t>(g_geomList[g_side], 8, 7);
        wr<void*>(g_geomList[g_side], 0, F.geomArr[1]);
        break;
    case 19:
        wr<int32_t>(g_frameList[g_side], 8, 99);
        wr<void*>(g_frameList[g_side], 0, F.frameArr);
        F.data[0][0] = 0xEE;
        break;
    case 21:
    case 22:
        wr<void*>(F.veh, 0x5A0, pedPtr(g_side, 9));
        break;
    case 23:
        F.veh[0x5EC] = 0;
        break;
    case 24:
        F.veh[0x5EC] = F.veh[0x5EC] > 1 ? 1 : 3;
        break;
    case 25:
        wr<void*>(F.veh, 0x5A8 + 8, nullptr);
        wr<void*>(F.veh, 0x5A8 + 16, pedPtr(g_side, 9));
        break;
    case 26:
        wr<void*>(F.veh, 0, F.vehVtAlt);
        break;
    case 27:
        F.veh[0x5EC] = 1;
        break;
    case 28:
        wr<void*>(F.veh, 0x5A0, pedPtr(g_side, 9));
        F.data[1][0] = 0xEE;
        break;
    case 29:
        wr<void*>(F.veh, 0x5A0, nullptr);
        wr<void*>(F.veh, 0x5A8, nullptr);
        break;
    default:
        break;
    }
}
int rec_RpGeometryDestroy(void* geometry) {
    ++g_destroyCount;
    out("RpGeometryDestroy[sink](geometry=" +
        tagPtr(geometry) + ")->" + num(g_pre.destroyRet));
    maybeMutate(11);
    maybeMutate(12);
    maybeMutate(13);
    maybeMutate(14);
    maybeMutate(15);
    maybeMutate(19);
    return g_pre.destroyRet;
}
void rec_CMemoryMgrFree(void* ptr) {
    ++g_freeCount;
    out("CMemoryMgr::Free[sink](ptr=" + tagPtr(ptr) + ")");
    maybeMutate(18);
}
void* rec_RwFrameListDeinitialize(void* frameList) {
    ++g_deinitCount;
    out("_rwFrameListDeinitialize[sink](list=" +
        tagPtr(frameList) + ",frames=" +
        tagPtr(rd<void*>(frameList, 0)) + ",numFrames=" +
        num(rd<int32_t>(frameList, 8)) + ",pad=0x" +
        hex32(rd<uint32_t>(frameList, 12)) + ")");
    maybeMutate(16);
    maybeMutate(17);
    return frameList;
}
int rec_IsCoopGameGoingOn() {
    ++g_coopCount;
    int v = g_pre.coopIdx < 16
                ? g_pre.coopQueue[g_pre.coopIdx++]
                : 0;
    out("CGameLogic::IsCoopGameGoingOn[sink]()->" + num(v));
    maybeMutate(21);
    maybeMutate(27);
    return v;
}
void rec_RegisterKillByPlayer(const void* ped, int weapon,
                              unsigned char headShot,
                              int player) {
    ++g_killCount;
    out("CDarkel::RegisterKillByPlayer[sink](ped=" +
        tagPtr(ped) + ",weapon=" + num(weapon) +
        ",headShot=" + num(headShot) +
        ",player=" + num(player) + ")");
    maybeMutate(22);
}
void rec_CWorldRemove(void* entity) {
    ++g_removeCount;
    out("CWorld::Remove[sink](entity=" + tagPtr(entity) + ")");
    maybeMutate(26);
    maybeMutate(29);
}
void rec_Flag(void* self) {
    ++g_flagCount;
    out("FlagToDestroyWhenNextProcessed[vt22](self=" +
        tagPtr(self) + ",marker=" +
        num(static_cast<unsigned char*>(self)[8]) + ")");
    maybeMutate(23);
    maybeMutate(24);
    maybeMutate(25);
    maybeMutate(28);
}
void rec_FlagAlt(void* self) {
    ++g_flagCount;
    out("FlagToDestroyWhenNextProcessedAlt[vt22](self=" +
        tagPtr(self) + ")");
}
void rec_DeleteVeh(void* self) {
    ++g_deleteCount;
    out("deleting-dtor[vt1](self=" + tagPtr(self) + ")");
}
void rec_DeleteVehAlt(void* self) {
    ++g_deleteCount;
    out("deleting-dtor-alt[vt1](self=" + tagPtr(self) + ")");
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
    // State persisten CancelStream disimpan/dipulihkan.
    unsigned char savedFrame[2][16];
    unsigned char savedGeom[2][16];
    bool saved = false;
    ~Sides() {
        for (auto& p : patches) p.restore();
        if (saved) {
            for (int i = 0; i < 2; ++i) {
                std::memcpy(g_frameList[i], savedFrame[i], 16);
                std::memcpy(g_geomList[i], savedGeom[i], 16);
            }
        }
    }
};

bool setup(dt::Ctx& c, Sides& s, void* fn[2], int which) {
    g_which = which;
    const char* mangled =
        which == 0
            ? "_Z22RpClumpGtaCancelStreamv"
            : "_Z36DestroyVehicleAndDriverAndPassengersP8CVehicle";
    const uintptr_t ledgerAddr =
        which == 0 ? 0x6F4E38u : 0x6A9220u;
    fn[0] = c.origFn(mangled);
    fn[1] = c.revFn(mangled);
    if (!fn[0] || !fn[1]) {
        c.check(false, mangled);
        return false;
    }
    g_claimFn[0] = fn[0];
    g_claimFn[1] = fn[1];
    uintptr_t base = dsoBase(fn[0]);
    bool ok = base != 0 &&
              reinterpret_cast<uintptr_t>(fn[0]) == base + ledgerAddr;
    c.check(ok, which == 0
                    ? "w138 orig RpClumpGtaCancelStream alamat "
                      "ledger"
                    : "w138 orig DestroyVehicleAndDriverAnd"
                      "Passengers alamat ledger");
    if (!ok) return false;
    if (which == 0) {
        g_frameList[0] =
            reinterpret_cast<unsigned char*>(base + 0xD27E80);
        g_geomList[0] =
            reinterpret_cast<unsigned char*>(base + 0xD27E90);
        g_frameList[1] = static_cast<unsigned char*>(
            c.revNamedFn("rev__ZL10gFrameList"));
        g_geomList[1] = static_cast<unsigned char*>(
            c.revNamedFn("rev__ZL9gGeomList"));
        ok = g_frameList[1] && g_geomList[1];
        c.check(ok, "w138 state rev gFrameList/gGeomList");
        if (!ok) return false;
        for (int i = 0; i < 2; ++i) {
            std::memcpy(s.savedFrame[i], g_frameList[i], 16);
            std::memcpy(s.savedGeom[i], g_geomList[i], 16);
        }
        s.saved = true;
    }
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
    if (which == 0) {
        patchBoth("_Z17RpGeometryDestroyP10RpGeometry",
                  reinterpret_cast<void*>(&rec_RpGeometryDestroy),
                  "w138 slot GOT RpGeometryDestroy");
        patchBoth("_ZN10CMemoryMgr4FreeEPv",
                  reinterpret_cast<void*>(&rec_CMemoryMgrFree),
                  "w138 slot GOT CMemoryMgr::Free");
        patchBoth("_Z24_rwFrameListDeinitializeP11rwFrameList",
                  reinterpret_cast<void*>(
                      &rec_RwFrameListDeinitialize),
                  "w138 slot GOT _rwFrameListDeinitialize");
    } else {
        patchBoth("_ZN10CGameLogic17IsCoopGameGoingOnEv",
                  reinterpret_cast<void*>(&rec_IsCoopGameGoingOn),
                  "w138 slot GOT IsCoopGameGoingOn");
        patchBoth("_ZN7CDarkel20RegisterKillByPlayerEPK4CPed"
                  "11eWeaponTypebi",
                  reinterpret_cast<void*>(
                      &rec_RegisterKillByPlayer),
                  "w138 slot GOT RegisterKillByPlayer");
        patchBoth("_ZN6CWorld6RemoveEP7CEntity",
                  reinterpret_cast<void*>(&rec_CWorldRemove),
                  "w138 slot GOT CWorld::Remove");
    }
    c.check(ok, which == 0 ? "w138 GOT patch cancel"
                           : "w138 GOT patch destroy-vehicle");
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
        g_destroyCount = g_freeCount = g_deinitCount = 0;
        g_coopCount = g_killCount = g_flagCount = 0;
        g_removeCount = g_deleteCount = 0;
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

void runCancel(dt::Ctx& c, void* fn[2]) {
    auto call = [&](int side) {
        reinterpret_cast<void (*)()>(fn[side])();
        out("kembali");
        dumpCancel();
    };
    // Dasar: 3 geometri, tengah null dilewati.
    script(c,
           {"RpGeometryDestroy[sink](geometry=DATA0+0)->1",
            "RpGeometryDestroy[sink](geometry=DATA1+0)->1",
            "CMemoryMgr::Free[sink](ptr=GEOMARR0+0)",
            "_rwFrameListDeinitialize[sink](list=gFrameList,"
            "frames=FRAMEARR+0,numFrames=5,pad=0xa5a50001)",
            "state destroy=2 free=1 deinit=1 "
            "geom=GEOMARR0+0/0/0xa5a50002 "
            "frame=FRAMEARR+0/0/0xa5a50001"},
           {"BADPTR", "BADVT"}, "w138 cancel dasar",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.geomArr[0][1] = nullptr;
               seedGeom(side, F.geomArr[0], 3, 0xA5A50002);
               seedFrame(side, F.frameArr, 5, 0xA5A50001);
               call(side);
           });
    // Kosong: numGeoms=0 tanpa Free, pointer
    // tertinggal; numFrames tetap dinolkan.
    script(c,
           {"state destroy=0 free=0 deinit=1 "
            "geom=GEOMARR0+0/0/0xa5a50002 "
            "frame=null/0/0xa5a50001"},
           {"BADPTR", "RpGeometryDestroy[sink]",
            "CMemoryMgr::Free[sink]"},
           "w138 cancel kosong", [&](int side) {
               Fixture& F = g_fix[side];
               seedGeom(side, F.geomArr[0], 0, 0xA5A50002);
               seedFrame(side, nullptr, 7, 0xA5A50001);
               call(side);
           });
    // Negatif: tanpa destroy, Free sekali; null
    // array negatif Free(null).
    script(c,
           {"CMemoryMgr::Free[sink](ptr=GEOMARR0+0)",
            "CMemoryMgr::Free[sink](ptr=null)",
            "state destroy=0 free=2 deinit=2 "
            "geom=null/0/0xa5a50002"},
           {"BADPTR", "RpGeometryDestroy[sink]"},
           "w138 cancel negatif", [&](int side) {
               Fixture& F = g_fix[side];
               seedGeom(side, F.geomArr[0], -3, 0xA5A50002);
               seedFrame(side, F.frameArr, -1, 0xA5A50001);
               call(side);
               seedGeom(side, nullptr, INT32_MIN, 0xA5A50002);
               call(side);
           });
    // Sentinel geometri + nilai kembali destroy 0
    // diabaikan; cancel ganda kedua tanpa Free.
    script(c,
           {"RpGeometryDestroy[sink](geometry=SENTINEL+0)->0",
            "state destroy=1 free=1 deinit=1",
            "state destroy=1 free=1 deinit=2"},
           {"BADPTR"}, "w138 cancel sentinel ganda",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.geomArr[0][0] =
                   reinterpret_cast<void*>(uintptr_t(0x1000));
               g_pre.destroyRet = 0;
               seedGeom(side, F.geomArr[0], 1, 0xA5A50002);
               seedFrame(side, F.frameArr, 2, 0xA5A50001);
               call(side);
               call(side);
           });
    // Mutasi 11: numGeoms menyusut di destroy.
    script(c,
           {"mutasi(mode=11)",
            "state destroy=1 free=1 deinit=1"},
           {"BADPTR", "geometry=DATA1+0"},
           "w138 cancel mutasi menyusut", [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.mutateMode = 11;
               seedGeom(side, F.geomArr[0], 3, 0xA5A50002);
               seedFrame(side, F.frameArr, 5, 0xA5A50001);
               call(side);
           });
    // Mutasi 12: numGeoms tumbuh di destroy.
    script(c,
           {"mutasi(mode=12)",
            "state destroy=4 free=1 deinit=1"},
           {"BADPTR"}, "w138 cancel mutasi tumbuh",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.mutateMode = 12;
               seedGeom(side, F.geomArr[0], 2, 0xA5A50002);
               seedFrame(side, F.frameArr, 5, 0xA5A50001);
               call(side);
           });
    // Mutasi 13: array diganti di destroy, indeks
    // berikut + Free memakai array baru.
    script(c,
           {"mutasi(mode=13)",
            "CMemoryMgr::Free[sink](ptr=GEOMARR1+0)",
            "geom=GEOMARR1+0/0/0xa5a50002"},
           {"BADPTR", "CMemoryMgr::Free[sink](ptr=GEOMARR0"},
           "w138 cancel mutasi array", [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.mutateMode = 13;
               seedGeom(side, F.geomArr[0], 3, 0xA5A50002);
               seedFrame(side, F.frameArr, 5, 0xA5A50001);
               call(side);
           });
    // Mutasi 14: entri berikut dinolkan/diganti.
    script(c,
           {"mutasi(mode=14)",
            "RpGeometryDestroy[sink](geometry=DATA1+48)->1",
            "state destroy=2 free=1 deinit=1"},
           {"BADPTR"}, "w138 cancel mutasi entri",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.mutateMode = 14;
               seedGeom(side, F.geomArr[0], 3, 0xA5A50002);
               seedFrame(side, F.frameArr, 5, 0xA5A50001);
               call(side);
           });
    // Mutasi 15: reentransi cancel di destroy.
    script(c,
           {"mutasi(mode=15)", "reentransi-kembali",
            "state destroy=3 free=2 deinit=2"},
           {"BADPTR"}, "w138 cancel reentransi destroy",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.mutateMode = 15;
               seedGeom(side, F.geomArr[0], 2, 0xA5A50002);
               seedFrame(side, F.frameArr, 5, 0xA5A50001);
               call(side);
           });
    // Mutasi 16: state frame dimutasi di deinit,
    // numFrames ditimpa 0, frames bertahan.
    script(c,
           {"mutasi(mode=16)",
            "frame=GEOMARR1+0/0/0xa5a50001"},
           {"BADPTR", "frame=GEOMARR1+0/4660"},
           "w138 cancel mutasi deinit", [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.mutateMode = 16;
               seedGeom(side, F.geomArr[0], 0, 0xA5A50002);
               seedFrame(side, F.frameArr, 5, 0xA5A50001);
               call(side);
           });
    // Mutasi 17: reentransi cancel di deinit.
    script(c,
           {"mutasi(mode=17)", "reentransi-kembali",
            "state destroy=0 free=0 deinit=2"},
           {"BADPTR"}, "w138 cancel reentransi deinit",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.mutateMode = 17;
               seedGeom(side, F.geomArr[0], 0, 0xA5A50002);
               seedFrame(side, F.frameArr, 5, 0xA5A50001);
               call(side);
           });
    // Mutasi 18: state geom dimutasi di Free,
    // simpan 0 sesudah sink menimpa count.
    script(c,
           {"mutasi(mode=18)",
            "geom=GEOMARR1+0/0/0xa5a50002"},
           {"BADPTR", "geom=GEOMARR1+0/7"},
           "w138 cancel mutasi free", [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.mutateMode = 18;
               seedGeom(side, F.geomArr[0], 1, 0xA5A50002);
               seedFrame(side, F.frameArr, 5, 0xA5A50001);
               call(side);
           });
    // Mutasi 19: state frame dimutasi di destroy,
    // sink deinit melihat nilai baru.
    script(c,
           {"mutasi(mode=19)", "numFrames=99",
            "frame=FRAMEARR+0/0/0xa5a50001"},
           {"BADPTR"}, "w138 cancel mutasi frame di destroy",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.mutateMode = 19;
               seedGeom(side, F.geomArr[0], 1, 0xA5A50002);
               seedFrame(side, nullptr, 5, 0xA5A50001);
               call(side);
           });
}

void runVehicle(dt::Ctx& c, void* fn[2]) {
    auto call = [&](int side) {
        Fixture& F = g_fix[side];
        reinterpret_cast<void (*)(void*)>(fn[side])(F.veh);
        out("kembali");
        dumpVehicle();
    };
    // Dasar: driver + 2 passenger, bukan coop.
    script(c,
           {"CDarkel::RegisterKillByPlayer[sink](ped=PED0+0,"
            "weapon=55,headShot=0,player=0)",
            "FlagToDestroyWhenNextProcessed[vt22](self=PED0+0,"
            "marker=0)",
            "FlagToDestroyWhenNextProcessed[vt22](self=PED2+0,"
            "marker=2)",
            "CWorld::Remove[sink](entity=VEH+0)",
            "deleting-dtor[vt1](self=VEH+0)",
            "state coop=3 kill=3 flag=3 remove=1 delete=1"},
           {"BADPTR", "BADVT"}, "w138 vehicle dasar",
           [&](int side) {
               const int pass[3] = {1, 2, -1};
               seedVeh(side, 0, pass, 3, 3);
               call(side);
           });
    // Kosong: tanpa driver, bound 0.
    script(c,
           {"state coop=0 kill=0 flag=0 remove=1 delete=1"},
           {"BADPTR", "BADVT", "RegisterKillByPlayer[sink]",
            "FlagToDestroyWhenNextProcessed[vt22]"},
           "w138 vehicle kosong", [&](int side) {
               seedVeh(side, -1, nullptr, 0, 0);
               call(side);
           });
    // Coop: kill dilewati, flag tetap.
    script(c,
           {"state coop=3 kill=0 flag=3 remove=1 delete=1"},
           {"BADPTR", "BADVT", "RegisterKillByPlayer[sink]"},
           "w138 vehicle coop", [&](int side) {
               const int pass[2] = {1, 2};
               g_pre.coopQueue[0] = 1;
               g_pre.coopQueue[1] = 1;
               g_pre.coopQueue[2] = 1;
               seedVeh(side, 0, pass, 2, 2);
               call(side);
           });
    // Pola bit0 IsCoop: 2 kill, 3 lewati, -1 lewati,
    // 0 kill.
    script(c,
           {"CGameLogic::IsCoopGameGoingOn[sink]()->2",
            "CGameLogic::IsCoopGameGoingOn[sink]()->3",
            "CGameLogic::IsCoopGameGoingOn[sink]()->-1",
            "state coop=4 kill=2 flag=4 remove=1 delete=1"},
           {"BADPTR", "BADVT"}, "w138 vehicle pola bit coop",
           [&](int side) {
               const int pass[3] = {1, 2, 3};
               g_pre.coopQueue[0] = 2;
               g_pre.coopQueue[1] = 3;
               g_pre.coopQueue[2] = -1;
               g_pre.coopQueue[3] = 0;
               seedVeh(side, 0, pass, 3, 3);
               call(side);
           });
    // Bound 1: passenger lain ter-seed diabaikan;
    // lubang null di dalam bound dilewati.
    script(c,
           {"state coop=4 kill=4 flag=4 remove=2 delete=2 "
            "vptr=VEHVT+0 driver=null"},
           {"BADPTR", "BADVT", "self=PED3+0"},
           "w138 vehicle bound dan lubang", [&](int side) {
               const int pass[4] = {-1, 1, -1, 2};
               seedVeh(side, 0, pass, 4, 4);
               call(side);
               const int pass2[3] = {1, 2, 3};
               seedVeh(side, -1, pass2, 3, 1);
               call(side);
           });
    // Bound penuh 8 passenger + driver.
    script(c,
           {"state coop=9 kill=9 flag=9 remove=1 delete=1"},
           {"BADPTR", "BADVT"}, "w138 vehicle bound penuh",
           [&](int side) {
               const int pass[8] = {1, 2, 3, 4, 5, 6, 7, 8};
               seedVeh(side, 0, pass, 8, 8);
               call(side);
           });
    // Mutasi 21: slot driver diganti di IsCoop.
    script(c,
           {"mutasi(mode=21)",
            "RegisterKillByPlayer[sink](ped=PED9+0",
            "FlagToDestroyWhenNextProcessed[vt22](self=PED9+0,"
            "marker=9)"},
           {"BADPTR", "BADVT", "ped=PED0+0", "self=PED0+0"},
           "w138 vehicle mutasi coop slot", [&](int side) {
               g_pre.mutateMode = 21;
               seedVeh(side, 0, nullptr, 0, 0);
               call(side);
           });
    // Mutasi 22: slot driver diganti di RegisterKill.
    script(c,
           {"mutasi(mode=22)",
            "RegisterKillByPlayer[sink](ped=PED0+0",
            "FlagToDestroyWhenNextProcessed[vt22](self=PED9+0,"
            "marker=9)"},
           {"BADPTR", "BADVT", "self=PED0+0"},
           "w138 vehicle mutasi kill slot", [&](int side) {
               g_pre.mutateMode = 22;
               seedVeh(side, 0, nullptr, 0, 0);
               call(side);
           });
    // Mutasi 23: bound dinolkan di flag driver.
    script(c,
           {"mutasi(mode=23)",
            "state coop=1 kill=1 flag=1 remove=1 delete=1"},
           {"BADPTR", "BADVT", "self=PED1+0"},
           "w138 vehicle mutasi bound nol", [&](int side) {
               const int pass[2] = {1, 2};
               g_pre.mutateMode = 23;
               seedVeh(side, 0, pass, 2, 2);
               call(side);
           });
    // Mutasi 24 menyusut: bound 3->1 di flag
    // passenger pertama (tanpa driver).
    script(c,
           {"mutasi(mode=24)",
            "state coop=1 kill=1 flag=1 remove=1 delete=1"},
           {"BADPTR", "BADVT", "self=PED2+0"},
           "w138 vehicle mutasi bound menyusut",
           [&](int side) {
               const int pass[3] = {1, 2, 3};
               g_pre.mutateMode = 24;
               seedVeh(side, -1, pass, 3, 3);
               call(side);
           });
    // Mutasi 24 tumbuh: bound 1->3 di flag
    // passenger pertama.
    script(c,
           {"mutasi(mode=24)",
            "state coop=3 kill=3 flag=3 remove=1 delete=1"},
           {"BADPTR", "BADVT"},
           "w138 vehicle mutasi bound tumbuh", [&](int side) {
               const int pass[3] = {1, 2, 3};
               g_pre.mutateMode = 24;
               seedVeh(side, -1, pass, 3, 1);
               call(side);
           });
    // Mutasi 25: passenger berikut dinolkan/diganti.
    script(c,
           {"mutasi(mode=25)",
            "FlagToDestroyWhenNextProcessed[vt22](self=PED9+0,"
            "marker=9)",
            "state coop=2 kill=2 flag=2 remove=1 delete=1"},
           {"BADPTR", "BADVT", "self=PED2+0", "self=PED3+0"},
           "w138 vehicle mutasi passenger", [&](int side) {
               const int pass[3] = {1, 2, 3};
               g_pre.mutateMode = 25;
               seedVeh(side, -1, pass, 3, 3);
               call(side);
           });
    // Mutasi 26: vptr diganti di Remove, dtor alt.
    script(c,
           {"mutasi(mode=26)",
            "deleting-dtor-alt[vt1](self=VEH+0)",
            "vptr=VEHVTALT+0"},
           {"BADPTR", "BADVT", "deleting-dtor[vt1]"},
           "w138 vehicle mutasi vptr", [&](int side) {
               g_pre.mutateMode = 26;
               seedVeh(side, -1, nullptr, 0, 0);
               call(side);
           });
    // Mutasi 27: bound dipersempit di IsCoop driver.
    script(c,
           {"mutasi(mode=27)",
            "state coop=2 kill=2 flag=2 remove=1 delete=1"},
           {"BADPTR", "BADVT", "self=PED2+0"},
           "w138 vehicle mutasi coop bound", [&](int side) {
               const int pass[2] = {1, 2};
               g_pre.mutateMode = 27;
               seedVeh(side, 0, pass, 2, 2);
               call(side);
           });
    // Mutasi 28: slot driver diganti di flag
    // passenger (tak berpengaruh) + byte data.
    script(c,
           {"mutasi(mode=28)", "driver=PED9+0",
            "state coop=1 kill=1 flag=1 remove=1 delete=1"},
           {"BADPTR", "BADVT", "self=PED9+0"},
           "w138 vehicle mutasi flag driver", [&](int side) {
               const int pass[1] = {1};
               g_pre.mutateMode = 28;
               seedVeh(side, -1, pass, 1, 1);
               call(side);
           });
    // Mutasi 29: slot dinolkan di Remove.
    script(c,
           {"mutasi(mode=29)", "driver=null",
            "state coop=2 kill=2 flag=2 remove=1 delete=1"},
           {"BADPTR", "BADVT"},
           "w138 vehicle mutasi remove slot", [&](int side) {
               const int pass[1] = {1};
               g_pre.mutateMode = 29;
               seedVeh(side, 0, pass, 1, 1);
               call(side);
           });
}

} // namespace wave138

// ------------------------------------------------------------- case
DT_TEST(wave138, w138_rp_clump_gta_cancel_stream,
        "_Z22RpClumpGtaCancelStreamv") {
    using namespace wave138;
    Sides sides;
    void* fn[2];
    if (!setup(c, sides, fn, 0)) return;
    runCancel(c, fn);
}
DT_TEST(wave138,
        w138_destroy_vehicle_and_driver_and_passengers,
        "_Z36DestroyVehicleAndDriverAndPassengersP8CVehicle") {
    using namespace wave138;
    Sides sides;
    void* fn[2];
    if (!setup(c, sides, fn, 1)) return;
    runVehicle(c, fn);
}
