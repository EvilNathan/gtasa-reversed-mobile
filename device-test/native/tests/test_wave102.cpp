// Differential A/B wave 102: upgrade parsial gelombang 72 --
// kantong blanket-avoid CFont yang terlewat: 7 simbol,
// 1920 byte (Initialise 476, AddJapaneseTexture 156,
// AddStandardTexture 172, AddEFIGSFont 112,
// AddRussianTexture 148, LoadFontValues 740, Shutdown
// 116). HEAD 3aeffbb (wave101), verified 12.636/18.265
// (69,18%).
//
// Audit ulang (ledger + regex DT_TEST gen_includes.py,
// klaim qualified mangled@alamat dihitung per baris, +
// status-overrides.csv saat file ini ditulis): sisa
// belum-terklaim 1.442 baris / 1.418 nama unik, semuanya
// `reversed`; sesudah file ini 1.435 / 1.411. Worker
// wave101 menunjuk nilai ulang CFont 7/1920 atau
// ProcObjectMan_c 5/1280 per simbol sebelum
// CCredits::RenderCredits 24804. Penilaian ulang per
// simbol memilih CFont: total byte per simbol memang
// sedikit di atas ProcObjectMan_c, tetapi seluruh sink
// badan ketujuhnya adalah panggilan PLT eksternal biasa
// (CTxdStore/CSprite2d/ReadMetFile/CFileMgr/CFileLoader)
// atau panggilan antar-simbol cluster sendiri yang
// diganti perekam di case tetangga dan dibuktikan
// literal di case-nya sendiri, tanpa mesin internal
// tak-diklaim di seberangnya. ProcObjectMan_c 5/1280
// dinilai dan ditolak lagi gelombang ini dengan alasan
// wave101 yang tetap berlaku: Init memanggil
// LoadDataFile internal + pool AddItem 512x, Exit
// mengiterasi ProcSurfaceInfo_c::Exit internal,
// ProcessTriangleAdded/Removed menjalankan
// AddObjects/list/destroyEntity internal -- permukaan
// internal tak-diklaimnya jauh lebih besar per simbol
// daripada CFont; ia tetap kandidat berikutnya sebelum
// CCredits::RenderCredits 24804.
// Asal parsial: proposals/worldaudio/
// 03-world-postfx-sprite.md memberi AddJapaneseTexture/
// AddStandardTexture/AddEFIGSFont/LoadFontValues tier P
// ("full: standard TXD+PNG+.met file", "full LoadTxd
// MODELS/FONTS.TXD", "parse murni tapi file
// DATA/FONTS.DAT sintetis"), proposals/coremath/
// g05-cworld.md memberi Initialise tier C ("TXD
// fonts/ps2btns load, sprite texture, DATA\FONTS.DAT,
// bahasa FrontEndMenuManager+0x48; butuh RW/TXD/file
// live"); daftar hindari wave39-101 memuatnya sebagai
// blanket-avoid "RwIm2D/CFont sebagai klaim". Alasan itu
// gugur per simbol oleh infra GOT-recorder/fake-VM
// wave37-101, dengan alasan baru eksplisit: badan
// ketujuhnya hanya membaca/menulis global fabrikasi
// (Sprite[3]/PS2Sprite[15] pointer texture, Size[2]
// 0xD2, Details 0x40, empat flag Using*Language,
// IsInitialized, FrontEndMenuManager+0x48,
// RsGlobal+0x08), bercabang atas guard/preset sink, dan
// memanggil sink PLT. Hal yang dulu tampak menghalangi
// dinilai ulang eksplisit: (1) TXD/texture/.met hidup
// bukan syarat: CTxdStore::AddTxdSlot/LoadTxd/AddRef/
// PushCurrentTxd/SetCurrentTxd/PopCurrentTxd/
// FindTxdSlot/RemoveTxdSlot, CSprite2d::SetTexture
// (1-arg dan 2-arg)/Delete, dan ReadMetFile adalah sink
// GOT perekam preset di kedua DSO, jadi urutan panggilan
// + nama/path/slot persis adalah oracle dan isi
// TXD/texture/.met di seberang sink tidak diklaim;
// (2) file DATA\FONTS.DAT hidup bukan syarat
// LoadFontValues: CFileMgr::SetDir/OpenFile/CloseFile
// perekam dan CFileLoader::LoadLine perekam mengembalikan
// baris skrip fabrikasi per urutan panggilan, sedangkan
// sscanf/strcmp libc asli yang sama di kedua sisi
// menjalankan parsing badan apa adanya -- token
// [TOTAL_FONTS]/[FONT_ID]/[REPLACEMENT_SPACE_CHAR]/
// [PROP] 26x8/[UNPROP], komentar, baris kosong, token
// asing, wrap uint8 nilai >255/negatif, dan EOF langsung
// semuanya terjangkau dengan Size[2] fabrikasi per sisi
// sebagai state persis; (3) bahasa/menu hidup bukan
// syarat Initialise: FrontEndMenuManager + RsGlobal
// dialihkan lewat slot GOT ke storage fabrikasi per sisi
// (byte bahasa +0x48 = 5 Rusia / 6 Jepang / lain EFIGS,
// lebar 1920), AddRussianTexture/AddJapaneseTexture/
// AddEFIGSFont/LoadFontValues diganti perekam dispatch
// (keempatnya dibuktikan literal di case sendiri di file
// ini), dan ClearSpecialLanguages + rangkaian setter
// CFont yang SUDAH diklaim adapter lama berjalan asli
// tak-diklaim di atas Details/flag fabrikasi yang sama
// (slot GOT global yang sama dipakai setter di DSO yang
// sama), jadi state Details akhir persis membuktikan
// argumen setter badan tanpa mengklaim ulang setter;
// (4) guard bahasa/texture bukan gate saja: tiap Add*
// diuji jalur penuhnya (flag dibersihkan/diset persis,
// urutan sink persis, quirk AddRussianTexture selalu
// set flag walau early-out, quirk Shutdown tidak
// menghapus Sprite[2]/PS2Sprite[0]/PS2Sprite[5..] dan
// AddStandardTexture font2-di-Sprite[0]/font1-di-
// Sprite[1]) plus jalur early-out-nya dengan model-check
// absen. Sink/global wajib diganti perekam/dialihkan
// lewat slot GOT di kedua DSO (kandidat nama mangled
// ledger + awalan "rev_" untuk sisi rev; global polos
// IsInitialized/FrontEndMenuManager/RsGlobal dicoba
// varian polos + mangled _Z/_ZL). Setup per case hanya
// mematch sink/global mask case itu, jadi slot yang
// hilang hanya menggagalkan case terkait. Klaim hanya
// simbol yang dipanggil literal pada cabang pembentuk
// badannya.
//
// Yang ditolak gelombang ini: sisa daftar hindari
// wave39-101 utuh (CCheat, NVEvent, RwIm2D sebagai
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
// gate/skeleton kecil wave61-101, dtor 4/8-byte + D0/
// gate Shutdown, __cxx_global_array_dtor/_GLOBAL__sub_I/
// fragmen e843419/Java_ JNI, Rs*/skeleton ret, RQ/emu/
// ES2/OpenGL GL hidup, jpeg/png_image/mpg123/OpenAL/OAL
// state mesin, NvAPK/NVEvent JNI/EGL hidup, CStreaming/
// CFileLoader loader gate/cache, Interior_c/Group,
// CPostEffects/CWaterLevel/CGlass/CMirrors/CShadows
// render hidup, callback traversal Ped/Models lain,
// CHandObject D0 di luar wave101). Yang setara/lebih
// murah dari kantong ini ditolak per simbol:
// CTaskComplexProstituteSolicit hanya dtor,
// CProjectile ctor/D0 (dtor/Projectile), RenderQueue
// (RQ), CAEStreamThread (AEStream), CCheat,
// OALBuffer/OALSource (OpenAL state),
// TextureDatabaseEntry, ES2Texture,
// CTaskComplexPlayHandSignalAnim hanya dtor, CPed
// blanket Ped, CShadowCamera/CRealTimeShadow,
// ProcObjectMan_c (dinilai di atas, kandidat
// berikutnya). Penolakan "CFont" sebagai keluarga gugur
// hanya per simbol dengan alasan di atas; simbol CFont
// render/print (PrintChar/RenderFontBuffer/
// RenderString/PrintString/ProcessCurrentString) TIDAK
// diambil gelombang ini dan tetap di daftar hindari.
// CCredits::RenderCredits 24804 tetap jauh lebih mahal
// per simbol -- kandidat berikutnya nilai ulang
// ProcObjectMan_c 5/1280 per simbol sebelum CCredits.
//
// Semantik perekam yang memutasi dinyatakan eksplisit:
// CSprite2d::SetTexture perekam menanam pointer texture
// fabrikasi pada self, CSprite2d::Delete perekam
// mengosongkan pointer texture self; AddTxdSlot/
// FindTxdSlot perekam mengembalikan slot preset menurut
// nama ("fonts" 41, "ps2btns" 42, lain 43); OpenFile
// perekam mengembalikan handle preset 0x1234; LoadLine
// perekam mengembalikan baris skrip berikutnya atau null
// di akhir skrip; perekam dispatch Add*/LoadFontValues
// di case Initialise hanya mencatat (flag bahasa yang
// biasanya diset Add* asli TIDAK diset model, jadi flag
// akhir Initialise adalah hasil ClearSpecialLanguages
// asli saja -- dinyatakan, bukan disembunyikan).
// Perekam lain hanya mencatat argumen persis (pointer
// sprite ditag indeks fabrikasinya, string dicatat apa
// adanya) dan mengembalikan preset. Tidak ada TXD/
// texture/.met/file/menu/RW hidup: semua yang disentuh
// badan adalah log perekam + storage fabrikasi +
// sscanf/strcmp libc bersama + setter/Clear CFont asli
// tak-diklaim di atas storage fabrikasi. Perilaku di
// seberang sink (isi CTxdStore/CSprite2d/ReadMetFile/
// CFileMgr/CFileLoader, isi TXD/texture/.met/FONTS.DAT
// asli) bukan badan fungsi-fungsi ini dan tidak
// diklaim; model-check hadir+absen per skrip memastikan
// kedua sisi yang sama-sama no-op tidak lulus diam-diam.
// Cabang yang sengaja tidak dibandingkan: LoadLine
// mengembalikan null di tengah token yang butuh baris
// lanjutan (sscanf null di kedua sisi), fontId di luar
// 0..255/[PROP] melewati Size fabrikasi, token melebihi
// buffer token 40 badan, Sprite/PS2Sprite di luar array
// fabrikasi (badan tidak pernah ke sana).
//
// Klaim file ini: 7 simbol, 7 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger +
// ledger/status-overrides.csv + seluruh
// native/tests/*.cpp dengan regex gen_includes.py saat
// file ini ditulis: sisa belum-terklaim 1.442 baris /
// 1.418 nama unik; sesudah file ini 1.435 baris /
// 1.411 nama), dipanggil literal di body case-nya pada
// cabang pembentuk badannya:
//   w102_font_japanese  CFont::AddJapaneseTexture
//                       0x6CBCA4
//   w102_font_standard  CFont::AddStandardTexture
//                       0x6CBD40
//   w102_font_efigs     CFont::AddEFIGSFont 0x6CBDEC
//   w102_font_russian   CFont::AddRussianTexture
//                       0x6CBE5C
//   w102_font_load      CFont::LoadFontValues 0x6CC540
//   w102_font_shutdown  CFont::Shutdown 0x6CC824
//   w102_font_initialise CFont::Initialise 0x55BFEC
//
// Cakupan cabang:
// - Japanese: belum-init no-op, sudah-Jepang no-op,
//   penuh (flag lain dibersihkan, AddStandard,
//   Sprite[2] JapaneseFont.png, ReadMetFile 1024).
// - Standard: dua texture ada early-out, satu null
//   jalur penuh, dua null jalur penuh (fonts slot,
//   font2/font1 urutan quirk).
// - EFIGS: belum-init no-op, sudah-EFIGS no-op, penuh
//   (flag EFIGS set, AddStandard, Sprite[2] Delete).
// - Russian: belum-init quirk flag tetap set, sudah-
//   Rusia quirk flag set tanpa sink, penuh (ReadMetFile
//   512 sebelum SetTexture RussianFont.png).
// - Load: skrip penuh semua token + komentar/kosong/
//   asing + wrap uint8 + ganti fontId, EOF langsung.
// - Shutdown: Delete Sprite[0]/[1] bukan [2], slot
//   fonts, Delete PS2Sprite[1..4] bukan [0]/[5], slot
//   ps2btns.
// - Initialise: bahasa 5/6/1 dispatch persis,
//   IsInitialized naik, Details akhir persis dari setter
//   asli, PS2Sprite[1..4] up/down/left/right.
//
// Kalau slot GOT sink/global wajib mana pun tidak ada di
// salah satu DSO (panggilan langsung / nama slot di luar
// kandidat, termasuk dispatch Add*/LoadFontValues di
// Initialise dan global polos), setup case terkait
// gagal eksplisit: klaim tidak diturunkan ke bukti
// state-akhir saja dan simbol tetap reversed.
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

namespace wave102 {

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
std::string qstr(const char* s) {
    return s ? std::string("\"") + s + "\"" : std::string("null");
}

struct Fixture {
    void* sprite[3];
    void* ps2[15];
    alignas(16) unsigned char size[2][0xD2];
    alignas(16) unsigned char details[0x40];
    uint8_t flagJp, flagRu, flagKo, flagEfigs;
    uint8_t isInit;
    alignas(16) unsigned char frontEnd[0x60];
    alignas(16) unsigned char rsGlobal[0x20];
    alignas(16) unsigned char texture[0x10];
};
Fixture g_fix[2];
int g_side = 0;

std::vector<std::string> g_lines;
size_t g_lineIdx = 0;

std::string tagPtr(const void* p) {
    if (!p) return "null";
    Fixture& F = g_fix[g_side];
    for (int i = 0; i < 3; ++i)
        if (p == &F.sprite[i]) return "Sprite" + num(i);
    for (int i = 0; i < 15; ++i)
        if (p == &F.ps2[i]) return "PS2Sprite" + num(i);
    if (p == F.texture) return "texture";
    return "other";
}

void resetRun() { g_out.clear(); }

// ---------------------------------------------------------- recorders
int32_t slotFor(const char* name) {
    if (name && std::strcmp(name, "fonts") == 0) return 41;
    if (name && std::strcmp(name, "ps2btns") == 0) return 42;
    return 43;
}
int32_t rec_AddTxdSlot(const char* name, const char* db, int32_t b) {
    int32_t r = slotFor(name);
    out("CTxdStore::AddTxdSlot(" + qstr(name) + "," + qstr(db) + "," +
        num(b & 1) + ")->" + num(r));
    return r;
}
void rec_LoadTxd(int32_t slot, const char* name) {
    out("CTxdStore::LoadTxd(" + num(slot) + "," + qstr(name) + ")");
}
void rec_AddRef(int32_t slot) {
    out("CTxdStore::AddRef(" + num(slot) + ")");
}
void rec_PushCurrentTxd() { out("CTxdStore::PushCurrentTxd()"); }
void rec_SetCurrentTxd(int32_t slot, const char* name) {
    out("CTxdStore::SetCurrentTxd(" + num(slot) + "," + qstr(name) +
        ")");
}
void rec_PopCurrentTxd() { out("CTxdStore::PopCurrentTxd()"); }
int32_t rec_FindTxdSlot(const char* name) {
    int32_t r = slotFor(name);
    out("CTxdStore::FindTxdSlot(" + qstr(name) + ")->" + num(r));
    return r;
}
void rec_RemoveTxdSlot(int32_t slot) {
    out("CTxdStore::RemoveTxdSlot(" + num(slot) + ")");
}
void rec_SpriteDelete(void* self) {
    out("CSprite2d::Delete(" + tagPtr(self) + ")");
    wr<void*>(self, 0, nullptr);
}
void rec_SetTexture1(void* self, char* name) {
    Fixture& F = g_fix[g_side];
    out("CSprite2d::SetTexture(" + tagPtr(self) + "," + qstr(name) +
        ")");
    wr<void*>(self, 0, F.texture);
}
void rec_SetTexture2(void* self, char* name, char* mask) {
    Fixture& F = g_fix[g_side];
    out("CSprite2d::SetTexture(" + tagPtr(self) + "," + qstr(name) +
        "," + qstr(mask) + ")");
    wr<void*>(self, 0, F.texture);
}
void rec_ReadMetFile(char* name, int32_t size) {
    out("ReadMetFile(" + qstr(name) + "," + num(size) + ")");
}
void rec_AddStandard() { out("CFont::AddStandardTexture[sink]()"); }
void rec_AddJapanese() { out("CFont::AddJapaneseTexture[sink]()"); }
void rec_AddRussian() { out("CFont::AddRussianTexture[sink]()"); }
void rec_AddEfigs() { out("CFont::AddEFIGSFont[sink]()"); }
void rec_LoadValues() { out("CFont::LoadFontValues[sink]()"); }
void rec_SetDir(const char* dir) {
    out("CFileMgr::SetDir(" + qstr(dir) + ")");
}
uint64_t rec_OpenFile(const char* name, const char* mode) {
    out("CFileMgr::OpenFile(" + qstr(name) + "," + qstr(mode) +
        ")->0x1234");
    return 0x1234;
}
void rec_CloseFile(uint64_t file) {
    out("CFileMgr::CloseFile(" + hexnum(file) + ")");
}
char* rec_LoadLine(uint64_t file) {
    if (g_lineIdx >= g_lines.size()) {
        out("CFileLoader::LoadLine(" + hexnum(file) + ")->null");
        return nullptr;
    }
    const std::string& line = g_lines[g_lineIdx++];
    out("CFileLoader::LoadLine(" + hexnum(file) + ")->" +
        qstr(line.c_str()));
    return const_cast<char*>(line.c_str());
}

// ------------------------------------------------------------- seeding
void seedBase(int side) {
    Fixture& F = g_fix[side];
    std::memset(&F, 0, sizeof F);
    g_lineIdx = 0;
    for (int i = 0; i < 3; ++i) F.sprite[i] = F.texture;
    for (int i = 0; i < 15; ++i) F.ps2[i] = F.texture;
    for (int f = 0; f < 2; ++f)
        for (int i = 0; i < 0xD2; ++i) F.size[f][i] = 0xA5;
    std::memset(F.details, 0xA5, sizeof F.details);
    wr<float>(F.details, 0x20, 100.0f); // AlphaFade seed
    F.details[0x1E] = 7;                // Shadow untouched
    F.details[0x37] = 1;                // DropColor untouched
    F.details[0x38] = 2;
    F.details[0x39] = 3;
    F.details[0x3A] = 4;
    F.details[0x3B] = 9; // EdgeAmount cleared by setter
    F.details[0x3C] = 8; // EdgeSpace cleared by setter
    F.details[0x36] = 6; // DropAmount set 0 by setter
    F.flagJp = F.flagRu = F.flagKo = F.flagEfigs = 1;
    F.isInit = 1;
    F.frontEnd[0x48] = 0;
    wr<int32_t>(F.rsGlobal, 0x08, 1920);
    wr<int32_t>(F.rsGlobal, 0x0C, 1080);
}
void dumpFlags() {
    Fixture& F = g_fix[g_side];
    out("state isInit=" + num(F.isInit) + " jp=" + num(F.flagJp) +
        " ru=" + num(F.flagRu) + " ko=" + num(F.flagKo) +
        " efigs=" + num(F.flagEfigs) + " sprite=" +
        tagPtr(F.sprite[0]) + "," + tagPtr(F.sprite[1]) + "," +
        tagPtr(F.sprite[2]));
}
void dumpPs2() {
    Fixture& F = g_fix[g_side];
    std::string s = "state ps2=";
    for (int i = 0; i < 15; ++i) {
        if (i) s += ",";
        s += F.ps2[i] ? "texture" : "null";
    }
    out(s);
}
void dumpSize() {
    Fixture& F = g_fix[g_side];
    for (int f = 0; f < 2; ++f) {
        long long sum = 0;
        for (int i = 0; i < 0xD0; ++i) sum += F.size[f][i];
        out("state size" + num(f) + " x0=" + num(F.size[f][0]) +
            " x7=" + num(F.size[f][7]) + " x8=" + num(F.size[f][8]) +
            " x100=" + num(F.size[f][100]) +
            " x207=" + num(F.size[f][207]) + " sum=" + num(sum) +
            " xD0=" + num(F.size[f][0xD0]) +
            " nonProp=" + num(F.size[f][0xD1]));
    }
}
void dumpDetails() {
    Fixture& F = g_fix[g_side];
    const unsigned char* d = F.details;
    auto rgba = [&](size_t off) {
        return num(d[off]) + "," + num(d[off + 1]) + "," +
               num(d[off + 2]) + "," + num(d[off + 3]);
    };
    out("state details color=" + rgba(0x00) +
        " scaleX=" + fnum(rd<float>(d, 0x04)) +
        " scaleY=" + fnum(rd<float>(d, 0x08)) +
        " slope=" + fnum(rd<float>(d, 0x0C)) +
        " slopeRef=" + fnum(rd<float>(d, 0x10)) + "," +
        fnum(rd<float>(d, 0x14)) + " justify=" + num(d[0x18]) +
        " centre=" + num(d[0x19]) + " rightJustify=" + num(d[0x1A]) +
        " background=" + num(d[0x1B]) + "," + num(d[0x1C]) +
        " proportional=" + num(d[0x1D]) + " shadow=" + num(d[0x1E]) +
        " alphaFade=" + fnum(rd<float>(d, 0x20)) +
        " bgColor=" + rgba(0x24) +
        " wrapEnd=" + fnum(rd<float>(d, 0x28)) +
        " centrex=" + fnum(rd<float>(d, 0x2C)) +
        " rightWrap=" + fnum(rd<float>(d, 0x30)) +
        " style=" + num(d[0x34]) + " extra=" + num(d[0x35]) +
        " dropAmount=" + num((int8_t)d[0x36]) +
        " dropColor=" + rgba(0x37) +
        " edge=" + num((int8_t)d[0x3B]) + "," +
        num((int8_t)d[0x3C]));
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

constexpr uint32_t kM_jp = 1u << 0;
constexpr uint32_t kM_std = 1u << 1;
constexpr uint32_t kM_efigs = 1u << 2;
constexpr uint32_t kM_ru = 1u << 3;
constexpr uint32_t kM_load = 1u << 4;
constexpr uint32_t kM_shutdown = 1u << 5;
constexpr uint32_t kM_init = 1u << 6;
constexpr uint32_t kM_lang = kM_jp | kM_efigs | kM_ru;
constexpr uint32_t kM_txd = kM_std | kM_init;

struct Sink {
    const char* name;
    void* fn;
    uint32_t mask;
};
const Sink kSinks[] = {
    {"_ZN5CFont18AddStandardTextureEv",
     reinterpret_cast<void*>(&rec_AddStandard), kM_lang},
    {"_ZN5CFont18AddJapaneseTextureEv",
     reinterpret_cast<void*>(&rec_AddJapanese), kM_init},
    {"_ZN5CFont17AddRussianTextureEv",
     reinterpret_cast<void*>(&rec_AddRussian), kM_init},
    {"_ZN5CFont12AddEFIGSFontEv",
     reinterpret_cast<void*>(&rec_AddEfigs), kM_init},
    {"_ZN5CFont14LoadFontValuesEv",
     reinterpret_cast<void*>(&rec_LoadValues), kM_init},
    {"_ZN9CTxdStore10AddTxdSlotEPKcS1_b",
     reinterpret_cast<void*>(&rec_AddTxdSlot), kM_txd},
    {"_ZN9CTxdStore7LoadTxdEiPKc",
     reinterpret_cast<void*>(&rec_LoadTxd), kM_txd},
    {"_ZN9CTxdStore6AddRefEi", reinterpret_cast<void*>(&rec_AddRef),
     kM_txd},
    {"_ZN9CTxdStore14PushCurrentTxdEv",
     reinterpret_cast<void*>(&rec_PushCurrentTxd), kM_txd},
    {"_ZN9CTxdStore13SetCurrentTxdEiPKc",
     reinterpret_cast<void*>(&rec_SetCurrentTxd), kM_txd},
    {"_ZN9CTxdStore13PopCurrentTxdEv",
     reinterpret_cast<void*>(&rec_PopCurrentTxd), kM_txd},
    {"_ZN9CTxdStore11FindTxdSlotEPKc",
     reinterpret_cast<void*>(&rec_FindTxdSlot), kM_shutdown},
    {"_ZN9CTxdStore13RemoveTxdSlotEi",
     reinterpret_cast<void*>(&rec_RemoveTxdSlot), kM_shutdown},
    {"_ZN9CSprite2d6DeleteEv",
     reinterpret_cast<void*>(&rec_SpriteDelete),
     kM_efigs | kM_shutdown},
    {"_ZN9CSprite2d10SetTextureEPc",
     reinterpret_cast<void*>(&rec_SetTexture1), kM_jp | kM_ru},
    {"_ZN9CSprite2d10SetTextureEPcS0_",
     reinterpret_cast<void*>(&rec_SetTexture2), kM_txd},
    {"_Z11ReadMetFilePci", reinterpret_cast<void*>(&rec_ReadMetFile),
     kM_jp | kM_ru},
    {"_ZN8CFileMgr6SetDirEPKc", reinterpret_cast<void*>(&rec_SetDir),
     kM_load},
    {"_ZN8CFileMgr8OpenFileEPKcS1_",
     reinterpret_cast<void*>(&rec_OpenFile), kM_load},
    {"_ZN8CFileMgr9CloseFileEy",
     reinterpret_cast<void*>(&rec_CloseFile), kM_load},
    {"_ZN11CFileLoader8LoadLineEy",
     reinterpret_cast<void*>(&rec_LoadLine), kM_load},
};

struct Fns {
    void* fn[7][2];
};
const char* const kClaimNames[7] = {
    "_ZN5CFont18AddJapaneseTextureEv",
    "_ZN5CFont18AddStandardTextureEv",
    "_ZN5CFont12AddEFIGSFontEv",
    "_ZN5CFont17AddRussianTextureEv",
    "_ZN5CFont14LoadFontValuesEv",
    "_ZN5CFont8ShutdownEv",
    "_ZN5CFont10InitialiseEv",
};

bool setup(dt::Ctx& c, Sides& s, Fns& f, uint32_t want) {
    for (int i = 0; i < 7; ++i) {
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
            c.check(found,
                    (std::string("w102 slot GOT ") +
                     (side ? "rev " : "orig ") + sink.name)
                        .c_str());
            if (!found) ok = false;
        }
        struct Global {
            const char* name;
            const char* alt;
            const char* alt2;
            void* value;
            uint32_t mask;
        };
        Fixture& F = g_fix[side];
        const Global globals[] = {
            {"_ZN5CFont6SpriteE", nullptr, nullptr, (void*)F.sprite,
             kM_lang | kM_std | kM_shutdown},
            {"_ZN5CFont9PS2SpriteE", nullptr, nullptr, (void*)F.ps2,
             kM_shutdown | kM_init},
            {"_ZN5CFont4SizeE", nullptr, nullptr, (void*)F.size,
             kM_load},
            {"_ZN5CFont7DetailsE", nullptr, nullptr,
             (void*)F.details, kM_init},
            {"_ZN5CFont21UsingJapaneseLanguageE", nullptr, nullptr,
             (void*)&F.flagJp, kM_lang | kM_init},
            {"_ZN5CFont20UsingRussianLanguageE", nullptr, nullptr,
             (void*)&F.flagRu, kM_lang | kM_init},
            {"_ZN5CFont19UsingKoreanLanguageE", nullptr, nullptr,
             (void*)&F.flagKo, kM_lang | kM_init},
            {"_ZN5CFont18UsingEFIGSLanguageE", nullptr, nullptr,
             (void*)&F.flagEfigs, kM_lang | kM_init},
            {"IsInitialized", "_Z13IsInitialized",
             "_ZL13IsInitialized", (void*)&F.isInit,
             kM_lang | kM_init},
            {"FrontEndMenuManager", "_Z19FrontEndMenuManager",
             nullptr, (void*)F.frontEnd, kM_init},
            {"RsGlobal", "_Z8RsGlobal", nullptr, (void*)F.rsGlobal,
             kM_init},
        };
        for (const Global& g : globals) {
            if (!(g.mask & want)) continue;
            bool found = false;
            patchName(side, g.name, g.value, found);
            patchName(side, g.alt, g.value, found);
            patchName(side, g.alt2, g.value, found);
            c.check(found,
                    (std::string("w102 slot GOT data ") +
                     (side ? "rev " : "orig ") + g.name)
                        .c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w102 GOT patch sink+global CFont");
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

} // namespace wave102

// ------------------------------------------------------------- cases
DT_TEST(wave102, w102_font_japanese,
        "_ZN5CFont18AddJapaneseTextureEv") {
    using namespace wave102;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_jp)) return;
    using Fn = void (*)();
    auto call = [&](int side) {
        reinterpret_cast<Fn>(f.fn[0][side])();
        dumpFlags();
    };
    script(c,
           {"state isInit=0 jp=1 ru=1 ko=1 efigs=1 "
            "sprite=texture,texture,texture"},
           {"AddStandardTexture", "SetTexture", "ReadMetFile"},
           "w102 japanese belum init noop", [&](int side) {
               g_fix[side].isInit = 0;
               call(side);
           });
    script(c,
           {"state isInit=1 jp=1 ru=1 ko=1 efigs=1"},
           {"AddStandardTexture", "SetTexture", "ReadMetFile"},
           "w102 japanese sudah jepang noop",
           [&](int side) { call(side); });
    script(c,
           {"CFont::AddStandardTexture[sink]()\n"
            "CSprite2d::SetTexture(Sprite2,"
            "\"Textures\\\\Fonts\\\\JapaneseFont.png\")\n"
            "ReadMetFile(\"Textures\\\\Fonts\\\\JapaneseFont.met\","
            "1024)",
            "state isInit=1 jp=1 ru=0 ko=0 efigs=0"},
           {"Delete"},
           "w102 japanese penuh", [&](int side) {
               Fixture& F = g_fix[side];
               F.flagJp = 0;
               F.sprite[2] = nullptr;
               call(side);
           });
}

DT_TEST(wave102, w102_font_standard,
        "_ZN5CFont18AddStandardTextureEv") {
    using namespace wave102;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_std)) return;
    using Fn = void (*)();
    auto call = [&](int side) {
        reinterpret_cast<Fn>(f.fn[1][side])();
        dumpFlags();
    };
    const char* full =
        "CTxdStore::AddTxdSlot(\"fonts\",\"txd\",0)->41\n"
        "CTxdStore::LoadTxd(41,\"MODELS/FONTS.TXD\")\n"
        "CTxdStore::AddRef(41)\n"
        "CTxdStore::PushCurrentTxd()\n"
        "CTxdStore::SetCurrentTxd(41,null)\n"
        "CSprite2d::SetTexture(Sprite0,\"font2\",\"font2m\")\n"
        "CSprite2d::SetTexture(Sprite1,\"font1\",\"font1m\")\n"
        "CTxdStore::PopCurrentTxd()";
    script(c, {"sprite=texture,texture,texture"},
           {"AddTxdSlot", "SetTexture"},
           "w102 standard dua texture earlyout",
           [&](int side) { call(side); });
    script(c, {full, "sprite=texture,texture,texture"}, {"Delete"},
           "w102 standard satu null penuh", [&](int side) {
               g_fix[side].sprite[1] = nullptr;
               call(side);
           });
    script(c, {full, "sprite=texture,texture,null"}, {"Delete"},
           "w102 standard dua null penuh", [&](int side) {
               Fixture& F = g_fix[side];
               F.sprite[0] = F.sprite[1] = F.sprite[2] = nullptr;
               call(side);
           });
}

DT_TEST(wave102, w102_font_efigs, "_ZN5CFont12AddEFIGSFontEv") {
    using namespace wave102;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_efigs)) return;
    using Fn = void (*)();
    auto call = [&](int side) {
        reinterpret_cast<Fn>(f.fn[2][side])();
        dumpFlags();
    };
    script(c, {"state isInit=0 jp=1 ru=1 ko=1 efigs=1"},
           {"AddStandardTexture", "Delete"},
           "w102 efigs belum init noop", [&](int side) {
               g_fix[side].isInit = 0;
               call(side);
           });
    script(c, {"state isInit=1 jp=1 ru=1 ko=1 efigs=1"},
           {"AddStandardTexture", "Delete"},
           "w102 efigs sudah efigs noop",
           [&](int side) { call(side); });
    script(c,
           {"CFont::AddStandardTexture[sink]()\n"
            "CSprite2d::Delete(Sprite2)",
            "state isInit=1 jp=0 ru=0 ko=0 efigs=1 "
            "sprite=texture,texture,null"},
           {"SetTexture", "ReadMetFile"}, "w102 efigs penuh",
           [&](int side) {
               g_fix[side].flagEfigs = 0;
               call(side);
           });
}

DT_TEST(wave102, w102_font_russian,
        "_ZN5CFont17AddRussianTextureEv") {
    using namespace wave102;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_ru)) return;
    using Fn = void (*)();
    auto call = [&](int side) {
        reinterpret_cast<Fn>(f.fn[3][side])();
        dumpFlags();
    };
    script(c, {"state isInit=0 jp=0 ru=1 ko=0 efigs=0"},
           {"AddStandardTexture", "SetTexture", "ReadMetFile"},
           "w102 russian belum init quirk flag", [&](int side) {
               Fixture& F = g_fix[side];
               F.isInit = 0;
               F.flagJp = F.flagRu = F.flagKo = F.flagEfigs = 0;
               call(side);
           });
    script(c, {"state isInit=1 jp=1 ru=1 ko=1 efigs=1"},
           {"AddStandardTexture", "SetTexture", "ReadMetFile"},
           "w102 russian sudah rusia noop",
           [&](int side) { call(side); });
    script(c,
           {"CFont::AddStandardTexture[sink]()\n"
            "ReadMetFile(\"Textures\\\\Fonts\\\\RussianFont.met\","
            "512)\n"
            "CSprite2d::SetTexture(Sprite2,"
            "\"Textures\\\\Fonts\\\\RussianFont.png\")",
            "state isInit=1 jp=0 ru=1 ko=0 efigs=0"},
           {"Delete"}, "w102 russian penuh", [&](int side) {
               Fixture& F = g_fix[side];
               F.flagRu = 0;
               F.sprite[2] = nullptr;
               call(side);
           });
}

DT_TEST(wave102, w102_font_load, "_ZN5CFont14LoadFontValuesEv") {
    using namespace wave102;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_load)) return;
    using Fn = void (*)();
    auto call = [&](int side) {
        reinterpret_cast<Fn>(f.fn[4][side])();
        dumpSize();
    };
    script(c,
           {"CFileMgr::SetDir(\"\")\n"
            "CFileMgr::OpenFile(\"DATA\\\\FONTS.DAT\",\"rb\")"
            "->0x1234",
            "CFileLoader::LoadLine(0x1234)->\"[TOTAL_FONTS]\"",
            "CFileLoader::LoadLine(0x1234)->\"[PROP]\"",
            "CFileLoader::LoadLine(0x1234)->\"[UNPROP]\"",
            "CFileLoader::LoadLine(0x1234)->null\n"
            "CFileMgr::CloseFile(0x1234)",
            "state size0 x0=165 x7=165 x8=165 x100=165 x207=165 "
            "sum=34320 xD0=44 nonProp=255",
            "state size1 x0=5 x7=26 x8=29 x100=49 x207=114 "
            "sum=23896 xD0=77 nonProp=33"},
           {"AddTxdSlot"}, "w102 load skrip penuh",
           [&](int side) {
               g_lines = {"# komentar", "", "[TOTAL_FONTS]", "2",
                          "[FONT_ID]", "1",
                          "[REPLACEMENT_SPACE_CHAR]", "77", "[PROP]"};
               for (int row = 0; row < 26; ++row) {
                   std::string line;
                   for (int col = 0; col < 8; ++col) {
                       if (col) line += "  ";
                       line += num((row * 8 + col) * 3 + 5);
                   }
                   g_lines.push_back(line);
               }
               g_lines.insert(g_lines.end(),
                              {"[UNPROP]", "33", "[ASING]", "9",
                               "[FONT_ID]", "0",
                               "[REPLACEMENT_SPACE_CHAR]", "300",
                               "[UNPROP]", "-1"});
               call(side);
           });
    script(c,
           {"CFileLoader::LoadLine(0x1234)->null\n"
            "CFileMgr::CloseFile(0x1234)",
            "state size0 x0=165 x7=165 x8=165 x100=165 x207=165 "
            "sum=34320 xD0=165 nonProp=165",
            "state size1 x0=165 x7=165 x8=165 x100=165 x207=165 "
            "sum=34320 xD0=165 nonProp=165"},
           {"[PROP]"}, "w102 load eof langsung", [&](int side) {
               g_lines = {};
               call(side);
           });
}

DT_TEST(wave102, w102_font_shutdown, "_ZN5CFont8ShutdownEv") {
    using namespace wave102;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_shutdown)) return;
    using Fn = void (*)();
    auto call = [&](int side) {
        reinterpret_cast<Fn>(f.fn[5][side])();
        dumpFlags();
        dumpPs2();
    };
    script(c,
           {"CSprite2d::Delete(Sprite0)\n"
            "CSprite2d::Delete(Sprite1)\n"
            "CTxdStore::FindTxdSlot(\"fonts\")->41\n"
            "CTxdStore::RemoveTxdSlot(41)\n"
            "CSprite2d::Delete(PS2Sprite1)\n"
            "CSprite2d::Delete(PS2Sprite2)\n"
            "CSprite2d::Delete(PS2Sprite3)\n"
            "CSprite2d::Delete(PS2Sprite4)\n"
            "CTxdStore::FindTxdSlot(\"ps2btns\")->42\n"
            "CTxdStore::RemoveTxdSlot(42)",
            "sprite=null,null,texture",
            "state ps2=texture,null,null,null,null,texture,"
            "texture,texture,texture,texture,texture,texture,"
            "texture,texture,texture"},
           {"Delete(Sprite2)", "Delete(PS2Sprite0)",
            "Delete(PS2Sprite5)", "SetTexture"},
           "w102 shutdown penuh quirk sprite",
           [&](int side) { call(side); });
}

DT_TEST(wave102, w102_font_initialise,
        "_ZN5CFont10InitialiseEv") {
    using namespace wave102;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_init)) return;
    using Fn = void (*)();
    auto call = [&](int side) {
        reinterpret_cast<Fn>(f.fn[6][side])();
        dumpFlags();
        dumpDetails();
        dumpPs2();
    };
    const char* tail =
        "CFont::LoadFontValues[sink]()\n"
        "CTxdStore::AddTxdSlot(\"ps2btns\",\"txd\",0)->42\n"
        "CTxdStore::LoadTxd(42,\"MODELS\\\\PCBTNS.TXD\")\n"
        "CTxdStore::AddRef(42)\n"
        "CTxdStore::PushCurrentTxd()\n"
        "CTxdStore::SetCurrentTxd(42,null)\n"
        "CSprite2d::SetTexture(PS2Sprite1,\"up\",\"upA\")\n"
        "CSprite2d::SetTexture(PS2Sprite2,\"down\",\"downA\")\n"
        "CSprite2d::SetTexture(PS2Sprite3,\"left\",\"leftA\")\n"
        "CSprite2d::SetTexture(PS2Sprite4,\"right\",\"rightA\")\n"
        "CTxdStore::PopCurrentTxd()";
    const char* state =
        "state isInit=1 jp=0 ru=0 ko=0 efigs=0";
    const char* details =
        "state details color=255,255,255,0 scaleX=0.540000 "
        "scaleY=1.000000 slope=0.000000 "
        "slopeRef=1920.000000,0.000000 justify=0 centre=0 "
        "rightJustify=0 background=0,0 proportional=1 shadow=7 "
        "alphaFade=255.000000 bgColor=128,128,128,128 "
        "wrapEnd=1920.000000 centrex=1920.000000 "
        "rightWrap=0.000000 style=0 extra=0 dropAmount=0 "
        "dropColor=1,2,3,4 edge=0,0";
    auto seedInit = [&](int side, uint8_t language) {
        Fixture& F = g_fix[side];
        F.isInit = 0;
        F.frontEnd[0x48] = language;
        for (int i = 0; i < 15; ++i) F.ps2[i] = nullptr;
    };
    script(c,
           {std::string("CFont::AddRussianTexture[sink]()\n") + tail,
            state, details,
            "state ps2=null,texture,texture,texture,texture,null,"
            "null,null,null,null,null,null,null,null,null"},
           {"AddJapaneseTexture", "AddEFIGSFont"},
           "w102 initialise bahasa rusia", [&](int side) {
               seedInit(side, 5);
               call(side);
           });
    script(c,
           {std::string("CFont::AddJapaneseTexture[sink]()\n") + tail,
            state, details},
           {"AddRussianTexture", "AddEFIGSFont"},
           "w102 initialise bahasa jepang", [&](int side) {
               seedInit(side, 6);
               call(side);
           });
    script(c,
           {std::string("CFont::AddEFIGSFont[sink]()\n") + tail,
            state, details},
           {"AddRussianTexture", "AddJapaneseTexture"},
           "w102 initialise bahasa efigs", [&](int side) {
               seedInit(side, 1);
               call(side);
           });
}
