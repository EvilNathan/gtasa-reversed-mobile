// Differential A/B wave 139: audit ulang lebih dalam
// sisa sesudah wave138 (rentang ukuran lebih besar,
// saudara TU, fungsi bebas label blanket, dtor/ctor
// non-gate, callback literal langsung) menemukan
// kantong blanket-label yang terjangkau jujur --
// jpeg_quality_scaling (fungsi murni label jpeg,
// TU L08Jpeg.cpp) + ClumpAtomicCloneAndAttach
// (callback literal langsung, saudara TU
// FileLoaderFree.cpp 11/12 terklaim, sisa satu-satunya)
// + RenderQueue::Flush/Finish (saudara TU
// RenderQueue.cpp; ctor/dtor/Process/ProcessCommand/
// Reset terklaim wave18, Flush cabang single-thread
// badannya sama dengan Reset terklaim) = 4 simbol,
// 368 byte, 4 badan, 4 case. HEAD 0aa56d6 (wave138),
// verified 12.636/18.265 (69,18%), cases 15.313.
//
// Audit (ledger + regex DT_TEST gen_includes.py,
// klaim qualified mangled@alamat per baris, +
// status-overrides.csv saat file ini ditulis): sisa
// belum-terklaim 1.351 baris / 1.327 nama unik /
// 892.328 byte, semuanya `reversed`; sesudah file
// ini 1.347 / 1.323 / 891.960, cases 15.313 ->
// 15.317. Rekonsiliasi: klaim DT_TEST menutup
// 16.914 baris (12.636 verified + 4.278 reversed
// menunggu lulus perangkat); sesudah file ini
// 16.918 (12.636 + 4.282). Library/CRT 196 -> 195,
// Core/Math 242 -> 241, RenderWare 221 -> 219.
// Catatan audit: case lama jpeg_huffman_dct_helpers
// di test_lib_compress.cpp TIDAK terlihat regex
// gen_includes (string mangled panjang ditulis
// concatenation tanpa koma), jadi case itu tidak ada
// di cases.inc dan jpeg_quality_scaling/
// jpeg_fdct_float/jpeg_make_c_derived_tbl secara
// regex belum terklaim; gelombang ini mengklaim
// quality_scaling dengan adapter sendiri -- bila
// integrator memperbaiki DT_TEST lama itu, klaim
// gandanya harus dilepas dari sana.
//
// Kenapa jujur, bukan gate/orkestrasi murni atau
// keluarga hindari: keempatnya dipanggil literal
// langsung dan seluruh badan teramati persis --
// fungsi murni (quality), sink perekam GOT kedua
// DSO + fabrikasi (clone/flush/finish), global
// semaphore di-seed in-place per sisi.
// jpeg_quality_scaling bukan jpeg controller/
// wrapper: tanpa state/sink, clamp quality ke
// [1,100] lalu quality<50 ? 5000/quality :
// 200-2*quality (pembagian unsigned sesudah clamp,
// q<=0 dan q>100 teramati). ClumpAtomicCloneAndAttach
// bukan traversal Clump: callback-nya sendiri yang
// dipanggil literal (bukan RpClumpForAllAtomics),
// badannya tepat clone -> baca atomic->frame+0x08
// -> frame->child+0xC0 (sesudah sink clone) ->
// SetFrame(clone, child) -> AddAtomic(data, clone)
// -> return atomic asli (juga clone null/sentinel,
// data null diteruskan apa adanya). Isi seberang
// sink tidak diklaim. RenderQueue Flush/Finish
// bukan RQ_Command_*/rqInit/SwapBuffers: Flush
// multiThread!=0 menyimpan flushQueue=1 lalu tail
// OS_SemaphoreWait(GraphicsFlushSemaphore);
// multiThread=0 rewind atomik main/mainWork/render
// (urutan itu, delta snapshot pointer-queueStart
// di-fetch_sub dari nilai terkini) di bawah mutex
// opsional (useMutex dibaca ulang untuk release,
// commandMutex di-reload). Finish multiThread!=0
// finishQueue=1 lalu tail wait semaphore finish;
// multiThread=0 no-op utuh (byte finish tak
// disentuh). Isi seberang sink (semaphore/mutex
// sungguhan, thread grafis) tidak diklaim.
//
// Bukti badan (TERAMATI disasm/dynsym/relokasi
// libGTASA.so ab39a4ce di samptest, alamat+ukuran
// sama ledger; hash terkunci 12527bfd BELUM
// TERBUKTI untuk rincian slot ini + kompilasi NDK
// clang -O2 -fPIC TU rev L08Jpeg.cpp quality 56
// byte, FileLoaderFree.cpp clone 76 byte,
// RenderQueue.cpp flush 168 / finish 40 byte,
// badan setara modulo penjadwalan prolog):
// - quality orig 0x569540: cmp w0,#1 csinc (clamp
//   bawah 1), cmp #0x64 csel (clamp atas 100),
//   cmp #0x31 b.gt jalur 200-2q, selain itu
//   udiv 5000/q. Rev instruksi sama modulo urutan
//   mov/and 0xffff (tak teramati sesudah clamp).
// - clone orig 0x4D06D0 (LOCAL _ZL, origFn jatuh
//   ke base+alamat ledger nama unik): bl PLT
//   RpAtomicClone (JUMP_SLOT 0x844A80), ldr frame
//   [atomic,#8], ldr child [frame,#0xC0], bl PLT
//   RpAtomicSetFrame (0x842C58), bl PLT
//   RpClumpAddAtomic (0x83E7C0), return atomic.
//   Rev CALL26 sink+offset identik persis.
// - flush orig 0x267878: ldrb multiThread+0x3E8
//   cbz rewind; strb flushQueue+0x410=1, GOT
//   GraphicsFlushSemaphore (GLOB_DAT 0x84E608 ->
//   storage 0x89A220), tail b PLT OS_SemaphoreWait
//   (JUMP_SLOT 0x843B80). Rewind: ldrb useMutex
//   +0x3E9, bl PLT OS_MutexObtain (0x83FBF8)
//   commandMutex+0x3F0 bila nonzero; tiga
//   ldaxr/stlxr fetch_sub delta main+0x418,
//   mainWork+0x420, render+0x408 terhadap
//   queueStart+0x3F8 (queueStart di-reload tiap
//   pointer); useMutex di-reload, tail b PLT
//   OS_MutexRelease (0x83F238) bila nonzero.
//   Rev: sink/offset/urutan sama, atomik lewat
//   helper __aarch64_ldadd8_acq_rel (outline
//   atomics, jalan asli tidak diklaim, hasil state
//   sama), dan nilai semaphore di-load SEBELUM
//   strb flushQueue (reorder compiler; teramati
//   hanya bila storage semaphore alias byte queue
//   -- tidak diskrip, lihat Unchecked).
// - finish orig 0x267944: ldrb multiThread cbz
//   ret; strb finishQueue+0x411=1, GOT
//   GraphicsFinishSemaphore (GLOB_DAT 0x8502C0 ->
//   0x89A228), tail OS_SemaphoreWait. Rev sama
//   modulo reorder load semaphore sebelum strb.
// State persisten semaphore kedua sisi disimpan/
// dipulihkan utuh per case (orig base+0x89A220/
// 0x89A228 di-seed in-place, rev revNamedFn
// rev_GraphicsFlushSemaphore /
// rev_GraphicsFinishSemaphore; setup gagal eksplisit
// bila hilang atau fn orig bukan base+alamat ledger
// persis). Asimetri dinyatakan: alamat storage
// semaphore berbeda antar sisi secara inheren,
// perekam menormalkan nilai yang diteruskan ke
// label fabrikasi. Sink GOT lain diganti perekam
// kedua DSO (rev dicoba nama rev_ + nama polos,
// semua slot bernama itu dipatch dan dipulihkan
// sesudah case, kode lain pemakai slot tidak jalan
// selama case; setup gagal eksplisit bila slot
// hilang di salah satu sisi). Oracle log+state
// persis + model-check hadir/absen per skrip.
//
// Semantik perekam yang memutasi dinyatakan
// eksplisit (sekali per skrip): 11 clone pertama
// mengganti atomic->frame (child frameAlt yang
// dipakai, reload sesudah sink terbukti); 12 clone
// pertama mengganti frame->child; 13 SetFrame
// mengganti atomic->frame + byte data (Add/return
// tak terpengaruh); 14 clone reentransi klaim
// (clone bersarang DATA0+16, SetFrame/Add bersarang
// lalu luar); 15 AddAtomic menimpa byte clone +
// data; 21 wait flush menimpa flushQueue=0xA5 +
// global semaphore (simpan sebelum sink terlihat
// perekam, nilai mutasi bertahan, tanpa reload);
// 22 wait flush reentransi Flush; 23 obtain
// mengganti queueStart+ketiga pointer (rewind
// memakai nilai baru); 24 obtain useMutex=0
// (release dilewati, reload terbukti); 25 obtain
// mengganti commandMutex (release argumen baru);
// 26 release menimpa mainPointer + byte data
// (sesudah rewind, bertahan); 27 wait finish
// menimpa finishQueue + global semaphore; 28 wait
// finish reentransi Finish; 29 obtain reentransi
// Flush (bersarang rewind+release, luar rewind
// delta nol + release lagi). Jadwal/reload lain
// tidak diskrip; preset sink hanya antrean nilai
// kembali clone yang diteruskan klaim apa adanya.
//
// Yang ditolak gelombang ini: RenderQueue::
// Initialize 144 / Kill 132 (orkestrasi global
// renderQueue + launch/wait thread), jpeg_fdct_
// float 444 / jpeg_make_c_derived_tbl 644 (saudara
// case tak-terlihat di atas, mahal/alloc lewat
// cinfo), dtor HID joystick 72x10 (D0 deleting-
// dtor: vtable store + member/base dtor direct-bl
// + operator delete, keluarga D0), HeapFreeBlocks
// NewEntry 220 (p2core), CreateCarColourTexture
// 248 (CFileLoader overlay), NVThreadSpawnJNIThread
// 148 / load_file 320 / NVThreadSpawnProc 328,
// emu_CustomShaderCreate 68 / Delete 56 (EmuShader),
// wrapped_glCompressedTexImage2D 420/620,
// ReleaseALEffects/Filters/Buffers/Auxiliary 408-
// 452 + alSource*v 380-508 (OpenAL), CAEStreaming
// Channel Pause/Play/SetFrequency 156-288,
// CShopping FindSection* 68-260, SetIfInteriorIpl
// IsRequired 108 (IplStore), traversal carplate
// SetCustomCarPlateCB 56 / AfterUpgradeCB 52,
// RemoveRefsForAtomic 16, GetNearestDistanceOfPed
// SphereToCameraNearClip 204, _CalcDistanceSqrTo
// Entity 184, GetGTA3ImgSize 12 + CdStream*,
// CAEAudioHardware wrapper 20-32, orkestrasi
// SetRenderPipelines 124 / SetAtomicRenderCallbacks
// 140 / SetCarCustomPlate 140, ReduceMaterialsIn
// Vehicle 344 / FindEditableMaterialList 344,
// SetVehicleComponentFlags 384, SetEditable
// MaterialsCB 752 (Models sisa 20 jangan paksa),
// HandleForceZOff 452, openglDefaultWorldSector
// LightingCB 148, TheGame 48 / DoRWStuffEndOfFrame
// 72 / PluginAttach 184, dan sisa daftar hindari
// wave39-138 utuh (CCheat, NVEvent/AppEventHandler/
// RsEventHandler, RwIm2D/CFont, jpeg controller/
// wrapper selain quality murni ini, deflate/trees,
// png_image, mpg123, OpenAL/OAL, NvAPKInit/Size/
// Close, RQ draw/texture-target-shader/rqInit/
// SwapBuffers, CdStream/CStreaming, EmuRenderTarget/
// barstate/ImplShader/EmuShader/ES2Shader, Interior
// Shop/BreakObject/clouds/fluff, Rs*/skeleton,
// baintogl/basprigl, RQES2Texture/Shader, CGlass/
// C3dMarkers/CMirrors, im3dpipe, callback traversal
// Clump/Ped/Models lain, CustomBuilding gate,
// RwRenderState, OpenGLLights, CShadowCamera D1/D2,
// TextureDatabaseRuntime/Entry, PlantMgr/PostEffects/
// WaterLevel, CFileLoader selain callback bebas ini,
// CAEAudioHardware, p2core, MP3Bank, AEStream,
// ColStore/IplStore, Shopping, D0 deleting-dtor,
// CRope/CRopes, CCollision sisa, CAEPedSpeech,
// Interior_c/Group, CPlayerInfo, Fire/Projectile/
// Coronas/InteriorOffice, Main/Entity/Renderer/World,
// Roadsign/MobileMenu, nested Init/Fx Init, loader
// Init_overlay, sisa besar CObject/CCarCtrl/CCamera/
// CCam/CVehicleModelInfo/Models/Vehicle/Audio/Radio,
// LoadPathSplines, CWeapon/CShadows/CPhysical/
// CAEVehicleAudioEntity mahal, CopyObjectsCB,
// CMemoryMgr::InternalRealloc, CGridRef::Init,
// CPad::UpdatePads/Update, TexelToColor8888,
// SecuromStateDisplay, DoGameState, AND_System
// Initialize, CAEStreamingChannel, CAESoundManager::
// Service, nvGetSystemCapabilities, MenuScreen,
// CPlayerSkin, CAEStreamThread, TextureDatabaseEntry,
// CPlantColEntEntry, C3dMarker, DrawBorderAround
// Texture/GetShadowRwTexture, StalacAlloc/texture
// Compare, CSpecialFX::Render/Render2DFXs, CCoronas
// reflections, CUserDisplay::Process, CTempColModels::
// Shutdown, HandleSwimWake, FlowScreen::OnBack,
// CFileMgr::CloseFile gate, CAEStaticChannel::
// SetAudioBuffer, IsOnScreen, CGrassRenderer::
// FlushTriPlantBuffer gate, DrawTriPlants, ES2Bind
// ActiveTextures, customCarPipelineSetupAtomicCB,
// IdleThread/Render_BeforeClouds, RxHeapGetGlobalHeap,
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
// keluarga hindari, kantong wave92-138 tuntas per
// simbol diambil).
// Kandidat berikutnya: audit ulang sisa 1.347 ala
// wave92/111/114/117-139; case tak-terlihat
// jpeg_huffman_dct_helpers menyisakan jpeg_fdct_
// float 444 + jpeg_make_c_derived_tbl 644 sebagai
// kandidat bernama (mahal), Models tersisa 20 baris
// orkestrasi/traversal/dtor/SetEditableMaterialsCB
// 752/SetVehicleComponentFlags 384 jangan paksa.
// Simbol besar berikut tetap keluarga hindari:
// CCamera::CamControl 13048, NVEventJNIInit 8912,
// CCarCtrl::GenerateOneRandomCar 7656,
// CPlayerInfo::Process 7420, CCam::
// Process_FollowPed_SA 7152, CEscalator::Update
// 1988.
//
// Unchecked: atomic/frame null pada clone (deref
// +0x08/+0xC0 asli), storage semaphore alias byte
// flush/finish queue (reorder load-vs-strb rev
// teramati di sana, aliasing di luar kontrak
// source), mutasi konkuren di antara snapshot
// delta dan atomik rewind (tanpa sink di antaranya,
// tak bisa diskrip), isi seberang sink tidak
// diklaim. Slot GOT/storage rev di DSO terkunci
// 12527bfd belum teruji (setup gagal eksplisit bila
// hilang), dynamic-init libdtrev dineuter infra,
// fabrikasi di-seed per skrip jadi tidak bergantung
// padanya.
//
// Klaim file ini: 4 simbol, 4 case, `reversed`,
// dipanggil literal di body case-nya:
//   w139_jpeg_quality_scaling
//     _Z20jpeg_quality_scalingi 0x569540
//   w139_clump_atomic_clone_and_attach
//     _ZL25ClumpAtomicCloneAndAttachP8RpAtomicPv
//     0x4D06D0
//   w139_render_queue_flush
//     _ZN11RenderQueue5FlushEv 0x267878
//   w139_render_queue_finish
//     _ZN11RenderQueue6FinishEv 0x267944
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

namespace wave139 {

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
    alignas(8) unsigned char atomic[0x40];
    alignas(8) unsigned char frame[0x100];
    alignas(8) unsigned char frameAlt[0x100];
    alignas(8) unsigned char cloneObj[0x40];
    alignas(8) unsigned char clump[0x40];
    alignas(8) unsigned char queue[0x430];
    alignas(8) unsigned char queueBuf[0x100];
};
alignas(8) static Fixture g_fix[2];
int g_side = 0;
int g_which = 0;
void* g_claimFn[2] = {nullptr, nullptr};
void* g_cloneData[2] = {nullptr, nullptr};
// State persisten semaphore per sisi (bukan
// fabrikasi test): [0] asli base+vaddr, [1] rev
// revNamedFn. Storage 8 byte per global.
void** g_semFlush[2] = {nullptr, nullptr};
void** g_semFinish[2] = {nullptr, nullptr};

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
    if (!(s = region(F.atomic, sizeof F.atomic, "ATOMIC")).empty())
        return s;
    if (!(s = region(F.frameAlt, sizeof F.frameAlt, "FRAMEALT"))
             .empty())
        return s;
    if (!(s = region(F.frame, sizeof F.frame, "FRAME")).empty())
        return s;
    if (!(s = region(F.cloneObj, sizeof F.cloneObj, "CLONE"))
             .empty())
        return s;
    if (!(s = region(F.clump, sizeof F.clump, "CLUMP")).empty())
        return s;
    if (!(s = region(F.queueBuf, sizeof F.queueBuf, "QUEUEBUF"))
             .empty())
        return s;
    if (!(s = region(F.queue, sizeof F.queue, "QUEUE")).empty())
        return s;
    return "BADPTR";
}
// Kode penunjuk fabrikasi bersama.
void* ptrCode(int side, int code) {
    Fixture& F = g_fix[side];
    switch (code) {
    case 0: return F.data[0];
    case 1: return nullptr;
    case 2: return reinterpret_cast<void*>(uintptr_t(0x1000));
    case 3: return F.data[1];
    case 4: return F.cloneObj;
    case 5: return F.clump;
    case 6: return F.queueBuf;
    case 7: return F.queueBuf + 16;
    case 8: return F.queueBuf + 64;
    case 9: return F.queueBuf + 128;
    case 10: return reinterpret_cast<void*>(uintptr_t(0x1040));
    case 11: return F.data[0] + 16;
    case 12: return F.data[1] + 32;
    case 13: return F.data[0] + 32;
    default: return F.data[1] + 16;
    }
}

struct Preset {
    int mutateMode = 0;
    bool mutated = false;
    int cloneQueue[4] = {4, 4, 4, 4};
    int cloneIdx = 0;
};
Preset g_pre;
int g_cloneCount = 0, g_setFrameCount = 0, g_addCount = 0;
int g_waitCount = 0, g_obtainCount = 0, g_releaseCount = 0;

void seedBase(int side) {
    Fixture& F = g_fix[side];
    for (int i = 0; i < 2; ++i)
        for (size_t j = 0; j < sizeof F.data[i]; ++j)
            F.data[i][j] = (unsigned char)(0x10 * (i + 1) + j);
    std::memset(F.atomic, 0xA0, sizeof F.atomic);
    std::memset(F.frame, 0xF0, sizeof F.frame);
    std::memset(F.frameAlt, 0xF1, sizeof F.frameAlt);
    std::memset(F.cloneObj, 0xC1, sizeof F.cloneObj);
    std::memset(F.clump, 0xC2, sizeof F.clump);
    std::memset(F.queue, 0x5A, sizeof F.queue);
    for (size_t j = 0; j < sizeof F.queueBuf; ++j)
        F.queueBuf[j] = (unsigned char)(0x30 + j);
    wr<void*>(F.atomic, 0x08, F.frame);
    wr<void*>(F.frame, 0xC0, F.data[0] + 16);
    wr<void*>(F.frameAlt, 0xC0, F.data[1] + 16);
    if (g_semFlush[side]) *g_semFlush[side] = F.data[0];
    if (g_semFinish[side]) *g_semFinish[side] = F.data[1];
}
void seedQueue(int side, unsigned char multi, unsigned char use,
               unsigned char flush, unsigned char finish,
               int mutexCode, int startCode, int renderCode,
               int mainCode, int workCode) {
    Fixture& F = g_fix[side];
    F.queue[0x3E8] = multi;
    F.queue[0x3E9] = use;
    wr<void*>(F.queue, 0x3F0, ptrCode(side, mutexCode));
    wr<void*>(F.queue, 0x3F8, ptrCode(side, startCode));
    wr<void*>(F.queue, 0x400, F.queueBuf + 0x100);
    wr<void*>(F.queue, 0x408, ptrCode(side, renderCode));
    F.queue[0x410] = flush;
    F.queue[0x411] = finish;
    wr<void*>(F.queue, 0x418, ptrCode(side, mainCode));
    wr<void*>(F.queue, 0x420, ptrCode(side, workCode));
    wr<int32_t>(F.queue, 0x428, 7);
}
void dumpClone(void* ret) {
    Fixture& F = g_fix[g_side];
    out("state clone=" + num(g_cloneCount) +
        " setframe=" + num(g_setFrameCount) +
        " add=" + num(g_addCount) + " ret=" + tagPtr(ret) +
        " frame=" + tagPtr(rd<void*>(F.atomic, 0x08)) +
        " child=" + tagPtr(rd<void*>(F.frame, 0xC0)) +
        " altchild=" + tagPtr(rd<void*>(F.frameAlt, 0xC0)) +
        " clonebyte=" + num(F.cloneObj[0]) + " hash=" +
        hashBytes(F.data[0], sizeof F.data[0]) + "/" +
        hashBytes(F.data[1], sizeof F.data[1]));
}
void dumpQueue() {
    Fixture& F = g_fix[g_side];
    out("state wait=" + num(g_waitCount) +
        " obtain=" + num(g_obtainCount) +
        " release=" + num(g_releaseCount) +
        " multi=" + num(F.queue[0x3E8]) +
        " use=" + num(F.queue[0x3E9]) +
        " flush=" + num(F.queue[0x410]) +
        " finish=" + num(F.queue[0x411]) +
        " mutex=" + tagPtr(rd<void*>(F.queue, 0x3F0)) +
        " start=" + tagPtr(rd<void*>(F.queue, 0x3F8)) +
        " end=" + tagPtr(rd<void*>(F.queue, 0x400)) +
        " render=" + tagPtr(rd<void*>(F.queue, 0x408)) +
        " main=" + tagPtr(rd<void*>(F.queue, 0x418)) +
        " work=" + tagPtr(rd<void*>(F.queue, 0x420)) +
        " cur=" + num(rd<int32_t>(F.queue, 0x428)) +
        " semF=" +
        tagPtr(g_semFlush[g_side] ? *g_semFlush[g_side]
                                   : nullptr) +
        " semFin=" +
        tagPtr(g_semFinish[g_side] ? *g_semFinish[g_side]
                                    : nullptr) +
        " hash=" + hashBytes(F.data[0], sizeof F.data[0]) +
        "/" + hashBytes(F.data[1], sizeof F.data[1]));
}

// ---------------------------------------------------------- perekam
// Mutasi perekam eksplisit per mode (sekali): lihat
// header 11-15 (clone) dan 21-29 (queue).
void maybeMutate(int atMode) {
    if (g_pre.mutated || g_pre.mutateMode != atMode) return;
    g_pre.mutated = true;
    Fixture& F = g_fix[g_side];
    out("mutasi(mode=" + num(atMode) + ")");
    switch (atMode) {
    case 11:
        wr<void*>(F.atomic, 0x08, F.frameAlt);
        break;
    case 12:
        wr<void*>(F.frame, 0xC0, F.data[1] + 32);
        break;
    case 13:
        wr<void*>(F.atomic, 0x08, F.frameAlt);
        F.data[0][0] = 0xEE;
        break;
    case 14:
        reinterpret_cast<void* (*)(void*, void*)>(
            g_claimFn[g_side])(F.atomic, g_cloneData[g_side]);
        out("reentransi-kembali");
        break;
    case 15:
        F.cloneObj[0] = 0xEE;
        F.data[1][0] = 0xEE;
        break;
    case 21:
        F.queue[0x410] = 0xA5;
        if (g_semFlush[g_side]) *g_semFlush[g_side] = F.data[1];
        break;
    case 22:
    case 29:
        reinterpret_cast<void (*)(void*)>(g_claimFn[g_side])(
            F.queue);
        out("reentransi-kembali");
        break;
    case 23:
        wr<void*>(F.queue, 0x3F8, F.queueBuf + 16);
        wr<void*>(F.queue, 0x418, F.queueBuf + 128);
        wr<void*>(F.queue, 0x420, F.queueBuf + 64);
        wr<void*>(F.queue, 0x408, F.queueBuf + 32);
        break;
    case 24:
        F.queue[0x3E9] = 0;
        break;
    case 25:
        wr<void*>(F.queue, 0x3F0, F.data[1] + 32);
        break;
    case 26:
        wr<void*>(F.queue, 0x418, F.data[0]);
        F.data[0][0] = 0xEE;
        break;
    case 27:
        F.queue[0x411] = 0xA5;
        if (g_semFinish[g_side]) *g_semFinish[g_side] = F.data[0];
        break;
    case 28:
        reinterpret_cast<void (*)(void*)>(g_claimFn[g_side])(
            F.queue);
        out("reentransi-kembali");
        break;
    default:
        break;
    }
}
void* rec_RpAtomicClone(void* atomic) {
    ++g_cloneCount;
    int code = g_pre.cloneIdx < 4
                   ? g_pre.cloneQueue[g_pre.cloneIdx++]
                   : 4;
    void* ret = ptrCode(g_side, code);
    out("RpAtomicClone[sink](atomic=" + tagPtr(atomic) +
        ",frame=" +
        tagPtr(rd<void*>(atomic, 0x08)) + ")->" + tagPtr(ret));
    maybeMutate(11);
    maybeMutate(12);
    maybeMutate(14);
    return ret;
}
void* rec_RpAtomicSetFrame(void* atomic, void* frame) {
    ++g_setFrameCount;
    out("RpAtomicSetFrame[sink](atomic=" + tagPtr(atomic) +
        ",frame=" + tagPtr(frame) + ")");
    maybeMutate(13);
    return atomic;
}
void* rec_RpClumpAddAtomic(void* clump, void* atomic) {
    ++g_addCount;
    out("RpClumpAddAtomic[sink](clump=" + tagPtr(clump) +
        ",atomic=" + tagPtr(atomic) + ")");
    maybeMutate(15);
    return clump;
}
void rec_OSSemaphoreWait(void* sem) {
    ++g_waitCount;
    Fixture& F = g_fix[g_side];
    out("OS_SemaphoreWait[sink](sem=" + tagPtr(sem) +
        ",flush=" + num(F.queue[0x410]) +
        ",finish=" + num(F.queue[0x411]) + ")");
    maybeMutate(21);
    maybeMutate(22);
    maybeMutate(27);
    maybeMutate(28);
}
void rec_OSMutexObtain(void* mutex) {
    ++g_obtainCount;
    Fixture& F = g_fix[g_side];
    out("OS_MutexObtain[sink](mutex=" + tagPtr(mutex) +
        ",multi=" + num(F.queue[0x3E8]) +
        ",use=" + num(F.queue[0x3E9]) + ")");
    maybeMutate(23);
    maybeMutate(24);
    maybeMutate(25);
    maybeMutate(29);
}
void rec_OSMutexRelease(void* mutex) {
    ++g_releaseCount;
    Fixture& F = g_fix[g_side];
    out("OS_MutexRelease[sink](mutex=" + tagPtr(mutex) +
        ",multi=" + num(F.queue[0x3E8]) +
        ",use=" + num(F.queue[0x3E9]) + ")");
    maybeMutate(26);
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
    // State persisten semaphore disimpan/dipulihkan.
    void* savedSem[2][2] = {};
    bool saved = false;
    ~Sides() {
        for (auto& p : patches) p.restore();
        if (saved) {
            for (int i = 0; i < 2; ++i) {
                *g_semFlush[i] = savedSem[i][0];
                *g_semFinish[i] = savedSem[i][1];
            }
        }
    }
};

bool setup(dt::Ctx& c, Sides& s, void* fn[2], int which) {
    g_which = which;
    const char* mangled =
        which == 0 ? "_Z20jpeg_quality_scalingi"
        : which == 1
            ? "_ZL25ClumpAtomicCloneAndAttachP8RpAtomicPv"
        : which == 2 ? "_ZN11RenderQueue5FlushEv"
                     : "_ZN11RenderQueue6FinishEv";
    const uintptr_t ledgerAddr =
        which == 0 ? 0x569540u
        : which == 1 ? 0x4D06D0u
        : which == 2 ? 0x267878u
                     : 0x267944u;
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
                    ? "w139 orig jpeg_quality_scaling alamat "
                      "ledger"
                : which == 1
                    ? "w139 orig ClumpAtomicCloneAndAttach "
                      "alamat ledger"
                : which == 2
                    ? "w139 orig RenderQueue::Flush alamat "
                      "ledger"
                    : "w139 orig RenderQueue::Finish alamat "
                      "ledger");
    if (!ok) return false;
    if (which >= 2) {
        g_semFlush[0] =
            reinterpret_cast<void**>(base + 0x89A220);
        g_semFinish[0] =
            reinterpret_cast<void**>(base + 0x89A228);
        g_semFlush[1] = static_cast<void**>(
            c.revNamedFn("rev_GraphicsFlushSemaphore"));
        g_semFinish[1] = static_cast<void**>(
            c.revNamedFn("rev_GraphicsFinishSemaphore"));
        ok = g_semFlush[1] && g_semFinish[1];
        c.check(ok, "w139 state rev Graphics*Semaphore");
        if (!ok) return false;
        for (int i = 0; i < 2; ++i) {
            s.savedSem[i][0] = *g_semFlush[i];
            s.savedSem[i][1] = *g_semFinish[i];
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
    if (which == 1) {
        patchBoth("_Z13RpAtomicCloneP8RpAtomic",
                  reinterpret_cast<void*>(&rec_RpAtomicClone),
                  "w139 slot GOT RpAtomicClone");
        patchBoth("_Z16RpAtomicSetFrameP8RpAtomicP7RwFrame",
                  reinterpret_cast<void*>(&rec_RpAtomicSetFrame),
                  "w139 slot GOT RpAtomicSetFrame");
        patchBoth("_Z16RpClumpAddAtomicP7RpClumpP8RpAtomic",
                  reinterpret_cast<void*>(&rec_RpClumpAddAtomic),
                  "w139 slot GOT RpClumpAddAtomic");
    } else if (which >= 2) {
        patchBoth("_Z16OS_SemaphoreWaitPv",
                  reinterpret_cast<void*>(&rec_OSSemaphoreWait),
                  "w139 slot GOT OS_SemaphoreWait");
        if (which == 2) {
            patchBoth("_Z14OS_MutexObtainPv",
                      reinterpret_cast<void*>(&rec_OSMutexObtain),
                      "w139 slot GOT OS_MutexObtain");
            patchBoth("_Z15OS_MutexReleasePv",
                      reinterpret_cast<void*>(&rec_OSMutexRelease),
                      "w139 slot GOT OS_MutexRelease");
        }
    }
    c.check(ok, which == 0 ? "w139 setup quality"
                : which == 1 ? "w139 GOT patch clone"
                : which == 2 ? "w139 GOT patch flush"
                             : "w139 GOT patch finish");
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
        g_cloneCount = g_setFrameCount = g_addCount = 0;
        g_waitCount = g_obtainCount = g_releaseCount = 0;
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

void runQuality(dt::Ctx& c, void* fn[2]) {
    auto call = [&](int side, int q) {
        int ret = reinterpret_cast<int (*)(int)>(fn[side])(q);
        out("jpeg_quality_scaling(q=" + num(q) + ")->" + num(ret));
    };
    // Clamp bawah + jalur pembagian.
    script(c,
           {"jpeg_quality_scaling(q=-2147483648)->5000",
            "jpeg_quality_scaling(q=0)->5000",
            "jpeg_quality_scaling(q=1)->5000",
            "jpeg_quality_scaling(q=2)->2500",
            "jpeg_quality_scaling(q=3)->1666",
            "jpeg_quality_scaling(q=49)->102"},
           {"BADPTR"}, "w139 quality clamp bawah",
           [&](int side) {
               for (int q : {-2147483647 - 1, -100, -1, 0, 1, 2, 3,
                             10, 25, 49})
                   call(side, q);
           });
    // Batas 50 + jalur linear + clamp atas.
    script(c,
           {"jpeg_quality_scaling(q=50)->100",
            "jpeg_quality_scaling(q=51)->98",
            "jpeg_quality_scaling(q=75)->50",
            "jpeg_quality_scaling(q=99)->2",
            "jpeg_quality_scaling(q=100)->0",
            "jpeg_quality_scaling(q=101)->0",
            "jpeg_quality_scaling(q=2147483647)->0"},
           {"BADPTR", "->5000"}, "w139 quality clamp atas",
           [&](int side) {
               for (int q : {50, 51, 75, 99, 100, 101, 1000,
                             2147483647})
                   call(side, q);
           });
    // Sapuan penuh -10..110.
    script(c,
           {"jpeg_quality_scaling(q=7)->714",
            "jpeg_quality_scaling(q=33)->151",
            "jpeg_quality_scaling(q=66)->68"},
           {"BADPTR"}, "w139 quality sapuan", [&](int side) {
               for (int q = -10; q <= 110; ++q) call(side, q);
           });
}

void runClone(dt::Ctx& c, void* fn[2]) {
    auto call = [&](int side, int dataCode) {
        Fixture& F = g_fix[side];
        g_cloneData[side] = ptrCode(side, dataCode);
        void* ret = reinterpret_cast<void* (*)(void*, void*)>(
            fn[side])(F.atomic, g_cloneData[side]);
        out("kembali");
        dumpClone(ret);
    };
    // Dasar: clone, child frame, add, return asli.
    script(c,
           {"RpAtomicClone[sink](atomic=ATOMIC+0,frame=FRAME+0)"
            "->CLONE+0",
            "RpAtomicSetFrame[sink](atomic=CLONE+0,"
            "frame=DATA0+16)",
            "RpClumpAddAtomic[sink](clump=CLUMP+0,atomic=CLONE+0)",
            "state clone=1 setframe=1 add=1 ret=ATOMIC+0"},
           {"BADPTR"}, "w139 clone dasar",
           [&](int side) { call(side, 5); });
    // Clone null/sentinel + data null/sentinel
    // diteruskan apa adanya, return tetap asli.
    script(c,
           {"RpAtomicClone[sink](atomic=ATOMIC+0,frame=FRAME+0)"
            "->null",
            "RpAtomicSetFrame[sink](atomic=null,frame=DATA0+16)",
            "RpClumpAddAtomic[sink](clump=null,atomic=null)",
            "RpAtomicSetFrame[sink](atomic=SENTINEL+0,"
            "frame=DATA0+16)",
            "RpClumpAddAtomic[sink](clump=SENTINEL+0,"
            "atomic=SENTINEL+0)",
            "state clone=2 setframe=2 add=2 ret=ATOMIC+0"},
           {"BADPTR"}, "w139 clone null sentinel",
           [&](int side) {
               g_pre.cloneQueue[0] = 1;
               g_pre.cloneQueue[1] = 2;
               call(side, 1);
               call(side, 2);
           });
    // Child null.
    script(c,
           {"RpAtomicSetFrame[sink](atomic=CLONE+0,frame=null)",
            "state clone=1 setframe=1 add=1 ret=ATOMIC+0 "
            "frame=FRAME+0 child=null"},
           {"BADPTR"}, "w139 clone child null", [&](int side) {
               Fixture& F = g_fix[side];
               wr<void*>(F.frame, 0xC0, nullptr);
               call(side, 5);
           });
    // Mutasi 11: frame diganti di clone.
    script(c,
           {"mutasi(mode=11)",
            "RpAtomicSetFrame[sink](atomic=CLONE+0,"
            "frame=DATA1+16)",
            "frame=FRAMEALT+0"},
           {"BADPTR", "frame=DATA0+16"},
           "w139 clone mutasi frame", [&](int side) {
               g_pre.mutateMode = 11;
               call(side, 5);
           });
    // Mutasi 12: child diganti di clone.
    script(c,
           {"mutasi(mode=12)",
            "RpAtomicSetFrame[sink](atomic=CLONE+0,"
            "frame=DATA1+32)"},
           {"BADPTR", "frame=DATA0+16"},
           "w139 clone mutasi child", [&](int side) {
               g_pre.mutateMode = 12;
               call(side, 5);
           });
    // Mutasi 13: frame diganti di SetFrame, tak
    // berpengaruh ke Add/return.
    script(c,
           {"mutasi(mode=13)",
            "RpClumpAddAtomic[sink](clump=CLUMP+0,atomic=CLONE+0)",
            "frame=FRAMEALT+0"},
           {"BADPTR"}, "w139 clone mutasi setframe",
           [&](int side) {
               g_pre.mutateMode = 13;
               call(side, 5);
           });
    // Mutasi 14: reentransi di clone.
    script(c,
           {"mutasi(mode=14)", "reentransi-kembali",
            "RpAtomicSetFrame[sink](atomic=DATA0+16,"
            "frame=DATA0+16)",
            "state clone=2 setframe=2 add=2 ret=ATOMIC+0"},
           {"BADPTR"}, "w139 clone reentransi", [&](int side) {
               g_pre.mutateMode = 14;
               g_pre.cloneQueue[0] = 4;
               g_pre.cloneQueue[1] = 11;
               call(side, 5);
           });
    // Mutasi 15: byte clone/data ditimpa di Add.
    script(c,
           {"mutasi(mode=15)", "clonebyte=238"},
           {"BADPTR"}, "w139 clone mutasi add", [&](int side) {
               g_pre.mutateMode = 15;
               call(side, 5);
           });
}

void runFlush(dt::Ctx& c, void* fn[2]) {
    auto call = [&](int side) {
        Fixture& F = g_fix[side];
        reinterpret_cast<void (*)(void*)>(fn[side])(F.queue);
        out("kembali");
        dumpQueue();
    };
    // Multi: flush=1 sebelum wait, pointer utuh,
    // tanpa mutex.
    script(c,
           {"OS_SemaphoreWait[sink](sem=DATA0+0,flush=1,"
            "finish=90)",
            "state wait=1 obtain=0 release=0 multi=1 use=1 "
            "flush=1 finish=90",
            "render=QUEUEBUF+16 main=QUEUEBUF+128 "
            "work=QUEUEBUF+64"},
           {"BADPTR", "OS_MutexObtain[sink]",
            "OS_MutexRelease[sink]"},
           "w139 flush multi", [&](int side) {
               seedQueue(side, 1, 1, 0, 0x5A, 13, 6, 7, 9, 8);
               call(side);
           });
    // Multi byte nonzero lain + semaphore null,
    // flush preset pola ditimpa 1.
    script(c,
           {"OS_SemaphoreWait[sink](sem=null,flush=1,finish=0)",
            "state wait=2 obtain=0 release=0 multi=255 use=0 "
            "flush=1 finish=0"},
           {"BADPTR", "OS_MutexObtain[sink]"},
           "w139 flush multi byte", [&](int side) {
               seedQueue(side, 2, 0, 0xA5, 0, 13, 6, 7, 9, 8);
               *g_semFlush[side] = nullptr;
               call(side);
               seedQueue(side, 0xFF, 0, 0, 0, 13, 6, 7, 9, 8);
               call(side);
           });
    // Single tanpa mutex: rewind ketiga pointer ke
    // queueStart, flush/finish tak disentuh.
    script(c,
           {"state wait=0 obtain=0 release=0 multi=0 use=0 "
            "flush=90 finish=91",
            "start=QUEUEBUF+16 end=QUEUEBUF+256 "
            "render=QUEUEBUF+16 main=QUEUEBUF+16 "
            "work=QUEUEBUF+16"},
           {"BADPTR", "OS_SemaphoreWait[sink]",
            "OS_MutexObtain[sink]"},
           "w139 flush rewind", [&](int side) {
               seedQueue(side, 0, 0, 0x5A, 0x5B, 13, 7, 8, 9, 6);
               call(side);
           });
    // Single dengan mutex: obtain lalu release,
    // argumen commandMutex apa adanya.
    script(c,
           {"OS_MutexObtain[sink](mutex=DATA0+32,multi=0,use=1)",
            "OS_MutexRelease[sink](mutex=DATA0+32,multi=0,use=1)",
            "state wait=0 obtain=1 release=1 multi=0 use=1"},
           {"BADPTR", "OS_SemaphoreWait[sink]"},
           "w139 flush mutex", [&](int side) {
               seedQueue(side, 0, 1, 0, 0, 13, 6, 9, 8, 7);
               call(side);
           });
    // Delta negatif/sentinel + queueStart null:
    // fetch_sub snapshot apa adanya.
    script(c,
           {"start=SENTINEL+64 end=QUEUEBUF+256 "
            "render=SENTINEL+64 main=SENTINEL+64 "
            "work=SENTINEL+64",
            "start=null end=QUEUEBUF+256 render=null "
            "main=null work=null"},
           {"BADPTR", "OS_SemaphoreWait[sink]"},
           "w139 flush delta sentinel null", [&](int side) {
               seedQueue(side, 0, 0, 0, 0, 13, 10, 2, 10, 2);
               wr<void*>(g_fix[side].queue, 0x408,
                         reinterpret_cast<void*>(uintptr_t(0x1010)));
               call(side);
               seedQueue(side, 0, 0, 0, 0, 13, 1, 8, 9, 7);
               call(side);
           });
    // Mutasi 21: flush/global ditimpa di wait.
    script(c,
           {"mutasi(mode=21)",
            "OS_SemaphoreWait[sink](sem=DATA0+0,flush=1,"
            "finish=90)",
            "flush=165", "semF=DATA1+0"},
           {"BADPTR"}, "w139 flush mutasi wait", [&](int side) {
               g_pre.mutateMode = 21;
               seedQueue(side, 1, 1, 0, 0x5A, 13, 6, 7, 9, 8);
               call(side);
           });
    // Mutasi 22: reentransi Flush di wait.
    script(c,
           {"mutasi(mode=22)", "reentransi-kembali",
            "state wait=2 obtain=0 release=0 multi=1"},
           {"BADPTR"}, "w139 flush reentransi wait",
           [&](int side) {
               g_pre.mutateMode = 22;
               seedQueue(side, 1, 1, 0, 0x5A, 13, 6, 7, 9, 8);
               call(side);
           });
    // Mutasi 23: pointer diganti di obtain.
    script(c,
           {"mutasi(mode=23)",
            "start=QUEUEBUF+16 end=QUEUEBUF+256 "
            "render=QUEUEBUF+16 main=QUEUEBUF+16 "
            "work=QUEUEBUF+16"},
           {"BADPTR"}, "w139 flush mutasi obtain pointer",
           [&](int side) {
               g_pre.mutateMode = 23;
               seedQueue(side, 0, 1, 0, 0, 13, 6, 9, 9, 9);
               call(side);
           });
    // Mutasi 24: useMutex=0 di obtain, release
    // dilewati.
    script(c,
           {"mutasi(mode=24)",
            "state wait=0 obtain=1 release=0 multi=0 use=0"},
           {"BADPTR", "OS_MutexRelease[sink]"},
           "w139 flush mutasi obtain use", [&](int side) {
               g_pre.mutateMode = 24;
               seedQueue(side, 0, 1, 0, 0, 13, 6, 9, 8, 7);
               call(side);
           });
    // Mutasi 25: commandMutex diganti di obtain,
    // release argumen baru.
    script(c,
           {"mutasi(mode=25)",
            "OS_MutexObtain[sink](mutex=DATA0+32,multi=0,use=1)",
            "OS_MutexRelease[sink](mutex=DATA1+32,multi=0,use=1)"},
           {"BADPTR"}, "w139 flush mutasi obtain mutex",
           [&](int side) {
               g_pre.mutateMode = 25;
               seedQueue(side, 0, 1, 0, 0, 13, 6, 9, 8, 7);
               call(side);
           });
    // Mutasi 26: main ditimpa di release.
    script(c,
           {"mutasi(mode=26)", "main=DATA0+0",
            "state wait=0 obtain=1 release=1"},
           {"BADPTR"}, "w139 flush mutasi release",
           [&](int side) {
               g_pre.mutateMode = 26;
               seedQueue(side, 0, 1, 0, 0, 13, 6, 9, 8, 7);
               call(side);
           });
    // Mutasi 29: reentransi Flush di obtain.
    script(c,
           {"mutasi(mode=29)", "reentransi-kembali",
            "state wait=0 obtain=2 release=2 multi=0 use=1",
            "render=QUEUEBUF+0 main=QUEUEBUF+0 "
            "work=QUEUEBUF+0"},
           {"BADPTR", "OS_SemaphoreWait[sink]"},
           "w139 flush reentransi obtain", [&](int side) {
               g_pre.mutateMode = 29;
               seedQueue(side, 0, 1, 0, 0, 13, 6, 9, 8, 7);
               call(side);
           });
}

void runFinish(dt::Ctx& c, void* fn[2]) {
    auto call = [&](int side) {
        Fixture& F = g_fix[side];
        reinterpret_cast<void (*)(void*)>(fn[side])(F.queue);
        out("kembali");
        dumpQueue();
    };
    // Multi: finish=1 sebelum wait semaphore finish.
    script(c,
           {"OS_SemaphoreWait[sink](sem=DATA1+0,flush=90,"
            "finish=1)",
            "state wait=1 obtain=0 release=0 multi=1 use=1 "
            "flush=90 finish=1"},
           {"BADPTR", "OS_MutexObtain[sink]"},
           "w139 finish multi", [&](int side) {
               seedQueue(side, 1, 1, 0x5A, 0, 13, 6, 7, 9, 8);
               call(side);
           });
    // Single: no-op utuh, byte finish pola bertahan.
    script(c,
           {"state wait=0 obtain=0 release=0 multi=0 use=1 "
            "flush=90 finish=165",
            "main=QUEUEBUF+128"},
           {"BADPTR", "OS_SemaphoreWait[sink]"},
           "w139 finish single", [&](int side) {
               seedQueue(side, 0, 1, 0x5A, 0xA5, 13, 6, 7, 9, 8);
               call(side);
           });
    // Byte multi nonzero lain + semaphore sentinel.
    script(c,
           {"OS_SemaphoreWait[sink](sem=SENTINEL+0,flush=0,"
            "finish=1)",
            "state wait=1 obtain=0 release=0 multi=128 use=0 "
            "flush=0 finish=1"},
           {"BADPTR"}, "w139 finish byte sentinel",
           [&](int side) {
               seedQueue(side, 0x80, 0, 0, 0xA5, 13, 6, 7, 9, 8);
               *g_semFinish[side] =
                   reinterpret_cast<void*>(uintptr_t(0x1000));
               call(side);
           });
    // Mutasi 27: finish/global ditimpa di wait.
    script(c,
           {"mutasi(mode=27)", "finish=165", "semFin=DATA0+0"},
           {"BADPTR"}, "w139 finish mutasi wait", [&](int side) {
               g_pre.mutateMode = 27;
               seedQueue(side, 1, 1, 0x5A, 0, 13, 6, 7, 9, 8);
               call(side);
           });
    // Mutasi 28: reentransi Finish di wait.
    script(c,
           {"mutasi(mode=28)", "reentransi-kembali",
            "state wait=2 obtain=0 release=0 multi=1"},
           {"BADPTR"}, "w139 finish reentransi wait",
           [&](int side) {
               g_pre.mutateMode = 28;
               seedQueue(side, 1, 1, 0x5A, 0, 13, 6, 7, 9, 8);
               call(side);
           });
}

} // namespace wave139

// ------------------------------------------------------------- case
DT_TEST(wave139, w139_jpeg_quality_scaling,
        "_Z20jpeg_quality_scalingi") {
    using namespace wave139;
    Sides sides;
    void* fn[2];
    if (!setup(c, sides, fn, 0)) return;
    runQuality(c, fn);
}
DT_TEST(wave139, w139_clump_atomic_clone_and_attach,
        "_ZL25ClumpAtomicCloneAndAttachP8RpAtomicPv") {
    using namespace wave139;
    Sides sides;
    void* fn[2];
    if (!setup(c, sides, fn, 1)) return;
    runClone(c, fn);
}
DT_TEST(wave139, w139_render_queue_flush,
        "_ZN11RenderQueue5FlushEv") {
    using namespace wave139;
    Sides sides;
    void* fn[2];
    if (!setup(c, sides, fn, 2)) return;
    runFlush(c, fn);
}
DT_TEST(wave139, w139_render_queue_finish,
        "_ZN11RenderQueue6FinishEv") {
    using namespace wave139;
    Sides sides;
    void* fn[2];
    if (!setup(c, sides, fn, 3)) return;
    runFinish(c, fn);
}
