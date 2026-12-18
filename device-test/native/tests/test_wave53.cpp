// Differential A/B wave 53: upgrade parsial gelombang 23 --
// cluster CObject kecil (10 simbol, 1.508 byte:
// LockDoor/TryToExplode/GetLightingFromCollisionBelow/
// DeleteAllTempObjects/DeleteAllMissionObjects/
// DeleteAllTempObjectsInArea/Teleport/Render/
// GrabObjectToCarryWithRope/TryToFreeUpTempObjects).
// HEAD bd9f098 (wave52), verified 12.636/18.265.
//
// Asal parsial: proposals/saveloadetc/04-entity-cobject-a.md
// + 05-entity-cobject-b.md memberi cluster ini parsial
// (pool + CWorld::Remove/Add sector-list hidup, D0 virtual
// atas slot pool, ResetDoorAngle jalur door-physics,
// Explode -> AddExplosion/rand/ObjectDamage/FX, rope
// release + RegisterReference + FindPickUpHeight, render
// remap/vehicle-colour). Alasan itu gugur dengan perekam
// GOT pola wave37-52: 21 sink diganti perekam preset/queue
// lewat slot GOT di kedua DSO (slot rev "rev_<mangled>",
// fallback nama polos, keduanya dipatch bila dua-duanya
// ada; semua slot bernama sama dipatch), dan 5 global data
// dialihkan lewat slot GOT-nya ke storage fabrikasi per
// sisi (CPools::ms_pObjectPool, CRopes::aRopes,
// CModelInfo::ms_modelInfoPtrs,
// CVehicleModelInfo::ms_pRemapTexture, g_fxMan). Setup per
// case hanya mematch sink/global mask case itu, jadi slot
// yang hilang hanya menggagalkan case terkait. Tidak ada
// pool/world/rope/render hidup: semua yang disentuh badan
// adalah log perekam + storage fabrikasi (objek 0x220,
// pool 8 slot stride 0x220 + byteMap, matriks, RwObject/
// frame, physical/owner, 2 record rope stride 0x340).
// Panggilan self antar-TU (ResetDoorAngle dari LockDoor,
// Explode + ObjectDamage dari TryToExplode) TIDAK dipatch:
// badan aslinya jalan di kedua sisi di atas sink perekam
// yang sama; ketiganya TIDAK diklaim file ini
// (ResetDoorAngle sudah diklaim wave18; Explode/
// ObjectDamage tetap reversed, ObjectDamage hanya
// teramati lewat gate bUsesCollision=0 di jalur
// collision-effect 200). SetIsStatic + deleting-dtor
// lewat vtable fabrikasi (slot 5 / slot 1): perekam D0
// mencatat slot dan menandai byteMap pool bebas (efek
// operator delete; badan dtor sendiri bukan klaim file
// ini dan tidak dijalankan). Semantik perekam yang
// memutasi dinyatakan eksplisit: ProcessVerticalLine
// menulis byte lighting preset di colPoint+0x25 dan
// entity preset, FindPlayerPed/FindRope/FindPickUpHeight/
// IsVisible/Multiply3x3/operator*/CreateFxSystem preset
// queue, srand disinkronkan harness sebelum tiap sisi
// agar rand() Explode identik. Perilaku di seberang sink
// bukan badan fungsi-fungsi ini dan tidak diklaim;
// model-check hadir+absen per skrip memastikan kedua sisi
// yang sama-sama no-op/gagal seeding tidak lulus
// diam-diam. Return TryToFreeUpTempObjects TIDAK
// dibandingkan: disasm asli tidak meninggalkan nilai
// bermakna (BELUM TERBUKTI, catatan source + proposal 05);
// klaim bertumpu pada log sink + state pool.
//
// Ditolak: seluruh daftar hindari wave39-52 tetap:
// CCheat, NVEvent, RwIm2D/CFont, jpeg, deflate,
// png_image, mpg123, OpenAL, NvAPK, RQ, CdStream,
// EmuRenderTarget/barstate, OAL, InteriorShop/BreakObject/
// clouds/fluff, Rs*, baintogl, ImplShader, RQES2, CGlass/
// C3dMarkers/CMirrors, im3dpipe, callback, CustomBuilding,
// RwRenderState, OpenGLLights, CShadowCamera/
// RealTimeShadow, TextureDatabaseRuntime, PlantMgr/
// PostEffects/WaterLevel, Grass, CarPlate, CFileLoader,
// CAEAudioHardware, p2core, ProcObjects, MP3Bank,
// AEStream, ColStore/IplStore, Shopping, D0, CRope,
// CCollision, CAEPedSpeech, Interior_c/InteriorGroup_c,
// CPlayerInfo, Fire/Projectile/Coronas/InteriorOffice,
// Events/Main/Entity/Renderer/World/Vehicle callback,
// HandObject/PedModelInfo/ClumpLoad/Roadsign/skeleton/
// MobileMenu, nested Init file-parse CHud/handling/
// pedStats/anim/weapon (sebagian hanya sink perekam
// bernama di sini: CWorld::Remove/Add/ProcessVerticalLine,
// CRopes::FindRope/FindPickUpHeight, CRope::
// ReleasePickedUpObject, CVehicleModelInfo::
// SetVehicleColour/SetEditableMaterialsCB).
// Pembanding termurah berikutnya dinilai ulang dari
// ledger (subset 10 simbol terkecil per class/TU):
// CCheat 80, skeleton/Rs* 256, VehicleModelInfo 540
// (callback/material), NVEvent 564, ClumpModelInfo 720
// (callback), RealTimeShadow/specialfx 888, Vehicle
// callback 948, Main 960, EmuRenderTarget/ImplShader 988,
// OAL 1.120 -- semuanya daftar hindari; CStreaming 1.168
// berisi tail-skeleton RequestSpecialChar 8 byte +
// wrapper LoadZone*/Shutdown di atas channel CdStream
// hidup (gate/skeleton, ditolak); loader file besar
// Init_overlay kandidat wave52: 8 loader terkecil
// (LoadEventIndices/LoadPedStats/LoadPedGroups/
// LoadCarGroups/ReadIniFile/LoadDefaultDecisionMaker/
// LoadMeleeData/LoadWeaponData) = 7.076 byte dengan
// tabel global file-parse per loader, jauh lebih mahal
// dari cluster ini 10/1.508 yang satu fixture pool/
// world/rope. Sisa CObject yang TIDAK diambil: ctor
// C1/C2 + Init + Create x2 (modelInfo/colStore/objectData
// + MI globals), D1/D2/D0 (daftar hindari D0),
// CreateRwObject 4 byte tail-skeleton, ProcessControl/
// ProcessControlLogic/ObjectDamage/ObjectFireDamage/
// PreRender/Explode/DoBurnEffect/ProcessSamSite/
// ProcessTrainCrossing (badan besar FX/world/render,
// gelombang berikutnya). GetRopeHeight/SetRopeHeight/
// GetObjectCarriedWithRope/ReleaseObjectCarriedWithRope/
// CanBeDeleted/CanBeTargetted/AddToControlCodeList/
// CanBeUsedToTakeCoverBehind sudah diklaim gelombang
// sebelumnya, tidak diambil ulang.
//
// Klaim file ini: 10 simbol, 10 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger +
// status-overrides.csv + seluruh native/tests/*.cpp
// dengan regex gen_includes.py saat file ini ditulis:
// sisa belum-terklaim 1.802 baris; sesudah file ini
// 1.792 baris), dipanggil literal di body case-nya pada
// cabang pembentuk badannya:
//   w53_lockdoor     CObject::LockDoor 0x53D418
//   w53_tryexplode   CObject::TryToExplode 0x53E9DC
//   w53_lighting     CObject::GetLightingFromCollisionBelow
//                    0x53DDD4
//   w53_del_temp     CObject::DeleteAllTempObjects 0x53EF7C
//   w53_del_mission  CObject::DeleteAllMissionObjects
//                    0x53F014
//   w53_del_area     CObject::DeleteAllTempObjectsInArea
//                    0x53F0B0
//   w53_teleport     CObject::Teleport 0x53EEDC
//   w53_render       CObject::Render 0x53E0F0
//   w53_grab_rope    CObject::GrabObjectToCarryWithRope
//                    0x53F24C
//   w53_try_free     CObject::TryToFreeUpTempObjects
//                    0x53C3F8
//
// Cakupan cabang:
// - LockDoor: doorPhysics mati, sudut <= -1000 (dua nilai),
//   sudut valid transform (heading + SetIsStatic + speed
//   nol + UpdateRwFrame), sudut valid matriks+RwObject
//   (SetRotateZOnly + CMatrix::UpdateRwMatrix).
// - TryExplode: bExplodes=0, sudah exploded, sukses
//   infinite-mass, effect 200 gate ObjectDamage, effect
//   lain + rand + SetIsStatic(false) + AddToMovingList,
//   nFxType=2 spawn FX sukses dan fx null.
// - Lighting: miss (lighting utuh), hit byte+entity,
//   posisi dari matriks.
// - DeleteAllTemp/Mission: filter createdBy persis
//   (3; (cb|4)==6), slot bebas byteMap dilewati, urutan
//   pool, pool kosong.
// - DeleteAllInArea: dalam/luar/batas persis radius
//   (dist2 == r2 ditolak), createdBy bukan 3, posisi
//   matriks.
// - Teleport: transform tanpa RwObject, matriks +
//   RwObject, transform + RwObject; urutan Remove ->
//   update -> Add, resetRotation diabaikan (dua nilai).
// - Render: guard bDoPreRenderButDontRender, parent -1,
//   remap+colour+editable-materials atomic, clump tanpa
//   CB, bukan-car / createdBy bukan 3 tanpa colour.
// - GrabRope: owner transform, owner matriks; release,
//   carried, RegisterReference, pick-up height, operator*
//   preset, bUsesCollision owner dibersihkan.
// - TryFree: count 0/negatif, bebas 2 dari belakang
//   dengan rescan + visible dilewati + slot bebas
//   dilewati, tanpa korban, count melebihi korban.
//
// Kalau slot GOT sink/global wajib mana pun tidak ada di
// salah satu DSO (panggilan/akses langsung / nama slot
// rev beda dari dua kandidat), setup case terkait gagal
// eksplisit: klaim tidak diturunkan ke bukti state-akhir
// saja dan simbol tetap reversed.
//
// BELUM TERBUKTI: belum di-build/dijalankan di perangkat
// (tugas worker: tulis saja, jangan build/run/commit);
// keberadaan slot GOT ke-21 sink + 5 global di kedua DSO
// dan nama slot rev-nya belum terverifikasi tanpa run.
// Integrator: regen cases.inc/ledger.inc lewat
// device-test/tools/gen_includes.py. Case yang lulus
// menaikkan tepat simbol daftarnya; tidak ada yang
// verified karena ditulis.
#define _GNU_SOURCE 1
#include "../framework.h"

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>
#include <elf.h>
#include <string>
#include <sys/mman.h>
#include <unistd.h>
#include <vector>

namespace wave53 {

// ---------------------------------------------------- outcome + fake
std::vector<std::string> g_out;
void out(const std::string& s) { g_out.push_back(s); }
std::string num(long long v) { return std::to_string(v); }
std::string hexOff(long long v) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "0x%llx", v);
    return buf;
}
std::string fbits(float f) {
    uint32_t u;
    std::memcpy(&u, &f, 4);
    char buf[32];
    std::snprintf(buf, sizeof buf, "0x%x", u);
    return buf;
}
template <typename T> T rd(const void* p, size_t off) {
    T v;
    std::memcpy(&v, static_cast<const char*>(p) + off, sizeof v);
    return v;
}
template <typename T> void wr(void* p, size_t off, T v) {
    std::memcpy(static_cast<char*>(p) + off, &v, sizeof v);
}
std::string hashBytes(const void* p, size_t n) {
    const auto* b = static_cast<const unsigned char*>(p);
    uint64_t h = 1469598103934665603ull;
    for (size_t i = 0; i < n; ++i) {
        h ^= b[i];
        h *= 1099511628211ull;
    }
    char buf[32];
    std::snprintf(buf, sizeof buf, "0x%llx", (unsigned long long)h);
    return buf;
}
struct Vec3 { float x, y, z; };
std::string vecStr(Vec3 v) {
    return "(" + fbits(v.x) + "," + fbits(v.y) + "," + fbits(v.z) + ")";
}

// Offset field (Object.h/Entity.h/Placeable.h/Matrix.h).
enum {
    kTransform = 0x08, kHeading = 0x14, kPMat = 0x18, kPRwObject = 0x20,
    kFlags = 0x28, kModelIndex = 0x32, kPhysFlags = 0x64,
    kMoveSpeed = 0x68, kTurnSpeed = 0x74, kAvgMove = 0x98, kAvgTurn = 0xA4,
    kCreatedBy = 0x1A0, kObjFlags = 0x1A4, kColEffect = 0x1A8,
    kLighting = 0x1AD, kParentModel = 0x1AE, kColours = 0x1B0,
    kOrigAngle = 0x1BC, kPObjInfo = 0x1C4, kPRemapTex = 0x1E0,
    kMatPos = 0x30,
};

struct Fixture {
    alignas(16) unsigned char obj[0x220];
    alignas(16) unsigned char poolObjs[8][0x220];
    alignas(16) unsigned char poolStruct[0x20];
    int8_t byteMap[16];
    void* poolPtr = nullptr;
    alignas(16) unsigned char mat[0x50];
    alignas(16) unsigned char ownerMat[0x50];
    alignas(16) unsigned char physMat[0x50];
    alignas(16) unsigned char rwObj[0x40];
    alignas(16) unsigned char frame[0x60];
    alignas(16) unsigned char physical[0x198];
    alignas(16) unsigned char owner[0x198];
    alignas(16) unsigned char ropes[2][0x340];
    alignas(16) unsigned char objInfo[0x50];
    alignas(16) unsigned char modelInfo[0x40];
    void* modelInfoPtrs[16];
    void* remapTex = nullptr;
    alignas(16) unsigned char texture[0x40];
    alignas(16) unsigned char player[0x40];
    alignas(16) unsigned char fxMan[0x40];
    alignas(16) unsigned char fxSys[0x40];
    alignas(16) unsigned char fxBP[0x40];
    void* vtable[24];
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
        size_t stride;
    };
    const Range ranges[] = {
        {F.obj, sizeof F.obj, "OBJ", sizeof F.obj},
        {F.poolObjs[0], sizeof F.poolObjs, "POOL", 0x220},
        {F.poolStruct, sizeof F.poolStruct, "POOLSTRUCT", sizeof F.poolStruct},
        {F.mat, sizeof F.mat, "MAT", sizeof F.mat},
        {F.ownerMat, sizeof F.ownerMat, "OWNERMAT", sizeof F.ownerMat},
        {F.physMat, sizeof F.physMat, "PHYSMAT", sizeof F.physMat},
        {F.rwObj, sizeof F.rwObj, "RWOBJ", sizeof F.rwObj},
        {F.frame, sizeof F.frame, "FRAME", sizeof F.frame},
        {F.physical, sizeof F.physical, "PHYS", sizeof F.physical},
        {F.owner, sizeof F.owner, "OWNER", sizeof F.owner},
        {F.ropes[0], sizeof F.ropes, "ROPE", 0x340},
        {F.objInfo, sizeof F.objInfo, "OBJINFO", sizeof F.objInfo},
        {F.modelInfo, sizeof F.modelInfo, "MODELINFO", sizeof F.modelInfo},
        {F.texture, sizeof F.texture, "TEXTURE", sizeof F.texture},
        {F.player, sizeof F.player, "PLAYER", sizeof F.player},
        {F.fxMan, sizeof F.fxMan, "FXMAN", sizeof F.fxMan},
        {F.fxSys, sizeof F.fxSys, "FXSYS", sizeof F.fxSys},
        {F.fxBP, sizeof F.fxBP, "FXBP", sizeof F.fxBP},
    };
    for (const Range& r : ranges) {
        if (q < r.base || q >= r.base + r.n) continue;
        size_t off = q - r.base;
        size_t idx = off / r.stride;
        size_t sub = off % r.stride;
        std::string t = r.name;
        if (r.stride != r.n) t += num((long long)idx);
        if (sub) t += "+" + hexOff((long long)sub);
        return t;
    }
    return "BADPTR";
}

// ------------------------------------------------------- preset sink
struct Queue {
    std::vector<int> v;
    size_t i = 0;
    bool armed = false;
    void set(std::vector<int> vals) { v = vals; i = 0; armed = true; }
    int next(int def, std::string& mark) {
        if (!armed) return def;
        if (i >= v.size()) { mark = ":EMPTY"; return def; }
        return v[i++];
    }
};
struct Preset {
    Queue vertHit, vertByte, vertEntity, findRope, fxMode, visible;
    std::vector<Vec3> vecQ;
    size_t vecI = 0;
    float pickHeight = 0;
    void setVec(std::vector<Vec3> vals) { vecQ = vals; vecI = 0; }
    Vec3 nextVec(std::string& mark) {
        if (vecI >= vecQ.size()) { mark = ":EMPTY"; return {0, 0, 0}; }
        return vecQ[vecI++];
    }
};
Preset g_pre;
void resetRun() { g_out.clear(); g_pre = Preset{}; }

using VoidThisFn = void (*)(void*);
using ByteThisFn = uint8_t (*)(void*);
using DeleteAllFn = void (*)();
using InAreaFn = void (*)(Vec3, float);
using TeleportFn = void (*)(void*, Vec3, uint8_t);
using GrabFn = void (*)(void*, void*);
using TryFreeFn = int32_t (*)(int32_t);
struct Fns {
    VoidThisFn lockDoor[2], lighting[2], render[2];
    ByteThisFn tryExplode[2];
    DeleteAllFn delTemp[2], delMission[2];
    InAreaFn delArea[2];
    TeleportFn teleport[2];
    GrabFn grab[2];
    TryFreeFn tryFree[2];
};
Fns* g_fns = nullptr;

// ---------------------------------------------------------- perekam
#define REC1P(fn, label) \
    void fn(void* a) { out(std::string(label) + "(" + tagPtr(a) + ")"); }
REC1P(rec_CWorld_Remove, "CWorld_Remove")
REC1P(rec_CWorld_Add, "CWorld_Add")
REC1P(rec_CEntity_Render, "CEntity_Render")
REC1P(rec_CEntity_UpdateRwFrame, "CEntity_UpdateRwFrame")
REC1P(rec_CPhysical_AddToMovingList, "CPhysical_AddToMovingList")
REC1P(rec_FxSystem_c_PlayAndKill, "FxSystem_c_PlayAndKill")
REC1P(rec_CRope_ReleasePickedUpObject, "CRope_ReleasePickedUpObject")

void rec_vslot_unexpected(void* a) {
    out("vslot_unexpected(" + tagPtr(a) + ")");
}
void rec_d0(void* a) {
    out("D0(" + tagPtr(a) + ")");
    // Semantik dinyatakan: efek operator delete = byteMap bebas.
    Fixture& F = g_fix[g_side];
    const unsigned char* q = static_cast<const unsigned char*>(a);
    if (q >= F.poolObjs[0] && q < F.poolObjs[0] + sizeof F.poolObjs) {
        size_t idx = (q - F.poolObjs[0]) / 0x220;
        F.byteMap[idx] = static_cast<int8_t>(F.byteMap[idx] | 0x80);
    }
}
void rec_setIsStatic(void* a, uint32_t b) {
    out("SetIsStatic(" + tagPtr(a) + "," + num(b & 0xff) + ")");
}
void rec_CMatrix_SetRotateZOnly(void* a, float b) {
    out("CMatrix_SetRotateZOnly(" + tagPtr(a) + "," + fbits(b) + ")");
}
void rec_CMatrix_UpdateRwMatrix(const void* a, void* b) {
    out("CMatrix_UpdateRwMatrix(" + tagPtr(a) + "," + tagPtr(b) + ")");
}
void rec_CSimpleTransform_UpdateRwMatrix(const void* a, void* b) {
    out("CSimpleTransform_UpdateRwMatrix(" + tagPtr(a) + "," + tagPtr(b) + ")");
}
void* rec_FindPlayerPed(int32_t i) {
    void* ret = g_fix[g_side].player;
    out("FindPlayerPed(" + num(i) + ")->" + tagPtr(ret));
    return ret;
}
void rec_CExplosion_AddExplosion(void* ent, void* ped, int32_t type, Vec3 pos,
                                 uint32_t a, uint32_t b, float c, uint32_t d) {
    out("CExplosion_AddExplosion(" + tagPtr(ent) + "," + tagPtr(ped) + "," +
        num(type) + "," + vecStr(pos) + "," + num(a) + "," + num(b & 0xff) +
        "," + fbits(c) + "," + num(d & 0xff) + ")");
}
Vec3 rec_Multiply3x3(const void* mat, const Vec3* vec) {
    std::string mark;
    Vec3 ret = g_pre.nextVec(mark);
    out("Multiply3x3(" + tagPtr(mat) + "," + vecStr(*vec) + ")->" +
        vecStr(ret) + mark);
    return ret;
}
Vec3 rec_operatorMul(const void* mat, const Vec3* vec) {
    std::string mark;
    Vec3 ret = g_pre.nextVec(mark);
    out("operatorMul(" + tagPtr(mat) + "," + vecStr(*vec) + ")->" +
        vecStr(ret) + mark);
    return ret;
}
void* rec_FxManager_c_CreateFxSystem(void* mgr, void* bp, const float* pos,
                                     void* mat, uint32_t a) {
    std::string mark;
    int mode = g_pre.fxMode.next(1, mark);
    void* ret = mode ? (void*)g_fix[g_side].fxSys : nullptr;
    out("FxManager_c_CreateFxSystem(" + tagPtr(mgr) + "," + tagPtr(bp) + "," +
        vecStr({pos[0], pos[1], pos[2]}) + "," + tagPtr(mat) + "," +
        num(a & 0xff) + ")->" + tagPtr(ret) + mark);
    return ret;
}
bool rec_CWorld_ProcessVerticalLine(const Vec3* pos, float depth,
                                    void* colPoint, void** entity,
                                    uint32_t b0, uint32_t b1, uint32_t b2,
                                    uint32_t b3, uint32_t b4, uint32_t b5,
                                    void* stored) {
    std::string m1, m2, m3;
    int hit = g_pre.vertHit.next(0, m1);
    int byte = g_pre.vertByte.next(0, m2);
    int ent = g_pre.vertEntity.next(0, m3);
    if (hit) {
        static_cast<unsigned char*>(colPoint)[0x25] =
            static_cast<unsigned char>(byte);
        *entity = ent ? (void*)g_fix[g_side].player : nullptr;
    }
    out("CWorld_ProcessVerticalLine(" + vecStr(*pos) + "," + fbits(depth) +
        "," + num(b0 & 0xff) + "," + num(b1 & 0xff) + "," + num(b2 & 0xff) +
        "," + num(b3 & 0xff) + "," + num(b4 & 0xff) + "," + num(b5 & 0xff) +
        "," + tagPtr(stored) + ")->" + num(hit) + m1 + m2 + m3);
    return hit != 0;
}
void rec_CVehicleModelInfo_SetVehicleColour(void* a, uint32_t c0, uint32_t c1,
                                            uint32_t c2, uint32_t c3) {
    out("CVehicleModelInfo_SetVehicleColour(" + tagPtr(a) + "," +
        num(c0 & 0xff) + "," + num(c1 & 0xff) + "," + num(c2 & 0xff) + "," +
        num(c3 & 0xff) + ")");
}
void rec_CVehicleModelInfo_SetEditableMaterialsCB(void* atomic, void* arg) {
    out("CVehicleModelInfo_SetEditableMaterialsCB(" + tagPtr(atomic) +
        ",arg=" + (arg ? "ptr" : "null") + ")");
}
int32_t rec_CRopes_FindRope(uint64_t id) {
    std::string mark;
    int v = g_pre.findRope.next(0, mark);
    out("CRopes_FindRope(" +
        tagPtr(reinterpret_cast<const void*>(id)) + ")->" + num(v) + mark);
    return v;
}
void rec_CEntity_RegisterReference(void* a, void** ref) {
    out("CEntity_RegisterReference(" + tagPtr(a) + "," +
        tagPtr(static_cast<const void*>(ref)) + ")");
}
float rec_CRopes_FindPickUpHeight(void* a) {
    out("CRopes_FindPickUpHeight(" + tagPtr(a) + ")->" +
        fbits(g_pre.pickHeight));
    return g_pre.pickHeight;
}
bool rec_CEntity_IsVisible(void* a) {
    std::string mark;
    int v = g_pre.visible.next(0, mark);
    out("CEntity_IsVisible(" + tagPtr(a) + ")->" + num(v) + mark);
    return v != 0;
}

void seedMat(unsigned char* m, float tx, float ty, float tz) {
    std::memset(m, 0, 0x50);
    wr<float>(m, 0x00, 1.0f);  // xx
    wr<float>(m, 0x14, 1.0f);  // yy
    wr<float>(m, 0x28, 1.0f);  // zz
    wr<float>(m, kMatPos, tx);
    wr<float>(m, kMatPos + 4, ty);
    wr<float>(m, kMatPos + 8, tz);
}
void seedObject(unsigned char* o, Fixture& F) {
    std::memset(o, 0x5A, 0x220);
    wr<void*>(o, 0, &F.vtable[2]);
    wr<float>(o, kTransform, 1.0f);
    wr<float>(o, kTransform + 4, 2.0f);
    wr<float>(o, kTransform + 8, 3.0f);
    wr<float>(o, kHeading, 0.25f);
    wr<void*>(o, kPMat, nullptr);
    wr<void*>(o, kPRwObject, nullptr);
    wr<uint32_t>(o, kFlags, 0);
    wr<int16_t>(o, kModelIndex, 100);
    wr<uint32_t>(o, kPhysFlags, 0);
    wr<float>(o, kMoveSpeed, 0.5f);
    wr<float>(o, kMoveSpeed + 4, 0.25f);
    wr<float>(o, kMoveSpeed + 8, -0.5f);
    wr<float>(o, kTurnSpeed, 1.5f);
    wr<float>(o, kTurnSpeed + 4, 1.25f);
    wr<float>(o, kTurnSpeed + 8, -1.5f);
    wr<float>(o, kAvgMove, 2.5f);
    wr<float>(o, kAvgMove + 4, 2.25f);
    wr<float>(o, kAvgMove + 8, -2.5f);
    wr<float>(o, kAvgTurn, 3.5f);
    wr<float>(o, kAvgTurn + 4, 3.25f);
    wr<float>(o, kAvgTurn + 8, -3.5f);
    wr<uint8_t>(o, kCreatedBy, 3);
    wr<uint32_t>(o, kObjFlags, 0);
    wr<uint8_t>(o, kColEffect, 0);
    wr<uint8_t>(o, kLighting, 0x48);
    wr<int16_t>(o, kParentModel, -1);
    wr<uint8_t>(o, kColours, 1);
    wr<uint8_t>(o, kColours + 1, 2);
    wr<uint8_t>(o, kColours + 2, 3);
    wr<uint8_t>(o, kColours + 3, 4);
    wr<float>(o, kOrigAngle, -1000.0f);
    wr<void*>(o, kPObjInfo, F.objInfo);
    wr<void*>(o, kPRemapTex, F.texture);
}
void seedBase(int side) {
    g_side = side;
    Fixture& F = g_fix[side];
    std::memset(static_cast<void*>(&F), 0x5A, sizeof F);
    for (int i = 0; i < 24; ++i)
        F.vtable[i] = reinterpret_cast<void*>(&rec_vslot_unexpected);
    F.vtable[2] = reinterpret_cast<void*>(&rec_vslot_unexpected);  // D1
    F.vtable[3] = reinterpret_cast<void*>(&rec_d0);                // D0 slot 1
    F.vtable[7] = reinterpret_cast<void*>(&rec_setIsStatic);       // slot 5
    seedObject(F.obj, F);
    for (int i = 0; i < 8; ++i) seedObject(F.poolObjs[i], F);
    std::memset(F.poolStruct, 0, sizeof F.poolStruct);
    wr<void*>(F.poolStruct, 0, F.poolObjs);
    wr<void*>(F.poolStruct, 8, F.byteMap);
    wr<int32_t>(F.poolStruct, 0x10, 8);
    wr<int32_t>(F.poolStruct, 0x14, 0);
    for (int i = 0; i < 16; ++i) F.byteMap[i] = static_cast<int8_t>(0x80 | i);
    F.poolPtr = F.poolStruct;
    seedMat(F.mat, 10.0f, 20.0f, 30.0f);
    seedMat(F.ownerMat, 40.0f, 41.0f, 42.0f);
    seedMat(F.physMat, 50.0f, 51.0f, 52.0f);
    std::memset(F.rwObj, 0, sizeof F.rwObj);
    F.rwObj[0] = 1;  // atomic
    wr<void*>(F.rwObj, 8, F.frame);
    std::memset(F.frame, 0, sizeof F.frame);
    std::memset(F.physical, 0x5A, sizeof F.physical);
    wr<void*>(F.physical, 0, &F.vtable[2]);
    wr<float>(F.physical, kTransform, 5.0f);
    wr<float>(F.physical, kTransform + 4, 6.0f);
    wr<float>(F.physical, kTransform + 8, 7.0f);
    wr<void*>(F.physical, kPMat, F.physMat);
    std::memset(F.owner, 0x5A, sizeof F.owner);
    wr<void*>(F.owner, 0, &F.vtable[2]);
    wr<float>(F.owner, kTransform, 8.0f);
    wr<float>(F.owner, kTransform + 4, 9.0f);
    wr<float>(F.owner, kTransform + 8, 10.0f);
    wr<void*>(F.owner, kPMat, nullptr);
    wr<uint32_t>(F.owner, kFlags, 1);  // bUsesCollision
    for (int i = 0; i < 2; ++i) {
        std::memset(F.ropes[i], 0x5A, 0x340);
        wr<void*>(F.ropes[i], 0x320, F.owner);
        wr<void*>(F.ropes[i], 0x328, nullptr);
        wr<float>(F.ropes[i], 0x330, 2.5f);
    }
    std::memset(F.objInfo, 0, sizeof F.objInfo);
    F.objInfo[0x1F] = 1;  // bExplodes
    F.objInfo[0x20] = 0;  // nFxType
    wr<float>(F.objInfo, 0x24, 0.5f);
    wr<float>(F.objInfo, 0x28, 0.25f);
    wr<float>(F.objInfo, 0x2C, -0.5f);
    wr<void*>(F.objInfo, 0x30, F.fxBP);
    for (int i = 0; i < 16; ++i) F.modelInfoPtrs[i] = nullptr;
    F.modelInfoPtrs[7] = F.modelInfo;
    F.remapTex = nullptr;
}
// Pool: createdBy + byteMap per slot (used = gen positif).
void seedPool(int side, const int* createdBy, const int* used, int n) {
    Fixture& F = g_fix[side];
    wr<int32_t>(F.poolStruct, 0x10, n);
    for (int i = 0; i < n; ++i) {
        wr<uint8_t>(F.poolObjs[i], kCreatedBy, (uint8_t)createdBy[i]);
        F.byteMap[i] = used[i] ? static_cast<int8_t>(i)
                                : static_cast<int8_t>(0x80 | i);
    }
}

// ------------------------------------------------------- GOT perekam
std::vector<void**> findGotSlots(void* fnPtr, const char* name) {
    std::vector<void**> slots;
    Dl_info info{};
    if (!fnPtr || !dladdr(fnPtr, &info) || !info.dli_fbase) return slots;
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
            const auto* rel = reinterpret_cast<const Elf64_Rela*>(ranges[r] + off);
            unsigned sym = ELF64_R_SYM(rel->r_info);
            if (!sym) continue;
            const auto* s = reinterpret_cast<const Elf64_Sym*>(
                symtab + sym * sizeof(Elf64_Sym));
            const char* symName =
                reinterpret_cast<const char*>(strtab + s->st_name);
            if (std::strcmp(symName, name) == 0)
                slots.push_back(reinterpret_cast<void**>(base + rel->r_offset));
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
        uintptr_t page = reinterpret_cast<uintptr_t>(slot) & ~(uintptr_t)(ps - 1);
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

constexpr uint32_t kM_lockDoor = 1u << 0;
constexpr uint32_t kM_tryExplode = 1u << 1;
constexpr uint32_t kM_lighting = 1u << 2;
constexpr uint32_t kM_delTemp = 1u << 3;
constexpr uint32_t kM_delMission = 1u << 4;
constexpr uint32_t kM_delArea = 1u << 5;
constexpr uint32_t kM_teleport = 1u << 6;
constexpr uint32_t kM_render = 1u << 7;
constexpr uint32_t kM_grab = 1u << 8;
constexpr uint32_t kM_tryFree = 1u << 9;
constexpr uint32_t kM_pool = kM_delTemp | kM_delMission | kM_delArea | kM_tryFree;

struct Sink { const char* mangled; void* fn; uint32_t mask; };
const Sink kSinks[] = {
    {"_ZN7CMatrix14SetRotateZOnlyEf", reinterpret_cast<void*>(&rec_CMatrix_SetRotateZOnly), kM_lockDoor},
    {"_ZNK7CMatrix14UpdateRwMatrixEP11RwMatrixTag", reinterpret_cast<void*>(&rec_CMatrix_UpdateRwMatrix), kM_lockDoor | kM_teleport},
    {"_ZNK16CSimpleTransform14UpdateRwMatrixEP11RwMatrixTag", reinterpret_cast<void*>(&rec_CSimpleTransform_UpdateRwMatrix), kM_lockDoor | kM_teleport},
    {"_ZN7CEntity13UpdateRwFrameEv", reinterpret_cast<void*>(&rec_CEntity_UpdateRwFrame), kM_lockDoor | kM_teleport},
    {"_Z13FindPlayerPedi", reinterpret_cast<void*>(&rec_FindPlayerPed), kM_tryExplode},
    {"_ZN10CExplosion12AddExplosionEP7CEntityS1_14eExplosionType7CVectorjhfh", reinterpret_cast<void*>(&rec_CExplosion_AddExplosion), kM_tryExplode},
    {"_ZN9CPhysical15AddToMovingListEv", reinterpret_cast<void*>(&rec_CPhysical_AddToMovingList), kM_tryExplode},
    {"_Z11Multiply3x3RK7CMatrixRK7CVector", reinterpret_cast<void*>(&rec_Multiply3x3), kM_tryExplode},
    {"_ZN11FxManager_c14CreateFxSystemEP12FxSystemBP_cP5RwV3dP11RwMatrixTagh", reinterpret_cast<void*>(&rec_FxManager_c_CreateFxSystem), kM_tryExplode},
    {"_ZN10FxSystem_c11PlayAndKillEv", reinterpret_cast<void*>(&rec_FxSystem_c_PlayAndKill), kM_tryExplode},
    {"_ZN6CWorld19ProcessVerticalLineERK7CVectorfR9CColPointRP7CEntitybbbbbbP15CStoredCollPoly", reinterpret_cast<void*>(&rec_CWorld_ProcessVerticalLine), kM_lighting},
    {"_ZN6CWorld6RemoveEP7CEntity", reinterpret_cast<void*>(&rec_CWorld_Remove), kM_pool | kM_teleport},
    {"_ZN6CWorld3AddEP7CEntity", reinterpret_cast<void*>(&rec_CWorld_Add), kM_teleport},
    {"_ZN7CEntity6RenderEv", reinterpret_cast<void*>(&rec_CEntity_Render), kM_render},
    {"_ZN17CVehicleModelInfo16SetVehicleColourEhhhh", reinterpret_cast<void*>(&rec_CVehicleModelInfo_SetVehicleColour), kM_render},
    {"_ZN17CVehicleModelInfo22SetEditableMaterialsCBEP8RpAtomicPv", reinterpret_cast<void*>(&rec_CVehicleModelInfo_SetEditableMaterialsCB), kM_render},
    {"_ZN6CRopes8FindRopeEy", reinterpret_cast<void*>(&rec_CRopes_FindRope), kM_grab},
    {"_ZN5CRope21ReleasePickedUpObjectEv", reinterpret_cast<void*>(&rec_CRope_ReleasePickedUpObject), kM_grab},
    {"_ZN7CEntity17RegisterReferenceEPPS_", reinterpret_cast<void*>(&rec_CEntity_RegisterReference), kM_grab},
    {"_ZN6CRopes16FindPickUpHeightEP7CEntity", reinterpret_cast<void*>(&rec_CRopes_FindPickUpHeight), kM_grab},
    {"_ZmlRK7CMatrixRK7CVector", reinterpret_cast<void*>(&rec_operatorMul), kM_grab},
    {"_ZN7CEntity9IsVisibleEv", reinterpret_cast<void*>(&rec_CEntity_IsVisible), kM_tryFree},
};

struct DataSlot {
    const char* mangled;
    void* value[2];
    uint32_t mask;
};
const DataSlot kData[] = {
    {"_ZN6CPools14ms_pObjectPoolE", {&g_fix[0].poolPtr, &g_fix[1].poolPtr}, kM_pool},
    {"_ZN6CRopes6aRopesE", {g_fix[0].ropes, g_fix[1].ropes}, kM_grab},
    {"_ZN10CModelInfo16ms_modelInfoPtrsE", {g_fix[0].modelInfoPtrs, g_fix[1].modelInfoPtrs}, kM_render},
    {"_ZN17CVehicleModelInfo16ms_pRemapTextureE", {&g_fix[0].remapTex, &g_fix[1].remapTex}, kM_render},
    {"g_fxMan", {g_fix[0].fxMan, g_fix[1].fxMan}, kM_tryExplode},
};

bool setup(dt::Ctx& c, Sides& s, Fns& f, uint32_t want) {
    if (!c.pair("_ZN7CObject8LockDoorEv", f.lockDoor[0], f.lockDoor[1]) ||
        !c.pair("_ZN7CObject12TryToExplodeEv", f.tryExplode[0], f.tryExplode[1]) ||
        !c.pair("_ZN7CObject29GetLightingFromCollisionBelowEv", f.lighting[0], f.lighting[1]) ||
        !c.pair("_ZN7CObject20DeleteAllTempObjectsEv", f.delTemp[0], f.delTemp[1]) ||
        !c.pair("_ZN7CObject23DeleteAllMissionObjectsEv", f.delMission[0], f.delMission[1]) ||
        !c.pair("_ZN7CObject26DeleteAllTempObjectsInAreaE7CVectorf", f.delArea[0], f.delArea[1]) ||
        !c.pair("_ZN7CObject8TeleportE7CVectorh", f.teleport[0], f.teleport[1]) ||
        !c.pair("_ZN7CObject6RenderEv", f.render[0], f.render[1]) ||
        !c.pair("_ZN7CObject25GrabObjectToCarryWithRopeEP9CPhysical", f.grab[0], f.grab[1]) ||
        !c.pair("_ZN7CObject22TryToFreeUpTempObjectsEi", f.tryFree[0], f.tryFree[1]))
        return false;
    g_fns = &f;
    bool ok = true;
    auto patchSlots = [&](int side, const std::string& name, void* value,
                          bool& found) {
        void* anchor = reinterpret_cast<void*>(f.lockDoor[side]);
        for (void** slot : findGotSlots(anchor, name.c_str())) {
            found = true;
            bool dup = false;
            for (auto& p : s.patches) if (p.slot == slot) dup = true;
            if (dup) continue;
            s.patches.emplace_back();
            if (!s.patches.back().apply(slot, value)) ok = false;
        }
    };
    for (int side = 0; side < 2; ++side) {
        for (const Sink& sink : kSinks) {
            if (!(sink.mask & want)) continue;
            bool found = false;
            if (side) patchSlots(side, std::string("rev_") + sink.mangled, sink.fn, found);
            patchSlots(side, sink.mangled, sink.fn, found);
            c.check(found, (std::string("w53 slot GOT ") +
                            (side ? "rev " : "orig ") + sink.mangled).c_str());
            if (!found) ok = false;
        }
        for (const DataSlot& d : kData) {
            if (!(d.mask & want)) continue;
            bool found = false;
            if (side) patchSlots(side, std::string("rev_") + d.mangled, d.value[side], found);
            patchSlots(side, d.mangled, d.value[side], found);
            c.check(found, (std::string("w53 slot GOT data ") +
                            (side ? "rev " : "orig ") + d.mangled).c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w53 GOT patch sink+global cobject");
    return ok;
}

template <typename F>
void script(dt::Ctx& c, const std::vector<std::string>& want,
            const std::vector<std::string>& absent, const char* what, F&& fn) {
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
        while (i < logs[0].size() && i < logs[1].size() && logs[0][i] == logs[1][i]) ++i;
        std::string msg = std::string(what) + " log beda @" + num((long long)i) +
            " orig=" + (i < logs[0].size() ? logs[0][i] : "<habis>") +
            " rev=" + (i < logs[1].size() ? logs[1][i] : "<habis>");
        c.check(false, msg.c_str());
        return;
    }
    std::string joined;
    for (const auto& line : logs[0]) joined += line + "\n";
    for (const std::string& w : want) {
        if (joined.find(w) == std::string::npos) {
            c.check(false, (std::string(what) + " model hilang: " + w).c_str());
            return;
        }
    }
    for (const std::string& w : absent) {
        if (joined.find(w) != std::string::npos) {
            c.check(false, (std::string(what) + " model absen dilanggar: " + w).c_str());
            return;
        }
    }
    c.check(true, what);
}

std::string stateLine(int side) {
    Fixture& F = g_fix[side];
    unsigned char* o = F.obj;
    std::string s = "state(flags=" + hexOff(rd<uint32_t>(o, kFlags)) +
        ",phys=" + hexOff(rd<uint32_t>(o, kPhysFlags)) +
        ",objFlags=" + hexOff(rd<uint32_t>(o, kObjFlags)) +
        ",createdBy=" + num(rd<uint8_t>(o, kCreatedBy)) +
        ",lighting=" + num(rd<uint8_t>(o, kLighting)) +
        ",parent=" + num(rd<int16_t>(o, kParentModel)) +
        ",heading=" + fbits(rd<float>(o, kHeading)) +
        ",translate=" + vecStr({rd<float>(o, kTransform),
                                 rd<float>(o, kTransform + 4),
                                 rd<float>(o, kTransform + 8)}) +
        ",matPos=" + vecStr({rd<float>(F.mat, kMatPos),
                              rd<float>(F.mat, kMatPos + 4),
                              rd<float>(F.mat, kMatPos + 8)}) +
        ",matHash=" + hashBytes(F.mat, 0x40) +
        ",move=" + vecStr({rd<float>(o, kMoveSpeed),
                            rd<float>(o, kMoveSpeed + 4),
                            rd<float>(o, kMoveSpeed + 8)}) +
        ",turn=" + vecStr({rd<float>(o, kTurnSpeed),
                            rd<float>(o, kTurnSpeed + 4),
                            rd<float>(o, kTurnSpeed + 8)}) +
        ",avgMove=" + vecStr({rd<float>(o, kAvgMove),
                               rd<float>(o, kAvgMove + 4),
                               rd<float>(o, kAvgMove + 8)}) +
        ",avgTurn=" + vecStr({rd<float>(o, kAvgTurn),
                               rd<float>(o, kAvgTurn + 4),
                               rd<float>(o, kAvgTurn + 8)}) +
        ",remapTex=" + tagPtr(F.remapTex) +
        ",byteMap=";
    for (int i = 0; i < 8; ++i) s += num(F.byteMap[i]) + "/";
    s += ",rope1carried=" + tagPtr(rd<void*>(F.ropes[1], 0x328)) +
         ",ownerFlags=" + hexOff(rd<uint32_t>(F.owner, kFlags)) +
         ",ownerTranslate=" + vecStr({rd<float>(F.owner, kTransform),
                                       rd<float>(F.owner, kTransform + 4),
                                       rd<float>(F.owner, kTransform + 8)}) +
         ",ownerMatPos=" + vecStr({rd<float>(F.ownerMat, kMatPos),
                                    rd<float>(F.ownerMat, kMatPos + 4),
                                    rd<float>(F.ownerMat, kMatPos + 8)}) +
         ")";
    return s;
}

} // namespace wave53

// ------------------------------------------------------------- cases
DT_TEST(wave53, w53_lockdoor, "_ZN7CObject8LockDoorEv") {
    using namespace wave53;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_lockDoor)) return;
    auto run = [&](int side) {
        f.lockDoor[side](g_fix[side].obj);
        out(stateLine(side));
    };
    script(c, {"phys=0xc", "objFlags=0x0"},
           {"SetIsStatic", "SetRotateZOnly", "UpdateRwFrame"},
           "w53 lockdoor doorphysics mati", [&](int side) {
               Fixture& F = g_fix[side];
               wr<uint32_t>(F.obj, kObjFlags, 1u << 14);  // bWasDoorLocked
               run(side);
           });
    script(c, {"phys=0x2c"},
           {"SetIsStatic", "SetRotateZOnly", "UpdateRwFrame"},
           "w53 lockdoor sudut -1000", [&](int side) {
               Fixture& F = g_fix[side];
               wr<uint32_t>(F.obj, kPhysFlags, 1u << 5);  // bDoorPhysics
               wr<float>(F.obj, kOrigAngle, -1000.0f);
               run(side);
           });
    script(c, {"phys=0x2c"},
           {"SetIsStatic", "SetRotateZOnly", "UpdateRwFrame"},
           "w53 lockdoor sudut di bawah -1000", [&](int side) {
               Fixture& F = g_fix[side];
               wr<uint32_t>(F.obj, kPhysFlags, 1u << 5);
               wr<float>(F.obj, kOrigAngle, -1000.5f);
               run(side);
           });
    script(c, {"SetIsStatic(OBJ,1)", "CEntity_UpdateRwFrame(OBJ)",
               "heading=" + fbits(0.5f)},
           {"SetRotateZOnly", "UpdateRwMatrix"},
           "w53 lockdoor sudut valid transform", [&](int side) {
               Fixture& F = g_fix[side];
               wr<uint32_t>(F.obj, kPhysFlags, 1u << 5);
               wr<float>(F.obj, kOrigAngle, 0.5f);
               run(side);
           });
    script(c, {"CMatrix_SetRotateZOnly(MAT," + fbits(-0.25f) + ")",
               "CMatrix_UpdateRwMatrix(MAT,FRAME+0x20)",
               "SetIsStatic(OBJ,1)", "CEntity_UpdateRwFrame(OBJ)"},
           {"CSimpleTransform_UpdateRwMatrix"},
           "w53 lockdoor sudut valid matriks", [&](int side) {
               Fixture& F = g_fix[side];
               wr<uint32_t>(F.obj, kPhysFlags, 1u << 5);
               wr<float>(F.obj, kOrigAngle, -0.25f);
               wr<void*>(F.obj, kPMat, F.mat);
               wr<void*>(F.obj, kPRwObject, F.rwObj);
               run(side);
           });
}

DT_TEST(wave53, w53_tryexplode, "_ZN7CObject12TryToExplodeEv") {
    using namespace wave53;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_tryExplode)) return;
    auto run = [&](int side) {
        std::srand(999);
        out("ret=" + num(f.tryExplode[side](g_fix[side].obj)));
        out(stateLine(side));
    };
    script(c, {"ret=0"}, {"AddExplosion", "FindPlayerPed"},
           "w53 tryexplode tidak explodes", [&](int side) {
               g_fix[side].objInfo[0x1F] = 0;
               run(side);
           });
    script(c, {"ret=0", "objFlags=0x40"}, {"AddExplosion", "FindPlayerPed"},
           "w53 tryexplode sudah exploded", [&](int side) {
               wr<uint32_t>(g_fix[side].obj, kObjFlags, 1u << 6);
               run(side);
           });
    script(c, {"ret=1", "FindPlayerPed(-1)->PLAYER",
               "CExplosion_AddExplosion(OBJ,PLAYER,9," +
                   vecStr({1.0f, 2.0f, 3.5f}) + ",100,1," +
                   fbits(-1.0f) + ",0)",
               "objFlags=0x40"},
           {"AddToMovingList", "CreateFxSystem"},
           "w53 tryexplode sukses infinite mass", [&](int side) {
               wr<uint32_t>(g_fix[side].obj, kPhysFlags, 1u << 2);
               run(side);
           });
    script(c, {"ret=1", "CExplosion_AddExplosion(OBJ,PLAYER,9,"},
           {"AddToMovingList", "CreateFxSystem"},
           "w53 tryexplode effect 200 gate damage", [&](int side) {
               Fixture& F = g_fix[side];
               wr<uint8_t>(F.obj, kColEffect, 200);
               wr<uint32_t>(F.obj, kFlags, 0);  // bUsesCollision=0
               run(side);
           });
    script(c, {"ret=1", "SetIsStatic(OBJ,0)",
               "CPhysical_AddToMovingList(OBJ)"},
           {"CreateFxSystem"},
           "w53 tryexplode rand + moving list", [&](int side) {
               Fixture& F = g_fix[side];
               wr<uint8_t>(F.obj, kColEffect, 7);
               wr<uint32_t>(F.obj, kFlags, 0x40004);
               run(side);
           });
    script(c, {"ret=1", "Multiply3x3(MAT," +
                   vecStr({0.5f, 0.25f, -0.5f}) + ")->" +
                   vecStr({1.0f, 1.0f, 1.0f}),
               "FxManager_c_CreateFxSystem(FXMAN,FXBP," +
                   vecStr({11.0f, 21.0f, 31.0f}) + ",null,0)->FXSYS",
               "FxSystem_c_PlayAndKill(FXSYS)"},
           {},
           "w53 tryexplode fx sukses", [&](int side) {
               Fixture& F = g_fix[side];
               F.objInfo[0x20] = 2;  // nFxType
               wr<uint32_t>(F.obj, kPhysFlags, 1u << 2);
               wr<void*>(F.obj, kPMat, F.mat);
               g_pre.setVec({{1.0f, 1.0f, 1.0f}});
               g_pre.fxMode.set({1});
               run(side);
           });
    script(c, {"ret=1", "->null"},
           {"FxSystem_c_PlayAndKill"},
           "w53 tryexplode fx null", [&](int side) {
               Fixture& F = g_fix[side];
               F.objInfo[0x20] = 2;
               wr<uint32_t>(F.obj, kPhysFlags, 1u << 2);
               wr<void*>(F.obj, kPMat, F.mat);
               g_pre.setVec({{0.0f, 0.0f, 0.0f}});
               g_pre.fxMode.set({0});
               run(side);
           });
}

DT_TEST(wave53, w53_lighting, "_ZN7CObject29GetLightingFromCollisionBelowEv") {
    using namespace wave53;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_lighting)) return;
    auto run = [&](int side) {
        f.lighting[side](g_fix[side].obj);
        out(stateLine(side));
    };
    script(c, {"CWorld_ProcessVerticalLine(" + vecStr({1.0f, 2.0f, 3.0f}) +
                   "," + fbits(-1000.0f) + ",1,0,0,0,0,1,null)->0",
               "lighting=72"},
           {},
           "w53 lighting miss", [&](int side) {
               g_pre.vertHit.set({0});
               run(side);
           });
    script(c, {"->1", "lighting=171"}, {},
           "w53 lighting hit", [&](int side) {
               g_pre.vertHit.set({1});
               g_pre.vertByte.set({0xAB});
               g_pre.vertEntity.set({1});
               run(side);
           });
    script(c, {"CWorld_ProcessVerticalLine(" +
                   vecStr({10.0f, 20.0f, 30.0f}) + ",",
               "lighting=0"},
           {},
           "w53 lighting posisi matriks hit byte 0", [&](int side) {
               wr<void*>(g_fix[side].obj, kPMat, g_fix[side].mat);
               g_pre.vertHit.set({1});
               g_pre.vertByte.set({0});
               g_pre.vertEntity.set({0});
               run(side);
           });
}

DT_TEST(wave53, w53_del_temp, "_ZN7CObject20DeleteAllTempObjectsEv") {
    using namespace wave53;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_delTemp)) return;
    auto run = [&](int side) {
        f.delTemp[side]();
        out(stateLine(side));
    };
    script(c, {"CWorld_Remove(POOL0)", "D0(POOL0)", "CWorld_Remove(POOL2)",
               "D0(POOL3)", "D0(POOL6)", "D0(POOL7)"},
           {"POOL1", "POOL4", "POOL5"},
           "w53 del temp filter + slot bebas", [&](int side) {
               const int cb[8] = {3, 2, 3, 3, 6, 3, 3, 3};
               const int used[8] = {1, 1, 1, 1, 1, 0, 1, 1};
               seedPool(side, cb, used, 8);
               run(side);
           });
    script(c, {"state("}, {"CWorld_Remove", "D0("},
           "w53 del temp pool kosong", [&](int side) {
               const int cb[1] = {3};
               const int used[1] = {1};
               seedPool(side, cb, used, 0);
               run(side);
           });
}

DT_TEST(wave53, w53_del_mission, "_ZN7CObject23DeleteAllMissionObjectsEv") {
    using namespace wave53;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_delMission)) return;
    auto run = [&](int side) {
        f.delMission[side]();
        out(stateLine(side));
    };
    script(c, {"D0(POOL0)", "D0(POOL1)", "D0(POOL4)", "D0(POOL5)"},
           {"POOL2", "POOL3", "POOL6", "POOL7"},
           "w53 del mission filter (cb|4)==6", [&](int side) {
               const int cb[8] = {2, 6, 3, 4, 2, 6, 0, 6};
               const int used[8] = {1, 1, 1, 1, 1, 1, 1, 0};
               seedPool(side, cb, used, 8);
               run(side);
           });
}

DT_TEST(wave53, w53_del_area, "_ZN7CObject26DeleteAllTempObjectsInAreaE7CVectorf") {
    using namespace wave53;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_delArea)) return;
    auto run = [&](int side) {
        f.delArea[side]({0.0f, 0.0f, 0.0f}, 5.0f);
        out(stateLine(side));
    };
    script(c, {"D0(POOL1)", "D0(POOL5)"},
           {"POOL0", "POOL2", "POOL3", "POOL4", "POOL6", "POOL7"},
           "w53 del area radius + batas + matriks", [&](int side) {
               Fixture& F = g_fix[side];
               const int cb[8] = {3, 3, 3, 2, 3, 3, 3, 3};
               const int used[8] = {1, 1, 1, 1, 0, 1, 1, 1};
               seedPool(side, cb, used, 8);
               auto setPos = [&](int i, float x, float y, float z) {
                   wr<float>(F.poolObjs[i], kTransform, x);
                   wr<float>(F.poolObjs[i], kTransform + 4, y);
                   wr<float>(F.poolObjs[i], kTransform + 8, z);
               };
               setPos(0, 3.0f, 4.0f, 0.0f);    // dist2 == r2: ditolak
               setPos(1, 3.0f, 3.0f, 0.0f);    // dalam
               setPos(2, 10.0f, 0.0f, 0.0f);   // luar
               setPos(3, 1.0f, 1.0f, 0.0f);    // createdBy 2
               setPos(4, 1.0f, 1.0f, 0.0f);    // slot bebas
               setPos(6, 0.0f, 0.0f, 6.0f);    // luar z
               setPos(7, -4.0f, -4.0f, 0.0f);  // dist2 32 > 25
               wr<void*>(F.poolObjs[5], kPMat, F.ownerMat);
               wr<float>(F.ownerMat, kMatPos, 1.0f);
               wr<float>(F.ownerMat, kMatPos + 4, 1.0f);
               wr<float>(F.ownerMat, kMatPos + 8, 1.0f);
               run(side);
           });
}

DT_TEST(wave53, w53_teleport, "_ZN7CObject8TeleportE7CVectorh") {
    using namespace wave53;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_teleport)) return;
    script(c, {"CWorld_Remove(OBJ)", "CEntity_UpdateRwFrame(OBJ)",
               "CWorld_Add(OBJ)",
               "translate=" + vecStr({7.0f, 8.0f, 9.0f})},
           {"UpdateRwMatrix"},
           "w53 teleport transform tanpa rwobject", [&](int side) {
               f.teleport[side](g_fix[side].obj, {7.0f, 8.0f, 9.0f}, 0);
               out(stateLine(side));
           });
    script(c, {"CWorld_Remove(OBJ)",
               "CMatrix_UpdateRwMatrix(MAT,FRAME+0x20)",
               "CEntity_UpdateRwFrame(OBJ)", "CWorld_Add(OBJ)",
               "matPos=" + vecStr({-1.0f, -2.0f, -3.0f})},
           {"CSimpleTransform_UpdateRwMatrix"},
           "w53 teleport matriks + rwobject", [&](int side) {
               Fixture& F = g_fix[side];
               wr<void*>(F.obj, kPMat, F.mat);
               wr<void*>(F.obj, kPRwObject, F.rwObj);
               f.teleport[side](F.obj, {-1.0f, -2.0f, -3.0f}, 1);
               out(stateLine(side));
           });
    script(c, {"CSimpleTransform_UpdateRwMatrix(OBJ+0x8,FRAME+0x20)",
               "translate=" + vecStr({4.0f, 5.0f, 6.0f})},
           {"CMatrix_UpdateRwMatrix"},
           "w53 teleport transform + rwobject", [&](int side) {
               Fixture& F = g_fix[side];
               wr<void*>(F.obj, kPRwObject, F.rwObj);
               f.teleport[side](F.obj, {4.0f, 5.0f, 6.0f}, 0xFF);
               out(stateLine(side));
           });
}

DT_TEST(wave53, w53_render, "_ZN7CObject6RenderEv") {
    using namespace wave53;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_render)) return;
    auto run = [&](int side) {
        f.render[side](g_fix[side].obj);
        out(stateLine(side));
    };
    script(c, {"state("}, {"CEntity_Render", "SetVehicleColour"},
           "w53 render guard", [&](int side) {
               wr<uint32_t>(g_fix[side].obj, kObjFlags, 1u << 25);
               run(side);
           });
    script(c, {"CEntity_Render(OBJ)", "remapTex=null"},
           {"SetVehicleColour", "SetEditableMaterialsCB"},
           "w53 render parent -1", [&](int side) { run(side); });
    script(c, {"CVehicleModelInfo_SetVehicleColour(MODELINFO,1,2,3,4)",
               "CVehicleModelInfo_SetEditableMaterialsCB(RWOBJ,arg=ptr)",
               "CEntity_Render(OBJ)", "remapTex=TEXTURE"},
           {},
           "w53 render remap atomic", [&](int side) {
               Fixture& F = g_fix[side];
               wr<int16_t>(F.obj, kParentModel, 7);
               wr<uint32_t>(F.obj, kObjFlags, 1u << 7);  // bParentIsACar
               wr<void*>(F.obj, kPRwObject, F.rwObj);     // type 1
               run(side);
           });
    script(c, {"CVehicleModelInfo_SetVehicleColour(MODELINFO,1,2,3,4)",
               "CEntity_Render(OBJ)"},
           {"SetEditableMaterialsCB"},
           "w53 render remap clump tanpa cb", [&](int side) {
               Fixture& F = g_fix[side];
               wr<int16_t>(F.obj, kParentModel, 7);
               wr<uint32_t>(F.obj, kObjFlags, 1u << 7);
               wr<void*>(F.obj, kPRwObject, F.rwObj);
               F.rwObj[0] = 2;  // clump
               run(side);
           });
    script(c, {"CEntity_Render(OBJ)", "remapTex=null"},
           {"SetVehicleColour", "SetEditableMaterialsCB"},
           "w53 render bukan car", [&](int side) {
               Fixture& F = g_fix[side];
               wr<int16_t>(F.obj, kParentModel, 7);
               wr<void*>(F.obj, kPRwObject, F.rwObj);
               run(side);
           });
    script(c, {"CEntity_Render(OBJ)", "remapTex=null"},
           {"SetVehicleColour", "SetEditableMaterialsCB"},
           "w53 render createdby bukan 3", [&](int side) {
               Fixture& F = g_fix[side];
               wr<int16_t>(F.obj, kParentModel, 7);
               wr<uint32_t>(F.obj, kObjFlags, 1u << 7);
               wr<uint8_t>(F.obj, kCreatedBy, 2);
               wr<void*>(F.obj, kPRwObject, F.rwObj);
               run(side);
           });
}

DT_TEST(wave53, w53_grab_rope, "_ZN7CObject25GrabObjectToCarryWithRopeEP9CPhysical") {
    using namespace wave53;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_grab)) return;
    auto run = [&](int side) {
        f.grab[side](g_fix[side].obj, g_fix[side].physical);
        out(stateLine(side));
    };
    script(c, {"CRopes_FindRope(OBJ)->1",
               "CRope_ReleasePickedUpObject(ROPE1)",
               "CEntity_RegisterReference(PHYS,ROPE1+0x328)",
               "CRopes_FindPickUpHeight(PHYS)->" + fbits(2.0f),
               "operatorMul(PHYSMAT," + vecStr({0.0f, 0.0f, 2.0f}) +
                   ")->" + vecStr({11.0f, 22.0f, 33.0f}),
               "rope1carried=PHYS", "ownerFlags=0x0",
               "ownerTranslate=" + vecStr({11.0f, 22.0f, 33.0f})},
           {},
           "w53 grab rope owner transform", [&](int side) {
               g_pre.findRope.set({1});
               g_pre.pickHeight = 2.0f;
               g_pre.setVec({{11.0f, 22.0f, 33.0f}});
               run(side);
           });
    script(c, {"CRopes_FindRope(OBJ)->0",
               "CRope_ReleasePickedUpObject(ROPE0)",
               "CEntity_RegisterReference(PHYS,ROPE0+0x328)",
               "ownerMatPos=" + vecStr({-5.0f, 6.5f, 7.25f}),
               "ownerFlags=0x0"},
           {},
           "w53 grab rope owner matriks", [&](int side) {
               Fixture& F = g_fix[side];
               wr<void*>(F.owner, kPMat, F.ownerMat);
               wr<void*>(F.ropes[0], 0x320, F.owner);
               g_pre.findRope.set({0});
               g_pre.pickHeight = -1.5f;
               g_pre.setVec({{-5.0f, 6.5f, 7.25f}});
               run(side);
           });
}

DT_TEST(wave53, w53_try_free, "_ZN7CObject22TryToFreeUpTempObjectsEi") {
    using namespace wave53;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_tryFree)) return;
    // Return tidak dibandingkan (BELUM TERBUKTI, lihat header).
    auto run = [&](int side, int32_t count) {
        f.tryFree[side](count);
        out(stateLine(side));
    };
    script(c, {"state("}, {"CWorld_Remove", "D0(", "IsVisible"},
           "w53 try free count 0", [&](int side) { run(side, 0); });
    script(c, {"state("}, {"CWorld_Remove", "D0(", "IsVisible"},
           "w53 try free count negatif", [&](int side) { run(side, -3); });
    script(c, {"CEntity_IsVisible(POOL7)->1",
               "CEntity_IsVisible(POOL5)->0", "CWorld_Remove(POOL5)",
               "D0(POOL5)", "CEntity_IsVisible(POOL4)->0",
               "D0(POOL4)"},
           {"POOL6", "POOL3", "POOL2", "POOL1", "POOL0"},
           "w53 try free 2 rescan dari belakang", [&](int side) {
               const int cb[8] = {3, 3, 2, 3, 3, 3, 3, 3};
               const int used[8] = {1, 1, 1, 1, 1, 1, 0, 1};
               seedPool(side, cb, used, 8);
               g_pre.visible.set({1, 0, 1, 0});
               run(side, 2);
           });
    script(c, {"CEntity_IsVisible(POOL7)->1",
               "CEntity_IsVisible(POOL5)->1"},
           {"CWorld_Remove", "D0("},
           "w53 try free tanpa korban", [&](int side) {
               const int cb[8] = {2, 2, 2, 2, 2, 3, 2, 3};
               const int used[8] = {1, 1, 1, 1, 1, 1, 1, 1};
               seedPool(side, cb, used, 8);
               g_pre.visible.set({1, 1});
               run(side, 3);
           });
    script(c, {"D0(POOL2)", "D0(POOL0)"}, {"POOL1"},
           "w53 try free count melebihi korban", [&](int side) {
               const int cb[8] = {3, 2, 3, 2, 2, 2, 2, 2};
               const int used[8] = {1, 1, 1, 1, 1, 1, 1, 1};
               seedPool(side, cb, used, 8);
               g_pre.visible.set({0, 0});
               run(side, 5);
           });
}
