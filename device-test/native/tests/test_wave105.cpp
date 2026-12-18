// Differential A/B wave 105: upgrade parsial gelombang 75 --
// kantong CPed yang ditunjuk wave104, dinilai ulang per
// simbol TANPA D0: CreateDeadPedMoney 168 +
// CreateDeadPedWeaponPickups 584 + SetupLighting 216 =
// 3 simbol, 968 byte, 323 byte/simbol. HEAD cdcd16f
// (wave104), verified 12.636/18.265 (69,18%).
//
// Audit ulang (ledger + regex DT_TEST gen_includes.py, klaim
// qualified mangled@alamat dihitung per baris, +
// status-overrides.csv saat file ini ditulis): sisa
// belum-terklaim 1.426 baris / 1.402 nama unik, semuanya
// `reversed`; sesudah file ini 1.423 / 1.399, cases
// 15.240 -> 15.243. Kantong >=2 simbol yang nominal lebih
// murah per simbol semuanya sudah ditolak wave104 dan
// penolakannya TIDAK gugur gelombang ini (CCustomBuilding-
// Renderer gate delegasi, MenuScreen dtor/MobileMenu,
// CTaskComplexProstituteSolicit/CProjectile dtor, Render-
// Queue RQ, CPlayerSkin skeleton/trap, CAEStreamThread
// AEStream, CCheat, OALSource/OALBuffer OpenAL state,
// TextureDatabaseEntry, ES2Texture, CAEStaticChannel,
// CPlantColEntEntry PlantMgr, CTaskComplexPlayHandSignal-
// Anim dtor). CPed nominal 269/simbol hanya bila D0 108
// ikut; D0 tetap di daftar hindari (dtor), jadi angka jujur
// kantong ini 323/simbol -- tetap termurah berikutnya:
// kantong sesudahnya CShadowCamera nominal 285/simbol
// hanya karena dua baris dtor 4-byte duplikat ikut ter-
// hitung (non-dtor 9 simbol/3132 byte = 348/simbol),
// CRealTimeShadowManager 351, CPedModelInfo non-D0
// 4/1456 = 364, CRealTimeShadow non-gate 3/1168 = 389,
// CColStore 314 nominal tapi badannya mengiterasi quadtree/
// pool statik + memicu CStreaming (loader gate/cache di
// daftar hindari), bukan sekadar dispatch sink, jadi
// penolakan ColStore/IplStore belum gugur oleh infra ini;
// CCredits::RenderCredits 24804 satu simbol.
//
// Asal parsial: proposals/pedvehicle/03-ped-core.md memberi
// CreateDeadPedMoney/CreateDeadPedWeaponPickups tier
// parsial (gate bisa, jalur sukses menulis aPickUps /
// butuh weaponinfo+merge+GenerateNewOne) dan SetupLighting
// tidak-bisa (RW light state hidup); proposals/platform/
// 09-misc-a.md sama (P/P, seeding besar). Alasan baru
// eksplisit penolakan itu gugur per simbol: seluruh
// permukaan di seberang ketiga badan adalah sink dispatch
// yang bisa diganti perekam lewat slot GOT kedua DSO
// persis pola wave37-104 -- CLocalisation::StealFromDead-
// Ped, CPickups::CreateSomeMoney/CreatePickupCoorsCloseTo-
// Coors/GenerateNewOne, CWeapon::IsTypeMelee, CWeaponInfo::
// GetWeaponInfo, CPed::ClearWeapons (sink internal, tidak
// diklaim di sini), ActivateDirectional, CCarFXRenderer::
// SetFxEnvMapLightMult, WorldReplaceNormalLightsWith-
// Scorched, CPointLights::GenerateLightsAffectingObject,
// CPhysical::GetLightingFromCol (sink internal, tidak
// diklaim di sini), SetLightColoursForPedsCarsAndObjects.
// Global dialihkan ke storage fabrikasi per sisi lewat
// slot GOT: CPickups::aPickUps (array merge 619 entri
// stride 0x24), AmmoForWeapon_OnStreet (tabel cap ammo),
// Scene (pointer RpWorld fabrikasi). Yang tersisa sebagai
// badan ketiga fungsi persis teramati: urutan gate +
// dispatch, mask pedType 6/18/19, cap ammo street>>1,
// scan merge type4/model/distance<5.5 atas coors
// terkompresi (int16 x/y + half z, skala 0.125), recompute
// ammo/modelId sebelum GenerateNewOne, persist type
// 0x16 vs 4, ClearWeapons selalu terakhir (kecuali gate),
// urutan lighting + rumus mult*(0.05+0.95*col), jalur
// scorched return false tanpa GenerateLights. Perilaku di
// seberang sink (spawn pickup/money asli, isi ClearWeapons/
// GetLightingFromCol, RW light state asli, tabel weapon-
// info asli) bukan badan ketiga fungsi ini dan tidak
// diklaim. CPed D0 108 tetap di daftar hindari.
//
// Yang ditolak gelombang ini: sisa daftar hindari
// wave39-104 utuh (CCheat, NVEvent, RwIm2D sebagai klaim,
// CFont render/print di luar wave102, deflate/trees,
// NvAPKInit/Size/Close, RQ draw/texture-target-shader/
// rqInit/SwapBuffers, CdStream/CStreaming sebagai klaim,
// EmuRenderTarget/barstate/ImplShader/EmuShader/
// ES2Shader, InteriorShop/clouds/fluff, baintogl/
// basprigl, RQES2Texture/Shader, C3dMarkers sebagai
// klaim, im3dpipe sebagai klaim, CustomBuilding di luar
// wave100, RwRenderState sebagai klaim, OpenGLLights,
// CShadowCamera/RealTimeShadow/specialfx sebagai klaim,
// TextureDatabaseRuntime/Entry, PlantMgr sebagai klaim,
// CarPlate/Grass/BreakObject/CCollision/FileMgrInit di
// luar wave99, CAEAudioHardware sebagai klaim, p2core,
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
// SecuromStateDisplay, DoGameState, AND_SystemInitialize,
// CAEStreamingChannel, CAESoundManager::Service,
// nvGetSystemCapabilities, gate/skeleton kecil wave61-104,
// dtor 4/8-byte + D0/gate Shutdown, __cxx_global_array_dtor/
// _GLOBAL__sub_I/fragmen e843419/Java_ JNI, Rs*/skeleton
// ret, RQ/emu/ES2/OpenGL GL hidup, jpeg/png_image/mpg123/
// OpenAL/OAL state mesin, NvAPK/NVEvent JNI/EGL hidup,
// CStreaming/CFileLoader loader gate/cache, Interior_c/
// Group, CPostEffects/CWaterLevel/CGlass/CMirrors/
// CShadows render hidup, callback traversal Ped/Models
// lain, CHandObject D0 di luar wave101, CIdleCam/CCam sisa
// di luar wave103, ProcSurfaceInfo_c::AddObject/AddObjects
// spawn di luar wave104, CPed D0 di luar file ini).
// Kandidat berikutnya: nilai ulang CShadowCamera non-dtor
// 9/3132 (348/simbol; raster RW hidup di seberang sink
// harus terbukti bisa diganti perekam per simbol) sebelum
// CRealTimeShadowManager 3/1052, CPedModelInfo non-D0
// 4/1456, CRealTimeShadow non-gate 3/1168, dan
// CCredits::RenderCredits 24804.
//
// Semantik perekam yang memutasi dinyatakan eksplisit:
// StealFromDeadPed perekam pada skrip mutasi mengganti
// m_nPedType/m_MoneyCarried sesudah log (membuktikan gate
// dibaca sesudah dispatch pertama); CreateSomeMoney
// perekam mencatat m_MoneyCarried saat masuk lalu
// menyetelnya 777 (membuktikan pengosongan sesudah
// dispatch); GetWeaponInfo perekam menulis modelId preset
// ke weaponInfo fabrikasi dan pada skrip mutasi memberi
// modelId berbeda pada panggilan kedua (membuktikan
// recompute sebelum GenerateNewOne); GenerateNewOne
// perekam pada skrip mutasi mengganti type/ammo slot
// berikutnya (loop membaca segar per slot);
// CreatePickupCoorsCloseToCoors perekam menulis coors
// preset; GenerateLights perekam mencatat
// m_lightingFromPointLights saat masuk (sudah dikosongkan
// badan), menulis nilai preset, dan pada skrip mutasi
// mengganti m_lightingFromCollision (dibaca
// GetLightingFromCol sesudahnya). Perekam lain hanya
// mencatat argumen persis (this/slot/entitas ditag
// identitas fixture); tidak ada ped/pickup/weaponinfo/
// world/RW hidup -- semua yang disentuh badan adalah log
// perekam + ped/matrix/weaponInfo/aPickUps/tabel ammo/
// Scene fabrikasi. Model-check hadir+absen per skrip
// memastikan kedua sisi yang sama-sama no-op tidak lulus
// diam-diam. Cabang yang sengaja tidak dibandingkan:
// weaponType di luar tabel AmmoForWeapon_OnStreet
// fabrikasi (baca di luar array), modelId dari
// GetWeaponInfo null (deref tanpa cek di kedua sisi,
// TERAMATI di source), jarak NaN (sqrt NaN < 5.5 false di
// kedua sisi tapi presisi sqrt antar compiler belum tentu
// identik di dekat batas selain nilai eksak yang dipakai).
//
// Klaim file ini: 3 simbol, 3 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger +
// ledger/status-overrides.csv + seluruh native/tests/*.cpp
// dengan regex gen_includes.py saat file ini ditulis: sisa
// belum-terklaim 1.426 baris / 1.402 nama unik; sesudah
// file ini 1.423 baris / 1.399 nama), dipanggil literal di
// body case-nya pada cabang pembentuk badannya:
//   w105_ped_money   CPed::CreateDeadPedMoney 0x3E8A00
//   w105_ped_weapons CPed::CreateDeadPedWeaponPickups
//                    0x3E8BD8
//   w105_ped_light   CPed::SetupLighting 0x4F5B14
//
// Cakupan cabang:
// - Money: steal 0/1/2, mutasi type/money di steal,
//   pedType 6/18/19 terblokir vs 5/20/-1 lolos,
//   CharCreatedBy 2 tanpa/dengan bHasAlreadyBeenRecorded,
//   bInVehicle, money 9/10/65535, posisi transform vs
//   matrix, money dikosongkan sesudah CreateSomeMoney.
// - Weapons: gate bInVehicle/bDoesntDropWeaponsWhenDead
//   (ClearWeapons absen), slot unarmed/detonator/ammo-0
//   non-melee dilewati, ammo-0 melee diproses, cap
//   street>>1 (di atas/sama/di bawah, ammo negatif),
//   merge type4+model sama+jarak<5.5 (termasuk entri
//   terakhir 618, batas tepat 5.5 tidak merge, modelId
//   terpotong uint16 tidak cocok), persist type 0x16 vs
//   4, recompute modelId panggilan kedua, mutasi slot
//   berikutnya di GenerateNewOne, posisi matrix,
//   ClearWeapons terakhir.
// - Lighting: scorched (return 0, tanpa GenerateLights/
//   GetLightingFromCol/SetLightColours, pointLights tak
//   disentuh), normal (urutan dispatch, pointLights
//   dikosongkan sebelum GenerateLights, rumus mult,
//   return 1), mult 0/negatif, col 0/1, mutasi
//   lightingFromCollision, posisi matrix, flag fisik lain
//   tanpa bit scorched.
//
// Kalau slot GOT sink/global wajib case mana pun tidak ada
// di salah satu DSO (panggilan langsung / nama slot di luar
// kandidat), setup case itu gagal eksplisit: klaim tidak
// diturunkan ke bukti state-akhir saja dan simbol tetap
// reversed.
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

namespace wave105 {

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
struct Vec3 {
    float x, y, z;
};
std::string vnum(Vec3 v) {
    return "(" + fnum(v.x) + "," + fnum(v.y) + "," + fnum(v.z) + ")";
}

// Layout TERAMATI source/game/Peds/Ped.h + Core/Placeable.h
// + Core/Entity.h: CPed 0x9C8; m_transform.m_translate
// 0x8, m_pMat 0x18 (CMatrix tx 0x30); m_nPhysicalFlags
// 0x64 (bRenderScorched bit29); m_lightingFromCollision
// 0x188, m_lightingFromPointLights 0x18C; CharCreatedBy
// 0x548; m_nPedFlags 0x584 (word0 bInVehicle bit8, word1
// bHasAlreadyBeenRecorded bit13, word2
// bDoesntDropWeaponsWhenDead bit9, word3
// bDeathPickupsPersist bit20); m_nPedType 0x720;
// m_WeaponSlots 0x730 stride 0x20 (m_eWeaponType 0,
// m_nAmmoTotal 0xC); m_MoneyCarried 0x932 uint16.
// CPickups::aPickUps stride 0x24, 0x26B entri (ammo field
// +0xC int32, coors terkompresi +0x14/+0x16 int16,
// +0x18 half, modelId +0x1C uint16, type +0x20 uint8).
constexpr size_t kPedSize = 0x9C8;
constexpr size_t kSlotsOff = 0x730;
constexpr size_t kSlotStride = 0x20;
constexpr int kPickups = 0x26B;
constexpr size_t kPickupStride = 0x24;

struct Fixture {
    alignas(16) unsigned char ped[kPedSize];
    alignas(16) unsigned char matrix[0x50];
    alignas(16) unsigned char weaponInfo[0x40];
    alignas(16) unsigned char pickups[kPickups * kPickupStride];
    alignas(16) unsigned char rpWorld[0x40];
    uint16_t ammoStreet[64];
    void* scenePtr;
};
Fixture g_fix[2];
int g_side = 0;

uint8_t g_stealRet = 1;
int g_stealMutate = 0; // 1=type6, 2=money9
bool g_moneyMutate = false;
float g_coorsOut[3] = {8.0f, 16.0f, 23.7f};
int32_t g_modelBase = 1000;
bool g_modelSecondDiff = false;
int g_weaponInfoCalls = 0;
int g_genMutateSlot = -1;
float g_genLightsRet = 2.0f;
float g_pointOut = 0.25f;
float g_colRet = 0.5f;
bool g_genLightsMutateCol = false;
std::vector<int> g_watchPickups;

unsigned char* slotPtr(int side, int idx) {
    return g_fix[side].ped + kSlotsOff + (size_t)idx * kSlotStride;
}
unsigned char* pickupPtr(int side, int idx) {
    return g_fix[side].pickups + (size_t)idx * kPickupStride;
}

std::string tagPtr(const void* p) {
    if (!p) return "null";
    Fixture& F = g_fix[g_side];
    uintptr_t v = reinterpret_cast<uintptr_t>(p);
    auto inside = [&](const unsigned char* base, size_t size) {
        uintptr_t b = reinterpret_cast<uintptr_t>(base);
        return v >= b && v < b + size;
    };
    if (p == F.ped) return "ped";
    if (inside(F.ped + kSlotsOff, 13 * kSlotStride)) {
        size_t off = v - reinterpret_cast<uintptr_t>(F.ped + kSlotsOff);
        if (off % kSlotStride == 0)
            return "slot" + num((long long)(off / kSlotStride));
    }
    if (p == F.matrix) return "matrix";
    if (p == F.weaponInfo) return "weaponInfo";
    if (p == F.rpWorld) return "rpWorld";
    if (inside(F.pickups, sizeof F.pickups)) {
        size_t off = v - reinterpret_cast<uintptr_t>(F.pickups);
        if (off % kPickupStride == 0)
            return "pickup" + num((long long)(off / kPickupStride));
    }
    return "other";
}

void resetRun() { g_out.clear(); }

// ---------------------------------------------------------- recorders
uint8_t rec_Steal() {
    Fixture& F = g_fix[g_side];
    out("CLocalisation::StealFromDeadPed[sink](money=" +
        num(rd<uint16_t>(F.ped, 0x932)) +
        ",type=" + num(rd<int32_t>(F.ped, 0x720)) +
        ")->" + num(g_stealRet));
    if (g_stealMutate == 1) wr<int32_t>(F.ped, 0x720, 6);
    if (g_stealMutate == 2) wr<uint16_t>(F.ped, 0x932, 9);
    return g_stealRet;
}
void rec_CreateSomeMoney(Vec3 pos, int32_t money) {
    Fixture& F = g_fix[g_side];
    out("CPickups::CreateSomeMoney[sink](" + vnum(pos) + "," +
        num(money) +
        ",pedMoney=" + num(rd<uint16_t>(F.ped, 0x932)) + ")");
    if (g_moneyMutate) wr<uint16_t>(F.ped, 0x932, 777);
}
uint8_t rec_IsTypeMelee(void* self) {
    int32_t type = rd<int32_t>(self, 0);
    uint8_t ret = (type == 5 || type == 6) ? 1 : 0;
    out("CWeapon::IsTypeMelee[sink](" + tagPtr(self) +
        ",type=" + num(type) +
        ",ammo=" + num(rd<int32_t>(self, 0xC)) +
        ")->" + num(ret));
    return ret;
}
void rec_CreatePickupCoors(float x, float y, float z, float* ox,
                           float* oy, float* oz) {
    out("CPickups::CreatePickupCoorsCloseToCoors[sink](" +
        vnum(Vec3{x, y, z}) + ")->(" + fnum(g_coorsOut[0]) + "," +
        fnum(g_coorsOut[1]) + "," + fnum(g_coorsOut[2]) + ")");
    *ox = g_coorsOut[0];
    *oy = g_coorsOut[1];
    *oz = g_coorsOut[2];
}
void* rec_GetWeaponInfo(int32_t type, int8_t arg2) {
    Fixture& F = g_fix[g_side];
    ++g_weaponInfoCalls;
    int32_t model = g_modelBase + type;
    if (g_modelSecondDiff && g_weaponInfoCalls % 2 == 0)
        model += 500;
    wr<int32_t>(F.weaponInfo, 0xC, model);
    out("CWeaponInfo::GetWeaponInfo[sink](type=" + num(type) +
        ",arg2=" + num(arg2) + ",call=" + num(g_weaponInfoCalls) +
        ")->weaponInfo,model=" + num(model));
    return F.weaponInfo;
}
int32_t rec_GenerateNewOne(Vec3 pos, uint32_t model, uint8_t type,
                           uint32_t ammo, uint32_t arg5, uint8_t arg6,
                           char* arg7) {
    out("CPickups::GenerateNewOne[sink](" + vnum(pos) +
        ",model=" + num(model) + ",type=" + num(type) +
        ",ammo=" + num((long long)ammo) + ",arg5=" + num(arg5) +
        ",arg6=" + num(arg6) + ",arg7=" + tagPtr(arg7) + ")->4242");
    if (g_genMutateSlot >= 0) {
        unsigned char* slot = slotPtr(g_side, g_genMutateSlot);
        wr<int32_t>(slot, 0, 27);
        wr<int32_t>(slot, 0xC, 33);
        g_genMutateSlot = -1;
    }
    return 4242;
}
std::string slotsSummary(int side) {
    std::string s;
    for (int i = 0; i < 13; ++i) {
        unsigned char* slot = slotPtr(side, i);
        if (i) s += ",";
        s += num(rd<int32_t>(slot, 0)) + ":" +
             num(rd<int32_t>(slot, 0xC));
    }
    return s;
}
void rec_ClearWeapons(void* self) {
    out("CPed::ClearWeapons[sink](" + tagPtr(self) +
        ",slots=" + slotsSummary(g_side) + ")");
}
void rec_ActivateDirectional() {
    out("ActivateDirectional[sink]()");
}
void rec_SetFxEnvMapLightMult(float v) {
    out("CCarFXRenderer::SetFxEnvMapLightMult[sink](" + fnum(v) + ")");
}
void rec_WorldReplaceScorched(void* world, float v) {
    out("WorldReplaceNormalLightsWithScorched[sink](" +
        tagPtr(world) + "," + fnum(v) + ")");
}
float rec_GenerateLights(const Vec3* pos, float* point, void* entity) {
    Fixture& F = g_fix[g_side];
    out("CPointLights::GenerateLightsAffectingObject[sink](" +
        vnum(*pos) + ",pointIn=" + fnum(*point) +
        ",entity=" + tagPtr(entity) + ")->" + fnum(g_genLightsRet) +
        ",pointOut=" + fnum(g_pointOut));
    *point = g_pointOut;
    if (g_genLightsMutateCol) wr<float>(F.ped, 0x188, 0.75f);
    return g_genLightsRet;
}
float rec_GetLightingFromCol(void* self, uint8_t inside) {
    out("CPhysical::GetLightingFromCol[sink](" + tagPtr(self) +
        ",inside=" + num(inside) +
        ",col=" + fnum(rd<float>(self, 0x188)) +
        ")->" + fnum(g_colRet));
    return g_colRet;
}
void rec_SetLightColours(float v) {
    out("SetLightColoursForPedsCarsAndObjects[sink](" + fnum(v) +
        ")");
}

// ------------------------------------------------------------- seeding
uint16_t halfFromFloat(float f) {
    uint32_t bits;
    std::memcpy(&bits, &f, 4);
    uint32_t sign = (bits >> 16) & 0x8000u;
    int exp = (int)((bits >> 23) & 0xFF) - 112;
    uint32_t frac = bits & 0x7FFFFFu;
    if (exp <= 0) return (uint16_t)sign;
    if (exp >= 31) return (uint16_t)(sign | 0x7C00u);
    return (uint16_t)(sign | ((uint32_t)exp << 10) | (frac >> 13));
}
void seedBase(int side) {
    Fixture& F = g_fix[side];
    std::memset(&F, 0, sizeof F);
    wr<float>(F.ped, 0x8, 1.0f);  // transform translate
    wr<float>(F.ped, 0xC, 2.0f);
    wr<float>(F.ped, 0x10, 3.0f);
    wr<float>(F.matrix, 0x30, 10.0f); // matrix tx/ty/tz
    wr<float>(F.matrix, 0x34, 20.0f);
    wr<float>(F.matrix, 0x38, 30.0f);
    wr<float>(F.ped, 0x188, 0.125f); // lightingFromCollision
    wr<float>(F.ped, 0x18C, 9.0f);   // lightingFromPointLights
    F.ped[0x548] = 1;                // CharCreatedBy
    wr<int32_t>(F.ped, 0x720, 4);    // m_nPedType
    wr<uint16_t>(F.ped, 0x932, 100); // m_MoneyCarried
    for (int i = 0; i < 64; ++i) F.ammoStreet[i] = 200;
    F.scenePtr = F.rpWorld;
    g_stealRet = 1;
    g_stealMutate = 0;
    g_moneyMutate = false;
    g_coorsOut[0] = 8.0f;
    g_coorsOut[1] = 16.0f;
    g_coorsOut[2] = 23.7f;
    g_modelBase = 1000;
    g_modelSecondDiff = false;
    g_weaponInfoCalls = 0;
    g_genMutateSlot = -1;
    g_genLightsRet = 2.0f;
    g_pointOut = 0.25f;
    g_colRet = 0.5f;
    g_genLightsMutateCol = false;
    g_watchPickups.clear();
}
void setSlot(int side, int idx, int32_t type, int32_t ammo) {
    unsigned char* slot = slotPtr(side, idx);
    wr<int32_t>(slot, 0, type);
    wr<int32_t>(slot, 0xC, ammo);
}
void setPickup(int side, int idx, uint8_t type, uint16_t model,
               float x, float y, float z, int32_t ammoField) {
    unsigned char* pickup = pickupPtr(side, idx);
    std::memset(pickup, 0, kPickupStride);
    wr<int32_t>(pickup, 0xC, ammoField);
    wr<int16_t>(pickup, 0x14, (int16_t)std::lround(x * 8.0f));
    wr<int16_t>(pickup, 0x16, (int16_t)std::lround(y * 8.0f));
    wr<uint16_t>(pickup, 0x18, halfFromFloat(z * 8.0f));
    wr<uint16_t>(pickup, 0x1C, model);
    pickup[0x20] = type;
}
void setPedFlag(int side, int word, int bit) {
    unsigned char* flags = g_fix[side].ped + 0x584 + word * 4;
    wr<uint32_t>(flags, 0, rd<uint32_t>(flags, 0) | (1u << bit));
}
void dumpPed() {
    Fixture& F = g_fix[g_side];
    out("state money=" + num(rd<uint16_t>(F.ped, 0x932)) +
        " type=" + num(rd<int32_t>(F.ped, 0x720)) +
        " createdBy=" + num(F.ped[0x548]) +
        " pedFlags=" + num(rd<uint32_t>(F.ped, 0x584)) + "/" +
        num(rd<uint32_t>(F.ped, 0x588)) + "/" +
        num(rd<uint32_t>(F.ped, 0x58C)) + "/" +
        num(rd<uint32_t>(F.ped, 0x590)) +
        " physFlags=" + num(rd<uint32_t>(F.ped, 0x64)) +
        " col=" + fnum(rd<float>(F.ped, 0x188)) +
        " point=" + fnum(rd<float>(F.ped, 0x18C)));
}
void dumpSlots() {
    out("state slots=" + slotsSummary(g_side));
}
void dumpWatchPickups() {
    for (int idx : g_watchPickups) {
        unsigned char* pickup = pickupPtr(g_side, idx);
        out("state pickup" + num(idx) +
            " type=" + num(pickup[0x20]) +
            " model=" + num(rd<uint16_t>(pickup, 0x1C)) +
            " ammoField=" + num(rd<int32_t>(pickup, 0xC)));
    }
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

constexpr uint32_t kM_money = 1u << 0;
constexpr uint32_t kM_weapons = 1u << 1;
constexpr uint32_t kM_light = 1u << 2;

struct Sink {
    const char* name;
    void* fn;
    uint32_t mask;
};
const Sink kSinks[] = {
    {"_ZN13CLocalisation16StealFromDeadPedEv",
     reinterpret_cast<void*>(&rec_Steal), kM_money},
    {"_ZN8CPickups15CreateSomeMoneyE7CVectori",
     reinterpret_cast<void*>(&rec_CreateSomeMoney), kM_money},
    {"_ZNK7CWeapon11IsTypeMeleeEv",
     reinterpret_cast<void*>(&rec_IsTypeMelee), kM_weapons},
    {"_ZN8CPickups29CreatePickupCoorsCloseToCoorsEfffPfS0_S0_",
     reinterpret_cast<void*>(&rec_CreatePickupCoors), kM_weapons},
    {"_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea",
     reinterpret_cast<void*>(&rec_GetWeaponInfo), kM_weapons},
    {"_ZN8CPickups14GenerateNewOneE7CVectorjhjjbPc",
     reinterpret_cast<void*>(&rec_GenerateNewOne), kM_weapons},
    {"_ZN4CPed12ClearWeaponsEv",
     reinterpret_cast<void*>(&rec_ClearWeapons), kM_weapons},
    {"_Z19ActivateDirectionalv",
     reinterpret_cast<void*>(&rec_ActivateDirectional), kM_light},
    {"_ZN14CCarFXRenderer20SetFxEnvMapLightMultEf",
     reinterpret_cast<void*>(&rec_SetFxEnvMapLightMult), kM_light},
    {"_Z36WorldReplaceNormalLightsWithScorchedP7RpWorldf",
     reinterpret_cast<void*>(&rec_WorldReplaceScorched), kM_light},
    {"_ZN12CPointLights29GenerateLightsAffectingObjectEPK7CVectorPfP7CEntity",
     reinterpret_cast<void*>(&rec_GenerateLights), kM_light},
    {"_ZNK9CPhysical18GetLightingFromColEb",
     reinterpret_cast<void*>(&rec_GetLightingFromCol), kM_light},
    {"_Z36SetLightColoursForPedsCarsAndObjectsf",
     reinterpret_cast<void*>(&rec_SetLightColours), kM_light},
};

struct Fns {
    void* fn[3][2];
};
const char* const kClaimNames[3] = {
    "_ZN4CPed18CreateDeadPedMoneyEv",
    "_ZN4CPed26CreateDeadPedWeaponPickupsEv",
    "_ZN4CPed13SetupLightingEv",
};

bool setup(dt::Ctx& c, Sides& s, Fns& f, uint32_t want) {
    for (int i = 0; i < 3; ++i) {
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
                    (std::string("w105 slot GOT ") +
                     (side ? "rev " : "orig ") + sink.name)
                        .c_str());
            if (!found) ok = false;
        }
        Fixture& F = g_fix[side];
        struct Global {
            const char* name;
            void* value;
            uint32_t mask;
        };
        const Global globals[] = {
            {"_ZN8CPickups8aPickUpsE", (void*)F.pickups, kM_weapons},
            {"AmmoForWeapon_OnStreet", (void*)F.ammoStreet,
             kM_weapons},
            {"Scene", (void*)&F.scenePtr, kM_light},
        };
        for (const Global& g : globals) {
            if (!(g.mask & want)) continue;
            bool found = false;
            patchName(side, g.name, g.value, found);
            c.check(found,
                    (std::string("w105 slot GOT data ") +
                     (side ? "rev " : "orig ") + g.name)
                        .c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w105 GOT patch sink+global CPed");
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

} // namespace wave105

// ------------------------------------------------------------- cases
DT_TEST(wave105, w105_ped_money,
        "_ZN4CPed18CreateDeadPedMoneyEv") {
    using namespace wave105;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_money)) return;
    using Fn = void (*)(void*);
    auto call = [&](int side) {
        reinterpret_cast<Fn>(f.fn[0][side])(g_fix[side].ped);
        dumpPed();
    };
    script(c,
           {"CLocalisation::StealFromDeadPed[sink](money=100,"
            "type=4)->0",
            "state money=100"},
           {"CreateSomeMoney"},
           "w105 money steal 0 gate pertama",
           [&](int side) {
               g_stealRet = 0;
               call(side);
           });
    script(c,
           {"StealFromDeadPed[sink](money=100,type=4)->1",
            "state money=100 type=6"},
           {"CreateSomeMoney"},
           "w105 money mutasi type di steal dibaca sesudahnya",
           [&](int side) {
               g_stealMutate = 1;
               call(side);
           });
    script(c,
           {"StealFromDeadPed[sink](money=100,type=4)->1",
            "state money=9 type=4"},
           {"CreateSomeMoney"},
           "w105 money mutasi money di steal dibaca sesudahnya",
           [&](int side) {
               g_stealMutate = 2;
               call(side);
           });
    script(c,
           {"type=6)->1\nstate money=100 type=6",
            "type=18)->1\nstate money=100 type=18",
            "type=19)->1\nstate money=100 type=19"},
           {"CreateSomeMoney"},
           "w105 money pedType 6/18/19 mask terblokir",
           [&](int side) {
               for (int t : {6, 18, 19}) {
                   wr<int32_t>(g_fix[side].ped, 0x720, t);
                   call(side);
               }
           });
    script(c,
           {"CPickups::CreateSomeMoney[sink]((1.000000,2.000000,"
            "3.000000),100,pedMoney=100)",
            "state money=0 type=5",
            "state money=0 type=20",
            "state money=0 type=-1"},
           {"money=777"},
           "w105 money type 5/20/-1 lolos posisi transform",
           [&](int side) {
               for (int t : {5, 20, -1}) {
                   wr<int32_t>(g_fix[side].ped, 0x720, t);
                   wr<uint16_t>(g_fix[side].ped, 0x932, 100);
                   call(side);
               }
           });
    script(c,
           {"state money=100 type=4 createdBy=2",
            "CreateSomeMoney[sink]((1.000000,2.000000,3.000000),"
            "100,pedMoney=100)",
            "state money=0 type=4 createdBy=2"},
           {},
           "w105 money createdBy 2 recorded gate",
           [&](int side) {
               g_fix[side].ped[0x548] = 2;
               call(side);
               setPedFlag(side, 1, 13); // bHasAlreadyBeenRecorded
               wr<uint16_t>(g_fix[side].ped, 0x932, 100);
               call(side);
           });
    script(c,
           {"state money=100 type=4 createdBy=1 pedFlags=256/0/0/0"},
           {"CreateSomeMoney"},
           "w105 money bInVehicle gate",
           [&](int side) {
               setPedFlag(side, 0, 8); // bInVehicle
               call(side);
           });
    script(c,
           {"state money=9",
            "CreateSomeMoney[sink]((1.000000,2.000000,3.000000),"
            "10,pedMoney=10)",
            "state money=0",
            "CreateSomeMoney[sink]((10.000000,20.000000,30.000000),"
            "65535,pedMoney=65535)",
            "state money=0 type=4"},
           {},
           "w105 money batas 9/10/65535 matrix kosong sesudah sink",
           [&](int side) {
               wr<uint16_t>(g_fix[side].ped, 0x932, 9);
               call(side);
               wr<uint16_t>(g_fix[side].ped, 0x932, 10);
               call(side);
               wr<void*>(g_fix[side].ped, 0x18,
                         (void*)g_fix[side].matrix);
               wr<uint16_t>(g_fix[side].ped, 0x932, 65535);
               g_stealRet = 2;
               g_moneyMutate = true;
               call(side);
           });
}

DT_TEST(wave105, w105_ped_weapons,
        "_ZN4CPed26CreateDeadPedWeaponPickupsEv") {
    using namespace wave105;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_weapons)) return;
    using Fn = void (*)(void*);
    auto call = [&](int side) {
        reinterpret_cast<Fn>(f.fn[1][side])(g_fix[side].ped);
        dumpPed();
        dumpSlots();
        dumpWatchPickups();
    };
    script(c,
           {"state money=100"},
           {"ClearWeapons", "GenerateNewOne", "IsTypeMelee",
            "CreatePickupCoors", "GetWeaponInfo"},
           "w105 weapons gate inVehicle/dontDrop tanpa ClearWeapons",
           [&](int side) {
               setSlot(side, 0, 22, 50);
               setPedFlag(side, 0, 8); // bInVehicle
               call(side);
               wr<uint32_t>(g_fix[side].ped, 0x584, 0);
               setPedFlag(side, 2, 9); // bDoesntDropWeaponsWhenDead
               call(side);
           });
    script(c,
           {"CWeapon::IsTypeMelee[sink](slot2,type=22,ammo=0)->0",
            "CPed::ClearWeapons[sink](ped,slots=0:0,40:50,22:0,",
            "state slots=0:0,40:50,22:0"},
           {"GenerateNewOne", "CreatePickupCoors", "GetWeaponInfo"},
           "w105 weapons slot kosong unarmed detonator nonmelee",
           [&](int side) {
               setSlot(side, 1, 40, 50); // detonator
               setSlot(side, 2, 22, 0);  // ammo 0 non-melee
               call(side);
           });
    script(c,
           {"CWeapon::IsTypeMelee[sink](slot0,type=5,ammo=0)->1",
            "CPickups::CreatePickupCoorsCloseToCoors[sink]"
            "((1.000000,2.000000,3.000000))->(8.000000,16.000000,"
            "23.700000)",
            "CWeaponInfo::GetWeaponInfo[sink](type=5,arg2=1,call=1)"
            "->weaponInfo,model=1005",
            "CPickups::GenerateNewOne[sink]((8.000000,16.000000,"
            "24.000000),model=1005,type=22,ammo=0,arg5=0,arg6=0,"
            "arg7=null)->4242",
            "model=1022,type=22,ammo=50",
            "model=1023,type=22,ammo=30",
            "model=1025,type=22,ammo=50",
            "model=1024,type=22,ammo=4294967291",
            "CPed::ClearWeapons[sink](ped"},
           {"type=4,ammo"},
           "w105 weapons melee cap persist negatif ClearWeapons akhir",
           [&](int side) {
               setSlot(side, 0, 5, 0);    // melee ammo 0
               setSlot(side, 1, 22, 999); // cap street 101>>1=50
               setSlot(side, 2, 23, 30);  // di bawah cap 100
               setSlot(side, 3, 25, 50);  // sama dengan cap 50
               setSlot(side, 4, 24, -5);  // ammo negatif
               g_fix[side].ammoStreet[22] = 101;
               g_fix[side].ammoStreet[25] = 101;
               setPedFlag(side, 3, 20); // bDeathPickupsPersist
               call(side);
           });
    script(c,
           {"CWeaponInfo::GetWeaponInfo[sink](type=22,arg2=1,call=1)"
            "->weaponInfo,model=1022",
            "CPed::ClearWeapons[sink](ped",
            "state pickup0 type=3 model=1022 ammoField=7",
            "state pickup1 type=4 model=9999 ammoField=11",
            "state pickup2 type=4 model=1022 ammoField=150",
            "state pickup3 type=4 model=1022 ammoField=13"},
           {"GenerateNewOne"},
           "w105 weapons merge dekat pertama saja cap ditambah",
           [&](int side) {
               setSlot(side, 0, 22, 999);
               g_fix[side].ammoStreet[22] = 101;
               // coors out (8,16,24 sesudah +0.3); pickup2 dekat.
               setPickup(side, 0, 3, 1022, 8, 16, 24, 7);
               setPickup(side, 1, 4, 9999, 8, 16, 24, 11);
               setPickup(side, 2, 4, 1022, 9, 16, 24, 100);
               setPickup(side, 3, 4, 1022, 8, 16, 24, 13);
               g_watchPickups = {0, 1, 2, 3};
               call(side);
           });
    script(c,
           {"GenerateNewOne[sink]((0.000000,0.000000,0.000000),"
            "model=1022,type=4,ammo=40",
            "state pickup0 type=4 model=1022 ammoField=100",
            "state pickup0 type=4 model=1022 ammoField=140"},
           {},
           "w105 weapons batas jarak 5.5 tidak merge 5.375 merge",
           [&](int side) {
               setSlot(side, 0, 22, 40);
               g_coorsOut[0] = 0.0f;
               g_coorsOut[1] = 0.0f;
               g_coorsOut[2] = -0.3f; // z akhir 0
               setPickup(side, 0, 4, 1022, 5.5f, 0, 0, 100);
               g_watchPickups = {0};
               call(side);
               setPickup(side, 0, 4, 1022, 5.375f, 0, 0, 100);
               call(side);
           });
    script(c,
           {"state pickup618 type=4 model=1022 ammoField=140",
            "GenerateNewOne[sink]((8.000000,16.000000,24.000000),"
            "model=65541,type=4,ammo=40",
            "state pickup0 type=4 model=5 ammoField=100",
            "GenerateNewOne[sink]((8.000000,16.000000,24.000000),"
            "model=4294967295,type=4,ammo=40",
            "state pickup1 type=4 model=65535 ammoField=100"},
           {},
           "w105 weapons entri terakhir modelId uint16 tak cocok",
           [&](int side) {
               setSlot(side, 0, 22, 40);
               setPickup(side, 618, 4, 1022, 8, 16, 24, 100);
               g_watchPickups = {618};
               call(side);
               g_modelBase = 65541 - 22; // modelId 0x10005
               setPickup(side, 0, 4, 5, 8, 16, 24, 100);
               g_watchPickups = {0};
               call(side);
               g_modelBase = -1 - 22; // modelId -1
               setPickup(side, 1, 4, 65535, 8, 16, 24, 100);
               g_watchPickups = {1};
               call(side);
           });
    script(c,
           {"CWeaponInfo::GetWeaponInfo[sink](type=22,arg2=1,call=1)"
            "->weaponInfo,model=1022",
            "CWeaponInfo::GetWeaponInfo[sink](type=22,arg2=1,call=2)"
            "->weaponInfo,model=1522",
            "GenerateNewOne[sink]((8.000000,16.000000,24.000000),"
            "model=1522,type=4,ammo=40",
            "CreatePickupCoorsCloseToCoors[sink]((10.000000,"
            "20.000000,30.000000))",
            "CWeaponInfo::GetWeaponInfo[sink](type=27,arg2=1,call=3)"
            "->weaponInfo,model=1027",
            "model=1527,type=4,ammo=33",
            "state slots=22:40,27:33"},
           {"model=1022,type=4"},
           "w105 weapons recompute model mutasi slot matrix",
           [&](int side) {
               setSlot(side, 0, 22, 40);
               setSlot(side, 1, 23, 10);
               wr<void*>(g_fix[side].ped, 0x18,
                         (void*)g_fix[side].matrix);
               g_modelSecondDiff = true;
               g_genMutateSlot = 1;
               call(side);
           });
}

DT_TEST(wave105, w105_ped_light,
        "_ZN4CPed13SetupLightingEv") {
    using namespace wave105;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_light)) return;
    using Fn = uint8_t (*)(void*);
    auto call = [&](int side) {
        uint8_t ret =
            reinterpret_cast<Fn>(f.fn[2][side])(g_fix[side].ped);
        out("ret=" + num(ret));
        dumpPed();
    };
    script(c,
           {"ActivateDirectional[sink]()\n"
            "CCarFXRenderer::SetFxEnvMapLightMult[sink](1.000000)\n"
            "WorldReplaceNormalLightsWithScorched[sink](rpWorld,"
            "0.180000)",
            "ret=0",
            "point=9.000000"},
           {"GenerateLights", "GetLightingFromCol",
            "SetLightColours"},
           "w105 light scorched return false point tak disentuh",
           [&](int side) {
               wr<uint32_t>(g_fix[side].ped, 0x64,
                            (1u << 29) | 0x123u);
               call(side);
           });
    script(c,
           {"ActivateDirectional[sink]()\n"
            "CCarFXRenderer::SetFxEnvMapLightMult[sink](1.000000)\n"
            "CPointLights::GenerateLightsAffectingObject[sink]"
            "((1.000000,2.000000,3.000000),pointIn=0.000000,"
            "entity=ped)->2.000000,pointOut=0.250000\n"
            "CPhysical::GetLightingFromCol[sink](ped,inside=1,"
            "col=0.750000)->0.500000\n"
            "CCarFXRenderer::SetFxEnvMapLightMult[sink](1.050000)\n"
            "SetLightColoursForPedsCarsAndObjects[sink](1.050000)",
            "ret=1",
            "col=0.750000 point=0.250000"},
           {"WorldReplaceNormalLightsWithScorched"},
           "w105 light normal urutan rumus mutasi col",
           [&](int side) {
               g_genLightsMutateCol = true;
               call(side);
           });
    script(c,
           {"SetFxEnvMapLightMult[sink](0.000000)",
            "SetLightColoursForPedsCarsAndObjects[sink](0.000000)",
            "SetFxEnvMapLightMult[sink](-1.500000)",
            "SetLightColoursForPedsCarsAndObjects[sink](-1.500000)",
            "ret=1"},
           {"WorldReplaceNormalLightsWithScorched"},
           "w105 light mult nol negatif col 0 dan 1",
           [&](int side) {
               g_genLightsRet = 0.0f;
               g_colRet = 0.0f;
               call(side);
               g_genLightsRet = -1.5f;
               g_colRet = 1.0f;
               call(side);
           });
    script(c,
           {"GenerateLightsAffectingObject[sink]((10.000000,"
            "20.000000,30.000000),pointIn=0.000000,entity=ped)"
            "->3.000000,pointOut=0.250000",
            "SetFxEnvMapLightMult[sink](0.150000)",
            "ret=1"},
           {"WorldReplaceNormalLightsWithScorched"},
           "w105 light matrix flag lain tanpa scorched col 0",
           [&](int side) {
               wr<void*>(g_fix[side].ped, 0x18,
                         (void*)g_fix[side].matrix);
               wr<uint32_t>(g_fix[side].ped, 0x64, 0xDFFFFFFFu);
               g_genLightsRet = 3.0f;
               g_colRet = 0.0f;
               call(side);
           });
}
