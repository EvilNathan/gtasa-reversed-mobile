// Differential A/B wave 79: upgrade parsial gelombang 49 --
// cluster sisa kecil lintas slice termurah berikutnya
// (8 simbol, 4212 byte: CPathFind::FindNodeClosestInRegion,
// CCustomCarEnvMapPipeline::CustomPipeInstanceCB,
// CFileMgr::ReadLine, CAccidentManager::ReportAccident,
// CAEWeaponAudioEntity::PlayFlameThrowerSounds,
// CIdleCam::ProcessTargetSelection,
// CAESmoothFadeThread::RequestFade,
// CEscalator::AddThisOne).
// HEAD a26deb1 (wave78), verified 12.636/18.265.
//
// Asal parsial: platform/06-pathfind-vehrec.md
// FindNodeClosestInRegion (graf node hidup; proposal itu
// bahkan menandainya langsung dengan graf sintetis),
// renderware/pipes-custom.md CustomPipeInstanceCB B (jalur
// penuh emu_Arrays + instance vertex GL), coremath/
// g04-fileloader.md ReadLine P (file OS hidup, dua jalur
// fast/short-read), coremath/g04 ReportAccident (ped +
// RegisterReference hidup), worldaudio/08 PlayFlameThrower-
// Sounds B (bank/scratch sound manager hidup), coremath/
// g05-cworld.md ProcessTargetSelection B (CInterestingEvents
// + entity/player hidup), worldaudio/09 RequestFade parsial
// (source OAL hidup), worldaudio/02 AddThisOne (modelInfo
// col + owner RegisterReference hidup). Semua alasan itu
// gugur dengan perekam GOT pola wave37-78: 31 sink wajib
// diganti perekam preset/queue lewat slot GOT di kedua DSO
// (kandidat nama mangled ledger + awalan "rev_" untuk sisi
// rev; malloc/al* nama libc/AL yang sama di kedua DSO;
// semua slot yang ditemukan dipatch) dan 11 global data
// dialihkan lewat slot GOT-nya ke storage fabrikasi per
// sisi (RwHackNoCompressedTexCoords, AEAudioHardware,
// AudioEngine, AESoundManager, m_pAudioEventVolumes,
// CTimer::m_snTimeInMilliseconds, g_InterestingEvents,
// CWorld::pIgnoreEntity, g_numSoundChannelsUsed,
// CModelInfo::ms_modelInfoPtrs, MI_ESCALATORSTEP). Setup
// per case hanya mematch sink/global mask case itu, jadi
// slot yang hilang hanya menggagalkan case terkait. Klaim
// tetap hanya simbol yang dipanggil literal pada cabang
// pembentuk badannya.
//
// Panggilan internal murni/tak-diklaim TIDAK dipatch:
// CalcDistToAnyConnectingLinks di dalam FindNodeClosest-
// InRegion, IsTargetValid/SetTarget/GetLookAtPositionOn-
// Target di dalam ProcessTargetSelection, dan helper
// StopSource/CloseEnough di dalam RequestFade -- badan
// masing-masing sisi jalan dan teramati lewat perekam sink
// di seberangnya + state fabrikasi, tanpa mengklaimnya
// dari case pemanggil. memmove libc yang sama di kedua
// sisi jalan apa adanya di ReadLine. Tidak ada graf/file/
// bank/suara/kamera/world/GL/eskalator hidup: semua yang
// disentuh badan adalah log perekam + storage fabrikasi
// (CPathFind pNodes+0x1008/pAdjacentNodes+0x1488/NumNodes
// +0x1FC8/NumNodesCarNodes+0x20E8, CPathNode stride 0x28
// Coors+0x10/IndexAdjacentNodes+0x18/Address+0x1A/bit
// +0x20/+0x21, geometry flags+0x10/numVerts+0x14/byte
// +0x13/texSets+0x24/vertexBuffer+0x88, instance flags
// +0x04/stride+0x08/count+0x0C/bufferSize+0x10/stored
// +0x18/indexCount+0x3C/indices+0x40, CAccident stride
// 0x10 ped+0x00/beingDealtWith+0x08/healed+0x09, ped
// CharCreatedBy+0x548/flags+0x584, ScratchSound entity
// +0x10 bankSlot+0x00/sound+0x02/audioEntity+0x08/
// physical+0x10/audioEvent+0x18/volume+0x20/position
// +0x30/environment+0x62, entity m_pMat+0x18/transform
// +0x08/m_info+0x5A, CIdleCam pTarget+0x00/slerpFrom
// +0x08/lastIdlePos+0x1C/slerpTime+0x28/timeLast+0x38/
// timeMinimum+0x3C/distTooClose+0x48/distTooFar+0x50/
// reject+0x54/counter+0x58/zoomState+0x5C/bForce+0x7C/
// bHasZoomed+0x7D/factor+0x88/pCam+0xA0, CCam Front
// +0x168/Source+0x174, event entity+0x08, FadeRequest
// stride 0x28 di fade+0x08, m_bInitialised+0xA08/
// m_currentTime+0xA10/m_bSmoothFadesDisabled+0xA14/
// m_nSmoothFades+0xA18, OALSource refCount+0x08/sourceId
// +0x0C/type+0x10/posOffset+0x30/curState+0x38/
// wasStopped+0x3C, CEscalator Point1..4+0x00..0x24/
// StepMatrix+0x30/bUsed+0x80/bActive+0x81/bGoingDown
// +0x82/NumNormal+0x84/NumBigger1+0x88/NumBigger2+0x8C/
// SpriteCenter+0x98/SpriteSize+0xA4/pOwnerEntity+0xB0,
// modelInfo colModel+0x30, colModel boxMax.z+0x14).
// Semantik perekam yang memutasi dinyatakan eksplisit:
// DistToLineSqr/GetVolume/IsSoundBankLoaded/
// IsLoadingTuneActive/GetIsLineOfSightClear mengembalikan
// preset queue, malloc memberi blok arena berpola 0x5A,
// OS_FileRead menyalin byte preset ke buf, alGetSourcei
// menulis state preset, CAESound::Initialise menulis
// bankSlot/sound/audioEntity/volume/position/environment
// argumennya, RegisterWithPhysicalEntity menulis
// m_pPhysicalEntity, emu_ArraysStore/RequestNewSound/
// FindPlayerPed/GetInterestingEvent mengembalikan pointer
// fabrikasi/null preset, CVector::Normalise menormalisasi
// persis model aslinya (termasuk quirk vektor nol x=1),
// perekam lain hanya mencatat/mengembalikan preset.
// Perilaku di seberang sink (file/bank/suara/GL/world
// sungguhan) bukan badan fungsi-fungsi ini dan tidak
// diklaim; model-check hadir+absen per skrip memastikan
// kedua sisi yang sama-sama no-op/gagal seeding tidak
// lulus diam-diam.
//
// Ditolak: seluruh daftar hindari wave39-78 tetap (CCheat,
// NVEvent, RwIm2D/CFont, jpeg, deflate/trees, png_image,
// mpg123, OpenAL/OAL sebagai klaim, NvAPKInit/Size/Close,
// RQ draw/texture-target-shader/rqInit/SwapBuffers,
// CdStream/CStreaming, EmuRenderTarget/barstate/ImplShader/
// EmuShader/ES2Shader, InteriorShop/BreakObject/clouds/
// fluff, Rs*/skeleton, baintogl/basprigl, RQES2Texture/
// Shader, CGlass/C3dMarkers/CMirrors, im3dpipe, callback
// traversal Clump/Ped/Models, CustomBuilding, RwRenderState,
// OpenGLLights, CShadowCamera/RealTimeShadow/specialfx,
// TextureDatabaseRuntime/Entry, PlantMgr/PostEffects/
// WaterLevel, Grass, CarPlate, CFileLoader, CAEAudioHardware
// sebagai klaim, p2core, ProcObjects, MP3Bank, AEStream,
// ColStore/IplStore, Shopping, D0 deleting-dtor, CRope/
// CRopes, CCollision, CAEPedSpeech, Interior_c/Group,
// CPlayerInfo, Fire/Projectile/Coronas/InteriorOffice,
// Events/Main/Entity/Renderer/World, HandObject/
// PedModelInfo/ClumpLoad/Roadsign/MobileMenu, nested Init/
// Fx Init, loader Init_overlay, sisa besar CObject/CCarCtrl/
// CCamera/CCam/CVehicleModelInfo/Models/Vehicle/Audio/Radio,
// LoadPathSplines, CWeapon/CShadows/CPhysical/
// CAEVehicleAudioEntity mahal, CopyObjectsCB, CMemoryMgr::
// InternalRealloc, CGridRef::Init, CPad::UpdatePads, gate/
// skeleton kecil yang sudah ditolak wave61-78 di header
// file-file itu). Pembanding termurah dinilai ulang dari
// ledger sesudah wave78: cluster ini 8/4212
// (500+504+516+520+536+540+548+548) adalah 8 simbol jujur
// terkecil berikutnya; yang setara/lebih kecil di antara
// anggotanya ditolak satu-satu: C3dMarkers/CWeapon 492,
// BreakObject/CAEVehicleAudioEntity/CCamera/CCarCtrl/
// CSpecialFX/_rxOpenGL 496, CFireManager/CStreaming 500,
// CObject dtor/alcCaptureSamples/opengl CB 504, CCamera/
// CEntity/CShadows/CWorld/alSource 508, CShadows/NVEvent
// 512, CRealTimeShadow/CShadowCamera 516, CPedModelInfo
// 520, CClumpModelInfo::SetClump (Models)/CObject/
// CVehicleModelInfo/TextureDatabaseRuntime/jpeg 524,
// CAEPedSpeech/CCheat/CFileLoader/CObject/CRealTimeShadow/
// EmuShader/ProcObjects/opensl (OpenAL) 528, CEntity/
// Interior/TextureListingContainer 532, longest_match
// (deflate) 536, CObject/CShadows/global-array-dtor 540,
// CCamera/CEventHandler/CWorld 544, PlantMgr/Interior/
// do_the_seek (mpg123) 548. Berikutnya sesudah cluster ini
// untuk dinilai kejujurannya: ImageResampleGetSpan 560,
// FxManager_c::LoadFxProject 568,
// CCarGenerator::CheckIfWithinRangeOfAnyPlayers 572,
// BreakableStreamRead 600, SecuromStateDisplay 604
// (sesudah yang ditolak 552-596: CCarCtrl, CustomBuilding/
// CStreaming/CVehicleModelInfo/OpenGLLock, CPhysical,
// BreakObject/CFallingGlassPane/WaterLevel/Interior,
// CColStore, CCarCtrl, CarPlate, CPlayerInfo, CRenderer,
// CShadowCamera, opengl skin CB, C3dMarkers, AEStream,
// CPed, Shopping, emu_glEnd, CCamera, CAEVehicleAudioEntity,
// CRenderer, CVehicle, InteriorGroup, jpeg start_pass).
//
// Klaim file ini: 8 simbol, 8 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger +
// status-overrides.csv + seluruh native/tests/*.cpp dengan
// regex gen_includes.py saat file ini ditulis: sisa belum-
// terklaim 1.618 baris / 1.594 nama unik, klaim qualified
// hanya menutup baris alamatnya; sesudah file ini 1.610
// baris / 1.586 nama), dipanggil literal di body case-nya
// pada cabang pembentuk badannya:
//   w79_path_region   CPathFind::FindNodeClosestInRegion
//                     0x3DDC88
//   w79_pipe_instance CCustomCarEnvMapPipeline::
//                     CustomPipeInstanceCB 0x38CFD4
//   w79_read_line     CFileMgr::ReadLine 0x4D2D48
//   w79_report_acc    CAccidentManager::ReportAccident
//                     0x49EA78
//   w79_flame         CAEWeaponAudioEntity::
//                     PlayFlameThrowerSounds 0x4985B0
//   w79_idle_target   CIdleCam::ProcessTargetSelection
//                     0x4B1CE0
//   w79_request_fade  CAESmoothFadeThread::RequestFade
//                     0x482D08
//   w79_escalator     CEscalator::AddThisOne 0x6CB2D0
//
// Cakupan cabang:
// - FindNodeClosestInRegion: region null result/dist utuh
//   tanpa sink, type 0 car vs type 1 ped range, filter
//   switchedOff/alreadyFound/water persis, approx>=dist
//   dilewati tanpa sink, real<dist update result+dist,
//   real>=dist tanpa update, adj region null/NumberAdjNodes
//   0 jadi 1000, dist NaN sink jalan tanpa update.
// - CustomPipeInstanceCB: reinstance numVerts low12 0
//   early-return flags tertulis, byte geometry bit0
//   vertexBuffer disalin, fresh stride semua kombinasi
//   normal/colour/texSets/RwHack, malloc+vertexArray+
//   reset+indices ada/absen+attrib urutan persis, store
//   hasil ke instance+0x18, reinstance delete lama +
//   bufferSize lama tanpa hitung stride.
// - ReadLine: fast LF, fast CRLF beruntun strip CR +
//   rewind persis, fast tanpa LF buf[size]=0, fast LF di
//   awal, result error selain 0/2 false buf utuh, short
//   read LF dipertahankan, CR dilewati baca ulang, EOF
//   tengah/awal, penuh readSize tanpa LF.
// - ReportAccident: CharCreatedBy 2 ditolak, flag bit31
//   mati ditolak, duplikat sesudah slot kosong tetap
//   ditolak, slot kosong pertama menang + bool dibersihkan
//   + RegisterReference persis, 16 slot penuh ditolak.
// - PlayFlameThrowerSounds: bank 143 belum load + tune
//   mati Load lalu kembali, tune aktif tanpa Load, soundA
//   -1, bank 138 belum load sesudah sound pertama Load
//   lalu kembali, soundB -1, dua sound penuh volume/
//   rollOff/frequency/environment/audioEvent persis,
//   posisi physical mat vs transform, volume event int8
//   negatif.
// - ProcessTargetSelection: elapsed<=minimum target player
//   valid tanpa invalidate, fallback pTarget null
//   SetTarget player, event entity valid zoom 3 SetTarget
//   entity, event entity sama invalid InvalidateEvent,
//   event null target invalid zoom 3 SetTarget player,
//   event entity invalid target lama valid, LOS tak clear
//   counter naik lalu SetTarget player, player+target
//   null SetTarget null berulang.
// - RequestFade: belum initialised/disabled false tanpa
//   sink, curState 0 alGetSourcei preset playing/stopped,
//   curState stopped false, volume dekat tanpa/dengan
//   stop preloop vs static, m_nSmoothFades<1 false, slot
//   idle pertama + channels/refCount naik, slot aktif
//   sumber sama dipakai ulang, slot aktif shouldStop
//   dibiarkan, tak ada slot bebas false, durasi -2/-1/
//   biasa persis.
// - AddThisOne: bUsed/Point1-4 z dikurangi colMax.z
//   persis, hitungan step normal/bigger persis, StepMatrix
//   dari arah xy ternormalisasi + pad stale utuh, arah nol
//   quirk Normalise x=1, bGoingDown, SpriteCenter/Size
//   persis, pOwnerEntity + RegisterReference persis,
//   bActive/Fraction/StepShift/pSteps stale utuh.
//
// Kalau slot GOT sink/global wajib mana pun tidak ada di
// salah satu DSO (panggilan langsung / nama slot di luar
// kandidat), setup case terkait gagal eksplisit: klaim
// tidak diturunkan ke bukti state-akhir saja dan simbol
// tetap reversed.
//
// BELUM TERBUKTI: belum di-build/dijalankan di perangkat
// (tugas worker: tulis saja, jangan build/run/commit);
// keberadaan slot GOT ke-31 sink wajib + 11 global di
// kedua DSO dan nama slot rev-nya belum terverifikasi
// tanpa run. Integrator: regen cases.inc/ledger.inc lewat
// device-test/tools/gen_includes.py. Case yang lulus
// menaikkan tepat simbol daftarnya; tidak ada yang verified
// karena ditulis.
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

namespace wave79 {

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
std::string hexBytes(const unsigned char* p, size_t n) {
    std::string s;
    for (size_t i = 0; i < n; ++i) {
        char buf[4];
        std::snprintf(buf, sizeof buf, "%02x", p[i]);
        s += buf;
    }
    return s;
}
struct Vec3 {
    float x, y, z;
};
std::string vnum(const float* v) {
    return "(" + fnum(v[0]) + "," + fnum(v[1]) + "," +
           fnum(v[2]) + ")";
}

struct Fixture {
    alignas(16) unsigned char pathFind[0x2300];
    alignas(16) unsigned char nodes[3][16][0x28];
    uint32_t adj[64];
    uint32_t resultAddr = 0;
    float distVal = 0;
    alignas(16) unsigned char object[0xB0];
    alignas(16) unsigned char geometry[0xA0];
    alignas(16) unsigned char instance[0x50];
    alignas(16) unsigned char mallocArena[0x1000];
    int32_t mallocOff = 0;
    uint8_t hackTex = 0;
    char buf[64];
    alignas(16) unsigned char accident[0x100];
    alignas(16) unsigned char peds[4][0x600];
    alignas(16) unsigned char weapon[0x100];
    alignas(16) unsigned char physical[0x40];
    alignas(16) unsigned char physMat[0x40];
    alignas(16) unsigned char hwObj[0x40];
    alignas(16) unsigned char engineObj[0x40];
    alignas(16) unsigned char mgrObj[0x40];
    int8_t volumes[256];
    int8_t* volumesPtr = nullptr;
    alignas(16) unsigned char idle[0xA8];
    alignas(16) unsigned char cam[0x200];
    alignas(16) unsigned char entities[4][0x800];
    alignas(16) unsigned char entityMats[4][0x40];
    alignas(16) unsigned char event[0x40];
    alignas(16) unsigned char eventsObj[0x40];
    uint32_t timerMs = 0;
    void* ignorePtr = nullptr;
    alignas(16) unsigned char fade[0xA20];
    alignas(16) unsigned char sources[4][0x40];
    int32_t numChannels = 0;
    alignas(16) unsigned char escalator[0x208];
    void* modelPtrs[512];
    alignas(16) unsigned char modelInfo[0x80];
    alignas(16) unsigned char colModel[0x40];
    uint16_t miStep = 0;
    alignas(16) unsigned char owner[0x40];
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
        {F.pathFind, sizeof F.pathFind, "PATHFIND"},
        {F.nodes[0][0], sizeof F.nodes, "NODES"},
        {reinterpret_cast<const unsigned char*>(F.adj),
         sizeof F.adj, "ADJ"},
        {reinterpret_cast<const unsigned char*>(&F.resultAddr),
         sizeof F.resultAddr, "RESULT"},
        {reinterpret_cast<const unsigned char*>(&F.distVal),
         sizeof F.distVal, "DIST"},
        {F.object, sizeof F.object, "OBJECT"},
        {F.geometry, sizeof F.geometry, "GEOMETRY"},
        {F.instance, sizeof F.instance, "INSTANCE"},
        {F.mallocArena, sizeof F.mallocArena, "MARENA"},
        {reinterpret_cast<const unsigned char*>(F.buf),
         sizeof F.buf, "BUF"},
        {F.accident, sizeof F.accident, "ACCIDENT"},
        {F.peds[0], sizeof F.peds, "PEDS"},
        {F.weapon, sizeof F.weapon, "WEAPON"},
        {F.physical, sizeof F.physical, "PHYSICAL"},
        {F.physMat, sizeof F.physMat, "PHYSMAT"},
        {F.hwObj, sizeof F.hwObj, "HW"},
        {F.engineObj, sizeof F.engineObj, "ENGINE"},
        {F.mgrObj, sizeof F.mgrObj, "MGR"},
        {reinterpret_cast<const unsigned char*>(F.volumes),
         sizeof F.volumes, "VOLUMES"},
        {F.idle, sizeof F.idle, "IDLE"},
        {F.cam, sizeof F.cam, "CAM"},
        {F.entities[0], sizeof F.entities, "ENTITIES"},
        {F.entityMats[0], sizeof F.entityMats, "ENTITYMAT"},
        {F.event, sizeof F.event, "EVENT"},
        {F.eventsObj, sizeof F.eventsObj, "EVENTS"},
        {F.fade, sizeof F.fade, "FADE"},
        {F.sources[0], sizeof F.sources, "SOURCES"},
        {F.escalator, sizeof F.escalator, "ESCALATOR"},
        {reinterpret_cast<const unsigned char*>(F.modelPtrs),
         sizeof F.modelPtrs, "MODELPTRS"},
        {F.modelInfo, sizeof F.modelInfo, "MODELINFO"},
        {F.colModel, sizeof F.colModel, "COLMODEL"},
        {F.owner, sizeof F.owner, "OWNER"},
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
struct FloatQueue {
    std::vector<float> v;
    size_t i = 0;
    float next(float def, std::string& mark) {
        if (i >= v.size()) { mark = ":EMPTY"; return def; }
        return v[i++];
    }
};
struct Preset {
    FloatQueue distLine;
    Queue bankLoaded;
    Queue tuneActive;
    FloatQueue volQueue;
    Queue losClear;
    Queue playerPick; // 0=null, 1=ENTITIES[0]
    int32_t eventPick = 0; // 0=null, 1=EVENT
    int32_t filePos = 100;
    std::vector<std::pair<int32_t, std::string>> fileReads;
    size_t fileIdx = 0;
    Queue alState;
};
Preset g_pre;
void resetRun() {
    g_out.clear();
    g_pre = Preset{};
}
long long qnext(Queue& q, long long def, std::string& mark) {
    return q.next(def, mark);
}

// ---------------------------------------------------------- perekam
float rec_DistLine(const float* a, const float* b,
                   const float* c) {
    std::string mark;
    float v = g_pre.distLine.next(0.0f, mark);
    out("CCollision::DistToLineSqr(" + vnum(a) + "," + vnum(b) +
        "," + vnum(c) + ")->" + fnum(v) + mark);
    return v;
}
void* rec_Malloc(size_t size) {
    Fixture& F = g_fix[g_side];
    int32_t off = (F.mallocOff + 15) & ~15;
    void* ret = F.mallocArena + off;
    std::memset(ret, 0x5A, size);
    F.mallocOff = off + (int32_t)size;
    out("malloc(" + unum(size) + ")->" + tagPtr(ret));
    return ret;
}
void rec_ArraysDelete(uint64_t id) {
    out("emu_ArraysDelete(" + unum(id) + ")");
}
void rec_VertexArray(void* inst, void* object, void* geometry,
                     int32_t flags, int32_t texSets,
                     int32_t reinstance, void* buffer, void* night,
                     void* day) {
    out("_rxOpenGLAllInOneAtomicInstanceVertexArray(" +
        tagPtr(inst) + "," + tagPtr(object) + "," +
        tagPtr(geometry) + "," + num(flags) + "," + num(texSets) +
        "," + num(reinstance) + "," + tagPtr(buffer) + "," +
        tagPtr(night) + "," + tagPtr(day) + ")");
}
void rec_ArraysReset() { out("emu_ArraysReset()"); }
void rec_ArraysIndices(void* indices, uint32_t type,
                       uint32_t count) {
    out("emu_ArraysIndices(" + tagPtr(indices) + "," + unum(type) +
        "," + unum(count) + ")");
}
void rec_ArraysVertex(void* buffer, uint32_t a, uint32_t b,
                      uint32_t stride) {
    out("emu_ArraysVertex(" + tagPtr(buffer) + "," + unum(a) +
        "," + unum(b) + "," + unum(stride) + ")");
}
void rec_ArraysAttrib(uint32_t index, int32_t size, uint32_t type,
                      uint8_t normalized, int32_t offset) {
    out("emu_ArraysVertexAttrib(" + unum(index) + "," + num(size) +
        "," + unum(type) + "," + unum(normalized) + "," +
        num(offset) + ")");
}
void* rec_ArraysStore(uint8_t a, uint8_t b) {
    Fixture& F = g_fix[g_side];
    out("emu_ArraysStore(" + unum(a) + "," + unum(b) + ")->OTHER");
    return F.other;
}
int32_t rec_FileGetPos(void* handle) {
    out("OS_FileGetPosition(" + unum((uintptr_t)handle) + ")->" +
        num(g_pre.filePos));
    return g_pre.filePos;
}
int32_t rec_FileRead(void* handle, void* buf, int32_t size) {
    Fixture& F = g_fix[g_side];
    std::string mark;
    int32_t rc = 9;
    std::string bytes;
    if (g_pre.fileIdx < g_pre.fileReads.size()) {
        rc = g_pre.fileReads[g_pre.fileIdx].first;
        bytes = g_pre.fileReads[g_pre.fileIdx].second;
        ++g_pre.fileIdx;
    } else {
        mark = ":EMPTY";
    }
    size_t n = bytes.size();
    if (size >= 0 && n > (size_t)size) n = (size_t)size;
    if (n) std::memcpy(buf, bytes.data(), n);
    out("OS_FileRead(" + unum((uintptr_t)handle) + "," +
        tagPtr(buf) + "," + num(size) + ",bytes=" +
        hexBytes(reinterpret_cast<const unsigned char*>(bytes.data()),
                 bytes.size()) +
        ")->" + num(rc) + mark);
    (void)F;
    return rc;
}
int32_t rec_FileSetPos(void* handle, int32_t pos) {
    out("OS_FileSetPosition(" + unum((uintptr_t)handle) + "," +
        num(pos) + ")->0");
    return 0;
}
void rec_RegisterRef(void* entity, void** ref) {
    out("CEntity::RegisterReference(" + tagPtr(entity) + "," +
        tagPtr(ref) + ",*ref=" + tagPtr(ref ? *ref : nullptr) +
        ")");
}
void rec_CleanUpRef(void* entity, void** ref) {
    out("CEntity::CleanUpOldReference(" + tagPtr(entity) + "," +
        tagPtr(ref) + ",*ref=" + tagPtr(ref ? *ref : nullptr) +
        ")");
}
uint32_t rec_BankLoaded(void* self, uint16_t bank, int16_t slot) {
    std::string mark;
    long long v = qnext(g_pre.bankLoaded, 1, mark);
    out("CAEAudioHardware::IsSoundBankLoaded(" + tagPtr(self) +
        "," + unum(bank) + "," + num(slot) + ")->" + num(v) + mark);
    return (uint32_t)v;
}
void rec_LoadBank(void* self, uint16_t bank, int16_t slot) {
    out("CAEAudioHardware::LoadSoundBank(" + tagPtr(self) + "," +
        unum(bank) + "," + num(slot) + ")");
}
uint32_t rec_TuneActive(void* self) {
    std::string mark;
    long long v = qnext(g_pre.tuneActive, 0, mark);
    out("CAudioEngine::IsLoadingTuneActive(" + tagPtr(self) +
        ")->" + num(v) + mark);
    return (uint32_t)v;
}
void rec_SoundInit(void* self, int16_t slot, int16_t sound,
                   void* entity, Vec3 pos, float volume,
                   float rollOff, float frequency, float doppler,
                   uint8_t frameDelay, uint16_t environment,
                   float freqVariance, int16_t playTime) {
    float p[3] = {pos.x, pos.y, pos.z};
    out("CAESound::Initialise(" + tagPtr(self) + "," + num(slot) +
        "," + num(sound) + "," + tagPtr(entity) + "," + vnum(p) +
        "," + fnum(volume) + "," + fnum(rollOff) + "," +
        fnum(frequency) + "," + fnum(doppler) + "," +
        unum(frameDelay) + "," + unum(environment) + "," +
        fnum(freqVariance) + "," + num(playTime) + ")");
    wr<int16_t>(self, 0x00, slot);
    wr<int16_t>(self, 0x02, sound);
    wr<void*>(self, 0x08, entity);
    wr<float>(self, 0x20, volume);
    wr<float>(self, 0x30, pos.x);
    wr<float>(self, 0x34, pos.y);
    wr<float>(self, 0x38, pos.z);
    wr<uint16_t>(self, 0x62, environment);
}
void rec_RegisterPhys(void* self, void* entity) {
    out("CAESound::RegisterWithPhysicalEntity(" + tagPtr(self) +
        "," + tagPtr(entity) + ")");
    wr<void*>(self, 0x10, entity);
}
void* rec_RequestNew(void* self, void* sound) {
    Fixture& F = g_fix[g_side];
    out("CAESoundManager::RequestNewSound(" + tagPtr(self) + "," +
        tagPtr(sound) + ",slot=" + num(rd<int16_t>(sound, 0x00)) +
        ",sound=" + num(rd<int16_t>(sound, 0x02)) +
        ",audioEvent=" + num(rd<int32_t>(sound, 0x18)) +
        ",env=" + unum(rd<uint16_t>(sound, 0x62)) + ")->OTHER");
    return F.other;
}
void* rec_FindPlayerPed(int32_t idx) {
    Fixture& F = g_fix[g_side];
    std::string mark;
    long long pick = qnext(g_pre.playerPick, 1, mark);
    void* ret = pick ? (void*)F.entities[0] : nullptr;
    out("FindPlayerPed(" + num(idx) + ")->" + tagPtr(ret) + mark);
    return ret;
}
void rec_InvalidateNonVisible(void* events) {
    out("CInterestingEvents::InvalidateNonVisibleEvents(" +
        tagPtr(events) + ")");
}
void* rec_GetEvent(void* events) {
    Fixture& F = g_fix[g_side];
    void* ret = g_pre.eventPick ? (void*)F.event : nullptr;
    out("CInterestingEvents::GetInterestingEvent(" +
        tagPtr(events) + ")->" + tagPtr(ret));
    return ret;
}
void rec_InvalidateEvent(void* events, void* event) {
    out("CInterestingEvents::InvalidateEvent(" + tagPtr(events) +
        "," + tagPtr(event) + ")");
}
uint32_t rec_LineOfSight(const float* start, const float* end,
                         bool a, bool b, bool c, bool d, bool e,
                         bool f, bool g) {
    Fixture& F = g_fix[g_side];
    std::string mark;
    long long v = qnext(g_pre.losClear, 1, mark);
    out("CWorld::GetIsLineOfSightClear(" + vnum(start) + "," +
        vnum(end) + "," + num(a ? 1 : 0) + num(b ? 1 : 0) +
        num(c ? 1 : 0) + num(d ? 1 : 0) + num(e ? 1 : 0) +
        num(f ? 1 : 0) + num(g ? 1 : 0) +
        ",ignore=" + tagPtr(F.ignorePtr) + ")->" + num(v) + mark);
    return (uint32_t)v;
}
void rec_ObtainSource(void* self) {
    out("OALSource::ObtainSource(" + tagPtr(self) + ")");
}
void rec_AlGetSourcei(uint32_t source, int32_t param,
                      int32_t* value) {
    std::string mark;
    long long v = qnext(g_pre.alState, 0x1012, mark);
    out("alGetSourcei(" + unum(source) + "," + num(param) +
        ")->" + num(v) + mark);
    if (value) *value = (int32_t)v;
}
float rec_GetVolume(void* self) {
    std::string mark;
    float v = g_pre.volQueue.next(0.0f, mark);
    out("OALSource::GetVolume(" + tagPtr(self) + ")->" + fnum(v) +
        mark);
    return v;
}
void rec_Unqueue(void* self) {
    out("OALSource::UnqueueBuffers(" + tagPtr(self) + ")");
}
void rec_AlSourceStop(uint32_t source) {
    out("alSourceStop(" + unum(source) + ")");
}
void rec_Normalise(float* v) {
    float before[3] = {v[0], v[1], v[2]};
    float magSq = std::fma(v[2], v[2],
                           std::fma(v[0], v[0], v[1] * v[1]));
    if (magSq <= 0.0f) {
        v[0] = 1.0f;
    } else {
        float inv = 1.0f / std::sqrt(magSq);
        v[0] *= inv;
        v[1] *= inv;
        v[2] *= inv;
    }
    out("CVector::Normalise(" + vnum(before) + ")->" + vnum(v));
}

// ------------------------------------------------------------ seeding
void seedBase(int side) {
    Fixture& F = g_fix[side];
    std::memset(static_cast<unsigned char*>(static_cast<void*>(&F)), 0x5A, sizeof F);
    F.resultAddr = 0xFFFF0001u;
    F.distVal = 100.0f;
    F.mallocOff = 0;
    F.hackTex = 0;
    F.volumesPtr = F.volumes;
    for (int i = 0; i < 256; ++i) F.volumes[i] = 0;
    F.timerMs = 10000;
    F.ignorePtr = nullptr;
    F.numChannels = 10;
    F.miStep = 7;
    for (int i = 0; i < 512; ++i) F.modelPtrs[i] = nullptr;
    F.modelPtrs[7] = F.modelInfo;
    wr<void*>(F.modelInfo, 0x30, F.colModel);
    wr<float>(F.colModel, 0x14, 0.5f);
    // PathFind: region 5 nodes[0], region 6 nodes[1].
    for (int i = 0; i < 72; ++i) {
        wr<void*>(F.pathFind, 0x1008 + i * 8, nullptr);
        wr<void*>(F.pathFind, 0x1488 + i * 8, nullptr);
        wr<int32_t>(F.pathFind, 0x1FC8 + i * 4, 0);
        wr<int32_t>(F.pathFind, 0x20E8 + i * 4, 0);
    }
    wr<void*>(F.pathFind, 0x1008 + 5 * 8, F.nodes[0][0]);
    wr<void*>(F.pathFind, 0x1008 + 6 * 8, F.nodes[1][0]);
    wr<void*>(F.pathFind, 0x1488 + 5 * 8, F.adj);
    wr<int32_t>(F.pathFind, 0x1FC8 + 5 * 4, 6);
    wr<int32_t>(F.pathFind, 0x20E8 + 5 * 4, 3);
    for (int i = 0; i < 64; ++i) F.adj[i] = 0xFFFF0000u;
    // Pipe.
    wr<void*>(F.object, 0x30, F.geometry);
    wr<int32_t>(F.geometry, 0x10, 0);
    wr<uint16_t>(F.geometry, 0x14, 10);
    wr<uint8_t>(F.geometry, 0x13, 0);
    wr<int32_t>(F.geometry, 0x24, 1);
    wr<void*>(F.geometry, 0x88, F.other);
    wr<int32_t>(F.instance, 0x04, -7);
    wr<int32_t>(F.instance, 0x08, -8);
    wr<int32_t>(F.instance, 0x0C, 10);
    wr<int32_t>(F.instance, 0x10, -9);
    wr<void*>(F.instance, 0x18, nullptr);
    wr<void*>(F.instance, 0x28, nullptr);
    wr<uint32_t>(F.instance, 0x3C, 30);
    wr<void*>(F.instance, 0x40, nullptr);
    // Accident slots kosong.
    for (int i = 0; i < 16; ++i) {
        wr<void*>(F.accident, i * 0x10, nullptr);
        wr<uint8_t>(F.accident, i * 0x10 + 0x08, 1);
        wr<uint8_t>(F.accident, i * 0x10 + 0x09, 1);
    }
    for (int i = 0; i < 4; ++i) {
        wr<uint8_t>(F.peds[i], 0x548, 1);
        wr<uint32_t>(F.peds[i], 0x584, 0x80000000u);
    }
    // Weapon/physical transform.
    wr<void*>(F.physical, 0x18, nullptr);
    wr<float>(F.physical, 0x08, 1.0f);
    wr<float>(F.physical, 0x0C, 2.0f);
    wr<float>(F.physical, 0x10, 3.0f);
    wr<float>(F.physMat, 0x30, 4.0f);
    wr<float>(F.physMat, 0x34, 5.0f);
    wr<float>(F.physMat, 0x38, 6.0f);
    // IdleCam.
    wr<void*>(F.idle, 0x00, nullptr);
    wr<float>(F.idle, 0x08, 9.0f);
    wr<float>(F.idle, 0x0C, 9.0f);
    wr<float>(F.idle, 0x10, 9.0f);
    wr<float>(F.idle, 0x1C, 7.0f);
    wr<float>(F.idle, 0x20, 8.0f);
    wr<float>(F.idle, 0x24, 9.0f);
    wr<float>(F.idle, 0x28, 0.5f);
    wr<float>(F.idle, 0x38, 0.0f);
    wr<float>(F.idle, 0x3C, 5000.0f);
    wr<float>(F.idle, 0x48, 4.0f);
    wr<float>(F.idle, 0x50, 80.0f);
    wr<int32_t>(F.idle, 0x54, 14);
    wr<int32_t>(F.idle, 0x58, 0);
    wr<int32_t>(F.idle, 0x5C, 3);
    wr<uint8_t>(F.idle, 0x7C, 0);
    wr<uint8_t>(F.idle, 0x7D, 1);
    wr<float>(F.idle, 0x88, 2.0f);
    wr<void*>(F.idle, 0xA0, F.cam);
    wr<float>(F.cam, 0x168, 1.0f);
    wr<float>(F.cam, 0x16C, 0.0f);
    wr<float>(F.cam, 0x170, 0.0f);
    wr<float>(F.cam, 0x174, 0.0f);
    wr<float>(F.cam, 0x178, 0.0f);
    wr<float>(F.cam, 0x17C, 0.0f);
    for (int i = 0; i < 4; ++i) {
        wr<void*>(F.entities[i], 0x18, nullptr);
        wr<float>(F.entities[i], 0x08, 10.0f + i);
        wr<float>(F.entities[i], 0x0C, 0.0f);
        wr<float>(F.entities[i], 0x10, 0.0f);
        wr<uint8_t>(F.entities[i], 0x5A, 4);
        wr<int32_t>(F.entities[i], 0x720, 0);
    }
    wr<void*>(F.event, 0x08, F.entities[1]);
    // Fade.
    for (int i = 0; i < 64; ++i) {
        unsigned char* req = F.fade + 0x08 + i * 0x28;
        wr<void*>(req, 0x00, nullptr);
        wr<int32_t>(req, 0x1C, 0);
    }
    wr<uint8_t>(F.fade, 0xA08, 1);
    wr<uint32_t>(F.fade, 0xA10, 1000);
    wr<uint8_t>(F.fade, 0xA14, 0);
    wr<int32_t>(F.fade, 0xA18, 4);
    for (int i = 0; i < 4; ++i) {
        wr<uint32_t>(F.sources[i], 0x08, 1);
        wr<uint32_t>(F.sources[i], 0x0C, 100 + i);
        wr<int32_t>(F.sources[i], 0x10, 1);
        wr<uint32_t>(F.sources[i], 0x30, 77);
        wr<int32_t>(F.sources[i], 0x38, 0x1012);
        wr<uint8_t>(F.sources[i], 0x3C, 0);
    }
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

constexpr uint32_t kM_path = 1u << 0;
constexpr uint32_t kM_pipe = 1u << 1;
constexpr uint32_t kM_readline = 1u << 2;
constexpr uint32_t kM_accident = 1u << 3;
constexpr uint32_t kM_flame = 1u << 4;
constexpr uint32_t kM_idle = 1u << 5;
constexpr uint32_t kM_fade = 1u << 6;
constexpr uint32_t kM_escalator = 1u << 7;

struct Sink {
    const char* name;
    void* fn;
    uint32_t mask;
};
const Sink kSinks[] = {
    {"_ZN10CCollision13DistToLineSqrEPK7CVectorS2_S2_",
     reinterpret_cast<void*>(&rec_DistLine), kM_path},
    {"malloc", reinterpret_cast<void*>(&rec_Malloc), kM_pipe},
    {"_Z16emu_ArraysDeletey",
     reinterpret_cast<void*>(&rec_ArraysDelete), kM_pipe},
    {"_Z42_rxOpenGLAllInOneAtomicInstanceVertexArrayP24RxOpenGLMeshInstanceDataPK8RpAtomicPK10RpGeometry14RpGeometryFlagiiPhP6RwRGBASA_",
     reinterpret_cast<void*>(&rec_VertexArray), kM_pipe},
    {"_Z15emu_ArraysResetv",
     reinterpret_cast<void*>(&rec_ArraysReset), kM_pipe},
    {"_Z17emu_ArraysIndicesPvjj",
     reinterpret_cast<void*>(&rec_ArraysIndices), kM_pipe},
    {"_Z16emu_ArraysVertexPvjjj",
     reinterpret_cast<void*>(&rec_ArraysVertex), kM_pipe},
    {"_Z22emu_ArraysVertexAttribjijhi",
     reinterpret_cast<void*>(&rec_ArraysAttrib), kM_pipe},
    {"_Z15emu_ArraysStorehh",
     reinterpret_cast<void*>(&rec_ArraysStore), kM_pipe},
    {"_Z18OS_FileGetPositionPv",
     reinterpret_cast<void*>(&rec_FileGetPos), kM_readline},
    {"_Z11OS_FileReadPvS_i",
     reinterpret_cast<void*>(&rec_FileRead), kM_readline},
    {"_Z18OS_FileSetPositionPvi",
     reinterpret_cast<void*>(&rec_FileSetPos), kM_readline},
    {"_ZN7CEntity17RegisterReferenceEPPS_",
     reinterpret_cast<void*>(&rec_RegisterRef),
     kM_accident | kM_idle | kM_escalator},
    {"_ZN16CAEAudioHardware17IsSoundBankLoadedEts",
     reinterpret_cast<void*>(&rec_BankLoaded), kM_flame},
    {"_ZN16CAEAudioHardware13LoadSoundBankEts",
     reinterpret_cast<void*>(&rec_LoadBank), kM_flame},
    {"_ZN12CAudioEngine19IsLoadingTuneActiveEv",
     reinterpret_cast<void*>(&rec_TuneActive), kM_flame},
    {"_ZN8CAESound10InitialiseEssP14CAEAudioEntity7CVectorffffhtfs",
     reinterpret_cast<void*>(&rec_SoundInit), kM_flame},
    {"_ZN8CAESound26RegisterWithPhysicalEntityEP7CEntity",
     reinterpret_cast<void*>(&rec_RegisterPhys), kM_flame},
    {"_ZN15CAESoundManager15RequestNewSoundEP8CAESound",
     reinterpret_cast<void*>(&rec_RequestNew), kM_flame},
    {"_Z13FindPlayerPedi",
     reinterpret_cast<void*>(&rec_FindPlayerPed), kM_idle},
    {"_ZN18CInterestingEvents26InvalidateNonVisibleEventsEv",
     reinterpret_cast<void*>(&rec_InvalidateNonVisible), kM_idle},
    {"_ZN18CInterestingEvents19GetInterestingEventEv",
     reinterpret_cast<void*>(&rec_GetEvent), kM_idle},
    {"_ZN18CInterestingEvents15InvalidateEventEPK17TInterestingEvent",
     reinterpret_cast<void*>(&rec_InvalidateEvent), kM_idle},
    {"_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb",
     reinterpret_cast<void*>(&rec_LineOfSight), kM_idle},
    {"_ZN7CEntity19CleanUpOldReferenceEPPS_",
     reinterpret_cast<void*>(&rec_CleanUpRef), kM_idle},
    {"_ZN9OALSource12ObtainSourceEv",
     reinterpret_cast<void*>(&rec_ObtainSource), kM_fade},
    {"alGetSourcei", reinterpret_cast<void*>(&rec_AlGetSourcei),
     kM_fade},
    {"_ZN9OALSource9GetVolumeEv",
     reinterpret_cast<void*>(&rec_GetVolume), kM_fade},
    {"_ZN9OALSource14UnqueueBuffersEv",
     reinterpret_cast<void*>(&rec_Unqueue), kM_fade},
    {"alSourceStop", reinterpret_cast<void*>(&rec_AlSourceStop),
     kM_fade},
    {"_ZN7CVector9NormaliseEv",
     reinterpret_cast<void*>(&rec_Normalise), kM_escalator},
};

using PathFn = void (*)(void*, void*, uint16_t, Vec3, uint8_t,
                        float*, bool, bool, bool, bool);
using PipeFn = int32_t (*)(void*, void*, int32_t, int32_t);
using ReadLineFn = uint8_t (*)(uint64_t, char*, int32_t);
using AccidentFn = void (*)(void*, void*);
using FlameFn = void (*)(void*, void*, int16_t, int16_t, int32_t,
                         float, float);
using IdleFn = void (*)(void*);
using FadeFn = uint8_t (*)(void*, void*, float, int16_t, bool);
using EscFn = void (*)(void*, const Vec3*, const Vec3*,
                       const Vec3*, const Vec3*, bool, void*);
struct Fns {
    PathFn path[2];
    PipeFn pipe[2];
    ReadLineFn readline[2];
    AccidentFn accident[2];
    FlameFn flame[2];
    IdleFn idle[2];
    FadeFn fade[2];
    EscFn escalator[2];
};

bool setup(dt::Ctx& c, Sides& s, Fns& f, uint32_t want) {
    if (!c.pair("_ZN9CPathFind23FindNodeClosestInRegionEP12CNodeAddresst7CVectorhPfbbbb",
                f.path[0], f.path[1]) ||
        !c.pair("_ZN24CCustomCarEnvMapPipeline20CustomPipeInstanceCBEPvP24RxOpenGLMeshInstanceDataii",
                f.pipe[0], f.pipe[1]) ||
        !c.pair("_ZN8CFileMgr8ReadLineEyPci", f.readline[0],
                f.readline[1]) ||
        !c.pair("_ZN16CAccidentManager14ReportAccidentEP4CPed",
                f.accident[0], f.accident[1]) ||
        !c.pair("_ZN20CAEWeaponAudioEntity22PlayFlameThrowerSoundsEP9CPhysicalssiff",
                f.flame[0], f.flame[1]) ||
        !c.pair("_ZN8CIdleCam22ProcessTargetSelectionEv", f.idle[0],
                f.idle[1]) ||
        !c.pair("_ZN19CAESmoothFadeThread11RequestFadeEP9OALSourcefsb",
                f.fade[0], f.fade[1]) ||
        !c.pair("_ZN10CEscalator10AddThisOneERK7CVectorS2_S2_S2_bP7CEntity",
                f.escalator[0], f.escalator[1]))
        return false;
    bool ok = true;
    auto patchSlots = [&](int side, const std::string& name,
                          void* value, bool& found) {
        void* anchor = reinterpret_cast<void*>(f.path[side]);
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
                    (std::string("w79 slot GOT ") +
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
            {"RwHackNoCompressedTexCoords", (void*)&F.hackTex,
             kM_pipe},
            {"AEAudioHardware", (void*)F.hwObj, kM_flame},
            {"AudioEngine", (void*)F.engineObj, kM_flame},
            {"AESoundManager", (void*)F.mgrObj, kM_flame},
            {"_ZN14CAEAudioEntity20m_pAudioEventVolumesE",
             (void*)&F.volumesPtr, kM_flame},
            {"_ZN6CTimer22m_snTimeInMillisecondsE",
             (void*)&F.timerMs, kM_idle},
            {"g_InterestingEvents", (void*)F.eventsObj, kM_idle},
            {"_ZN6CWorld13pIgnoreEntityE", (void*)&F.ignorePtr,
             kM_idle},
            {"g_numSoundChannelsUsed", (void*)&F.numChannels,
             kM_fade},
            {"_ZN10CModelInfo16ms_modelInfoPtrsE",
             (void*)F.modelPtrs, kM_escalator},
            {"MI_ESCALATORSTEP", (void*)&F.miStep, kM_escalator},
        };
        for (const Global& g : globals) {
            if (!(g.mask & want)) continue;
            bool found = false;
            if (side)
                patchSlots(side, std::string("rev_") + g.name,
                           g.value, found);
            patchSlots(side, g.name, g.value, found);
            c.check(found,
                    (std::string("w79 slot GOT data ") +
                     (side ? "rev " : "orig ") + g.name)
                        .c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w79 GOT patch sink+global sisa-kecil");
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

} // namespace wave79

// ------------------------------------------------------------- cases
DT_TEST(wave79, w79_path_region,
        "_ZN9CPathFind23FindNodeClosestInRegionEP12CNodeAddresst7CVectorhPfbbbb") {
    using namespace wave79;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_path)) return;
    auto seedNode = [](Fixture& F, int region, int idx, int16_t x,
                       int16_t y, int16_t z, uint8_t bits20,
                       uint8_t bits21, int16_t adjIdx) {
        unsigned char* node = F.nodes[region][idx];
        wr<int16_t>(node, 0x10, x);
        wr<int16_t>(node, 0x12, y);
        wr<int16_t>(node, 0x14, z);
        wr<int16_t>(node, 0x18, adjIdx);
        wr<uint16_t>(node, 0x1A, region == 0 ? 5 : 6);
        wr<uint16_t>(node, 0x1C, (uint16_t)idx);
        wr<uint8_t>(node, 0x20, bits20);
        wr<uint8_t>(node, 0x21, bits21);
    };
    auto stateLog = [](Fixture& F) {
        out("state(resultRegion=" +
            unum(F.resultAddr & 0xFFFF) +
            ",resultIndex=" + unum(F.resultAddr >> 16) +
            ",dist=" + fnum(F.distVal) + ")");
    };
    script(c, {"state(resultRegion=1,resultIndex=65535,dist=100.0000)"},
           {"DistToLineSqr", "BADPTR", ":EMPTY"},
           "w79 path region null utuh", [&](int side) {
               Fixture& F = g_fix[side];
               f.path[side](F.pathFind, &F.resultAddr, 9,
                            Vec3{0, 0, 0}, 0, &F.distVal, false,
                            false, false, false);
               stateLog(F);
           });
    script(c,
           {"DistToLineSqr((1.0000,0.0000,0.0000),(2.0000,0.0000,0.0000),(0.0000,0.0000,0.0000))->4.0000",
            "state(resultRegion=5,resultIndex=1,dist=0.7000)"},
           {"BADPTR", ":EMPTY"},
           "w79 path car filter switchedOff alreadyFound water",
           [&](int side) {
               Fixture& F = g_fix[side];
               // Car 0..2: node0 switchedOff, node1 kandidat,
               // node2 water. Ped 3..5 tidak disentuh type 0.
               seedNode(F, 0, 0, 8, 0, 0, 0x21, 0, 0);
               seedNode(F, 0, 1, 8, 0, 0, 0x01, 0, 0);
               seedNode(F, 0, 2, 8, 0, 0, 0x81, 0, 0);
               seedNode(F, 0, 3, 8, 0, 0, 0x01, 0, 0);
               seedNode(F, 1, 0, 16, 0, 0, 0, 0, 0);
               F.adj[0] = 6u | (0u << 16);
               F.distVal = 10.0f;
               g_pre.distLine.v = {4.0f};
               f.path[side](F.pathFind, &F.resultAddr, 5,
                            Vec3{0, 0, 0}, 0, &F.distVal, true,
                            true, false, false);
               stateLog(F);
           });
    script(c,
           {"state(resultRegion=5,resultIndex=4,dist=0.5000)"},
           {"BADPTR", ":EMPTY"},
           "w79 path ped range approx skip real besar",
           [&](int side) {
               Fixture& F = g_fix[side];
               // Ped 3..5: node3 approx 30>=dist awal 10
               // dilewati, node4 menang, node5 approx kecil
               // tapi real besar tidak mengganti.
               seedNode(F, 0, 3, 800, 0, 0, 0x01, 0, 0);
               seedNode(F, 0, 4, 8, 0, 0, 0x01, 0, 0);
               seedNode(F, 0, 5, 16, 0, 0, 0x01, 0, 1);
               seedNode(F, 1, 0, 16, 0, 0, 0, 0, 0);
               F.adj[0] = 6u | (0u << 16);
               F.adj[1] = 6u | (0u << 16);
               F.distVal = 10.0f;
               g_pre.distLine.v = {1.0f, 100.0f};
               f.path[side](F.pathFind, &F.resultAddr, 5,
                            Vec3{0, 0, 0}, 1, &F.distVal, false,
                            false, false, true);
               stateLog(F);
           });
    script(c,
           {"state(resultRegion=1,resultIndex=65535,dist=10.0000)"},
           {"DistToLineSqr", "BADPTR", ":EMPTY"},
           "w79 path adj region null dan adj nol jadi 1000",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedNode(F, 0, 0, 8, 0, 0, 0x01, 0, 0);
               seedNode(F, 0, 1, 8, 0, 0, 0x00, 0, 0);
               seedNode(F, 0, 2, 800, 0, 0, 0x01, 0, 0);
               F.adj[0] = 9u | (0u << 16); // region 9 null
               F.distVal = 10.0f;
               f.path[side](F.pathFind, &F.resultAddr, 5,
                            Vec3{0, 0, 0}, 0, &F.distVal, false,
                            false, false, false);
               stateLog(F);
           });
    script(c,
           {"DistToLineSqr((1.0000,0.0000,0.0000)",
            "state(resultRegion=1,resultIndex=65535,dist=nan)"},
           {"BADPTR", ":EMPTY"},
           "w79 path dist NaN sink jalan tanpa update",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedNode(F, 0, 0, 8, 0, 0, 0x01, 0, 0);
               seedNode(F, 0, 1, 800, 0, 0, 0x01, 0, 0);
               seedNode(F, 0, 2, 800, 0, 0, 0x01, 0, 0);
               seedNode(F, 1, 0, 16, 0, 0, 0, 0, 0);
               F.adj[0] = 6u | (0u << 16);
               F.distVal = std::numeric_limits<float>::quiet_NaN();
               g_pre.distLine.v = {1.0f};
               f.path[side](F.pathFind, &F.resultAddr, 5,
                            Vec3{0, 0, 0}, 0, &F.distVal, false,
                            false, false, false);
               stateLog(F);
           });
    script(c,
           {"state(resultRegion=5,resultIndex=0,dist=0.5000)"},
           {"BADPTR", ":EMPTY"},
           "w79 path water dicari alreadyFound dibiarkan",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedNode(F, 0, 0, 8, 0, 0, 0x81, 0x02, 0);
               seedNode(F, 0, 1, 8, 0, 0, 0x01, 0, 0);
               seedNode(F, 0, 2, 800, 0, 0, 0x81, 0, 0);
               seedNode(F, 1, 0, 16, 0, 0, 0, 0, 0);
               F.adj[0] = 6u | (0u << 16);
               F.distVal = 10.0f;
               g_pre.distLine.v = {1.0f};
               f.path[side](F.pathFind, &F.resultAddr, 5,
                            Vec3{0, 0, 0}, 0, &F.distVal, false,
                            false, true, false);
               stateLog(F);
           });
}

DT_TEST(wave79, w79_pipe_instance,
        "_ZN24CCustomCarEnvMapPipeline20CustomPipeInstanceCBEPvP24RxOpenGLMeshInstanceDataii") {
    using namespace wave79;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_pipe)) return;
    auto stateLog = [](Fixture& F, int32_t ret) {
        out("state(ret=" + num(ret) +
            ",flags=" + num(rd<int32_t>(F.instance, 0x04)) +
            ",stride=" + num(rd<int32_t>(F.instance, 0x08)) +
            ",bufferSize=" + num(rd<int32_t>(F.instance, 0x10)) +
            ",stored=" + tagPtr(rd<void*>(F.instance, 0x18)) +
            ",vertexBuffer=" +
            tagPtr(rd<void*>(F.instance, 0x28)) + ")");
    };
    script(c, {"state(ret=1,flags=24,stride=-8,bufferSize=-9"},
           {"malloc", "emu_Arrays", "BADPTR", ":EMPTY"},
           "w79 pipe reinstance numVerts nol early return",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<int32_t>(F.geometry, 0x10, 0x18);
               wr<uint16_t>(F.geometry, 0x14, 0x1000);
               int32_t ret = f.pipe[side](F.object, F.instance, 0, 1);
               stateLog(F, ret);
           });
    script(c, {"state(ret=1,flags=8", "vertexBuffer=OTHER)"},
           {"malloc", "emu_Arrays", "BADPTR", ":EMPTY"},
           "w79 pipe geometry bit0 vertexBuffer disalin",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<int32_t>(F.geometry, 0x10, 0x08);
               wr<uint8_t>(F.geometry, 0x13, 1);
               int32_t ret = f.pipe[side](F.object, F.instance, 7, 0);
               stateLog(F, ret);
           });
    script(c,
           {"malloc(280)->MARENA",
            "_rxOpenGLAllInOneAtomicInstanceVertexArray(INSTANCE,OBJECT,GEOMETRY,24,1,0,MARENA,null,null)",
            "emu_ArraysReset()",
            "emu_ArraysIndices(OTHER,5123,30)",
            "emu_ArraysVertex(MARENA,10,280,28)",
            "emu_ArraysVertexAttrib(0,3,5126,0,0)",
            "emu_ArraysVertexAttrib(2,3,5126,0,12)",
            "emu_ArraysVertexAttrib(3,4,5121,1,24)",
            "emu_ArraysVertexAttrib(1,2,5123,0,28)",
            "emu_ArraysStore(0,1)->OTHER",
            "state(ret=1,flags=24,stride=28,bufferSize=280,stored=OTHER"},
           {"emu_ArraysDelete", "BADPTR", ":EMPTY"},
           "w79 pipe fresh normal colour tex1 hack0 indices",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<int32_t>(F.geometry, 0x10, 0x18);
               wr<void*>(F.instance, 0x40, F.other);
               int32_t ret = f.pipe[side](F.object, F.instance, 0, 0);
               stateLog(F, ret);
           });
    script(c,
           {"malloc(320)->MARENA",
            "emu_ArraysVertex(MARENA,10,320,32)",
            "emu_ArraysVertexAttrib(1,2,5126,0,12)",
            "state(ret=1,flags=0,stride=32,bufferSize=320"},
           {"emu_ArraysIndices", "emu_ArraysVertexAttrib(2",
            "emu_ArraysVertexAttrib(3", "BADPTR", ":EMPTY"},
           "w79 pipe fresh tanpa normal colour tex2 hack1",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<int32_t>(F.geometry, 0x10, 0);
               wr<int32_t>(F.geometry, 0x24, 2);
               F.hackTex = 1;
               int32_t ret = f.pipe[side](F.object, F.instance, 0, 0);
               stateLog(F, ret);
           });
    script(c,
           {"emu_ArraysDelete(4660)", "malloc(999)->MARENA",
            "emu_ArraysVertex(MARENA,10,999,28)",
            "emu_ArraysStore(1,1)->OTHER",
            "state(ret=1,flags=16,stride=28,bufferSize=999"},
           {"emu_ArraysIndices", "BADPTR", ":EMPTY"},
           "w79 pipe reinstance delete bufferSize lama",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<int32_t>(F.geometry, 0x10, 0x10);
               wr<int32_t>(F.instance, 0x08, 28);
               wr<int32_t>(F.instance, 0x10, 999);
               wr<void*>(F.instance, 0x18,
                         reinterpret_cast<void*>(uintptr_t(4660)));
               int32_t ret = f.pipe[side](F.object, F.instance, 0, 1);
               stateLog(F, ret);
           });
    script(c,
           {"malloc(120)->MARENA",
            "state(ret=1,flags=8,stride=12,bufferSize=120"},
           {"emu_ArraysVertexAttrib(1", "emu_ArraysVertexAttrib(2",
            "BADPTR", ":EMPTY"},
           "w79 pipe fresh colour tex0 stride minimum",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<int32_t>(F.geometry, 0x10, 0x08);
               wr<int32_t>(F.geometry, 0x24, 0);
               int32_t ret = f.pipe[side](F.object, F.instance, 0, 0);
               stateLog(F, ret);
           });
}

DT_TEST(wave79, w79_read_line, "_ZN8CFileMgr8ReadLineEyPci") {
    using namespace wave79;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_readline)) return;
    auto stateLog = [](Fixture& F, uint8_t ret) {
        out("state(ret=" + unum(ret) + ",buf=" +
            hexBytes(reinterpret_cast<const unsigned char*>(F.buf),
                     20) +
            ")");
    };
    script(c,
           {"OS_FileGetPosition(4660)->100",
            "OS_FileSetPosition(4660,104)->0", "state(ret=1"},
           {"BADPTR", ":EMPTY"}, "w79 readline fast LF",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.fileReads = {{0, "abc\ndef........"}};
               uint8_t ret = f.readline[side](4660, F.buf, 16);
               stateLog(F, ret);
           });
    script(c,
           {"OS_FileSetPosition(4660,107)->0", "state(ret=1"},
           {"BADPTR", ":EMPTY"}, "w79 readline fast CRLF beruntun",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.fileReads = {{0, "a\r\rbc\r\nxy......"}};
               uint8_t ret = f.readline[side](4660, F.buf, 16);
               stateLog(F, ret);
           });
    script(c, {"state(ret=1"}, {"OS_FileSetPosition", "BADPTR",
           ":EMPTY"}, "w79 readline fast tanpa LF penuh",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.fileReads = {{0, "abcdefghijklmno"}};
               uint8_t ret = f.readline[side](4660, F.buf, 16);
               stateLog(F, ret);
           });
    script(c,
           {"OS_FileSetPosition(4660,101)->0", "state(ret=1"},
           {"BADPTR", ":EMPTY"}, "w79 readline fast LF di awal",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.fileReads = {{0, "\nabcdefghijklmn"}};
               uint8_t ret = f.readline[side](4660, F.buf, 16);
               stateLog(F, ret);
           });
    script(c, {"state(ret=0"}, {"OS_FileSetPosition", "BADPTR",
           ":EMPTY"}, "w79 readline result error buf utuh",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.fileReads = {{3, ""}};
               uint8_t ret = f.readline[side](4660, F.buf, 16);
               stateLog(F, ret);
           });
    script(c, {"state(ret=1"}, {"OS_FileSetPosition", "BADPTR",
           ":EMPTY"}, "w79 readline short LF dipertahankan",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.fileReads = {{2, ""}, {0, "a"}, {0, "b"},
                                  {0, "\n"}};
               uint8_t ret = f.readline[side](4660, F.buf, 16);
               stateLog(F, ret);
           });
    script(c,
           {"OS_FileSetPosition(4660,100)->0", "state(ret=1"},
           {"BADPTR", ":EMPTY"}, "w79 readline short CR dilewati",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.fileReads = {{2, ""}, {0, "\r"}, {0, "x"},
                                  {0, "\r"}, {0, "\n"}};
               uint8_t ret = f.readline[side](4660, F.buf, 16);
               stateLog(F, ret);
           });
    script(c, {"state(ret=1"}, {"BADPTR", ":EMPTY"},
           "w79 readline short EOF tengah", [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.fileReads = {{2, ""}, {0, "a"}, {0, "b"},
                                  {1, ""}};
               uint8_t ret = f.readline[side](4660, F.buf, 16);
               stateLog(F, ret);
           });
    script(c, {"state(ret=0"}, {"BADPTR", ":EMPTY"},
           "w79 readline short EOF awal", [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.fileReads = {{2, ""}, {1, ""}};
               uint8_t ret = f.readline[side](4660, F.buf, 16);
               stateLog(F, ret);
           });
    script(c, {"state(ret=1"}, {"BADPTR", ":EMPTY"},
           "w79 readline short penuh readSize", [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.fileReads = {{2, ""}, {0, "a"}, {0, "b"},
                                  {0, "c"}, {0, "d"}};
               uint8_t ret = f.readline[side](4660, F.buf, 5);
               stateLog(F, ret);
           });
}

DT_TEST(wave79, w79_report_acc,
        "_ZN16CAccidentManager14ReportAccidentEP4CPed") {
    using namespace wave79;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_accident)) return;
    auto stateLog = [](Fixture& F) {
        std::string t = "state(";
        for (int i = 0; i < 16; ++i) {
            if (i) t += ",";
            t += tagPtr(rd<void*>(F.accident, i * 0x10)) + "/" +
                 unum(rd<uint8_t>(F.accident, i * 0x10 + 0x08)) +
                 unum(rd<uint8_t>(F.accident, i * 0x10 + 0x09));
        }
        out(t + ")");
    };
    script(c, {"state(null/11"}, {"RegisterReference", "BADPTR",
           ":EMPTY"}, "w79 accident CharCreatedBy 2 ditolak",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<uint8_t>(F.peds[0], 0x548, 2);
               f.accident[side](F.accident, F.peds[0]);
               stateLog(F);
           });
    script(c, {"state(null/11"}, {"RegisterReference", "BADPTR",
           ":EMPTY"}, "w79 accident flag bit31 mati ditolak",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<uint32_t>(F.peds[0], 0x584, 0x7FFFFFFFu);
               f.accident[side](F.accident, F.peds[0]);
               stateLog(F);
           });
    script(c,
           {"CEntity::RegisterReference(PEDS,ACCIDENT+0x10,*ref=PEDS)",
            "state(PEDS+0x600/11,PEDS/00"},
           {"BADPTR", ":EMPTY"},
           "w79 accident slot kosong pertama menang",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<void*>(F.accident, 0x00, F.peds[1]);
               f.accident[side](F.accident, F.peds[0]);
               stateLog(F);
           });
    script(c, {"state(null/11,PEDS/11"}, {"RegisterReference",
           "BADPTR", ":EMPTY"},
           "w79 accident duplikat sesudah slot kosong ditolak",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<void*>(F.accident, 0x10, F.peds[0]);
               f.accident[side](F.accident, F.peds[0]);
               stateLog(F);
           });
    script(c, {"state(PEDS+0x600/11"}, {"RegisterReference",
           "BADPTR", ":EMPTY"}, "w79 accident 16 slot penuh",
           [&](int side) {
               Fixture& F = g_fix[side];
               for (int i = 0; i < 16; ++i)
                   wr<void*>(F.accident, i * 0x10, F.peds[1]);
               f.accident[side](F.accident, F.peds[0]);
               stateLog(F);
           });
}

DT_TEST(wave79, w79_flame,
        "_ZN20CAEWeaponAudioEntity22PlayFlameThrowerSoundsEP9CPhysicalssiff") {
    using namespace wave79;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_flame)) return;
    auto stateLog = [](Fixture& F) {
        unsigned char* scratch = F.weapon + 0x10;
        out("state(slot=" + num(rd<int16_t>(scratch, 0x00)) +
            ",sound=" + num(rd<int16_t>(scratch, 0x02)) +
            ",entity=" + tagPtr(rd<void*>(scratch, 0x08)) +
            ",physical=" + tagPtr(rd<void*>(scratch, 0x10)) +
            ",audioEvent=" + num(rd<int32_t>(scratch, 0x18)) +
            ",volume=" + fnum(rd<float>(scratch, 0x20)) +
            ",env=" + unum(rd<uint16_t>(scratch, 0x62)) + ")");
    };
    script(c,
           {"CAEAudioHardware::IsSoundBankLoaded(HW,143,5)->0",
            "CAudioEngine::IsLoadingTuneActive(ENGINE)->0",
            "CAEAudioHardware::LoadSoundBank(HW,143,5)"},
           {"CAESound::Initialise", "BADPTR", ":EMPTY"},
           "w79 flame bank143 belum load tune mati",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.bankLoaded.set({0});
               g_pre.tuneActive.set({0});
               f.flame[side](F.weapon, F.physical, 10, 20, 7, 1.5f,
                             2.0f);
               stateLog(F);
           });
    script(c,
           {"CAudioEngine::IsLoadingTuneActive(ENGINE)->1"},
           {"LoadSoundBank", "CAESound::Initialise", "BADPTR",
            ":EMPTY"},
           "w79 flame bank143 belum load tune aktif",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.bankLoaded.set({0});
               g_pre.tuneActive.set({1});
               f.flame[side](F.weapon, F.physical, 10, 20, 7, 1.5f,
                             2.0f);
               stateLog(F);
           });
    script(c,
           {"CAEAudioHardware::IsSoundBankLoaded(HW,138,19)->1"},
           {"CAESound::Initialise", "LoadSoundBank", "BADPTR",
            ":EMPTY"},
           "w79 flame soundA dan soundB -1",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.bankLoaded.set({1, 1});
               F.volumes[7] = -10;
               f.flame[side](F.weapon, F.physical, -1, -1, 7, 1.5f,
                             2.0f);
               stateLog(F);
           });
    script(c,
           {"CAESound::Initialise(WEAPON+0x10,5,10,WEAPON,(1.0000,2.0000,3.0000),-14.5000,0.6600,2.0000,1.0000,0,132,0.0200,0)",
            "CAESound::RegisterWithPhysicalEntity(WEAPON+0x10,PHYSICAL)",
            "CAESoundManager::RequestNewSound(MGR,WEAPON+0x10,slot=5,sound=10",
            "CAEAudioHardware::LoadSoundBank(HW,138,19)"},
           {"BADPTR", ":EMPTY"},
           "w79 flame bank138 belum load sesudah sound pertama",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.bankLoaded.set({1, 0});
               F.volumes[7] = -10;
               f.flame[side](F.weapon, F.physical, 10, 20, 7, 1.5f,
                             2.0f);
               stateLog(F);
           });
    script(c,
           {"CAESound::Initialise(WEAPON+0x10,5,10,WEAPON,(4.0000,5.0000,6.0000),-14.5000,0.6600,2.0000,1.0000,0,132,0.0200,0)",
            "CAESound::Initialise(WEAPON+0x10,19,20,WEAPON,(4.0000,5.0000,6.0000),-28.5000,2.0000,1.5874,1.0000,0,132,0.0000,0)",
            "audioEvent=2,env=132)->OTHER",
            "state(slot=19,sound=20,entity=WEAPON,physical=PHYSICAL,audioEvent=2,volume=-28.5000,env=132)"},
           {"LoadSoundBank", "BADPTR", ":EMPTY"},
           "w79 flame dua sound penuh posisi mat",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.bankLoaded.set({1, 1});
               F.volumes[7] = -10;
               wr<void*>(F.physical, 0x18, F.physMat);
               f.flame[side](F.weapon, F.physical, 10, 20, 7, 1.5f,
                             2.0f);
               stateLog(F);
           });
}

DT_TEST(wave79, w79_idle_target,
        "_ZN8CIdleCam22ProcessTargetSelectionEv") {
    using namespace wave79;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_idle)) return;
    auto stateLog = [](Fixture& F) {
        out("state(target=" + tagPtr(rd<void*>(F.idle, 0x00)) +
            ",force=" + unum(rd<uint8_t>(F.idle, 0x7C)) +
            ",zoomed=" + unum(rd<uint8_t>(F.idle, 0x7D)) +
            ",counter=" + num(rd<int32_t>(F.idle, 0x58)) +
            ",timeLast=" + fnum(rd<float>(F.idle, 0x38)) +
            ",slerpFrom=(" + fnum(rd<float>(F.idle, 0x08)) + "," +
            fnum(rd<float>(F.idle, 0x0C)) + "," +
            fnum(rd<float>(F.idle, 0x10)) + "))");
    };
    script(c,
           {"FindPlayerPed(-1)->ENTITIES",
            "state(target=ENTITIES,force=0,zoomed=1,counter=0"},
           {"InvalidateNonVisibleEvents", "RegisterReference",
            "BADPTR", ":EMPTY"},
           "w79 idle elapsed kecil target player valid",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<void*>(F.idle, 0x00, F.entities[0]);
               wr<float>(F.idle, 0x38, 9000.0f);
               g_pre.playerPick.set({1, 1, 1});
               f.idle[side](F.idle);
               stateLog(F);
           });
    script(c,
           {"CEntity::CleanUpOldReference(ENTITIES,IDLE,*ref=ENTITIES)",
            "CEntity::RegisterReference(ENTITIES,IDLE,*ref=ENTITIES)",
            "state(target=ENTITIES,force=1,zoomed=0,counter=0,timeLast=10000.0000,slerpFrom=(7.0000,8.0000,9.0000))"},
           {"InvalidateNonVisibleEvents", "BADPTR", ":EMPTY"},
           "w79 idle fallback target null SetTarget player",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<float>(F.idle, 0x38, 9000.0f);
               g_pre.playerPick.set({1, 1, 1});
               f.idle[side](F.idle);
               stateLog(F);
           });
    script(c,
           {"CInterestingEvents::InvalidateNonVisibleEvents(EVENTS)",
            "CInterestingEvents::GetInterestingEvent(EVENTS)->EVENT",
            "CEntity::CleanUpOldReference(ENTITIES,IDLE,*ref=ENTITIES)",
            "CEntity::RegisterReference(ENTITIES+0x800,IDLE,*ref=ENTITIES+0x800)",
            "state(target=ENTITIES+0x800,force=0,zoomed=0,counter=0,timeLast=10000.0000,slerpFrom=(7.0000,8.0000,9.0000))"},
           {"InvalidateEvent", "GetIsLineOfSightClear", "BADPTR",
            ":EMPTY"},
           "w79 idle event entity valid zoom3 SetTarget entity",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<void*>(F.idle, 0x00, F.entities[0]);
               g_pre.eventPick = 1;
               g_pre.playerPick.set({1, 1, 1, 1});
               f.idle[side](F.idle);
               stateLog(F);
           });
    script(c,
           {"CInterestingEvents::InvalidateEvent(EVENTS,EVENT)",
            "CEntity::RegisterReference(ENTITIES,IDLE,*ref=ENTITIES)",
            "state(target=ENTITIES,force=1,zoomed=0"},
           {"BADPTR", ":EMPTY"},
           "w79 idle event entity sama invalid invalidate",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<void*>(F.idle, 0x00, F.entities[1]);
               wr<float>(F.entities[1], 0x08, 1000.0f);
               g_pre.eventPick = 1;
               g_pre.playerPick.set({1, 1, 1, 1});
               f.idle[side](F.idle);
               stateLog(F);
           });
    script(c,
           {"CEntity::RegisterReference(ENTITIES,IDLE,*ref=ENTITIES)",
            "state(target=ENTITIES,force=1,zoomed=0"},
           {"InvalidateEvent", "BADPTR", ":EMPTY"},
           "w79 idle event null target invalid zoom3 player",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<void*>(F.idle, 0x00, F.entities[1]);
               wr<float>(F.entities[1], 0x08, 1000.0f);
               g_pre.playerPick.set({1, 1, 1, 1, 1});
               f.idle[side](F.idle);
               stateLog(F);
           });
    script(c,
           {"state(target=ENTITIES,force=0,zoomed=1"},
           {"RegisterReference", "InvalidateEvent", "BADPTR",
            ":EMPTY"},
           "w79 idle event entity invalid target lama valid",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<void*>(F.idle, 0x00, F.entities[0]);
               wr<float>(F.entities[1], 0x08, 1000.0f);
               g_pre.eventPick = 1;
               g_pre.playerPick.set({1, 1, 1, 1});
               f.idle[side](F.idle);
               stateLog(F);
           });
    script(c,
           {"CWorld::GetIsLineOfSightClear((0.0000,0.0000,0.0000),(11.0000,0.0000,0.0000),1001010,ignore=ENTITIES+0x800)->0",
            "CEntity::RegisterReference(ENTITIES,IDLE,*ref=ENTITIES)",
            "state(target=ENTITIES,force=1,zoomed=0,counter=0"},
           {"BADPTR", ":EMPTY"},
           "w79 idle LOS tak clear target invalid SetTarget player",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<void*>(F.idle, 0x00, F.entities[1]);
               wr<float>(F.idle, 0x28, 1.0f);
               wr<int32_t>(F.idle, 0x54, 0);
               wr<int32_t>(F.idle, 0x58, 1);
               g_pre.losClear.set({0, 0});
               g_pre.playerPick.set({1, 1, 1, 1, 1, 1});
               f.idle[side](F.idle);
               stateLog(F);
           });
    script(c,
           {"FindPlayerPed(-1)->null",
            "state(target=null,force=1,zoomed=0,counter=0,timeLast=10000.0000"},
           {"RegisterReference", "CleanUpOldReference", "BADPTR",
            ":EMPTY"},
           "w79 idle player dan target null SetTarget null",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.playerPick.set({0, 0, 0, 0, 0});
               f.idle[side](F.idle);
               stateLog(F);
           });
}

DT_TEST(wave79, w79_request_fade,
        "_ZN19CAESmoothFadeThread11RequestFadeEP9OALSourcefsb") {
    using namespace wave79;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_fade)) return;
    auto seedReq = [](Fixture& F, int idx, int32_t state,
                      void* source, uint8_t stop, uint32_t requested) {
        unsigned char* req = F.fade + 0x08 + idx * 0x28;
        wr<void*>(req, 0x00, source);
        wr<uint8_t>(req, 0x18, stop);
        wr<int32_t>(req, 0x1C, state);
        wr<uint32_t>(req, 0x20, requested);
    };
    auto stateLog = [](Fixture& F, uint8_t ret) {
        std::string t = "state(ret=" + unum(ret) +
                        ",channels=" + num(F.numChannels);
        for (int i = 0; i < 4; ++i) {
            const unsigned char* req = F.fade + 0x08 + i * 0x28;
            t += ",req" + num(i) + "(state=" +
                 num(rd<int32_t>(req, 0x1C)) +
                 ",src=" + tagPtr(rd<void*>(req, 0x00)) +
                 ",start=" + fnum(rd<float>(req, 0x08)) +
                 ",finish=" + fnum(rd<float>(req, 0x0C)) +
                 ",diff=" + fnum(rd<float>(req, 0x10)) +
                 ",stop=" + unum(rd<uint8_t>(req, 0x18)) +
                 ",dur=" + unum(rd<uint16_t>(req, 0x1A)) +
                 ",reqAt=" + unum(rd<uint32_t>(req, 0x20)) + ")";
        }
        for (int i = 0; i < 2; ++i) {
            t += ",src" + num(i) +
                 "(ref=" + unum(rd<uint32_t>(F.sources[i], 0x08)) +
                 ",posOff=" + unum(rd<uint32_t>(F.sources[i], 0x30)) +
                 ",curState=" + num(rd<int32_t>(F.sources[i], 0x38)) +
                 ",stopped=" +
                 unum(rd<uint8_t>(F.sources[i], 0x3C)) + ")";
        }
        out(t + ")");
    };
    script(c, {"state(ret=0,channels=10"},
           {"ObtainSource", "BADPTR", ":EMPTY"},
           "w79 fade belum initialised", [&](int side) {
               Fixture& F = g_fix[side];
               wr<uint8_t>(F.fade, 0xA08, 0);
               uint8_t ret = f.fade[side](F.fade, F.sources[0],
                                          -10.0f, 100, false);
               stateLog(F, ret);
           });
    script(c, {"state(ret=0,channels=10"},
           {"ObtainSource", "BADPTR", ":EMPTY"},
           "w79 fade disabled", [&](int side) {
               Fixture& F = g_fix[side];
               wr<uint8_t>(F.fade, 0xA14, 1);
               uint8_t ret = f.fade[side](F.fade, F.sources[0],
                                          -10.0f, 100, false);
               stateLog(F, ret);
           });
    script(c,
           {"OALSource::ObtainSource(SOURCES)",
            "alGetSourcei(100,4112)->4116",
            "state(ret=0,channels=10", "curState=4116"},
           {"GetVolume", "BADPTR", ":EMPTY"},
           "w79 fade curState nol alGet stopped",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<int32_t>(F.sources[0], 0x38, 0);
               g_pre.alState.set({0x1014});
               uint8_t ret = f.fade[side](F.fade, F.sources[0],
                                          -10.0f, 100, false);
               stateLog(F, ret);
           });
    script(c, {"state(ret=0,channels=10"},
           {"alGetSourcei", "GetVolume", "BADPTR", ":EMPTY"},
           "w79 fade curState stopped langsung",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<int32_t>(F.sources[0], 0x38, 0x1014);
               uint8_t ret = f.fade[side](F.fade, F.sources[0],
                                          -10.0f, 100, false);
               stateLog(F, ret);
           });
    script(c,
           {"OALSource::GetVolume(SOURCES)->-10.0050",
            "state(ret=1,channels=10"},
           {"alSourceStop", "UnqueueBuffers", "BADPTR", ":EMPTY"},
           "w79 fade volume dekat tanpa stop",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.volQueue.v = {-10.005f};
               uint8_t ret = f.fade[side](F.fade, F.sources[0],
                                          -10.0f, 100, false);
               stateLog(F, ret);
           });
    script(c,
           {"OALSource::UnqueueBuffers(SOURCES)",
            "alSourceStop(100)", "state(ret=1,channels=10",
            "posOff=0,curState=4116,stopped=1"},
           {"BADPTR", ":EMPTY"},
           "w79 fade volume dekat stop preloop",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<int32_t>(F.sources[0], 0x10, 2);
               g_pre.volQueue.v = {-10.0f};
               uint8_t ret = f.fade[side](F.fade, F.sources[0],
                                          -10.0f, 100, true);
               stateLog(F, ret);
           });
    script(c, {"state(ret=0,channels=10"},
           {"alSourceStop", "BADPTR", ":EMPTY"},
           "w79 fade limit nol", [&](int side) {
               Fixture& F = g_fix[side];
               wr<int32_t>(F.fade, 0xA18, 0);
               g_pre.volQueue.v = {0.0f};
               uint8_t ret = f.fade[side](F.fade, F.sources[0],
                                          -10.0f, 100, false);
               stateLog(F, ret);
           });
    script(c,
           {"state(ret=1,channels=11",
            "req1(state=1,src=SOURCES,start=0.0000,finish=-10.0000,diff=-10.0000,stop=0,dur=28,reqAt=1000)",
            "src0(ref=2"},
           {"alSourceStop", "BADPTR", ":EMPTY"},
           "w79 fade slot idle pertama durasi -2",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedReq(F, 0, 2, F.sources[1], 0, 0);
               g_pre.volQueue.v = {0.0f};
               uint8_t ret = f.fade[side](F.fade, F.sources[0],
                                          -10.0f, -2, false);
               stateLog(F, ret);
           });
    script(c,
           {"state(ret=1,channels=10",
            "req0(state=1,src=SOURCES,start=-2.0000,finish=-12.0000,diff=-10.0000,stop=1,dur=30,reqAt=1000)",
            "src0(ref=1"},
           {"BADPTR", ":EMPTY"},
           "w79 fade slot aktif sumber sama dipakai ulang durasi -1",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedReq(F, 0, 1, F.sources[0], 0, 900);
               g_pre.volQueue.v = {-2.0f};
               uint8_t ret = f.fade[side](F.fade, F.sources[0],
                                          -12.0f, -1, true);
               stateLog(F, ret);
           });
    script(c,
           {"state(ret=1,channels=10",
            "req0(state=1,src=SOURCES,start=5.0000"},
           {"BADPTR", ":EMPTY"},
           "w79 fade slot aktif shouldStop dibiarkan",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedReq(F, 0, 1, F.sources[0], 1, 950);
               wr<float>(F.fade + 0x08, 0x08, 5.0f);
               g_pre.volQueue.v = {-2.0f};
               uint8_t ret = f.fade[side](F.fade, F.sources[0],
                                          -12.0f, 100, false);
               stateLog(F, ret);
           });
    script(c, {"state(ret=0,channels=10"},
           {"BADPTR", ":EMPTY"}, "w79 fade tak ada slot bebas",
           [&](int side) {
               Fixture& F = g_fix[side];
               for (int i = 0; i < 4; ++i)
                   seedReq(F, i, 1, F.sources[1], 0, 900);
               g_pre.volQueue.v = {0.0f};
               uint8_t ret = f.fade[side](F.fade, F.sources[0],
                                          -10.0f, 100, false);
               stateLog(F, ret);
           });
    script(c,
           {"alGetSourcei(100,4112)->4114", "alSourceStop(100)",
            "state(ret=1,channels=10", "curState=4116,stopped=1"},
           {"UnqueueBuffers", "BADPTR", ":EMPTY"},
           "w79 fade curState nol alGet playing lalu dekat stop static",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<int32_t>(F.sources[0], 0x38, 0);
               g_pre.alState.set({0x1012});
               g_pre.volQueue.v = {-10.0f};
               uint8_t ret = f.fade[side](F.fade, F.sources[0],
                                          -10.0f, 100, true);
               stateLog(F, ret);
           });
}

DT_TEST(wave79, w79_escalator,
        "_ZN10CEscalator10AddThisOneERK7CVectorS2_S2_S2_bP7CEntity") {
    using namespace wave79;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_escalator)) return;
    auto stateLog = [](Fixture& F) {
        std::string t = "state(bUsed=" +
                        unum(rd<uint8_t>(F.escalator, 0x80)) +
                        ",bActive=" +
                        unum(rd<uint8_t>(F.escalator, 0x81)) +
                        ",down=" +
                        unum(rd<uint8_t>(F.escalator, 0x82));
        const char* names[4] = {"p1", "p2", "p3", "p4"};
        for (int i = 0; i < 4; ++i) {
            float v[3] = {rd<float>(F.escalator, i * 0x0C),
                          rd<float>(F.escalator, i * 0x0C + 4),
                          rd<float>(F.escalator, i * 0x0C + 8)};
            t += "," + std::string(names[i]) + "=" + vnum(v);
        }
        t += ",matrix=" +
             hexBytes(F.escalator + 0x30, 0x50) +
             ",normal=" + num(rd<int32_t>(F.escalator, 0x84)) +
             ",bigger1=" + num(rd<int32_t>(F.escalator, 0x88)) +
             ",bigger2=" + num(rd<int32_t>(F.escalator, 0x8C)) +
             ",frac=" + fnum(rd<float>(F.escalator, 0x90)) + "/" +
             fnum(rd<float>(F.escalator, 0x94));
        float center[3] = {rd<float>(F.escalator, 0x98),
                           rd<float>(F.escalator, 0x9C),
                           rd<float>(F.escalator, 0xA0)};
        t += ",center=" + vnum(center) +
             ",size=" + fnum(rd<float>(F.escalator, 0xA4)) +
             ",shift=" + fnum(rd<float>(F.escalator, 0xA8)) +
             ",owner=" + tagPtr(rd<void*>(F.escalator, 0xB0)) +
             ",step0byte=" + unum(rd<uint8_t>(F.escalator, 0xB8)) + ")";
        out(t);
    };
    script(c,
           {"CVector::Normalise((3.0000,-4.0000,0.0000))->(0.6000,-0.8000,0.0000)",
            "CEntity::RegisterReference(OWNER,ESCALATOR+0xb0,*ref=OWNER)",
            "state(bUsed=1,bActive=90,down=1",
            "p1=(0.0000,4.0000,0.5000),p2=(-3.0000,0.0000,0.5000),p3=(0.0000,0.0000,4.5000),p4=(3.2000,0.0000,4.5000)",
            "normal=13,bigger1=2,bigger2=2",
            "center=(1.6000,2.0000,2.5000),size=3.2496"},
           {"BADPTR", ":EMPTY"},
           "w79 escalator penuh arah 3-4 goingDown",
           [&](int side) {
               Fixture& F = g_fix[side];
               Vec3 p1{0, 4, 1}, p2{-3, 0, 1}, p3{0, 0, 5},
                   p4{3.2f, 0, 5};
               f.escalator[side](F.escalator, &p1, &p2, &p3, &p4,
                                 true, F.owner);
               stateLog(F);
           });
    script(c,
           {"CVector::Normalise((0.0000,0.0000,0.0000))->(1.0000,0.0000,0.0000)",
            "state(bUsed=1,bActive=90,down=0",
            "normal=1,bigger1=1,bigger2=1",
            "center=(0.0000,0.0000,-0.5000),size=0.0000"},
           {"BADPTR", ":EMPTY"},
           "w79 escalator titik sama arah nol quirk",
           [&](int side) {
               Fixture& F = g_fix[side];
               Vec3 p{0, 0, 0};
               f.escalator[side](F.escalator, &p, &p, &p, &p,
                                 false, F.owner);
               stateLog(F);
           });
    script(c,
           {"CVector::Normalise((-6.0000,0.0000,0.0000))->(-1.0000,0.0000,0.0000)",
            "p1=(6.0000,0.0000,2.5000)",
            "normal=26,bigger1=2,bigger2=3"},
           {"BADPTR", ":EMPTY"},
           "w79 escalator colMax negatif hitungan step",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<float>(F.colModel, 0x14, -2.5f);
               Vec3 p1{6, 0, 0}, p2{12, 0, 0}, p3{12, 10, 0},
                   p4{12, 16.4f, 0};
               f.escalator[side](F.escalator, &p1, &p2, &p3, &p4,
                                 false, F.owner);
               stateLog(F);
           });
}
