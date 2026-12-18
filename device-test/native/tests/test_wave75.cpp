// Differential A/B wave 75: upgrade parsial gelombang 45 --
// cluster sisa kecil lintas slice termurah berikutnya
// (8 simbol, 2876 byte: RtCharsetBufferFlush,
// CPed::DeadPedMakesTyresBloody, CAESound::SetPosition,
// CPathFind::RecordNodesInCircle, CSprite2d::SetTexture,
// SurfaceInfos_c::LoadSurfaceAudioInfos,
// RtCharsetPrintBuffered, RtCharsetSetColors).
// HEAD 1c02ad6 (wave74), verified 12.636/18.265.
//
// Asal parsial: proposals/renderware/skin-hanim-tools.md
// Flush/PrintBuffered/SetColors P (buffer charset + render
// state/GL + image/raster hidup), pedvehicle/03-ped-core.md
// DeadPedMakesTyresBloody parsial (daftar vehicle sector
// hidup), worldaudio/10-audio-hardware-sound-oal.md
// CAESound::SetPosition P (seed TheCamera/CTimer per sisi),
// platform/06-pathfind-vehrec.md RecordNodesInCircle
// LANGSUNG graf sintetis (draft proposal belum terintegrasi,
// belum diklaim DT_TEST), worldaudio/03-world-postfx-
// sprite.md CSprite2d::SetTexture P (texture dict/TXD +
// file png/image/raster), coremath/g05-cworld.md
// LoadSurfaceAudioInfos B (file data\surfaud.dat). Semua
// alasan itu gugur dengan perekam GOT pola wave37-74: 26
// sink wajib diganti perekam preset/queue lewat slot GOT
// di kedua DSO (kandidat nama mangled ledger + awalan
// "rev_" untuk sisi rev; semua slot yang ditemukan
// dipatch) dan 7 global data dialihkan lewat slot GOT-nya
// ke storage fabrikasi per sisi (_rtgBuffer,
// RwEngineInstance, TheCamera, CTimer::m_FrameCounter,
// CTimer::m_snTimeInMilliseconds,
// CWorld::ms_nCurrentScanCode, CWorld::ms_aRepeatSectors).
// Setup per case hanya mematch sink/global mask case itu,
// jadi slot yang hilang hanya menggagalkan case terkait.
// Klaim tetap hanya simbol yang dipanggil literal pada
// cabang pembentuk badannya. Flush internal yang dipanggil
// PrintBuffered/SetColors TIDAK dipatch: badan flush
// masing-masing sisi jalan dan teramati lewat perekam
// render-state/indexed + state _rtgBuffer fabrikasi, jadi
// urutan flush-sebelum-kerja ikut terbukti tanpa mengklaim
// flush dari case lain. CharsetProcessString statik yang
// di-inline kedua sisi juga tidak dipatch: deterministik
// dari kamera/framebuffer/charset fabrikasi + perekam
// _rtCharsetAtariFontGet/RwIm2DGetNearScreenZ, vertex/
// index hasil adalah bukti kedua sisi; function-static
// `space`-nya tanpa GOT dibuktikan lewat urutan skrip
// dalam satu case (hideSpace=1 dulu menyembunyikan spasi,
// sesudah hideSpace=0 spasi selalu digambar -- quirk),
// evolusi statik kedua DSO identik karena urutan panggilan
// per sisi sama. Tabel glyph SetColors internal kedua
// sisi dibuktikan lewat hash pixel + byte tile terpilih
// di buffer fabrikasi. strlen/strcmp/strrchr/memcpy/
// sscanf libc yang sama tidak dipatch, hasilnya teramati
// di log sink/state. Tidak ada GL/kamera/ped/vehicle/
// texture/file/stream hidup: semua yang disentuh badan
// adalah log perekam + storage fabrikasi (buffer charset
// initialised+0x00/charSet+0x08/numChars+0x10/vertices
// +0x18/indices+0x20, vertex stride 0x1C, raster width
// +0x18/height+0x1C, engine curCamera+0x00/strlen+0x220,
// kamera frameBuffer+0x80/nearPlane+0xA8, placeable
// translate+0x08/m_pMat+0x18/matrix t+0x30, sound pos
// +0x30/last+0x3C/frame+0x48/time+0x4C/lastTime+0x50/
// dist+0x54/lastDist+0x58, pathfind pNodes+0x1008/
// NumNodes+0x1FC8/NumNodesCarNodes+0x20E8, node stride
// 0x28 coors+0x10/flag+0x20/+0x21, sprite mpTexture+0x00,
// texture refCount+0x64, image stride+0x10/cpPixels+0x18/
// palette+0x20, surface entry stride 0x0C di this+0x90).
// Semantik perekam yang memutasi dinyatakan eksplisit:
// RwRenderStateGet menulis nilai simpanan preset (state 1
// pointer OTHER, state 20 bit pola tinggi untuk bukti
// zero-extend restore), _rtCharsetAtariFontGet mengisi
// desc/rasSize preset, engine-strlen mencatat lalu
// mengembalikan strlen asli, RwImageAllocatePixels
// memasang stride/cpPixels/palette fabrikasi berpola
// 0xEE, RwImageFindRasterFormat mengisi format preset,
// LoadLine mengembalikan baris fabrikasi preset per queue
// (atau null), GetSurfaceIdFromName mengembalikan id
// preset per queue; perekam lain hanya mencatat dan
// mengembalikan objek fabrikasi preset/null per queue.
// Perilaku di seberang sink (render-state/GL sungguhan,
// isi sector vehicle, texture dict/file png sungguhan,
// raster/image sungguhan, file surfaud sungguhan) bukan
// badan fungsi-fungsi ini dan tidak diklaim; model-check
// hadir+absen per skrip memastikan kedua sisi yang
// sama-sama no-op/gagal seeding tidak lulus diam-diam.
//
// Ditolak: seluruh daftar hindari wave39-74 tetap
// (CCheat, NVEvent, RwIm2D/CFont sebagai keluarga renderer
// hidup -- Flush/PrintBuffered di sini hanya badan
// RtCharset-nya dengan sink render-state/indexed direkam,
// jpeg, deflate, png_image, mpg123, OpenAL/OAL, NvAPK,
// RQ, CdStream/CStreaming, Emu/Impl/ES2Shader,
// InteriorShop/BreakObject/clouds/fluff, Rs*/skeleton,
// baintogl, RQES2, CGlass/C3dMarkers/CMirrors, im3dpipe,
// callback traversal, CustomBuilding, RwRenderState
// sebagai badan, OpenGLLights, CShadowCamera/
// RealTimeShadow/specialfx, TextureDatabase, PlantMgr/
// PostEffects/WaterLevel, Grass, CarPlate, CFileLoader,
// CAEAudioHardware, p2core, ProcObjects, MP3Bank,
// AEStream, ColStore/IplStore, Shopping, D0, CRope,
// CCollision, CAEPedSpeech, Interior, CPlayerInfo, Fire/
// Projectile/Coronas, Events/Main/Entity/Renderer/World,
// HandObject/PedModelInfo/ClumpLoad/Roadsign/MobileMenu,
// nested Init, loader Init_overlay, sisa besar CObject/
// CCarCtrl/CCamera/CCam/ModelInfo/Models/Vehicle/Audio/
// Radio, LoadPathSplines, CWeapon/CShadows/CPhysical
// mahal, CopyObjectsCB, CMemoryMgr::InternalRealloc,
// CGridRef::Init, gate/skeleton kecil yang sudah ditolak
// wave61-74 di header file-file itu). Pembanding termurah
// dinilai ulang dari ledger sesudah wave74: cluster ini
// 8/2876 (340+344+360+364+364+364+368+372) adalah 8
// simbol jujur terkecil berikutnya. Yang setara/lebih
// kecil di antara anggotanya ditolak satu-satu: CCheat/
// CPostEffects/callback lighting GL 340, CCarCtrl/
// CMirrors/CRenderer/CVehicleModelInfo/EchoUpdate OAL/
// _rwOpenGLNativeTextureWrite 344, CAEPedSpeech/CWeapon/
// CWorld/_tr_stored_block deflate 352, CFileLoader/
// CStreaming/OALBuffer 356, CAEAudioHardware/CAEPedSpeech/
// CCarCtrl/CCollision/CShadowCamera/emu_glReadPixels
// Emu-GL 360, CGrassRenderer/_rwCameraValOpen (modul
// kamera RW, state engine lebih mahal dari 3 anggota 364
// terpilih) 364, CCarCtrl/CRenderer/CRope/RQ_Command 368,
// CCustomCarPlateMgr/InteriorGroup_c/png_write_image_16bit
// 372. Berikutnya sesudah cluster ini:
// CDecisionMaker::CDecisionMaker 376, CStats::Init 376,
// CStats::LoadStatUpdateConditions 376 (sesudah yang
// ditolak 376-392: CCollision/CPedModelInfo, Custom-
// Building/CFileLoader/alSource OAL, C3dMarker/CCarCtrl/
// CShadows/CVehicleModelInfo/CWaterLevel/raster-OpenGL/
// jpeg, CBugstarPC::ReadConfigData 388 file-config cwd
// belum terbukti, CPedStats::LoadPedStats 392 file).
//
// Klaim file ini: 8 simbol, 8 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger +
// status-overrides.csv + seluruh native/tests/*.cpp
// dengan regex gen_includes.py saat file ini ditulis:
// sisa belum-terklaim 1.649 baris / 1.625 nama unik,
// klaim qualified hanya menutup baris alamatnya; sesudah
// file ini 1.641 baris / 1.617 nama), dipanggil literal
// di body case-nya pada cabang pembentuk badannya:
//   w75_charset_flush  RtCharsetBufferFlush 0x28A1B4
//   w75_dead_tyres     CPed::DeadPedMakesTyresBloody
//                      0x67E79C
//   w75_sound_pos      CAESound::SetPosition 0x4832B0
//   w75_record_circle  CPathFind::RecordNodesInCircle
//                      0x3DE7D4
//   w75_sprite_texture CSprite2d::SetTexture 0x6ECCE8
//   w75_surface_audio  SurfaceInfos_c::
//                      LoadSurfaceAudioInfos 0x500588
//   w75_charset_print  RtCharsetPrintBuffered 0x28A308
//   w75_charset_colors RtCharsetSetColors 0x28AA94
//
// Cakupan cabang:
// - Flush: numChars=0 return 1 tanpa sink render, buffer
//   numChars/charSet dibersihkan, initialised/vertex/index
//   pointer utuh; numChars=3 save state 6,8,10,11,1,9,20,
//   set 6=0,8=0,9=1,1=charset,10=5,11=6,20=1, indexed
//   primitif 3 (12 vertex/18 index, hash isi), restore
//   urutan save dengan nilai negatif sign-extended dan
//   state 20 zero-extended, return 1, buffer bersih.
// - DeadPedMakesTyresBloody: pos translate, sektor
//   x/y 59..60 (indeks repeat 187,188,203,204 urutan y-x),
//   scan-code naik; pos matrix menang atas translate,
//   cap sektor 119 + clamp bawah 0 (indeks 7), scan-code
//   0xFFFF -> ClearScanCodes lalu 1; y sangat negatif
//   yLo>yHi return sesudah clear/scan=1 tanpa sector;
//   x sangat negatif loop dalam kosong tanpa sector;
//   batas sektor 118/119 x 0/1 y (indeks 6,7,22,23).
// - CAESound::SetPosition: frame belum pernah diisi (0)
//   pos/last/dist/lastDist/frame/time/lastTime semua
//   diisi, jarak ke kamera translate; frame sama hanya
//   pos/dist/time berubah, last utuh, kamera matrix
//   menang atas translate; frame lama menggulung
//   pos/dist/time ke last sebelum menulis baru; hash
//   seluruh objek membuktikan field lain utuh.
// - RecordNodesInCircle: type car vs ped range beda,
//   region null dilewati, avoid switched-off/already-
//   found, water cocok/tidak, batas jarak == radius
//   dikecualikan (ketat <), radius negatif sama dengan
//   positif (kuadrat), radius 0 tanpa hasil, cap num
//   berhenti dini, quirk num=0 (node pertama tersisih
//   return 0 langsung; node pertama masuk tetap menulis
//   dan lanjut), sentinel hasil sesudah count utuh.
// - CSprite2d::SetTexture: Delete texture lama selalu
//   dulu; nama null berhenti; len<4 dan suffix bukan
//   "png" persis (termasuk .PNG) RwTextureRead(name,null)
//   tanpa bump refCount; "xpng" lolos suffix tanpa titik;
//   jalur png pathname->RtPNGImageRead->destroy pathname
//   ->find-format->raster-create format preset->
//   set-from-image->texture-create, slash memberi
//   SetName basename-minus-4, image destroy, mpTexture
//   baru refCount+1; texture-create null tetap SetName
//   (null) dan mpTexture null; raster-create null
//   diteruskan apa adanya.
// - LoadSurfaceAudioInfos: OpenFile("data\surfaud.dat",
//   "r"), baris #/kosong dilewati tanpa sscanf/id, 9 flag
//   audio ditulis sebagai bit 42..50 entry id preset
//   dengan truncasi 1-bit (2->0, 3/-1->1), bit lain pola
//   0xA5 utuh, id sama ditimpa baris berikutnya, id 208
//   (entry terakhir), LoadLine sampai null, CloseFile
//   handle yang sama.
// - RtCharsetPrintBuffered: string kosong return null
//   buffer utuh tanpa AtariFontGet; hideSpace=1 pertama
//   spasi disembunyikan (vertex/UV/index persis, x maju
//   melewati spasi), ganti charset flush buffer lama
//   dulu, hideSpace=0 menggambar spasi dan sesudah itu
//   hideSpace=1 tetap menggambar spasi (quirk statik),
//   clip kanan/atas/kiri vertex+UV, tak ada yang
//   tergambar numChars=0 charSet dibersihkan return
//   charset, char di bawah spasi glyph wrap tetap
//   digambar, chunk overflow remaining<length flush di
//   tengah lalu lanjut x maju desc.width*remaining,
//   remaining==length tetap flush lalu selesai bersih.
// - RtCharsetSetColors: argumen null mana pun
//   _rwerror(0x80000016)+RwErrorSet{0,kode} return null
//   tanpa image; sukses flush-if-target dulu (initialised
//   + charSet sama), image 128x128x8, palette[0]=back
//   palette[1]=fore, glyph 91 tile 9x15 LSB-first hash
//   pixel + byte tile terpilih, stride preset 128/200
//   dihormati, set-from-image lalu destroy, return
//   charset; bukan target/tidak initialised tanpa flush;
//   allocate gagal return null tanpa set-from-image tapi
//   destroy tetap; image-create null return null tanpa
//   allocate/destroy.
//
// Kalau slot GOT sink/global wajib mana pun tidak ada di
// salah satu DSO (panggilan langsung / nama slot di luar
// kandidat), setup case terkait gagal eksplisit: klaim
// tidak diturunkan ke bukti state-akhir saja dan simbol
// tetap reversed.
//
// BELUM TERBUKTI: belum di-build/dijalankan di perangkat
// (tugas worker: tulis saja, jangan build/run/commit);
// keberadaan slot GOT ke-26 sink wajib + 7 global di
// kedua DSO dan nama slot rev-nya belum terverifikasi
// tanpa run. Integrator: regen cases.inc/ledger.inc
// lewat device-test/tools/gen_includes.py. Case yang
// lulus menaikkan tepat simbol daftarnya; tidak ada yang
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

namespace wave75 {

// ---------------------------------------------------- outcome + fake
std::vector<std::string> g_out;
void out(const std::string& s) { g_out.push_back(s); }
std::string num(long long v) { return std::to_string(v); }
std::string unum(unsigned long long v) { return std::to_string(v); }
template <typename T> T rd(const void* p, size_t off) {
    T v;
    std::memcpy(&v, static_cast<const char*>(p) + off, sizeof v);
    return v;
}
template <typename T> void wr(void* p, size_t off, T v) {
    std::memcpy(static_cast<char*>(p) + off, &v, sizeof v);
}
std::string fnum(float v) {
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.1f", (double)v);
    return buf;
}
std::string gnum(float v) {
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.4f", (double)v);
    return buf;
}
std::string hex32(uint32_t v) {
    char buf[16];
    std::snprintf(buf, sizeof buf, "0x%08x", v);
    return buf;
}
std::string hexBytes(const unsigned char* p, size_t n) {
    std::string s;
    for (size_t i = 0; i < n; ++i) {
        char buf[4];
        std::snprintf(buf, sizeof buf, "%02x", p[i]);
        s += buf;
    }
    return s;
}
std::string hashBytes(const unsigned char* p, size_t n) {
    uint64_t h = 1469598103934665603ull;
    for (size_t i = 0; i < n; ++i) {
        h ^= p[i];
        h *= 1099511628211ull;
    }
    char buf[32];
    std::snprintf(buf, sizeof buf, "%016llx",
                  (unsigned long long)h);
    return buf;
}

struct Fixture {
    alignas(16) unsigned char rtg[0x28];
    alignas(16) unsigned char charsetA[0x48];
    alignas(16) unsigned char charsetB[0x48];
    alignas(16) unsigned char vertices[1024 * 4 * 0x1C];
    uint16_t indices[1024 * 6];
    alignas(16) unsigned char engineBlock[0x280];
    void* enginePtr = nullptr;
    alignas(16) unsigned char rwCamera[0xC0];
    alignas(16) unsigned char frameBuf[0x48];
    alignas(16) unsigned char ped[0x40];
    alignas(16) unsigned char matrix[0x40];
    uint16_t scanCode = 0;
    alignas(16) unsigned char repeatSectors[256 * 0x18];
    alignas(16) unsigned char theCamera[0x40];
    alignas(16) unsigned char camMatrix[0x40];
    alignas(16) unsigned char sound[0x80];
    uint32_t frameCounter = 0;
    uint32_t timerMs = 0;
    alignas(16) unsigned char pathFind[0x4CA8];
    alignas(16) unsigned char nodesA[8 * 0x28];
    alignas(16) unsigned char nodesB[8 * 0x28];
    uint32_t results[16];
    alignas(16) unsigned char sprite[0x10];
    alignas(16) unsigned char texOld[0x68];
    alignas(16) unsigned char texNew[0x68];
    alignas(16) unsigned char texRead[0x68];
    alignas(16) unsigned char rasterNew[0x48];
    alignas(16) unsigned char image[0x28];
    alignas(16) unsigned char pixels[32768];
    alignas(16) unsigned char palette[1024];
    char pathname[160];
    char nameBuf[128];
    alignas(16) unsigned char surface[0xA5C];
    char lines[8][160];
    unsigned char fore[4];
    unsigned char back[4];
    alignas(16) unsigned char other[0x40];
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
        {F.rtg, sizeof F.rtg, "RTG"},
        {F.charsetA, sizeof F.charsetA, "CHARSETA"},
        {F.charsetB, sizeof F.charsetB, "CHARSETB"},
        {F.vertices, sizeof F.vertices, "VERTICES"},
        {reinterpret_cast<const unsigned char*>(F.indices),
         sizeof F.indices, "INDICES"},
        {F.engineBlock, sizeof F.engineBlock, "ENGINE"},
        {F.rwCamera, sizeof F.rwCamera, "RWCAMERA"},
        {F.frameBuf, sizeof F.frameBuf, "FRAMEBUF"},
        {F.ped, sizeof F.ped, "PED"},
        {F.matrix, sizeof F.matrix, "MATRIX"},
        {F.repeatSectors, sizeof F.repeatSectors, "REPEAT"},
        {F.theCamera, sizeof F.theCamera, "THECAMERA"},
        {F.camMatrix, sizeof F.camMatrix, "CAMMATRIX"},
        {F.sound, sizeof F.sound, "SOUND"},
        {F.pathFind, sizeof F.pathFind, "PATHFIND"},
        {F.nodesA, sizeof F.nodesA, "NODESA"},
        {F.nodesB, sizeof F.nodesB, "NODESB"},
        {reinterpret_cast<const unsigned char*>(F.results),
         sizeof F.results, "RESULTS"},
        {F.sprite, sizeof F.sprite, "SPRITE"},
        {F.texOld, sizeof F.texOld, "TEXOLD"},
        {F.texNew, sizeof F.texNew, "TEXNEW"},
        {F.texRead, sizeof F.texRead, "TEXREAD"},
        {F.rasterNew, sizeof F.rasterNew, "RASTERNEW"},
        {F.image, sizeof F.image, "IMAGE"},
        {F.pixels, sizeof F.pixels, "PIXELS"},
        {F.palette, sizeof F.palette, "PALETTE"},
        {reinterpret_cast<const unsigned char*>(F.pathname),
         sizeof F.pathname, "PATHNAME"},
        {reinterpret_cast<const unsigned char*>(F.nameBuf),
         sizeof F.nameBuf, "NAMEBUF"},
        {F.surface, sizeof F.surface, "SURFACE"},
        {reinterpret_cast<const unsigned char*>(F.lines),
         sizeof F.lines, "LINES"},
        {F.fore, sizeof F.fore, "FORE"},
        {F.back, sizeof F.back, "BACK"},
        {F.other, sizeof F.other, "OTHER"},
    };
    for (const Range& r : ranges) {
        if (q < r.base || q >= r.base + r.n) continue;
        size_t sub = q - r.base;
        std::string t = r.name;
        if (sub) {
            char buf[32];
            std::snprintf(buf, sizeof buf, "+0x%zx", sub);
            t += buf;
        }
        return t;
    }
    return "BADPTR";
}

// ------------------------------------------------------- preset sink
struct Queue {
    std::vector<long long> v;
    size_t i = 0;
    bool armed = false;
    void set(std::vector<long long> vals) {
        v = vals;
        i = 0;
        armed = true;
    }
    long long next(long long def, std::string& mark) {
        if (!armed) return def;
        if (i >= v.size()) { mark = ":EMPTY"; return def; }
        return v[i++];
    }
};
struct Preset {
    Queue imagePick;    // 0=null, 1=IMAGE
    Queue allocPick;    // 0=gagal, 1=sukses
    Queue texReadPick;  // 0=null, 1=TEXREAD
    Queue pngPick;      // 0=null, 1=IMAGE
    Queue rasterPick;   // 0=null, 1=RASTERNEW
    Queue texCreatePick;// 0=null, 1=TEXNEW
    Queue surfaceId;    // id entry preset
    Queue linePick;     // indeks baris, -1=null
    Queue formatVals;   // 4 int per FindRasterFormat
    int32_t desc[7] = {8, 14, 9, 15, 91, 14, 7};
    int32_t rasSize = 128;
    int32_t imageStride = 128;
    size_t imageHashLen = 0;
    uint64_t handle = 0xABC0;
};
Preset g_pre;
void resetRun() {
    g_out.clear();
    g_pre = Preset{};
}
long long qnext(Queue& q, long long def, std::string& mark) {
    return q.next(def, mark);
}
std::string strArg(const char* s) {
    if (!s) return "null";
    return std::string("\"") + s + "\"";
}

// ---------------------------------------------------------- perekam
int32_t rec_RenderStateGet(int32_t state, void* value) {
    std::string shown;
    if (state == 1) {
        wr<void*>(value, 0, g_fix[g_side].other);
        shown = "OTHER";
    } else {
        int32_t v = state == 6 ? -3 : state == 8 ? 12
                    : state == 10 ? 13 : state == 11 ? 14
                    : state == 9 ? 15
                    : state == 20 ? (int32_t)0xFFFFFFF0u : 99;
        wr<int32_t>(value, 0, v);
        shown = num(v);
    }
    out("RwRenderStateGet(" + num(state) + ")->" + shown);
    return 1;
}
int32_t rec_RenderStateSet(int32_t state, void* value) {
    std::string shown = state == 1
        ? tagPtr(value)
        : num((long long)(int64_t)(intptr_t)value);
    out("RwRenderStateSet(" + num(state) + "," + shown + ")->1");
    return 1;
}
int32_t rec_Im2DIndexed(int32_t prim, void* verts, int32_t numVerts,
                        uint16_t* indices, int32_t numIndices) {
    Fixture& F = g_fix[g_side];
    size_t vBytes = numVerts > 0 ? (size_t)numVerts * 0x1C : 0;
    if (vBytes > sizeof F.vertices) vBytes = sizeof F.vertices;
    size_t iBytes = numIndices > 0 ? (size_t)numIndices * 2 : 0;
    if (iBytes > sizeof F.indices) iBytes = sizeof F.indices;
    out("RwIm2DRenderIndexedPrimitive(" + num(prim) + "," +
        tagPtr(verts) + "," + num(numVerts) + "," +
        tagPtr(indices) + "," + num(numIndices) + ") vhash=" +
        hashBytes(static_cast<const unsigned char*>(verts),
                  vBytes) +
        " ihash=" +
        hashBytes(reinterpret_cast<const unsigned char*>(indices),
                  iBytes) +
        "->1");
    return 1;
}
float rec_NearScreenZ() {
    out("RwIm2DGetNearScreenZ()->0.2500");
    return 0.25f;
}
void* rec_AtariFontGet(void* desc, int32_t* rasSize) {
    for (int i = 0; i < 7; ++i)
        wr<int32_t>(desc, (size_t)i * 4, g_pre.desc[i]);
    *rasSize = g_pre.rasSize;
    out("AtariFontGet(desc=[" + num(g_pre.desc[0]) + "," +
        num(g_pre.desc[1]) + "," + num(g_pre.desc[2]) + "," +
        num(g_pre.desc[3]) + "," + num(g_pre.desc[4]) + "," +
        num(g_pre.desc[5]) + "," + num(g_pre.desc[6]) +
        "],rasSize=" + num(g_pre.rasSize) + ")->OTHER");
    return g_fix[g_side].other;
}
int32_t rec_EngineStrlen(const char* s) {
    size_t n = std::strlen(s);
    out("engineStrlen(" +
        (n <= 16 ? strArg(s) : "len=" + unum(n)) + ")->" +
        unum(n));
    return (int32_t)n;
}
int32_t rec_RwError(int32_t code, ...) {
    out("_rwerror(" + hex32((uint32_t)code) + ")->0x1234");
    return 0x1234;
}
void rec_ErrorSet(void* error) {
    out("RwErrorSet(plugin=" + num(rd<int32_t>(error, 0x00)) +
        ",code=" + hex32((uint32_t)rd<int32_t>(error, 0x04)) +
        ")");
}
void* rec_ImageCreate(int32_t w, int32_t h, int32_t depth) {
    std::string mark;
    long long pick = qnext(g_pre.imagePick, 1, mark);
    void* ret = pick ? (void*)g_fix[g_side].image : nullptr;
    if (ret) {
        wr<int32_t>(ret, 0x04, w);
        wr<int32_t>(ret, 0x08, h);
        wr<int32_t>(ret, 0x0C, depth);
    }
    out("RwImageCreate(" + num(w) + "," + num(h) + "," +
        num(depth) + ")->" + tagPtr(ret) + mark);
    return ret;
}
void* rec_ImageAllocatePixels(void* image) {
    std::string mark;
    long long pick = qnext(g_pre.allocPick, 1, mark);
    Fixture& F = g_fix[g_side];
    if (pick) {
        wr<int32_t>(image, 0x10, g_pre.imageStride);
        wr<void*>(image, 0x18, F.pixels);
        wr<void*>(image, 0x20, F.palette);
        size_t fill = g_pre.imageStride > 0
            ? (size_t)g_pre.imageStride * 128 : 0;
        if (fill > sizeof F.pixels) fill = sizeof F.pixels;
        std::memset(F.pixels, 0xEE, fill);
        std::memset(F.palette, 0xEE, sizeof F.palette);
    }
    out("RwImageAllocatePixels(" + tagPtr(image) +
        ",stride=" + num(g_pre.imageStride) + ")->" +
        (pick ? tagPtr(image) : std::string("null")) + mark);
    return pick ? image : nullptr;
}
void* rec_RasterSetFromImage(void* raster, void* image) {
    Fixture& F = g_fix[g_side];
    size_t n = g_pre.imageHashLen;
    if (n > sizeof F.pixels) n = sizeof F.pixels;
    out("RwRasterSetFromImage(" + tagPtr(raster) + "," +
        tagPtr(image) + ") palette=" + hexBytes(F.palette, 8) +
        " phash=" + hashBytes(F.pixels, n) + "->" +
        tagPtr(raster));
    return raster;
}
int32_t rec_ImageDestroy(void* image) {
    out("RwImageDestroy(" + tagPtr(image) + ")->1");
    return 1;
}
void rec_ClearScanCodes() { out("CWorld::ClearScanCodes()"); }
void rec_MakeTyres(void* ped, void* list) {
    Fixture& F = g_fix[g_side];
    long long sector =
        (static_cast<const unsigned char*>(list) -
         F.repeatSectors) / 0x18;
    out("CPed::MakeTyresMuddySectorList(" + tagPtr(ped) +
        ",sector=" + num(sector) + ")");
}
int32_t rec_TextureDestroy(void* texture) {
    out("RwTextureDestroy(" + tagPtr(texture) + ")->1");
    return 1;
}
void* rec_TextureRead(const char* name, const char* mask) {
    std::string mark;
    long long pick = qnext(g_pre.texReadPick, 1, mark);
    void* ret = pick ? (void*)g_fix[g_side].texRead : nullptr;
    out("RwTextureRead(" + strArg(name) + "," + strArg(mask) +
        ")->" + tagPtr(ret) + mark);
    return ret;
}
char* rec_PathnameCreate(const char* name) {
    Fixture& F = g_fix[g_side];
    std::snprintf(F.pathname, sizeof F.pathname, "/data/%s",
                  name);
    out("RsPathnameCreate(" + strArg(name) + ")->" +
        strArg(F.pathname));
    return F.pathname;
}
void rec_PathnameDestroy(char* pathname) {
    out("RsPathnameDestroy(" + strArg(pathname) + ")");
}
void* rec_PngImageRead(const char* name) {
    std::string mark;
    long long pick = qnext(g_pre.pngPick, 1, mark);
    void* ret = pick ? (void*)g_fix[g_side].image : nullptr;
    out("RtPNGImageRead(" + strArg(name) + ")->" + tagPtr(ret) +
        mark);
    return ret;
}
int32_t rec_FindRasterFormat(void* image, int32_t type,
                             int32_t* a, int32_t* b, int32_t* cc,
                             int32_t* d) {
    std::string mark;
    int32_t vals[4];
    const int32_t defs[4] = {64, 32, 8, 4};
    int32_t* dsts[4] = {a, b, cc, d};
    for (int i = 0; i < 4; ++i) {
        vals[i] = (int32_t)qnext(g_pre.formatVals, defs[i], mark);
        *dsts[i] = vals[i];
    }
    out("RwImageFindRasterFormat(" + tagPtr(image) + "," +
        num(type) + ")->[" + num(vals[0]) + "," + num(vals[1]) +
        "," + num(vals[2]) + "," + num(vals[3]) + "]" + mark);
    return 1;
}
void* rec_RasterCreate(int32_t w, int32_t h, int32_t depth,
                       int32_t flags) {
    std::string mark;
    long long pick = qnext(g_pre.rasterPick, 1, mark);
    void* ret = pick ? (void*)g_fix[g_side].rasterNew : nullptr;
    if (ret) {
        wr<int32_t>(ret, 0x18, w);
        wr<int32_t>(ret, 0x1C, h);
        wr<int32_t>(ret, 0x20, depth);
    }
    out("RwRasterCreate(" + num(w) + "," + num(h) + "," +
        num(depth) + "," + num(flags) + ")->" + tagPtr(ret) +
        mark);
    return ret;
}
void* rec_TextureCreate(void* raster) {
    std::string mark;
    long long pick = qnext(g_pre.texCreatePick, 1, mark);
    void* ret = pick ? (void*)g_fix[g_side].texNew : nullptr;
    out("RwTextureCreate(" + tagPtr(raster) + ")->" +
        tagPtr(ret) + mark);
    return ret;
}
void* rec_TextureSetName(void* texture, const char* name) {
    out("RwTextureSetName(" + tagPtr(texture) + "," +
        strArg(name) + ")->" + tagPtr(texture));
    return texture;
}
uint64_t rec_OpenFile(const char* name, const char* mode) {
    out("CFileMgr::OpenFile(" + strArg(name) + "," +
        strArg(mode) + ")->0xabc0");
    return g_pre.handle;
}
char* rec_LoadLine(uint64_t file) {
    std::string mark;
    long long pick = qnext(g_pre.linePick, -1, mark);
    Fixture& F = g_fix[g_side];
    char* ret = (pick >= 0 && pick < 8) ? F.lines[pick] : nullptr;
    out("CFileLoader::LoadLine(" + unum(file) + ")->" +
        (ret ? "LINE" + num(pick) : std::string("null")) + mark);
    return ret;
}
void rec_CloseFile(uint64_t file) {
    out("CFileMgr::CloseFile(" + unum(file) + ")");
}
uint32_t rec_GetSurfaceId(void* self, char* name) {
    std::string mark;
    long long id = qnext(g_pre.surfaceId, 0, mark);
    out("SurfaceInfos_c::GetSurfaceIdFromName(" + tagPtr(self) +
        "," + strArg(name) + ")->" + num(id) + mark);
    return (uint32_t)id;
}

void seedBase(int side) {
    g_side = side;
    Fixture& F = g_fix[side];
    std::memset(static_cast<void*>(&F), 0x5A, sizeof F);
    wr<int32_t>(F.rtg, 0x00, 1);
    wr<void*>(F.rtg, 0x08, nullptr);
    wr<uint32_t>(F.rtg, 0x10, 0);
    wr<void*>(F.rtg, 0x18, F.vertices);
    wr<void*>(F.rtg, 0x20, F.indices);
    for (unsigned char* cs : {F.charsetA, F.charsetB}) {
        wr<int32_t>(cs, 0x18, 128);
        wr<int32_t>(cs, 0x1C, 128);
    }
    for (size_t i = 0; i < sizeof F.vertices; ++i)
        F.vertices[i] = (unsigned char)(i * 7 + 3);
    for (size_t i = 0; i < sizeof F.indices / 2; ++i)
        F.indices[i] = (uint16_t)i;
    F.enginePtr = F.engineBlock;
    wr<void*>(F.engineBlock, 0x00, F.rwCamera);
    wr<void*>(F.engineBlock, 0x220,
              reinterpret_cast<void*>(&rec_EngineStrlen));
    wr<void*>(F.rwCamera, 0x80, F.frameBuf);
    wr<float>(F.rwCamera, 0xA8, 2.0f);
    wr<int32_t>(F.frameBuf, 0x18, 100);
    wr<int32_t>(F.frameBuf, 0x1C, 50);
    wr<void*>(F.ped, 0x18, nullptr);
    wr<float>(F.ped, 0x08, 0.0f);
    wr<float>(F.ped, 0x0C, 0.0f);
    wr<float>(F.ped, 0x10, 0.0f);
    F.scanCode = 0;
    wr<void*>(F.theCamera, 0x18, nullptr);
    wr<float>(F.theCamera, 0x08, 0.0f);
    wr<float>(F.theCamera, 0x0C, 0.0f);
    wr<float>(F.theCamera, 0x10, 0.0f);
    F.frameCounter = 10;
    F.timerMs = 1000;
    std::memset(F.pathFind, 0, sizeof F.pathFind);
    std::memset(F.nodesA, 0, sizeof F.nodesA);
    std::memset(F.nodesB, 0, sizeof F.nodesB);
    for (int i = 0; i < 16; ++i) F.results[i] = 0xEEEEEEEEu;
    wr<void*>(F.sprite, 0x00, nullptr);
    wr<int32_t>(F.texOld, 0x64, 3);
    wr<int32_t>(F.texNew, 0x64, 7);
    wr<int32_t>(F.texRead, 0x64, 5);
    wr<int32_t>(F.image, 0x10, 16);
    wr<void*>(F.image, 0x18, F.pixels);
    wr<void*>(F.image, 0x20, F.palette);
    F.pathname[0] = '\0';
    F.nameBuf[0] = '\0';
    std::memset(F.surface, 0xA5, sizeof F.surface);
    for (int i = 0; i < 8; ++i) F.lines[i][0] = '\0';
    F.fore[0] = 1; F.fore[1] = 2; F.fore[2] = 3; F.fore[3] = 4;
    F.back[0] = 5; F.back[1] = 6; F.back[2] = 7; F.back[3] = 8;
}
std::string rtgState(int side) {
    Fixture& F = g_fix[side];
    return "rtg(init=" + num(rd<int32_t>(F.rtg, 0x00)) +
           ",charSet=" + tagPtr(rd<void*>(F.rtg, 0x08)) +
           ",numChars=" + unum(rd<uint32_t>(F.rtg, 0x10)) +
           ",verts=" + tagPtr(rd<void*>(F.rtg, 0x18)) +
           ",indices=" + tagPtr(rd<void*>(F.rtg, 0x20)) + ")";
}
std::string vertsState(int side, int first, int count) {
    Fixture& F = g_fix[side];
    std::string s = "verts=[";
    for (int i = 0; i < count; ++i) {
        const unsigned char* v = F.vertices + (first + i) * 0x1C;
        if (i) s += ";";
        s += "(" + gnum(rd<float>(v, 0x00)) + "," +
             gnum(rd<float>(v, 0x04)) + ",z=" +
             gnum(rd<float>(v, 0x08)) + ",rhw=" +
             gnum(rd<float>(v, 0x0C)) + ",colour=" +
             hexBytes(v + 0x10, 4) + ",uv=" +
             gnum(rd<float>(v, 0x14)) + "," +
             gnum(rd<float>(v, 0x18)) + ")";
    }
    return s + "]";
}
std::string indicesState(int side, int first, int count) {
    Fixture& F = g_fix[side];
    std::string s = "indices=[";
    for (int i = 0; i < count; ++i) {
        if (i) s += ",";
        s += unum(F.indices[first + i]);
    }
    return s + "]";
}
std::string soundState(int side) {
    Fixture& F = g_fix[side];
    auto vec = [&](size_t off) {
        return "(" + fnum(rd<float>(F.sound, off)) + "," +
               fnum(rd<float>(F.sound, off + 4)) + "," +
               fnum(rd<float>(F.sound, off + 8)) + ")";
    };
    return "sound(pos=" + vec(0x30) + ",last=" + vec(0x3C) +
           ",frame=" + unum(rd<uint32_t>(F.sound, 0x48)) +
           ",time=" + unum(rd<uint32_t>(F.sound, 0x4C)) +
           ",lastTime=" + unum(rd<uint32_t>(F.sound, 0x50)) +
           ",dist=" + fnum(rd<float>(F.sound, 0x54)) +
           ",lastDist=" + fnum(rd<float>(F.sound, 0x58)) +
           ",hash=" + hashBytes(F.sound, sizeof F.sound) + ")";
}
std::string spriteState(int side) {
    Fixture& F = g_fix[side];
    return "sprite(mp=" + tagPtr(rd<void*>(F.sprite, 0x00)) +
           ",refOld=" + num(rd<int32_t>(F.texOld, 0x64)) +
           ",refNew=" + num(rd<int32_t>(F.texNew, 0x64)) +
           ",refRead=" + num(rd<int32_t>(F.texRead, 0x64)) + ")";
}
std::string surfaceEntry(int side, int id) {
    Fixture& F = g_fix[side];
    return "entry" + num(id) + "=" +
           hexBytes(F.surface + 0x90 + id * 0x0C, 0x0C);
}

// ------------------------------------------------------- GOT perekam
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

constexpr uint32_t kM_flush = 1u << 0;
constexpr uint32_t kM_dead = 1u << 1;
constexpr uint32_t kM_sound = 1u << 2;
constexpr uint32_t kM_record = 1u << 3;
constexpr uint32_t kM_sprite = 1u << 4;
constexpr uint32_t kM_surface = 1u << 5;
constexpr uint32_t kM_print = 1u << 6;
constexpr uint32_t kM_colors = 1u << 7;
constexpr uint32_t kM_render = kM_flush | kM_print | kM_colors;

struct Sink {
    const char* name;
    void* fn;
    uint32_t mask;
};
const Sink kSinks[] = {
    {"_Z16RwRenderStateGet13RwRenderStatePv",
     reinterpret_cast<void*>(&rec_RenderStateGet), kM_render},
    {"_Z16RwRenderStateSet13RwRenderStatePv",
     reinterpret_cast<void*>(&rec_RenderStateSet), kM_render},
    {"_Z28RwIm2DRenderIndexedPrimitive15RwPrimitiveType"
     "P14RwOpenGLVertexiPti",
     reinterpret_cast<void*>(&rec_Im2DIndexed), kM_render},
    {"_Z20RwIm2DGetNearScreenZv",
     reinterpret_cast<void*>(&rec_NearScreenZ), kM_print},
    {"_Z22_rtCharsetAtariFontGetP13RtCharsetDescPi",
     reinterpret_cast<void*>(&rec_AtariFontGet), kM_print},
    {"_Z8_rwerroriz", reinterpret_cast<void*>(&rec_RwError),
     kM_colors},
    {"_Z10RwErrorSetP7RwError",
     reinterpret_cast<void*>(&rec_ErrorSet), kM_colors},
    {"_Z13RwImageCreateiii",
     reinterpret_cast<void*>(&rec_ImageCreate), kM_colors},
    {"_Z21RwImageAllocatePixelsP7RwImage",
     reinterpret_cast<void*>(&rec_ImageAllocatePixels),
     kM_colors},
    {"_Z20RwRasterSetFromImageP8RwRasterP7RwImage",
     reinterpret_cast<void*>(&rec_RasterSetFromImage),
     kM_sprite | kM_colors},
    {"_Z14RwImageDestroyP7RwImage",
     reinterpret_cast<void*>(&rec_ImageDestroy),
     kM_sprite | kM_colors},
    {"_ZN6CWorld14ClearScanCodesEv",
     reinterpret_cast<void*>(&rec_ClearScanCodes), kM_dead},
    {"_ZN4CPed24MakeTyresMuddySectorListER8CPtrList",
     reinterpret_cast<void*>(&rec_MakeTyres), kM_dead},
    {"_Z16RwTextureDestroyP9RwTexture",
     reinterpret_cast<void*>(&rec_TextureDestroy), kM_sprite},
    {"_Z13RwTextureReadPKcS0_",
     reinterpret_cast<void*>(&rec_TextureRead), kM_sprite},
    {"_Z16RsPathnameCreatePKc",
     reinterpret_cast<void*>(&rec_PathnameCreate), kM_sprite},
    {"_Z17RsPathnameDestroyPc",
     reinterpret_cast<void*>(&rec_PathnameDestroy), kM_sprite},
    {"_Z14RtPNGImageReadPKc",
     reinterpret_cast<void*>(&rec_PngImageRead), kM_sprite},
    {"_Z23RwImageFindRasterFormatP7RwImageiPiS1_S1_S1_",
     reinterpret_cast<void*>(&rec_FindRasterFormat), kM_sprite},
    {"_Z14RwRasterCreateiiii",
     reinterpret_cast<void*>(&rec_RasterCreate), kM_sprite},
    {"_Z15RwTextureCreateP8RwRaster",
     reinterpret_cast<void*>(&rec_TextureCreate), kM_sprite},
    {"_Z16RwTextureSetNameP9RwTexturePKc",
     reinterpret_cast<void*>(&rec_TextureSetName), kM_sprite},
    {"_ZN8CFileMgr8OpenFileEPKcS1_",
     reinterpret_cast<void*>(&rec_OpenFile), kM_surface},
    {"_ZN11CFileLoader8LoadLineEy",
     reinterpret_cast<void*>(&rec_LoadLine), kM_surface},
    {"_ZN8CFileMgr9CloseFileEy",
     reinterpret_cast<void*>(&rec_CloseFile), kM_surface},
    {"_ZN14SurfaceInfos_c20GetSurfaceIdFromNameEPc",
     reinterpret_cast<void*>(&rec_GetSurfaceId), kM_surface},
};

struct Vec { float x, y, z; };
using FlushFn = int32_t (*)();
using DeadFn = void (*)(void*);
using SoundFn = void (*)(void*, Vec);
using RecordFn = int32_t (*)(void*, const Vec*, float, uint8_t,
                             int32_t, void*, bool, bool, bool,
                             bool, bool);
using SpriteFn = void (*)(void*, char*);
using SurfaceFn = void (*)(void*);
using PrintFn = void* (*)(void*, const char*, int32_t, int32_t,
                          int32_t);
using ColorsFn = void* (*)(void*, const void*, const void*);
struct Fns {
    FlushFn flush[2];
    DeadFn dead[2];
    SoundFn sound[2];
    RecordFn record[2];
    SpriteFn sprite[2];
    SurfaceFn surface[2];
    PrintFn print[2];
    ColorsFn colors[2];
};

bool setup(dt::Ctx& c, Sides& s, Fns& f, uint32_t want) {
    if (!c.pair("_Z20RtCharsetBufferFlushv", f.flush[0],
                f.flush[1]) ||
        !c.pair("_ZN4CPed23DeadPedMakesTyresBloodyEv", f.dead[0],
                f.dead[1]) ||
        !c.pair("_ZN8CAESound11SetPositionE7CVector", f.sound[0],
                f.sound[1]) ||
        !c.pair("_ZN9CPathFind19RecordNodesInCircleERK7CVector"
                "fhiP12CNodeAddressbbbbb",
                f.record[0], f.record[1]) ||
        !c.pair("_ZN9CSprite2d10SetTextureEPc", f.sprite[0],
                f.sprite[1]) ||
        !c.pair("_ZN14SurfaceInfos_c21LoadSurfaceAudioInfosEv",
                f.surface[0], f.surface[1]) ||
        !c.pair("_Z22RtCharsetPrintBufferedP8RwRasterPKciii",
                f.print[0], f.print[1]) ||
        !c.pair("_Z18RtCharsetSetColorsP8RwRasterPK6RwRGBAS3_",
                f.colors[0], f.colors[1]))
        return false;
    bool ok = true;
    auto patchSlots = [&](int side, const std::string& name,
                          void* value, bool& found) {
        void* anchor = reinterpret_cast<void*>(f.flush[side]);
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
    for (int side = 0; side < 2; ++side) {
        for (const Sink& sink : kSinks) {
            if (!(sink.mask & want)) continue;
            bool found = false;
            if (side)
                patchSlots(side, std::string("rev_") + sink.name,
                           sink.fn, found);
            patchSlots(side, sink.name, sink.fn, found);
            c.check(found,
                    (std::string("w75 slot GOT ") +
                     (side ? "rev " : "orig ") + sink.name)
                        .c_str());
            if (!found) ok = false;
        }
        struct Global {
            const char* name;
            void* value;
            uint32_t mask;
        };
        const Global globals[] = {
            {"_rtgBuffer", (void*)g_fix[side].rtg, kM_render},
            {"RwEngineInstance", (void*)&g_fix[side].enginePtr,
             kM_print},
            {"TheCamera", (void*)g_fix[side].theCamera, kM_sound},
            {"_ZN6CTimer14m_FrameCounterE",
             (void*)&g_fix[side].frameCounter, kM_sound},
            {"_ZN6CTimer22m_snTimeInMillisecondsE",
             (void*)&g_fix[side].timerMs, kM_sound},
            {"_ZN6CWorld19ms_nCurrentScanCodeE",
             (void*)&g_fix[side].scanCode, kM_dead},
            {"_ZN6CWorld17ms_aRepeatSectorsE",
             (void*)g_fix[side].repeatSectors, kM_dead},
        };
        for (const Global& g : globals) {
            if (!(g.mask & want)) continue;
            bool found = false;
            if (side)
                patchSlots(side, std::string("rev_") + g.name,
                           g.value, found);
            patchSlots(side, g.name, g.value, found);
            c.check(found,
                    (std::string("w75 slot GOT data ") +
                     (side ? "rev " : "orig ") + g.name)
                        .c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w75 GOT patch sink+global sisa-kecil");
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

} // namespace wave75

// ------------------------------------------------------------- cases
DT_TEST(wave75, w75_charset_flush, "_Z20RtCharsetBufferFlushv") {
    using namespace wave75;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_flush)) return;
    script(c,
           {"flush()->1",
            "rtg(init=7,charSet=null,numChars=0,verts=VERTICES,"
            "indices=INDICES)"},
           {"RwRenderState", "RwIm2D", "BADPTR"},
           "w75 flush kosong tanpa sink buffer bersih",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<int32_t>(F.rtg, 0x00, 7);
               wr<void*>(F.rtg, 0x08, F.charsetA);
               wr<uint32_t>(F.rtg, 0x10, 0);
               out("flush()->" + num(f.flush[side]()));
               out(rtgState(side));
           });
    script(c,
           {"RwRenderStateGet(6)->-3", "RwRenderStateGet(8)->12",
            "RwRenderStateGet(10)->13", "RwRenderStateGet(11)->14",
            "RwRenderStateGet(1)->OTHER", "RwRenderStateGet(9)->15",
            "RwRenderStateGet(20)->-16",
            "RwRenderStateSet(6,0)->1", "RwRenderStateSet(8,0)->1",
            "RwRenderStateSet(9,1)->1",
            "RwRenderStateSet(1,CHARSETA)->1",
            "RwRenderStateSet(10,5)->1",
            "RwRenderStateSet(11,6)->1",
            "RwRenderStateSet(20,1)->1",
            "RwIm2DRenderIndexedPrimitive(3,VERTICES,12,INDICES,18)",
            "RwRenderStateSet(6,-3)->1",
            "RwRenderStateSet(8,12)->1",
            "RwRenderStateSet(10,13)->1",
            "RwRenderStateSet(11,14)->1",
            "RwRenderStateSet(1,OTHER)->1",
            "RwRenderStateSet(9,15)->1",
            "RwRenderStateSet(20,4294967280)->1",
            "flush()->1",
            "rtg(init=1,charSet=null,numChars=0,verts=VERTICES,"
            "indices=INDICES)"},
           {"BADPTR", ":EMPTY"},
           "w75 flush render save set restore sign zero extend",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<void*>(F.rtg, 0x08, F.charsetA);
               wr<uint32_t>(F.rtg, 0x10, 3);
               out("flush()->" + num(f.flush[side]()));
               out(rtgState(side));
           });
}

DT_TEST(wave75, w75_dead_tyres,
        "_ZN4CPed23DeadPedMakesTyresBloodyEv") {
    using namespace wave75;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_dead)) return;
    auto run = [&](int side) {
        f.dead[side](g_fix[side].ped);
        out("scan=" + unum(g_fix[side].scanCode));
    };
    script(c,
           {"sector=187", "sector=188", "sector=203",
            "sector=204", "scan=4661"},
           {"ClearScanCodes", "BADPTR"},
           "w75 dead tyres translate sektor 59 60 scan naik",
           [&](int side) {
               g_fix[side].scanCode = 0x1234;
               run(side);
           });
    script(c,
           {"CWorld::ClearScanCodes()", "sector=7)", "scan=1"},
           {"sector=187", "BADPTR"},
           "w75 dead tyres matrix cap clamp scan ffff clear",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.scanCode = 0xFFFF;
               wr<void*>(F.ped, 0x18, F.matrix);
               wr<float>(F.matrix, 0x30, 3000.0f);
               wr<float>(F.matrix, 0x34, -3000.0f);
               wr<float>(F.matrix, 0x38, 0.0f);
               run(side);
           });
    script(c,
           {"CWorld::ClearScanCodes()", "scan=1"},
           {"MakeTyresMuddySectorList", "BADPTR"},
           "w75 dead tyres y sangat negatif return sesudah clear",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.scanCode = 0xFFFF;
               wr<float>(F.ped, 0x0C, -10000.0f);
               run(side);
           });
    script(c, {"scan=42"},
           {"MakeTyresMuddySectorList", "ClearScanCodes", "BADPTR"},
           "w75 dead tyres x sangat negatif loop dalam kosong",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.scanCode = 41;
               wr<float>(F.ped, 0x08, -10000.0f);
               run(side);
           });
    script(c,
           {"sector=6)", "sector=7)", "sector=22)", "sector=23)",
            "scan=2"},
           {"ClearScanCodes", "BADPTR"},
           "w75 dead tyres batas sektor 118 119 dan 0 1",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.scanCode = 1;
               wr<float>(F.ped, 0x08, 2948.0f);
               wr<float>(F.ped, 0x0C, -2952.0f);
               run(side);
           });
}

DT_TEST(wave75, w75_sound_pos, "_ZN8CAESound11SetPositionE7CVector") {
    using namespace wave75;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_sound)) return;
    auto seedSound = [](int side, uint32_t frame, float px,
                        float py, float pz, float dist,
                        uint32_t time, uint32_t lastTime) {
        Fixture& F = g_fix[side];
        wr<float>(F.sound, 0x30, px);
        wr<float>(F.sound, 0x34, py);
        wr<float>(F.sound, 0x38, pz);
        wr<float>(F.sound, 0x3C, -1.0f);
        wr<float>(F.sound, 0x40, -2.0f);
        wr<float>(F.sound, 0x44, -3.0f);
        wr<uint32_t>(F.sound, 0x48, frame);
        wr<uint32_t>(F.sound, 0x4C, time);
        wr<uint32_t>(F.sound, 0x50, lastTime);
        wr<float>(F.sound, 0x54, dist);
        wr<float>(F.sound, 0x58, 99.0f);
    };
    script(c,
           {"sound(pos=(3.0,4.0,0.0),last=(3.0,4.0,0.0),"
            "frame=10,time=1000,lastTime=1000,dist=5.0,"
            "lastDist=5.0"},
           {"BADPTR"},
           "w75 sound pos frame nol semua diisi kamera translate",
           [&](int side) {
               seedSound(side, 0, 9, 9, 9, 77, 5, 6);
               f.sound[side](g_fix[side].sound, {3, 4, 0});
               out(soundState(side));
           });
    script(c,
           {"sound(pos=(10.0,6.0,8.0),last=(-1.0,-2.0,-3.0),"
            "frame=10,time=1000,lastTime=6,dist=10.0,"
            "lastDist=99.0"},
           {"BADPTR"},
           "w75 sound pos frame sama last utuh kamera matrix",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedSound(side, 10, 1, 1, 1, 77, 5, 6);
               wr<float>(F.theCamera, 0x08, 100.0f);
               wr<void*>(F.theCamera, 0x18, F.camMatrix);
               wr<float>(F.camMatrix, 0x30, 10.0f);
               wr<float>(F.camMatrix, 0x34, 0.0f);
               wr<float>(F.camMatrix, 0x38, 0.0f);
               f.sound[side](F.sound, {10, 6, 8});
               out(soundState(side));
           });
    script(c,
           {"sound(pos=(1.0,2.0,2.0),last=(7.0,8.0,9.0),"
            "frame=11,time=2000,lastTime=500,dist=3.0,"
            "lastDist=44.0"},
           {"BADPTR"},
           "w75 sound pos frame lama gulung ke last",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedSound(side, 9, 7, 8, 9, 44, 500, 400);
               F.frameCounter = 11;
               F.timerMs = 2000;
               f.sound[side](F.sound, {1, 2, 2});
               out(soundState(side));
           });
}

DT_TEST(wave75, w75_record_circle, "_ZN9CPathFind19RecordNodesInCircleERK7CVectorfhiP12CNodeAddressbbbbb") {
    using namespace wave75;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_record)) return;
    auto node = [](unsigned char* base, int idx, int16_t x,
                   int16_t y, int16_t z, uint8_t flag20,
                   uint8_t flag21) {
        unsigned char* n = base + idx * 0x28;
        wr<int16_t>(n, 0x10, x);
        wr<int16_t>(n, 0x12, y);
        wr<int16_t>(n, 0x14, z);
        n[0x20] = flag20;
        n[0x21] = flag21;
    };
    auto seedGraph = [&](int side) {
        Fixture& F = g_fix[side];
        wr<void*>(F.pathFind, 0x1008, F.nodesA);
        wr<void*>(F.pathFind, 0x1008 + 2 * 8, F.nodesB);
        wr<int32_t>(F.pathFind, 0x1FC8, 6);
        wr<int32_t>(F.pathFind, 0x1FC8 + 2 * 4, 3);
        wr<int32_t>(F.pathFind, 0x20E8, 4);
        wr<int32_t>(F.pathFind, 0x20E8 + 2 * 4, 2);
        // Region 0 car 0..3, ped 4..5. Coors = world*8.
        node(F.nodesA, 0, 0, 0, 0, 0, 0);          // masuk
        node(F.nodesA, 1, 8, 0, 0, 0x20, 0);       // switched off
        node(F.nodesA, 2, 16, 0, 0, 0, 0x02);      // already found
        node(F.nodesA, 3, 80, 0, 0, 0, 0);         // x=10 batas
        node(F.nodesA, 4, 0, 8, 0, 0x80, 0);       // ped water
        node(F.nodesA, 5, 0, 16, 0, 0, 0);         // ped kering
        // Region 2 car 0..1, ped 2.
        node(F.nodesB, 0, 24, 0, 0, 0x80, 0);      // car water
        node(F.nodesB, 1, 32, 0, 0, 0, 0);         // car kering
        node(F.nodesB, 2, 40, 0, 0, 0, 0);         // ped kering
    };
    auto run = [&](int side, float radius, uint8_t type,
                   int32_t cap, bool avoidOff, bool avoidFound,
                   bool water) {
        Fixture& F = g_fix[side];
        Vec coors{0, 0, 0};
        int32_t count = f.record[side](
            F.pathFind, &coors, radius, type, cap, F.results,
            avoidOff, false, avoidFound, water, false);
        std::string s2 = "record(count=" + num(count) + ",[";
        for (int i = 0; i < 6; ++i) {
            if (i) s2 += ";";
            s2 += "(" + unum(F.results[i] & 0xFFFF) + "," +
                  unum(F.results[i] >> 16) + ")";
        }
        out(s2 + "])");
    };
    script(c,
           {"record(count=2,[(0,0);(2,1);(61166,61166)"},
           {"BADPTR"},
           "w75 record car avoid off found water batas ketat",
           [&](int side) {
               seedGraph(side);
               run(side, 10.0f, 0, 10, true, true, false);
           });
    script(c,
           {"record(count=1,[(2,0);(61166,61166)",
            "record(count=1,[(0,4);(61166,61166)"},
           {"BADPTR"},
           "w75 record water saja avoid mati urutan region",
           [&](int side) {
               // type car hanya region2 water; ped tidak ikut.
               seedGraph(side);
               run(side, 10.0f, 0, 10, false, false, true);
               // Lalu type ped water: region0 node4 saja.
               Fixture& F = g_fix[side];
               for (int i = 0; i < 16; ++i)
                   F.results[i] = 0xEEEEEEEEu;
               run(side, 10.0f, 1, 10, false, false, true);
           });
    script(c,
           {"record(count=2,[(0,5);(2,2);(61166,61166)",
            "record(count=4,[(0,0);(0,1);(0,2);(2,1)"},
           {"BADPTR"},
           "w75 record ped range radius negatif kuadrat",
           [&](int side) {
               seedGraph(side);
               run(side, -10.0f, 1, 10, true, true, false);
               Fixture& F = g_fix[side];
               for (int i = 0; i < 16; ++i)
                   F.results[i] = 0xEEEEEEEEu;
               run(side, 10.0f, 0, 10, false, false, false);
           });
    script(c,
           {"record(count=1,[(0,0);(61166,61166)",
            "record(count=0,[(61166,61166)"},
           {"BADPTR"},
           "w75 record cap num berhenti dini radius nol",
           [&](int side) {
               seedGraph(side);
               run(side, 10.0f, 0, 1, false, false, false);
               Fixture& F = g_fix[side];
               for (int i = 0; i < 16; ++i)
                   F.results[i] = 0xEEEEEEEEu;
               run(side, 0.0f, 0, 10, false, false, false);
           });
    script(c,
           {"record(count=0,[(61166,61166)",
            "record(count=4,[(0,0);(0,1);(0,2);(2,1)"},
           {"BADPTR"},
           "w75 record quirk num nol sisih vs masuk",
           [&](int side) {
               seedGraph(side);
               // Node pertama water-mismatch tersisih -> return 0.
               run(side, 10.0f, 0, 0, false, false, true);
               Fixture& F = g_fix[side];
               for (int i = 0; i < 16; ++i)
                   F.results[i] = 0xEEEEEEEEu;
               // Node pertama masuk -> tulis dan lanjut semua car
               // kering dalam radius (batas x=10 tersisih).
               run(side, 10.0f, 0, 0, false, false, false);
           });
}

DT_TEST(wave75, w75_sprite_texture, "_ZN9CSprite2d10SetTextureEPc") {
    using namespace wave75;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_sprite)) return;
    auto runName = [&](int side, const char* name) {
        Fixture& F = g_fix[side];
        if (name) std::strcpy(F.nameBuf, name);
        f.sprite[side](F.sprite, name ? F.nameBuf : nullptr);
        out(spriteState(side));
    };
    script(c,
           {"RwTextureDestroy(TEXOLD)->1",
            "sprite(mp=null,refOld=3,refNew=7,refRead=5)"},
           {"RwTextureRead", "RtPNGImageRead", "BADPTR"},
           "w75 sprite nama null delete lama saja",
           [&](int side) {
               wr<void*>(g_fix[side].sprite, 0x00,
                         g_fix[side].texOld);
               runName(side, nullptr);
           });
    script(c,
           {"RwTextureDestroy(TEXOLD)->1",
            "RwTextureRead(\"abc\",null)->TEXREAD",
            "sprite(mp=TEXREAD,refOld=3,refNew=7,refRead=5)"},
           {"RtPNGImageRead", "BADPTR", ":EMPTY"},
           "w75 sprite len kurang empat texture read tanpa bump",
           [&](int side) {
               wr<void*>(g_fix[side].sprite, 0x00,
                         g_fix[side].texOld);
               runName(side, "abc");
           });
    script(c,
           {"RwTextureRead(\"hero.PNG\",null)->null",
            "sprite(mp=null,refOld=3,refNew=7,refRead=5)"},
           {"RtPNGImageRead", "BADPTR", ":EMPTY"},
           "w75 sprite suffix png kapital bukan png read null",
           [&](int side) {
               g_pre.texReadPick.set({0});
               runName(side, "hero.PNG");
           });
    script(c,
           {"RsPathnameCreate(\"xpng\")->\"/data/xpng\"",
            "RtPNGImageRead(\"/data/xpng\")->IMAGE",
            "RsPathnameDestroy(\"/data/xpng\")",
            "RwImageFindRasterFormat(IMAGE,4)->[64,32,8,4]",
            "RwRasterCreate(64,32,8,4)->RASTERNEW",
            "RwRasterSetFromImage(RASTERNEW,IMAGE)",
            "RwTextureCreate(RASTERNEW)->TEXNEW",
            "RwImageDestroy(IMAGE)->1",
            "sprite(mp=TEXNEW,refOld=3,refNew=8,refRead=5)"},
           {"RwTextureSetName", "RwTextureRead", "BADPTR", ":EMPTY"},
           "w75 sprite xpng lolos suffix tanpa slash tanpa setname",
           [&](int side) {
               g_pre.imageHashLen = 64;
               runName(side, "xpng");
           });
    script(c,
           {"RsPathnameCreate(\"dir/hero.png\")",
            "RwImageFindRasterFormat(IMAGE,4)->[128,64,16,7]",
            "RwRasterCreate(128,64,16,7)->RASTERNEW",
            "RwTextureSetName(TEXNEW,\"hero\")->TEXNEW",
            "sprite(mp=TEXNEW,refOld=3,refNew=8,refRead=5)"},
           {"RwTextureRead", "BADPTR", ":EMPTY"},
           "w75 sprite png slash setname basename minus empat",
           [&](int side) {
               g_pre.imageHashLen = 64;
               g_pre.formatVals.set({128, 64, 16, 7});
               runName(side, "dir/hero.png");
           });
    script(c,
           {"RtPNGImageRead(\"/data/a/b.png\")->null",
            "RwImageFindRasterFormat(null,4)->[64,32,8,4]",
            "RwRasterCreate(64,32,8,4)->null",
            "RwRasterSetFromImage(null,null)",
            "RwTextureCreate(null)->null",
            "RwTextureSetName(null,\"b\")->null",
            "RwImageDestroy(null)->1",
            "sprite(mp=null,refOld=3,refNew=7,refRead=5)"},
           {"BADPTR", ":EMPTY"},
           "w75 sprite png semua null diteruskan apa adanya",
           [&](int side) {
               g_pre.imageHashLen = 64;
               g_pre.pngPick.set({0});
               g_pre.rasterPick.set({0});
               g_pre.texCreatePick.set({0});
               runName(side, "a/b.png");
           });
}

DT_TEST(wave75, w75_surface_audio,
        "_ZN14SurfaceInfos_c21LoadSurfaceAudioInfosEv") {
    using namespace wave75;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_surface)) return;
    script(c,
           {"CFileMgr::OpenFile(\"data\\surfaud.dat\",\"r\")"
            "->0xabc0",
            "GetSurfaceIdFromName(SURFACE,\"TARMAC\")->5",
            "entry5=a5a5a5a5a5a5a565a5a5a5a5",
            "GetSurfaceIdFromName(SURFACE,\"UNKNOWN\")->0",
            "entry0=a5a5a5a5a5a5a5fda7a5a5a5",
            "GetSurfaceIdFromName(SURFACE,\"LAST\")->208",
            "entry208=a5a5a5a5a5a5a501a0a5a5a5",
            "CFileMgr::CloseFile(43968)"},
           {"BADPTR", ":EMPTY"},
           "w75 surface audio skip comment kosong bit truncasi",
           [&](int side) {
               Fixture& F = g_fix[side];
               std::strcpy(F.lines[0], "# komentar");
               std::strcpy(F.lines[1], "");
               std::strcpy(F.lines[2],
                           "TARMAC 1 0 2 3 -1 0 1 0 1");
               std::strcpy(F.lines[3],
                           "UNKNOWN 1 1 1 1 1 1 1 1 1");
               std::strcpy(F.lines[4],
                           "LAST 0 0 0 0 0 0 0 0 0");
               g_pre.linePick.set({0, 1, 2, 3, 4, -1});
               g_pre.surfaceId.set({5, 0, 208});
               f.surface[side](F.surface);
               out(surfaceEntry(side, 5));
               out(surfaceEntry(side, 0));
               out(surfaceEntry(side, 208));
           });
    script(c,
           {"GetSurfaceIdFromName(SURFACE,\"A\")->5",
            "GetSurfaceIdFromName(SURFACE,\"B\")->5",
            "entry5=a5a5a5a5a5a5a5fda7a5a5a5",
            "CFileMgr::CloseFile(43968)"},
           {"BADPTR", ":EMPTY"},
           "w75 surface audio id sama ditimpa baris berikut",
           [&](int side) {
               Fixture& F = g_fix[side];
               std::strcpy(F.lines[0], "A 0 0 0 0 0 0 0 0 0");
               std::strcpy(F.lines[1], "B 1 1 1 1 1 1 1 1 1");
               g_pre.linePick.set({0, 1, -1});
               g_pre.surfaceId.set({5, 5});
               f.surface[side](F.surface);
               out(surfaceEntry(side, 5));
           });
    script(c,
           {"CFileMgr::OpenFile(\"data\\surfaud.dat\",\"r\")",
            "CFileLoader::LoadLine(43968)->null",
            "CFileMgr::CloseFile(43968)"},
           {"GetSurfaceIdFromName", "BADPTR", ":EMPTY"},
           "w75 surface audio file kosong langsung close",
           [&](int side) {
               g_pre.linePick.set({-1});
               f.surface[side](g_fix[side].surface);
           });
}

DT_TEST(wave75, w75_charset_print,
        "_Z22RtCharsetPrintBufferedP8RwRasterPKciii") {
    using namespace wave75;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_print)) return;
    // Urutan skrip penting: statik `space` kedua DSO mulai 0
    // di proses case ini; hideSpace=1 pertama harus jalan
    // sebelum hideSpace=0 mana pun.
    script(c,
           {"engineStrlen(\"A B\")->3",
            "AtariFontGet(desc=[8,14,9,15,91,14,7],rasSize=128)",
            "print()->CHARSETA",
            "rtg(init=1,charSet=CHARSETA,numChars=2,verts=VERTICES,"
            "indices=INDICES)",
            "(10.5000,10.5000,z=0.2500,rhw=0.5000,"
            "colour=ffffffff,uv=0.3555,0.2383)",
            "(26.5000,10.5000",
            "indices=[0,1,2,0,2,3,4,5,6,4,6,7]"},
           {"RwRenderState", "RwIm2D", "BADPTR", ":EMPTY"},
           "w75 print hideSpace pertama spasi disembunyikan",
           [&](int side) {
               Fixture& F = g_fix[side];
               void* ret = f.print[side](F.charsetA, "A B", 10,
                                         10, 1);
               out("print()->" + tagPtr(ret));
               out(rtgState(side));
               out(vertsState(side, 0, 8));
               out(indicesState(side, 0, 12));
           });
    script(c,
           {"engineStrlen(\"\")->0", "print()->null",
            "rtg(init=1,charSet=CHARSETB,numChars=5,verts=VERTICES,"
            "indices=INDICES)"},
           {"AtariFontGet", "RwRenderState", "BADPTR"},
           "w75 print string kosong null buffer utuh",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<void*>(F.rtg, 0x08, F.charsetB);
               wr<uint32_t>(F.rtg, 0x10, 5);
               void* ret = f.print[side](F.charsetA, "", 0, 0, 1);
               out("print()->" + tagPtr(ret));
               out(rtgState(side));
           });
    script(c,
           {"RwRenderStateSet(1,CHARSETB)->1",
            "RwIm2DRenderIndexedPrimitive(3,VERTICES,8,INDICES,12)",
            "print()->CHARSETA",
            "rtg(init=1,charSet=CHARSETA,numChars=1,verts=VERTICES,"
            "indices=INDICES)"},
           {"BADPTR", ":EMPTY"},
           "w75 print ganti charset flush lama hideSpace nol",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<void*>(F.rtg, 0x08, F.charsetB);
               wr<uint32_t>(F.rtg, 0x10, 2);
               void* ret = f.print[side](F.charsetA, "C", 0, 0, 0);
               out("print()->" + tagPtr(ret));
               out(rtgState(side));
           });
    script(c,
           {"print()->CHARSETA",
            "rtg(init=1,charSet=CHARSETA,numChars=3,verts=VERTICES,"
            "indices=INDICES)"},
           {"RwRenderState", "BADPTR", ":EMPTY"},
           "w75 print sesudah hideSpace nol spasi selalu digambar",
           [&](int side) {
               Fixture& F = g_fix[side];
               void* ret = f.print[side](F.charsetA, "A B", 10,
                                         10, 1);
               out("print()->" + tagPtr(ret));
               out(rtgState(side));
           });
    script(c,
           {"print()->CHARSETA",
            "rtg(init=1,charSet=null,numChars=0,verts=VERTICES,"
            "indices=INDICES)"},
           {"RwRenderState", "BADPTR", ":EMPTY"},
           "w75 print clip kanan tak tergambar charset dibersihkan",
           [&](int side) {
               Fixture& F = g_fix[side];
               void* ret = f.print[side](F.charsetA, "AB", 200,
                                         10, 0);
               out("print()->" + tagPtr(ret));
               out(rtgState(side));
           });
    script(c,
           {"(0.5000,0.5000,z=0.2500,rhw=0.5000,"
            "colour=ffffffff,uv=0.3867,0.2930)",
            "(4.5000,7.5000",
            "rtg(init=1,charSet=CHARSETA,numChars=1,verts=VERTICES,"
            "indices=INDICES)"},
           {"BADPTR", ":EMPTY"},
           "w75 print clip kiri atas vertex uv menyusut",
           [&](int side) {
               Fixture& F = g_fix[side];
               void* ret = f.print[side](F.charsetA, "A", -4, -7,
                                         0);
               out("print()->" + tagPtr(ret));
               out(rtgState(side));
               out(vertsState(side, 0, 4));
           });
    script(c,
           {"rtg(init=1,charSet=CHARSETA,numChars=1,verts=VERTICES,"
            "indices=INDICES)"},
           {"BADPTR", ":EMPTY"},
           "w75 print char bawah spasi glyph wrap digambar",
           [&](int side) {
               Fixture& F = g_fix[side];
               void* ret = f.print[side](F.charsetA, "\x01", 10,
                                         10, 0);
               out("print()->" + tagPtr(ret));
               out(rtgState(side));
               out(vertsState(side, 0, 4));
           });
    script(c,
           {"RwIm2DRenderIndexedPrimitive(3,VERTICES,4096,"
            "INDICES,6144)",
            "print()->CHARSETA",
            "rtg(init=1,charSet=CHARSETA,numChars=2,verts=VERTICES,"
            "indices=INDICES)",
            "(16.5000,10.5000"},
           {"BADPTR", ":EMPTY"},
           "w75 print overflow chunk flush tengah lanjut x maju",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<void*>(F.rtg, 0x08, F.charsetA);
               wr<uint32_t>(F.rtg, 0x10, 1022);
               void* ret = f.print[side](F.charsetA, "ABCD", 0,
                                         10, 0);
               out("print()->" + tagPtr(ret));
               out(rtgState(side));
               out(vertsState(side, 0, 4));
           });
    script(c,
           {"RwIm2DRenderIndexedPrimitive(3,VERTICES,4096,"
            "INDICES,6144)",
            "print()->CHARSETA",
            "rtg(init=1,charSet=null,numChars=0,verts=VERTICES,"
            "indices=INDICES)"},
           {"BADPTR", ":EMPTY"},
           "w75 print remaining sama length tetap flush bersih",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<void*>(F.rtg, 0x08, F.charsetA);
               wr<uint32_t>(F.rtg, 0x10, 1020);
               void* ret = f.print[side](F.charsetA, "ABCD", 0,
                                         10, 0);
               out("print()->" + tagPtr(ret));
               out(rtgState(side));
           });
}

DT_TEST(wave75, w75_charset_colors,
        "_Z18RtCharsetSetColorsP8RwRasterPK6RwRGBAS3_") {
    using namespace wave75;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_colors)) return;
    auto runNull = [&](int side, int which) {
        Fixture& F = g_fix[side];
        void* ret = f.colors[side](
            which == 0 ? nullptr : (void*)F.charsetA,
            which == 1 ? nullptr : (void*)F.fore,
            which == 2 ? nullptr : (void*)F.back);
        out("colors()->" + tagPtr(ret));
    };
    for (int which = 0; which < 3; ++which) {
        script(c,
               {"_rwerror(0x80000016)->0x1234",
                "RwErrorSet(plugin=0,code=0x00001234)",
                "colors()->null"},
               {"RwImageCreate", "RwRenderState", "BADPTR"},
               which == 0 ? "w75 colors charset null error"
               : which == 1 ? "w75 colors fore null error"
                            : "w75 colors back null error",
               [&](int side) { runNull(side, which); });
    }
    script(c,
           {"RwRenderStateSet(1,CHARSETA)->1",
            "RwIm2DRenderIndexedPrimitive(3,VERTICES,8,INDICES,12)",
            "RwImageCreate(128,128,8)->IMAGE",
            "RwImageAllocatePixels(IMAGE,stride=128)->IMAGE",
            "RwRasterSetFromImage(CHARSETA,IMAGE) "
            "palette=0506070801020304",
            "RwImageDestroy(IMAGE)->1",
            "colors()->CHARSETA",
            "rtg(init=1,charSet=null,numChars=0,verts=VERTICES,"
            "indices=INDICES)",
            "row2=000000000000000000000000010100000000"},
           {"BADPTR", ":EMPTY"},
           "w75 colors sukses flush target palette glyph stride128",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.imageHashLen = 128 * 105;
               wr<void*>(F.rtg, 0x08, F.charsetA);
               wr<uint32_t>(F.rtg, 0x10, 2);
               void* ret = f.colors[side](F.charsetA, F.fore,
                                          F.back);
               out("colors()->" + tagPtr(ret));
               out(rtgState(side));
               out("row2=" + hexBytes(F.pixels + 2 * 128, 18));
           });
    script(c,
           {"RwImageCreate(128,128,8)->IMAGE",
            "RwImageAllocatePixels(IMAGE,stride=200)->IMAGE",
            "colors()->CHARSETA",
            "row2=000000000000000000000000010100000000"},
           {"RwRenderState", "BADPTR", ":EMPTY"},
           "w75 colors bukan target tanpa flush stride200",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.imageHashLen = 200 * 105;
               g_pre.imageStride = 200;
               wr<void*>(F.rtg, 0x08, F.charsetB);
               wr<uint32_t>(F.rtg, 0x10, 2);
               void* ret = f.colors[side](F.charsetA, F.fore,
                                          F.back);
               out("colors()->" + tagPtr(ret));
               out("row2=" + hexBytes(F.pixels + 2 * 200, 18));
           });
    script(c,
           {"RwImageAllocatePixels(IMAGE,stride=128)->null",
            "RwImageDestroy(IMAGE)->1", "colors()->null"},
           {"RwRasterSetFromImage", "RwRenderState", "BADPTR",
            ":EMPTY"},
           "w75 colors allocate gagal null destroy tetap",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<int32_t>(F.rtg, 0x00, 0);
               wr<void*>(F.rtg, 0x08, F.charsetA);
               wr<uint32_t>(F.rtg, 0x10, 2);
               g_pre.allocPick.set({0});
               void* ret = f.colors[side](F.charsetA, F.fore,
                                          F.back);
               out("colors()->" + tagPtr(ret));
               out(rtgState(side));
           });
    script(c,
           {"RwImageCreate(128,128,8)->null", "colors()->null"},
           {"RwImageAllocatePixels", "RwImageDestroy",
            "RwRasterSetFromImage", "BADPTR", ":EMPTY"},
           "w75 colors image create null berhenti",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.imagePick.set({0});
               void* ret = f.colors[side](F.charsetA, F.fore,
                                          F.back);
               out("colors()->" + tagPtr(ret));
           });
}
