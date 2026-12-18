// Differential A/B wave 147: audit ulang sisa
// sesudah wave146 menilai ulang kandidat bernama
// wave146 per sink/state dan jujur --
// HDEmptyOutputBuffer (100, callback literal
// dest.empty_output_buffer, TU asal
// jpeg/jpeg.cpp, rev source/library/jpeg/
// L07Jpeg.cpp) = 1 simbol, 100 byte, 1 badan,
// 1 case. HEAD bc58e6b (wave146), verified
// 12.636/18.265 (69,18%), cases 15.328.
//
// Audit (ledger + regex DT_TEST gen_includes.py,
// klaim qualified mangled@alamat per baris, +
// status-overrides.csv saat file ini ditulis):
// sisa belum-terklaim 1.336 baris / 1.312 nama
// unik / 890.664 byte, semuanya `reversed`;
// sesudah file ini 1.335 / 1.311 / 890.564,
// cases 15.328 -> 15.329. Rekonsiliasi: klaim
// DT_TEST menutup 16.929 baris (12.636 verified
// + 4.293 reversed menunggu lulus perangkat);
// sesudah file ini 16.930 (12.636 + 4.294).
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
// hanya callback empty_output_buffer literal
// (orig JPegCompressScreenToFile 0x573E9C memuat
// GOT 0x84E8F0 GLOB_DAT -> 0x573E04 dan
// menyimpannya di dest+0x18; rev L07Jpeg.cpp
// dest.empty_output_buffer =
// HDEmptyOutputBuffer; saudara
// BufferEmptyOutputBuffer sudah terklaim dan
// HDTermDestination wave146). Isi badan:
// CFileMgr::Write(jpegFileHandle, jpegBuffer,
// 0x32000) selalu, hasil Write tidak dibaca;
// sesudah sink dest->next_output_byte =
// jpegBuffer dan dest->free_in_buffer = 0x32000;
// kembali 1 selalu. Nilai awal next/free tidak
// dibaca badan (next null dan free ekstrem
// diskrip, keduanya ditimpa), field dest lain
// (tiga slot callback) dan byte cinfo selain
// dest tidak disentuh badan (sentinel + hash
// fabrikasi di oracle). Penilaian ulang alasan
// tolak wave145/146 (transfer buffer 0x32000):
// yang dilakukan BADAN hanya meneruskan pointer
// jpegBuffer + len tetap 0x32000 ke sink;
// perekam mencatat len persis dan hanya membaca
// prefiks ter-seed min(len,0x400), jadi byte
// jpegBuffer di luar prefiks 0x400 dan isi
// seberang sink (CFileMgr::Write sungguhan)
// tidak diklaim -- persis pola perekam prefiks
// wave146, bedanya len tetap bukan hitungan
// pointer. Tanpa cek null cinfo/dest (quirk:
// Write tetap jalan lalu crash saat dest
// dibaca, tidak diskrip).
//
// Bukti badan (TERAMATI disasm/dynsym/relokasi
// libGTASA.so ab39a4ce di samptest, alamat+
// ukuran sama ledger; hash terkunci 12527bfd
// BELUM TERBUKTI untuk rincian slot ini +
// kompilasi NDK clang -O2 -fPIC TU rev
// L07Jpeg.cpp: badan 0x58 byte, setara):
// orig 0x573E04: ldr x8,[0xC87BB0]
// (jpegFileHandle), x20=0xC55BA8 (jpegBuffer),
// w2=0x32000, bl PLT CFileMgr::Write (JUMP_SLOT
// 0x83FB38, _ZN8CFileMgr5WriteEyPci); ldr
// x8,[x19,#0x28] (dest), w0=1, str x20,[x8]
// (next), ldr x8,[x19,#0x28] lagi, str
// 0x32000,[x8,#8] (free), ret. Rev urutan
// sink/store sama modulo relokasi .bss
// (jpegBuffer _ZL10jpegBuffer, jpegFileHandle
// _ZL14jpegFileHandle, keduanya definisi
// tunggal di source), nama sink rev
// _ZN8CFileMgr5WriteEmPci (uint64 = unsigned
// long di deklarasi L07Jpeg.h vs unsigned long
// long orig; kedua nama dicoba di kedua DSO),
// dan pasangan store rev digabung stp
// next+free sesudah satu load dest (orig load
// dest dua kali; tanpa panggilan di antara
// store, beda hanya teramati pada alias
// dest == &cinfo->dest -- dinyatakan unchecked
// di bawah, bukan divergensi wilayah terdefinisi
// fabrikasi biasa). Tanpa divergensi terbukti,
// tanpa fix source. Sink GOT diganti perekam
// kedua DSO (rev dicoba nama rev_ + nama polos,
// semua slot bernama itu dipatch dan dipulihkan
// sesudah case, kode lain pemakai slot tidak
// jalan selama case; kode test sendiri tidak
// memakai CFileMgr::Write selama case; setup
// gagal eksplisit bila slot/global rev hilang
// atau fn orig bukan base+alamat ledger persis).
// Global orig di-seed in-place base+0xC55BA8
// (prefiks 0x400 dari jpegBuffer 0x32000) dan
// base+0xC87BB0 (handle), rev via revNamedFn
// rev__ZL10jpegBuffer / rev__ZL14jpegFileHandle
// (preseden wave143/146); prefiks + handle
// disimpan dan dipulihkan utuh sesudah case.
// Asimetri dinyatakan: alamat storage global +
// fabrikasi cinfo/dest berbeda antar sisi secara
// inheren, perekam hanya mencatat tag JPEG-BUF
// + handle/len/prefiks persis. Oracle log+state
// persis + model-check hadir/absen per skrip.
// Preset hasil Write antrean per skrip,
// ditangkap perekam saat masuk sebelum mutasi
// (hasil luar tidak digeser panggilan bersarang;
// hasil itu sendiri tidak dibaca badan).
//
// Semantik perekam yang memutasi dinyatakan
// eksplisit (sekali per skrip, semua di Write
// pertama, panggilan kedua memakai fabrikasi
// yang sama tanpa seed ulang): 11 handle global
// diganti (panggilan kedua menulis handle baru,
// dest di-reset lagi); 12 dest next/free diganti
// di dalam Write (next=+7, free=999) lalu
// ditimpa store badan sesudah sink (next=0,
// free=0x32000 -- bukti urutan sink->store);
// 13 byte awal jpegBuffer diganti "MUT!"
// (prefiks pertama tercatat sebelum mutasi,
// prefiks kedua berubah); 15 cinfo->dest ditukar
// ke dest nested (store badan masuk nested,
// dest luar mempertahankan nilai awalnya);
// 16 byte cinfo[0] diganti di dalam Write (hash
// cinfo berubah, store dest tetap); 17 slot
// callback dest+0x10 diganti di dalam Write
// (hash dest berubah, store next/free tetap);
// 14 reentransi klaim di Write pertama (bersarang
// penuh dengan dest nested sebelum store luar,
// preset luar yang ditangkap saat masuk tetap).
// Jadwal/reload lain tidak diskrip.
//
// Yang ditolak gelombang ini:
// HDFillInputBuffer 104 (dinilai ulang per
// sink/state: badan Read_old(handle,
// jpegBuffer, 0x32000) + cabang bytes<1 +
// store src sebenarnya teramati perekam prefiks
// yang sama, TAPI lebih mahal dari klaim ini
// dan penugasan callback literalnya tidak
// ditemukan -- rev L07Jpeg.cpp tidak pernah
// memasang fill_input_buffer = HDFillInputBuffer
// dan orig tidak punya relokasi GLOB_DAT untuk
// HDFillInputBuffer, beda HDEmptyOutputBuffer
// 0x84E8F0 / HDTermDestination 0x84C1E8; jadi
// kandidat gelombang berikut, bukan klaim
// callback literal gelombang ini),
// HDSkipInputData 16 (forwarding gate Seek +
// handle global), JPegCompressScreenToFile 120
// / ToBuffer 128 (direct-bl JPegCompressScreen
// se-TU), JPegDecompressToVramFromBuffer 164
// (direct-bl JPegDecompressToRaster + memcpy
// 0x32000 + global FrontEndMenuManager),
// PluginAttach 184 (rantai orkestrasi 16
// PluginAttach), DoGameRestart 240 /
// DoGameState 800 (orkestrasi GameState),
// load_file 320 (nv libs + alokasi +
// AAsset/ftell), CEntity::Add 76 (gate direct-bl
// GetBoundRect/Add(rect) se-TU), C3dMarkers::
// PlaceMarkerSet 72 (gate direct-bl PlaceMarker
// se-TU), Interior_c::Furnish 64 (dispatch
// direct-bl) / Exit 84 (direct-bl Unfurnish),
// TheGame 48 / Render2dStuffAfterFade 52 /
// RenderMenus 68 / InitialiseGame 68 /
// DoRWStuffEndOfFrame 72 (orkestrasi Main),
// CWeapon::InitialiseWeapons 60 /
// ShutdownWeapons 44 / UpdateWeapons 28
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
// wave39-146 utuh (CCheat, NVEvent/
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
// kantong wave92-146 tuntas per simbol diambil).
// Kandidat berikutnya: audit ulang sisa 1.335
// ala wave92/111/114/117-147; HDFillInputBuffer
// 104 dinilai ulang per sink/state + bukti
// penugasan callback literal (perekam prefiks
// gelombang ini vs transfer 0x32000 sudah
// terjawab, sisa soal literal), SetRenderMode
// ForShadowType 148 / SetTargetCoords 156 /
// ClumpAtomicGtaStreamRead 268 tetap ditolak
// tanpa alasan baru, LoadEventIndices 288 /
// WorldSectorRender 304 tetap ditolak tanpa
// alasan baru, jpeg_fdct_float 444 +
// jpeg_make_c_derived_tbl 644 +
// NvCreateTextureFromHHDDSImage 432 tetap
// kandidat mahal case tak-terlihat, Models
// tersisa 20 baris jangan paksa. Simbol besar
// berikut tetap keluarga hindari: CCamera::
// CamControl 13048, NVEventJNIInit 8912,
// CCarCtrl::GenerateOneRandomCar 7656,
// CPlayerInfo::Process 7420, CCam::
// Process_FollowPed_SA 7152, CEscalator::Update
// 1988.
//
// Unchecked: cinfo/dest null (Write jalan lalu
// orig+rev sama-sama crash -- tidak diskrip),
// alias dest == &cinfo->dest (load dest orig
// dua kali vs stp rev -- tidak diskrip), isi
// jpegBuffer di luar prefiks ter-seed 0x400 dan
// isi seberang sink tidak diklaim (perekam
// membatasi bacaan prefiks), slot GOT/global
// rev di DSO terkunci 12527bfd belum teruji
// (setup gagal eksplisit bila hilang),
// dynamic-init libdtrev dineuter infra,
// fabrikasi di-seed per skrip jadi tidak
// bergantung padanya.
//
// Klaim file ini: 1 simbol, 1 case, `reversed`,
// dipanggil literal di body case-nya:
//   w147_hd_empty_output_buffer
//     _Z19HDEmptyOutputBufferP20jpeg_compress_struct
//     0x573E04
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

namespace wave147 {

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
              int64_t offset, uint64_t freeIn,
              bool nextNull = false) {
    std::memset(dest, 0xD0, kDestSize);
    unsigned char* next =
        nextNull ? nullptr : g_buf[side] + offset;
    std::memcpy(dest, &next, sizeof next);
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
std::string destFields(const unsigned char* dest) {
    unsigned char* next = nullptr;
    uint64_t freeIn = 0;
    std::memcpy(&next, dest, sizeof next);
    std::memcpy(&freeIn, dest + 0x08, sizeof freeIn);
    std::string nextOff =
        next ? num((long long)(next - g_buf[g_side]))
             : std::string("null");
    return "nextOff=" + nextOff +
           " free=" + num((long long)freeIn) +
           " hash=" + hashBytes(dest + 0x10,
                                kDestSize - 0x10);
}
void dumpState() {
    unsigned char* cinfo = g_curCinfo;
    unsigned char* dest = nullptr;
    std::memcpy(&dest, cinfo + kDestOff, sizeof dest);
    // Hash cinfo di luar field dest: sentinel
    // fabrikasi harus utuh kecuali mutasi 16.
    std::string cinfoHash =
        hashBytes(cinfo, kDestOff) + "/" +
        hashBytes(cinfo + kDestOff + 8,
                  kCinfoSize - kDestOff - 8);
    out("state write=" + num(g_writeCount) +
        " handle=0x" + hex64(*g_handle[g_side]) +
        " dest=" + destTag(dest) +
        " aktif[" + destFields(dest) + "]" +
        " luar[" + destFields(g_dest[g_side]) + "]" +
        " nested[" + destFields(g_destNested) + "]" +
        " cinfoHash=" + cinfoHash +
        " bufHash=" + hashBytes(g_buf[g_side],
                                kSeedSize));
}

// ---------------------------------------------------------- perekam
// Mutasi perekam eksplisit per mode (sekali): lihat
// header 11-17. Preset ditangkap saat masuk,
// sebelum mutasi.
void maybeMutate(int atMode) {
    if (g_pre.mutated || g_pre.mutateMode != atMode) return;
    g_pre.mutated = true;
    out("mutasi(mode=" + num(atMode) + ")");
    switch (atMode) {
    case 11: // handle global diganti
        *g_handle[g_side] = 0xDEAD000000000001ull;
        break;
    case 12: { // next/free diganti di dalam Write
        unsigned char* next = g_buf[g_side] + 7;
        uint64_t freeIn = 999;
        std::memcpy(g_curDest, &next, sizeof next);
        std::memcpy(g_curDest + 0x08, &freeIn,
                    sizeof freeIn);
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
    case 16: // byte cinfo[0] diganti
        g_curCinfo[0] ^= 0xFF;
        break;
    case 17: { // slot callback dest+0x10 diganti
        uint64_t cb = 0xCB11111111111111ull;
        std::memcpy(g_curDest + 0x10, &cb, sizeof cb);
        break;
    }
    case 14: { // reentransi klaim dest nested
        seedDest(g_destNested, g_side, 9, 777);
        seedCinfo(g_cinfoNested, g_destNested);
        unsigned char* savedCinfo = g_curCinfo;
        unsigned char* savedDest = g_curDest;
        g_curCinfo = g_cinfoNested;
        g_curDest = g_destNested;
        using Fn = uint8_t (*)(void*);
        uint8_t r = reinterpret_cast<Fn>(
            g_claimFn[g_side])(g_cinfoNested);
        out("bersarang-kembali=" + num(r));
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
    maybeMutate(16);
    maybeMutate(17);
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
        "_Z19HDEmptyOutputBufferP20jpeg_compress_struct";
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
                  base + 0x573E04u;
    c.check(ok, "w147 orig HDEmptyOutputBuffer alamat ledger");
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
    c.check(ok, "w147 global rev jpegBuffer/jpegFileHandle");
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
              "w147 slot GOT CFileMgr::Write");
    c.check(ok, "w147 GOT patch hd-empty-output-buffer");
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
        seedDest(g_dest[side], side, 5, 12345);
        seedCinfo(g_cinfo[side], g_dest[side]);
        seedDest(g_destNested, side, 9, 777);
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

void runHdEmptyOutputBuffer(dt::Ctx& c, void* fn[2]) {
    auto call = [&](int side, int64_t offset,
                    uint64_t freeIn,
                    uint64_t handle = kHandleDefault,
                    bool nextNull = false) {
        seedDest(g_dest[side], side, offset, freeIn,
                 nextNull);
        seedCinfo(g_cinfo[side], g_dest[side]);
        *g_handle[side] = handle;
        g_curCinfo = g_cinfo[side];
        g_curDest = g_dest[side];
        using Fn = uint8_t (*)(void*);
        uint8_t r = reinterpret_cast<Fn>(fn[side])(
            g_cinfo[side]);
        out("kembali=" + num(r));
        dumpState();
    };
    // Panggilan ulang fabrikasi yang sama persis
    // (tanpa seed ulang): mutasi perekam terlihat.
    auto callSame = [&](int side) {
        using Fn = uint8_t (*)(void*);
        uint8_t r = reinterpret_cast<Fn>(fn[side])(
            g_cinfo[side]);
        out("kembali=" + num(r));
        dumpState();
    };
    // Dasar: Write len tetap 0x32000 selalu, hasil
    // Write diabaikan, dest di-reset, kembali 1.
    // Nilai awal next/free tidak dibaca: offset
    // negatif/nol/penuh dan free ekstrem ditimpa.
    script(c,
           {"Write[sink](file=0x1122334455667788,"
            "buf=JPEG-BUF,len=204800,",
            "preset=0)", "preset=-1)",
            "preset=2147483647)",
            "preset=-2147483648)",
            "kembali=1",
            "state write=4",
            "aktif[nextOff=0 free=204800"},
           {}, "w147 empty dasar", [&](int side) {
               g_pre.writeQueue = {0, -1, INT32_MAX,
                                   INT32_MIN};
               call(side, 5, 12345);
               call(side, 0, 0);
               call(side, -5, UINT64_MAX);
               call(side, 0x32000, 1);
           });
    // next awal null tidak dibaca badan: Write
    // tetap jalan, next ditimpa jpegBuffer.
    script(c,
           {"len=204800,", "kembali=1",
            "state write=1",
            "aktif[nextOff=0 free=204800"},
           {"nextOff=null"},
           "w147 empty next awal null",
           [&](int side) {
               g_pre.writeQueue = {1};
               call(side, 0, 42, kHandleDefault,
                    true);
           });
    // Handle diteruskan apa adanya termasuk 0 dan
    // bit atas penuh.
    script(c,
           {"file=0x0000000000000000",
            "file=0x0000000000000001",
            "file=0xffffffffffffffff",
            "file=0x8000000000000000",
            "state write=4"},
           {}, "w147 empty handle", [&](int side) {
               g_pre.writeQueue = {1, 1, 1, 1};
               call(side, 4, 9, 0);
               call(side, 4, 9, 1);
               call(side, 4, 9, UINT64_MAX);
               call(side, 4, 9,
                    0x8000000000000000ull);
           });
    // Mutasi 11 di Write pertama: handle global
    // diganti, panggilan kedua memakainya dan
    // dest di-reset lagi.
    script(c,
           {"mutasi(mode=11)",
            "file=0xdead000000000001",
            "state write=2",
            "aktif[nextOff=0 free=204800"},
           {}, "w147 empty mutasi handle",
           [&](int side) {
               g_pre.writeQueue = {1, 1};
               g_pre.mutateMode = 11;
               call(side, 6, 100);
               callSame(side);
           });
    // Mutasi 12 di Write pertama: next/free
    // diganti di dalam sink lalu ditimpa store
    // badan sesudah sink (urutan sink->store).
    script(c,
           {"mutasi(mode=12)",
            "state write=1",
            "aktif[nextOff=0 free=204800"},
           {"nextOff=7", "free=999"},
           "w147 empty mutasi next-free",
           [&](int side) {
               g_pre.writeQueue = {1};
               g_pre.mutateMode = 12;
               call(side, 6, 100);
           });
    // Mutasi 13 di Write pertama: byte buffer
    // diganti sesudah prefiks tercatat, prefiks
    // kedua "MUT!".
    script(c,
           {"mutasi(mode=13)",
            "prefix=\"MUT!",
            "state write=2"},
           {}, "w147 empty mutasi buffer",
           [&](int side) {
               g_pre.writeQueue = {1, 1};
               g_pre.mutateMode = 13;
               call(side, 4, 100);
               callSame(side);
           });
    // Mutasi 15 di Write pertama: cinfo->dest
    // ditukar ke nested; store masuk nested,
    // dest luar mempertahankan nilai awal.
    script(c,
           {"mutasi(mode=15)",
            "dest=DEST-NESTED",
            "nested[nextOff=0 free=204800",
            "luar[nextOff=6 free=100",
            "state write=1"},
           {}, "w147 empty mutasi dest",
           [&](int side) {
               g_pre.writeQueue = {1};
               g_pre.mutateMode = 15;
               call(side, 6, 100);
           });
    // Mutasi 16 di Write pertama: byte cinfo
    // diganti, store dest tetap persis.
    script(c,
           {"mutasi(mode=16)",
            "state write=1",
            "aktif[nextOff=0 free=204800"},
           {}, "w147 empty mutasi cinfo",
           [&](int side) {
               g_pre.writeQueue = {1};
               g_pre.mutateMode = 16;
               call(side, 6, 100);
           });
    // Mutasi 17 di Write pertama: slot callback
    // dest diganti, store next/free tetap.
    script(c,
           {"mutasi(mode=17)",
            "state write=1",
            "aktif[nextOff=0 free=204800"},
           {}, "w147 empty mutasi callback",
           [&](int side) {
               g_pre.writeQueue = {1};
               g_pre.mutateMode = 17;
               call(side, 6, 100);
           });
    // Mutasi 14 reentransi di Write pertama:
    // bersarang penuh (Write + reset nested)
    // sebelum store luar; preset luar ditangkap
    // saat masuk.
    script(c,
           {"mutasi(mode=14)",
            "bersarang-kembali=1",
            "reentransi-selesai",
            "kembali=1",
            "nested[nextOff=0 free=204800",
            "luar[nextOff=0 free=204800",
            "state write=2"},
           {}, "w147 empty reentransi",
           [&](int side) {
               g_pre.writeQueue = {7, 8};
               g_pre.mutateMode = 14;
               call(side, 6, 100);
           });
    // Dua panggilan fabrikasi sama: Write dua
    // kali len tetap, hitungan kumulatif persis.
    script(c,
           {"len=204800,", "state write=2",
            "aktif[nextOff=0 free=204800"},
           {}, "w147 empty dua panggilan",
           [&](int side) {
               g_pre.writeQueue = {1, 1};
               call(side, 10, 3);
               callSame(side);
           });
}

} // namespace wave147

// ------------------------------------------------------------- case
DT_TEST(wave147, w147_hd_empty_output_buffer,
        "_Z19HDEmptyOutputBufferP20jpeg_compress_struct") {
    using namespace wave147;
    Sides sides;
    void* fn[2];
    if (!setup(c, sides, fn)) return;
    runHdEmptyOutputBuffer(c, fn);
}
