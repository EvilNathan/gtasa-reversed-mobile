// Differential A/B wave 81: upgrade parsial gelombang 51 --
// cluster sisa kecil lintas slice termurah berikutnya
// (8 simbol, 5164 byte: CBulletTraces::Render,
// SetLightsWithTimeOfDayColour, RpClumpGtaStreamRead2,
// FurnitureManager_c::LoadFurniture,
// CVisibilityPlugins::RenderEntity,
// ImagePathForAllFullNames, RtCharsetPrint,
// FireOneInstantHitRound).
// HEAD 8ed8109 (wave80), verified 12.636/18.265.
// Ukuran: 628+632+636+640+652+656+656+664 = 5164.
//
// Asal parsial: kandidat wave80 (Render/SetLights/Read2/
// LoadFurniture) + sisa belum-terklaim berikutnya dari
// ledger sesudah wave80 (RenderEntity/ImagePath/
// RtCharsetPrint/FireOneInstantHitRound). Alasan parsialnya
// sama: render state/Im3D + kamera + timer hidup (bullet),
// lampu RW + TimeCycle/Coronas/Weather hidup (lights),
// statik file gClumpInfo/gFrameList/gGeomList/
// streamPosition/numberGeometrys tanpa GOT + stream RW
// hidup (clump), file furnitur.dat + model store + list
// subgroup hidup (furniture), entity/modelInfo/lighting
// vtable + alpha emu hidup (RenderEntity), tabel fungsi
// RwEngineInstance + rwImageGlobals hidup (image path),
// raster/kamera/engine-malloc + Im2D hidup (charset), dan
// line-of-sight/air/audio/animasi hidup (fire). Semua
// alasan itu gugur dengan perekam GOT pola wave37-80:
// 59 sink wajib diganti perekam preset/queue/model lewat
// slot GOT di kedua DSO (kandidat nama mangled ledger +
// awalan "rev_" untuk sisi rev; semua slot yang ditemukan
// dipatch) dan 21 global data dialihkan lewat slot GOT-nya
// ke storage fabrikasi per sisi (aTraces basis, TheCamera
// basis, CTimer::m_snTimeInMilliseconds, pAmbient/pDirect
// variabel pointer, empat warna frame lights,
// CTimeCycle::m_CurrentColours/m_vecDirnLightToSun,
// CCoronas::LightsMult, CWeather::LightningFlash,
// CModelInfo::ms_modelInfoPtrs, CGame::currArea,
// FadeDistMult, CRenderer::ms_fFarClipPlane/
// ms_lowLodDistScale, RwEngineInstance variabel pointer,
// imageModule {globalsOffset,numInstances}, AudioEngine
// basis; nama polos/mangled keduanya dicoba untuk global
// C++ lights/FadeDistMult/AudioEngine). Setup per case
// hanya mematch sink/global mask case itu, jadi slot yang
// hilang hanya menggagalkan case terkait. Klaim tetap
// hanya simbol yang dipanggil literal pada cabang
// pembentuk badannya.
//
// Statik tanpa GOT dibuktikan lewat seeder asli
// tak-diklaim: RpClumpGtaStreamRead1 (428 byte, TIDAK
// diklaim di file ini) dijalankan dulu di kedua sisi di
// atas perekam stream yang sama untuk mengisi statik
// Read2, persis pola aturan statik wave37-80; log seeder
// ikut dibandingkan, jadi seeding yang beda/gagal tidak
// lulus diam-diam. Panggilan internal murni/tak-diklaim
// TIDAK dipatch: ClumpAtomicGtaStreamRead +
// GeometryListDeinitialize di dalam Read2, GetGroupId/
// GetSubGroupId di dalam LoadFurniture, CalculateFading-
// AtomicAlpha/Setup+ResetRenderFadingAtomic/RenderAtomic-
// WithAlpha/RenderFadingClump di dalam RenderEntity, dan
// CharsetProcessString/RenderChars di dalam RtCharsetPrint
// -- badan tiap sisi jalan dan teramati lewat perekam sink
// di seberangnya + state fabrikasi, tanpa mengklaimnya
// dari case pemanggil. Callback yang diteruskan badan ke
// sink (RenderAtomicWithAlphaCB ke RpClumpForAllAtomics)
// dijalankan perekam dengan atomic fabrikasi preset dan
// identitasnya dinormalkan ke label lewat pair() kedua
// sisi (callback itu sendiri tidak diklaim). Vtable entity
// fabrikasi: slot 20/21 (SetupLighting/RemoveLighting)
// perekam, slot lain perekam jebakan yang melog BADVT.
// Tabel fungsi engine fabrikasi di RwEngineInstance
// (+0x00 curCamera, +0x1E0 strcpy, +0x208 strchr, +0x220
// strlen, +0x248 malloc, +0x258 realloc, +0x250 free) dan
// rwImageGlobals di engine+0x300 (imageModule.
// globalsOffset preset) adalah fake-VM-nya; callback
// ImagePath adalah argumen case sendiri (perekam queue).
// libc sscanf/strcmp/sprintf/strlen + libm sqrt/asinf yang
// sama di kedua sisi jalan apa adanya. Tidak ada render/
// lampu/stream/file/model/entity/raster/kamera/audio
// hidup: semua yang disentuh badan adalah log perekam +
// storage fabrikasi (trace stride 0x2C Start+0x00/End+0x0C/
// bIsUsed+0x18/TimeCreated+0x1C/LifeTime+0x20/Size+0x24/
// Opaqueness+0x28, kamera transform+0x08/m_pMat+0x18/
// LODDistMultiplier+0xF4, matriks tx+0x30, vertex Im3D
// stride 0x24 pos+0x00/colour+0x18, light frame+0x08/
// isMain+0x62, CurrentColours skyTop+0x24/directionalMult
// +0xA4, stream word+0x10, clump/atomic object.flags+0x02/
// parent+0x08, frameList/geomList frames/geometries+0x00/
// num+0x08, manager group stride 0x18 list head+0x00,
// subgroup prev/next+0x00/+0x08/id+0x10, entity vptr+0x00/
// transform+0x08/m_pMat+0x18/rwObject+0x20/flags+0x28/
// modelIndex+0x32/pLod+0x50/info+0x5A/pedState+0x54C,
// modelInfo alpha+0x26/flags+0x2C/colModel+0x30/
// lodDistance+0x38, colModel radius+0x24, rwImageGlobals
// imagePath+0x08/scratchMem+0x218/scratchMemSize+0x220,
// raster width+0x18/height+0x1C, kamera RW frameBuffer
// +0x80/nearPlane+0xA8, vertex Im2D stride 0x1C, colPoint
// pos+0x00/normal+0x10/dataB+0x23).
// Semantik perekam yang memutasi dinyatakan eksplisit:
// Normalise/CrossProduct menghitung persis model aslinya
// (termasuk quirk vektor nol x=1), RwIm3DTransform membaca
// 6 vertex pos+colour argumennya, getter ambient queue
// float, RpLightSetColor membaca warna argumennya,
// RwFrameTransform membaca right/up/at matriks argumennya
// (pos/flags tak terinisialisasi di asli, tidak dilog),
// FindChunk menulis length/version preset, StreamRead
// menyalin chunk preset, frameListStreamRead menulis
// frames/numFrames preset, Malloc/engine-malloc memberi
// blok arena berpola, LoadLine mengembalikan baris preset
// dari buffer fabrikasi, GetModelInfo menulis index
// preset, RpClumpForAllAtomics menjalankan callback sekali
// dengan atomic preset, strcpy/strchr/strlen engine
// menjalankan semantik libc-nya, _rtCharsetAtariFontGet
// menulis desc {8,14,9,15,91,14,7}+rasSize 128,
// RwRenderStateGet menulis nilai simpanan preset per
// state, RwIm2DRenderIndexedPrimitive membaca vertex+
// index argumennya, ProcessLineOfSight menulis colPoint +
// entity preset, GetWaterLevel menulis level preset,
// AddAnimation memberi blok arena; perekam lain hanya
// mencatat/mengembalikan queue preset. Perilaku di
// seberang sink (render/lampu/stream/file/model/lighting/
// raster/audio sungguhan) bukan badan fungsi-fungsi ini
// dan tidak diklaim; model-check hadir+absen per skrip
// memastikan kedua sisi yang sama-sama no-op/gagal seeding
// tidak lulus diam-diam.
//
// Ditolak: seluruh daftar hindari wave39-80 tetap
// (CCheat, NVEvent, RwIm2D/CFont sebagai klaim, jpeg,
// deflate/trees, png_image, mpg123, OpenAL/OAL, NvAPKInit/
// Size/Close, RQ draw/texture-target-shader/rqInit/
// SwapBuffers, CdStream/CStreaming, EmuRenderTarget/
// barstate/ImplShader/EmuShader/ES2Shader, InteriorShop/
// BreakObject/clouds/fluff, Rs*/skeleton, baintogl/
// basprigl, RQES2Texture/Shader, CGlass/C3dMarkers/
// CMirrors, im3dpipe, callback traversal Clump/Ped/Models,
// CustomBuilding, RwRenderState sebagai klaim,
// OpenGLLights, CShadowCamera/RealTimeShadow/specialfx
// sebagai klaim, TextureDatabaseRuntime/Entry, PlantMgr/
// PostEffects/WaterLevel, Grass, CarPlate, CFileLoader
// sebagai klaim, CAEAudioHardware, p2core, ProcObjects,
// MP3Bank, AEStream, ColStore/IplStore, Shopping, D0
// deleting-dtor, CRope/CRopes, CCollision, CAEPedSpeech,
// Interior_c/Group, CPlayerInfo, Fire/Projectile/Coronas/
// InteriorOffice, Events/Main/Entity/Renderer/World
// sebagai klaim, HandObject/PedModelInfo/ClumpLoad lain/
// Roadsign/MobileMenu, nested Init/Fx Init, loader
// Init_overlay, sisa besar CObject/CCarCtrl/CCamera/CCam/
// CVehicleModelInfo/Models/Vehicle/Audio/Radio,
// LoadPathSplines, CWeapon/CShadows/CPhysical/
// CAEVehicleAudioEntity mahal, CopyObjectsCB,
// CMemoryMgr::InternalRealloc, CGridRef::Init,
// CPad::UpdatePads, TexelToColor8888, SecuromStateDisplay,
// gate/skeleton kecil yang sudah ditolak wave61-80 di
// header file-file itu). Pembanding termurah dinilai ulang
// dari ledger sesudah wave80: cluster ini 8/5164 adalah 8
// simbol jujur terkecil berikutnya; yang setara/lebih
// kecil di antara anggotanya ditolak satu-satu:
// CRenderer/CMirrors 628, InteriorOffice/CFileLoader 632,
// CAEPedSpeech 636, png_image/jpeg/CSpecialFX 640,
// TextureDatabase/CCheat/CRenderer/jpeg 644, OpenGLLights/
// RealTimeShadow 648, barstate/RQ/CStreaming/CPlayerInfo/
// CObject 660. Berikutnya sesudah cluster ini untuk
// dinilai kejujurannya: CAECollisionAudioEntity::
// PlayBulletHitCollisionSound 672, CAEStaticChannel::
// SetAudioData 672, CAECollisionAudioEntity::
// ReportObjectDestruction 680, _rwCameraValRender 688,
// CAEPedAudioEntity::AddAudioEvent 692,
// RpClumpGtaStreamRead 692, CPlayerCrossHair::Update 700
// (sesudah yang ditolak 664-700: TextureDatabase/JNI/
// mpg123/NvAPK, RQ/trees/CPhysical, RQ/RenderScene/
// CObject/CPopulation, CCarCtrl, OpenAL/CAEVehicleAudio,
// RQ, mpg123, CStreaming, CCheat/CPlayerInfo, CStreaming,
// Shopping/CEntity/CShadows/C3dMarker, Events).
//
// Klaim file ini: 8 simbol, 8 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger +
// status-overrides.csv + seluruh native/tests/*.cpp
// dengan regex gen_includes.py saat file ini ditulis:
// sisa belum-terklaim 1.602 baris / 1.578 nama unik,
// klaim qualified hanya menutup baris alamatnya;
// sesudah file ini 1.594 baris / 1.570 nama), dipanggil
// literal di body case-nya pada cabang pembentuk
// badannya:
//   w81_bullet_render CBulletTraces::Render 0x6E5274
//   w81_set_lights    SetLightsWithTimeOfDayColour
//                     0x6F5DDC
//   w81_clump_read2   RpClumpGtaStreamRead2 0x6F4BBC
//   w81_load_furniture FurnitureManager_c::LoadFurniture
//                     0x561F94
//   w81_render_entity CVisibilityPlugins::RenderEntity
//                     0x6FBCB4
//   w81_image_path    ImagePathForAllFullNames 0x271758
//   w81_charset_print RtCharsetPrint 0x28A768
//   w81_fire_round    FireOneInstantHitRound 0x707C9C
//
// Cakupan cabang:
// - Render: tak ada trace dipakai, satu trace frac 0.5,
//   banyak trace termasuk bIsUsed byte 2 + kedaluwarsa
//   frac negatif, Transform gagal tanpa render/end,
//   kamera matriks vs transform, Start=End degenerat.
// - SetLights: ambient null, keduanya tanpa petir, petir
//   memutihkan ambient, sun nol/aksis, alpha stale warna
//   frame utuh, isMain ditulis sebelum cek.
// - Read2 (seeder Read1 tiap skrip): sukses 4 geom/2
//   atomic, RpClumpCreate null lalu sukses (statik utuh),
//   geom gagal di tengah cleanup, chunk atomic hilang,
//   numGeoms 0 geometri inline + numFrames 0, skip
//   negatif dari stream word.
// - LoadFurniture: file kosong, komentar/blank/token asing,
//   GROUP+SUBGROUP shuffle bool, ITEM model tak dikenal,
//   ITEM cocok subgroup duplikat, subgroup tak dikenal -1.
// - RenderEntity: rwObject null, non-fade outdoor/indoor/
//   flag bit3, fade atomic, fade clump callback tipe 5/0,
//   backface-culled, alpha clamp/negatif/BIG-building.
// - ImagePath: absolut, path null/kosong, multi-segmen
//   callback lanjut/berhenti, separator ekor, scratch
//   realloc/malloc gagal, scratch cukup tanpa alloc.
// - RtCharsetPrint: string kosong, dua glyph, spasi+
//   kliping kiri/atas/kanan/bawah drawn 0, malloc gagal
//   pertama/kedua, char di bawah spasi glyph wrap.
// - FireOne: tanpa entity air kena/meleset, kendaraan
//   dot<0/>=0, ped hidup matriks/transform, ped mati,
//   tipe lain, normal NaN tetap lapor.
//
// Kalau slot GOT sink/global wajib mana pun tidak ada di
// salah satu DSO (panggilan langsung / nama slot di luar
// kandidat), setup case terkait gagal eksplisit: klaim
// tidak diturunkan ke bukti state-akhir saja dan simbol
// tetap reversed.
//
// BELUM TERBUKTI: belum di-build/dijalankan di perangkat
// (tugas worker: tulis saja, jangan build/run/commit);
// keberadaan slot GOT ke-59 sink wajib + 21 global di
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

namespace wave81 {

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
    if (std::isnan(v)) return "nan";
    if (std::isinf(v)) return v > 0 ? "inf" : "-inf";
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.4f", (double)v);
    return buf;
}
struct Vec3 {
    float x, y, z;
};
struct Vec2 {
    float x, y;
};
std::string vnum(const float* v) {
    return "(" + fnum(v[0]) + "," + fnum(v[1]) + "," +
           fnum(v[2]) + ")";
}
std::string vnum3(Vec3 v) {
    float a[3] = {v.x, v.y, v.z};
    return vnum(a);
}
std::string cnum(const float* v) {
    return "(" + fnum(v[0]) + "," + fnum(v[1]) + "," +
           fnum(v[2]) + "," + fnum(v[3]) + ")";
}

struct Fixture {
    alignas(16) unsigned char traces[16 * 0x2C];
    alignas(16) unsigned char camera[0x200];
    alignas(16) unsigned char camMat[0x40];
    uint32_t timerMs;
    void* pAmbientPtr;
    void* pDirectPtr;
    alignas(16) unsigned char lightAmb[0x80];
    alignas(16) unsigned char lightDir[0x80];
    alignas(16) unsigned char frameAmb[0x80];
    float ambFrame[4];
    float ambPeds[4];
    float dirFrame[4];
    float dirDay[4];
    alignas(16) unsigned char colours[0xE0];
    Vec3 sun;
    float lightsMult;
    uint8_t lightning;
    alignas(16) unsigned char streamObj[0x40];
    alignas(16) unsigned char clumpObj[0x80];
    alignas(16) unsigned char atomicObjs[4][0x80];
    alignas(16) unsigned char geomObjs[6][0x40];
    alignas(16) unsigned char frameObjs[4][0x40];
    void* framePtrs[4];
    alignas(16) unsigned char clumpArena[0x1000];
    int32_t clumpOff;
    alignas(16) unsigned char manager[0x40F0];
    alignas(16) unsigned char subgroups[6][0x38];
    char lineBuf[256];
    alignas(16) unsigned char entity[0x600];
    void* vt[24];
    alignas(16) unsigned char rwObj[0x80];
    void* modelPtrs[512];
    alignas(16) unsigned char modelInfo[0x80];
    alignas(16) unsigned char colModel[0x40];
    int32_t currArea;
    float fadeMult;
    float farClip;
    float lowScale;
    void* enginePtr;
    alignas(16) unsigned char engine[0x600];
    int32_t imageModule[2];
    char pathBuf[128];
    alignas(16) unsigned char engineArena[0x4000];
    int32_t engineOff;
    alignas(16) unsigned char charset[0x80];
    alignas(16) unsigned char rwCamera[0xC0];
    alignas(16) unsigned char frameBuf[0x80];
    alignas(16) unsigned char audioEngine[0x40];
    alignas(16) unsigned char fireEntity[0x600];
    alignas(16) unsigned char fireMat[0x40];
    alignas(16) unsigned char animObj[0x80];
    Vec3 start;
    Vec3 end;
    alignas(16) unsigned char other[0x40];
    alignas(16) unsigned char other2[0x40];
};
Fixture g_fix[2];
int g_side = 0;
void* g_cbAddr[2] = {nullptr, nullptr};

std::string tagPtr(const void* p) {
    if (!p) return "null";
    if (p == g_cbAddr[g_side]) return "ALPHACB";
    Fixture& F = g_fix[g_side];
    const unsigned char* q = static_cast<const unsigned char*>(p);
    struct Range {
        const unsigned char* base;
        size_t n;
        const char* name;
    };
    const Range ranges[] = {
        {F.traces, sizeof F.traces, "TRACES"},
        {F.camera, sizeof F.camera, "CAMERA"},
        {F.camMat, sizeof F.camMat, "CAMMAT"},
        {F.lightAmb, sizeof F.lightAmb, "LIGHTAMB"},
        {F.lightDir, sizeof F.lightDir, "LIGHTDIR"},
        {F.frameAmb, sizeof F.frameAmb, "FRAMEAMB"},
        {reinterpret_cast<const unsigned char*>(F.ambFrame),
         sizeof F.ambFrame, "AMBFRAME"},
        {reinterpret_cast<const unsigned char*>(F.ambPeds),
         sizeof F.ambPeds, "AMBPEDS"},
        {reinterpret_cast<const unsigned char*>(F.dirFrame),
         sizeof F.dirFrame, "DIRFRAME"},
        {reinterpret_cast<const unsigned char*>(F.dirDay),
         sizeof F.dirDay, "DIRDAY"},
        {F.colours, sizeof F.colours, "COLOURS"},
        {F.streamObj, sizeof F.streamObj, "STREAM"},
        {F.clumpObj, sizeof F.clumpObj, "CLUMP"},
        {F.atomicObjs[0], sizeof F.atomicObjs, "ATOMICS"},
        {F.geomObjs[0], sizeof F.geomObjs, "GEOMS"},
        {F.frameObjs[0], sizeof F.frameObjs, "FRAMES"},
        {reinterpret_cast<const unsigned char*>(F.framePtrs),
         sizeof F.framePtrs, "FRAMEPTRS"},
        {F.clumpArena, sizeof F.clumpArena, "CLUMPARENA"},
        {F.manager, sizeof F.manager, "MANAGER"},
        {F.subgroups[0], sizeof F.subgroups, "SUBGROUPS"},
        {reinterpret_cast<const unsigned char*>(F.lineBuf),
         sizeof F.lineBuf, "LINE"},
        {F.entity, sizeof F.entity, "ENTITY"},
        {reinterpret_cast<const unsigned char*>(F.vt),
         sizeof F.vt, "VTABLE"},
        {F.rwObj, sizeof F.rwObj, "RWOBJ"},
        {reinterpret_cast<const unsigned char*>(F.modelPtrs),
         sizeof F.modelPtrs, "MODELPTRS"},
        {F.modelInfo, sizeof F.modelInfo, "MODELINFO"},
        {F.colModel, sizeof F.colModel, "COLMODEL"},
        {F.engine, sizeof F.engine, "ENGINE"},
        {reinterpret_cast<const unsigned char*>(F.pathBuf),
         sizeof F.pathBuf, "PATH"},
        {F.engineArena, sizeof F.engineArena, "ENGARENA"},
        {F.charset, sizeof F.charset, "CHARSET"},
        {F.rwCamera, sizeof F.rwCamera, "RWCAMERA"},
        {F.frameBuf, sizeof F.frameBuf, "FRAMEBUF"},
        {F.audioEngine, sizeof F.audioEngine, "AUDIOENG"},
        {F.fireEntity, sizeof F.fireEntity, "FIREENT"},
        {F.fireMat, sizeof F.fireMat, "FIREMAT"},
        {F.animObj, sizeof F.animObj, "ANIM"},
        {reinterpret_cast<const unsigned char*>(&F.start),
         sizeof F.start, "START"},
        {reinterpret_cast<const unsigned char*>(&F.end),
         sizeof F.end, "END"},
        {F.other, sizeof F.other, "OTHER"},
        {F.other2, sizeof F.other2, "OTHER2"},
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
std::string tagStack(const void* p) {
    std::string t = tagPtr(p);
    return t == "BADPTR" ? "STACK" : t;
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
    Queue transformPick; // 0=null 1=OTHER
    FloatQueue ambient[6];
    Queue clumpPick;   // 0=null 1=CLUMP
    Queue findChunk;
    Queue chunkLen;
    std::vector<std::string> chunks;
    size_t chunkIdx = 0;
    Queue frameListResult;
    int32_t frameNum = 2;
    Queue geomPick;   // 0=null 1..6=GEOMS[pick-1]
    Queue atomicPick; // 0=null 1..4=ATOMICS[pick-1]
    Queue openHandle;
    std::vector<std::string> lines;
    size_t lineIdx = 0;
    Queue modelPick; // 0=null 1=OTHER
    int32_t modelIndex = 123;
    Queue forAllType; // -1=jangan panggil, lain=tipe atomic
    Queue lightingPick;
    Queue pathAbsolute;
    Queue cbPick; // 0=null 1=name 2=OTHER
    Queue engineAllocFail;
    float nearZ = 0.5f;
    Queue losPick; // 0=null 1=FIREENT
    Vec3 colPos{7.0f, 8.0f, 9.0f};
    Vec3 colNormal{-1.0f, 0.0f, 0.0f};
    int32_t surface = 44;
    int32_t piece = 5;
    Queue waterResult;
    float waterLevel = 3.25f;
    Queue localDir;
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
Vec3 rec_Cross(const Vec3* a, const Vec3* b) {
    Vec3 r{a->y * b->z - a->z * b->y,
           a->z * b->x - a->x * b->z,
           a->x * b->y - a->y * b->x};
    out("CrossProduct(" + vnum3(*a) + "," + vnum3(*b) + ")->" +
        vnum3(r));
    return r;
}
int32_t rec_RenderStateSet(int32_t state, void* value) {
    std::string v = tagPtr(value);
    if (v == "BADPTR")
        v = num((long long)(intptr_t)value);
    out("RwRenderStateSet(" + num(state) + "," + v + ")->1");
    return 1;
}
void* rec_Im3DTransform(void* verts, uint32_t n, void* matrix,
                        uint32_t flags) {
    Fixture& F = g_fix[g_side];
    std::string mark;
    long long pick = qnext(g_pre.transformPick, 1, mark);
    void* ret = pick ? (void*)F.other : nullptr;
    std::string s = "RwIm3DTransform(" + tagStack(verts) + "," +
                    unum(n) + "," + tagPtr(matrix) + "," +
                    unum(flags) + ",verts=";
    for (uint32_t i = 0; i < n; ++i) {
        const unsigned char* v =
            static_cast<const unsigned char*>(verts) + i * 0x24;
        char buf[16];
        std::snprintf(buf, sizeof buf, "%08x", rd<uint32_t>(v, 0x18));
        s += vnum(reinterpret_cast<const float*>(v)) + "/" + buf +
             ";";
    }
    out(s + ")->" + tagPtr(ret) + mark);
    return ret;
}
int32_t rec_Im3DRenderIndexed(int32_t type, uint16_t* indices,
                              int32_t n) {
    std::string s = "RwIm3DRenderIndexedPrimitive(" + num(type) +
                    ",idx=";
    for (int32_t i = 0; i < n; ++i)
        s += unum(indices[i]) + ",";
    out(s + "," + num(n) + ")->1");
    return 1;
}
int32_t rec_Im3DEnd() {
    out("RwIm3DEnd()->1");
    return 1;
}
template <int N> float rec_Ambient() {
    std::string mark;
    float v = g_pre.ambient[N].next(0.25f * (N + 1), mark);
    out("CTimeCycle::GetAmbient" + num(N) + "()->" + fnum(v) +
        mark);
    return v;
}
void* rec_LightSetColor(void* light, const float* colour) {
    out("RpLightSetColor(" + tagPtr(light) + "," +
        tagStack(colour) + cnum(colour) + ")->" + tagPtr(light));
    return light;
}
void* rec_FrameTransform(void* frame, const float* matrix,
                         int32_t combine) {
    out("RwFrameTransform(" + tagPtr(frame) + ",right=" +
        vnum(matrix) + ",up=" + vnum(matrix + 4) + ",at=" +
        vnum(matrix + 8) + "," + num(combine) + ")->" +
        tagPtr(frame));
    return frame;
}
void* rec_ClumpCreate() {
    Fixture& F = g_fix[g_side];
    std::string mark;
    long long pick = qnext(g_pre.clumpPick, 1, mark);
    void* ret = pick ? (void*)F.clumpObj : nullptr;
    out("RpClumpCreate()->" + tagPtr(ret) + mark);
    return ret;
}
void* rec_StreamSkip(void* stream, uint32_t offset) {
    out("RwStreamSkip(" + tagPtr(stream) + "," +
        num((int32_t)offset) + ")->" + tagPtr(stream));
    return stream;
}
int32_t rec_FindChunk(void* stream, uint32_t type, uint32_t* length,
                      uint32_t* version) {
    std::string mark;
    long long v = qnext(g_pre.findChunk, 1, mark);
    long long len = qnext(g_pre.chunkLen, 12, mark);
    if (length) *length = (uint32_t)len;
    if (version) *version = 0x1234;
    out("RwStreamFindChunk(" + tagPtr(stream) + "," + unum(type) +
        ",len=" + (length ? num(len) : std::string("null")) +
        ",ver=" + (version ? "0x1234" : "null") + ")->" + num(v) +
        mark);
    return (int32_t)v;
}
uint32_t rec_StreamRead(void* stream, void* dst, uint32_t len) {
    std::string mark;
    std::string bytes;
    if (g_pre.chunkIdx < g_pre.chunks.size()) {
        bytes = g_pre.chunks[g_pre.chunkIdx++];
    } else {
        mark = ":EMPTY";
    }
    size_t n = bytes.size();
    if (n > len) n = len;
    if (n) std::memcpy(dst, bytes.data(), n);
    std::string hex;
    for (size_t i = 0; i < bytes.size(); ++i) {
        char buf[4];
        std::snprintf(buf, sizeof buf, "%02x",
                      (unsigned char)bytes[i]);
        hex += buf;
    }
    out("RwStreamRead(" + tagPtr(stream) + "," + tagStack(dst) +
        "," + unum(len) + ",bytes=" + hex + ")->" + unum(len) +
        mark);
    return len;
}
int32_t rec_FrameListRead(void* stream, void* list) {
    Fixture& F = g_fix[g_side];
    std::string mark;
    long long v = qnext(g_pre.frameListResult, 1, mark);
    wr<void*>(list, 0x00, F.framePtrs);
    wr<int32_t>(list, 0x08, g_pre.frameNum);
    out("rwFrameListStreamRead(" + tagPtr(stream) + "," +
        tagStack(list) + ",frames=FRAMEPTRS,num=" +
        num(g_pre.frameNum) + ")->" + num(v) + mark);
    return (int32_t)v;
}
void rec_FrameListDeinit(void* list) {
    out("rwFrameListDeinitialize(" + tagStack(list) + ",frames=" +
        tagPtr(rd<void*>(list, 0x00)) + ",num=" +
        num(rd<int32_t>(list, 0x08)) + ")");
}
void* rec_MemMalloc(unsigned long size) {
    Fixture& F = g_fix[g_side];
    int32_t off = (F.clumpOff + 15) & ~15;
    void* ret = F.clumpArena + off;
    std::memset(ret, 0x5A, size);
    F.clumpOff = off + (int32_t)size;
    out("CMemoryMgr::Malloc(" + unum(size) + ")->" + tagPtr(ret));
    return ret;
}
void rec_MemFree(void* p) {
    out("CMemoryMgr::Free(" + tagPtr(p) + ")");
}
void* rec_GeomStreamRead(void* stream) {
    Fixture& F = g_fix[g_side];
    std::string mark;
    long long pick = qnext(g_pre.geomPick, 1, mark);
    void* ret = (pick >= 1 && pick <= 6)
                    ? (void*)F.geomObjs[pick - 1]
                    : nullptr;
    out("RpGeometryStreamRead(" + tagPtr(stream) + ")->" +
        tagPtr(ret) + mark);
    return ret;
}
int32_t rec_GeomDestroy(void* geom) {
    out("RpGeometryDestroy(" + tagPtr(geom) + ")->1");
    return 1;
}
int32_t rec_ClumpDestroy(void* clump) {
    out("RpClumpDestroy(" + tagPtr(clump) + ",parent=" +
        tagPtr(rd<void*>(clump, 0x08)) + ")->1");
    return 1;
}
void* rec_ClumpAddAtomic(void* clump, void* atomic) {
    out("RpClumpAddAtomic(" + tagPtr(clump) + "," +
        tagPtr(atomic) + ",flags=" +
        unum(rd<uint8_t>(atomic, 0x02)) + ")->" + tagPtr(clump));
    return clump;
}
void* rec_AtomicCreate() {
    Fixture& F = g_fix[g_side];
    std::string mark;
    long long pick = qnext(g_pre.atomicPick, 1, mark);
    void* ret = (pick >= 1 && pick <= 4)
                    ? (void*)F.atomicObjs[pick - 1]
                    : nullptr;
    out("RpAtomicCreate()->" + tagPtr(ret) + mark);
    return ret;
}
int32_t rec_AtomicDestroy(void* atomic) {
    out("RpAtomicDestroy(" + tagPtr(atomic) + ")->1");
    return 1;
}
void* rec_AtomicSetFrame(void* atomic, void* frame) {
    out("RpAtomicSetFrame(" + tagPtr(atomic) + "," +
        tagPtr(frame) + ")->" + tagPtr(atomic));
    return atomic;
}
void* rec_AtomicSetGeometry(void* atomic, void* geom,
                            uint32_t flags) {
    out("RpAtomicSetGeometry(" + tagPtr(atomic) + "," +
        tagPtr(geom) + "," + unum(flags) + ")->" +
        tagPtr(atomic));
    return atomic;
}
uint64_t rec_FileOpen(const char* name, const char* mode) {
    std::string mark;
    long long v = qnext(g_pre.openHandle, 777, mark);
    out(std::string("CFileMgr::OpenFile(") + name + "," + mode +
        ")->" + num(v) + mark);
    return (uint64_t)v;
}
void rec_FileClose(uint64_t file) {
    out("CFileMgr::CloseFile(" + unum(file) + ")");
}
char* rec_LoadLine(uint64_t file) {
    Fixture& F = g_fix[g_side];
    if (g_pre.lineIdx >= g_pre.lines.size()) {
        out("CFileLoader::LoadLine(" + unum(file) + ")->null");
        return nullptr;
    }
    std::string line = g_pre.lines[g_pre.lineIdx++];
    std::snprintf(F.lineBuf, sizeof F.lineBuf, "%s", line.c_str());
    out("CFileLoader::LoadLine(" + unum(file) + ")->\"" + line +
        "\"");
    return F.lineBuf;
}
void* rec_GetModelInfo(const char* name, int32_t* index) {
    Fixture& F = g_fix[g_side];
    std::string mark;
    long long pick = qnext(g_pre.modelPick, 1, mark);
    if (index) *index = g_pre.modelIndex;
    void* ret = pick ? (void*)F.other : nullptr;
    out(std::string("CModelInfo::GetModelInfo(") + name +
        ",index=" + num(g_pre.modelIndex) + ")->" + tagPtr(ret) +
        mark);
    return ret;
}
uint8_t rec_AddSubGroup(void* group, int32_t id, int32_t a,
                        int32_t b, int32_t c, int32_t d, uint8_t e,
                        uint8_t f, uint8_t g) {
    out("FurnitureGroup_c::AddSubGroup(" + tagPtr(group) + "," +
        num(id) + "," + num(a) + "," + num(b) + "," + num(c) +
        "," + num(d) + "," + unum(e) + "," + unum(f) + "," +
        unum(g) + ")->1");
    return 1;
}
uint8_t rec_AddFurniture(void* sub, uint16_t model, int16_t ref,
                         uint8_t w, uint8_t d, uint8_t rating) {
    out("FurnitureSubGroup_c::AddFurniture(" + tagPtr(sub) +
        ",id=" + num(rd<int32_t>(sub, 0x10)) + "," + unum(model) +
        "," + num(ref) + "," + unum(w) + "," + unum(d) + "," +
        unum(rating) + ")->1");
    return 1;
}
void rec_RenderOneNonRoad(void* entity) {
    out("CRenderer::RenderOneNonRoad(" + tagPtr(entity) +
        ",flags=0x" +
        [&] {
            char buf[16];
            std::snprintf(buf, sizeof buf, "%x",
                          rd<uint32_t>(entity, 0x28));
            return std::string(buf);
        }() +
        ")");
}
void rec_EnableAlpha(float alpha) {
    out("emu_EnableAlphaModulate(" + fnum(alpha) + ")");
}
void rec_DisableAlpha() { out("emu_DisableAlphaModulate()"); }
void* rec_AtomicDefault(void* atomic) {
    out("AtomicDefaultRenderCallBack(" + tagPtr(atomic) +
        ",type=" + unum(rd<uint8_t>(atomic, 0x00)) + ")->" +
        tagPtr(atomic));
    return atomic;
}
void* rec_ClumpForAll(void* clump,
                      void* (*cb)(void*, void*), void* data) {
    Fixture& F = g_fix[g_side];
    std::string mark;
    long long type = qnext(g_pre.forAllType, -1, mark);
    out("RpClumpForAllAtomics(" + tagPtr(clump) + "," +
        tagPtr(reinterpret_cast<void*>(cb)) + ",alpha=" +
        num(rd<int32_t>(data, 0)) + ",invokeType=" + num(type) +
        mark + ")");
    if (type >= 0) {
        wr<uint8_t>(F.atomicObjs[0], 0x00, (uint8_t)type);
        void* r = cb(F.atomicObjs[0], data);
        out("  cb->" + tagPtr(r));
    }
    return clump;
}
bool rec_SetupLighting(void* entity) {
    std::string mark;
    long long v = qnext(g_pre.lightingPick, 1, mark);
    out("vtable SetupLighting(" + tagPtr(entity) +
        ",renderedBit=" +
        num((rd<uint32_t>(entity, 0x28) >> 13) & 1) + ")->" +
        num(v) + mark);
    return v != 0;
}
void rec_RemoveLighting(void* entity, bool reset) {
    out("vtable RemoveLighting(" + tagPtr(entity) + "," +
        num(reset ? 1 : 0) + ",renderedBit=" +
        num((rd<uint32_t>(entity, 0x28) >> 13) & 1) + ")");
}
void rec_BadVt(void* entity) {
    out("BADVT(" + tagPtr(entity) + ")");
}
int32_t rec_PathAbsolute(const char* name) {
    std::string mark;
    long long v = qnext(g_pre.pathAbsolute, 0, mark);
    out(std::string("_rwpathisabsolute(") + name + ")->" + num(v) +
        mark);
    return (int32_t)v;
}
int32_t rec_RwError(int32_t code, ...) {
    char buf[16];
    std::snprintf(buf, sizeof buf, "0x%x", (uint32_t)code);
    out(std::string("_rwerror(") + buf + ")->4242");
    return 4242;
}
void rec_RwErrorSet(void* error) {
    out("RwErrorSet(plugin=" + num(rd<int32_t>(error, 0x00)) +
        ",code=" + num(rd<int32_t>(error, 0x04)) + ")");
}
char* rec_ImageCb(char* name, void* data) {
    Fixture& F = g_fix[g_side];
    std::string mark;
    long long pick = qnext(g_pre.cbPick, 0, mark);
    char* ret = pick == 1 ? name
                : pick == 2 ? reinterpret_cast<char*>(F.other)
                            : nullptr;
    out(std::string("imageCb(\"") + name + "\"," + tagPtr(data) +
        ")->" + tagPtr(ret) + mark);
    return ret;
}
// Tabel fungsi engine fabrikasi.
char* eng_Strcpy(char* dst, const char* src) {
    out(std::string("engine strcpy(") + tagStack(dst) + ",\"" + src +
        "\")");
    return std::strcpy(dst, src);
}
char* eng_Strchr(const char* s, int32_t ch) {
    char* r = const_cast<char*>(std::strchr(s, ch));
    out(std::string("engine strchr(\"") + s + "\"," +
        num(ch) + ")->" + tagStack(r));
    return r;
}
uint64_t eng_Strlen(const char* s) {
    uint64_t n = std::strlen(s);
    out(std::string("engine strlen(\"") + s + "\")->" + unum(n));
    return n;
}
void* eng_Malloc(uint64_t size) {
    Fixture& F = g_fix[g_side];
    std::string mark;
    long long fail = qnext(g_pre.engineAllocFail, 0, mark);
    if (fail) {
        out("engine malloc(" + unum(size) + ")->null" + mark);
        return nullptr;
    }
    int32_t off = (F.engineOff + 15) & ~15;
    void* ret = F.engineArena + off;
    std::memset(ret, 0x5A, (size_t)size);
    F.engineOff = off + (int32_t)size;
    out("engine malloc(" + unum(size) + ")->" + tagPtr(ret) + mark);
    return ret;
}
void* eng_Realloc(void* p, uint64_t size) {
    out("engine realloc(" + tagPtr(p) + "," + unum(size) + ")");
    return eng_Malloc(size);
}
void eng_Free(void* p) {
    out("engine free(" + tagPtr(p) + ")");
}
void* rec_FontGet(void* desc, int32_t* rasSize) {
    Fixture& F = g_fix[g_side];
    const int32_t vals[7] = {8, 14, 9, 15, 91, 14, 7};
    std::memcpy(desc, vals, sizeof vals);
    *rasSize = 128;
    out("rtCharsetAtariFontGet(desc,ras=128)->OTHER");
    return F.other;
}
float rec_NearZ() {
    out("RwIm2DGetNearScreenZ()->" + fnum(g_pre.nearZ));
    return g_pre.nearZ;
}
int32_t rec_RenderStateGet(int32_t state, void* outPtr) {
    Fixture& F = g_fix[g_side];
    // Nilai simpanan preset per state; state 1 = tekstur.
    if (state == 1) {
        wr<void*>(outPtr, 0, F.other2);
        out("RwRenderStateGet(1)->OTHER2");
    } else {
        int32_t v = state == 20 ? 0xFFFFFF02 : state * 10 + 3;
        wr<int32_t>(outPtr, 0, v);
        out("RwRenderStateGet(" + num(state) + ")->" + num(v));
    }
    return 1;
}
int32_t rec_Im2DRenderIndexed(int32_t type, void* verts, int32_t n,
                              uint16_t* indices, int32_t ni) {
    std::string s = "RwIm2DRenderIndexedPrimitive(" + num(type) +
                    "," + tagPtr(verts) + "," + num(n) + ",verts=";
    for (int32_t i = 0; i < n; ++i) {
        const unsigned char* v =
            static_cast<const unsigned char*>(verts) + i * 0x1C;
        char buf[16];
        std::snprintf(buf, sizeof buf, "%08x", rd<uint32_t>(v, 0x10));
        s += "(" + fnum(rd<float>(v, 0x00)) + "," +
             fnum(rd<float>(v, 0x04)) + "," +
             fnum(rd<float>(v, 0x08)) + "," +
             fnum(rd<float>(v, 0x0C)) + "/" + buf + "," +
             fnum(rd<float>(v, 0x14)) + "," +
             fnum(rd<float>(v, 0x18)) + ");";
    }
    s += "idx=";
    for (int32_t i = 0; i < ni; ++i) s += unum(indices[i]) + ",";
    out(s + "," + num(ni) + ")->1");
    return 1;
}
void rec_AddLight(uint8_t type, Vec3 pos, Vec3 dir, float range,
                  float r, float g, float b, uint8_t fog, bool shadow,
                  void* entity) {
    out("CPointLights::AddLight(" + unum(type) + "," + vnum3(pos) +
        "," + vnum3(dir) + "," + fnum(range) + "," + fnum(r) + "," +
        fnum(g) + "," + fnum(b) + "," + unum(fog) + "," +
        num(shadow ? 1 : 0) + "," + tagPtr(entity) + ")");
}
bool rec_LineOfSight(Vec3 a, Vec3 b, void* col, void** entity,
                     bool f0, bool f1, bool f2, bool f3, bool f4,
                     bool f5, bool f6, bool f7) {
    Fixture& F = g_fix[g_side];
    std::string mark;
    long long pick = qnext(g_pre.losPick, 0, mark);
    wr<float>(col, 0x00, g_pre.colPos.x);
    wr<float>(col, 0x04, g_pre.colPos.y);
    wr<float>(col, 0x08, g_pre.colPos.z);
    wr<float>(col, 0x10, g_pre.colNormal.x);
    wr<float>(col, 0x14, g_pre.colNormal.y);
    wr<float>(col, 0x18, g_pre.colNormal.z);
    wr<uint8_t>(col, 0x23, (uint8_t)g_pre.surface);
    wr<uint8_t>(col, 0x24, (uint8_t)g_pre.piece);
    *entity = pick ? (void*)F.fireEntity : nullptr;
    out("CWorld::ProcessLineOfSight(" + vnum3(a) + "," + vnum3(b) +
        ",flags=" + num(f0) + num(f1) + num(f2) + num(f3) + num(f4) +
        num(f5) + num(f6) + num(f7) + ")->entity=" +
        tagPtr(*entity) + ",pos=" + vnum3(g_pre.colPos) +
        ",normal=" + vnum3(g_pre.colNormal) + mark);
    return pick != 0;
}
void rec_AddTrace(Vec3* start, Vec3* end, float size, uint32_t life,
                  uint8_t opaque) {
    out("CBulletTraces::AddTrace(" + tagPtr(start) + vnum3(*start) +
        "," + tagStack(end) + vnum3(*end) + "," + fnum(size) + "," +
        unum(life) + "," + unum(opaque) + ")");
}
bool rec_GetWaterLevel(float x, float y, float z, float* level,
                       bool touching, void* normal) {
    std::string mark;
    long long v = qnext(g_pre.waterResult, 0, mark);
    if (level) *level = g_pre.waterLevel;
    out("CWaterLevel::GetWaterLevel(" + fnum(x) + "," + fnum(y) +
        "," + fnum(z) + ",level=" + fnum(g_pre.waterLevel) + "," +
        num(touching ? 1 : 0) + "," + tagPtr(normal) + ")->" +
        num(v) + mark);
    return v != 0;
}
void rec_ReportBulletHit(void* self, void* entity, uint8_t surface,
                         Vec3* pos, float angle) {
    out("CAudioEngine::ReportBulletHit(" + tagPtr(self) + "," +
        tagPtr(entity) + "," + unum(surface) + "," + vnum3(*pos) +
        "," + fnum(angle) + ")");
}
void rec_InflictDamage(void* self, void* entity, int32_t weapon,
                       float damage, Vec3 dir) {
    out("CVehicle::InflictDamage(" + tagPtr(self) + "," +
        tagPtr(entity) + "," + num(weapon) + "," + fnum(damage) +
        "," + vnum3(dir) + ")");
}
int32_t rec_LocalDirection(void* self, const Vec2* dir) {
    std::string mark;
    long long v = qnext(g_pre.localDir, 3, mark);
    out("CPed::GetLocalDirection(" + tagPtr(self) + ",(" +
        fnum(dir->x) + "," + fnum(dir->y) + "))->" + num(v) + mark);
    return (int32_t)v;
}
void* rec_AddAnimation(void* clump, int32_t group, int32_t anim) {
    Fixture& F = g_fix[g_side];
    std::memset(F.animObj, 0x5A, sizeof F.animObj);
    out("CAnimManager::AddAnimation(" + tagPtr(clump) + "," +
        num(group) + "," + num(anim) + ")->ANIM");
    return F.animObj;
}
void rec_GenerateDamage(void* ped, void* entity, int32_t weapon,
                        int32_t damage, int32_t piece, int32_t dir) {
    Fixture& F = g_fix[g_side];
    out("CWeapon::GenerateDamageEvent(" + tagPtr(ped) + "," +
        tagPtr(entity) + "," + num(weapon) + "," + num(damage) +
        "," + num(piece) + "," + num(dir) + ",animBlend=" +
        fnum(rd<float>(F.animObj, 0x30)) + "/" +
        fnum(rd<float>(F.animObj, 0x34)) + ")");
}

// ------------------------------------------------------------ seeding
void seedBase(int side) {
    Fixture& F = g_fix[side];
    std::memset(&F, 0x5A, sizeof F);
    // Bullet traces: semua tak dipakai, kamera transform.
    for (int i = 0; i < 16; ++i)
        wr<uint8_t>(F.traces + i * 0x2C, 0x18, 0);
    wr<void*>(F.camera, 0x18, nullptr);
    wr<float>(F.camera, 0x08, 0.0f);
    wr<float>(F.camera, 0x0C, 0.0f);
    wr<float>(F.camera, 0x10, 0.0f);
    wr<float>(F.camera, 0xF4, 1.0f); // LODDistMultiplier
    F.timerMs = 10000;
    // Lights.
    F.pAmbientPtr = F.lightAmb;
    F.pDirectPtr = F.lightDir;
    wr<void*>(F.lightAmb, 0x08, F.frameAmb);
    wr<void*>(F.lightDir, 0x08, F.frameAmb);
    wr<uint8_t>(F.lightDir, 0x62, 0);
    for (int i = 0; i < 4; ++i) {
        F.ambFrame[i] = 9.0f;
        F.ambPeds[i] = 9.0f;
        F.dirFrame[i] = 9.0f;
        F.dirDay[i] = 9.0f;
    }
    F.ambFrame[3] = 0.75f;
    F.ambPeds[3] = 0.5f;
    F.dirFrame[3] = 0.25f;
    F.dirDay[3] = 0.125f;
    wr<uint16_t>(F.colours, 0x24, 255);
    wr<uint16_t>(F.colours, 0x26, 128);
    wr<uint16_t>(F.colours, 0x28, 0);
    wr<float>(F.colours, 0xA4, 0.5f);
    F.sun = {0.0f, 0.0f, 1.0f};
    F.lightsMult = 2.0f;
    F.lightning = 0;
    // Clump.
    wr<uint32_t>(F.streamObj, 0x10, 1000);
    wr<void*>(F.clumpObj, 0x08, F.other);
    for (int i = 0; i < 4; ++i) {
        F.framePtrs[i] = F.frameObjs[i];
        wr<uint8_t>(F.atomicObjs[i], 0x02, 0xEE);
    }
    F.clumpOff = 0;
    // Furniture: grup 0 subgroup id 0,0,1; grup 8 id 0;
    // grup 1 id -1. List head/tail/num +0x00/+0x08/+0x10.
    for (int g = 0; g < 9; ++g) {
        wr<void*>(F.manager + g * 0x18, 0x00, nullptr);
        wr<void*>(F.manager + g * 0x18, 0x08, nullptr);
        wr<int32_t>(F.manager + g * 0x18, 0x10, 0);
    }
    auto linkSub = [&](int idx, int group, int32_t id, int next) {
        wr<void*>(F.subgroups[idx], 0x00, nullptr);
        wr<void*>(F.subgroups[idx], 0x08,
                  next >= 0 ? (void*)F.subgroups[next] : nullptr);
        wr<int32_t>(F.subgroups[idx], 0x10, id);
        (void)group;
    };
    linkSub(0, 0, 0, 1);
    linkSub(1, 0, 0, 2);
    linkSub(2, 0, 1, -1);
    linkSub(3, 8, 0, -1);
    linkSub(4, 1, -1, -1);
    wr<void*>(F.manager, 0x00, F.subgroups[0]);
    wr<void*>(F.manager + 8 * 0x18, 0x00, F.subgroups[3]);
    wr<void*>(F.manager + 1 * 0x18, 0x00, F.subgroups[4]);
    // RenderEntity.
    for (int i = 0; i < 24; ++i)
        F.vt[i] = reinterpret_cast<void*>(&rec_BadVt);
    F.vt[20] = reinterpret_cast<void*>(&rec_SetupLighting);
    F.vt[21] = reinterpret_cast<void*>(&rec_RemoveLighting);
    wr<void*>(F.entity, 0x00, F.vt);
    wr<void*>(F.entity, 0x20, F.rwObj);
    wr<uint32_t>(F.entity, 0x28, 0);
    wr<int16_t>(F.entity, 0x32, 7);
    wr<void*>(F.entity, 0x50, nullptr);
    wr<uint8_t>(F.rwObj, 0x00, 1);
    for (int i = 0; i < 512; ++i) F.modelPtrs[i] = F.other;
    F.modelPtrs[7] = F.modelInfo;
    wr<uint8_t>(F.modelInfo, 0x26, 200);   // alpha
    wr<uint16_t>(F.modelInfo, 0x2C, 0);    // flags
    wr<void*>(F.modelInfo, 0x30, F.colModel);
    wr<float>(F.modelInfo, 0x38, 100.0f);  // lodDistance
    wr<float>(F.colModel, 0x24, 10.0f);    // radius
    F.currArea = 0;
    F.fadeMult = 1.0f;
    F.farClip = 1000.0f;
    F.lowScale = 2.0f;
    // Engine fabrikasi + rwImageGlobals di +0x300.
    std::memset(F.engine, 0, sizeof F.engine);
    F.enginePtr = F.engine;
    wr<void*>(F.engine, 0x00, F.rwCamera); // curCamera
    wr<void*>(F.engine, 0x1E0,
              reinterpret_cast<void*>(&eng_Strcpy));
    wr<void*>(F.engine, 0x208,
              reinterpret_cast<void*>(&eng_Strchr));
    wr<void*>(F.engine, 0x220,
              reinterpret_cast<void*>(&eng_Strlen));
    wr<void*>(F.engine, 0x248,
              reinterpret_cast<void*>(&eng_Malloc));
    wr<void*>(F.engine, 0x250,
              reinterpret_cast<void*>(&eng_Free));
    wr<void*>(F.engine, 0x258,
              reinterpret_cast<void*>(&eng_Realloc));
    F.imageModule[0] = 0x300;
    F.imageModule[1] = 1;
    std::snprintf(F.pathBuf, sizeof F.pathBuf, "%s", "data/;tex/");
    wr<void*>(F.engine + 0x300, 0x08, F.pathBuf); // imagePath
    wr<void*>(F.engine + 0x300, 0x218, nullptr);  // scratchMem
    wr<int32_t>(F.engine + 0x300, 0x220, 0);      // scratchMemSize
    F.engineOff = 0;
    // Charset.
    wr<int32_t>(F.charset, 0x18, 128); // width
    wr<int32_t>(F.charset, 0x1C, 128); // height
    wr<void*>(F.rwCamera, 0x80, F.frameBuf);
    wr<float>(F.rwCamera, 0xA8, 2.0f); // nearPlane
    wr<int32_t>(F.frameBuf, 0x18, 100);
    wr<int32_t>(F.frameBuf, 0x1C, 50);
    // Fire.
    wr<void*>(F.fireEntity, 0x18, nullptr);
    wr<float>(F.fireEntity, 0x08, 1.0f);
    wr<float>(F.fireEntity, 0x0C, 2.0f);
    wr<float>(F.fireEntity, 0x10, 0.0f);
    wr<void*>(F.fireEntity, 0x20, F.rwObj);
    wr<uint8_t>(F.fireEntity, 0x5A, 0);
    wr<int32_t>(F.fireEntity, 0x54C, 0);
    F.start = {0.0f, 0.0f, 0.0f};
    F.end = {10.0f, 0.0f, 0.0f};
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

constexpr uint32_t kM_bullet = 1u << 0;
constexpr uint32_t kM_lights = 1u << 1;
constexpr uint32_t kM_clump = 1u << 2;
constexpr uint32_t kM_furn = 1u << 3;
constexpr uint32_t kM_rent = 1u << 4;
constexpr uint32_t kM_image = 1u << 5;
constexpr uint32_t kM_charset = 1u << 6;
constexpr uint32_t kM_fire = 1u << 7;

struct Sink {
    const char* name;
    void* fn;
    uint32_t mask;
};
const Sink kSinks[] = {
    {"_ZN7CVector9NormaliseEv",
     reinterpret_cast<void*>(&rec_Normalise),
     kM_bullet | kM_lights | kM_fire},
    {"_Z12CrossProductRK7CVectorS1_",
     reinterpret_cast<void*>(&rec_Cross), kM_bullet | kM_lights},
    {"_Z16RwRenderStateSet13RwRenderStatePv",
     reinterpret_cast<void*>(&rec_RenderStateSet),
     kM_bullet | kM_rent | kM_charset},
    {"_Z15RwIm3DTransformP18RxObjSpace3DVertexjP11RwMatrixTagj",
     reinterpret_cast<void*>(&rec_Im3DTransform), kM_bullet},
    {"_Z28RwIm3DRenderIndexedPrimitive15RwPrimitiveTypePti",
     reinterpret_cast<void*>(&rec_Im3DRenderIndexed), kM_bullet},
    {"_Z9RwIm3DEndv", reinterpret_cast<void*>(&rec_Im3DEnd),
     kM_bullet},
    {"_ZN10CTimeCycle13GetAmbientRedEv",
     reinterpret_cast<void*>(&rec_Ambient<0>), kM_lights},
    {"_ZN10CTimeCycle15GetAmbientGreenEv",
     reinterpret_cast<void*>(&rec_Ambient<1>), kM_lights},
    {"_ZN10CTimeCycle14GetAmbientBlueEv",
     reinterpret_cast<void*>(&rec_Ambient<2>), kM_lights},
    {"_ZN10CTimeCycle17GetAmbientRed_ObjEv",
     reinterpret_cast<void*>(&rec_Ambient<3>), kM_lights},
    {"_ZN10CTimeCycle19GetAmbientGreen_ObjEv",
     reinterpret_cast<void*>(&rec_Ambient<4>), kM_lights},
    {"_ZN10CTimeCycle18GetAmbientBlue_ObjEv",
     reinterpret_cast<void*>(&rec_Ambient<5>), kM_lights},
    {"_Z15RpLightSetColorP7RpLightPK10RwRGBAReal",
     reinterpret_cast<void*>(&rec_LightSetColor), kM_lights},
    {"_Z16RwFrameTransformP7RwFramePK11RwMatrixTag15RwOpCombineType",
     reinterpret_cast<void*>(&rec_FrameTransform), kM_lights},
    {"_Z13RpClumpCreatev",
     reinterpret_cast<void*>(&rec_ClumpCreate), kM_clump},
    {"_Z12RwStreamSkipP8RwStreamj",
     reinterpret_cast<void*>(&rec_StreamSkip), kM_clump},
    {"_Z17RwStreamFindChunkP8RwStreamjPjS1_",
     reinterpret_cast<void*>(&rec_FindChunk), kM_clump},
    {"_Z12RwStreamReadP8RwStreamPvj",
     reinterpret_cast<void*>(&rec_StreamRead), kM_clump},
    {"_Z22_rwFrameListStreamReadP8RwStreamP11rwFrameList",
     reinterpret_cast<void*>(&rec_FrameListRead), kM_clump},
    {"_Z24_rwFrameListDeinitializeP11rwFrameList",
     reinterpret_cast<void*>(&rec_FrameListDeinit), kM_clump},
    {"_ZN10CMemoryMgr6MallocEm",
     reinterpret_cast<void*>(&rec_MemMalloc), kM_clump},
    {"_ZN10CMemoryMgr4FreeEPv",
     reinterpret_cast<void*>(&rec_MemFree), kM_clump},
    {"_Z20RpGeometryStreamReadP8RwStream",
     reinterpret_cast<void*>(&rec_GeomStreamRead), kM_clump},
    {"_Z17RpGeometryDestroyP10RpGeometry",
     reinterpret_cast<void*>(&rec_GeomDestroy), kM_clump},
    {"_Z14RpClumpDestroyP7RpClump",
     reinterpret_cast<void*>(&rec_ClumpDestroy), kM_clump},
    {"_Z16RpClumpAddAtomicP7RpClumpP8RpAtomic",
     reinterpret_cast<void*>(&rec_ClumpAddAtomic), kM_clump},
    {"_Z14RpAtomicCreatev",
     reinterpret_cast<void*>(&rec_AtomicCreate), kM_clump},
    {"_Z15RpAtomicDestroyP8RpAtomic",
     reinterpret_cast<void*>(&rec_AtomicDestroy), kM_clump},
    {"_Z16RpAtomicSetFrameP8RpAtomicP7RwFrame",
     reinterpret_cast<void*>(&rec_AtomicSetFrame), kM_clump},
    {"_Z19RpAtomicSetGeometryP8RpAtomicP10RpGeometryj",
     reinterpret_cast<void*>(&rec_AtomicSetGeometry), kM_clump},
    {"_ZN8CFileMgr8OpenFileEPKcS1_",
     reinterpret_cast<void*>(&rec_FileOpen), kM_furn},
    {"_ZN8CFileMgr9CloseFileEy",
     reinterpret_cast<void*>(&rec_FileClose), kM_furn},
    {"_ZN11CFileLoader8LoadLineEy",
     reinterpret_cast<void*>(&rec_LoadLine), kM_furn},
    {"_ZN10CModelInfo12GetModelInfoEPKcPi",
     reinterpret_cast<void*>(&rec_GetModelInfo), kM_furn},
    {"_ZN16FurnitureGroup_c11AddSubGroupEiiiiihhh",
     reinterpret_cast<void*>(&rec_AddSubGroup), kM_furn},
    {"_ZN19FurnitureSubGroup_c12AddFurnitureEtshhh",
     reinterpret_cast<void*>(&rec_AddFurniture), kM_furn},
    {"_ZN9CRenderer16RenderOneNonRoadEP7CEntity",
     reinterpret_cast<void*>(&rec_RenderOneNonRoad), kM_rent},
    {"_Z23emu_EnableAlphaModulatef",
     reinterpret_cast<void*>(&rec_EnableAlpha), kM_rent},
    {"_Z24emu_DisableAlphaModulatev",
     reinterpret_cast<void*>(&rec_DisableAlpha), kM_rent},
    {"_Z27AtomicDefaultRenderCallBackP8RpAtomic",
     reinterpret_cast<void*>(&rec_AtomicDefault), kM_rent},
    {"_Z20RpClumpForAllAtomicsP7RpClumpPFP8RpAtomicS2_PvES3_",
     reinterpret_cast<void*>(&rec_ClumpForAll), kM_rent},
    {"_Z17_rwpathisabsolutePKc",
     reinterpret_cast<void*>(&rec_PathAbsolute), kM_image},
    {"_Z8_rwerroriz", reinterpret_cast<void*>(&rec_RwError),
     kM_image | kM_charset},
    {"_Z10RwErrorSetP7RwError",
     reinterpret_cast<void*>(&rec_RwErrorSet),
     kM_image | kM_charset},
    {"_Z22_rtCharsetAtariFontGetP13RtCharsetDescPi",
     reinterpret_cast<void*>(&rec_FontGet), kM_charset},
    {"_Z20RwIm2DGetNearScreenZv",
     reinterpret_cast<void*>(&rec_NearZ), kM_charset},
    {"_Z16RwRenderStateGet13RwRenderStatePv",
     reinterpret_cast<void*>(&rec_RenderStateGet), kM_charset},
    {"_Z28RwIm2DRenderIndexedPrimitive15RwPrimitiveTypeP14RwOpenGLVertexiPti",
     reinterpret_cast<void*>(&rec_Im2DRenderIndexed), kM_charset},
    {"_ZN12CPointLights8AddLightEh7CVectorS0_ffffhbP7CEntity",
     reinterpret_cast<void*>(&rec_AddLight), kM_fire},
    {"_ZN6CWorld18ProcessLineOfSightERK7CVectorS2_R9CColPointRP7CEntitybbbbbbbb",
     reinterpret_cast<void*>(&rec_LineOfSight), kM_fire},
    {"_ZN13CBulletTraces8AddTraceEP7CVectorS1_fjh",
     reinterpret_cast<void*>(&rec_AddTrace), kM_fire},
    {"_ZN11CWaterLevel13GetWaterLevelEfffPfbP7CVector",
     reinterpret_cast<void*>(&rec_GetWaterLevel), kM_fire},
    {"_ZN12CAudioEngine15ReportBulletHitEP7CEntityhR7CVectorf",
     reinterpret_cast<void*>(&rec_ReportBulletHit), kM_fire},
    {"_ZN8CVehicle13InflictDamageEP7CEntity11eWeaponTypef7CVector",
     reinterpret_cast<void*>(&rec_InflictDamage), kM_fire},
    {"_ZN4CPed17GetLocalDirectionERK9CVector2D",
     reinterpret_cast<void*>(&rec_LocalDirection), kM_fire},
    {"_ZN12CAnimManager12AddAnimationEP7RpClump12AssocGroupId11AnimationId",
     reinterpret_cast<void*>(&rec_AddAnimation), kM_fire},
    {"_ZN7CWeapon19GenerateDamageEventEP4CPedP7CEntity11eWeaponTypei14ePedPieceTypesi",
     reinterpret_cast<void*>(&rec_GenerateDamage), kM_fire},
};

using BulletFn = void (*)();
using LightsFn = void (*)(void*);
using ClumpFn = void* (*)(void*);
using Read1Fn = bool (*)(void*);
using FurnFn = void (*)(void*);
using RentFn = void (*)(void*, float);
using ImageFn = char* (*)(const char*, int32_t,
                          char* (*)(char*, void*), void*);
using CharsetFn = void* (*)(void*, const char*, int32_t, int32_t);
using FireFn = void (*)(Vec3*, Vec3*, int32_t);
struct Fns {
    BulletFn bullet[2];
    LightsFn lights[2];
    ClumpFn clump[2];
    Read1Fn read1[2];
    FurnFn furn[2];
    RentFn rent[2];
    ImageFn image[2];
    CharsetFn charset[2];
    FireFn fire[2];
};

bool setup(dt::Ctx& c, Sides& s, Fns& f, uint32_t want) {
    if (!c.pair("_ZN13CBulletTraces6RenderEv", f.bullet[0],
                f.bullet[1]) ||
        !c.pair("_Z28SetLightsWithTimeOfDayColourP7RpWorld",
                f.lights[0], f.lights[1]) ||
        !c.pair("_Z21RpClumpGtaStreamRead2P8RwStream", f.clump[0],
                f.clump[1]) ||
        !c.pair("_Z21RpClumpGtaStreamRead1P8RwStream", f.read1[0],
                f.read1[1]) ||
        !c.pair("_ZN18FurnitureManager_c13LoadFurnitureEv",
                f.furn[0], f.furn[1]) ||
        !c.pair("_ZN18CVisibilityPlugins12RenderEntityEPvf",
                f.rent[0], f.rent[1]) ||
        !c.pair("_ZL24ImagePathForAllFullNamesPKciPFPcS1_PvES2_",
                f.image[0], f.image[1]) ||
        !c.pair("_Z14RtCharsetPrintP8RwRasterPKcii", f.charset[0],
                f.charset[1]) ||
        !c.pair("_Z22FireOneInstantHitRoundP7CVectorS0_i",
                f.fire[0], f.fire[1]))
        return false;
    void* cbO = nullptr;
    void* cbR = nullptr;
    if (!c.pair("_ZN18CVisibilityPlugins23RenderAtomicWithAlphaCBEP8RpAtomicPv",
                cbO, cbR))
        return false;
    g_cbAddr[0] = cbO;
    g_cbAddr[1] = cbR;
    bool ok = true;
    auto patchSlots = [&](int side, const std::string& name,
                          void* value, bool& found) {
        void* anchor = reinterpret_cast<void*>(f.bullet[side]);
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
                    (std::string("w81 slot GOT ") +
                     (side ? "rev " : "orig ") + sink.name)
                        .c_str());
            if (!found) ok = false;
        }
        struct Global {
            const char* name;
            const char* alt;
            void* value;
            uint32_t mask;
        };
        Fixture& F = g_fix[side];
        const Global globals[] = {
            {"_ZN13CBulletTraces7aTracesE", nullptr,
             (void*)F.traces, kM_bullet},
            {"TheCamera", nullptr, (void*)F.camera,
             kM_bullet | kM_rent},
            {"_ZN6CTimer22m_snTimeInMillisecondsE", nullptr,
             (void*)&F.timerMs, kM_bullet},
            {"pAmbient", "_Z8pAmbient", (void*)&F.pAmbientPtr,
             kM_lights},
            {"pDirect", "_Z7pDirect", (void*)&F.pDirectPtr,
             kM_lights},
            {"AmbientLightColourForFrame",
             "_Z26AmbientLightColourForFrame", (void*)F.ambFrame,
             kM_lights},
            {"AmbientLightColourForFrame_PedsCarsAndObjects",
             "_Z45AmbientLightColourForFrame_PedsCarsAndObjects",
             (void*)F.ambPeds, kM_lights},
            {"DirectionalLightColourForFrame",
             "_Z30DirectionalLightColourForFrame",
             (void*)F.dirFrame, kM_lights},
            {"DirectionalLightColourFromDay",
             "_Z29DirectionalLightColourFromDay", (void*)F.dirDay,
             kM_lights},
            {"_ZN10CTimeCycle16m_CurrentColoursE", nullptr,
             (void*)F.colours, kM_lights},
            {"_ZN10CTimeCycle19m_vecDirnLightToSunE", nullptr,
             (void*)&F.sun, kM_lights},
            {"_ZN8CCoronas10LightsMultE", nullptr,
             (void*)&F.lightsMult, kM_lights},
            {"_ZN8CWeather14LightningFlashE", nullptr,
             (void*)&F.lightning, kM_lights},
            {"_ZN10CModelInfo16ms_modelInfoPtrsE", nullptr,
             (void*)F.modelPtrs, kM_rent},
            {"_ZN5CGame8currAreaE", nullptr, (void*)&F.currArea,
             kM_rent},
            {"FadeDistMult", "_Z12FadeDistMult",
             (void*)&F.fadeMult, kM_rent},
            {"_ZN9CRenderer16ms_fFarClipPlaneE", nullptr,
             (void*)&F.farClip, kM_rent},
            {"_ZN9CRenderer18ms_lowLodDistScaleE", nullptr,
             (void*)&F.lowScale, kM_rent},
            {"RwEngineInstance", nullptr, (void*)&F.enginePtr,
             kM_image | kM_charset},
            {"_ZL11imageModule", "_ZL11imageModule.0",
             (void*)F.imageModule, kM_image},
            {"AudioEngine", nullptr, (void*)F.audioEngine, kM_fire},
        };
        for (const Global& g : globals) {
            if (!(g.mask & want)) continue;
            bool found = false;
            if (side) {
                patchSlots(side, std::string("rev_") + g.name,
                           g.value, found);
                if (g.alt)
                    patchSlots(side, std::string("rev_") + g.alt,
                               g.value, found);
            }
            patchSlots(side, g.name, g.value, found);
            if (g.alt) patchSlots(side, g.alt, g.value, found);
            c.check(found,
                    (std::string("w81 slot GOT data ") +
                     (side ? "rev " : "orig ") + g.name)
                        .c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w81 GOT patch sink+global sisa-kecil");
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

} // namespace wave81

// ------------------------------------------------------------- cases
DT_TEST(wave81, w81_bullet_render, "_ZN13CBulletTraces6RenderEv") {
    using namespace wave81;
    Sides s;
    Fns f;
    if (!setup(c, s, f, kM_bullet)) return;
    auto setTrace = [](Fixture& F, int i, Vec3 a, Vec3 b,
                       uint8_t used, uint32_t created, uint32_t life,
                       float size, uint8_t opaque) {
        unsigned char* t = F.traces + i * 0x2C;
        wr<float>(t, 0x00, a.x);
        wr<float>(t, 0x04, a.y);
        wr<float>(t, 0x08, a.z);
        wr<float>(t, 0x0C, b.x);
        wr<float>(t, 0x10, b.y);
        wr<float>(t, 0x14, b.z);
        wr<uint8_t>(t, 0x18, used);
        wr<uint32_t>(t, 0x1C, created);
        wr<uint32_t>(t, 0x20, life);
        wr<float>(t, 0x24, size);
        wr<uint8_t>(t, 0x28, opaque);
    };
    script(c, {"RwRenderStateSet(8,1)", "RwRenderStateSet(20,2)"},
           {"RwIm3DTransform"},
           "w81 bullet tak ada trace", [&](int side) {
               f.bullet[side]();
           });
    script(c, {"RwIm3DTransform", "RwIm3DRenderIndexedPrimitive(3",
               "RwIm3DEnd"},
           {},
           "w81 bullet satu trace frac setengah", [&](int side) {
               Fixture& F = g_fix[side];
               setTrace(F, 0, {10, 0, 0}, {20, 0, 0}, 1, 9000, 2000,
                        0.02f, 100);
               f.bullet[side]();
           });
    script(c, {"RwIm3DEnd"}, {},
           "w81 bullet banyak trace byte2 kedaluwarsa",
           [&](int side) {
               Fixture& F = g_fix[side];
               setTrace(F, 0, {0, 10, 0}, {0, 20, 5}, 2, 10000, 1000,
                        0.05f, 255);
               setTrace(F, 3, {5, 5, 5}, {5, 5, 15}, 1, 0, 1000,
                        0.01f, 70);
               setTrace(F, 15, {-10, 0, 2}, {-20, 3, 2}, 1, 9500,
                        1000, 0.03f, 10);
               f.bullet[side]();
           });
    script(c, {"RwIm3DTransform"}, {"RwIm3DRenderIndexedPrimitive",
                                    "RwIm3DEnd"},
           "w81 bullet transform gagal", [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.transformPick.set({0});
               setTrace(F, 1, {10, 0, 0}, {20, 0, 0}, 1, 9000, 2000,
                        0.02f, 100);
               f.bullet[side]();
           });
    script(c, {"RwIm3DEnd"}, {},
           "w81 bullet kamera matriks degenerat", [&](int side) {
               Fixture& F = g_fix[side];
               wr<void*>(F.camera, 0x18, F.camMat);
               wr<float>(F.camMat, 0x30, 1.0f);
               wr<float>(F.camMat, 0x34, 2.0f);
               wr<float>(F.camMat, 0x38, 3.0f);
               setTrace(F, 0, {4, 2, 3}, {4, 2, 3}, 1, 10000, 500,
                        0.04f, 80);
               f.bullet[side]();
           });
}

DT_TEST(wave81, w81_set_lights,
        "_Z28SetLightsWithTimeOfDayColourP7RpWorld") {
    using namespace wave81;
    Sides s;
    Fns f;
    if (!setup(c, s, f, kM_lights)) return;
    auto run = [&](int side) {
        Fixture& F = g_fix[side];
        f.lights[side](F.other);
        out("state amb=" + cnum(F.ambFrame) +
            " peds=" + cnum(F.ambPeds) +
            " dir=" + cnum(F.dirFrame) +
            " day=" + cnum(F.dirDay) +
            " isMain=" + unum(rd<uint8_t>(F.lightDir, 0x62)));
    };
    auto ambient = []() {
        for (int i = 0; i < 6; ++i)
            g_pre.ambient[i].v = {0.1f * (i + 1)};
    };
    script(c, {"RpLightSetColor(LIGHTDIR", "RwFrameTransform"},
           {"GetAmbient"},
           "w81 lights ambient null", [&](int side) {
               g_fix[side].pAmbientPtr = nullptr;
               run(side);
           });
    script(c, {"RpLightSetColor(LIGHTAMB", "state amb="}, {},
           "w81 lights keduanya tanpa petir", [&](int side) {
               ambient();
               run(side);
           });
    script(c, {"state amb=(1.0000,1.0000,1.0000,0.7500)"}, {},
           "w81 lights petir", [&](int side) {
               ambient();
               g_fix[side].lightning = 1;
               run(side);
           });
    script(c, {"RwFrameTransform"}, {},
           "w81 lights sun aksis x", [&](int side) {
               ambient();
               g_fix[side].sun = {1.0f, 0.0f, 0.0f};
               g_fix[side].lightsMult = 0.5f;
               wr<uint16_t>(g_fix[side].colours, 0x24, 0);
               wr<float>(g_fix[side].colours, 0xA4, 1.0f);
               run(side);
           });
    script(c, {"CrossProduct"}, {},
           "w81 lights sun nol", [&](int side) {
               ambient();
               g_fix[side].sun = {0.0f, 0.0f, 0.0f};
               run(side);
           });
}

DT_TEST(wave81, w81_clump_read2, "_Z21RpClumpGtaStreamRead2P8RwStream") {
    using namespace wave81;
    Sides s;
    Fns f;
    if (!setup(c, s, f, kM_clump)) return;
    auto chunk12 = [](int32_t a, int32_t b, int32_t d) {
        std::string s(12, '\0');
        std::memcpy(&s[0], &a, 4);
        std::memcpy(&s[4], &b, 4);
        std::memcpy(&s[8], &d, 4);
        return s;
    };
    auto chunk4 = [](int32_t a) {
        std::string s(4, '\0');
        std::memcpy(&s[0], &a, 4);
        return s;
    };
    // Seeder Read1: header numAtomics, frame list, geom list.
    auto seed = [&](int side, int32_t numAtomics, int32_t numGeoms) {
        Fixture& F = g_fix[side];
        bool ok = f.read1[side](F.streamObj);
        out(std::string("seedRead1 atomics=") + num(numAtomics) +
            " geoms=" + num(numGeoms) + "->" + num(ok ? 1 : 0));
    };
    auto run2 = [&](int side) {
        Fixture& F = g_fix[side];
        void* r = f.clump[side](F.streamObj);
        out("read2->" + tagPtr(r) + " parent=" +
            tagPtr(rd<void*>(F.clumpObj, 0x08)));
    };
    script(c, {"seedRead1", "RpClumpAddAtomic", "read2->CLUMP"},
           {},
           "w81 clump sukses 4 geom 2 atomic", [&](int side) {
               g_pre.findChunk.set({1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1});
               g_pre.chunks = {chunk12(2, 0, 0), chunk4(4),
                               chunk12(1, 3, 0x1AB),
                               chunk12(0, 0, 0x7F)};
               g_pre.geomPick.set({1, 2, 3, 4});
               g_pre.atomicPick.set({1, 2});
               seed(side, 2, 4);
               wr<uint32_t>(g_fix[side].streamObj, 0x10, 900);
               run2(side);
           });
    script(c, {"RpClumpCreate()->null", "read2->CLUMP"}, {},
           "w81 clump create null statik utuh", [&](int side) {
               g_pre.findChunk.set({1, 1, 1, 1, 1, 1, 1, 1});
               g_pre.chunks = {chunk12(1, 0, 0), chunk4(2),
                               chunk12(0, 1, 3)};
               g_pre.geomPick.set({1, 2});
               g_pre.atomicPick.set({1});
               g_pre.clumpPick.set({0, 1});
               seed(side, 1, 2);
               run2(side);
               run2(side);
           });
    script(c, {"RpGeometryDestroy", "read2->null"}, {},
           "w81 clump geom gagal cleanup", [&](int side) {
               // Read1: 4 find; Read2: geom3 ok, geom4 find gagal.
               g_pre.findChunk.set({1, 1, 1, 1, 1, 1, 1, 0});
               g_pre.chunks = {chunk12(1, 0, 0), chunk4(4)};
               g_pre.geomPick.set({1, 2, 3});
               seed(side, 1, 4);
               run2(side);
           });
    script(c, {"read2->null"}, {"RpClumpAddAtomic"},
           "w81 clump chunk atomic hilang", [&](int side) {
               g_pre.findChunk.set({1, 1, 1, 1, 1, 1, 0});
               g_pre.chunks = {chunk12(1, 0, 0), chunk4(2)};
               g_pre.geomPick.set({1, 2});
               seed(side, 1, 2);
               run2(side);
           });
    script(c, {"RpAtomicSetGeometry", "read2->CLUMP"},
           {"RpAtomicSetFrame"},
           "w81 clump geom kosong inline frame nol", [&](int side) {
               g_pre.frameNum = 0;
               g_pre.findChunk.set({1, 1, 1, 1, 1, 1, 1});
               g_pre.chunks = {chunk12(1, 0, 0), chunk4(0),
                               chunk12(0, 0, 9)};
               g_pre.geomPick.set({5});
               g_pre.atomicPick.set({3});
               seed(side, 1, 0);
               wr<uint32_t>(g_fix[side].streamObj, 0x10, 1100);
               run2(side);
           });
}

DT_TEST(wave81, w81_load_furniture,
        "_ZN18FurnitureManager_c13LoadFurnitureEv") {
    using namespace wave81;
    Sides s;
    Fns f;
    if (!setup(c, s, f, kM_furn)) return;
    auto run = [&](int side) {
        f.furn[side](g_fix[side].manager);
        out("loadFurniture selesai");
    };
    script(c, {"CFileMgr::CloseFile(777)"}, {"AddSubGroup"},
           "w81 furniture file kosong", [&](int side) {
               run(side);
           });
    script(c, {"loadFurniture selesai"}, {"AddSubGroup",
                                            "AddFurniture"},
           "w81 furniture komentar token asing", [&](int side) {
               g_pre.lines = {"# komentar", "", "ANEH: xyz",
                              "GROUP: TIDAKADA", "GROUP: IT_SHOP"};
               run(side);
           });
    script(c, {"FurnitureGroup_c::AddSubGroup(MANAGER,0,1,2,3,4,6,7,5)"},
           {},
           "w81 furniture subgroup shuffle", [&](int side) {
               g_pre.lines = {"GROUP: IT_SHOP",
                              "SUBGROUP: SHOP_UNIT1_L 1 2 3 4 5 6 7"};
               run(side);
           });
    script(c, {"CModelInfo::GetModelInfo(meja"}, {"AddFurniture"},
           "w81 furniture item model tak dikenal", [&](int side) {
               g_pre.modelPick.set({0});
               g_pre.lines = {"GROUP: IT_SHOP",
                              "SUBGROUP: SHOP_UNIT1_L 0 0 0 0 0 0 0",
                              "ITEM: meja 10 2 3 4"};
               run(side);
           });
    script(c, {"AddFurniture(SUBGROUPS", "AddFurniture(SUBGROUPS+0x38"},
           {"SUBGROUPS+0x70"},
           "w81 furniture item subgroup duplikat", [&](int side) {
               g_pre.lines = {"GROUP: IT_SHOP",
                              "SUBGROUP: SHOP_UNIT1_L 0 0 0 0 0 0 0",
                              "ITEM: kursi 10 2 3 4",
                              "GROUP: IT_MISC",
                              "SUBGROUP: MISC_PLANTS 0 0 0 0 0 0 0",
                              "ITEM: pot 11 1 1 2"};
               run(side);
           });
    script(c, {"AddSubGroup(MANAGER+0x18,-1"}, {},
           "w81 furniture subgroup tak dikenal", [&](int side) {
               g_pre.lines = {"GROUP: IT_OFFICE",
                              "SUBGROUP: ANEH 1 1 1 1 1 1 1",
                              "ITEM: meja 7 1 2 3"};
               run(side);
           });
}

DT_TEST(wave81, w81_render_entity,
        "_ZN18CVisibilityPlugins12RenderEntityEPvf") {
    using namespace wave81;
    Sides s;
    Fns f;
    if (!setup(c, s, f, kM_rent)) return;
    auto run = [&](int side, float dist) {
        Fixture& F = g_fix[side];
        f.rent[side](F.entity, dist);
        char buf[16];
        std::snprintf(buf, sizeof buf, "0x%x",
                      rd<uint32_t>(F.entity, 0x28));
        out(std::string("renderEntity dist=") + fnum(dist) +
            " flags=" + buf);
    };
    auto fade = [](Fixture& F, uint32_t extra) {
        wr<uint32_t>(F.entity, 0x28, (1u << 15) | extra);
    };
    script(c, {"renderEntity"}, {"RwRenderStateSet"},
           "w81 rent rwObject null", [&](int side) {
               wr<void*>(g_fix[side].entity, 0x20, nullptr);
               run(side, 10.0f);
           });
    script(c, {"RwRenderStateSet(30,100)",
               "CRenderer::RenderOneNonRoad"},
           {"SetupLighting"},
           "w81 rent non-fade outdoor", [&](int side) {
               run(side, 10.0f);
           });
    script(c, {"RwRenderStateSet(8,null)",
               "RwRenderStateSet(30,null)", "RwRenderStateSet(8,1)"},
           {},
           "w81 rent non-fade flag bit3 indoor", [&](int side) {
               wr<uint16_t>(g_fix[side].modelInfo, 0x2C, 0x8);
               g_fix[side].currArea = 3;
               run(side, 10.0f);
           });
    script(c, {"vtable SetupLighting", "emu_EnableAlphaModulate",
               "AtomicDefaultRenderCallBack",
               "vtable RemoveLighting"},
           {},
           "w81 rent fade atomic", [&](int side) {
               fade(g_fix[side], 0);
               wr<uint16_t>(g_fix[side].modelInfo, 0x2C, 0x4);
               run(side, 50.0f);
           });
    script(c, {"RpClumpForAllAtomics(RWOBJ,ALPHACB",
               "emu_EnableAlphaModulate"},
           {},
           "w81 rent fade clump callback tipe5", [&](int side) {
               fade(g_fix[side], 0);
               wr<uint8_t>(g_fix[side].rwObj, 0x00, 2);
               g_pre.forAllType.set({5});
               run(side, 50.0f);
           });
    script(c, {"RpClumpForAllAtomics"}, {"emu_EnableAlphaModulate"},
           "w81 rent fade clump callback tipe0", [&](int side) {
               fade(g_fix[side], 0);
               wr<uint8_t>(g_fix[side].rwObj, 0x00, 2);
               g_pre.forAllType.set({0});
               run(side, 50.0f);
           });
    script(c, {"emu_EnableAlphaModulate(-"},
           {"RwRenderStateSet(20"},
           "w81 rent fade backface alpha negatif", [&](int side) {
               fade(g_fix[side], 1u << 27);
               g_pre.lightingPick.set({0});
               run(side, 500.0f);
           });
    script(c, {"emu_EnableAlphaModulate"}, {},
           "w81 rent fade BIG building pLod", [&](int side) {
               fade(g_fix[side], 1u << 8);
               wr<float>(g_fix[side].modelInfo, 0x38, 300.0f);
               run(side, 100.0f);
               wr<void*>(g_fix[side].entity, 0x50, g_fix[side].other);
               run(side, 100.0f);
           });
}

DT_TEST(wave81, w81_image_path,
        "_ZL24ImagePathForAllFullNamesPKciPFPcS1_PvES2_") {
    using namespace wave81;
    Sides s;
    Fns f;
    if (!setup(c, s, f, kM_image)) return;
    auto run = [&](int side, const char* name, int32_t extra) {
        Fixture& F = g_fix[side];
        char* r = f.image[side](name, extra, &rec_ImageCb, F.other);
        out(std::string("imagePath(") + name + "," + num(extra) +
            ")->" + tagPtr(r) +
            " scratchSize=" +
            num(rd<int32_t>(F.engine + 0x300, 0x220)) +
            " scratch=" +
            tagPtr(rd<void*>(F.engine + 0x300, 0x218)));
    };
    script(c, {"imageCb(\"a.png\""}, {"data/a.png"},
           "w81 image absolut", [&](int side) {
               g_pre.pathAbsolute.set({1});
               g_pre.cbPick.set({1});
               run(side, "a.png", 5);
           });
    script(c, {"imageCb(\"b.png\""}, {},
           "w81 image path null", [&](int side) {
               wr<void*>(g_fix[side].engine + 0x300, 0x08, nullptr);
               g_pre.cbPick.set({0});
               run(side, "b.png", 5);
           });
    script(c, {"imageCb(\"c.png\""}, {"_rwpathisabsolute"},
           "w81 image path kosong", [&](int side) {
               std::snprintf(g_fix[side].pathBuf,
                             sizeof g_fix[side].pathBuf, "%s", "");
               g_pre.cbPick.set({2});
               run(side, "c.png", 0);
           });
    script(c, {"imageCb(\"data/d.png\"", "imageCb(\"tex/d.png\""},
           {},
           "w81 image multi segmen berhenti", [&](int side) {
               g_pre.cbPick.set({1, 0});
               run(side, "d.png", 5);
           });
    script(c, {"imagePath(e.png"}, {"imageCb(\"tex/e.png\""},
           "w81 image callback berhenti awal", [&](int side) {
               g_pre.cbPick.set({0});
               run(side, "e.png", 5);
           });
    script(c, {"imagePath(f.png"}, {},
           "w81 image separator ekor", [&](int side) {
               std::snprintf(g_fix[side].pathBuf,
                             sizeof g_fix[side].pathBuf, "%s",
                             "data/;");
               g_pre.cbPick.set({1});
               run(side, "f.png", 5);
           });
    script(c, {"engine realloc", "imageCb(\"data/g.png\""}, {},
           "w81 image scratch realloc", [&](int side) {
               Fixture& F = g_fix[side];
               wr<void*>(F.engine + 0x300, 0x218, F.other);
               wr<int32_t>(F.engine + 0x300, 0x220, 4);
               g_pre.cbPick.set({0});
               run(side, "g.png", 20);
           });
    script(c, {"_rwerror", "RwErrorSet", "imagePath(h.png,5)->null"},
           {"imageCb"},
           "w81 image malloc gagal", [&](int side) {
               g_pre.engineAllocFail.set({1});
               run(side, "h.png", 5);
           });
    script(c, {"imageCb(\"data/i.png\""}, {"engine malloc",
                                            "engine realloc"},
           "w81 image scratch cukup", [&](int side) {
               Fixture& F = g_fix[side];
               wr<void*>(F.engine + 0x300, 0x218, F.engineArena);
               wr<int32_t>(F.engine + 0x300, 0x220, 1000);
               g_pre.cbPick.set({0});
               run(side, "i.png", 5);
           });
}

DT_TEST(wave81, w81_charset_print, "_Z14RtCharsetPrintP8RwRasterPKcii") {
    using namespace wave81;
    Sides s;
    Fns f;
    if (!setup(c, s, f, kM_charset)) return;
    auto run = [&](int side, const char* str, int32_t x, int32_t y) {
        Fixture& F = g_fix[side];
        void* r = f.charset[side](F.charset, str, x, y);
        out(std::string("charsetPrint(\"") + str + "\"," + num(x) +
            "," + num(y) + ")->" + tagPtr(r));
    };
    script(c, {"charsetPrint(\"\",0,0)->CHARSET"},
           {"engine malloc", "rtCharsetAtariFontGet"},
           "w81 charset kosong", [&](int side) {
               run(side, "", 0, 0);
           });
    script(c, {"RwIm2DRenderIndexedPrimitive(3",
               "charsetPrint(\"AB\",10,5)->CHARSET"},
           {},
           "w81 charset dua glyph", [&](int side) {
               run(side, "AB", 10, 5);
           });
    script(c, {"charsetPrint(\" A\",0,0)->CHARSET"}, {},
           "w81 charset spasi digambar", [&](int side) {
               run(side, " A", 0, 0);
           });
    script(c, {"charsetPrint(\"AB\",-100,0)->null"},
           {"RwIm2DRenderIndexedPrimitive"},
           "w81 charset kliping drawn nol", [&](int side) {
               run(side, "AB", -100, 0);
               run(side, "AB", 0, 100);
           });
    script(c, {"RwIm2DRenderIndexedPrimitive"}, {},
           "w81 charset kliping kanan bawah", [&](int side) {
               run(side, "ABC", 92, 40);
           });
    script(c, {"_rwerror", "charsetPrint(\"AB\",0,0)->null"},
           {"RwIm2DRenderIndexedPrimitive"},
           "w81 charset malloc gagal pertama", [&](int side) {
               g_pre.engineAllocFail.set({1, 0});
               run(side, "AB", 0, 0);
           });
    script(c, {"engine free", "_rwerror",
               "charsetPrint(\"AB\",0,0)->null"},
           {},
           "w81 charset malloc gagal kedua", [&](int side) {
               g_pre.engineAllocFail.set({0, 1});
               run(side, "AB", 0, 0);
           });
    script(c, {"RwIm2DRenderIndexedPrimitive"}, {},
           "w81 charset char bawah spasi", [&](int side) {
               run(side, "\x01Z", 0, 0);
           });
}

DT_TEST(wave81, w81_fire_round, "_Z22FireOneInstantHitRoundP7CVectorS0_i") {
    using namespace wave81;
    Sides s;
    Fns f;
    if (!setup(c, s, f, kM_fire)) return;
    auto run = [&](int side, int32_t damage) {
        Fixture& F = g_fix[side];
        f.fire[side](&F.start, &F.end, damage);
        out("fireRound damage=" + num(damage));
    };
    script(c, {"CWaterLevel::GetWaterLevel",
               "CAudioEngine::ReportBulletHit(AUDIOENG,null,39"},
           {"InflictDamage", "GenerateDamageEvent"},
           "w81 fire tanpa entity air kena", [&](int side) {
               g_pre.waterResult.set({1});
               run(side, 30);
           });
    script(c, {"fireRound"}, {"ReportBulletHit"},
           "w81 fire tanpa entity air meleset", [&](int side) {
               g_pre.waterResult.set({0});
               run(side, 30);
           });
    script(c, {"CVehicle::InflictDamage(FIREENT,null,28",
               "ReportBulletHit(AUDIOENG,FIREENT,44"},
           {},
           "w81 fire kendaraan dot negatif", [&](int side) {
               wr<uint8_t>(g_fix[side].fireEntity, 0x5A, 2);
               g_pre.losPick.set({1});
               run(side, 25);
           });
    script(c, {"InflictDamage"}, {"ReportBulletHit"},
           "w81 fire kendaraan dot positif", [&](int side) {
               wr<uint8_t>(g_fix[side].fireEntity, 0x5A, 2);
               g_pre.losPick.set({1});
               g_pre.colNormal = {1.0f, 0.0f, 0.0f};
               run(side, 25);
           });
    script(c, {"CPed::GetLocalDirection",
               "CAnimManager::AddAnimation(RWOBJ,31,0)",
               "CWeapon::GenerateDamageEvent(FIREENT,null,52"},
           {},
           "w81 fire ped hidup transform", [&](int side) {
               wr<uint8_t>(g_fix[side].fireEntity, 0x5A, 3);
               g_pre.losPick.set({1});
               g_pre.localDir.set({3});
               run(side, 40);
           });
    script(c, {"GenerateDamageEvent"}, {},
           "w81 fire ped hidup matriks", [&](int side) {
               Fixture& F = g_fix[side];
               wr<uint8_t>(F.fireEntity, 0x5A, 3);
               wr<void*>(F.fireEntity, 0x18, F.fireMat);
               wr<float>(F.fireMat, 0x30, -2.0f);
               wr<float>(F.fireMat, 0x34, 5.0f);
               g_pre.losPick.set({1});
               g_pre.localDir.set({0});
               run(side, 40);
           });
    script(c, {"fireRound"},
           {"GetLocalDirection", "GenerateDamageEvent"},
           "w81 fire ped mati", [&](int side) {
               wr<uint8_t>(g_fix[side].fireEntity, 0x5A, 3);
               wr<int32_t>(g_fix[side].fireEntity, 0x54C, 54);
               g_pre.losPick.set({1});
               run(side, 40);
           });
    script(c, {"ReportBulletHit"}, {"InflictDamage",
                                     "GenerateDamageEvent"},
           "w81 fire tipe lain normal NaN", [&](int side) {
               wr<uint8_t>(g_fix[side].fireEntity, 0x5A, 1);
               g_pre.losPick.set({1});
               float nan = std::nanf("");
               g_pre.colNormal = {nan, 0.0f, 0.0f};
               run(side, 10);
           });
}
