// Differential A/B wave 76: upgrade parsial gelombang 46 --
// cluster sisa kecil lintas slice termurah berikutnya
// (8 simbol, 3112 byte: CDecisionMaker::CDecisionMaker,
// CStats::Init, CStats::LoadStatUpdateConditions,
// CBugstarPC::ReadConfigData, CPedStats::LoadPedStats,
// CCarFXRenderer::InitialiseDirtTexture,
// CObjectData::SetObjectData,
// FxEmitterBP_c::LoadTextures).
// HEAD 6737513 (wave75), verified 12.636/18.265.
//
// Asal parsial: coremath/g09-playerinfo.md CStats::Init +
// LoadStatUpdateConditions tidak-bisa (AudioEngine listen
// times + file DATA\AR_STATS.DAT/STATDISP.DAT, count tanpa
// cap 128), gameanim/07-bug-network-jni.md ReadConfigData
// parsial (fopen "bugstar.cnf" relatif cwd belum terbukti,
// <4 baris/EOF meluber), renderware/pipes-custom.md
// InitialiseDirtTexture tier C (TXD vehicle +
// vehiclegrunge256 + raster lock/CopyTexture nyata),
// library2/10-fx-sisa.md LoadTextures parsial (tekstur
// ketemu butuh TXD/RW dictionary hidup); CDecisionMaker
// ctor, CPedStats::LoadPedStats dan CObjectData::
// SetObjectData belum terklasifikasi proposal (41 elemen
// CDecision hidup, file DATA\PEDSTATS.DAT + array ped-stats
// hidup, ms_modelInfoPtrs/ms_aObjectInfo hidup). Semua
// alasan itu gugur dengan perekam GOT pola wave37-75: 23
// sink wajib diganti perekam preset/queue lewat slot GOT
// di kedua DSO (kandidat nama mangled ledger + awalan
// "rev_" untuk sisi rev; fopen/fgetc/fclose/_Znam/_ZdaPv
// nama libc yang sama di kedua DSO; semua slot yang
// ditemukan dipatch) dan 35 global data dialihkan lewat
// slot GOT-nya ke storage fabrikasi per sisi (28 global
// CStats termasuk counter yang sengaja TIDAK direset Init,
// CTimer::m_snTimeInMilliseconds, AudioEngine, TheText,
// CPedStats::ms_apPedStats pointer,
// CCarFXRenderer::ms_aDirtTextures,
// CModelInfo::ms_modelInfoPtrs,
// CObjectData::ms_aObjectInfo). Setup per case hanya
// mematch sink/global mask case itu, jadi slot yang hilang
// hanya menggagalkan case terkait. Klaim tetap hanya
// simbol yang dipanggil literal pada cabang pembentuk
// badannya. Panggilan internal CStats::Init ke
// CheckForStatsMessage/LoadActionReactionStats/
// LoadStatUpdateConditions TIDAK dipatch: badan masing-
// masing sisi jalan (orig PLT, rev satu TU) dan teramati
// lewat perekam SetDir/OpenFile/LoadLine/CloseFile/
// TextGet/SetHelpMessage + state global fabrikasi, jadi
// urutan reset-cek-load ikut terbukti tanpa mengklaim
// ketiganya dari case Init (LoadStatUpdateConditions
// diklaim case-nya sendiri). ParseParameterLine Bugstar
// dipanggil lewat vtable fabrikasi slot +0x28 di objek
// fabrikasi, perekamnya mencatat isi buffer persis
// (hex, termasuk '\n'/CRLF/0xFF EOF). sscanf/strcmp/
// strcpy/sprintf/memset libc yang sama tidak dipatch,
// hasilnya teramati di log sink/state. Tidak ada file/
// cwd/TXD/texture/raster/ped/object hidup: semua yang
// disentuh badan adalah log perekam + storage fabrikasi
// (elemen CDecision stride 0x3C x41, sStatMessageStruct
// stride 0x10 stat+0x00/processed+0x02/condition+0x03/
// value+0x04/label+0x08, objek Bugstar vptr+0x00, entry
// CPedStats stride 0x34 type+0x00/name+0x04/flee+0x1C/
// heading+0x20/fear..sexiness+0x24..0x27/attack+0x28/
// defend+0x2C/flags+0x30/defaultDM+0x32, RwTexture
// raster+0x00/filterAddressing+0x60, RwRaster width+0x18/
// height+0x1C, CBaseModelInfo dynamicIndex+0x2A/
// pColModel+0x30, colModel box min z+0x08, CObjectInfo
// stride 0x58 mass+0x00..buoyancy+0x10/field1C+0x1C/
// field1D+0x1D, CObject physicalFlags+0x64/mass+0xB0/
// turnMass+0xB4/airRes+0xBC/elasticity+0xC0/buoyancy+0xC4/
// COM+0xC8/objectFlags+0x1A4/collisionEffect+0x1A8/
// pObjectInfo+0x1C4, FxEmitterBP texture slot
// +0x18/+0x20/+0x28/+0x30, FxName32 stride 0x20).
// Semantik perekam yang memutasi dinyatakan eksplisit:
// CDecision ctor/SetDefault menulis pola per indeks elemen
// (membuktikan offset+urutan dua pass), GetRadioStation-
// ListenTimes mengembalikan array fabrikasi preset,
// TextGet mengembalikan buffer GXT fabrikasi,
// CClothesBuilder::CopyTexture mengembalikan copy
// fabrikasi per level dengan raster fabrikasinya,
// RwRasterLock mengembalikan buffer pixel fabrikasi level
// itu, RwTextureRead mengembalikan texture fabrikasi
// preset per queue (atau null), operator new[]
// mengembalikan buffer baris fabrikasi, LoadLine
// mengembalikan baris fabrikasi preset per queue (atau
// null), fgetc mengembalikan char preset per queue;
// perekam lain hanya mencatat. Perilaku di seberang sink
// (isi file config/data sungguhan, TXD/texture/raster
// sungguhan, parse Bugstar sungguhan, HUD/teks sungguhan)
// bukan badan fungsi-fungsi ini dan tidak diklaim;
// model-check hadir+absen per skrip memastikan kedua sisi
// yang sama-sama no-op/gagal seeding tidak lulus diam-
// diam.
//
// Ditolak: seluruh daftar hindari wave39-75 tetap
// (CCheat, NVEvent, RwIm2D/CFont, jpeg, deflate/trees,
// png_image, mpg123, OpenAL/OAL, NvAPKInit/Size/Close,
// RQ draw/texture-target-shader/rqInit/SwapBuffers,
// CdStream/CStreaming, EmuRenderTarget/barstate/
// ImplShader/EmuShader/ES2Shader, InteriorShop/
// BreakObject/clouds/fluff, Rs*/skeleton, baintogl/
// basprigl, RQES2Texture/Shader, CGlass/C3dMarkers/
// CMirrors, im3dpipe, callback traversal Clump/Ped/
// Models, CustomBuilding, RwRenderState, OpenGLLights,
// CShadowCamera/RealTimeShadow/specialfx,
// TextureDatabaseRuntime/Entry, PlantMgr/PostEffects/
// WaterLevel, Grass, CarPlate, CFileLoader,
// CAEAudioHardware, p2core, ProcObjects, MP3Bank,
// AEStream, ColStore/IplStore, Shopping, D0 deleting-
// dtor, CRope/CRopes, CCollision, CAEPedSpeech,
// Interior_c/Group, CPlayerInfo, Fire/Projectile/
// Coronas/InteriorOffice, Events/Main/Entity/Renderer/
// World, HandObject/PedModelInfo/ClumpLoad/Roadsign/
// MobileMenu, nested Init/Fx Init, loader Init_overlay,
// sisa besar CObject/CCarCtrl/CCamera/CCam/
// CVehicleModelInfo/Models/Vehicle/Audio/Radio --
// CObjectData di sini kelas data statis tersendiri, bukan
// sisa CObject -- LoadPathSplines, CWeapon/CShadows/
// CPhysical/CAEVehicleAudioEntity mahal, CopyObjectsCB,
// CMemoryMgr::InternalRealloc, CGridRef::Init, gate/
// skeleton kecil yang sudah ditolak wave61-75 di header
// file-file itu). Pembanding termurah dinilai ulang dari
// ledger sesudah wave75: cluster ini 8/3112
// (376+376+376+388+392+396+404+404) adalah 8 simbol jujur
// terkecil berikutnya; penolakan wave75 atas Bugstar 388
// (cwd) dan CPedStats 392 (file) gugur karena fopen/
// fgetc/fclose dan OpenFile/LoadLine/CloseFile adalah
// sink GOT yang direkam, cwd/file sungguhan tidak pernah
// disentuh. Yang setara/lebih kecil di antara anggotanya
// ditolak satu-satu: CCollision/CPedModelInfo 376,
// CustomBuilding/CFileLoader/__cxx_global_array_dtor
// nama duplikat/alSource OAL 380, C3dMarker/CCarCtrl/
// CShadows/CVehicleModelInfo/CWaterLevel/raster-OpenGL/
// callback OpenGL/jpeg 384, CFileLoader/Interior 388,
// jpeg/bantxgl/alSource OAL 392, CCamera::
// LoadPathSplines/CPlantMgr/CWorld/_PropDownElimPath
// p2core/alSource OAL 396, CEntity/CFileLoader/
// CHandObject/RQ 400, CCarCtrl/CFileLoader/CHandObject/
// CRenderer/CWorld 404. Berikutnya sesudah cluster ini:
// CAEWeaponAudioEntity::PlayGoggleSound 416,
// CWeather::AddSandStormParticles 416,
// CRegisteredMotionBlurStreak::Render 432 (sesudah yang
// ditolak 408-428: OAL, CStreaming/jpeg/MP3Bank/Rs
// skeleton, CAEWeaponAudioEntity 416 yang lebih mahal
// dari dua anggota 416 terpilih berikutnya/CCollision/
// CPhysical/CShadowCamera/CVehicleModelInfo/OAL,
// CAEPedSpeech/CMirrors/wrapped_gl 420, CCarCtrl/
// CClouds/CCollision/CObject/CWeapon/CWorld/EmuShader/
// InteriorGroup/matfx-GL 424, C3dMarkers/CRope/
// ClumpLoad/global-dtor/OpenGLLights/NVEvent 428).
//
// Klaim file ini: 8 simbol, 8 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger +
// status-overrides.csv + seluruh native/tests/*.cpp
// dengan regex gen_includes.py saat file ini ditulis:
// sisa belum-terklaim 1.641 baris / 1.617 nama unik,
// klaim qualified hanya menutup baris alamatnya; sesudah
// file ini 1.633 baris / 1.609 nama), dipanggil literal
// di body case-nya pada cabang pembentuk badannya:
//   w76_decision_ctor  CDecisionMaker::CDecisionMaker
//                      0x3F8684
//   w76_stats_init     CStats::Init 0x4FA6E4
//   w76_stats_cond     CStats::LoadStatUpdateConditions
//                      0x4FABF0
//   w76_bugstar_config CBugstarPC::ReadConfigData
//                      0x49E758
//   w76_pedstats_load  CPedStats::LoadPedStats 0x5605F8
//   w76_dirt_texture   CCarFXRenderer::
//                      InitialiseDirtTexture 0x38B27C
//   w76_object_data    CObjectData::SetObjectData
//                      0x53F584
//   w76_fx_textures    FxEmitterBP_c::LoadTextures
//                      0x559D58
//
// Cakupan cabang:
// - CDecisionMaker ctor: pass 1 CDecision C1 elemen
//   0..40 berurutan, pass 2 SetDefault elemen 0..40
//   berurutan (urutan log persis dua sisi), pola perekam
//   per elemen membuktikan stride 0x3C, byte lain pola
//   seeding utuh (hash seluruh 0x99C).
// - CStats::Init: timer di-nol-kan, float/int di-memset,
//   Check(true) memicu pesan lessthan/morethan tanpa HUD,
//   float[24]=569 memicu HUD (TextGet+SetHelpMessage
//   label/flags persis) + re-arm lawan arah, float[22]=
//   100, PedsKilled/TimesAttempted/LastMission di-nol-kan,
//   FavoriteRadioStationList dari listen-times preset,
//   LoadActionReactionStats (SetDir/OpenFile AR_STATS/
//   baris #/kosong dilewati/indeks 3+58/CloseFile),
//   LoadStatUpdateConditions menimpa pesan+total,
//   usingSex/Respect di-nol-kan, 9 counter direset dan
//   7 counter/field lain utuh (quirk); bShowUpdateStats=0
//   + total 0 + kedua file langsung EOF tanpa HUD/reaction
//   berubah.
// - LoadStatUpdateConditions: SetDir(""), OpenFile
//   DATA\STATDISP.DAT rb, baris #/kosong dilewati,
//   morethan processed=0, lessthan processed=1, kondisi
//   tak dikenal condition/processed lama utuh (quirk),
//   stat/value/label persis, total=count, CloseFile;
//   EOF langsung total=0; 130 baris data tanpa cap 128
//   (quirk, storage fabrikasi diperbesar) total=130.
// - ReadConfigData: new[](100) sebelum fopen("bugstar.
//   cnf","r"), fopen gagal return tanpa fgetc/parse/
//   fclose/delete[] (buff bocor, quirk); sukses tepat 4
//   baris fgetc sampai '\n' termasuk '\n' di buffer,
//   ParseParameterLine virtual slot +0x28 per baris isi
//   hex persis, baris ke-5 tak disentuh, fclose lalu
//   delete[]; baris 90 char, CRLF dipertahankan, byte
//   0xFF dari fgetc EOF di tengah baris, baris kosong.
// - LoadPedStats: OpenFile DATA\PEDSTATS.DAT r tanpa
//   SetDir, baris #/kosong dilewati tanpa mengonsumsi
//   indeks, entry berurutan type=indeks, nama/flee/
//   heading/attack/defend persis, fear..sexiness truncasi
//   int8, flags truncasi uint16, defaultDM truncasi int8,
//   entry sesudahnya utuh, CloseFile; EOF langsung
//   Open/Close saja entry utuh.
// - InitialiseDirtTexture: FindTxdSlot("vehicle") slot
//   diteruskan Push/SetCurrent(slot,null)/Pop, Texture-
//   Read("vehiclegrunge256",null), byte filter source
//   =2 (byte lain utuh), 16 level CopyTexture(source)
//   disimpan ms_aDirtTextures[level], SetName copy,
//   RasterLock(copyRaster,0,3), pixel RGB =
//   add+level*byte/16 truncasi signed, alpha utuh,
//   RasterUnlock, return true; width=0 dan height=0
//   tanpa tulis pixel tapi lock/unlock tetap, slot -1
//   diteruskan apa adanya.
// - SetObjectData: index -1 preset 0 + mass/turnMass
//   99999 + physicalFlags mask, field lain utuh; index
//   biasa salin mass/turnMass/airRes/elasticity/buoyancy
//   + collisionEffect=field1C; heavy fMass>=99998
//   termasuk NaN dan tepat 99998, field1C=0 menambah bit
//   31; switch field1D 6/7/8/9/default persis termasuk
//   COM z = colModel box min.z*0.8; modelId memilih slot
//   ms_modelInfoPtrs.
// - LoadTextures: version<102 hanya slot pertama,
//   mask "<nama>m" dulu lalu retry mask null bila gagal,
//   version>=102 slot 2..4, nama "NULL" dilewati slot
//   utuh (slot pertama "NULL" tetap dimuat), gagal total
//   slot null, return 1 selalu.
//
// Kalau slot GOT sink/global wajib mana pun tidak ada di
// salah satu DSO (panggilan langsung / nama slot di luar
// kandidat), setup case terkait gagal eksplisit: klaim
// tidak diturunkan ke bukti state-akhir saja dan simbol
// tetap reversed.
//
// BELUM TERBUKTI: belum di-build/dijalankan di perangkat
// (tugas worker: tulis saja, jangan build/run/commit);
// keberadaan slot GOT ke-23 sink wajib + 35 global di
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
#include <limits>
#include <string>
#include <sys/mman.h>
#include <unistd.h>
#include <utility>
#include <vector>

namespace wave76 {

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
    alignas(16) unsigned char decisionMaker[0x9DC];
    alignas(16) unsigned char statMessage[140 * 0x10];
    uint32_t totalMsg = 0;
    unsigned char usingSex = 0;
    unsigned char usingRespect = 0;
    float statFloat[82];
    int32_t statInt[223];
    float statReaction[59];
    uint32_t pedsKilled[32];
    int32_t favRadio[14];
    int32_t timesAttempted[100];
    char lastMission[8];
    unsigned char bShowUpdate = 0;
    uint32_t counters[16];
    uint32_t timerMs = 0;
    alignas(16) unsigned char audioEngine[0x40];
    alignas(16) unsigned char theText[0x40];
    int32_t listenTimes[14];
    uint16_t gxtFake[16];
    alignas(16) unsigned char bugstar[0xE8];
    void* bugVtable[8];
    alignas(16) unsigned char lineBuf[128];
    alignas(16) unsigned char fileFake[0x40];
    void* pedStatsPtr = nullptr;
    alignas(16) unsigned char pedStats[8 * 0x34];
    void* dirtTextures[16];
    alignas(16) unsigned char srcTex[0x68];
    alignas(16) unsigned char srcRaster[0x48];
    alignas(16) unsigned char copyTex[16 * 0x68];
    alignas(16) unsigned char copyRaster[16 * 0x48];
    unsigned char pixels[16][64];
    void* modelInfoPtrs[64];
    alignas(16) unsigned char modelInfo[0x40];
    alignas(16) unsigned char colModel[0x40];
    alignas(16) unsigned char objectInfo[10 * 0x58];
    alignas(16) unsigned char object[0x1D0];
    alignas(16) unsigned char fxEmitter[0x40];
    char fxNames[4][32];
    alignas(16) unsigned char fxTex[8 * 0x68];
    char lines[16][160];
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
        {F.decisionMaker, sizeof F.decisionMaker, "DECISIONMAKER"},
        {F.statMessage, sizeof F.statMessage, "STATMSG"},
        {F.audioEngine, sizeof F.audioEngine, "AUDIOENGINE"},
        {F.theText, sizeof F.theText, "THETEXT"},
        {reinterpret_cast<const unsigned char*>(F.listenTimes),
         sizeof F.listenTimes, "LISTEN"},
        {reinterpret_cast<const unsigned char*>(F.gxtFake),
         sizeof F.gxtFake, "GXTF"},
        {F.bugstar, sizeof F.bugstar, "BUGSTAR"},
        {F.lineBuf, sizeof F.lineBuf, "LINEBUF"},
        {F.fileFake, sizeof F.fileFake, "FILEFAKE"},
        {F.pedStats, sizeof F.pedStats, "PEDSTATS"},
        {F.srcTex, sizeof F.srcTex, "SRCTEX"},
        {F.srcRaster, sizeof F.srcRaster, "SRCRASTER"},
        {F.copyTex, sizeof F.copyTex, "COPYTEX"},
        {F.copyRaster, sizeof F.copyRaster, "COPYRASTER"},
        {reinterpret_cast<const unsigned char*>(F.pixels),
         sizeof F.pixels, "PIXELS"},
        {F.modelInfo, sizeof F.modelInfo, "MODELINFO"},
        {F.colModel, sizeof F.colModel, "COLMODEL"},
        {F.objectInfo, sizeof F.objectInfo, "OBJINFO"},
        {F.object, sizeof F.object, "OBJECT"},
        {F.fxEmitter, sizeof F.fxEmitter, "FXEMITTER"},
        {reinterpret_cast<const unsigned char*>(F.fxNames),
         sizeof F.fxNames, "FXNAMES"},
        {F.fxTex, sizeof F.fxTex, "FXTEX"},
        {reinterpret_cast<const unsigned char*>(F.lines),
         sizeof F.lines, "LINES"},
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
    Queue linePick;     // indeks baris, -1=null
    Queue texReadPick;  // 0=null, 1=SRCTEX, >=2=FXTEX[pick-2]
    Queue fopenPick;    // 0=null, 1=FILEFAKE
    Queue fgetcVals;    // char preset per fgetc
    int32_t txdSlot = 7;
    int32_t copyLevel = 0;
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
void rec_DecisionCtor(void* self) {
    Fixture& F = g_fix[g_side];
    long long idx =
        (static_cast<const unsigned char*>(self) -
         F.decisionMaker) / 0x3C;
    wr<uint32_t>(self, 0x00, 0xD000u + (uint32_t)idx);
    wr<unsigned char>(self, 0x3B, 0x11);
    out("CDecision::CDecision(idx=" + num(idx) + ")");
}
void rec_DecisionSetDefault(void* self) {
    Fixture& F = g_fix[g_side];
    long long idx =
        (static_cast<const unsigned char*>(self) -
         F.decisionMaker) / 0x3C;
    wr<uint32_t>(self, 0x04, 0xE000u + (uint32_t)idx);
    wr<unsigned char>(self, 0x3A, 0x22);
    out("CDecision::SetDefault(idx=" + num(idx) + ")");
}
int32_t* rec_ListenTimes(void* self) {
    out("CAudioEngine::GetRadioStationListenTimes(" +
        tagPtr(self) + ")->LISTEN");
    return g_fix[g_side].listenTimes;
}
uint16_t* rec_TextGet(void* self, const char* label) {
    out("CText::Get(" + tagPtr(self) + "," + strArg(label) +
        ")->GXTF");
    return g_fix[g_side].gxtFake;
}
void rec_HudHelp(const char* label, uint16_t* gxt, bool a,
                 bool b, bool cc, uint32_t d) {
    out("CHud::SetHelpMessage(" + strArg(label) + "," +
        tagPtr(gxt) + "," + num(a ? 1 : 0) + "," +
        num(b ? 1 : 0) + "," + num(cc ? 1 : 0) + "," +
        unum(d) + ")");
}
void rec_SetDir(const char* dir) {
    out("CFileMgr::SetDir(" + strArg(dir) + ")");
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
    char* ret = (pick >= 0 && pick < 16) ? F.lines[pick] : nullptr;
    out("CFileLoader::LoadLine(" + unum(file) + ")->" +
        (ret ? "LINE" + num(pick) : std::string("null")) + mark);
    return ret;
}
void rec_CloseFile(uint64_t file) {
    out("CFileMgr::CloseFile(" + unum(file) + ")");
}
void* rec_NewArray(size_t size) {
    out("operator new[](" + unum(size) + ")->LINEBUF");
    return g_fix[g_side].lineBuf;
}
void rec_DeleteArray(void* p) {
    out("operator delete[](" + tagPtr(p) + ")");
}
void* rec_Fopen(const char* name, const char* mode) {
    std::string mark;
    long long pick = qnext(g_pre.fopenPick, 1, mark);
    void* ret = pick ? (void*)g_fix[g_side].fileFake : nullptr;
    out("fopen(" + strArg(name) + "," + strArg(mode) + ")->" +
        tagPtr(ret) + mark);
    return ret;
}
int32_t rec_Fgetc(void* file) {
    std::string mark;
    long long v = qnext(g_pre.fgetcVals, -1, mark);
    out("fgetc(" + tagPtr(file) + ")->" + num(v) + mark);
    return (int32_t)v;
}
int32_t rec_Fclose(void* file) {
    out("fclose(" + tagPtr(file) + ")->0");
    return 0;
}
void rec_ParseLine(void* self, char* buff) {
    size_t n = std::strlen(buff);
    out("ParseParameterLine(" + tagPtr(self) + ",len=" +
        unum(n) + ",hex=" +
        hexBytes(reinterpret_cast<const unsigned char*>(buff),
                 n) +
        ")");
}
int32_t rec_FindTxdSlot(const char* name) {
    out("CTxdStore::FindTxdSlot(" + strArg(name) + ")->" +
        num(g_pre.txdSlot));
    return g_pre.txdSlot;
}
void rec_PushTxd() { out("CTxdStore::PushCurrentTxd()"); }
void rec_SetCurrentTxd(int32_t slot, const char* dbname) {
    out("CTxdStore::SetCurrentTxd(" + num(slot) + "," +
        strArg(dbname) + ")");
}
void rec_PopTxd() { out("CTxdStore::PopCurrentTxd()"); }
void* rec_CopyTexture(void* texture) {
    Fixture& F = g_fix[g_side];
    int32_t level = g_pre.copyLevel++;
    void* ret = nullptr;
    if (level >= 0 && level < 16) {
        ret = F.copyTex + level * 0x68;
        wr<void*>(ret, 0x00, F.copyRaster + level * 0x48);
    }
    out("CClothesBuilder::CopyTexture(" + tagPtr(texture) +
        ")->" + tagPtr(ret));
    return ret;
}
void* rec_TextureRead(const char* name, const char* mask) {
    std::string mark;
    long long pick = qnext(g_pre.texReadPick, 1, mark);
    Fixture& F = g_fix[g_side];
    void* ret = nullptr;
    if (pick == 1) ret = F.srcTex;
    else if (pick >= 2 && pick < 10)
        ret = F.fxTex + (pick - 2) * 0x68;
    out("RwTextureRead(" + strArg(name) + "," + strArg(mask) +
        ")->" + tagPtr(ret) + mark);
    return ret;
}
void* rec_TextureSetName(void* texture, const char* name) {
    out("RwTextureSetName(" + tagPtr(texture) + "," +
        strArg(name) + ")->" + tagPtr(texture));
    return texture;
}
unsigned char* rec_RasterLock(void* raster, uint8_t level,
                              int32_t mode) {
    Fixture& F = g_fix[g_side];
    unsigned char* ret = F.pixels[0];
    const unsigned char* q =
        static_cast<const unsigned char*>(raster);
    if (q >= F.copyRaster && q < F.copyRaster + sizeof F.copyRaster)
        ret = F.pixels[(q - F.copyRaster) / 0x48];
    out("RwRasterLock(" + tagPtr(raster) + "," + num(level) +
        "," + num(mode) + ")->" + tagPtr(ret));
    return ret;
}
void rec_RasterUnlock(void* raster) {
    out("RwRasterUnlock(" + tagPtr(raster) + ")");
}

void seedBase(int side) {
    g_side = side;
    Fixture& F = g_fix[side];
    std::memset(static_cast<void*>(&F), 0x5A, sizeof F);
    F.totalMsg = 77;
    F.usingSex = 1;
    F.usingRespect = 1;
    for (int i = 0; i < 82; ++i) F.statFloat[i] = 1000.0f + i;
    for (int i = 0; i < 223; ++i) F.statInt[i] = 2000 + i;
    for (int i = 0; i < 59; ++i) F.statReaction[i] = -7.0f - i;
    for (int i = 0; i < 32; ++i) F.pedsKilled[i] = 300u + i;
    for (int i = 0; i < 14; ++i) {
        F.favRadio[i] = -50 - i;
        F.listenTimes[i] = i * 3 - 5;
    }
    for (int i = 0; i < 100; ++i) F.timesAttempted[i] = 400 + i;
    std::memcpy(F.lastMission, "ABCDEFG", 8);
    F.bShowUpdate = 1;
    for (int i = 0; i < 16; ++i) F.counters[i] = 5000u + i;
    F.timerMs = 999;
    for (int i = 0; i < 16; ++i) F.gxtFake[i] = (uint16_t)(0x100 + i);
    for (int i = 0; i < 8; ++i) F.bugVtable[i] = nullptr;
    F.bugVtable[5] =
        reinterpret_cast<void*>(&rec_ParseLine);
    wr<void*>(F.bugstar, 0x00, F.bugVtable);
    F.pedStatsPtr = F.pedStats;
    for (int i = 0; i < 16; ++i) F.dirtTextures[i] = nullptr;
    wr<void*>(F.srcTex, 0x00, F.srcRaster);
    wr<uint32_t>(F.srcTex, 0x60, 0xAABBCCDDu);
    wr<int32_t>(F.srcRaster, 0x18, 3);
    wr<int32_t>(F.srcRaster, 0x1C, 2);
    for (int i = 0; i < 16; ++i)
        for (int j = 0; j < 64; ++j)
            F.pixels[i][j] = (unsigned char)(j * 13 + i * 7 + 1);
    for (int i = 0; i < 64; ++i) F.modelInfoPtrs[i] = nullptr;
    wr<int16_t>(F.modelInfo, 0x2A, -1);
    wr<void*>(F.modelInfo, 0x30, F.colModel);
    wr<float>(F.colModel, 0x08, -2.5f);
    for (int i = 0; i < 16; ++i) F.lines[i][0] = '\0';
    for (int i = 0; i < 4; ++i) F.fxNames[i][0] = '\0';
}
void setLine(int side, int idx, const char* s) {
    std::snprintf(g_fix[side].lines[idx],
                  sizeof g_fix[side].lines[idx], "%s", s);
}
void seedMsg(int side, int idx, uint16_t stat, uint8_t processed,
             uint8_t condition, float value, const char* label) {
    unsigned char* m = g_fix[side].statMessage + idx * 0x10;
    wr<uint16_t>(m, 0x00, stat);
    wr<uint8_t>(m, 0x02, processed);
    wr<uint8_t>(m, 0x03, condition);
    wr<float>(m, 0x04, value);
    std::memset(m + 0x08, 0, 8);
    std::snprintf(reinterpret_cast<char*>(m + 0x08), 8, "%s",
                  label);
}
std::string msgState(int side, int idx) {
    const unsigned char* m =
        g_fix[side].statMessage + idx * 0x10;
    return "msg" + num(idx) + "(stat=" +
           unum(rd<uint16_t>(m, 0x00)) + ",proc=" +
           unum(rd<uint8_t>(m, 0x02)) + ",cond=" +
           unum(rd<uint8_t>(m, 0x03)) + ",val=" +
           fnum(rd<float>(m, 0x04)) + ",label=\"" +
           std::string(reinterpret_cast<const char*>(m + 0x08)) +
           "\")";
}
std::string pedStatState(int side, int idx) {
    const unsigned char* e = g_fix[side].pedStats + idx * 0x34;
    return "pedstat" + num(idx) + "(type=" +
           num(rd<int32_t>(e, 0x00)) + ",name=\"" +
           std::string(reinterpret_cast<const char*>(e + 0x04)) +
           "\",flee=" + fnum(rd<float>(e, 0x1C)) +
           ",head=" + fnum(rd<float>(e, 0x20)) + ",fear=" +
           num(rd<int8_t>(e, 0x24)) + ",temper=" +
           num(rd<int8_t>(e, 0x25)) + ",law=" +
           num(rd<int8_t>(e, 0x26)) + ",sexy=" +
           num(rd<int8_t>(e, 0x27)) + ",atk=" +
           fnum(rd<float>(e, 0x28)) + ",def=" +
           fnum(rd<float>(e, 0x2C)) + ",flags=" +
           unum(rd<uint16_t>(e, 0x30)) + ",dm=" +
           num(rd<int8_t>(e, 0x32)) + ",pad33=" +
           hexBytes(e + 0x33, 1) + ")";
}
std::string objectState(int side) {
    Fixture& F = g_fix[side];
    auto bits = [&](size_t off) {
        return hex32(rd<uint32_t>(F.object, off));
    };
    return "object(pInfo=" +
           tagPtr(rd<void*>(F.object, 0x1C4)) + ",phys=" +
           hex32(rd<uint32_t>(F.object, 0x64)) + ",mass=" +
           fnum(rd<float>(F.object, 0xB0)) + "/" + bits(0xB0) +
           ",turn=" + fnum(rd<float>(F.object, 0xB4)) +
           ",air=" + fnum(rd<float>(F.object, 0xBC)) +
           ",elas=" + fnum(rd<float>(F.object, 0xC0)) +
           ",buoy=" + fnum(rd<float>(F.object, 0xC4)) +
           ",com=(" + fnum(rd<float>(F.object, 0xC8)) + "," +
           fnum(rd<float>(F.object, 0xCC)) + "," +
           fnum(rd<float>(F.object, 0xD0)) + "),objFlags=" +
           hex32(rd<uint32_t>(F.object, 0x1A4)) +
           ",collEff=" + unum(rd<uint8_t>(F.object, 0x1A8)) +
           ",hash=" + hashBytes(F.object, sizeof F.object) + ")";
}
void seedObjectInfo(int side, int idx, float mass, uint8_t f1c,
                    uint8_t f1d) {
    unsigned char* e = g_fix[side].objectInfo + idx * 0x58;
    wr<float>(e, 0x00, mass);
    wr<float>(e, 0x04, 11.0f + idx);
    wr<float>(e, 0x08, 0.25f);
    wr<float>(e, 0x0C, 0.5f);
    wr<float>(e, 0x10, 0.75f);
    wr<uint8_t>(e, 0x1C, f1c);
    wr<uint8_t>(e, 0x1D, f1d);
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

constexpr uint32_t kM_decision = 1u << 0;
constexpr uint32_t kM_statsInit = 1u << 1;
constexpr uint32_t kM_statsCond = 1u << 2;
constexpr uint32_t kM_bug = 1u << 3;
constexpr uint32_t kM_pedstats = 1u << 4;
constexpr uint32_t kM_dirt = 1u << 5;
constexpr uint32_t kM_objdata = 1u << 6;
constexpr uint32_t kM_fxtex = 1u << 7;
constexpr uint32_t kM_statsFile =
    kM_statsInit | kM_statsCond;
constexpr uint32_t kM_file = kM_statsFile | kM_pedstats;

struct Sink {
    const char* name;
    void* fn;
    uint32_t mask;
};
const Sink kSinks[] = {
    {"_ZN9CDecisionC1Ev",
     reinterpret_cast<void*>(&rec_DecisionCtor), kM_decision},
    {"_ZN9CDecision10SetDefaultEv",
     reinterpret_cast<void*>(&rec_DecisionSetDefault),
     kM_decision},
    {"_ZN12CAudioEngine26GetRadioStationListenTimesEv",
     reinterpret_cast<void*>(&rec_ListenTimes), kM_statsInit},
    {"_ZN5CText3GetEPKc",
     reinterpret_cast<void*>(&rec_TextGet), kM_statsInit},
    {"_ZN4CHud14SetHelpMessageEPKcPtbbbj",
     reinterpret_cast<void*>(&rec_HudHelp), kM_statsInit},
    {"_ZN8CFileMgr6SetDirEPKc",
     reinterpret_cast<void*>(&rec_SetDir), kM_statsFile},
    {"_ZN8CFileMgr8OpenFileEPKcS1_",
     reinterpret_cast<void*>(&rec_OpenFile), kM_file},
    {"_ZN11CFileLoader8LoadLineEy",
     reinterpret_cast<void*>(&rec_LoadLine), kM_file},
    {"_ZN8CFileMgr9CloseFileEy",
     reinterpret_cast<void*>(&rec_CloseFile), kM_file},
    {"_Znam", reinterpret_cast<void*>(&rec_NewArray), kM_bug},
    {"_ZdaPv", reinterpret_cast<void*>(&rec_DeleteArray),
     kM_bug},
    {"fopen", reinterpret_cast<void*>(&rec_Fopen), kM_bug},
    {"fgetc", reinterpret_cast<void*>(&rec_Fgetc), kM_bug},
    {"fclose", reinterpret_cast<void*>(&rec_Fclose), kM_bug},
    {"_ZN9CTxdStore11FindTxdSlotEPKc",
     reinterpret_cast<void*>(&rec_FindTxdSlot), kM_dirt},
    {"_ZN9CTxdStore14PushCurrentTxdEv",
     reinterpret_cast<void*>(&rec_PushTxd), kM_dirt},
    {"_ZN9CTxdStore13SetCurrentTxdEiPKc",
     reinterpret_cast<void*>(&rec_SetCurrentTxd), kM_dirt},
    {"_ZN9CTxdStore13PopCurrentTxdEv",
     reinterpret_cast<void*>(&rec_PopTxd), kM_dirt},
    {"_ZN15CClothesBuilder11CopyTextureEP9RwTexture",
     reinterpret_cast<void*>(&rec_CopyTexture), kM_dirt},
    {"_Z13RwTextureReadPKcS0_",
     reinterpret_cast<void*>(&rec_TextureRead),
     kM_dirt | kM_fxtex},
    {"_Z16RwTextureSetNameP9RwTexturePKc",
     reinterpret_cast<void*>(&rec_TextureSetName), kM_dirt},
    {"_Z12RwRasterLockP8RwRasterhi",
     reinterpret_cast<void*>(&rec_RasterLock), kM_dirt},
    {"_Z14RwRasterUnlockP8RwRaster",
     reinterpret_cast<void*>(&rec_RasterUnlock), kM_dirt},
};

using DecisionFn = void (*)(void*);
using VoidFn = void (*)();
using BugFn = void (*)(void*);
using DirtFn = bool (*)();
using ObjDataFn = void (*)(int32_t, void*);
using FxTexFn = uint8_t (*)(void*, void*, int32_t);
struct Fns {
    DecisionFn decision[2];
    VoidFn statsInit[2];
    VoidFn statsCond[2];
    BugFn bug[2];
    VoidFn pedstats[2];
    DirtFn dirt[2];
    ObjDataFn objdata[2];
    FxTexFn fxtex[2];
};

bool setup(dt::Ctx& c, Sides& s, Fns& f, uint32_t want) {
    if (!c.pair("_ZN14CDecisionMakerC2Ev", f.decision[0],
                f.decision[1]) ||
        !c.pair("_ZN6CStats4InitEv", f.statsInit[0],
                f.statsInit[1]) ||
        !c.pair("_ZN6CStats24LoadStatUpdateConditionsEv",
                f.statsCond[0], f.statsCond[1]) ||
        !c.pair("_ZN10CBugstarPC14ReadConfigDataEv", f.bug[0],
                f.bug[1]) ||
        !c.pair("_ZN9CPedStats12LoadPedStatsEv", f.pedstats[0],
                f.pedstats[1]) ||
        !c.pair("_ZN14CCarFXRenderer21InitialiseDirtTextureEv",
                f.dirt[0], f.dirt[1]) ||
        !c.pair("_ZN11CObjectData13SetObjectDataEiR7CObject",
                f.objdata[0], f.objdata[1]) ||
        !c.pair("_ZN13FxEmitterBP_c12LoadTexturesEP10FxName32_ti",
                f.fxtex[0], f.fxtex[1]))
        return false;
    bool ok = true;
    auto patchSlots = [&](int side, const std::string& name,
                          void* value, bool& found) {
        void* anchor = reinterpret_cast<void*>(f.decision[side]);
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
                    (std::string("w76 slot GOT ") +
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
            {"_ZN6CStats11StatMessageE", (void*)F.statMessage,
             kM_statsFile},
            {"_ZN6CStats20TotalNumStatMessagesE",
             (void*)&F.totalMsg, kM_statsFile},
            {"_ZN6CStats13usingSexCheatE", (void*)&F.usingSex,
             kM_statsInit},
            {"_ZN6CStats17usingRespectCheatE",
             (void*)&F.usingRespect, kM_statsInit},
            {"_ZN6CStats14StatTypesFloatE", (void*)F.statFloat,
             kM_statsInit},
            {"_ZN6CStats12StatTypesIntE", (void*)F.statInt,
             kM_statsInit},
            {"_ZN6CStats17StatReactionValueE",
             (void*)F.statReaction, kM_statsInit},
            {"_ZN6CStats20PedsKilledOfThisTypeE",
             (void*)F.pedsKilled, kM_statsInit},
            {"_ZN6CStats24FavoriteRadioStationListE",
             (void*)F.favRadio, kM_statsInit},
            {"_ZN6CStats21TimesMissionAttemptedE",
             (void*)F.timesAttempted, kM_statsInit},
            {"_ZN6CStats21LastMissionPassedNameE",
             (void*)F.lastMission, kM_statsInit},
            {"_ZN6CStats16bShowUpdateStatsE",
             (void*)&F.bShowUpdate, kM_statsInit},
            {"_ZN6CStats22m_SprintStaminaCounterE",
             (void*)&F.counters[0], kM_statsInit},
            {"_ZN6CStats21m_CycleStaminaCounterE",
             (void*)&F.counters[1], kM_statsInit},
            {"_ZN6CStats19m_CycleSkillCounterE",
             (void*)&F.counters[2], kM_statsInit},
            {"_ZN6CStats20m_SwimStaminaCounterE",
             (void*)&F.counters[3], kM_statsInit},
            {"_ZN6CStats23m_SwimUnderWaterCounterE",
             (void*)&F.counters[4], kM_statsInit},
            {"_ZN6CStats16m_DrivingCounterE",
             (void*)&F.counters[5], kM_statsInit},
            {"_ZN6CStats15m_FlyingCounterE",
             (void*)&F.counters[6], kM_statsInit},
            {"_ZN6CStats13m_BoatCounterE",
             (void*)&F.counters[7], kM_statsInit},
            {"_ZN6CStats13m_BikeCounterE",
             (void*)&F.counters[8], kM_statsInit},
            {"_ZN6CStats12m_FatCounterE",
             (void*)&F.counters[9], kM_statsInit},
            {"_ZN6CStats16m_RunningCounterE",
             (void*)&F.counters[10], kM_statsInit},
            {"_ZN6CStats15m_WeaponCounterE",
             (void*)&F.counters[11], kM_statsInit},
            {"_ZN6CStats14m_DeathCounterE",
             (void*)&F.counters[12], kM_statsInit},
            {"_ZN6CStats18m_MaxHealthCounterE",
             (void*)&F.counters[13], kM_statsInit},
            {"_ZN6CStats20m_AddToHealthCounterE",
             (void*)&F.counters[14], kM_statsInit},
            {"_ZN6CStats21m_LastWeaponTypeFiredE",
             (void*)&F.counters[15], kM_statsInit},
            {"_ZN6CTimer22m_snTimeInMillisecondsE",
             (void*)&F.timerMs, kM_statsInit},
            {"AudioEngine", (void*)F.audioEngine, kM_statsInit},
            {"TheText", (void*)F.theText, kM_statsInit},
            {"_ZN9CPedStats13ms_apPedStatsE",
             (void*)&F.pedStatsPtr, kM_pedstats},
            {"_ZN14CCarFXRenderer16ms_aDirtTexturesE",
             (void*)F.dirtTextures, kM_dirt},
            {"_ZN10CModelInfo16ms_modelInfoPtrsE",
             (void*)F.modelInfoPtrs, kM_objdata},
            {"_ZN11CObjectData14ms_aObjectInfoE",
             (void*)F.objectInfo, kM_objdata},
        };
        for (const Global& g : globals) {
            if (!(g.mask & want)) continue;
            bool found = false;
            if (side)
                patchSlots(side, std::string("rev_") + g.name,
                           g.value, found);
            patchSlots(side, g.name, g.value, found);
            c.check(found,
                    (std::string("w76 slot GOT data ") +
                     (side ? "rev " : "orig ") + g.name)
                        .c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w76 GOT patch sink+global sisa-kecil");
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

} // namespace wave76

// ------------------------------------------------------------- cases
DT_TEST(wave76, w76_decision_ctor, "_ZN14CDecisionMakerC2Ev") {
    using namespace wave76;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_decision)) return;
    script(c,
           {"CDecision::CDecision(idx=0)",
            "CDecision::CDecision(idx=40)",
            "CDecision::SetDefault(idx=0)",
            "CDecision::SetDefault(idx=40)",
            "elem0=(0x0000d000,0x0000e000,11,22)",
            "elem40=(0x0000d028,0x0000e028,11,22)",
            "tail=5a5a5a5a"},
           {"BADPTR", ":EMPTY"},
           "w76 decision ctor dua pass 41 elemen",
           [&](int side) {
               Fixture& F = g_fix[side];
               f.decision[side](F.decisionMaker);
               auto elem = [&](int idx) {
                   const unsigned char* e =
                       F.decisionMaker + idx * 0x3C;
                   return "elem" + num(idx) + "=(" +
                          hex32(rd<uint32_t>(e, 0x00)) + "," +
                          hex32(rd<uint32_t>(e, 0x04)) + "," +
                          hexBytes(e + 0x3B, 1) + "," +
                          hexBytes(e + 0x3A, 1) + ")";
               };
               out(elem(0));
               out(elem(40));
               out("hash=" +
                   hashBytes(F.decisionMaker, 0x99C));
               out("tail=" +
                   hexBytes(F.decisionMaker + 0x99C, 4));
           });
}

DT_TEST(wave76, w76_stats_init, "_ZN6CStats4InitEv") {
    using namespace wave76;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_statsInit)) return;
    script(c,
           {"CText::Get(THETEXT,\"LBLA\")->GXTF",
            "CHud::SetHelpMessage(\"LBLA\",GXTF,0,0,0,0)",
            "CAudioEngine::GetRadioStationListenTimes"
            "(AUDIOENGINE)->LISTEN",
            "CFileMgr::SetDir(\"\")",
            "CFileMgr::OpenFile(\"DATA\\AR_STATS.DAT\",\"rb\")",
            "CFileMgr::OpenFile(\"DATA\\STATDISP.DAT\",\"rb\")",
            "timer=0", "float24=569.0000", "float22=100.0000",
            "reaction3=1.5000", "reaction58=-2.2500",
            "total=2",
            "msg0(stat=24,proc=0,cond=1,val=500.0000,"
            "label=\"NEWLBL\")",
            "msg1(stat=30,proc=1,cond=0,val=10.0000,"
            "label=\"FATLBL\")",
            "fav=[-5,-2,1,4,7,10,13,16,19,22,25,28,31,34]",
            "using=(0,0)",
            "counters=[0,0,5002,0,5004,0,0,0,0,0,0,5011,"
            "5012,5013,5014,5015]",
            "lastMission=0000000000000000"},
           {"BADPTR", ":EMPTY"},
           "w76 stats init reset cek hud load counter quirk",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.totalMsg = 4;
               seedMsg(side, 0, 24, 0, 1, 500.0f, "LBLA");
               seedMsg(side, 1, 24, 1, 0, 500.0f, "LBLB");
               seedMsg(side, 2, 22, 0, 0, 50.0f, "LBLC");
               seedMsg(side, 3, 121, 0, 1, -1.0f, "LBLD");
               setLine(side, 0, "# komentar");
               setLine(side, 1, "3 REACT 1.5");
               setLine(side, 2, "58 LAST -2.25");
               setLine(side, 3, "");
               setLine(side, 4,
                       "24 HEALTH morethan 500.0 NEWLBL");
               setLine(side, 5, "30 FAT lessthan 10.0 FATLBL");
               g_pre.linePick.set({0, 1, 2, 3, -1, 4, 5, -1});
               f.statsInit[side]();
               out("timer=" + unum(F.timerMs));
               out("float24=" + fnum(F.statFloat[24]));
               out("float22=" + fnum(F.statFloat[22]));
               out("floatHash=" + hashBytes(
                       reinterpret_cast<const unsigned char*>(
                           F.statFloat),
                       sizeof F.statFloat));
               out("intHash=" + hashBytes(
                       reinterpret_cast<const unsigned char*>(
                           F.statInt),
                       sizeof F.statInt));
               out("reaction3=" + fnum(F.statReaction[3]));
               out("reaction58=" + fnum(F.statReaction[58]));
               out("reaction0=" + fnum(F.statReaction[0]));
               out("total=" + unum(F.totalMsg));
               out(msgState(side, 0));
               out(msgState(side, 1));
               std::string fav = "fav=[";
               for (int i = 0; i < 14; ++i) {
                   if (i) fav += ",";
                   fav += num(F.favRadio[i]);
               }
               out(fav + "]");
               out("using=(" + unum(F.usingSex) + "," +
                   unum(F.usingRespect) + ")");
               std::string cnt = "counters=[";
               for (int i = 0; i < 16; ++i) {
                   if (i) cnt += ",";
                   cnt += unum(F.counters[i]);
               }
               out(cnt + "]");
               out("pedsHash=" + hashBytes(
                       reinterpret_cast<const unsigned char*>(
                           F.pedsKilled),
                       sizeof F.pedsKilled));
               out("timesHash=" + hashBytes(
                       reinterpret_cast<const unsigned char*>(
                           F.timesAttempted),
                       sizeof F.timesAttempted));
               out("lastMission=" +
                   hexBytes(reinterpret_cast<const unsigned char*>(
                                F.lastMission),
                            8));
           });
    script(c,
           {"CAudioEngine::GetRadioStationListenTimes"
            "(AUDIOENGINE)->LISTEN",
            "total=0", "reaction3=-10.0000",
            "float24=569.0000"},
           {"CText::Get", "CHud::SetHelpMessage", "BADPTR",
            ":EMPTY"},
           "w76 stats init tanpa pesan file eof langsung",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.bShowUpdate = 0;
               F.totalMsg = 0;
               g_pre.linePick.set({-1, -1});
               f.statsInit[side]();
               out("total=" + unum(F.totalMsg));
               out("reaction3=" + fnum(F.statReaction[3]));
               out("float24=" + fnum(F.statFloat[24]));
               out("float22=" + fnum(F.statFloat[22]));
           });
}

DT_TEST(wave76, w76_stats_cond,
        "_ZN6CStats24LoadStatUpdateConditionsEv") {
    using namespace wave76;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_statsCond)) return;
    script(c,
           {"CFileMgr::SetDir(\"\")",
            "CFileMgr::OpenFile(\"DATA\\STATDISP.DAT\",\"rb\")",
            "CFileMgr::CloseFile(43968)",
            "total=4",
            "msg0(stat=24,proc=0,cond=1,val=500.0000,"
            "label=\"LABEL1\")",
            "msg1(stat=22,proc=1,cond=0,val=50.5000,"
            "label=\"LABEL2\")",
            "msg2(stat=120,proc=9,cond=7,val=3.2500,"
            "label=\"LABEL3\")",
            "msg3(stat=999,proc=0,cond=1,val=-1.5000,"
            "label=\"LBL9999\")"},
           {"BADPTR", ":EMPTY"},
           "w76 stats cond morethan lessthan asing quirk",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedMsg(side, 2, 1, 9, 7, 0.0f, "OLD");
               setLine(side, 0, "# komentar");
               setLine(side, 1, "");
               setLine(side, 2,
                       "24 HEALTH morethan 500.0 LABEL1");
               setLine(side, 3,
                       "22 STAM lessthan 50.5 LABEL2");
               setLine(side, 4,
                       "120 INT weirdcond 3.25 LABEL3");
               setLine(side, 5,
                       "999 BIG morethan -1.5 LBL9999");
               g_pre.linePick.set({0, 1, 2, 3, 4, 5, -1});
               f.statsCond[side]();
               out("total=" + unum(F.totalMsg));
               for (int i = 0; i < 4; ++i)
                   out(msgState(side, i));
               out("msg4hash=" +
                   hashBytes(F.statMessage + 4 * 0x10, 0x10));
           });
    script(c,
           {"CFileMgr::OpenFile(\"DATA\\STATDISP.DAT\",\"rb\")",
            "CFileMgr::CloseFile(43968)", "total=0"},
           {"BADPTR", ":EMPTY"},
           "w76 stats cond eof langsung total nol",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.linePick.set({-1});
               f.statsCond[side]();
               out("total=" + unum(F.totalMsg));
               out("msg0hash=" +
                   hashBytes(F.statMessage, 0x10));
           });
    script(c,
           {"total=130",
            "msg129(stat=1,proc=0,cond=1,val=1.0000,"
            "label=\"L1\")"},
           {"BADPTR", ":EMPTY"},
           "w76 stats cond 130 baris tanpa cap quirk",
           [&](int side) {
               Fixture& F = g_fix[side];
               setLine(side, 0, "1 A morethan 1.0 L1");
               std::vector<long long> picks(130, 0);
               picks.push_back(-1);
               g_pre.linePick.set(picks);
               f.statsCond[side]();
               out("total=" + unum(F.totalMsg));
               out(msgState(side, 129));
               out("msg130hash=" +
                   hashBytes(F.statMessage + 130 * 0x10, 0x10));
           });
}

DT_TEST(wave76, w76_bugstar_config,
        "_ZN10CBugstarPC14ReadConfigDataEv") {
    using namespace wave76;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_bug)) return;
    script(c,
           {"operator new[](100)->LINEBUF",
            "fopen(\"bugstar.cnf\",\"r\")->null"},
           {"fgetc", "ParseParameterLine", "fclose",
            "operator delete[]", "BADPTR", ":EMPTY"},
           "w76 bugstar fopen gagal buff bocor quirk",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.fopenPick.set({0});
               f.bug[side](F.bugstar);
               out("objHash=" +
                   hashBytes(F.bugstar, sizeof F.bugstar));
           });
    script(c,
           {"operator new[](100)->LINEBUF",
            "fopen(\"bugstar.cnf\",\"r\")->FILEFAKE",
            "ParseParameterLine(BUGSTAR,len=3,hex=61620a)",
            "ParseParameterLine(BUGSTAR,len=2,hex=630a)",
            "ParseParameterLine(BUGSTAR,len=1,hex=0a)",
            "ParseParameterLine(BUGSTAR,len=4,hex=78797a0a)",
            "fclose(FILEFAKE)->0",
            "operator delete[](LINEBUF)"},
           {"BADPTR", ":EMPTY"},
           "w76 bugstar empat baris parse fclose delete",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.fopenPick.set({1});
               g_pre.fgetcVals.set({'a', 'b', '\n', 'c', '\n',
                                    '\n', 'x', 'y', 'z', '\n',
                                    'Q', '\n'});
               f.bug[side](F.bugstar);
               out("buff=" + hexBytes(F.lineBuf, 8));
           });
    script(c,
           {"ParseParameterLine(BUGSTAR,len=91,hex=7171717171717171717171717171717171717171717171717171717171717171717171717171717171717171717171717171717171717171717171717171717171717171717171717171717171717171717171717171717171710a)",
            "ParseParameterLine(BUGSTAR,len=3,hex=610d0a)",
            "ParseParameterLine(BUGSTAR,len=2,hex=ff0a)",
            "ParseParameterLine(BUGSTAR,len=1,hex=0a)",
            "fclose(FILEFAKE)->0"},
           {"BADPTR", ":EMPTY"},
           "w76 bugstar baris panjang crlf eof ff kosong",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.fopenPick.set({1});
               std::vector<long long> chars(90, 'q');
               chars.push_back('\n');
               chars.insert(chars.end(),
                            {'a', '\r', '\n', -1, '\n', '\n'});
               g_pre.fgetcVals.set(chars);
               f.bug[side](F.bugstar);
           });
}

DT_TEST(wave76, w76_pedstats_load,
        "_ZN9CPedStats12LoadPedStatsEv") {
    using namespace wave76;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_pedstats)) return;
    script(c,
           {"CFileMgr::OpenFile(\"DATA\\PEDSTATS.DAT\",\"r\")",
            "CFileMgr::CloseFile(43968)",
            "pedstat0(type=0,name=\"PLAYER\",flee=20.0000,"
            "head=15.0000,fear=50,temper=51,law=52,sexy=53,"
            "atk=1.0000,def=1.0000,flags=0,dm=0,pad33=5a)",
            "pedstat1(type=1,name=\"COP\",flee=30.5000,"
            "head=10.2500,fear=44,temper=-1,law=-128,"
            "sexy=-1,atk=1.5000,def=0.5000,flags=1,dm=-56,"
            "pad33=5a)",
            "pedstat2(type=2,name=\"GANG\",flee=1.0000,"
            "head=2.0000,fear=3,temper=4,law=5,sexy=6,"
            "atk=7.0000,def=8.0000,flags=9,dm=10,pad33=5a)"},
           {"CFileMgr::SetDir", "BADPTR", ":EMPTY"},
           "w76 pedstats parse truncasi entry berurutan",
           [&](int side) {
               Fixture& F = g_fix[side];
               (void)F;
               setLine(side, 0, "# komentar");
               setLine(side, 1, "");
               setLine(side, 2,
                       "PLAYER 20.0 15.0 50 51 52 53 1.0 1.0 "
                       "0 0");
               setLine(side, 3,
                       "COP 30.5 10.25 300 -1 128 255 1.5 "
                       "0.5 65537 200");
               setLine(side, 4,
                       "GANG 1 2 3 4 5 6 7 8 9 10");
               g_pre.linePick.set({0, 1, 2, 3, 4, -1});
               f.pedstats[side]();
               for (int i = 0; i < 3; ++i)
                   out(pedStatState(side, i));
               out("entry3hash=" +
                   hashBytes(g_fix[side].pedStats + 3 * 0x34,
                             0x34));
           });
    script(c,
           {"CFileMgr::OpenFile(\"DATA\\PEDSTATS.DAT\",\"r\")",
            "CFileMgr::CloseFile(43968)"},
           {"CFileMgr::SetDir", "BADPTR", ":EMPTY"},
           "w76 pedstats eof langsung entry utuh",
           [&](int side) {
               g_pre.linePick.set({-1});
               f.pedstats[side]();
               out("entry0hash=" +
                   hashBytes(g_fix[side].pedStats, 0x34));
           });
}

DT_TEST(wave76, w76_dirt_texture,
        "_ZN14CCarFXRenderer21InitialiseDirtTextureEv") {
    using namespace wave76;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_dirt)) return;
    auto dirtState = [](int side) {
        Fixture& F = g_fix[side];
        return "dirt(ret-filter=" +
               hex32(rd<uint32_t>(F.srcTex, 0x60)) +
               ",slot0=" + tagPtr(F.dirtTextures[0]) +
               ",slot15=" + tagPtr(F.dirtTextures[15]) +
               ",pix0=" + hexBytes(F.pixels[0], 24) +
               ",pix15=" + hexBytes(F.pixels[15], 24) +
               ",pixHash=" +
               hashBytes(reinterpret_cast<const unsigned char*>(
                             F.pixels),
                         sizeof F.pixels) +
               ")";
    };
    script(c,
           {"CTxdStore::FindTxdSlot(\"vehicle\")->7",
            "CTxdStore::PushCurrentTxd()",
            "CTxdStore::SetCurrentTxd(7,null)",
            "RwTextureRead(\"vehiclegrunge256\",null)->SRCTEX",
            "CClothesBuilder::CopyTexture(SRCTEX)->COPYTEX",
            "RwTextureSetName(COPYTEX,\"vehiclegrunge256\")",
            "RwRasterLock(COPYRASTER,0,3)->PIXELS",
            "RwRasterUnlock(COPYRASTER)",
            "CClothesBuilder::CopyTexture(SRCTEX)->"
            "COPYTEX+0x618",
            "RwRasterLock(COPYRASTER+0x438,0,3)->PIXELS+0x3c0",
            "CTxdStore::PopCurrentTxd()",
            "dirt(ret-filter=0xaabbcc02,slot0=COPYTEX,"
            "slot15=COPYTEX+0x618"},
           {"BADPTR", ":EMPTY"},
           "w76 dirt 16 level pixel add level alpha utuh",
           [&](int side) {
               g_pre.txdSlot = 7;
               g_pre.texReadPick.set({1});
               out("ret=" + num(f.dirt[side]() ? 1 : 0));
               out(dirtState(side));
           });
    script(c,
           {"CTxdStore::SetCurrentTxd(-1,null)",
            "CTxdStore::PopCurrentTxd()"},
           {"BADPTR", ":EMPTY"},
           "w76 dirt width nol slot negatif tanpa tulis",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<int32_t>(F.srcRaster, 0x18, 0);
               g_pre.txdSlot = -1;
               g_pre.texReadPick.set({1});
               out("ret=" + num(f.dirt[side]() ? 1 : 0));
               out(dirtState(side));
           });
    script(c,
           {"CTxdStore::SetCurrentTxd(3,null)",
            "CTxdStore::PopCurrentTxd()"},
           {"BADPTR", ":EMPTY"},
           "w76 dirt height nol tanpa tulis pixel",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<int32_t>(F.srcRaster, 0x1C, 0);
               g_pre.txdSlot = 3;
               g_pre.texReadPick.set({1});
               out("ret=" + num(f.dirt[side]() ? 1 : 0));
               out(dirtState(side));
           });
}

DT_TEST(wave76, w76_object_data,
        "_ZN11CObjectData13SetObjectDataEiR7CObject") {
    using namespace wave76;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_objdata)) return;
    auto runObj = [&](int side, int32_t modelId, int16_t index,
                      float mass, uint8_t f1c, uint8_t f1d) {
        Fixture& F = g_fix[side];
        int infoIdx = index < 0 ? 0 : index;
        seedObjectInfo(side, infoIdx, mass, f1c, f1d);
        F.modelInfoPtrs[modelId] = F.modelInfo;
        wr<int16_t>(F.modelInfo, 0x2A, index);
        wr<uint32_t>(F.object, 0x64, 0x12345670u);
        wr<uint32_t>(F.object, 0x1A4, 0x12345670u);
        wr<float>(F.object, 0xC8, 9.0f);
        wr<float>(F.object, 0xCC, 9.0f);
        wr<float>(F.object, 0xD0, 9.0f);
        f.objdata[side](modelId, F.object);
        out(objectState(side));
    };
    script(c,
           {"object(pInfo=OBJINFO,phys=0x9234567c,mass="
            "99999.0000/0x47c34f80,turn=99999.0000"},
           {"BADPTR", ":EMPTY"},
           "w76 objectdata index minus satu preset nol",
           [&](int side) {
               runObj(side, 0, -1, 123.0f, 4, 7);
           });
    script(c,
           {"object(pInfo=OBJINFO+0x1b8,phys=0x12345690,"
            "mass=100.0000"},
           {"BADPTR", ":EMPTY"},
           "w76 objectdata index lima field1d enam",
           [&](int side) {
               runObj(side, 17, 5, 100.0f, 3, 6);
           });
    script(c,
           {"object(pInfo=OBJINFO+0x210,phys=0x9234567c,"
            "mass=99998.0000"},
           {"BADPTR", ":EMPTY"},
           "w76 objectdata heavy tepat field1c nol tujuh",
           [&](int side) {
               runObj(side, 63, 6, 99998.0f, 0, 7);
           });
    script(c,
           {"object(pInfo=OBJINFO+0x268,phys=0x9234567c,"
            "mass=nan/0x7fc00000"},
           {"BADPTR", ":EMPTY"},
           "w76 objectdata nan heavy field1d delapan com",
           [&](int side) {
               runObj(side, 2, 7,
                      std::numeric_limits<float>::quiet_NaN(),
                      0, 8);
           });
    script(c,
           {"object(pInfo=OBJINFO+0x2c0,phys=0x123456f0,"
            "mass=50.0000"},
           {"BADPTR", ":EMPTY"},
           "w76 objectdata field1d sembilan",
           [&](int side) {
               runObj(side, 3, 8, 50.0f, 0, 9);
           });
    script(c,
           {"object(pInfo=OBJINFO+0x318,phys=0x1234567c,"
            "mass=200000.0000"},
           {"BADPTR", ":EMPTY"},
           "w76 objectdata heavy field1d default",
           [&](int side) {
               runObj(side, 4, 9, 200000.0f, 2, 5);
           });
}

DT_TEST(wave76, w76_fx_textures,
        "_ZN13FxEmitterBP_c12LoadTexturesEP10FxName32_ti") {
    using namespace wave76;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_fxtex)) return;
    auto fxState = [](int side) {
        Fixture& F = g_fix[side];
        return "fx(ret-slots=" +
               tagPtr(rd<void*>(F.fxEmitter, 0x18)) + "," +
               tagPtr(rd<void*>(F.fxEmitter, 0x20)) + "," +
               tagPtr(rd<void*>(F.fxEmitter, 0x28)) + "," +
               tagPtr(rd<void*>(F.fxEmitter, 0x30)) + ")";
    };
    auto seedFx = [](int side, const char* a, const char* b,
                     const char* cc, const char* d) {
        Fixture& F = g_fix[side];
        const char* names[4] = {a, b, cc, d};
        for (int i = 0; i < 4; ++i)
            std::snprintf(F.fxNames[i], sizeof F.fxNames[i],
                          "%s", names[i]);
        for (int i = 0; i < 4; ++i)
            wr<void*>(F.fxEmitter, 0x18 + i * 8, F.other);
    };
    script(c,
           {"RwTextureRead(\"fire\",\"firem\")->null",
            "RwTextureRead(\"fire\",null)->FXTEX",
            "fx(ret-slots=FXTEX,OTHER,OTHER,OTHER)"},
           {"BADPTR", ":EMPTY"},
           "w76 fx version101 slot pertama retry mask",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedFx(side, "fire", "smoke", "glow", "spark");
               g_pre.texReadPick.set({0, 2});
               out("ret=" +
                   unum(f.fxtex[side](F.fxEmitter, F.fxNames,
                                      101)));
               out(fxState(side));
           });
    script(c,
           {"RwTextureRead(\"fire\",\"firem\")->FXTEX",
            "RwTextureRead(\"smoke\",\"smokem\")->FXTEX+0x68",
            "RwTextureRead(\"glow\",\"glowm\")->null",
            "RwTextureRead(\"glow\",null)->null",
            "fx(ret-slots=FXTEX,FXTEX+0x68,OTHER,null)"},
           {"\"NULL\"", "BADPTR", ":EMPTY"},
           "w76 fx version102 null dilewati gagal total",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedFx(side, "fire", "smoke", "NULL", "glow");
               g_pre.texReadPick.set({2, 3, 0, 0});
               out("ret=" +
                   unum(f.fxtex[side](F.fxEmitter, F.fxNames,
                                      102)));
               out(fxState(side));
           });
    script(c,
           {"RwTextureRead(\"NULL\",\"NULLm\")->FXTEX",
            "RwTextureRead(\"a\",\"am\")->FXTEX+0x68",
            "RwTextureRead(\"b\",\"bm\")->FXTEX+0xd0",
            "RwTextureRead(\"c\",\"cm\")->FXTEX+0x138",
            "fx(ret-slots=FXTEX,FXTEX+0x68,FXTEX+0xd0,"
            "FXTEX+0x138)"},
           {"BADPTR", ":EMPTY"},
           "w76 fx version200 semua slot nama null pertama",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedFx(side, "NULL", "a", "b", "c");
               g_pre.texReadPick.set({2, 3, 4, 5});
               out("ret=" +
                   unum(f.fxtex[side](F.fxEmitter, F.fxNames,
                                      200)));
               out(fxState(side));
           });
}
