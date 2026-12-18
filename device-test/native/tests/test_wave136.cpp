// Differential A/B wave 136: pasangan saudara TU
// terlewat label blanket TextureDatabase --
// FileWriteEndian 192 byte 0x2830F8 (TU
// RWMBR/SDK/src/texdb/batexdb.cpp, rev RwTexDb.cpp;
// saudara HashMem/HashString/MakeUpper/
// HashStringNoCase/RLEDecompress terklaim test_rw2,
// HashFile wave70, hanya fungsi bebas ini tersisa)
// + CheckForPump 156 byte 0x285140 (TU
// batexdb_runtime.cpp, rev RwTexDbRuntime.cpp;
// saudara Start/StopTexdbThread/IsLowSpecDevice/
// GetMaxStorage sudah terklaim, hanya state machine
// throttle ini tersisa) = 2 simbol, 348 byte,
// 2 badan, 2 case. HEAD 2d1f7aa (wave135), verified
// 12.636/18.265 (69,18%), cases 15.306.
//
// Audit (ledger + regex DT_TEST gen_includes.py, klaim
// qualified mangled@alamat per baris, +
// status-overrides.csv saat file ini ditulis): sisa
// belum-terklaim 1.358 baris / 1.334 nama unik /
// 893.180 byte, semuanya `reversed`; sesudah file ini
// 1.356 / 1.332 / 892.832, cases 15.306 -> 15.308.
// Rekonsiliasi: klaim DT_TEST menutup 16.907 baris
// (12.636 verified + 4.271 reversed menunggu lulus
// perangkat); sesudah file ini 16.909 (12.636 +
// 4.273). RenderWare 224/99.316 -> 222/98.968.
// Kantong wave92-135 tuntas per simbol diambil.
//
// Kenapa jujur, bukan TextureDatabase/gate murni:
// yang diklaim fungsi bebas, bukan member
// TextureDatabaseRuntime/Entry (tetap daftar
// hindari); keduanya dipanggil literal langsung dan
// seluruh badan teramati persis di sink GOT kedua
// DSO + state fabrikasi/seed eksplisit.
// FileWriteEndian: elementSize 2 -> per elemen
// OS_FileWrite(file,data+1,1) lalu (file,data,1),
// data+=2, size-=2 sampai size==0; elementSize 4 ->
// +3,+2,+1,+0, data+=4, size-=4; elementSize lain
// (0/1/3/5/8/0xFFFFFFFF) atau size 0 -> nol sink.
// Klaim tidak pernah menderef data/file (data
// null/sentinel + offset diteruskan apa adanya,
// diskrip), hasil OS_FileWrite dibuang. Perekam
// membaca byte di penunjuk argumennya (bukti urutan
// byte MSB-first + mutasi byte di depan terbaca
// sink berikutnya). Perilaku seberang sink (file
// sungguhan) tidak diklaim.
// CheckForPump: state machine throttle murni --
// static lastPump ber-guard di-init OS_TimeMS()
// pada panggilan pertama (guard dicek paling awal),
// now=OS_TimeMS() kedua, now-lastPump unsigned
// <0x22 -> kembali tanpa mengubah lastPump;
// >=0x22 -> CLoadingScreen::m_bActive bukan-nol
// (byte penuh ldrb/cbz) DisplayPCScreen, selain itu
// bLoadingScene bukan-nol Pump_SwapBuffers, selain
// itu diam; lastPump=now disimpan SESUDAH sink
// (juga saat tidak ada yang dipompa). Reentransi
// Display membuktikan urutan simpan itu: bersarang
// menyimpan now-nya, luar menimpa balik dengan
// now luar yang lebih tua. Isi seberang sink
// (loading screen/swap sungguhan) tidak diklaim.
//
// Bukti badan (TERAMATI disasm/dynsym/relokasi
// libGTASA.so ab39a4ce di samptest, alamat+ukuran
// sama ledger; hash terkunci 12527bfd BELUM
// TERBUKTI untuk rincian slot ini + kompilasi NDK
// clang -O2 -fPIC TU rev RwTexDb.cpp 192 byte dan
// RwTexDbRuntime.cpp 180 byte termasuk landing pad
// guard-abort, kedua badan setara modulo
// penjadwalan):
// - FileWriteEndian orig: cmp w3,#2 / cmp w3,#4,
//   cbz w19(size) per jalur, empat/dua bl PLT
//   0x228CE0 OS_FileWrite (JUMP_SLOT 0x845720
//   _Z12OS_FileWritePvPKvi) dengan x1=data+3/+2/+1/
//   +0 resp +1/+0, w2=1, x0=file tersimpan; sub
//   size, add data, cbnz. Rev: urutan sink CALL26
//   _Z12OS_FileWritePvPKvi identik; beda jadwal
//   dinyatakan tidak diskrip: rev menguji cbz size
//   jalur-4 sesudah cmp 2 gagal dan sebelum cmp 4
//   (orig cmp 4 dulu), tanpa sink/lane terbaca di
//   antaranya jadi tak teramati perekam.
// - CheckForPump orig: ldarb guard 0x89AA00
//   (_ZGVZ12CheckForPumpvE8lastPump, 8 byte) paling
//   awal, tbnz bit0 lewati init; init
//   __cxa_guard_acquire PLT 0x227660 (JUMP_SLOT
//   0x844BE0), cbz hasil, OS_TimeMS PLT 0x22FE60
//   (JUMP_SLOT 0x848FE0 _Z9OS_TimeMSv) -> str
//   lastPump 0x89A9F8 (_ZZ12CheckForPumpvE8lastPump,
//   4 byte), __cxa_guard_release PLT 0x22B5B0
//   (JUMP_SLOT 0x846B88); lalu OS_TimeMS lagi, ldr
//   lastPump, sub unsigned, cmp #0x22, b.lo keluar;
//   ldr GOT 0x851A70 _ZN14CLoadingScreen9m_bActiveE
//   (GLOB_DAT ->0xC20ED8) ldrb cbz; DisplayPCScreen
//   PLT 0x2212D0 (JUMP_SLOT 0x841A18
//   _ZN14CLoadingScreen15DisplayPCScreenEv); jalur
//   lain ldr GOT 0x84FEA8 bLoadingScene (GLOB_DAT
//   ->0x972DE0) ldrb cbz; Pump_SwapBuffers PLT
//   0x2313C0 (JUMP_SLOT 0x849A90
//   _Z16Pump_SwapBuffersv); str lastPump=now
//   sesudah sink. Rev: simbol lokal unik
//   _ZZ12CheckForPumpvE8lastPump 4 byte +
//   _ZGVZ12CheckForPumpvE8lastPump 8 byte, urutan
//   CALL26 sink identik (guard_acquire, OS_TimeMS
//   init, guard_release, OS_TimeMS, Display/Pump),
//   GOT m_bActive/bLoadingScene dimuat hanya
//   sesudah gate 0x22 resp sesudah m_bActive nol,
//   persis orig. Guard acquire/release jalan asli
//   libc kedua sisi (tidak dipatch, bukan klaim);
//   hanya byte0 guard dibandingkan. Seed jujur
//   pola wave113: guard=0 hanya bersama lastPump=0
//   (keadaan bss awal yang terjangkau; guard=0 +
//   pola tak terjangkau program nyata), guard=1
//   bersama pola lastPump apa pun; state persisten
//   kedua sisi disimpan/dipulihkan utuh per case
//   (orig base+0x89A9F8/0x89AA00, rev revNamedFn
//   rev__ZZ12CheckForPumpvE8lastPump /
//   rev__ZGVZ12CheckForPumpvE8lastPump; setup gagal
//   eksplisit bila hilang atau fn orig bukan
//   base+alamat ledger persis).
// Sink/global GOT lain diganti perekam/fabrikasi
// kedua DSO (rev dicoba nama rev_ + nama polos,
// semua slot bernama itu dipatch dan dipulihkan
// sesudah case, kode lain pemakai slot tidak jalan
// selama case; setup gagal eksplisit bila slot
// hilang di salah satu sisi). Global fabrikasi
// per sisi: byte m_bActive + byte bLoadingScene
// (seed pola sama kedua sisi, asimetri dinyatakan:
// alamat storage fabrikasi sama untuk kedua sisi
// karena giliran, isinya di-seed ulang per skrip
// per sisi). Oracle log+state persis + model-check
// hadir/absen per skrip.
//
// Semantik perekam yang memutasi dinyatakan
// eksplisit (sekali per skrip): 11 OS_FileWrite
// pertama menimpa DATA0[0] (sink kedua elemen
// pertama membaca byte baru); 12 OS_FileWrite
// pertama menimpa DATA0[5] (elemen 4-byte kedua
// membacanya); 13 OS_FileWrite pertama reentransi
// klaim DATA1 elemen-2; 21 OS_TimeMS pertama
// (guard=1) menyalakan m_bActive (flag dibaca
// sesudah OS_TimeMS, Display menang atas Pump);
// 22 DisplayPCScreen reentransi klaim bersarang
// (antrean waktu: dalam dulu, luar menimpa
// lastPump balik); 23 DisplayPCScreen menimpa
// lastPump langsung (simpan luar sesudah sink
// menimpanya); 24 DisplayPCScreen membalik kedua
// flag (panggilan berikut membaca flag segar);
// 25 Pump_SwapBuffers reentransi klaim bersarang.
// Jadwal/reload lain tidak diskrip; preset sink
// hanya nilai antrean yang dibuang/dibaca klaim
// apa adanya.
//
// Yang ditolak gelombang ini: orkestrasi
// SetRenderPipelines 124 / SetAtomicRenderCallbacks
// 140 / SetCarCustomPlate 140, traversal carplate
// 56/52, ReduceMaterialsInVehicle 344 /
// FindEditableMaterialList 344,
// SetVehicleComponentFlags 384,
// SetEditableMaterialsCB 752 (Models sisa 20 baris
// jangan paksa), HandleForceZOff 452 (keluarga
// RwRenderState), openglDefaultWorldSectorLightingCB
// 148 (pipeline/OpenGLLights), TheGame 48 /
// DoRWStuffEndOfFrame 72 / PluginAttach 184 (gate/
// orkestrasi Main), dan sisa daftar hindari
// wave39-135 utuh (CCheat, NVEvent/AppEventHandler/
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
// kantong wave92-135 tuntas per simbol diambil).
// Kandidat berikutnya: audit ulang sisa 1.356 ala
// wave92/111/114/117-136; Models tersisa 20 baris
// orkestrasi/traversal/dtor/SetEditableMaterialsCB
// 752/SetVehicleComponentFlags 384, jangan paksa;
// orkestrasi SetRenderPipelines/
// SetAtomicRenderCallbacks/SetCarCustomPlate dan
// traversal 56/52 tetap ditolak. Simbol besar
// berikut tetap keluarga hindari: CCamera::
// CamControl 13048, NVEventJNIInit 8912,
// CCarCtrl::GenerateOneRandomCar 7656,
// CPlayerInfo::Process 7420, CCam::
// Process_FollowPed_SA 7152, CEscalator::Update
// 1988.
//
// Unchecked: size bukan kelipatan elementSize
// (counter underflow, menulis OOB tanpa batas --
// quirk source, tidak diskrip), byte guard selain
// byte0, keadaan guard=0+lastPump berpola (tak
// terjangkau, di atas), isi seberang sink tidak
// diklaim. Slot GOT di DSO terkunci 12527bfd belum
// teruji (setup gagal eksplisit bila hilang),
// dynamic-init libdtrev dineuter infra, fabrikasi
// di-seed per skrip jadi tidak bergantung padanya.
//
// Klaim file ini: 2 simbol, 2 case, `reversed`,
// dipanggil literal di body case-nya:
//   w136_file_write_endian FileWriteEndian 0x2830F8
//   w136_check_for_pump    CheckForPump    0x285140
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

namespace wave136 {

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
std::string hex8(uint32_t v) {
    char buf[8];
    std::snprintf(buf, sizeof buf, "%02x", v & 0xFFu);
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
    alignas(8) unsigned char fileObj[2][32];
};
alignas(8) static Fixture g_fix[2];
// Fabrikasi GOT global CheckForPump (seed per skrip).
alignas(8) static unsigned char g_active = 0;
alignas(8) static unsigned char g_loading = 0;
int g_side = 0;
int g_which = 0;
void* g_claimFn[2] = {nullptr, nullptr};
// State persisten CheckForPump per sisi (bukan
// fabrikasi test): [0] asli base+vaddr, [1] rev
// revNamedFn.
unsigned char* g_lastPump[2] = {nullptr, nullptr};
unsigned char* g_guard[2] = {nullptr, nullptr};

std::string tagPtr(const void* p) {
    if (!p) return "null";
    uintptr_t v = reinterpret_cast<uintptr_t>(p);
    if (v < 0x1000) return "null+" + num((long long)v);
    if (v >= 0x1000 && v < 0x1100)
        return "SENTINEL+" + num((long long)(v - 0x1000));
    Fixture& F = g_fix[g_side];
    for (int i = 0; i < 2; ++i) {
        uintptr_t base = reinterpret_cast<uintptr_t>(F.data[i]);
        if (v >= base && v <= base + sizeof F.data[i])
            return "DATA" + num(i) + "+" +
                   num((long long)(v - base));
        if (p == F.fileObj[i]) return "FILE" + num(i);
    }
    return "BADPTR";
}
bool byteAt(const void* p, unsigned char& b) {
    Fixture& F = g_fix[g_side];
    uintptr_t v = reinterpret_cast<uintptr_t>(p);
    for (int i = 0; i < 2; ++i) {
        uintptr_t base = reinterpret_cast<uintptr_t>(F.data[i]);
        if (v >= base && v < base + sizeof F.data[i]) {
            b = F.data[i][v - base];
            return true;
        }
    }
    return false;
}

struct Preset {
    int mutateMode = 0;
    bool mutated = false;
    int writeRetQueue[8] = {0, 0, 0, 0, 0, 0, 0, 0};
    int writeRetIdx = 0;
    uint32_t timeQueue[8] = {0, 0, 0, 0, 0, 0, 0, 0};
    int timeIdx = 0;
};
Preset g_pre;
int g_writeCount = 0, g_timeCount = 0;
int g_displayCount = 0, g_pumpCount = 0;

void seedBase(int side) {
    Fixture& F = g_fix[side];
    for (int i = 0; i < 2; ++i) {
        for (size_t j = 0; j < sizeof F.data[i]; ++j)
            F.data[i][j] = (unsigned char)(0x10 * (i + 1) + j);
        std::memset(F.fileObj[i], 0xF0 + i, sizeof F.fileObj[i]);
    }
    g_active = 0;
    g_loading = 0;
}
// guard0: lastPump nol persis bss (satu-satunya
// keadaan guard=0 yang terjangkau). guard1: pola
// lastPump apa pun.
void seedPump(int side, int guardByte, uint32_t lastPump) {
    std::memset(g_guard[side], 0, 8);
    g_guard[side][0] = (unsigned char)guardByte;
    wr<uint32_t>(g_lastPump[side], 0,
                 guardByte ? lastPump : 0u);
}
void dumpEndian() {
    Fixture& F = g_fix[g_side];
    out("state write=" + num(g_writeCount) +
        " hash=" + hashBytes(F.data[0], sizeof F.data[0]) + "/" +
        hashBytes(F.data[1], sizeof F.data[1]) + "/" +
        hashBytes(F.fileObj[0], sizeof F.fileObj[0]));
}
void dumpPump() {
    out("state time=" + num(g_timeCount) +
        " display=" + num(g_displayCount) +
        " pump=" + num(g_pumpCount) +
        " guard=" + hex8(g_guard[g_side][0]) +
        " lastPump=0x" +
        hex32(rd<uint32_t>(g_lastPump[g_side], 0)) +
        " active=" + hex8(g_active) +
        " loading=" + hex8(g_loading));
}

// ---------------------------------------------------------- perekam
// Mutasi perekam eksplisit per mode (sekali):
// 11 OS_FileWrite pertama: DATA0[0]=0xEE
// 12 OS_FileWrite pertama: DATA0[5]=0xEE
// 13 OS_FileWrite pertama: reentransi klaim DATA1
// 21 OS_TimeMS pertama: m_bActive=1
// 22 DisplayPCScreen: reentransi klaim bersarang
// 23 DisplayPCScreen: lastPump=0x55555555 langsung
// 24 DisplayPCScreen: active=0, loading=1
// 25 Pump_SwapBuffers: reentransi klaim bersarang
void maybeMutate(int atMode) {
    if (g_pre.mutated || g_pre.mutateMode != atMode) return;
    g_pre.mutated = true;
    Fixture& F = g_fix[g_side];
    out("mutasi(mode=" + num(atMode) + ")");
    if (atMode == 11) {
        F.data[0][0] = 0xEE;
    } else if (atMode == 12) {
        F.data[0][5] = 0xEE;
    } else if (atMode == 13) {
        reinterpret_cast<void (*)(void*, unsigned char*, uint32_t,
                                  uint32_t)>(g_claimFn[g_side])(
            F.fileObj[1], F.data[1], 2, 2);
        out("reentransi-kembali");
    } else if (atMode == 21) {
        g_active = 1;
    } else if (atMode == 22 || atMode == 25) {
        reinterpret_cast<void (*)()>(g_claimFn[g_side])();
        out("reentransi-kembali");
    } else if (atMode == 23) {
        wr<uint32_t>(g_lastPump[g_side], 0, 0x55555555u);
    } else if (atMode == 24) {
        g_active = 0;
        g_loading = 1;
    }
}
int rec_FileWrite(void* file, const void* data, int size) {
    ++g_writeCount;
    unsigned char b = 0;
    bool has = byteAt(data, b);
    out("OS_FileWrite[sink](file=" + tagPtr(file) +
        ",data=" + tagPtr(data) + ",size=" + num(size) +
        ",byte=" + (has ? hex8(b) : std::string("NA")) + ")");
    maybeMutate(11);
    maybeMutate(12);
    maybeMutate(13);
    return g_pre.writeRetIdx < 8
               ? g_pre.writeRetQueue[g_pre.writeRetIdx++]
               : 0;
}
uint32_t rec_TimeMS() {
    ++g_timeCount;
    uint32_t v = g_pre.timeIdx < 8
                     ? g_pre.timeQueue[g_pre.timeIdx++]
                     : 0;
    out("OS_TimeMS[sink]->0x" + hex32(v));
    maybeMutate(21);
    return v;
}
void rec_Display() {
    ++g_displayCount;
    out("DisplayPCScreen[sink]()");
    maybeMutate(22);
    maybeMutate(23);
    maybeMutate(24);
}
void rec_PumpSwap() {
    ++g_pumpCount;
    out("Pump_SwapBuffers[sink]()");
    maybeMutate(25);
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
    // State persisten CheckForPump disimpan/dipulihkan.
    unsigned char savedLastPump[2][4];
    unsigned char savedGuard[2][8];
    bool saved = false;
    ~Sides() {
        for (auto& p : patches) p.restore();
        if (saved) {
            for (int i = 0; i < 2; ++i) {
                std::memcpy(g_lastPump[i], savedLastPump[i], 4);
                std::memcpy(g_guard[i], savedGuard[i], 8);
            }
        }
    }
};

bool setup(dt::Ctx& c, Sides& s, void* fn[2], int which) {
    g_which = which;
    const char* mangled = which == 0 ? "_Z15FileWriteEndianPvPhjj"
                                     : "_Z12CheckForPumpv";
    const uintptr_t ledgerAddr = which == 0 ? 0x2830F8u : 0x285140u;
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
    c.check(ok, which == 0 ? "w136 orig FileWriteEndian alamat ledger"
                           : "w136 orig CheckForPump alamat ledger");
    if (!ok) return false;
    if (which == 1) {
        g_lastPump[0] =
            reinterpret_cast<unsigned char*>(base + 0x89A9F8);
        g_guard[0] =
            reinterpret_cast<unsigned char*>(base + 0x89AA00);
        g_lastPump[1] = static_cast<unsigned char*>(c.revNamedFn(
            "rev__ZZ12CheckForPumpvE8lastPump"));
        g_guard[1] = static_cast<unsigned char*>(c.revNamedFn(
            "rev__ZGVZ12CheckForPumpvE8lastPump"));
        ok = g_lastPump[1] && g_guard[1];
        c.check(ok, "w136 state rev lastPump/guard");
        if (!ok) return false;
        for (int i = 0; i < 2; ++i) {
            std::memcpy(s.savedLastPump[i], g_lastPump[i], 4);
            std::memcpy(s.savedGuard[i], g_guard[i], 8);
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
        patchBoth("_Z12OS_FileWritePvPKvi",
                  reinterpret_cast<void*>(&rec_FileWrite),
                  "w136 slot GOT OS_FileWrite");
    } else {
        patchBoth("_Z9OS_TimeMSv",
                  reinterpret_cast<void*>(&rec_TimeMS),
                  "w136 slot GOT OS_TimeMS");
        patchBoth("_ZN14CLoadingScreen15DisplayPCScreenEv",
                  reinterpret_cast<void*>(&rec_Display),
                  "w136 slot GOT DisplayPCScreen");
        patchBoth("_Z16Pump_SwapBuffersv",
                  reinterpret_cast<void*>(&rec_PumpSwap),
                  "w136 slot GOT Pump_SwapBuffers");
        patchBoth("_ZN14CLoadingScreen9m_bActiveE",
                  reinterpret_cast<void*>(&g_active),
                  "w136 slot GOT m_bActive");
        patchBoth("bLoadingScene",
                  reinterpret_cast<void*>(&g_loading),
                  "w136 slot GOT bLoadingScene");
    }
    c.check(ok, which == 0 ? "w136 GOT patch endian"
                           : "w136 GOT patch pump");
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
        g_writeCount = g_timeCount = 0;
        g_displayCount = g_pumpCount = 0;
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

void runEndian(dt::Ctx& c, void* fn[2]) {
    auto call = [&](int side, void* file, unsigned char* data,
                    uint32_t size, uint32_t elem) {
        reinterpret_cast<void (*)(void*, unsigned char*, uint32_t,
                                  uint32_t)>(fn[side])(file, data,
                                                       size, elem);
        out("kembali");
        dumpEndian();
    };
    // Dasar elemen-2: byte +1,+0 per elemen MSB-first.
    script(c,
           {"data=DATA0+1,size=1,byte=11",
            "data=DATA0+0,size=1,byte=10",
            "data=DATA0+3,size=1,byte=13",
            "data=DATA0+2,size=1,byte=12",
            "data=DATA0+5,size=1,byte=15",
            "data=DATA0+4,size=1,byte=14", "state write=6"},
           {"BADPTR"},
           "w136 endian elemen2 dasar",
           [&](int side) {
               Fixture& F = g_fix[side];
               call(side, F.fileObj[0], F.data[0], 6, 2);
           });
    // Dasar elemen-4: +3,+2,+1,+0 per elemen.
    script(c,
           {"data=DATA0+3,size=1,byte=13",
            "data=DATA0+2,size=1,byte=12",
            "data=DATA0+1,size=1,byte=11",
            "data=DATA0+0,size=1,byte=10",
            "data=DATA0+7,size=1,byte=17",
            "data=DATA0+6,size=1,byte=16",
            "data=DATA0+5,size=1,byte=15",
            "data=DATA0+4,size=1,byte=14", "state write=8"},
           {"BADPTR"},
           "w136 endian elemen4 dasar",
           [&](int side) {
               Fixture& F = g_fix[side];
               call(side, F.fileObj[0], F.data[0], 8, 4);
           });
    // Elemen lain + size 0: nol sink apa pun datanya.
    script(c, {"state write=0"}, {"BADPTR", "OS_FileWrite[sink]"},
           "w136 endian elemen lain size nol",
           [&](int side) {
               Fixture& F = g_fix[side];
               for (uint32_t e :
                    {0u, 1u, 3u, 5u, 8u, 0xFFFFFFFFu})
                   call(side, F.fileObj[0], F.data[0], 8, e);
               call(side, F.fileObj[0], F.data[0], 0, 2);
               call(side, F.fileObj[0], F.data[0], 0, 4);
               call(side, nullptr, nullptr, 0, 2);
               call(side, nullptr, nullptr, 8, 3);
           });
    // File/data null/sentinel/alias diteruskan apa
    // adanya; klaim tidak menderef (byte=NA perekam).
    script(c,
           {"file=null,data=null+3", "file=SENTINEL+0,data=null+1",
            "file=DATA0+0,data=SENTINEL+3", "byte=NA",
            "state write=10"},
           {"BADPTR"},
           "w136 endian file data aneh tanpa deref",
           [&](int side) {
               Fixture& F = g_fix[side];
               call(side, nullptr, nullptr, 4, 4);
               call(side, reinterpret_cast<void*>(uintptr_t(0x1000)),
                    nullptr, 2, 2);
               call(side, F.data[0],
                    reinterpret_cast<unsigned char*>(uintptr_t(0x1000)),
                    4, 4);
           });
    // Offset awal + data kedua + hasil sink dibuang.
    script(c,
           {"file=FILE1,data=DATA1+3,size=1,byte=23",
            "data=DATA1+2,size=1,byte=22", "state write=4"},
           {"BADPTR"},
           "w136 endian offset hasil dibuang",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.writeRetQueue[0] = -1;
               g_pre.writeRetQueue[1] = 12345;
               call(side, F.fileObj[1], F.data[1] + 2, 4, 2);
           });
    // Ukuran penuh buffer kedua elemen.
    script(c, {"state write=64"}, {"BADPTR"},
           "w136 endian 64 byte elemen2",
           [&](int side) {
               Fixture& F = g_fix[side];
               call(side, F.fileObj[0], F.data[0], 64, 2);
           });
    script(c, {"state write=64", "data=DATA0+63"},
           {"BADPTR"}, "w136 endian 64 byte elemen4",
           [&](int side) {
               Fixture& F = g_fix[side];
               call(side, F.fileObj[0], F.data[0], 64, 4);
           });
    // Mutasi byte elemen berjalan: sink kedua membaca
    // byte baru (penunjuk, bukan nilai tersimpan).
    script(c,
           {"mutasi(mode=11)", "data=DATA0+0,size=1,byte=ee",
            "state write=2"},
           {"BADPTR", "byte=10"},
           "w136 endian mutasi byte berjalan",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.mutateMode = 11;
               call(side, F.fileObj[0], F.data[0], 2, 2);
           });
    // Mutasi byte elemen berikut elemen-4.
    script(c,
           {"mutasi(mode=12)", "data=DATA0+5,size=1,byte=ee",
            "state write=8"},
           {"BADPTR", "byte=15"},
           "w136 endian mutasi byte berikut",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.mutateMode = 12;
               call(side, F.fileObj[0], F.data[0], 8, 4);
           });
    // Reentransi sink pertama: klaim bersarang DATA1
    // elemen-2 tuntas sebelum luar lanjut +0.
    script(c,
           {"mutasi(mode=13)", "file=FILE1,data=DATA1+1",
            "reentransi-kembali", "data=DATA0+0,size=1,byte=10",
            "state write=4"},
           {"BADPTR"},
           "w136 endian reentransi sink",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.mutateMode = 13;
               call(side, F.fileObj[0], F.data[0], 2, 2);
           });
}

void runPump(dt::Ctx& c, void* fn[2]) {
    auto call = [&](int side) {
        reinterpret_cast<void (*)()>(fn[side])();
        out("kembali");
        dumpPump();
    };
    // Init guard=0: OS_TimeMS init + now sama, diff 0,
    // tidak memompa walau kedua flag menyala.
    script(c,
           {"state time=2 display=0 pump=0 guard=01 "
            "lastPump=0x000003e8"},
           {"BADPTR", "DisplayPCScreen[sink]",
            "Pump_SwapBuffers[sink]"},
           "w136 pump init guard nol",
           [&](int side) {
               seedPump(side, 0, 0);
               g_active = 1;
               g_loading = 1;
               g_pre.timeQueue[0] = 1000;
               g_pre.timeQueue[1] = 1000;
               call(side);
           });
    // Init lalu now +34: Display menang atas Pump.
    script(c,
           {"DisplayPCScreen[sink]()",
            "state time=2 display=1 pump=0 guard=01 "
            "lastPump=0x0000040a"},
           {"BADPTR", "Pump_SwapBuffers[sink]"},
           "w136 pump init lalu display",
           [&](int side) {
               seedPump(side, 0, 0);
               g_active = 1;
               g_loading = 1;
               g_pre.timeQueue[0] = 1000;
               g_pre.timeQueue[1] = 1034;
               call(side);
           });
    // Di bawah throttle: kembali, lastPump tak berubah.
    script(c,
           {"state time=1 display=0 pump=0 guard=01 "
            "lastPump=0x000003e8"},
           {"BADPTR", "DisplayPCScreen[sink]",
            "Pump_SwapBuffers[sink]"},
           "w136 pump di bawah throttle",
           [&](int side) {
               seedPump(side, 1, 1000);
               g_active = 1;
               g_pre.timeQueue[0] = 1033;
               call(side);
           });
    // Batas persis 34 + prioritas flag, tiga jalur.
    script(c,
           {"DisplayPCScreen[sink]()", "Pump_SwapBuffers[sink]()",
            "state time=3 display=1 pump=1 guard=01 "
            "lastPump=0x0000044e"},
           {"BADPTR"}, "w136 pump batas prioritas flag",
           [&](int side) {
               seedPump(side, 1, 1000);
               g_active = 1;
               g_loading = 1;
               g_pre.timeQueue[0] = 1034;
               call(side);
               g_active = 0;
               g_pre.timeQueue[1] = 1068;
               call(side);
               g_loading = 0;
               g_pre.timeQueue[2] = 1102;
               call(side);
           });
    // Tanpa flag lastPump tetap diperbarui: panggilan
    // +33 sesudahnya diam, +34 memompa.
    script(c,
           {"state time=3 display=0 pump=1 guard=01 "
            "lastPump=0x0000042c"},
           {"BADPTR", "DisplayPCScreen[sink]"},
           "w136 pump diam tetap update",
           [&](int side) {
               seedPump(side, 1, 1000);
               g_pre.timeQueue[0] = 1034;
               call(side);
               g_loading = 1;
               g_pre.timeQueue[1] = 1067;
               call(side);
               g_pre.timeQueue[2] = 1068;
               call(side);
           });
    // Wrap unsigned: diff 33 diam, 34 memompa.
    script(c,
           {"state time=2 display=1 pump=0 guard=01 "
            "lastPump=0x00000012"},
           {"BADPTR", "Pump_SwapBuffers[sink]"},
           "w136 pump wrap unsigned",
           [&](int side) {
               seedPump(side, 1, 0xFFFFFFF0u);
               g_active = 1;
               g_pre.timeQueue[0] = 0x11;
               call(side);
               g_pre.timeQueue[1] = 0x12;
               call(side);
           });
    // Byte flag penuh: 2/0x80/0xFF semua benar.
    script(c,
           {"state time=2 display=1 pump=1 guard=01"},
           {"BADPTR"}, "w136 pump byte flag penuh",
           [&](int side) {
               seedPump(side, 1, 0);
               g_active = 0x80;
               g_loading = 0xFF;
               g_pre.timeQueue[0] = 34;
               call(side);
               g_active = 0;
               g_loading = 2;
               g_pre.timeQueue[1] = 68;
               call(side);
           });
    // Mutasi OS_TimeMS menyalakan m_bActive: flag
    // dibaca sesudah waktu, Display menang.
    script(c,
           {"mutasi(mode=21)", "DisplayPCScreen[sink]()",
            "state time=1 display=1 pump=0"},
           {"BADPTR", "Pump_SwapBuffers[sink]"},
           "w136 pump mutasi flag di waktu",
           [&](int side) {
               seedPump(side, 1, 1000);
               g_loading = 1;
               g_pre.mutateMode = 21;
               g_pre.timeQueue[0] = 1034;
               call(side);
           });
    // Reentransi Display: bersarang now=2010 menyimpan
    // 2010, luar menimpa balik 2000.
    script(c,
           {"mutasi(mode=22)", "reentransi-kembali",
            "state time=2 display=2 pump=0 guard=01 "
            "lastPump=0x000007d0"},
           {"BADPTR", "Pump_SwapBuffers[sink]"},
           "w136 pump reentransi display simpan akhir",
           [&](int side) {
               seedPump(side, 1, 1000);
               g_active = 1;
               g_pre.mutateMode = 22;
               g_pre.timeQueue[0] = 2000;
               g_pre.timeQueue[1] = 2010;
               call(side);
           });
    // Mutasi lastPump langsung di Display ditimpa
    // simpan luar sesudah sink.
    script(c,
           {"mutasi(mode=23)",
            "state time=1 display=1 pump=0 guard=01 "
            "lastPump=0x0000040a"},
           {"BADPTR", "lastPump=0x55555555"},
           "w136 pump mutasi lastpump ditimpa",
           [&](int side) {
               seedPump(side, 1, 1000);
               g_active = 1;
               g_pre.mutateMode = 23;
               g_pre.timeQueue[0] = 1034;
               call(side);
           });
    // Mutasi flag di Display: panggilan berikut
    // membaca flag segar (Pump).
    script(c,
           {"mutasi(mode=24)",
            "state time=2 display=1 pump=1 guard=01 "
            "active=00 loading=01"},
           {"BADPTR"}, "w136 pump mutasi flag display",
           [&](int side) {
               seedPump(side, 1, 1000);
               g_active = 1;
               g_pre.mutateMode = 24;
               g_pre.timeQueue[0] = 1034;
               call(side);
               g_pre.timeQueue[1] = 1068;
               call(side);
           });
    // Reentransi Pump: bersarang diam (flag sama,
    // now bersarang +10 dari lastPump lama yang belum
    // disimpan luar? diff bersarang terhadap 1000
    // tetap >=34 jadi Pump lagi), luar menimpa balik.
    script(c,
           {"mutasi(mode=25)", "reentransi-kembali",
            "state time=2 display=0 pump=2 guard=01 "
            "lastPump=0x000007d0"},
           {"BADPTR", "DisplayPCScreen[sink]"},
           "w136 pump reentransi pump simpan akhir",
           [&](int side) {
               seedPump(side, 1, 1000);
               g_loading = 1;
               g_pre.mutateMode = 25;
               g_pre.timeQueue[0] = 2000;
               g_pre.timeQueue[1] = 2010;
               call(side);
           });
}

} // namespace wave136

// ------------------------------------------------------------- case
DT_TEST(wave136, w136_file_write_endian,
        "_Z15FileWriteEndianPvPhjj") {
    using namespace wave136;
    Sides sides;
    void* fn[2];
    if (!setup(c, sides, fn, 0)) return;
    runEndian(c, fn);
}
DT_TEST(wave136, w136_check_for_pump, "_Z12CheckForPumpv") {
    using namespace wave136;
    Sides sides;
    void* fn[2];
    if (!setup(c, sides, fn, 1)) return;
    runPump(c, fn);
}
