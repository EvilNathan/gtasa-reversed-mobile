// Differential A/B wave 137: saudara TU terlewat
// label blanket nv_libs -- pasangan nv_set_attrib
// (TU nv_shader.cpp, rev L30NvMisc.cpp; saudara
// nv_shader_init/nv_flush_tracked_attribs terklaim,
// sisa TU hanya load_file 320 + nv_load_program 868
// besar) + NVCompressFlush (TU nv_hhdds.cpp, rev
// L29NvFileLog.cpp; 8/10 TU terklaim, sisa hanya
// TexelToColor8888 600 daftar hindari + fungsi
// bebas ini) = 3 simbol, 184 byte, 3 badan, 3 case.
// HEAD a54722e (wave136), verified 12.636/18.265
// (69,18%), cases 15.308.
//
// Audit (ledger + regex DT_TEST gen_includes.py,
// klaim qualified mangled@alamat per baris, +
// status-overrides.csv saat file ini ditulis): sisa
// belum-terklaim 1.356 baris / 1.332 nama unik /
// 892.832 byte, semuanya `reversed`; sesudah file
// ini 1.353 / 1.329 / 892.648, cases 15.308 ->
// 15.311. Rekonsiliasi: klaim DT_TEST menutup
// 16.909 baris (12.636 verified + 4.273 reversed
// menunggu lulus perangkat); sesudah file ini
// 16.912 (12.636 + 4.276). Library/CRT 199/162.856
// -> 196/162.672. Kantong wave92-136 tuntas per
// simbol diambil.
//
// Kenapa jujur, bukan gate/orkestrasi murni atau
// keluarga hindari: ketiganya fungsi bebas yang
// dipanggil literal langsung dan seluruh badan
// teramati persis di sink perekam GOT kedua DSO +
// state fabrikasi/seed eksplisit. nv_set_attrib_*
// bukan NVEvent/AppEventHandler (TU nv_shader,
// sink GL impor); NVCompressFlush bukan
// TexelToColor8888 (fungsi bebas saudara TU,
// state machine temp-storage murni).
// nv_set_attrib_by_name: index =
// glGetAttribLocation(program, name) diteruskan
// apa adanya sebagai unsigned ke
// glVertexAttribPointer(index, size, type,
// normalized, stride, pointer) lalu tail
// glEnableVertexAttribArray(index); index -1
// menjadi 0xFFFFFFFF di kedua sink (tanpa cek),
// argumen lain diteruskan kata-penuh/penunjuk apa
// adanya (name/pointer null/sentinel diskrip,
// klaim tidak menderef). Index disimpan melintasi
// sink Pointer (reentransi membuktikan tidak
// di-fetch ulang). Isi seberang sink (GL sungguhan)
// tidak diklaim.
// nv_set_attrib_by_index: sama tanpa lookup;
// index int negatif menjadi unsigned besar di
// kedua sink.
// NVCompressFlush: ptr = s_tempStorage; bila
// bukan-null operator delete[](ptr) sekali;
// SESUDAH sink s_tempStorage=nullptr dan
// s_tempStorageSize=0 selalu (juga saat ptr null
// dan size berpola). Reentransi delete membuktikan
// urutan simpan: bersarang menghapus penunjuk lama
// yang sama sekali lagi sebelum luar menyimpan
// null; mutasi state di sink ditimpa simpan luar.
// Isi seberang sink (free sungguhan) tidak diklaim.
//
// TEMUAN SOURCE (terbukti, diperbaiki gelombang
// ini): rev NVCompressFlush sebelum fix hanya
// 44 byte -- store s_tempStorageSize=0 tereliminasi
// compiler (size internal tak pernah dibaca sesudah
// flush di TU-nya), jadi size lama tertinggal,
// beda dari orig 52 byte. Fix di
// L29NvFileLog.cpp: asm label nama lokal asli
// _ZL13s_tempStorage/_ZL17s_tempStorageSize (pola
// assetsFiles di berkas sama) + volatile pada size;
// sesudah fix rev 52 byte, urutan instruksi setara
// orig modulo penjadwalan prolog. Host test:
// test_lib_l30_nv_libs ALL PASS; test_lib_l29_nv_libs
// gagal assert findDataString baris 180 SEBELUM dan
// sesudah fix (pra-ada, tak terkait perubahan ini,
// diverifikasi checkout-rebuild-rerun).
//
// Bukti badan (TERAMATI disasm/dynsym/relokasi
// libGTASA.so ab39a4ce di samptest, alamat+ukuran
// sama ledger; hash terkunci 12527bfd BELUM
// TERBUKTI untuk rincian slot ini + kompilasi NDK
// clang -O2 -fPIC TU rev L30NvMisc.cpp by_name
// 96 byte / by_index 36 byte dan L29NvFileLog.cpp
// flush 52 byte sesudah fix, ketiga badan setara
// modulo penjadwalan prolog):
// - by_name orig 0x331A70: simpan x6/w5/w4/w3/w2,
//   bl PLT 0x2273B0 glGetAttribLocation (JUMP_SLOT
//   0x844A88), w1..w4/x5 dari simpanan, w24=w0,
//   bl PLT 0x22E8F0 glVertexAttribPointer
//   (JUMP_SLOT 0x848528), w0=w24, tail b PLT
//   0x21B200 glEnableVertexAttribArray (JUMP_SLOT
//   0x83E9B0). Rev: CALL26/JUMP26 sink identik,
//   urutan sama.
// - by_index orig 0x331AD0: w19=w0, bl
//   glVertexAttribPointer dengan argumen lain apa
//   adanya, w0=w19, tail b glEnableVertexAttribArray.
//   Rev identik.
// - flush orig 0x32E8D0: adrp/ldr s_tempStorage
//   0x8B8488 (simbol lokal _ZL13s_tempStorage,
//   8 byte), cbz lewati bl PLT 0x21DE60 _ZdaPv
//   (JUMP_SLOT 0x83FFE0), str xzr ke s_tempStorage,
//   str wzr ke s_tempStorageSize 0x8B8490 (lokal
//   _ZL17s_tempStorageSize, 4 byte). Rev sesudah
//   fix: simbol lokal persis nama itu, cbz/bl
//   _ZdaPv/str xzr/str wzr urutan sama. State
//   persisten kedua sisi disimpan/dipulihkan utuh
//   per case (orig base+0x8B8488/0x8B8490, rev
//   revNamedFn rev__ZL13s_tempStorage /
//   rev__ZL17s_tempStorageSize; setup gagal
//   eksplisit bila hilang atau fn orig bukan
//   base+alamat ledger persis).
// Sink GOT lain diganti perekam kedua DSO (rev
// dicoba nama rev_ + nama polos, semua slot bernama
// itu dipatch dan dipulihkan sesudah case, kode
// lain pemakai slot tidak jalan selama case; setup
// gagal eksplisit bila slot hilang di salah satu
// sisi). Perekam glGetAttribLocation membaca string
// name di penunjuk argumennya bila di buffer
// fabrikasi (bukti penerusan), selain itu NA.
// Oracle log+state persis + model-check
// hadir/absen per skrip.
//
// Semantik perekam yang memutasi dinyatakan
// eksplisit (sekali per skrip): 11
// glVertexAttribPointer pertama (by_name)
// reentransi klaim DATA1 (index luar tetap index
// lookup luar sesudah bersarang); 12
// glVertexAttribPointer pertama menimpa DATA0[0]
// (hash state berubah, Enable tak terpengaruh);
// 13 glGetAttribLocation pertama reentransi klaim
// bersarang (antrean lokasi: dalam dulu, luar
// memakai lokasinya sendiri); 21
// glVertexAttribPointer pertama (by_index)
// reentransi klaim index lain; 22
// glVertexAttribPointer pertama menimpa DATA1[0];
// 31 operator delete[] reentransi flush (penunjuk
// lama terhapus dua kali, simpan null sesudah
// sink); 32 operator delete[] menimpa
// s_tempStorage=DATA1 + size=0x1234 (simpan luar
// menimpanya null/0); 33 operator delete[]
// menimpa DATA0[0]. Jadwal/reload lain tidak
// diskrip; preset sink hanya nilai antrean lokasi
// yang diteruskan klaim apa adanya.
//
// Yang ditolak gelombang ini: traversal carplate
// SetCustomCarPlateCB 56 /
// SetCustomCarPlateAfterUpgradeCB 52 (sudah ditolak
// wave136), RemoveRefsForAtomic 16 (traversal
// Clump callback literal), DestroyVehicleAndDriver
// AndPassengers 196 (delete pVehicle + vtable
// FlagToDestroyWhenNextProcessed, mahal/dtor),
// RpClumpGtaCancelStream 124 (kandidat berikut:
// dua sink deinit + store numFrames, struct global
// perlu pemetaan offset), GetNearestDistanceOfPed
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
// wave39-136 utuh (CCheat, NVEvent/AppEventHandler/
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
// kantong wave92-136 tuntas per simbol diambil).
// Kandidat berikutnya: audit ulang sisa 1.353 ala
// wave92/111/114/117-137; RpClumpGtaCancelStream
// 124 dan DestroyVehicleAndDriverAndPassengers 196
// dinilai ulang jujur; Models tersisa 20 baris
// orkestrasi/traversal/dtor/SetEditableMaterialsCB
// 752/SetVehicleComponentFlags 384, jangan paksa.
// Simbol besar berikut tetap keluarga hindari:
// CCamera::CamControl 13048, NVEventJNIInit 8912,
// CCarCtrl::GenerateOneRandomCar 7656,
// CPlayerInfo::Process 7420, CCam::
// Process_FollowPed_SA 7152, CEscalator::Update
// 1988.
//
// Unchecked: lane di atas byte normalized (w4
// kata-penuh diteruskan orig/rev, adapter bertipe
// unsigned char), isi seberang sink tidak diklaim.
// Slot GOT di DSO terkunci 12527bfd belum teruji
// (setup gagal eksplisit bila hilang), dynamic-init
// libdtrev dineuter infra, fabrikasi di-seed per
// skrip jadi tidak bergantung padanya.
//
// Klaim file ini: 3 simbol, 3 case, `reversed`,
// dipanggil literal di body case-nya:
//   w137_nv_set_attrib_by_name  nv_set_attrib_by_name  0x331A70
//   w137_nv_set_attrib_by_index nv_set_attrib_by_index 0x331AD0
//   w137_nv_compress_flush      NVCompressFlush        0x32E8D0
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

namespace wave137 {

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
};
alignas(8) static Fixture g_fix[2];
int g_side = 0;
int g_which = 0;
void* g_claimFn[2] = {nullptr, nullptr};
// State persisten NVCompressFlush per sisi (bukan
// fabrikasi test): [0] asli base+vaddr, [1] rev
// revNamedFn.
unsigned char* g_tempStorage[2] = {nullptr, nullptr};
unsigned char* g_tempSize[2] = {nullptr, nullptr};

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
    }
    return "BADPTR";
}
std::string strAt(const void* p) {
    Fixture& F = g_fix[g_side];
    uintptr_t v = reinterpret_cast<uintptr_t>(p);
    for (int i = 0; i < 2; ++i) {
        uintptr_t base = reinterpret_cast<uintptr_t>(F.data[i]);
        if (v >= base && v < base + sizeof F.data[i]) {
            const char* s =
                reinterpret_cast<const char*>(p);
            size_t max = sizeof F.data[i] - (v - base);
            size_t n = 0;
            while (n < max && s[n]) ++n;
            return std::string(s, n);
        }
    }
    return "NA";
}

struct Preset {
    int mutateMode = 0;
    bool mutated = false;
    int locQueue[8] = {0, 0, 0, 0, 0, 0, 0, 0};
    int locIdx = 0;
};
Preset g_pre;
int g_locCount = 0, g_ptrCount = 0, g_enableCount = 0;
int g_deleteCount = 0;

void seedBase(int side) {
    Fixture& F = g_fix[side];
    for (int i = 0; i < 2; ++i)
        for (size_t j = 0; j < sizeof F.data[i]; ++j)
            F.data[i][j] = (unsigned char)(0x10 * (i + 1) + j);
}
void seedName(int side, int buf, size_t off, const char* s) {
    std::memcpy(g_fix[side].data[buf] + off, s,
                std::strlen(s) + 1);
}
void seedFlush(int side, void* ptr, int32_t size) {
    wr<void*>(g_tempStorage[side], 0, ptr);
    wr<int32_t>(g_tempSize[side], 0, size);
}
void dumpAttrib() {
    Fixture& F = g_fix[g_side];
    out("state loc=" + num(g_locCount) +
        " ptr=" + num(g_ptrCount) +
        " enable=" + num(g_enableCount) +
        " hash=" + hashBytes(F.data[0], sizeof F.data[0]) + "/" +
        hashBytes(F.data[1], sizeof F.data[1]));
}
void dumpFlush() {
    Fixture& F = g_fix[g_side];
    out("state delete=" + num(g_deleteCount) +
        " storage=" +
        tagPtr(rd<void*>(g_tempStorage[g_side], 0)) +
        " size=" + num(rd<int32_t>(g_tempSize[g_side], 0)) +
        " hash=" + hashBytes(F.data[0], sizeof F.data[0]) + "/" +
        hashBytes(F.data[1], sizeof F.data[1]));
}

// ---------------------------------------------------------- perekam
// Mutasi perekam eksplisit per mode (sekali):
// 11 Pointer pertama (by_name): reentransi klaim
//    DATA1 program 9 loc antrean berikut
// 12 Pointer pertama (by_name): DATA0[0]=0xEE
// 13 GetAttribLocation pertama: reentransi klaim
//    bersarang DATA1
// 21 Pointer pertama (by_index): reentransi klaim
//    index 7
// 22 Pointer pertama (by_index): DATA1[0]=0xEE
// 31 delete[]: reentransi flush
// 32 delete[]: storage=DATA1, size=0x1234
// 33 delete[]: DATA0[0]=0xEE
void maybeMutate(int atMode) {
    if (g_pre.mutated || g_pre.mutateMode != atMode) return;
    g_pre.mutated = true;
    Fixture& F = g_fix[g_side];
    out("mutasi(mode=" + num(atMode) + ")");
    if (atMode == 11 || atMode == 13) {
        seedName(g_side, 1, 0, "aNested");
        reinterpret_cast<void (*)(uint32_t, const char*, int,
                                  uint32_t, unsigned char, int,
                                  void*)>(g_claimFn[g_side])(
            9, reinterpret_cast<const char*>(F.data[1]), 2,
            0x1406, 0, 8, F.data[1] + 16);
        out("reentransi-kembali");
    } else if (atMode == 12 || atMode == 33) {
        F.data[0][0] = 0xEE;
    } else if (atMode == 21) {
        reinterpret_cast<void (*)(int, int, uint32_t,
                                  unsigned char, int, void*)>(
            g_claimFn[g_side])(7, 1, 0x1406, 1, 4,
                               F.data[0] + 8);
        out("reentransi-kembali");
    } else if (atMode == 22) {
        F.data[1][0] = 0xEE;
    } else if (atMode == 31) {
        reinterpret_cast<void (*)()>(g_claimFn[g_side])();
        out("reentransi-kembali");
    } else if (atMode == 32) {
        seedFlush(g_side, F.data[1], 0x1234);
    }
}
int rec_GetAttribLocation(uint32_t program, const char* name) {
    ++g_locCount;
    int v = g_pre.locIdx < 8 ? g_pre.locQueue[g_pre.locIdx++] : 0;
    out("glGetAttribLocation[sink](program=0x" + hex32(program) +
        ",name=" + tagPtr(name) + ",str=" + strAt(name) +
        ")->" + num(v));
    maybeMutate(13);
    return v;
}
void rec_VertexAttribPointer(uint32_t index, int size,
                             uint32_t type,
                             unsigned char normalized, int stride,
                             const void* pointer) {
    ++g_ptrCount;
    out("glVertexAttribPointer[sink](index=0x" + hex32(index) +
        ",size=" + num(size) + ",type=0x" + hex32(type) +
        ",norm=" + hex8(normalized) +
        ",stride=" + num(stride) +
        ",pointer=" + tagPtr(pointer) + ")");
    maybeMutate(11);
    maybeMutate(12);
    maybeMutate(21);
    maybeMutate(22);
}
void rec_EnableVertexAttribArray(uint32_t index) {
    ++g_enableCount;
    out("glEnableVertexAttribArray[sink](index=0x" +
        hex32(index) + ")");
}
void rec_DeleteArray(void* p) {
    ++g_deleteCount;
    out("operator delete[][sink](ptr=" + tagPtr(p) + ")");
    maybeMutate(31);
    maybeMutate(32);
    maybeMutate(33);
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
    // State persisten NVCompressFlush disimpan/dipulihkan.
    unsigned char savedStorage[2][8];
    unsigned char savedSize[2][4];
    bool saved = false;
    ~Sides() {
        for (auto& p : patches) p.restore();
        if (saved) {
            for (int i = 0; i < 2; ++i) {
                std::memcpy(g_tempStorage[i], savedStorage[i], 8);
                std::memcpy(g_tempSize[i], savedSize[i], 4);
            }
        }
    }
};

bool setup(dt::Ctx& c, Sides& s, void* fn[2], int which) {
    g_which = which;
    const char* mangled =
        which == 0 ? "_Z21nv_set_attrib_by_namejPKcijhiPv"
                   : which == 1
                         ? "_Z22nv_set_attrib_by_indexiijhiPv"
                         : "_Z15NVCompressFlushv";
    const uintptr_t ledgerAddr =
        which == 0 ? 0x331A70u : which == 1 ? 0x331AD0u : 0x32E8D0u;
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
                    ? "w137 orig nv_set_attrib_by_name alamat ledger"
                    : which == 1
                          ? "w137 orig nv_set_attrib_by_index alamat "
                            "ledger"
                          : "w137 orig NVCompressFlush alamat ledger");
    if (!ok) return false;
    if (which == 2) {
        g_tempStorage[0] =
            reinterpret_cast<unsigned char*>(base + 0x8B8488);
        g_tempSize[0] =
            reinterpret_cast<unsigned char*>(base + 0x8B8490);
        g_tempStorage[1] = static_cast<unsigned char*>(
            c.revNamedFn("rev__ZL13s_tempStorage"));
        g_tempSize[1] = static_cast<unsigned char*>(
            c.revNamedFn("rev__ZL17s_tempStorageSize"));
        ok = g_tempStorage[1] && g_tempSize[1];
        c.check(ok, "w137 state rev s_tempStorage/Size");
        if (!ok) return false;
        for (int i = 0; i < 2; ++i) {
            std::memcpy(s.savedStorage[i], g_tempStorage[i], 8);
            std::memcpy(s.savedSize[i], g_tempSize[i], 4);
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
        patchBoth("glGetAttribLocation",
                  reinterpret_cast<void*>(&rec_GetAttribLocation),
                  "w137 slot GOT glGetAttribLocation");
    }
    if (which != 2) {
        patchBoth("glVertexAttribPointer",
                  reinterpret_cast<void*>(&rec_VertexAttribPointer),
                  "w137 slot GOT glVertexAttribPointer");
        patchBoth("glEnableVertexAttribArray",
                  reinterpret_cast<void*>(
                      &rec_EnableVertexAttribArray),
                  "w137 slot GOT glEnableVertexAttribArray");
    } else {
        patchBoth("_ZdaPv",
                  reinterpret_cast<void*>(&rec_DeleteArray),
                  "w137 slot GOT operator delete[]");
    }
    c.check(ok, which == 0 ? "w137 GOT patch by_name"
                           : which == 1 ? "w137 GOT patch by_index"
                                        : "w137 GOT patch flush");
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
        g_locCount = g_ptrCount = g_enableCount = 0;
        g_deleteCount = 0;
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

void runByName(dt::Ctx& c, void* fn[2]) {
    auto call = [&](int side, uint32_t program, const char* name,
                    int size, uint32_t type, unsigned char norm,
                    int stride, void* pointer) {
        reinterpret_cast<void (*)(uint32_t, const char*, int,
                                  uint32_t, unsigned char, int,
                                  void*)>(fn[side])(
            program, name, size, type, norm, stride, pointer);
        out("kembali");
        dumpAttrib();
    };
    // Dasar: lokasi lookup diteruskan ke kedua sink.
    script(c,
           {"glGetAttribLocation[sink](program=0x00000007,"
            "name=DATA0+0,str=aPos)->5",
            "glVertexAttribPointer[sink](index=0x00000005,size=3,"
            "type=0x00001406,norm=01,stride=12,pointer=DATA1+4)",
            "glEnableVertexAttribArray[sink](index=0x00000005)",
            "state loc=1 ptr=1 enable=1"},
           {"BADPTR"}, "w137 by_name dasar", [&](int side) {
               Fixture& F = g_fix[side];
               seedName(side, 0, 0, "aPos");
               g_pre.locQueue[0] = 5;
               call(side, 7,
                    reinterpret_cast<const char*>(F.data[0]), 3,
                    0x1406, 1, 12, F.data[1] + 4);
           });
    // Lokasi -1: 0xFFFFFFFF di kedua sink, tanpa cek;
    // name/pointer null diteruskan apa adanya.
    script(c,
           {"name=null,str=NA)->-1",
            "glVertexAttribPointer[sink](index=0xffffffff,size=0,"
            "type=0x00000000,norm=00,stride=0,pointer=null)",
            "glEnableVertexAttribArray[sink](index=0xffffffff)"},
           {"BADPTR"}, "w137 by_name lokasi minus satu",
           [&](int side) {
               g_pre.locQueue[0] = -1;
               call(side, 0, nullptr, 0, 0, 0, 0, nullptr);
           });
    // Lokasi ekstrem + argumen kata-penuh/byte penuh.
    script(c,
           {"index=0x00000000", "index=0x7fffffff",
            "index=0x80000000", "index=0x00003039",
            "program=0xffffffff", "name=SENTINEL+3,str=NA",
            "size=-3", "type=0xffffffff", "norm=ff",
            "stride=-16", "pointer=SENTINEL+0",
            "state loc=4 ptr=4 enable=4"},
           {"BADPTR"}, "w137 by_name ekstrem", [&](int side) {
               Fixture& F = g_fix[side];
               seedName(side, 0, 10, "aUV");
               g_pre.locQueue[0] = 0;
               g_pre.locQueue[1] = 0x7FFFFFFF;
               g_pre.locQueue[2] = INT32_MIN;
               g_pre.locQueue[3] = 12345;
               call(side, 0xFFFFFFFFu,
                    reinterpret_cast<const char*>(uintptr_t(0x1003)),
                    -3, 0xFFFFFFFFu, 0xFF, -16,
                    reinterpret_cast<void*>(uintptr_t(0x1000)));
               call(side, 1,
                    reinterpret_cast<const char*>(F.data[0] + 10),
                    4, 0x1401, 0x80, 0, F.data[0]);
               call(side, 2,
                    reinterpret_cast<const char*>(F.data[0] + 10),
                    1, 0x1406, 0, 4, nullptr);
               call(side, 3, "", 2, 0x1406, 1, 8, F.data[1]);
           });
    // Reentransi Pointer: bersarang tuntas, Enable
    // luar tetap index lookup luar (5), bukan dalam.
    script(c,
           {"mutasi(mode=11)", "str=aNested)->6",
            "reentransi-kembali",
            "glEnableVertexAttribArray[sink](index=0x00000005)",
            "state loc=2 ptr=2 enable=2"},
           {"BADPTR"}, "w137 by_name reentransi pointer",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedName(side, 0, 0, "aPos");
               g_pre.mutateMode = 11;
               g_pre.locQueue[0] = 5;
               g_pre.locQueue[1] = 6;
               call(side, 7,
                    reinterpret_cast<const char*>(F.data[0]), 3,
                    0x1406, 1, 12, F.data[1] + 4);
           });
    // Mutasi name di Pointer: hash berubah, Enable
    // tak terpengaruh.
    script(c, {"mutasi(mode=12)", "state loc=1 ptr=1 enable=1"},
           {"BADPTR"}, "w137 by_name mutasi name",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedName(side, 0, 0, "aPos");
               g_pre.mutateMode = 12;
               g_pre.locQueue[0] = 5;
               call(side, 7,
                    reinterpret_cast<const char*>(F.data[0]), 3,
                    0x1406, 1, 12, F.data[1] + 4);
           });
    // Reentransi GetAttribLocation: lokasi luar (5)
    // diambil perekam sebelum bersarang (6), luar
    // tetap memakai 5 sesudah bersarang kembali.
    script(c,
           {"mutasi(mode=13)", "str=aNested)->6",
            "reentransi-kembali", "str=aPos)->5",
            "glEnableVertexAttribArray[sink](index=0x00000005)",
            "state loc=2 ptr=2 enable=2"},
           {"BADPTR"}, "w137 by_name reentransi lookup",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedName(side, 0, 0, "aPos");
               g_pre.mutateMode = 13;
               g_pre.locQueue[0] = 5;
               g_pre.locQueue[1] = 6;
               call(side, 7,
                    reinterpret_cast<const char*>(F.data[0]), 3,
                    0x1406, 1, 12, F.data[1] + 4);
           });
}

void runByIndex(dt::Ctx& c, void* fn[2]) {
    auto call = [&](int side, int index, int size, uint32_t type,
                    unsigned char norm, int stride, void* pointer) {
        reinterpret_cast<void (*)(int, int, uint32_t,
                                  unsigned char, int, void*)>(
            fn[side])(index, size, type, norm, stride, pointer);
        out("kembali");
        dumpAttrib();
    };
    // Dasar.
    script(c,
           {"glVertexAttribPointer[sink](index=0x00000002,size=3,"
            "type=0x00001406,norm=01,stride=12,pointer=DATA1+4)",
            "glEnableVertexAttribArray[sink](index=0x00000002)",
            "state loc=0 ptr=1 enable=1"},
           {"BADPTR", "glGetAttribLocation[sink]"},
           "w137 by_index dasar", [&](int side) {
               Fixture& F = g_fix[side];
               call(side, 2, 3, 0x1406, 1, 12, F.data[1] + 4);
           });
    // Index negatif/ekstrem menjadi unsigned besar.
    script(c,
           {"index=0xffffffff", "index=0x80000000",
            "index=0x00000000", "index=0x7fffffff", "size=-3",
            "type=0xffffffff", "norm=ff", "stride=-16",
            "pointer=null", "pointer=SENTINEL+0",
            "state loc=0 ptr=4 enable=4"},
           {"BADPTR", "glGetAttribLocation[sink]"},
           "w137 by_index ekstrem", [&](int side) {
               Fixture& F = g_fix[side];
               call(side, -1, -3, 0xFFFFFFFFu, 0xFF, -16, nullptr);
               call(side, INT32_MIN, 0, 0, 0, 0,
                    reinterpret_cast<void*>(uintptr_t(0x1000)));
               call(side, 0, 4, 0x1401, 0x80, 0, F.data[0]);
               call(side, 0x7FFFFFFF, 1, 0x1406, 1, 4,
                    F.data[1] + 63);
           });
    // Reentransi Pointer: Enable luar tetap index 2.
    script(c,
           {"mutasi(mode=21)", "index=0x00000007",
            "reentransi-kembali",
            "glEnableVertexAttribArray[sink](index=0x00000002)",
            "state loc=0 ptr=2 enable=2"},
           {"BADPTR"}, "w137 by_index reentransi pointer",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.mutateMode = 21;
               call(side, 2, 3, 0x1406, 1, 12, F.data[1] + 4);
           });
    // Mutasi buffer pointer di sink.
    script(c, {"mutasi(mode=22)", "state loc=0 ptr=1 enable=1"},
           {"BADPTR"}, "w137 by_index mutasi buffer",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.mutateMode = 22;
               call(side, 2, 3, 0x1406, 1, 12, F.data[1]);
           });
}

void runFlush(dt::Ctx& c, void* fn[2]) {
    auto call = [&](int side) {
        reinterpret_cast<void (*)()>(fn[side])();
        out("kembali");
        dumpFlush();
    };
    // Dasar: delete sekali, storage/size dinolkan.
    script(c,
           {"operator delete[][sink](ptr=DATA0+0)",
            "state delete=1 storage=null size=0"},
           {"BADPTR"}, "w137 flush dasar", [&](int side) {
               Fixture& F = g_fix[side];
               seedFlush(side, F.data[0], 4096);
               call(side);
           });
    // Storage null: nol sink, size tetap dinolkan.
    script(c, {"state delete=0 storage=null size=0"},
           {"BADPTR", "operator delete[][sink]"},
           "w137 flush null size berpola", [&](int side) {
               seedFlush(side, nullptr, 777);
               call(side);
               seedFlush(side, nullptr, 0);
               call(side);
               seedFlush(side, nullptr, -1);
               call(side);
           });
    // Penunjuk sentinel/offset + size ekstrem.
    script(c,
           {"operator delete[][sink](ptr=SENTINEL+0)",
            "operator delete[][sink](ptr=DATA1+8)",
            "state delete=2 storage=null size=0"},
           {"BADPTR"}, "w137 flush sentinel offset",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedFlush(side,
                         reinterpret_cast<void*>(uintptr_t(0x1000)),
                         -5);
               call(side);
               seedFlush(side, F.data[1] + 8, 0x7FFFFFFF);
               call(side);
           });
    // Flush ganda + reuse sesudah seed ulang.
    script(c,
           {"state delete=1 storage=null size=0",
            "state delete=2 storage=null size=0"},
           {"BADPTR"}, "w137 flush ganda reuse", [&](int side) {
               Fixture& F = g_fix[side];
               seedFlush(side, F.data[0], 16);
               call(side);
               call(side);
               seedFlush(side, F.data[1], 32);
               call(side);
           });
    // Reentransi delete: penunjuk lama terhapus dua
    // kali (simpan null sesudah sink).
    script(c,
           {"mutasi(mode=31)", "reentransi-kembali",
            "state delete=2 storage=null size=0"},
           {"BADPTR"}, "w137 flush reentransi delete",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.mutateMode = 31;
               seedFlush(side, F.data[0], 64);
               call(side);
           });
    // Mutasi state di delete ditimpa simpan luar.
    script(c,
           {"mutasi(mode=32)",
            "state delete=1 storage=null size=0"},
           {"BADPTR", "storage=DATA1", "size=4660"},
           "w137 flush mutasi state ditimpa", [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.mutateMode = 32;
               seedFlush(side, F.data[0], 64);
               call(side);
           });
    // Mutasi buffer di delete.
    script(c,
           {"mutasi(mode=33)",
            "state delete=1 storage=null size=0"},
           {"BADPTR"}, "w137 flush mutasi buffer",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.mutateMode = 33;
               seedFlush(side, F.data[0], 64);
               call(side);
           });
}

} // namespace wave137

// ------------------------------------------------------------- case
DT_TEST(wave137, w137_nv_set_attrib_by_name,
        "_Z21nv_set_attrib_by_namejPKcijhiPv") {
    using namespace wave137;
    Sides sides;
    void* fn[2];
    if (!setup(c, sides, fn, 0)) return;
    runByName(c, fn);
}
DT_TEST(wave137, w137_nv_set_attrib_by_index,
        "_Z22nv_set_attrib_by_indexiijhiPv") {
    using namespace wave137;
    Sides sides;
    void* fn[2];
    if (!setup(c, sides, fn, 1)) return;
    runByIndex(c, fn);
}
DT_TEST(wave137, w137_nv_compress_flush, "_Z15NVCompressFlushv") {
    using namespace wave137;
    Sides sides;
    void* fn[2];
    if (!setup(c, sides, fn, 2)) return;
    runFlush(c, fn);
}
