// Differential A/B wave 146: audit ulang sisa
// sesudah wave145 menilai ulang kantong
// blanket-label/saudara TU/fungsi bebas/callback
// literal dan jujur -- HDTermDestination (52,
// callback literal dest.term_destination, TU
// asal jpeg/jpeg.cpp, rev source/library/jpeg/
// L07Jpeg.cpp) = 1 simbol, 52 byte, 1 badan,
// 1 case. HEAD 599aa1e (wave145), verified
// 12.636/18.265 (69,18%), cases 15.327.
//
// Audit (ledger + regex DT_TEST gen_includes.py,
// klaim qualified mangled@alamat per baris, +
// status-overrides.csv saat file ini ditulis):
// sisa belum-terklaim 1.337 baris / 1.313 nama
// unik / 890.716 byte, semuanya `reversed`;
// sesudah file ini 1.336 / 1.312 / 890.664,
// cases 15.327 -> 15.328. Rekonsiliasi: klaim
// DT_TEST menutup 16.928 baris (12.636 verified
// + 4.292 reversed menunggu lulus perangkat);
// sesudah file ini 16.929 (12.636 + 4.293).
// Case tak-terlihat regex (string-concatenation
// tanpa koma, temuan wave139) diperiksa ulang:
// hanya 4 case (jpeg_huffman_dct_helpers,
// wanted_crimes, generic_matrix_blend,
// w77_nv_texture); simbolnya yang masih belum
// terklaim regex hanya jpeg_fdct_float 444,
// jpeg_make_c_derived_tbl 644, dan
// NvCreateTextureFromHHDDSImage 432 -- tidak ada
// yang diklaim gelombang ini, dan simbol di
// bawah tidak ada di case tak-terlihat mana pun.
// Simbol tepat 1 baris ledger.
//
// Kenapa jujur, bukan gate/orkestrasi murni atau
// keluarga hindari: dipanggil literal langsung
// dan seluruh badan teramati persis di sink
// perekam GOT kedua DSO + fabrikasi cinfo/dest
// per sisi + global jpegBuffer/jpegFileHandle
// di-seed in-place per sisi. Bukan controller/
// wrapper jpeg: badan bukan orkestrasi kompresi,
// hanya callback term_destination literal
// (orig JPegCompressScreenToFile 0x573E9C memuat
// GOT 0x84C1E8 GLOB_DAT -> 0x573E68 dan
// menyimpannya di dest+0x20; rev L07Jpeg.cpp
// dest.term_destination = HDTermDestination;
// saudara BufferTermDestination sudah diklaim
// wave29). Isi badan: datacount = (int32)
// (dest->next_output_byte - jpegBuffer) dengan
// truncasi pointer 32-bit (quirk: offset
// >= 2^32 membungkus, offset 0x100000001 jadi
// datacount 1); datacount < 1 -> kembali tanpa
// sink; selain itu tail-call CFileMgr::Write(
// jpegFileHandle, jpegBuffer, datacount), hasil
// Write tidak dibaca badan (void). Field dest
// lain (free_in_buffer, tiga slot callback) dan
// byte cinfo selain dest tidak disentuh badan
// (sentinel + hash fabrikasi di oracle). Beda
// dari HDEmptyOutputBuffer/HDFillInputBuffer
// yang ditolak wave145: di sini len hasil
// hitungan pointer diskrip kecil/batas persis,
// bukan transfer buffer penuh 0x32000; perekam
// hanya membaca prefiks min(len,0x400) dari
// jpegBuffer ter-seed dan mencatat len persis,
// isi seberang sink (CFileMgr::Write sungguhan)
// tidak diklaim. Tanpa cek null cinfo/dest
// (quirk: crash, tidak diskrip). next_output_
// byte absolut/null tidak diskrip: datacount-nya
// bergantung low32 alamat jpegBuffer yang beda
// antar sisi/ASLR (asimetri dinyatakan); semua
// skrip memakai offset relatif ke jpegBuffer
// sisi masing-masing, jadi datacount persis
// sama di kedua sisi termasuk wilayah bungkus.
//
// Bukti badan (TERAMATI disasm/dynsym/relokasi
// libGTASA.so ab39a4ce di samptest, alamat+
// ukuran sama ledger; hash terkunci 12527bfd
// BELUM TERBUKTI untuk rincian slot ini +
// kompilasi NDK clang -O2 -fPIC TU rev
// L07Jpeg.cpp: badan 0x34 byte, identik):
// orig 0x573E68: ldr x8,[x0,#0x28] (dest), adrp/
// add x9=0xC55BA8 (jpegBuffer), ldr w8,[x8]
// (low32 next_output_byte), sub w2,w8,w9,
// cmp w2,#1, b.lt ret; ldr x0,[0xC87BB0]
// (jpegFileHandle), x1=0xC55BA8, b PLT
// CFileMgr::Write (JUMP_SLOT 0x83FB38,
// _ZN8CFileMgr5WriteEyPci). Rev urutan instruksi
// sama persis modulo relokasi .bss (jpegBuffer
// _ZL10jpegBuffer, jpegFileHandle
// _ZL14jpegFileHandle, keduanya definisi
// tunggal di source) dan nama sink rev
// _ZN8CFileMgr5WriteEmPci (uint64 = unsigned
// long di deklarasi L07Jpeg.h vs unsigned long
// long orig; kedua nama dicoba di kedua DSO).
// Tanpa divergensi terbukti, tanpa fix source.
// Sink GOT diganti perekam kedua DSO (rev dicoba
// nama rev_ + nama polos, semua slot bernama itu
// dipatch dan dipulihkan sesudah case, kode lain
// pemakai slot tidak jalan selama case; kode
// test sendiri tidak memakai CFileMgr::Write
// selama case; setup gagal eksplisit bila slot/
// global rev hilang atau fn orig bukan
// base+alamat ledger persis). Global orig
// di-seed in-place base+0xC55BA8 (prefiks
// 0x400 dari jpegBuffer 0x32000) dan
// base+0xC87BB0 (handle), rev via revNamedFn
// rev__ZL10jpegBuffer / rev__ZL14jpegFileHandle
// (preseden wave143); prefiks + handle disimpan
// dan dipulihkan utuh sesudah case. Asimetri
// dinyatakan: alamat storage global + fabrikasi
// cinfo/dest berbeda antar sisi secara inheren,
// perekam hanya mencatat tag JPEG-BUF + handle/
// len/prefiks persis. Oracle log+state persis +
// model-check hadir/absen per skrip. Preset
// hasil Write antrean per skrip, ditangkap
// perekam saat masuk sebelum mutasi (hasil luar
// tidak digeser panggilan bersarang; hasil itu
// sendiri tidak dibaca badan).
//
// Semantik perekam yang memutasi dinyatakan
// eksplisit (sekali per skrip, semua di Write
// pertama, panggilan kedua memakai fabrikasi
// yang sama tanpa seed ulang): 11 handle global
// diganti (panggilan kedua menulis handle baru);
// 12 dest->next_output_byte diganti ke
// jpegBuffer+7 (len kedua 7); 13 byte awal
// jpegBuffer diganti "MUT!" (prefiks kedua
// berubah); 15 cinfo->dest ditukar ke dest
// nested offset 9 (len kedua 9); 14 reentransi
// klaim di Write pertama (bersarang offset 3
// penuh sebelum Write luar kembali, preset luar
// yang ditangkap saat masuk tetap). Jadwal/
// reload lain tidak diskrip.
//
// Yang ditolak gelombang ini:
// HDSkipInputData 16 (forwarding gate Seek +
// handle global), HDEmptyOutputBuffer 100 /
// HDFillInputBuffer 104 (callback jpeg +
// handle global + transfer buffer 0x32000,
// ditolak wave145; dinilai ulang sesudah
// gelombang ini dengan alasan perekam prefiks),
// JPegCompressScreenToFile 120 / ToBuffer 128
// (direct-bl JPegCompressScreen se-TU),
// JPegDecompressToVramFromBuffer 164 (direct-bl
// JPegDecompressToRaster + memcpy 0x32000 +
// global FrontEndMenuManager), PluginAttach 184
// (rantai orkestrasi 16 PluginAttach),
// DoGameRestart 240 / DoGameState 800
// (orkestrasi GameState), load_file 320 (nv
// libs + alokasi + AAsset/ftell), CEntity::Add
// 76 (gate direct-bl GetBoundRect/Add(rect)
// se-TU), C3dMarkers::PlaceMarkerSet 72 (gate
// direct-bl PlaceMarker se-TU), Interior_c::
// Furnish 64 (dispatch direct-bl) / Exit 84
// (direct-bl Unfurnish), TheGame 48 /
// Render2dStuffAfterFade 52 / RenderMenus 68 /
// InitialiseGame 68 / DoRWStuffEndOfFrame 72
// (orkestrasi Main), CWeapon::InitialiseWeapons
// 60 / ShutdownWeapons 44 / UpdateWeapons 28
// (orkestrasi sink), CEntity::SetModelIndex 52
// (gate direct-bl), RxRenderStateVectorGet
// DefaultRenderStateVector 104 (gate p2core/
// RwRenderState), _rwGLHandleBlend 248
// (RwRenderState), ClumpCollisionStreamRead 272
// (ColStore + alokasi CColModel + scratchpad),
// android_sigaction 124 (NVEvent + tabel
// callback old_sa), ES2RQShaderBinding::Setup
// 44 / RenderQueue::Kill 132 (RQ), VerifyContext
// 164 / ReleaseContext 292 (OpenAL),
// CShadows::SetRenderModeForShadowType 148
// (dispatch render-state murni, ditolak wave145
// tanpa alasan baru), SetTargetCoords 156
// (EmuRenderTarget + gradeBlur, ditolak wave145
// tanpa alasan baru), ClumpAtomicGtaStreamRead
// 268 (8 sink stream, ditolak wave145 tanpa
// alasan baru), CDecisionMakerTypes::
// LoadEventIndices 288 (sink file + sscanf tanpa
// cek batas, ditolak wave144 tanpa alasan baru),
// WorldSectorRender 304 (traversal callback,
// ditolak wave144 tanpa alasan baru),
// HeapFreeBlocksNewEntry 220 (p2core),
// MOB_ConfigValueStr_KeyStr 200 (OpenAL),
// CreateCarColourTexture 248 (CFileLoader),
// saudara SetCustomCarPlateCB 56 +
// AfterUpgradeCB 52 (traversal murni, ditolak
// wave127), CObject::CObject C1/C2 64 (gate:
// base ctor PLT + direct-bl Init), CHud::
// Initialise 244 / RenderEffects 236 /
// Render2dStuff 296 / FrontendIdle 304
// (orkestrasi sink murni), CPedStats::
// Initialise 144 (direct-bl LoadPedStats/
// LoadDefaultDecisionMaker), FurnitureManager
// _c::Init 184 (loop pool + direct-bl
// LoadFurniture), _CalcDistanceSqrToEntity 184
// (PlantMgr, wave138), GetNearestDistanceOf
// PedSphere 204 (Camera), openglDefaultAtomic
// ReinstanceCB 64 / pipeline init 80/88 /
// DrawStored 116 (pipeline), InitializeShader
// Closet 64 (ImplShader), RemoveRefsForAtomic
// 16 / GetGTA3ImgSize 12 (forwarding gate),
// jpeg_fdct_float 444 / jpeg_make_c_derived_tbl
// 644 (saudara case tak-terlihat, mahal),
// NvCreateTextureFromHHDDSImage 432 (mahal),
// Models tersisa 20 baris jangan paksa, kantong
// kecil sisa (gate/skeleton/dtor D0 4-112 byte,
// CCheat 8-byte, Rs* stub, RenderQueue/
// CFileLoader/Interior SetupPeds-UpdatePeds 132
// direct-bl), dan sisa daftar hindari
// wave39-145 utuh (CCheat, NVEvent/
// AppEventHandler/RsEventHandler, RwIm2D/CFont,
// jpeg controller/wrapper selain callback
// literal ini, deflate/trees, png_image,
// mpg123, OpenAL/OAL, NvAPKInit/Size/Close,
// RQ draw/texture-target-shader/rqInit/
// SwapBuffers, CdStream/CStreaming sebagai
// klaim, EmuRenderTarget/barstate/ImplShader/
// EmuShader/ES2Shader, InteriorShop/BreakObject/
// clouds/fluff, Rs*/skeleton, baintogl/basprigl,
// RQES2Texture/Shader, CGlass/C3dMarkers/
// CMirrors, im3dpipe, callback traversal
// Clump/Ped/Models, CustomBuilding gate,
// RwRenderState, OpenGLLights, CShadowCamera
// D1/D2, TextureDatabaseRuntime/Entry, PlantMgr/
// PostEffects/WaterLevel, CFileLoader,
// CAEAudioHardware, p2core, MP3Bank, AEStream,
// ColStore/IplStore, Shopping, D0
// deleting-dtor, CRope/CRopes, CCollision sisa,
// CAEPedSpeech, Interior_c/Group, CPlayerInfo,
// Fire/Projectile/Coronas/InteriorOffice, Main/
// Entity/Renderer/World selain utilitas bebas,
// Roadsign/MobileMenu, nested Init/Fx Init,
// loader Init_overlay, sisa besar
// CObject/CCarCtrl/CCamera/CCam/
// CVehicleModelInfo/Models/Vehicle/Audio/Radio,
// LoadPathSplines, CWeapon/CShadows/CPhysical/
// CAEVehicleAudioEntity mahal, CopyObjectsCB,
// CMemoryMgr::InternalRealloc, CGridRef::Init,
// CPad::UpdatePads/Update, TexelToColor8888,
// SecuromStateDisplay, DoGameState, AND_System
// Initialize, CAEStreamingChannel, CAESound
// Manager::Service, nvGetSystemCapabilities,
// MenuScreen, CPlayerSkin, CAEStreamThread,
// TextureDatabaseEntry, CPlantColEntEntry,
// C3dMarker selain DeleteMarkerObject wave141,
// DrawBorderAroundTexture/GetShadowRwTexture,
// StalacAlloc/textureCompare, CSpecialFX::Render/
// Render2DFXs, CCoronas reflections, CUserDisplay::
// Process, CTempColModels::Shutdown,
// HandleSwimWake, FlowScreen::OnBack, CFileMgr::
// CloseFile gate, CAEStaticChannel::SetAudioBuffer,
// IsOnScreen, CGrassRenderer::FlushTriPlantBuffer
// gate, DrawTriPlants, ES2BindActiveTextures,
// customCarPipelineSetupAtomicCB, IdleThread/
// Render_BeforeClouds, RxHeapGetGlobalHeap,
// RwRasterSetKeepCPU, ResetBlend/InvalidateRState,
// PerformanceWarning, Breakable*, HasLoadTask/
// AddLoaderTask, RenderStuffInBuffer/CPlaneTrails::
// Render, CSkidmarks::Shutdown, SurfaceInfos_c::
// Init, Fx_c::Init, GetModelFromName,
// CCollisionPlugin::SetModelInfo,
// CCustomBuildingRenderer gate, emu_Shutdown,
// RQ_CheckError/OS_DebugBreak,
// pluginSpecMatStreamReadCB, CreateCustomOpenGL
// ObjPipe, RemoveEscalatorsForEntity,
// _rwRenderPipelineOpen/Close, gate/skeleton/
// orkestrasi murni, dtor/ctor keluarga hindari,
// kantong wave92-145 tuntas per simbol diambil).
// Kandidat berikutnya: audit ulang sisa 1.336
// ala wave92/111/114/117-146;
// HDEmptyOutputBuffer 100 / HDFillInputBuffer
// 104 dinilai ulang per sink/state (alasan
// perekam prefiks gelombang ini vs transfer
// 0x32000), SetRenderModeForShadowType 148 /
// SetTargetCoords 156 / ClumpAtomicGtaStreamRead
// 268 tetap ditolak tanpa alasan baru,
// LoadEventIndices 288 / WorldSectorRender 304
// tetap ditolak tanpa alasan baru,
// jpeg_fdct_float 444 + jpeg_make_c_derived_tbl
// 644 + NvCreateTextureFromHHDDSImage 432 tetap
// kandidat mahal case tak-terlihat, Models
// tersisa 20 baris jangan paksa. Simbol besar
// berikut tetap keluarga hindari: CCamera::
// CamControl 13048, NVEventJNIInit 8912,
// CCarCtrl::GenerateOneRandomCar 7656,
// CPlayerInfo::Process 7420, CCam::
// Process_FollowPed_SA 7152, CEscalator::Update
// 1988.
//
// Unchecked: cinfo/dest null (orig+rev sama-sama
// crash -- tidak diskrip), next_output_byte
// absolut/null (datacount bergantung low32
// alamat jpegBuffer per sisi -- tidak diskrip),
// isi jpegBuffer di luar prefiks ter-seed 0x400
// dan isi seberang sink tidak diklaim (perekam
// membatasi bacaan prefiks), slot GOT/global
// rev di DSO terkunci 12527bfd belum teruji
// (setup gagal eksplisit bila hilang),
// dynamic-init libdtrev dineuter infra,
// fabrikasi di-seed per skrip jadi tidak
// bergantung padanya.
//
// Klaim file ini: 1 simbol, 1 case, `reversed`,
// dipanggil literal di body case-nya:
//   w146_hd_term_destination
//     _Z17HDTermDestinationP20jpeg_compress_struct
//     0x573E68
//
// BELUM TERBUKTI: file ini belum dijalankan di
// perangkat (ADB offline saat ditulis); verified
// tidak naik karena file ini ditulis. Integrator:
// regen cases.inc/ledger.inc lewat
// device-test/tools/gen_includes.py; case yang
// lulus menaikkan tepat simbol daftarnya.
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

namespace wave146 {

constexpr size_t kCinfoSize = 0x100;
constexpr size_t kDestSize = 0x40;
constexpr size_t kSeedSize = 0x400;
constexpr size_t kDestOff = 0x28; // cinfo->dest
constexpr uint64_t kHandleDefault = 0x1122334455667788ull;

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
std::string escapeBytes(const unsigned char* p, size_t n) {
    std::string s = "\"";
    for (size_t i = 0; i < n; ++i) {
        unsigned char ch = p[i];
        if (ch == '\n') s += "\\n";
        else if (ch == '\r') s += "\\r";
        else if (ch == '\t') s += "\\t";
        else if (ch == '"') s += "\\\"";
        else if (ch == '\\') s += "\\\\";
        else if (ch >= 0x20 && ch <= 0x7E) s += (char)ch;
        else {
            char buf[8];
            std::snprintf(buf, sizeof buf, "\\x%02x", ch);
            s += buf;
        }
    }
    return s + "\"";
}
std::string hashBytes(const unsigned char* p, size_t n) {
    uint64_t h = 1469598103934665603ull;
    for (size_t i = 0; i < n; ++i) {
        h ^= p[i];
        h *= 1099511628211ull;
    }
    return hex64(h);
}

alignas(8) static unsigned char g_cinfo[2][kCinfoSize];
alignas(8) static unsigned char g_dest[2][kDestSize];
alignas(8) static unsigned char g_cinfoNested[kCinfoSize];
alignas(8) static unsigned char g_destNested[kDestSize];
unsigned char* g_buf[2] = {nullptr, nullptr};
uint64_t* g_handle[2] = {nullptr, nullptr};
int g_side = 0;
void* g_claimFn[2] = {nullptr, nullptr};
unsigned char* g_curCinfo = nullptr;
unsigned char* g_curDest = nullptr;

struct Preset {
    // Antrean hasil CFileMgr::Write (int32, tidak
    // dibaca badan; dicatat perekam saja).
    std::vector<int32_t> writeQueue;
    size_t writeIdx = 0;
    int mutateMode = 0;
    bool mutated = false;
};
Preset g_pre;
int g_writeCount = 0;

void seedBuffer(int side) {
    for (size_t i = 0; i < kSeedSize; ++i)
        g_buf[side][i] =
            (unsigned char)((i * 37 + 11) & 0xFF);
}
void seedDest(unsigned char* dest, int side,
              int64_t offset) {
    std::memset(dest, 0xD0, kDestSize);
    unsigned char* next = g_buf[side] + offset;
    std::memcpy(dest, &next, sizeof next);
    uint64_t freeIn = 0xFEE1FEE1FEE1FEE1ull;
    std::memcpy(dest + 0x08, &freeIn, sizeof freeIn);
    for (int i = 0; i < 3; ++i) {
        uint64_t cb = 0xCB00000000000000ull + (uint64_t)i;
        std::memcpy(dest + 0x10 + i * 8, &cb, sizeof cb);
    }
}
void seedCinfo(unsigned char* cinfo, unsigned char* dest) {
    for (size_t i = 0; i < kCinfoSize; ++i)
        cinfo[i] = (unsigned char)((i * 13 + 7) & 0xFF);
    std::memcpy(cinfo + kDestOff, &dest, sizeof dest);
}
std::string destTag(const unsigned char* dest) {
    if (dest == g_dest[g_side]) return "DEST";
    if (dest == g_destNested) return "DEST-NESTED";
    return "asing";
}
void dumpState() {
    unsigned char* cinfo = g_curCinfo;
    unsigned char* dest = nullptr;
    std::memcpy(&dest, cinfo + kDestOff, sizeof dest);
    unsigned char* next = nullptr;
    uint64_t freeIn = 0;
    std::memcpy(&next, dest, sizeof next);
    std::memcpy(&freeIn, dest + 0x08, sizeof freeIn);
    int64_t nextOff =
        (int64_t)(next - g_buf[g_side]);
    // Hash cinfo di luar field dest + dest di luar
    // field next: sentinel fabrikasi harus utuh.
    std::string cinfoHash =
        hashBytes(cinfo, kDestOff) + "/" +
        hashBytes(cinfo + kDestOff + 8,
                  kCinfoSize - kDestOff - 8);
    std::string destHash =
        hashBytes(dest + 8, kDestSize - 8);
    out("state write=" + num(g_writeCount) +
        " handle=0x" + hex64(*g_handle[g_side]) +
        " dest=" + destTag(dest) +
        " nextOff=" + num((long long)nextOff) +
        " free=0x" + hex64(freeIn) +
        " cinfoHash=" + cinfoHash +
        " destHash=" + destHash +
        " bufHash=" + hashBytes(g_buf[g_side],
                                kSeedSize));
}

// ---------------------------------------------------------- perekam
// Mutasi perekam eksplisit per mode (sekali): lihat
// header 11-15. Preset ditangkap saat masuk,
// sebelum mutasi.
void maybeMutate(int atMode) {
    if (g_pre.mutated || g_pre.mutateMode != atMode) return;
    g_pre.mutated = true;
    out("mutasi(mode=" + num(atMode) + ")");
    switch (atMode) {
    case 11: // handle global diganti
        *g_handle[g_side] = 0xDEAD000000000001ull;
        break;
    case 12: { // next_output_byte diganti ke +7
        unsigned char* next = g_buf[g_side] + 7;
        std::memcpy(g_curDest, &next, sizeof next);
        break;
    }
    case 13: // byte awal jpegBuffer diganti
        std::memcpy(g_buf[g_side], "MUT!", 4);
        break;
    case 15: { // cinfo->dest ditukar ke nested
        unsigned char* dest = g_destNested;
        std::memcpy(g_curCinfo + kDestOff, &dest,
                    sizeof dest);
        break;
    }
    case 14: { // reentransi klaim offset 3
        seedDest(g_destNested, g_side, 3);
        seedCinfo(g_cinfoNested, g_destNested);
        unsigned char* savedCinfo = g_curCinfo;
        unsigned char* savedDest = g_curDest;
        g_curCinfo = g_cinfoNested;
        g_curDest = g_destNested;
        using Fn = void (*)(void*);
        reinterpret_cast<Fn>(g_claimFn[g_side])(
            g_cinfoNested);
        g_curCinfo = savedCinfo;
        g_curDest = savedDest;
        out("reentransi-selesai");
        break;
    }
    default:
        break;
    }
}
int32_t rec_write(uint64_t file, char* buf, int32_t len) {
    ++g_writeCount;
    int32_t preset = g_pre.writeIdx < g_pre.writeQueue.size()
                         ? g_pre.writeQueue[g_pre.writeIdx++]
                         : 0;
    bool isBuf =
        buf == reinterpret_cast<char*>(g_buf[g_side]);
    std::string prefix = "-";
    std::string prefixHash = "-";
    if (isBuf && len > 0) {
        size_t cap = (size_t)len < kSeedSize
                         ? (size_t)len
                         : kSeedSize;
        prefixHash = hashBytes(g_buf[g_side], cap);
        size_t esc = cap < 32 ? cap : 32;
        prefix = escapeBytes(g_buf[g_side], esc);
    }
    out("Write[sink](file=0x" + hex64(file) +
        ",buf=" + (isBuf ? "JPEG-BUF" : "asing") +
        ",len=" + num(len) +
        ",prefix=" + prefix +
        ",prefixHash=" + prefixHash +
        ",preset=" + num(preset) + ")");
    maybeMutate(11);
    maybeMutate(12);
    maybeMutate(13);
    maybeMutate(15);
    maybeMutate(14);
    return preset;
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
    // Prefiks jpegBuffer + handle kedua sisi
    // disimpan/dipulihkan utuh.
    unsigned char savedBuf[2][kSeedSize];
    uint64_t savedHandle[2] = {0, 0};
    bool saved = false;
    ~Sides() {
        for (auto& p : patches) p.restore();
        if (saved) {
            for (int i = 0; i < 2; ++i) {
                std::memcpy(g_buf[i], savedBuf[i],
                            kSeedSize);
                *g_handle[i] = savedHandle[i];
            }
        }
    }
};

bool setup(dt::Ctx& c, Sides& s, void* fn[2]) {
    const char* mangled =
        "_Z17HDTermDestinationP20jpeg_compress_struct";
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
              reinterpret_cast<uintptr_t>(fn[0]) ==
                  base + 0x573E68u;
    c.check(ok, "w146 orig HDTermDestination alamat ledger");
    if (!ok) return false;
    g_buf[0] =
        reinterpret_cast<unsigned char*>(base + 0xC55BA8);
    g_handle[0] =
        reinterpret_cast<uint64_t*>(base + 0xC87BB0);
    g_buf[1] = static_cast<unsigned char*>(
        c.revNamedFn("rev__ZL10jpegBuffer"));
    g_handle[1] = static_cast<uint64_t*>(
        c.revNamedFn("rev__ZL14jpegFileHandle"));
    ok = g_buf[1] && g_handle[1];
    c.check(ok, "w146 global rev jpegBuffer/jpegFileHandle");
    if (!ok) return false;
    for (int i = 0; i < 2; ++i) {
        std::memcpy(s.savedBuf[i], g_buf[i], kSeedSize);
        s.savedHandle[i] = *g_handle[i];
    }
    s.saved = true;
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
    auto patchBoth = [&](const std::vector<const char*>& names,
                         void* value, const char* what) {
        for (int side = 0; side < 2; ++side) {
            int found = 0;
            for (const char* name : names) {
                if (side)
                    patchName(side, std::string("rev_") + name,
                              value, found);
                patchName(side, name, value, found);
            }
            c.check(found >= 1, what);
            if (found < 1) ok = false;
        }
    };
    // Nama sink beda antar sisi (unsigned long long
    // orig Ey, unsigned long rev Em); kedua nama
    // dicoba di kedua DSO.
    patchBoth({"_ZN8CFileMgr5WriteEyPci",
               "_ZN8CFileMgr5WriteEmPci"},
              reinterpret_cast<void*>(&rec_write),
              "w146 slot GOT CFileMgr::Write");
    c.check(ok, "w146 GOT patch hd-term-destination");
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
        g_writeCount = 0;
        seedBuffer(side);
        *g_handle[side] = kHandleDefault;
        seedDest(g_dest[side], side, 0);
        seedCinfo(g_cinfo[side], g_dest[side]);
        seedDest(g_destNested, side, 9);
        seedCinfo(g_cinfoNested, g_destNested);
        g_curCinfo = g_cinfo[side];
        g_curDest = g_dest[side];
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

void runHdTermDestination(dt::Ctx& c, void* fn[2]) {
    auto call = [&](int side, int64_t offset,
                    uint64_t handle = kHandleDefault) {
        seedDest(g_dest[side], side, offset);
        seedCinfo(g_cinfo[side], g_dest[side]);
        *g_handle[side] = handle;
        g_curCinfo = g_cinfo[side];
        g_curDest = g_dest[side];
        using Fn = void (*)(void*);
        reinterpret_cast<Fn>(fn[side])(g_cinfo[side]);
        out("kembali");
        dumpState();
    };
    // Panggilan ulang fabrikasi yang sama persis
    // (tanpa seed ulang): mutasi perekam terlihat.
    auto callSame = [&](int side) {
        using Fn = void (*)(void*);
        reinterpret_cast<Fn>(fn[side])(g_cinfo[side]);
        out("kembali");
        dumpState();
    };
    // datacount < 1: offset 0/-1/-buffer dan
    // INT32_MIN lewat dua arah bungkus; tanpa sink.
    script(c,
           {"state write=0",
            "nextOff=0", "nextOff=-1",
            "nextOff=-204800",
            "nextOff=2147483648",
            "nextOff=-2147483648"},
           {"Write[sink]"},
           "w146 term datacount nonpositif",
           [&](int side) {
               call(side, 0);
               call(side, -1);
               call(side, -0x32000);
               call(side, (int64_t)0x80000000ll);
               call(side, -(int64_t)0x80000000ll);
           });
    // Dasar: len = offset persis, prefiks buffer
    // ter-seed, hasil Write diabaikan badan.
    script(c,
           {"Write[sink](file=0x1122334455667788,"
            "buf=JPEG-BUF,len=1,",
            "len=5,", "len=204800,",
            "preset=0)", "preset=-1)",
            "preset=2147483647)",
            "state write=3",
            "free=0xfee1fee1fee1fee1"},
           {}, "w146 term dasar", [&](int side) {
               g_pre.writeQueue = {0, -1, INT32_MAX};
               call(side, 1);
               call(side, 5);
               call(side, 0x32000);
           });
    // Quirk truncasi 32-bit: offset membungkus
    // 2^32, INT32_MAX menulis, INT32_MIN tidak.
    script(c,
           {"len=1,", "len=2147483647,",
            "state write=2",
            "nextOff=4294967297",
            "nextOff=6442450944"},
           {}, "w146 term bungkus 32-bit",
           [&](int side) {
               g_pre.writeQueue = {1, 1};
               call(side, (int64_t)0x100000001ll);
               call(side, (int64_t)0x100000000ll);
               call(side, (int64_t)0x17FFFFFFFll);
               call(side, (int64_t)0x180000000ll);
           });
    // Handle diteruskan apa adanya termasuk 0 dan
    // bit atas penuh.
    script(c,
           {"file=0x0000000000000000",
            "file=0x0000000000000001",
            "file=0xffffffffffffffff",
            "file=0x8000000000000000",
            "state write=4"},
           {}, "w146 term handle", [&](int side) {
               g_pre.writeQueue = {1, 1, 1, 1};
               call(side, 4, 0);
               call(side, 4, 1);
               call(side, 4, UINT64_MAX);
               call(side, 4, 0x8000000000000000ull);
           });
    // Mutasi 11 di Write pertama: handle global
    // diganti, panggilan kedua memakainya.
    script(c,
           {"mutasi(mode=11)",
            "file=0xdead000000000001",
            "state write=2"},
           {}, "w146 term mutasi handle",
           [&](int side) {
               g_pre.writeQueue = {1, 1};
               g_pre.mutateMode = 11;
               call(side, 6);
               callSame(side);
           });
    // Mutasi 12 di Write pertama: next diganti
    // ke +7, len kedua 7.
    script(c,
           {"mutasi(mode=12)", "len=7,",
            "nextOff=7", "state write=2"},
           {}, "w146 term mutasi next",
           [&](int side) {
               g_pre.writeQueue = {1, 1};
               g_pre.mutateMode = 12;
               call(side, 6);
               callSame(side);
           });
    // Mutasi 13 di Write pertama: byte buffer
    // diganti, prefiks kedua "MUT!".
    script(c,
           {"mutasi(mode=13)",
            "prefix=\"MUT!\"",
            "state write=2"},
           {}, "w146 term mutasi buffer",
           [&](int side) {
               g_pre.writeQueue = {1, 1};
               g_pre.mutateMode = 13;
               call(side, 4);
               callSame(side);
           });
    // Mutasi 15 di Write pertama: cinfo->dest
    // ditukar ke nested offset 9, len kedua 9.
    script(c,
           {"mutasi(mode=15)", "len=9,",
            "dest=DEST-NESTED", "state write=2"},
           {}, "w146 term mutasi dest",
           [&](int side) {
               g_pre.writeQueue = {1, 1};
               g_pre.mutateMode = 15;
               call(side, 6);
               callSame(side);
           });
    // Mutasi 14 reentransi di Write pertama:
    // bersarang offset 3 penuh sebelum Write luar
    // kembali; preset luar ditangkap saat masuk.
    script(c,
           {"mutasi(mode=14)", "len=3,",
            "reentransi-selesai",
            "state write=2"},
           {}, "w146 term reentransi",
           [&](int side) {
               g_pre.writeQueue = {7, 8};
               g_pre.mutateMode = 14;
               call(side, 6);
           });
    // Dua panggilan: tulis lalu datacount 0,
    // hitungan kumulatif persis.
    script(c,
           {"len=10,", "state write=1",
            "nextOff=0"},
           {}, "w146 term dua panggilan",
           [&](int side) {
               g_pre.writeQueue = {1};
               call(side, 10);
               call(side, 0);
           });
}

} // namespace wave146

// ------------------------------------------------------------- case
DT_TEST(wave146, w146_hd_term_destination,
        "_Z17HDTermDestinationP20jpeg_compress_struct") {
    using namespace wave146;
    Sides sides;
    void* fn[2];
    if (!setup(c, sides, fn)) return;
    runHdTermDestination(c, fn);
}
