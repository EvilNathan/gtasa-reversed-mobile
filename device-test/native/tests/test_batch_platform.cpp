// Differential A/B batch Platform/Input: 31 simbol,
// 6.904 byte, 31 case (satu case per simbol), HEAD
// 19e95df (wave171), verified 12.636/18.265.
// Kelompok pola sama berbagi satu perekam GOT +
// fabrikasi: (a) 10 D0 varian HID 72 byte, (b) daun
// CCheat EndPause/NotWanted/Fat/Muscle/Skinny/
// Parachute/Adrenaline/Driveby, (c) WeaponCheat1-4,
// (d) Suicide/HandleGame/HandleCar/WeaponSlot/
// VehicleCheat, (e) CShopping FindSection/
// GetNextSection, (f) CCarCtrl GetNewVehicle
// DependingOnCarModel/SwitchBetweenPhysicsAndGhost.
// Tiap simbol dipanggil literal di case-nya dan
// dibedakan oracle log+state+model-check hadir/
// absen per skrip (argumen sink, urutan, cabang,
// return, global, hash fabrikasi ternormalisasi).
//
// Audit snapshot HEAD 19e95df (ledger + regex
// DT_TEST gen_includes.py, klaim qualified
// mangled@alamat dihitung, status-overrides saat
// ditulis): Platform/Input 991 baris = 703 verified
// + 288 reversed; sisa belum-terklaim regex 103
// baris reversed; sesudah file ini 72. Keseluruhan
// sisa belum-terklaim 1.287 -> 1.256, cases
// 15.377 -> 15.408, klaim DT_TEST 16.978 -> 17.009
// baris. Case tak-terlihat regex (string-concat
// tanpa koma, temuan wave139) diperiksa ulang:
// hanya 4 case (jpeg_huffman_dct_helpers,
// wanted_crimes, generic_matrix_blend,
// w77_nv_texture); simbol belum-terklaim regex di
// dalamnya hanya jpeg_fdct_float 444,
// jpeg_make_c_derived_tbl 644,
// NvCreateTextureFromHHDDSImage 432 -- tidak ada
// yang diklaim file ini, dan 31 simbol di bawah
// tidak ada di case tak-terlihat mana pun (grep
// nama mangled di tests/*.cpp kosong sebelum file
// ini). Masing-masing tepat 1 baris ledger,
// subsystem Platform/Input, status reversed.
//
// Alasan baru terhadap label blanket hindari
// wave39-171 (CCheat/Shopping/CCarCtrl/HID D0):
// badan-badan ini daun/orkestrasi satu TU yang
// SELURUH callee-nya PLT/GOT (TERAMATI disasm
// ab39a4ce: tidak ada direct bl/b ke simbol lain
// di 31 badan ini; __stack_chk_fail WeaponSlot
// tidak dipatch dan tidak terpicu pada domain
// fabrikasi), jadi perekam GOT kedua DSO +
// fabrikasi ped/kendaraan/widget/model-info/pool/
// baris-file + seed global in-place mengamati
// seluruh badan persis. Isi seberang sink (streaming,
// GiveWeapon, ctor kendaraan, widget, file, sprite,
// free/delete sungguhan) tidak diklaim; perekam
// menggantikannya dengan preset eksplisit di bawah.
// Yang ditolak tetap ditolak: 16 wrapper kendaraan
// CCheat 8 byte + TankerCheat 340 (direct b/bl ke
// VehicleCheat -- direct-bl tidak diklaim, walau
// VehicleCheat sendiri diklaim di sini),
// CCarCtrl::GetAIPlaneToFlyInDirection 4 (direct b
// thunk), CShopping::FindSectionInSection 68
// (ditolak per simbol wave171, tetap tanpa alasan
// baru), CHID/CHIDJoystick/CHIDKeyboard D0 4 byte
// (brk trap), __cxx_global_array_dtor duplikat,
// dan sisa CCarCtrl/CPathFind besar/direct-bl
// (mis. RemoveDistantCars direct-bl
// PossiblyRemoveVehicle, PickNextNodeAccording
// Strategy direct-b chase/follow/randomly).
// CShopping LoadStats/LoadPrices/LoadShop belum
// diklaim batch ini (blanket, bukan ditolak per
// simbol; butuh state file/stat lebih luas).
//
// Bukti badan + divergensi source terbukti disasm
// ab39a4ce (samptest jniLibs, sha256 ab39a4ce...;
// hash terkunci 12527bfd BELUM TERBUKTI untuk
// rincian slot ini), tiga fix source gelombang ini:
// (1) DrivebyCheat: orig 0x3C2D28 cbnz old -> ret,
//     jadi senjata diberikan saat toggle ON;
//     source lama terbalik (memberi saat OFF).
//     Fix Cheat.cpp + host test test_cheat.cpp
//     (lulus: "all cheat tests passed").
// (2) SetHeading (VehicleCheat/TankerCheat): byte
//     +0x5A=(old&7)|0x20 ditulis sesudah cabang
//     matrix/no-matrix merge (orig 0x3C3DF8 /
//     0x3C30A0), bukan hanya tanpa matrix. Fix
//     Cheat.cpp + cek host byte 0x5A jalur matrix.
// (3) SwitchBetweenPhysicsAndGhost: orig 0x3B5B60
//     cmp byte+0x610,#2 / b.ne ret -- hanya
//     createdBy==2 yang lanjut; source lama
//     terbalik (==2 return). Fix CarCtrl.cpp +
//     host test test_car_ctrl.cpp (cek Switch
//     lolos; 3 FAIL UpdateCarCount pre-existing
//     di HEAD integrator, di luar slice ini).
// Divergensi lain yang dinyatakan, bukan fix:
// D0 varian HID orig meng-inline cleanup base
// (vptr base+16, CSprite2dD1(this+0x18),
// numEntries+0xC=0, free(dataPtr+0x10) bila
// non-null, tail operator delete(this); dataPtr/
// numAlloced TIDAK ditulis -- dead store terelisi
// karena objek dihapus), sedangkan D0 rev memanggil
// base D2 rev (sudah verified) yang juga menulis
// dataPtr=null/numAlloced=0. State oracle karena
// itu mengecualikan dua field mati +0x8/+0x10 itu
// (memori sesudah operator delete tidak teramati
// program valid); sink sprite/free/delete dan
// vptr/numEntries dibandingkan persis. Jadwal/
// reload global lain yang tidak diskrip dinyatakan
// di Unchecked.
//
// Semantik perekam/fabrikasi eksplisit: FindPlayerPed
// mengembalikan ped fabrikasi per argumen (-1/1,
// preset null untuk 1); ctor kendaraan men-seed
// field kendaraan dari preset (modelIndex, type
// +0x734, m_pMat, pos, byte +0x5A/+0x800) karena
// isi ctor seberang sink tidak diklaim;
// operator-new mengembalikan kendaraan fabrikasi
// per urutan (preset null hanya untuk tipe yang
// orig memeriksa null sesudah ctor); SetRotate
// menulis pos matrix dari preset; GetSelectedEntry
// menulis teks preset ke buffer; LoadLine
// mengembalikan baris preset per urutan; strncmp/
// strtok/strcasecmp perekam menjalankan semantik
// libc persis (strtok memutasi baris + saved-ptr
// perekam, di-reset per skrip) dan mencatat
// argumen/hasil; calculator/event ctor mengisi
// pola objek stack, Compute menulis pola response.
// Mutasi perekam (sekali per skrip, di sink pemilik
// mode pada hitungan pertama kecuali dinyatakan,
// hasil sink ditangkap sebelum mutasi, pada
// fabrikasi/global klaim yang sedang jalan;
// panggilan kedua memakai fabrikasi sama tanpa
// seed ulang): 1 FindPlayerPed tukar field ped,
// 2 RequestModel tukar status/flags streaming+NV,
// 3 GiveWeapon tukar NV/field ped, 4 SetStatValue
// tukar model ped, 5 GetInputType tukar scroll/
// widget, 6 DeleteWidget tukar scroll/widget,
// 7 CreateList tukar scroll/widget, 8
// GetSelectedEntry tukar widget+slot global,
// 9 LoadLine tukar isi baris berikut, 10 strtok
// tukar baris, 11 operator-new tukar type model-
// info, 12 ctor tukar type/m_pMat kendaraan,
// 13 SetRotate tukar pos matrix, 14 WorldAdd tukar
// type kendaraan, 15 HasCollision tukar status/
// type kendaraan, 16 SetWheelStatus tukar status,
// 17 sprite-dtor tukar dataPtr/numEntries HID,
// 18 free tukar field HID, 19 operator-delete
// tukar field HID, 20 AffectsPed tukar intelligence
// ped, 21 EventGroupAdd tukar byte event+0x4A,
// 22 CheatWantedLevel tukar cheatsActive[73],
// 23 GiveGoodies tukar cheatsActive[79]+MI,
// 24 RebuildPlayer tukar model ped, 25
// EndUserPause tukar preset input-type berikut,
// 26 StartUserPause tukar scroll, 27
// ClearWeaponTarget tukar scroll, 28 LoadAll tukar
// status streaming, 29 SetModelIsDeletable tukar
// status streaming, 30 PlaceOnRoad tukar field
// kendaraan. Reentransi: preset sink+hitungan,
// invokeClaim bersarang sekali (flag reentransi
// g_inClaim disimpan/dipulihkan di invokeClaim
// agar sink luar sesudahnya tetap terekam,
// pelajaran wave167-171); tiap case punya skrip
// mutasi dan/atau reentransi pembeda. Global
// di-seed in-place per sisi (orig base+alamat,
// rev rev_<nama>; statik bNVGoggles/nWeaponSlot
// orig alamat langsung, rev rev_<mangled statik>),
// nilai global disimpan dan dipulihkan utuh
// sesudah case (termasuk rentang array widgets/
// modelInfoPtrs/streaming-info/cheatsActive).
// Setup gagal eksplisit bila fn orig bukan
// base+alamat ledger, slot GOT data/fungsi orig
// tidak menunjuk target ledger, slot global rev
// hilang/menunjuk storage selain rev, atau slot
// sink hilang di salah satu DSO. Asimetri alamat
// fabrikasi/global/stack dinormalisasi ke tag;
// string label/list dibaca isinya.
//
// Unchecked: isi seberang sink tidak diklaim,
// sink memutasi slot GOT itu sendiri, fabrikasi
// beralias satu sama lain (fabrikasi terpisah),
// reentransi lintas klaim, jadwal reload yang
// tidak diskrip (mis. bNVGoggles dibaca ulang
// orig sebelum GiveWeapon dan sebelum xor --
// diskrip lewat mutasi 2/3; CheatLabel/ms_model
// InfoPtrs dibaca sekali per entri), slot GOT/
// global rev di DSO terkunci 12527bfd belum
// teruji, dynamic-init libdtrev dineuter infra.
//
// Klaim file ini: 31 simbol, 31 case, reversed:
//   HID D0 x10 (Amazon/AndroidTV/IOSExtended/
//     IOSSimple/MogaPocket/MogaPro/PS3/Xbox360/
//     Xbox360Standard/KeyboardPC) 72B masing-masing
//   CCheat EndPause 48, NotWanted 56, Fat 72,
//     Muscle 72, Skinny 80, Parachute 72,
//     Adrenaline 92, Driveby 100, WeaponCheat1 704,
//     WeaponCheat2 644, WeaponCheat3 528,
//     WeaponCheat4 180, Suicide 220, HandleGame 216,
//     HandleCar 224, WeaponSlot 724, VehicleCheat
//     1004
//   CShopping FindSection 260, GetNextSection 188
//   CCarCtrl GetNewVehicleDependingOnCarModel 384,
//     SwitchBetweenPhysicsAndGhost 316
// Alamat+mangled persis di tabel kClaims + DT_TEST
// literal per case di bawah.
//
// BELUM TERBUKTI: file ini belum dijalankan di
// perangkat; verified tidak naik karena file ini
// ditulis. Integrator: regen cases.inc/ledger.inc
// lewat device-test/tools/gen_includes.py; case
// yang lulus menaikkan tepat simbol daftarnya.

#define _GNU_SOURCE 1
#include "../framework.h"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <dlfcn.h>
#include <elf.h>
#include <initializer_list>
#include <string>
#include <sys/mman.h>
#include <unistd.h>
#include <utility>
#include <vector>

namespace batch_platform {

// ------------------------------------------------------------- klaim
struct ClaimInfo {
    const char* mangled;
    uintptr_t addr;
    int size;
};
enum Claim {
    kHidAmazon = 0, kHidAndroidTV, kHidIosExt, kHidIosSimple,
    kHidMogaPocket, kHidMogaPro, kHidPs3, kHidXbox360,
    kHidXboxStd, kHidKeyboardPc,
    kEndPause, kNotWanted, kFat, kMuscle, kSkinny,
    kParachute, kAdrenaline, kDriveby,
    kWeapon1, kWeapon2, kWeapon3, kWeapon4,
    kSuicide, kHandleGame, kHandleCar, kWeaponSlot,
    kVehicleCheat, kFindSection, kGetNextSection,
    kGetNewVehicle, kSwitchGhost,
    kNumClaims
};
const ClaimInfo kClaims[kNumClaims] = {
    {"_ZN18CHIDJoystickAmazonD0Ev", 0x3486B4, 72},
    {"_ZN21CHIDJoystickAndroidTVD0Ev", 0x348F50, 72},
    {"_ZN23CHIDJoystickIOSExtendedD0Ev", 0x34962C, 72},
    {"_ZN21CHIDJoystickIOSSimpleD0Ev", 0x349B44, 72},
    {"_ZN22CHIDJoystickMogaPocketD0Ev", 0x34A0B8, 72},
    {"_ZN19CHIDJoystickMogaProD0Ev", 0x34A8D8, 72},
    {"_ZN15CHIDJoystickPS3D0Ev", 0x34B0F8, 72},
    {"_ZN19CHIDJoystickXbox360D0Ev", 0x34B9B8, 72},
    {"_ZN27CHIDJoystickXbox360StandardD0Ev", 0x34C278, 72},
    {"_ZN14CHIDKeyboardPCD0Ev", 0x352018, 72},
    {"_ZN6CCheat8EndPauseEv", 0x3C3EA0, 48},
    {"_ZN6CCheat14NotWantedCheatEv", 0x3C2ACC, 56},
    {"_ZN6CCheat8FatCheatEv", 0x3C23D0, 72},
    {"_ZN6CCheat11MuscleCheatEv", 0x3C2418, 72},
    {"_ZN6CCheat11SkinnyCheatEv", 0x3C2470, 80},
    {"_ZN6CCheat14ParachuteCheatEv", 0x3C29F8, 72},
    {"_ZN6CCheat15AdrenalineCheatEv", 0x3C2CAC, 92},
    {"_ZN6CCheat12DrivebyCheatEv", 0x3C2D08, 100},
    {"_ZN6CCheat12WeaponCheat1Ev", 0x3C1248, 704},
    {"_ZN6CCheat12WeaponCheat2Ev", 0x3C1508, 644},
    {"_ZN6CCheat12WeaponCheat3Ev", 0x3C178C, 528},
    {"_ZN6CCheat12WeaponCheat4Ev", 0x3C199C, 180},
    {"_ZN6CCheat12SuicideCheatEv", 0x3C22A4, 220},
    {"_ZN6CCheat16HandleGameCheatsEv", 0x3C3F20, 216},
    {"_ZN6CCheat14HandleCarCheatEv", 0x3C3FF8, 224},
    {"_ZN6CCheat15WeaponSlotCheatEv", 0x3C30F8, 724},
    {"_ZN6CCheat12VehicleCheatEi", 0x3C3A60, 1004},
    {"_ZN9CShopping11FindSectionEyPKc", 0x42E500, 260},
    {"_ZN9CShopping14GetNextSectionEy", 0x42E604, 188},
    {"_ZN8CCarCtrl32GetNewVehicleDependingOnCarModelEih",
     0x3AADA8, 384},
    {"_ZN8CCarCtrl28SwitchBetweenPhysicsAndGhostEP8CVehicle",
     0x3B5B44, 316},
};

// ------------------------------------------------------------- sink
enum Sink {
    kSFindPed = 0, kSGiveWeapon, kSGiveDelayed, kSSetCurrent,
    kSCheatWanted, kSClearTarget, kSRequestModel, kSLoadAll,
    kSSetDeletable, kSSetTxdDeletable, kSSetStat, kSRebuild,
    kSGetInputType, kSEndPause, kSStartPause, kSGiveGoodies,
    kSDeleteWidget, kSCreateList, kSGetSelected,
    kSCalcCtor, kSCalcDtor, kSCompute, kSEventCtor,
    kSEventDtor, kSAffectsPed, kSEventAdd,
    kSVehNew, kSCtorMonster, kSCtorQuad, kSCtorHeli,
    kSCtorPlane, kSCtorBoat, kSCtorTrain, kSCtorAuto,
    kSCtorBike, kSCtorBmx, kSCtorTrailer, kSSetRotate,
    kSWorldAdd, kSClearSpace, kSPlaceBike, kSPlaceAuto,
    kSHasCollision, kSSetWheel, kSLoadLine, kSStrncmp,
    kSStrtok, kSStrcasecmp, kSSpriteDtor, kSFree, kSOpDelete,
    kNumSinks
};
const char* kSinkNames[kNumSinks] = {
    "FindPed", "GiveWeapon", "GiveDelayed", "SetCurrent",
    "CheatWanted", "ClearTarget", "RequestModel", "LoadAll",
    "SetDeletable", "SetTxdDeletable", "SetStat", "Rebuild",
    "GetInputType", "EndPause", "StartPause", "GiveGoodies",
    "DeleteWidget", "CreateList", "GetSelected",
    "CalcCtor", "CalcDtor", "Compute", "EventCtor",
    "EventDtor", "AffectsPed", "EventAdd",
    "VehNew", "CtorMonster", "CtorQuad", "CtorHeli",
    "CtorPlane", "CtorBoat", "CtorTrain", "CtorAuto",
    "CtorBike", "CtorBmx", "CtorTrailer", "SetRotate",
    "WorldAdd", "ClearSpace", "PlaceBike", "PlaceAuto",
    "HasCollision", "SetWheel", "LoadLine", "Strncmp",
    "Strtok", "Strcasecmp", "SpriteDtor", "Free", "OpDelete",
};

// ------------------------------------------------------------- global
enum Global {
    kGCheats = 0, kGMi, kGTime, kGWidgets, kGLastScroll,
    kGCheatScroll, kGCarScroll, kGLabel, kGPoolPtr,
    kGStreamInfo, kGModelInfo, kGNv, kGSlot, kGVtJoy,
    kGVtKey, kNumGlobals
};
struct GlobalInfo {
    const char* name;      // nama GOT / dynsym orig
    uintptr_t addr;        // alamat storage orig
    const char* revName;   // nama lengkap di libdtrev
    size_t size;           // ukuran storage yang disimpan
    bool got;              // ada slot GOT bernama name
    bool keep = false;     // RO (vtable RELRO): jangan
                           // save/restore (cluster B)
};
const GlobalInfo kGlobals[kNumGlobals] = {
    {"_ZN6CCheat15m_aCheatsActiveE", 0x9768E0,
     "rev__ZN6CCheat15m_aCheatsActiveE", 111, true},
    {"MI_PICKUP_ADRENALINE", 0x886224,
     "rev_MI_PICKUP_ADRENALINE", 2, true},
    {"_ZN6CTimer22m_snTimeInMillisecondsE", 0xBDC558,
     "rev__ZN6CTimer22m_snTimeInMillisecondsE", 4, true},
    {"_ZN15CTouchInterface10m_pWidgetsE", 0x8D2010,
     "rev__ZN15CTouchInterface10m_pWidgetsE", 1520, true},
    {"_ZN15CWidgetListText13m_fLastScrollE", 0x8EA1DC,
     "rev__ZN15CWidgetListText13m_fLastScrollE", 4, true},
    {"_ZN4CPad18m_fLastCheatScrollE", 0x9809B4,
     "rev__ZN4CPad18m_fLastCheatScrollE", 4, true},
    {"_ZN4CPad21m_fLastCarCheatScrollE", 0x9809AC,
     "rev__ZN4CPad21m_fLastCarCheatScrollE", 4, true},
    {"_ZN6CCheat10CheatLabelE", 0x85EC00,
     "rev__ZN6CCheat10CheatLabelE", 888, true},
    {"_ZN6CPools15ms_pVehiclePoolE", 0xBC3BC0,
     "rev__ZN6CPools15ms_pVehiclePoolE", 8, true},
    {"_ZN10CStreaming16ms_aInfoForModelE", 0x8F2184,
     "rev__ZN10CStreaming16ms_aInfoForModelE", 20 * 720, true},
    {"_ZN10CModelInfo16ms_modelInfoPtrsE", 0xB666E0,
     "rev__ZN10CModelInfo16ms_modelInfoPtrsE", 8 * 720, true},
    {"bNVGoggles", 0x976984,
     "rev__ZZN6CCheat12WeaponCheat4EvE10bNVGoggles", 1, false},
    {"nWeaponSlot", 0x85F828,
     "rev__ZN12_GLOBAL__N_111nWeaponSlotE", 4, false},
    {"_ZTV12CHIDJoystick", 0x8250E8,
     "rev__ZTV12CHIDJoystick", 192, true, true},
    {"_ZTV12CHIDKeyboard", 0x825870,
     "rev__ZTV12CHIDKeyboard", 200, true, true},
};

// ---------------------------------------------------- outcome + fake
bool g_inClaim = false;
bool g_inRecorder = false;
// Guard perekam (fix cluster A crash-massal batch34): dipasang
// SEBELUM string log dibangun dan dilepas sesudah lokal string
// hancur, agar alokasi/dealokasi perekam sendiri passthrough ke
// allocator asli, bukan rekursi operator delete/free perekam.
// Dideklarasikan sebelum lokal lain di perekam.
struct RecGuard {
    bool saved;
    RecGuard() : saved(g_inRecorder) { g_inRecorder = true; }
    ~RecGuard() { g_inRecorder = saved; }
};
// Implementasi asli allocator/libc per DSO: nilai slot GOT lama
// saat patch (GotPatch.old di setup), bukan dlsym RTLD_NEXT.
// Passthrough memakai old sisi rev bila ada: kode adapter hidup
// di DSO rev, jadi pasangan alloc/delete adapter harus memakai
// allocator yang sama walau g_side sedang menunjuk sisi orig;
// free/delete badan orig hanya terjadi di dalam claim
// (log+bocor, jangan free FREEBUF/HID fabrikasi).
void* g_realFree[2] = {};
void* g_realOpDelete[2] = {};
void* g_realStrncmp[2] = {};
void* g_realStrtok[2] = {};
void* g_realStrcasecmp[2] = {};
void* realFn(void* perSide[2]) {
    return perSide[1] ? perSide[1] : perSide[0];
}
std::vector<std::string> g_out;
void out(const std::string& s) {
    bool saved = g_inRecorder;
    g_inRecorder = true;
    g_out.push_back(s);
    g_inRecorder = saved;
}
std::string num(long long v) { return std::to_string(v); }
std::string hex32(uint32_t v) {
    char buf[16];
    std::snprintf(buf, sizeof buf, "%08x", v);
    return buf;
}
std::string hex64(uint64_t v) {
    char buf[24];
    std::snprintf(buf, sizeof buf, "%016llx",
                  (unsigned long long)v);
    return buf;
}
uint32_t fbits(float f) {
    uint32_t v;
    std::memcpy(&v, &f, 4);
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
template <typename T>
T& at(void* base, size_t off) {
    return *reinterpret_cast<T*>(
        reinterpret_cast<unsigned char*>(base) + off);
}
template <typename T>
T atC(const void* base, size_t off) {
    return *reinterpret_cast<const T*>(
        reinterpret_cast<const unsigned char*>(base) + off);
}

constexpr size_t kPedSize = 0x800;
constexpr size_t kVehSize = 0xD00;
constexpr size_t kHidSize = 0xA00;
alignas(16) static unsigned char g_ped[2][2][kPedSize];
alignas(16) static unsigned char g_data[2][0x100];
alignas(16) static unsigned char g_intel[2][0x200];
alignas(16) static unsigned char g_pedMat[2][0x50];
alignas(16) static unsigned char g_veh[2][2][kVehSize];
alignas(16) static unsigned char g_vehMat[2][2][0x50];
alignas(16) static unsigned char g_hid[2][2][kHidSize];
alignas(16) static unsigned char g_widget[2][0x100];
alignas(16) static unsigned char g_info[2][212][0x80];
alignas(16) static unsigned char g_col[2][0x40];
alignas(16) static unsigned char g_pool[2][0x20];
static unsigned char g_poolFlags[2][128];
alignas(16) static unsigned char g_line[2][10][128];
static char g_nameBuf[2][128];
alignas(16) static unsigned char g_freeBuf[2][0x40];
alignas(16) static unsigned char g_texBuf[2][0x40];

void* g_global[2][kNumGlobals] = {};
int g_side = 0;
int g_curClaim = 0;
void* g_claimFn[2] = {};
int64_t g_arg0 = 0, g_arg1 = 0;
const char* g_argStr = nullptr;
std::string g_retTag;
int g_count[kNumSinks] = {};
void* g_calcStack[8] = {};
int g_calcDepth = 0;
void* g_eventStack[8] = {};
int g_eventDepth = 0;
char* g_strtokSave = nullptr;

struct Preset {
    int mutateMode = 0;
    bool mutated = false;
    int reenterSink = -1;
    int reenterAt = 1;
    bool reentered = false;
    int inputTypeRet[4] = {0, 0, 0, 0};
    bool findPed1Null = false;
    bool affectsRet = true;
    int hasCollisionRet[4] = {1, 1, 1, 1};
    int selectedRet = 100;
    const char* selectedText = "SLOT";
    const char* lines[10] = {};
    int numLines = 0;
    int vehNewRet[4] = {0, 1, 0, 1};  // indeks veh, -1 null
    int ctorModelIndex = -1;          // -1 = argumen model
    int ctorVehType = 0;
    bool ctorMatNull = false;
    float rotatePos[3] = {100.0f, 200.0f, 300.0f};
    int watchModel = 0x1B0;
    int hidIdx = 0;
};
Preset g_pre;

void fillPattern(unsigned char* p, size_t n, int seed) {
    for (size_t j = 0; j < n; ++j)
        p[j] = (unsigned char)((j * 17 + seed * 41 + 9) & 0xFF);
}
unsigned char* gbase(int side, int i) {
    return reinterpret_cast<unsigned char*>(g_global[side][i]);
}

void seedAll(int side) {
    for (int i = 0; i < 2; ++i) {
        fillPattern(g_ped[side][i], kPedSize, 11 + i);
        fillPattern(g_veh[side][i], kVehSize, 31 + i);
        fillPattern(g_vehMat[side][i], 0x50, 41 + i);
        fillPattern(g_hid[side][i], kHidSize, 51 + i);
        // ped: pos, matrix, intelligence, data, model,
        // heading, flag 0x4B, int 0x7B0.
        at<float>(g_ped[side][i], 0x8) = 10.0f + i;
        at<float>(g_ped[side][i], 0xC) = 20.0f;
        at<float>(g_ped[side][i], 0x10) = 30.0f;
        at<void*>(g_ped[side][i], 0x18) = g_pedMat[side];
        at<unsigned char>(g_ped[side][i], 0x4B) = 0;
        at<void*>(g_ped[side][i], 0x538) = g_intel[side];
        at<void*>(g_ped[side][i], 0x540) = g_data[side];
        at<int32_t>(g_ped[side][i], 0x54C) = 0x32;
        at<float>(g_ped[side][i], 0x6C4) = 0.25f;
        at<int32_t>(g_ped[side][i], 0x7B0) = 0;
        // kendaraan fabrikasi (hasil operator-new / argumen).
        at<void*>(g_veh[side][i], 0x0) = g_texBuf[side];
        at<float>(g_veh[side][i], 0x8) = 1.0f;
        at<float>(g_veh[side][i], 0xC) = 2.0f;
        at<float>(g_veh[side][i], 0x10) = 3.0f;
        at<float>(g_veh[side][i], 0x14) = -7.5f;
        at<void*>(g_veh[side][i], 0x18) = g_vehMat[side][i];
        at<int16_t>(g_veh[side][i], 0x32) = 0x1B0;
        at<unsigned char>(g_veh[side][i], 0x5A) = 0xAB;
        at<unsigned char>(g_veh[side][i], 0x65) = 0x40;
        at<unsigned char>(g_veh[side][i], 0x610) = 2;
        at<int32_t>(g_veh[side][i], 0x684) = -99;
        at<int32_t>(g_veh[side][i], 0x734) = 0;
        at<int32_t>(g_veh[side][i], 0x738) = 0;
        at<unsigned char>(g_veh[side][i], 0x800) = 0x05;
        at<float>(g_vehMat[side][i], 0x30) = 1.0f;
        at<float>(g_vehMat[side][i], 0x34) = 2.0f;
        at<float>(g_vehMat[side][i], 0x38) = 3.0f;
        // objek HID: vptr sentinel, OSArray, sprite.
        at<void*>(g_hid[side][i], 0x0) = g_texBuf[side];
        at<uint32_t>(g_hid[side][i], 0x8) = 7;
        at<uint32_t>(g_hid[side][i], 0xC) = 9;
        at<void*>(g_hid[side][i], 0x10) = g_freeBuf[side];
        at<void*>(g_hid[side][i], 0x18) = g_texBuf[side];
    }
    fillPattern(g_data[side], 0x100, 61);
    at<uint16_t>(g_data[side], 0x48) = 0x00FF;
    fillPattern(g_intel[side], 0x200, 62);
    fillPattern(g_pedMat[side], 0x50, 63);
    at<float>(g_pedMat[side], 0x10) = 0.0f;   // xy
    at<float>(g_pedMat[side], 0x14) = 1.0f;   // yy
    at<float>(g_pedMat[side], 0x18) = 0.0f;   // zy
    at<float>(g_pedMat[side], 0x30) = 10.0f;
    at<float>(g_pedMat[side], 0x34) = 20.0f;
    at<float>(g_pedMat[side], 0x38) = 30.0f;
    fillPattern(g_widget[side], 0x100, 64);
    fillPattern(g_col[side], 0x40, 65);
    at<float>(g_col[side], 0x24) = 2.5f;      // radius
    for (int i = 0; i < 212; ++i) {
        fillPattern(g_info[side][i], 0x80, 70 + (i & 15));
        at<void*>(g_info[side][i], 0x30) = g_col[side];
        at<int32_t>(g_info[side][i], 0x6C) = 0;
        char nm[16];
        std::snprintf(nm, sizeof nm, "MODEL%d", 400 + i);
        std::memset(g_info[side][i] + 0x62, 0, 0x1E);
        std::memcpy(g_info[side][i] + 0x62, nm,
                    std::strlen(nm) + 1);
    }
    fillPattern(g_pool[side], 0x20, 66);
    at<void*>(g_pool[side], 0x0) = g_veh[side][0];
    at<void*>(g_pool[side], 0x8) = g_poolFlags[side];
    at<int32_t>(g_pool[side], 0x10) = 4;
    g_poolFlags[side][0] = 0;
    g_poolFlags[side][1] = 0x80;
    g_poolFlags[side][2] = 0;
    g_poolFlags[side][3] = 0x80;
    for (int i = 4; i < 128; ++i) g_poolFlags[side][i] = 0x80;
    for (int i = 0; i < 10; ++i) {
        std::memset(g_line[side][i], 0, 128);
        if (g_pre.lines[i])
            std::strncpy(reinterpret_cast<char*>(g_line[side][i]),
                         g_pre.lines[i], 127);
    }
    std::memset(g_nameBuf[side], 0, 128);
    fillPattern(g_freeBuf[side], 0x40, 67);
    fillPattern(g_texBuf[side], 0x40, 68);
    // Global in-place.
    unsigned char* cheats = gbase(side, kGCheats);
    for (int i = 0; i < 111; ++i)
        cheats[i] = (unsigned char)((i * 7) & 0xFF);
    cheats[73] = 0;
    cheats[79] = 0;
    cheats[81] = 0;
    at<uint16_t>(gbase(side, kGMi), 0) = 0x1234;
    at<uint32_t>(gbase(side, kGTime), 0) = 0x11223344;
    void** widgets = reinterpret_cast<void**>(gbase(side, kGWidgets));
    for (int i = 0; i < 190; ++i) widgets[i] = nullptr;
    at<float>(gbase(side, kGLastScroll), 0) = 1.5f;
    at<float>(gbase(side, kGCheatScroll), 0) = 2.5f;
    at<float>(gbase(side, kGCarScroll), 0) = 3.5f;
    at<void*>(gbase(side, kGPoolPtr), 0) = g_pool[side];
    unsigned char* sinfo = gbase(side, kGStreamInfo);
    std::memset(sinfo, 0, 20 * 720);
    for (int i = 0; i < 720; ++i) {
        sinfo[i * 20 + 6] = 0;    // m_flags
        sinfo[i * 20 + 0x10] = 1; // m_status
    }
    void** minfo = reinterpret_cast<void**>(gbase(side, kGModelInfo));
    for (int i = 0; i < 720; ++i) minfo[i] = nullptr;
    for (int i = 0; i < 212; ++i) minfo[400 + i] = g_info[side][i];
    *gbase(side, kGNv) = 0;
    at<int32_t>(gbase(side, kGSlot), 0) = -777;
    // CheatLabel tidak di-seed: array asli kedua sisi
    // dibaca apa adanya (isi string dibandingkan).
}

std::string ptrTag(const void* p) {
    if (!p) return "NULL";
    const unsigned char* q =
        reinterpret_cast<const unsigned char*>(p);
    int s = g_side;
    auto range = [&](const unsigned char* base, size_t n,
                     const char* name) -> std::string {
        if (q >= base && q < base + n)
            return std::string(name) +
                   (q == base ? "" : "+" + num(q - base));
        return "";
    };
    std::string r;
    for (int i = 0; i < 2; ++i) {
        if (!(r = range(g_ped[s][i], kPedSize,
                        i ? "PED1" : "PED0")).empty()) return r;
        if (!(r = range(g_veh[s][i], kVehSize,
                        i ? "VEH1" : "VEH0")).empty()) return r;
        if (!(r = range(g_vehMat[s][i], 0x50,
                        i ? "VMAT1" : "VMAT0")).empty()) return r;
        if (!(r = range(g_hid[s][i], kHidSize,
                        i ? "HID1" : "HID0")).empty()) return r;
    }
    if (!(r = range(g_data[s], 0x100, "DATA")).empty()) return r;
    if (!(r = range(g_intel[s], 0x200, "INTEL")).empty()) return r;
    if (!(r = range(g_pedMat[s], 0x50, "PMAT")).empty()) return r;
    if (!(r = range(g_widget[s], 0x100, "WIDGET")).empty()) return r;
    if (!(r = range(g_col[s], 0x40, "COL")).empty()) return r;
    if (!(r = range(g_pool[s], 0x20, "POOL")).empty()) return r;
    if (!(r = range(g_poolFlags[s], 128, "POOLFLAGS")).empty())
        return r;
    if (!(r = range(g_freeBuf[s], 0x40, "FREEBUF")).empty()) return r;
    if (!(r = range(g_texBuf[s], 0x40, "TEXBUF")).empty()) return r;
    if (!(r = range(reinterpret_cast<unsigned char*>(g_nameBuf[s]),
                    128, "NAMEBUF")).empty()) return r;
    for (int i = 0; i < 10; ++i) {
        std::string nm = "LINE" + num(i);
        if (!(r = range(g_line[s][i], 128, nm.c_str())).empty())
            return r;
    }
    for (int i = 0; i < 212; ++i) {
        std::string nm = "INFO" + num(400 + i);
        if (!(r = range(g_info[s][i], 0x80, nm.c_str())).empty())
            return r;
    }
    // Vtable HID: nilai vptr sesudah D0. Wajib sebelum
    // range global: vptr = vtable+16 ada di dalam range
    // global kGVtJoy/kGVtKey (size 192/200), jadi cek
    // range dulu menelan tag jadi GLOBAL13+16/GLOBAL14+16
    // dan model VTJOY+16 tidak pernah hadir (rerun
    // 2026-12-21: 10 case HID fail model hilang, log
    // orig==rev; disasm D0 orig str vptr=GOT _ZTV+16).
    if (q == gbase(s, kGVtJoy) + 16) return "VTJOY+16";
    if (q == gbase(s, kGVtKey) + 16) return "VTKEY+16";
    if (q == gbase(s, kGVtJoy)) return "VTJOY";
    if (q == gbase(s, kGVtKey)) return "VTKEY";
    for (int i = 0; i < kNumGlobals; ++i) {
        std::string nm = "GLOBAL" + num(i);
        if (!(r = range(gbase(s, i), kGlobals[i].size,
                        nm.c_str())).empty()) return r;
    }
    return "asing";
}
std::string strTag(const char* p, size_t maxLen = 96) {
    if (!p) return "NULL";
    std::string r = "\"";
    for (size_t i = 0; i < maxLen && p[i]; ++i) {
        unsigned char ch = (unsigned char)p[i];
        if (ch >= 32 && ch < 127 && ch != '"' && ch != '\\')
            r += (char)ch;
        else {
            char buf[8];
            std::snprintf(buf, sizeof buf, "\\x%02x", ch);
            r += buf;
        }
    }
    return r + "\"";
}
std::string hashMasked(const unsigned char* p, size_t n,
                       std::initializer_list<size_t> maskPtrs) {
    std::vector<unsigned char> copy(p, p + n);
    for (size_t off : maskPtrs)
        if (off + 8 <= n) std::memset(copy.data() + off, 0, 8);
    return hashBytes(copy.data(), n);
}
std::string scrollSnap() {
    return "scroll=" +
           hex32(fbits(at<float>(gbase(g_side, kGLastScroll), 0))) +
           "/" +
           hex32(fbits(at<float>(gbase(g_side, kGCheatScroll), 0))) +
           "/" +
           hex32(fbits(at<float>(gbase(g_side, kGCarScroll), 0)));
}
void dumpState() {
    int s = g_side;
    std::string counts;
    for (int i = 0; i < kNumSinks; ++i)
        if (g_count[i])
            counts += std::string(kSinkNames[i]) + "=" +
                      num(g_count[i]) + ",";
    unsigned char* cheats = gbase(s, kGCheats);
    void** widgets = reinterpret_cast<void**>(gbase(s, kGWidgets));
    unsigned char* sinfo = gbase(s, kGStreamInfo);
    int wm = g_pre.watchModel;
    std::string stream = "watch=none";
    if (wm >= 0 && wm < 720)
        stream = "watch" + num(wm) + "flags=" +
                 num(sinfo[wm * 20 + 6]) + ",status=" +
                 num(sinfo[wm * 20 + 0x10]);
    void** minfo = reinterpret_cast<void**>(gbase(s, kGModelInfo));
    std::string minfoS = "minfo=none";
    if (wm >= 0 && wm < 720 && minfo[wm])
        minfoS = "minfo=" + ptrTag(minfo[wm]) + ",type=" +
                 num(atC<int32_t>(minfo[wm], 0x6C)) + ",name=" +
                 strTag(reinterpret_cast<const char*>(minfo[wm]) +
                        0x62, 32);
    out("state ret=" + g_retTag + " counts{" + counts + "} " +
        "cheats73=" + num(cheats[73]) + ",79=" + num(cheats[79]) +
        ",81=" + num(cheats[81]) + ",hash=" +
        hashBytes(cheats, 111) + " nv=" + num(*gbase(s, kGNv)) +
        " slot=" + num(at<int32_t>(gbase(s, kGSlot), 0)) +
        " mi=" + num(at<uint16_t>(gbase(s, kGMi), 0)) +
        " time=" + hex32(at<uint32_t>(gbase(s, kGTime), 0)) +
        " " + scrollSnap() +
        " widget152=" + ptrTag(widgets[152]) +
        ",154=" + ptrTag(widgets[154]) +
        " poolPtr=" + ptrTag(at<void*>(gbase(s, kGPoolPtr), 0)) +
        " poolSize=" + num(at<int32_t>(g_pool[s], 0x10)) +
        ",poolFlagsHash=" + hashBytes(g_poolFlags[s], 128) +
        " " + stream + " " + minfoS);
    out("ped0 hash=" +
        hashMasked(g_ped[s][0], kPedSize, {0x18, 0x538, 0x540}) +
        " model=" + num(at<int32_t>(g_ped[s][0], 0x54C)) +
        " flag4b=" + num(at<unsigned char>(g_ped[s][0], 0x4B)) +
        " int7b0=" + num(at<int32_t>(g_ped[s][0], 0x7B0)) +
        " heading=" + hex32(fbits(at<float>(g_ped[s][0], 0x6C4))) +
        " dataFlags=" + num(at<uint16_t>(g_data[s], 0x48)) +
        " ped1hash=" +
        hashMasked(g_ped[s][1], kPedSize, {0x18, 0x538, 0x540}));
    for (int i = 0; i < 2; ++i) {
        out("veh" + num(i) + " hash=" +
            hashMasked(g_veh[s][i], kVehSize, {0x0, 0x18}) +
            " mat=" + ptrTag(at<void*>(g_veh[s][i], 0x18)) +
            " pos=" + hex32(fbits(at<float>(g_veh[s][i], 0x8))) +
            "/" + hex32(fbits(at<float>(g_veh[s][i], 0xC))) +
            "/" + hex32(fbits(at<float>(g_veh[s][i], 0x10))) +
            " heading14=" +
            hex32(fbits(at<float>(g_veh[s][i], 0x14))) +
            " modelIdx=" + num(at<int16_t>(g_veh[s][i], 0x32)) +
            " byte5a=" + num(at<unsigned char>(g_veh[s][i], 0x5A)) +
            " byte65=" + num(at<unsigned char>(g_veh[s][i], 0x65)) +
            " byte610=" +
            num(at<unsigned char>(g_veh[s][i], 0x610)) +
            " int684=" + num(at<int32_t>(g_veh[s][i], 0x684)) +
            " type734=" + num(at<int32_t>(g_veh[s][i], 0x734)) +
            " type738=" + num(at<int32_t>(g_veh[s][i], 0x738)) +
            " byte800=" +
            num(at<unsigned char>(g_veh[s][i], 0x800)) +
            " matPos=" +
            hex32(fbits(at<float>(g_vehMat[s][i], 0x30))) + "/" +
            hex32(fbits(at<float>(g_vehMat[s][i], 0x34))) + "/" +
            hex32(fbits(at<float>(g_vehMat[s][i], 0x38))));
    }
    for (int i = 0; i < 2; ++i) {
        // Field mati D0 +0x8/+0x10 dikecualikan (header).
        out("hid" + num(i) + " vptr=" +
            ptrTag(at<void*>(g_hid[s][i], 0x0)) +
            " numEntries=" + num(at<uint32_t>(g_hid[s][i], 0xC)) +
            " hash=" +
            hashMasked(g_hid[s][i],
                       g_curClaim == kHidKeyboardPc ? 0x988 : 0x28,
                       {0x0, 0x8, 0x10, 0x18}));
    }
    std::string lines;
    for (int i = 0; i < g_pre.numLines && i < 10; ++i)
        lines += "line" + num(i) + "=" +
                 strTag(reinterpret_cast<char*>(g_line[s][i])) +
                 ",";
    out("lines " + lines + "strtokSave=" +
        ptrTag(g_strtokSave) +
        " calcDepth=" + num(g_calcDepth) +
        " eventDepth=" + num(g_eventDepth));
}
void invokeClaim() {
    bool saved = g_inClaim;
    g_inClaim = true;
    int s = g_side;
    switch (g_curClaim) {
    case kHidAmazon: case kHidAndroidTV: case kHidIosExt:
    case kHidIosSimple: case kHidMogaPocket: case kHidMogaPro:
    case kHidPs3: case kHidXbox360: case kHidXboxStd:
    case kHidKeyboardPc: {
        using Fn = void (*)(void*);
        reinterpret_cast<Fn>(g_claimFn[s])(g_hid[s][g_pre.hidIdx]);
        g_retTag = "void";
        break;
    }
    case kVehicleCheat: {
        using Fn = void* (*)(int32_t);
        void* r = reinterpret_cast<Fn>(g_claimFn[s])(
            (int32_t)g_arg0);
        g_retTag = ptrTag(r);
        break;
    }
    case kFindSection: {
        using Fn = bool (*)(uint64_t, const char*);
        bool r = reinterpret_cast<Fn>(g_claimFn[s])(
            (uint64_t)g_arg0, g_argStr);
        g_retTag = r ? "true" : "false";
        break;
    }
    case kGetNextSection: {
        using Fn = const char* (*)(uint64_t);
        const char* r = reinterpret_cast<Fn>(g_claimFn[s])(
            (uint64_t)g_arg0);
        g_retTag = ptrTag(r) + strTag(r);
        break;
    }
    case kGetNewVehicle: {
        using Fn = void* (*)(int32_t, uint8_t);
        void* r = reinterpret_cast<Fn>(g_claimFn[s])(
            (int32_t)g_arg0, (uint8_t)g_arg1);
        g_retTag = ptrTag(r);
        break;
    }
    case kSwitchGhost: {
        using Fn = void (*)(void*);
        reinterpret_cast<Fn>(g_claimFn[s])(g_veh[s][0]);
        g_retTag = "void";
        break;
    }
    default: {
        using Fn = void (*)();
        reinterpret_cast<Fn>(g_claimFn[s])();
        g_retTag = "void";
        break;
    }
    }
    g_inClaim = saved;
}

// ---------------------------------------------------------- mutasi
// Mode -> sink pemilik; lihat header. Sekali per skrip.
void doMutate(int mode) {
    g_pre.mutated = true;
    int s = g_side;
    {
        RecGuard recGuard;
        out("mutasi(mode=" + num(mode) + ")");
    }
    switch (mode) {
    case 1:  // FindPlayerPed: field ped yang dibaca sesudahnya
        at<int32_t>(g_ped[s][0], 0x54C) = 0x32;
        at<unsigned char>(g_ped[s][0], 0x4B) = 1;
        at<int32_t>(g_ped[s][0], 0x7B0) = 5;
        at<float>(g_ped[s][0], 0x6C4) = 1.5f;
        break;
    case 2:  // RequestModel: status/flags + NV
        if (g_pre.watchModel >= 0 && g_pre.watchModel < 720) {
            unsigned char* si = gbase(s, kGStreamInfo) +
                                g_pre.watchModel * 20;
            si[6] ^= 2;
            si[0x10] = 0;
        }
        *gbase(s, kGNv) ^= 1;
        break;
    case 3:  // GiveWeapon: NV + field ped
        *gbase(s, kGNv) ^= 1;
        at<int32_t>(g_ped[s][0], 0x54C) = 7;
        break;
    case 4:  // SetStatValue: model ped jadi 0x32 (skip rebuild)
        at<int32_t>(g_ped[s][0], 0x54C) = 0x32;
        break;
    case 5:  // GetInputType: scroll + widget
        at<float>(gbase(s, kGLastScroll), 0) = 9.5f;
        reinterpret_cast<void**>(gbase(s, kGWidgets))[154] =
            g_widget[s];
        break;
    case 6:  // DeleteWidget: scroll + widget entry
        at<float>(gbase(s, kGLastScroll), 0) = 8.5f;
        reinterpret_cast<void**>(gbase(s, kGWidgets))[154] =
            nullptr;
        reinterpret_cast<void**>(gbase(s, kGWidgets))[152] =
            nullptr;
        break;
    case 7:  // CreateList: scroll + widget entry
        at<float>(gbase(s, kGCheatScroll), 0) = 7.5f;
        at<float>(gbase(s, kGCarScroll), 0) = 6.5f;
        reinterpret_cast<void**>(gbase(s, kGWidgets))[154] =
            g_widget[s];
        break;
    case 8:  // GetSelectedEntry: widget + slot (slot ditimpa)
        reinterpret_cast<void**>(gbase(s, kGWidgets))[154] =
            nullptr;
        at<int32_t>(gbase(s, kGSlot), 0) = 4242;
        break;
    case 9:  // LoadLine: isi baris berikut
        if (g_pre.numLines > 1)
            std::strncpy(reinterpret_cast<char*>(g_line[s][1]),
                         "section mutated", 127);
        break;
    case 10:  // strtok: baris yang sedang ditokenisasi
        std::strncpy(reinterpret_cast<char*>(g_line[s][0]),
                     "section mutated", 127);
        break;
    case 11:  // operator-new: type model-info
        if (g_pre.watchModel >= 400 && g_pre.watchModel < 612)
            at<int32_t>(g_info[s][g_pre.watchModel - 400], 0x6C) =
                3;
        break;
    case 12:  // ctor: type + m_pMat kendaraan
        at<int32_t>(g_veh[s][0], 0x734) = 5;
        at<void*>(g_veh[s][0], 0x18) = nullptr;
        break;
    case 13:  // SetRotate: pos matrix (ditambah pos lama)
        at<float>(g_vehMat[s][0], 0x30) = 1000.0f;
        break;
    case 14:  // WorldAdd: type kendaraan
        at<int32_t>(g_veh[s][0], 0x734) = 9;
        break;
    case 15:  // HasCollision: status + type
        at<unsigned char>(g_veh[s][0], 0x5A) =
            (unsigned char)((at<unsigned char>(g_veh[s][0], 0x5A) &
                             7) |
                            (12 << 3));
        at<int32_t>(g_veh[s][0], 0x734) = 9;
        at<int32_t>(g_veh[s][0], 0x738) = 0;
        break;
    case 16:  // SetWheelStatus: status
        at<unsigned char>(g_veh[s][0], 0x5A) =
            (unsigned char)((at<unsigned char>(g_veh[s][0], 0x5A) &
                             7) |
                            (3 << 3));
        break;
    case 17:  // sprite-dtor: dataPtr/numEntries HID
        at<void*>(g_hid[s][0], 0x10) = nullptr;
        at<uint32_t>(g_hid[s][0], 0xC) = 123;
        break;
    case 18:  // free: field HID
        at<uint32_t>(g_hid[s][0], 0xC) = 55;
        at<void*>(g_hid[s][0], 0x10) = g_texBuf[s];
        break;
    case 19:  // operator-delete: field HID
        at<uint32_t>(g_hid[s][0], 0xC) = 66;
        break;
    case 20:  // AffectsPed: intelligence ped
        at<void*>(g_ped[s][0], 0x538) = g_data[s];
        at<uint32_t>(gbase(s, kGTime), 0) = 0x99;
        break;
    case 21:  // EventGroupAdd: byte event (di recorder Add)
        break;
    case 22:  // CheatWantedLevel: cheatsActive[73]
        gbase(s, kGCheats)[73] = 1;
        break;
    case 23:  // GiveGoodies: cheatsActive[79] + MI
        gbase(s, kGCheats)[79] = 1;
        at<uint16_t>(gbase(s, kGMi), 0) = 0x777;
        break;
    case 24:  // RebuildPlayer: model ped
        at<int32_t>(g_ped[s][0], 0x54C) = 0x32;
        break;
    case 25:  // EndUserPause: input-type berikut
        g_pre.inputTypeRet[0] = 1;
        g_pre.inputTypeRet[1] = 1;
        break;
    case 26:  // StartUserPause: scroll
        at<float>(gbase(s, kGLastScroll), 0) = 5.5f;
        break;
    case 27:  // ClearWeaponTarget: scroll
        at<float>(gbase(s, kGLastScroll), 0) = 4.5f;
        break;
    case 28:  // LoadAll: status streaming watch
        if (g_pre.watchModel >= 0 && g_pre.watchModel < 720)
            gbase(s, kGStreamInfo)[g_pre.watchModel * 20 + 0x10] =
                0;
        break;
    case 29:  // SetModelIsDeletable: status streaming
        if (g_pre.watchModel >= 0 && g_pre.watchModel < 720)
            gbase(s, kGStreamInfo)[g_pre.watchModel * 20 + 0x10] =
                7;
        break;
    case 30:  // PlaceOnRoad: field kendaraan
        at<int32_t>(g_veh[s][0], 0x734) = 5;
        at<unsigned char>(g_veh[s][0], 0x800) |= 0x40;
        break;
    default:
        break;
    }
}
int mutateSinkForMode(int mode) {
    switch (mode) {
    case 1: return kSFindPed;
    case 2: return kSRequestModel;
    case 3: return kSGiveWeapon;
    case 4: return kSSetStat;
    case 5: return kSGetInputType;
    case 6: return kSDeleteWidget;
    case 7: return kSCreateList;
    case 8: return kSGetSelected;
    case 9: return kSLoadLine;
    case 10: return kSStrtok;
    case 11: return kSVehNew;
    case 12: return -2;  // ctor mana pun
    case 13: return kSSetRotate;
    case 14: return kSWorldAdd;
    case 15: return kSHasCollision;
    case 16: return kSSetWheel;
    case 17: return kSSpriteDtor;
    case 18: return kSFree;
    case 19: return kSOpDelete;
    case 20: return kSAffectsPed;
    case 21: return kSEventAdd;
    case 22: return kSCheatWanted;
    case 23: return kSGiveGoodies;
    case 24: return kSRebuild;
    case 25: return kSEndPause;
    case 26: return kSStartPause;
    case 27: return kSClearTarget;
    case 28: return kSLoadAll;
    case 29: return kSSetDeletable;
    case 30: return -3;  // PlaceOnRoad mana pun
    default: return -1;
    }
}
bool recActive() { return g_inClaim && !g_inRecorder; }
// Dipanggil perekam sesudah log, sebelum return:
// mutasi + reentransi sekali per skrip.
void afterSink(int sink) {
    // Lepas guard perekam selama mutasi/reentransi agar sink
    // klaim bersarang tetap terekam; pulihkan sesudahnya agar
    // lokal string perekam pemanggil hancur di bawah guard.
    bool savedRec = g_inRecorder;
    g_inRecorder = false;
    if (!g_pre.mutated && g_pre.mutateMode) {
        int want = mutateSinkForMode(g_pre.mutateMode);
        bool match = want == sink ||
                     (want == -2 && sink >= kSCtorMonster &&
                      sink <= kSCtorTrailer) ||
                     (want == -3 &&
                      (sink == kSPlaceBike || sink == kSPlaceAuto));
        if (match) doMutate(g_pre.mutateMode);
    }
    if (!g_pre.reentered && g_pre.reenterSink == sink &&
        g_count[sink] == g_pre.reenterAt) {
        g_pre.reentered = true;
        {
            RecGuard recGuard;
            out("reentransi-masuk");
        }
        int savedHid = g_pre.hidIdx;
        if (g_curClaim <= kHidKeyboardPc) g_pre.hidIdx = 1;
        invokeClaim();
        g_pre.hidIdx = savedHid;
        {
            RecGuard recGuard;
            out("reentransi-selesai");
        }
    }
    g_inRecorder = savedRec;
}
void logSink(int sink, const std::string& args) {
    ++g_count[sink];
    // Argumen args dibangun pemanggil di bawah RecGuard-nya;
    // di sini guard hanya dipasang untuk out() dan dipulihkan
    // (bukan dimatikan) agar temporer args pemanggil hancur
    // sesudah logSink kembali tetap di bawah guard.
    RecGuard recGuard;
    out(std::string(kSinkNames[sink]) + "[sink](" + args + ")");
}

// ---------------------------------------------------------- perekam
void* rec_FindPed(int32_t who) {
    if (!recActive()) return g_ped[g_side][0];
    RecGuard recGuard;
    void* ret = who == 1
                    ? (g_pre.findPed1Null
                           ? nullptr
                           : (void*)g_ped[g_side][1])
                    : (void*)g_ped[g_side][0];
    logSink(kSFindPed, "who=" + num(who) + ",ret=" + ptrTag(ret));
    afterSink(kSFindPed);
    return ret;
}
void rec_GiveWeapon(void* self, int32_t weapon, uint32_t ammo,
                    int32_t flag) {
    if (!recActive()) return;
    RecGuard recGuard;
    logSink(kSGiveWeapon, "this=" + ptrTag(self) +
                              ",weapon=" + num(weapon) +
                              ",ammo=" + num(ammo) +
                              ",flag=" + num(flag));
    afterSink(kSGiveWeapon);
}
void rec_GiveDelayed(void* self, int32_t weapon, uint32_t ammo) {
    if (!recActive()) return;
    RecGuard recGuard;
    logSink(kSGiveDelayed, "this=" + ptrTag(self) +
                               ",weapon=" + num(weapon) +
                               ",ammo=" + num(ammo));
    afterSink(kSGiveDelayed);
}
void rec_SetCurrent(void* self, int32_t weapon) {
    if (!recActive()) return;
    RecGuard recGuard;
    logSink(kSSetCurrent, "this=" + ptrTag(self) +
                              ",weapon=" + num(weapon));
    afterSink(kSSetCurrent);
}
void rec_CheatWanted(void* self, int32_t level) {
    if (!recActive()) return;
    RecGuard recGuard;
    logSink(kSCheatWanted, "this=" + ptrTag(self) +
                               ",level=" + num(level) +
                               ",active73=" +
                               num(gbase(g_side, kGCheats)[73]));
    afterSink(kSCheatWanted);
}
void rec_ClearTarget(void* self) {
    if (!recActive()) return;
    RecGuard recGuard;
    logSink(kSClearTarget, "this=" + ptrTag(self));
    afterSink(kSClearTarget);
}
std::string streamSnap(int32_t model) {
    if (model < 0 || model >= 720) return "stream=none";
    unsigned char* si = gbase(g_side, kGStreamInfo) + model * 20;
    return "streamFlags=" + num(si[6]) +
           ",streamStatus=" + num(si[0x10]);
}
void rec_RequestModel(int32_t model, int32_t flags) {
    if (!recActive()) return;
    RecGuard recGuard;
    logSink(kSRequestModel, "model=" + num(model) +
                                ",flags=" + num(flags) + "," +
                                streamSnap(model) +
                                ",nv=" + num(*gbase(g_side, kGNv)));
    afterSink(kSRequestModel);
}
void rec_LoadAll(int32_t flag) {
    if (!recActive()) return;
    RecGuard recGuard;
    logSink(kSLoadAll, "flag=" + num(flag) + "," +
                           streamSnap(g_pre.watchModel));
    afterSink(kSLoadAll);
}
void rec_SetDeletable(int32_t model) {
    if (!recActive()) return;
    RecGuard recGuard;
    logSink(kSSetDeletable, "model=" + num(model) + "," +
                                streamSnap(model));
    afterSink(kSSetDeletable);
}
void rec_SetTxdDeletable(int32_t model) {
    if (!recActive()) return;
    RecGuard recGuard;
    logSink(kSSetTxdDeletable, "model=" + num(model));
    afterSink(kSSetTxdDeletable);
}
void rec_SetStat(int32_t stat, float value) {
    if (!recActive()) return;
    RecGuard recGuard;
    logSink(kSSetStat, "stat=" + num(stat) +
                           ",value=" + hex32(fbits(value)) +
                           ",pedModel=" +
                           num(at<int32_t>(g_ped[g_side][0], 0x54C)));
    afterSink(kSSetStat);
}
void rec_Rebuild(void* ped, int32_t flag) {
    if (!recActive()) return;
    RecGuard recGuard;
    logSink(kSRebuild, "ped=" + ptrTag(ped) +
                           ",flag=" + num(flag));
    afterSink(kSRebuild);
}
int32_t rec_GetInputType() {
    if (!recActive()) return 0;
    RecGuard recGuard;
    int idx = g_count[kSGetInputType] > 3
                  ? 3
                  : g_count[kSGetInputType];
    int32_t ret = g_pre.inputTypeRet[idx];
    logSink(kSGetInputType, "ret=" + num(ret) + "," + scrollSnap());
    afterSink(kSGetInputType);
    return ret;
}
void rec_EndPause() {
    if (!recActive()) return;
    RecGuard recGuard;
    logSink(kSEndPause, scrollSnap());
    afterSink(kSEndPause);
}
void rec_StartPause() {
    if (!recActive()) return;
    RecGuard recGuard;
    logSink(kSStartPause, scrollSnap());
    afterSink(kSStartPause);
}
void rec_GiveGoodies(uint32_t mi, int32_t a) {
    if (!recActive()) return;
    RecGuard recGuard;
    logSink(kSGiveGoodies, "mi=" + num(mi) + ",a=" + num(a) +
                               ",active79=" +
                               num(gbase(g_side, kGCheats)[79]));
    afterSink(kSGiveGoodies);
}
void rec_DeleteWidget(int32_t id) {
    if (!recActive()) return;
    RecGuard recGuard;
    void** widgets =
        reinterpret_cast<void**>(gbase(g_side, kGWidgets));
    logSink(kSDeleteWidget,
            "id=" + num(id) + "," + scrollSnap() +
                ",widget=" +
                ptrTag(id >= 0 && id < 190 ? widgets[id] : nullptr));
    afterSink(kSDeleteWidget);
}
void rec_CreateList(const char* const* list, int32_t count,
                    int32_t id, int32_t a, int32_t b, int32_t c) {
    if (!recActive()) return;
    RecGuard recGuard;
    std::string items;
    for (int32_t i = 0; i < count && i < 256; ++i) {
        if (i) items += "|";
        items += list ? strTag(list[i], 64) : "NULL";
    }
    logSink(kSCreateList, "count=" + num(count) +
                              ",id=" + num(id) + ",a=" + num(a) +
                              ",b=" + num(b) + ",c=" + num(c) +
                              "," + scrollSnap() +
                              ",items=" + items);
    afterSink(kSCreateList);
}
int32_t rec_GetSelected(void* self, char* buffer) {
    if (!recActive()) return 0;
    RecGuard recGuard;
    int32_t ret = g_pre.selectedRet;
    if (buffer && g_pre.selectedText) {
        size_t n = std::strlen(g_pre.selectedText);
        if (n > 2000) n = 2000;
        std::memcpy(buffer, g_pre.selectedText, n + 1);
    }
    logSink(kSGetSelected, "this=" + ptrTag(self) +
                               ",buffer=STACKBUF" +
                               ",ret=" + num(ret) + ",text=" +
                               strTag(buffer, 64));
    afterSink(kSGetSelected);
    return ret;
}
int stackDepthOf(void** stack, int depth, const void* p) {
    for (int i = depth - 1; i >= 0; --i)
        if (stack[i] == p) return i;
    return -1;
}
void rec_CalcCtor(void* self, const void* entity, float damage,
                  int32_t weapon, int32_t piece, int32_t flag) {
    if (!recActive()) return;
    RecGuard recGuard;
    if (g_calcDepth < 8) g_calcStack[g_calcDepth++] = self;
    fillPattern(reinterpret_cast<unsigned char*>(self), 0x28, 91);
    logSink(kSCalcCtor, "this=CALC" + num(g_calcDepth - 1) +
                            ",entity=" + ptrTag(entity) +
                            ",damage=" + hex32(fbits(damage)) +
                            ",weapon=" + num(weapon) +
                            ",piece=" + num(piece) +
                            ",flag=" + num(flag));
    afterSink(kSCalcCtor);
}
void rec_CalcDtor(void* self) {
    if (!recActive()) return;
    RecGuard recGuard;
    int d = stackDepthOf(g_calcStack, g_calcDepth, self);
    logSink(kSCalcDtor, "this=CALC" + num(d) + ",hash=" +
                            hashBytes(reinterpret_cast<unsigned char*>(
                                          self),
                                      0x28));
    if (d == g_calcDepth - 1) --g_calcDepth;
    afterSink(kSCalcDtor);
}
void rec_Compute(void* self, void* ped, void* response,
                 int32_t flag) {
    if (!recActive()) return;
    RecGuard recGuard;
    int d = stackDepthOf(g_calcStack, g_calcDepth, self);
    long long delta = -999;
    if (g_eventDepth > 0)
        delta = reinterpret_cast<unsigned char*>(response) -
                reinterpret_cast<unsigned char*>(
                    g_eventStack[g_eventDepth - 1]);
    fillPattern(reinterpret_cast<unsigned char*>(response), 0x10,
                92);
    logSink(kSCompute, "this=CALC" + num(d) +
                           ",ped=" + ptrTag(ped) +
                           ",responseDelta=" + num(delta) +
                           ",flag=" + num(flag));
    afterSink(kSCompute);
}
void rec_EventCtor(void* self, void* entity, uint32_t time,
                   int32_t weapon, int32_t piece, int32_t a,
                   int32_t b, int32_t c) {
    if (!recActive()) return;
    RecGuard recGuard;
    if (g_eventDepth < 8) g_eventStack[g_eventDepth++] = self;
    fillPattern(reinterpret_cast<unsigned char*>(self), 0x50, 93);
    at<unsigned char>(self, 0x4A) = 0;
    logSink(kSEventCtor, "this=EVENT" + num(g_eventDepth - 1) +
                             ",entity=" + ptrTag(entity) +
                             ",time=" + hex32(time) +
                             ",weapon=" + num(weapon) +
                             ",piece=" + num(piece) +
                             ",a=" + num(a) + ",b=" + num(b) +
                             ",c=" + num(c));
    afterSink(kSEventCtor);
}
void rec_EventDtor(void* self) {
    if (!recActive()) return;
    RecGuard recGuard;
    int d = stackDepthOf(g_eventStack, g_eventDepth, self);
    logSink(kSEventDtor, "this=EVENT" + num(d) + ",byte4a=" +
                             num(at<unsigned char>(self, 0x4A)) +
                             ",hash=" +
                             hashBytes(reinterpret_cast<unsigned char*>(
                                           self),
                                       0x50));
    if (d == g_eventDepth - 1) --g_eventDepth;
    afterSink(kSEventDtor);
}
int32_t rec_AffectsPed(const void* self, void* ped) {
    if (!recActive()) return 0;
    RecGuard recGuard;
    int d = stackDepthOf(g_eventStack, g_eventDepth, self);
    int32_t ret = g_pre.affectsRet ? 1 : 0;
    logSink(kSAffectsPed, "this=EVENT" + num(d) +
                              ",ped=" + ptrTag(ped) +
                              ",ret=" + num(ret));
    afterSink(kSAffectsPed);
    return ret;
}
void rec_EventAdd(void* self, void* event, int32_t flag) {
    if (!recActive()) return;
    RecGuard recGuard;
    int d = stackDepthOf(g_eventStack, g_eventDepth, event);
    logSink(kSEventAdd, "this=" + ptrTag(self) +
                            ",event=EVENT" + num(d) +
                            ",flag=" + num(flag) + ",byte4a=" +
                            num(at<unsigned char>(event, 0x4A)) +
                            ",hash=" +
                            hashBytes(reinterpret_cast<unsigned char*>(
                                          event),
                                      0x50));
    if (g_pre.mutateMode == 21 && !g_pre.mutated) {
        doMutate(21);
        at<unsigned char>(event, 0x4A) = 9;
    }
    afterSink(kSEventAdd);
}
void* rec_VehNew(uint64_t size) {
    if (!recActive()) return g_veh[g_side][0];
    RecGuard recGuard;
    int idx = g_count[kSVehNew] > 3 ? 3 : g_count[kSVehNew];
    int tag = g_pre.vehNewRet[idx];
    void* ret = tag < 0 ? nullptr : (void*)g_veh[g_side][tag & 1];
    logSink(kSVehNew, "size=" + num((long long)size) +
                          ",ret=" + ptrTag(ret));
    afterSink(kSVehNew);
    return ret;
}
void seedCtorVehicle(void* self, int32_t model) {
    if (!self) return;
    int s = g_side;
    int idx = self == g_veh[s][1] ? 1 : 0;
    at<int16_t>(self, 0x32) = (int16_t)(g_pre.ctorModelIndex >= 0
                                            ? g_pre.ctorModelIndex
                                            : model);
    at<int32_t>(self, 0x734) = g_pre.ctorVehType;
    at<void*>(self, 0x18) =
        g_pre.ctorMatNull ? nullptr : (void*)g_vehMat[s][idx];
    at<float>(self, 0x8) = 1.0f;
    at<float>(self, 0xC) = 2.0f;
    at<float>(self, 0x10) = 3.0f;
    at<unsigned char>(self, 0x5A) = 0xAB;
    at<unsigned char>(self, 0x800) = 0x05;
}
template <int SinkId>
void rec_Ctor(void* self, int32_t model, int32_t createdBy) {
    if (!recActive()) return;
    RecGuard recGuard;
    seedCtorVehicle(self, model);
    logSink(SinkId, "this=" + ptrTag(self) +
                        ",model=" + num(model) +
                        ",createdBy=" + num(createdBy));
    afterSink(SinkId);
}
void rec_CtorAuto(void* self, int32_t model, int32_t createdBy,
                  int32_t extra) {
    if (!recActive()) return;
    RecGuard recGuard;
    seedCtorVehicle(self, model);
    logSink(kSCtorAuto, "this=" + ptrTag(self) +
                            ",model=" + num(model) +
                            ",createdBy=" + num(createdBy) +
                            ",extra=" + num(extra));
    afterSink(kSCtorAuto);
}
void rec_SetRotate(void* self, float x, float y, float z) {
    if (!recActive()) return;
    RecGuard recGuard;
    at<float>(self, 0x30) = g_pre.rotatePos[0];
    at<float>(self, 0x34) = g_pre.rotatePos[1];
    at<float>(self, 0x38) = g_pre.rotatePos[2];
    logSink(kSSetRotate, "this=" + ptrTag(self) +
                             ",x=" + hex32(fbits(x)) +
                             ",y=" + hex32(fbits(y)) +
                             ",z=" + hex32(fbits(z)));
    afterSink(kSSetRotate);
}
void rec_WorldAdd(void* entity) {
    if (!recActive()) return;
    RecGuard recGuard;
    logSink(kSWorldAdd, "entity=" + ptrTag(entity) +
                            ",type734=" +
                            num(atC<int32_t>(entity, 0x734)));
    afterSink(kSWorldAdd);
}
void rec_ClearSpace(const float* pos, void* entity) {
    if (!recActive()) return;
    RecGuard recGuard;
    logSink(kSClearSpace, "pos=" + hex32(fbits(pos[0])) + "/" +
                              hex32(fbits(pos[1])) + "/" +
                              hex32(fbits(pos[2])) +
                              ",entity=" + ptrTag(entity));
    afterSink(kSClearSpace);
}
void rec_PlaceBike(void* self) {
    if (!recActive()) return;
    RecGuard recGuard;
    logSink(kSPlaceBike, "this=" + ptrTag(self));
    afterSink(kSPlaceBike);
}
void rec_PlaceAuto(void* self) {
    if (!recActive()) return;
    RecGuard recGuard;
    logSink(kSPlaceAuto, "this=" + ptrTag(self));
    afterSink(kSPlaceAuto);
}
int32_t rec_HasCollision(const float* pos, int32_t area) {
    if (!recActive()) return 0;
    RecGuard recGuard;
    int idx = g_count[kSHasCollision] > 3
                  ? 3
                  : g_count[kSHasCollision];
    int32_t ret = g_pre.hasCollisionRet[idx];
    // posPtr: orig meneruskan &matrix->pos (VMAT0+48),
    // rev meneruskan temporer CVector by-value EntityPos
    // (ptr stack, nilai sama persis; rerun 2026-12-21 log
    // beda posPtr=VMAT0+48 vs asing, pos bit sama).
    // Normalisasi ke VMAT0+48 hanya bila nilai pos sama
    // persis dengan pos matrix kendaraan; selain itu tag
    // apa adanya (asing tetap terlihat).
    std::string posPtrTag = ptrTag(pos);
    if (posPtrTag == "asing" &&
        pos[0] == at<float>(g_vehMat[g_side][0], 0x30) &&
        pos[1] == at<float>(g_vehMat[g_side][0], 0x34) &&
        pos[2] == at<float>(g_vehMat[g_side][0], 0x38))
        posPtrTag = "VMAT0+48";
    logSink(kSHasCollision,
            "posPtr=" + posPtrTag + ",pos=" +
                hex32(fbits(pos[0])) + "/" + hex32(fbits(pos[1])) +
                "/" + hex32(fbits(pos[2])) +
                ",area=" + num(area) + ",ret=" + num(ret) +
                ",vehStatus=" +
                num(at<unsigned char>(g_veh[g_side][0], 0x5A) >> 3));
    afterSink(kSHasCollision);
    return ret;
}
void rec_SetWheel(void* self, int32_t wheel, uint32_t status) {
    if (!recActive()) return;
    RecGuard recGuard;
    logSink(kSSetWheel, "this=" + ptrTag(self) +
                            ",wheel=" + num(wheel) +
                            ",status=" + num(status));
    afterSink(kSSetWheel);
}
char* rec_LoadLine(uint64_t file) {
    if (!recActive()) return nullptr;
    RecGuard recGuard;
    int idx = g_count[kSLoadLine];
    char* ret = idx < g_pre.numLines && idx < 10
                    ? reinterpret_cast<char*>(g_line[g_side][idx])
                    : nullptr;
    logSink(kSLoadLine, "file=" + hex64(file) +
                            ",ret=" + ptrTag(ret) +
                            ",text=" + strTag(ret));
    afterSink(kSLoadLine);
    return ret;
}
int32_t rec_Strncmp(const char* a, const char* b, uint64_t n) {
    if (!recActive()) {
        // Di luar claim / di dalam perekam: passthrough asli.
        if (void* real = realFn(g_realStrncmp))
            return reinterpret_cast<int32_t (*)(const char*,
                                                const char*,
                                                uint64_t)>(real)(
                a, b, n);
    }
    RecGuard recGuard;
    int32_t ret = 0;
    for (uint64_t i = 0; i < n; ++i) {
        unsigned char ca = a ? (unsigned char)a[i] : 0;
        unsigned char cb = b ? (unsigned char)b[i] : 0;
        if (ca != cb) {
            ret = ca < cb ? -1 : 1;
            break;
        }
        if (!ca) break;
    }
    logSink(kSStrncmp, "a=" + ptrTag(a) + strTag(a, 32) +
                           ",b=" + strTag(b, 32) +
                           ",n=" + num((long long)n) +
                           ",ret=" + num(ret));
    afterSink(kSStrncmp);
    return ret;
}
char* rec_Strtok(char* str, const char* delim) {
    if (!recActive()) {
        // Passthrough asli: saved-ptr libc sendiri, bukan
        // saved-ptr perekam klaim.
        if (void* real = realFn(g_realStrtok))
            return reinterpret_cast<char* (*)(char*, const char*)>(
                real)(str, delim);
    }
    RecGuard recGuard;
    // Semantik strtok libc persis, saved-ptr perekam.
    char* p = str ? str : g_strtokSave;
    char* ret = nullptr;
    if (p) {
        auto isDelim = [&](char ch) {
            for (const char* d = delim; d && *d; ++d)
                if (*d == ch) return true;
            return false;
        };
        while (*p && isDelim(*p)) ++p;
        if (*p) {
            ret = p;
            while (*p && !isDelim(*p)) ++p;
            if (*p) {
                *p = '\0';
                g_strtokSave = p + 1;
            } else {
                g_strtokSave = p;
            }
        } else {
            g_strtokSave = p;
        }
    }
    logSink(kSStrtok, "str=" + ptrTag(str) +
                          ",delim=" + strTag(delim, 16) +
                          ",ret=" + ptrTag(ret) + strTag(ret, 32));
    afterSink(kSStrtok);
    return ret;
}
int32_t rec_Strcasecmp(const char* a, const char* b) {
    if (!recActive()) {
        if (void* real = realFn(g_realStrcasecmp))
            return reinterpret_cast<int32_t (*)(const char*,
                                                const char*)>(real)(
                a, b);
    }
    RecGuard recGuard;
    int32_t ret = 0;
    for (size_t i = 0;; ++i) {
        unsigned char ca = a ? (unsigned char)a[i] : 0;
        unsigned char cb = b ? (unsigned char)b[i] : 0;
        if (ca >= 'A' && ca <= 'Z') ca += 32;
        if (cb >= 'A' && cb <= 'Z') cb += 32;
        if (ca != cb) {
            ret = ca < cb ? -1 : 1;
            break;
        }
        if (!ca) break;
    }
    logSink(kSStrcasecmp, "a=" + strTag(a, 32) +
                              ",b=" + ptrTag(b) + strTag(b, 32) +
                              ",ret=" + num(ret));
    afterSink(kSStrcasecmp);
    return ret;
}
void rec_SpriteDtor(void* self) {
    if (!recActive()) return;
    RecGuard recGuard;
    logSink(kSSpriteDtor, "this=" + ptrTag(self) +
                              ",texture=" +
                              ptrTag(atC<void*>(self, 0)));
    afterSink(kSSpriteDtor);
}
void rec_Free(void* p) {
    if (!recActive()) {
        // Di luar claim / di dalam perekam: passthrough asli
        // (dealokasi adapter sendiri); di dalam claim log lalu
        // bocor, jangan free FREEBUF fabrikasi.
        if (void* real = realFn(g_realFree))
            reinterpret_cast<void (*)(void*)>(real)(p);
        return;
    }
    RecGuard recGuard;
    logSink(kSFree, "ptr=" + ptrTag(p));
    afterSink(kSFree);
}
void rec_OpDelete(void* p) {
    if (!recActive()) {
        if (void* real = realFn(g_realOpDelete))
            reinterpret_cast<void (*)(void*)>(real)(p);
        return;
    }
    RecGuard recGuard;
    logSink(kSOpDelete, "ptr=" + ptrTag(p));
    afterSink(kSOpDelete);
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
            // Hanya slot GOT asli; ABS64 .data.rel.ro (mis.
            // RsGlobal+addend, entri vtable) bukan slot GOT
            // dan tidak di-patch/validasi (cluster C
            // crash-lapis2; pola audioweap/batch4_world).
            unsigned type = ELF64_R_TYPE(rel->r_info);
            if (type != R_AARCH64_JUMP_SLOT &&
                type != R_AARCH64_GLOB_DAT)
                continue;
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
    ~Sides() {
        for (auto& p : patches) p.restore();
    }
};
struct SavedGlobals {
    std::vector<unsigned char> data[2][kNumGlobals];
    // keep = vtable RO di RELRO kedua DSO: tidak pernah
    // di-seed/dimutasi, jadi tidak ada yang dipulihkan;
    // restore memcpy ke halaman RO = SIGSEGV teardown
    // (cluster B crash-lapis2). Skip save+restore,
    // jangan mprotect halaman vtable.
    void save() {
        for (int side = 0; side < 2; ++side)
            for (int i = 0; i < kNumGlobals; ++i) {
                if (kGlobals[i].keep) continue;
                data[side][i].assign(gbase(side, i),
                                     gbase(side, i) +
                                         kGlobals[i].size);
            }
    }
    void restore() {
        for (int side = 0; side < 2; ++side)
            for (int i = 0; i < kNumGlobals; ++i)
                if (!kGlobals[i].keep && !data[side][i].empty())
                    std::memcpy(gbase(side, i), data[side][i].data(),
                                kGlobals[i].size);
    }
};

struct SinkInfo {
    const char* name;
    uintptr_t origTarget;  // 0 = libc eksternal
    void* recorder;
};
bool setup(dt::Ctx& c, Sides& sides, int claim,
           const char* literal) {
    g_curClaim = claim;
    if (std::strcmp(literal, kClaims[claim].mangled) != 0) {
        c.check(false, "bp literal klaim");
        return false;
    }
    g_claimFn[0] = c.origFn(kClaims[claim].mangled);
    g_claimFn[1] = c.revFn(kClaims[claim].mangled);
    if (!g_claimFn[0] || !g_claimFn[1]) {
        c.check(false, "bp fn orig/rev");
        return false;
    }
    uintptr_t base = dsoBase(g_claimFn[0]);
    bool ok = base != 0 &&
              reinterpret_cast<uintptr_t>(g_claimFn[0]) ==
                  base + kClaims[claim].addr;
    c.check(ok, "bp orig alamat ledger");
    if (!ok) return false;
    for (int i = 0; i < kNumGlobals; ++i) {
        g_global[0][i] =
            reinterpret_cast<void*>(base + kGlobals[i].addr);
        g_global[1][i] = c.revNamedFn(kGlobals[i].revName);
        if (!g_global[1][i]) ok = false;
    }
    c.check(ok, "bp global orig/rev");
    if (!ok) return false;
    // Slot GOT data global: orig nama polos semua
    // menunjuk storage orig; rev nama rev_ ada dan
    // semua menunjuk storage rev; nama polos di DSO
    // rev (bila ada) wajib menunjuk storage rev juga.
    for (int i = 0; i < kNumGlobals && ok; ++i) {
        if (!kGlobals[i].got) continue;
        int foundOrig = 0, foundRev = 0;
        for (void** slot : findGotSlots(g_claimFn[0],
                                        kGlobals[i].name)) {
            ++foundOrig;
            if (*slot != g_global[0][i]) ok = false;
        }
        for (void** slot : findGotSlots(g_claimFn[1],
                                        kGlobals[i].revName)) {
            ++foundRev;
            if (*slot != g_global[1][i]) ok = false;
        }
        for (void** slot : findGotSlots(g_claimFn[1],
                                        kGlobals[i].name)) {
            if (*slot != g_global[1][i]) ok = false;
        }
        if (foundOrig < 1 || foundRev < 1) ok = false;
    }
    c.check(ok, "bp slot GOT data global kedua DSO");
    if (!ok) return false;
    const SinkInfo sinks[] = {
        {"_Z13FindPlayerPedi", 0x4EFAE0,
         reinterpret_cast<void*>(&rec_FindPed)},
        {"_ZN4CPed10GiveWeaponE11eWeaponTypejb", 0x59525C,
         reinterpret_cast<void*>(&rec_GiveWeapon)},
        {"_ZN4CPed17GiveDelayedWeaponE11eWeaponTypej", 0x59B62C,
         reinterpret_cast<void*>(&rec_GiveDelayed)},
        {"_ZN4CPed16SetCurrentWeaponE11eWeaponType", 0x59B86C,
         reinterpret_cast<void*>(&rec_SetCurrent)},
        {"_ZN10CPlayerPed16CheatWantedLevelEi", 0x5C7700,
         reinterpret_cast<void*>(&rec_CheatWanted)},
        {"_ZN10CPlayerPed17ClearWeaponTargetEv", 0x5C3228,
         reinterpret_cast<void*>(&rec_ClearTarget)},
        {"_ZN10CStreaming12RequestModelEii", 0x3949E0,
         reinterpret_cast<void*>(&rec_RequestModel)},
        {"_ZN10CStreaming22LoadAllRequestedModelsEb", 0x396B28,
         reinterpret_cast<void*>(&rec_LoadAll)},
        {"_ZN10CStreaming19SetModelIsDeletableEi", 0x399090,
         reinterpret_cast<void*>(&rec_SetDeletable)},
        {"_ZN10CStreaming22SetModelTxdIsDeletableEi", 0x399150,
         reinterpret_cast<void*>(&rec_SetTxdDeletable)},
        {"_ZN6CStats12SetStatValueEtf", 0x4FAA40,
         reinterpret_cast<void*>(&rec_SetStat)},
        {"_ZN8CClothes13RebuildPlayerEP10CPlayerPedb", 0x540CDC,
         reinterpret_cast<void*>(&rec_Rebuild)},
        {"_ZN4CHID12GetInputTypeEv", 0x3472C8,
         reinterpret_cast<void*>(&rec_GetInputType)},
        {"_ZN6CTimer12EndUserPauseEv", 0x504948,
         reinterpret_cast<void*>(&rec_EndPause)},
        {"_ZN6CTimer14StartUserPauseEv", 0x504934,
         reinterpret_cast<void*>(&rec_StartPause)},
        {"_ZN8CPickups29GivePlayerGoodiesWithPickUpMIEti",
         0x3E7098, reinterpret_cast<void*>(&rec_GiveGoodies)},
        {"_ZN15CTouchInterface12DeleteWidgetENS_9WidgetIDsE",
         0x371AA0, reinterpret_cast<void*>(&rec_DeleteWidget)},
        {"_ZN15CTouchInterface20CreateListTextWidgetEPPKciNS_"
         "9WidgetIDsEbbb",
         0x371870, reinterpret_cast<void*>(&rec_CreateList)},
        {"_ZN11CWidgetList16GetSelectedEntryEPc", 0x37A7E8,
         reinterpret_cast<void*>(&rec_GetSelected)},
        {"_ZN28CPedDamageResponseCalculatorC1EPK7CEntityf11"
         "eWeaponType14ePedPieceTypesb",
         0x443B58, reinterpret_cast<void*>(&rec_CalcCtor)},
        {"_ZN28CPedDamageResponseCalculatorD1Ev", 0x443B70,
         reinterpret_cast<void*>(&rec_CalcDtor)},
        {"_ZN28CPedDamageResponseCalculator21"
         "ComputeDamageResponseEP4CPedR18CPedDamageResponseb",
         0x443B74, reinterpret_cast<void*>(&rec_Compute)},
        {"_ZN12CEventDamageC1EP7CEntityj11eWeaponType14"
         "ePedPieceTypeshbb",
         0x444628, reinterpret_cast<void*>(&rec_EventCtor)},
        {"_ZN12CEventDamageD1Ev", 0x4446C8,
         reinterpret_cast<void*>(&rec_EventDtor)},
        {"_ZNK12CEventDamage10AffectsPedEP4CPed", 0x444BAC,
         reinterpret_cast<void*>(&rec_AffectsPed)},
        {"_ZN11CEventGroup3AddER6CEventb", 0x4409A4,
         reinterpret_cast<void*>(&rec_EventAdd)},
        {"_ZN8CVehiclenwEm", 0x6A5858,
         reinterpret_cast<void*>(&rec_VehNew)},
        {"_ZN13CMonsterTruckC1Eih", 0x697D68,
         reinterpret_cast<void*>(&rec_Ctor<kSCtorMonster>)},
        {"_ZN9CQuadBikeC1Eih", 0x69DA18,
         reinterpret_cast<void*>(&rec_Ctor<kSCtorQuad>)},
        {"_ZN5CHeliC1Eih", 0x693764,
         reinterpret_cast<void*>(&rec_Ctor<kSCtorHeli>)},
        {"_ZN6CPlaneC1Eih", 0x698F58,
         reinterpret_cast<void*>(&rec_Ctor<kSCtorPlane>)},
        {"_ZN5CBoatC1Eih", 0x68CC18,
         reinterpret_cast<void*>(&rec_Ctor<kSCtorBoat>)},
        {"_ZN6CTrainC1Eih", 0x69FDF8,
         reinterpret_cast<void*>(&rec_Ctor<kSCtorTrain>)},
        {"_ZN11CAutomobileC1Eihh", 0x66E500,
         reinterpret_cast<void*>(&rec_CtorAuto)},
        {"_ZN5CBikeC1Eih", 0x681404,
         reinterpret_cast<void*>(&rec_Ctor<kSCtorBike>)},
        {"_ZN4CBmxC1Eih", 0x68A7D8,
         reinterpret_cast<void*>(&rec_Ctor<kSCtorBmx>)},
        {"_ZN8CTrailerC1Eih", 0x69E6A4,
         reinterpret_cast<void*>(&rec_Ctor<kSCtorTrailer>)},
        {"_ZN7CMatrix9SetRotateEfff", 0x537AD8,
         reinterpret_cast<void*>(&rec_SetRotate)},
        {"_ZN6CWorld3AddEP7CEntity", 0x507518,
         reinterpret_cast<void*>(&rec_WorldAdd)},
        {"_ZN11CTheScripts26ClearSpaceForMissionEntityERK7"
         "CVectorP7CEntity",
         0x419BE0, reinterpret_cast<void*>(&rec_ClearSpace)},
        {"_ZN5CBike19PlaceOnRoadProperlyEv", 0x6881F0,
         reinterpret_cast<void*>(&rec_PlaceBike)},
        {"_ZN11CAutomobile19PlaceOnRoadProperlyEv", 0x67F698,
         reinterpret_cast<void*>(&rec_PlaceAuto)},
        {"_ZN9CColStore18HasCollisionLoadedERK7CVectori",
         0x3A625C, reinterpret_cast<void*>(&rec_HasCollision)},
        {"_ZN14CDamageManager14SetWheelStatusEij", 0x6909B8,
         reinterpret_cast<void*>(&rec_SetWheel)},
        {"_ZN11CFileLoader8LoadLineEy", 0x4D007C,
         reinterpret_cast<void*>(&rec_LoadLine)},
        {"strncmp", 0, reinterpret_cast<void*>(&rec_Strncmp)},
        {"strtok", 0, reinterpret_cast<void*>(&rec_Strtok)},
        {"strcasecmp", 0,
         reinterpret_cast<void*>(&rec_Strcasecmp)},
        {"_ZN9CSprite2dD1Ev", 0x6ECC8C,
         reinterpret_cast<void*>(&rec_SpriteDtor)},
        {"free", 0, reinterpret_cast<void*>(&rec_Free)},
        {"_ZdlPv", 0, reinterpret_cast<void*>(&rec_OpDelete)},
    };
    for (const SinkInfo& si : sinks) {
        int found[2] = {0, 0};
        for (int side = 0; side < 2; ++side) {
            const std::string names[2] = {
                si.name, std::string("rev_") + si.name};
            for (const std::string& n : names) {
                for (void** slot :
                     findGotSlots(g_claimFn[side], n.c_str())) {
                    ++found[side];
                    if (side == 0 && si.origTarget &&
                        *slot != reinterpret_cast<void*>(
                                     base + si.origTarget))
                        ok = false;
                    bool dup = false;
                    for (auto& p : sides.patches)
                        if (p.slot == slot) dup = true;
                    if (dup) continue;
                    sides.patches.emplace_back();
                    if (!sides.patches.back().apply(slot, si.recorder))
                        ok = false;
                    // Simpan implementasi asli per DSO untuk
                    // passthrough allocator/libc. Nama polos
                    // menang atas rev_: slot polos DSO rev
                    // dipakai adapter sendiri.
                    {
                        void** realSlot = nullptr;
                        if (!std::strcmp(si.name, "free"))
                            realSlot = g_realFree;
                        else if (!std::strcmp(si.name, "_ZdlPv"))
                            realSlot = g_realOpDelete;
                        else if (!std::strcmp(si.name, "strncmp"))
                            realSlot = g_realStrncmp;
                        else if (!std::strcmp(si.name, "strtok"))
                            realSlot = g_realStrtok;
                        else if (!std::strcmp(si.name, "strcasecmp"))
                            realSlot = g_realStrcasecmp;
                        if (realSlot && sides.patches.back().old &&
                            (n == si.name || !realSlot[side]))
                            realSlot[side] =
                                sides.patches.back().old;
                    }
                }
            }
        }
        if (found[0] < 1 || found[1] < 1) {
            c.check(false, (std::string("bp slot GOT sink ") +
                            si.name)
                               .c_str());
            ok = false;
        }
    }
    c.check(ok, "bp GOT patch batch_platform");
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
        Preset lines = g_pre;  // lines/numLines dari pemanggil
        g_pre = Preset{};
        g_pre.lines[0] = lines.lines[0];
        for (int i = 0; i < 10; ++i) g_pre.lines[i] = lines.lines[i];
        g_pre.numLines = lines.numLines;
        for (int i = 0; i < kNumSinks; ++i) g_count[i] = 0;
        g_inClaim = false;
        g_inRecorder = false;
        g_calcDepth = 0;
        g_eventDepth = 0;
        g_strtokSave = nullptr;
        g_retTag = "none";
        seedAll(side);
        fn(side);
        logs[side] = g_out;
    }
    g_pre = Preset{};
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
void invokeDump() {
    invokeClaim();
    dumpState();
}

void runHid(dt::Ctx& c) {
    const char* vt = g_curClaim == kHidKeyboardPc
                         ? "hid0 vptr=VTKEY+16"
                         : "hid0 vptr=VTJOY+16";
    script(c,
           {"SpriteDtor[sink](this=HID0+24,texture=TEXBUF)",
            "Free[sink](ptr=FREEBUF)",
            "OpDelete[sink](ptr=HID0)", vt,
            "hid0 vptr=", "numEntries=0",
            "counts{SpriteDtor=1,Free=1,OpDelete=1,}"},
           {"asing"},
           "bp hid dasar",
           [&](int) { invokeDump(); });
    script(c,
           {"SpriteDtor[sink](this=HID0+24", "numEntries=0",
            "counts{SpriteDtor=1,OpDelete=1,}"},
           {"Free[sink]", "asing"},
           "bp hid dataPtr null",
           [&](int side) {
               at<void*>(g_hid[side][0], 0x10) = nullptr;
               invokeDump();
           });
    script(c,
           {"mutasi(mode=17)", "numEntries=0",
            "counts{SpriteDtor=1,OpDelete=1,}"},
           {"Free[sink]", "asing"},
           "bp hid mutasi sprite",
           [&](int) {
               g_pre.mutateMode = 17;
               invokeDump();
           });
    script(c,
           {"mutasi(mode=18)", "Free[sink](ptr=FREEBUF)",
            "hid0 vptr=", "numEntries=55"},
           {"asing"},
           "bp hid mutasi free",
           [&](int) {
               g_pre.mutateMode = 18;
               invokeDump();
           });
    script(c,
           {"reentransi-masuk", "reentransi-selesai",
            "SpriteDtor[sink](this=HID1+24",
            "OpDelete[sink](ptr=HID1)",
            "counts{SpriteDtor=2,Free=2,OpDelete=2,}"},
           {"asing"},
           "bp hid reentransi sprite",
           [&](int) {
               g_pre.reenterSink = kSSpriteDtor;
               invokeDump();
           });
}

void runEndPause(dt::Ctx& c) {
    script(c,
           {"EndPause[sink](", "GetInputType[sink](ret=0",
            "counts{GetInputType=1,EndPause=1,}"},
           {"ClearTarget[sink]", "FindPed[sink]", "asing"},
           "bp endpause type0",
           [&](int) { invokeDump(); });
    script(c,
           {"GetInputType[sink](ret=1",
            "FindPed[sink](who=-1,ret=PED0)",
            "ClearTarget[sink](this=PED0)"},
           {"asing"},
           "bp endpause type1",
           [&](int) {
               g_pre.inputTypeRet[0] = 1;
               invokeDump();
           });
    script(c,
           {"GetInputType[sink](ret=2", "counts{GetInputType=1"},
           {"ClearTarget[sink]", "asing"},
           "bp endpause type2",
           [&](int) {
               g_pre.inputTypeRet[0] = 2;
               invokeDump();
           });
    script(c,
           {"mutasi(mode=25)", "GetInputType[sink](ret=1",
            "ClearTarget[sink](this=PED0)"},
           {"asing"},
           "bp endpause mutasi endpause",
           [&](int) {
               g_pre.mutateMode = 25;
               invokeDump();
           });
    script(c,
           {"reentransi-masuk", "reentransi-selesai",
            "counts{GetInputType=2,EndPause=2,}"},
           {"asing"},
           "bp endpause reentransi",
           [&](int) {
               g_pre.reenterSink = kSEndPause;
               invokeDump();
           });
}
void runNotWanted(dt::Ctx& c) {
    script(c,
           {"FindPed[sink](who=-1,ret=PED0)",
            "CheatWanted[sink](this=PED0,level=0,active73=0)",
            "cheats73=1"},
           {"asing"},
           "bp notwanted on",
           [&](int side) {
               invokeDump();
               (void)side;
           });
    script(c,
           {"CheatWanted[sink](this=PED0,level=0,active73=2)",
            "cheats73=0"},
           {"asing"},
           "bp notwanted off bukan-nol",
           [&](int side) {
               gbase(side, kGCheats)[73] = 2;
               invokeDump();
           });
    script(c,
           {"mutasi(mode=22)", "cheats73=0"},
           {"asing"},
           "bp notwanted mutasi wanted",
           [&](int) {
               g_pre.mutateMode = 22;
               invokeDump();
           });
    script(c,
           {"reentransi-masuk", "reentransi-selesai",
            "counts{FindPed=2,CheatWanted=2,}", "cheats73=0"},
           {"asing"},
           "bp notwanted reentransi",
           [&](int) {
               g_pre.reenterSink = kSCheatWanted;
               invokeDump();
           });
}
void runStatCheat(dt::Ctx& c) {
    // Fat/Muscle/Skinny berbagi pola; oracle membedakan
    // stat+value persis per simbol.
    const char* first = g_curClaim == kFat
                            ? "SetStat[sink](stat=21,value=447a0000"
                        : g_curClaim == kMuscle
                            ? "SetStat[sink](stat=23,value=447a0000"
                            : "SetStat[sink](stat=21,value=00000000";
    script(c,
           {first, "counts{FindPed=1,SetStat=",
            "ped0 hash="},
           {"Rebuild[sink]", "asing"},
           "bp stat model 0x32 skip rebuild",
           [&](int) { invokeDump(); });
    script(c,
           {first, "Rebuild[sink](ped=PED0,flag=0)",
            "counts{FindPed=2,"},
           {"asing"},
           "bp stat rebuild",
           [&](int side) {
               at<int32_t>(g_ped[side][0], 0x54C) = 7;
               invokeDump();
           });
    if (g_curClaim == kSkinny)
        script(c,
               {"SetStat[sink](stat=23,value=00000000",
                "counts{FindPed=1,SetStat=2,}"},
               {"asing"},
               "bp skinny dua stat",
               [&](int) { invokeDump(); });
    script(c,
           {"mutasi(mode=4)", "counts{FindPed=1,"},
           {"Rebuild[sink]", "asing"},
           "bp stat mutasi setstat",
           [&](int side) {
               at<int32_t>(g_ped[side][0], 0x54C) = 7;
               g_pre.mutateMode = 4;
               invokeDump();
           });
    script(c,
           {"reentransi-masuk", "reentransi-selesai"},
           {"asing"},
           "bp stat reentransi setstat",
           [&](int) {
               g_pre.reenterSink = kSSetStat;
               invokeDump();
           });
}
void runParachute(dt::Ctx& c) {
    script(c,
           {"RequestModel[sink](model=371,flags=2",
            "LoadAll[sink](flag=0",
            "GiveWeapon[sink](this=PED0,weapon=46,ammo=0,flag=1)",
            "SetCurrent[sink](this=PED0,weapon=46)",
            "counts{FindPed=2,GiveWeapon=1,SetCurrent=1,"
            "RequestModel=1,LoadAll=1,}"},
           {"asing"},
           "bp parachute dasar",
           [&](int) { invokeDump(); });
    script(c,
           {"mutasi(mode=2)", "GiveWeapon[sink](this=PED0,weapon=46"},
           {"asing"},
           "bp parachute mutasi request",
           [&](int) {
               g_pre.watchModel = 371;
               g_pre.mutateMode = 2;
               invokeDump();
           });
    script(c,
           {"reentransi-masuk", "reentransi-selesai",
            "counts{FindPed=4,GiveWeapon=2,SetCurrent=2,"
            "RequestModel=2,LoadAll=2,}"},
           {"asing"},
           "bp parachute reentransi request",
           [&](int) {
               g_pre.reenterSink = kSRequestModel;
               invokeDump();
           });
}
void runAdrenaline(dt::Ctx& c) {
    script(c,
           {"GiveGoodies[sink](mi=4660,a=0,active79=1)",
            "cheats73=0,79=1,81=0"},
           {"FindPed[sink]", "asing"},
           "bp adrenaline on",
           [&](int) { invokeDump(); });
    script(c,
           {"FindPed[sink](who=-1,ret=PED0)", "cheats73=0,79=0",
            "dataFlags=253"},
           {"GiveGoodies[sink]", "asing"},
           "bp adrenaline off clear bit1",
           [&](int side) {
               gbase(side, kGCheats)[79] = 3;
               invokeDump();
           });
    script(c,
           {"mutasi(mode=23)", "cheats73=0,79=1", "mi=1911"},
           {"asing"},
           "bp adrenaline mutasi goodies",
           [&](int) {
               g_pre.mutateMode = 23;
               invokeDump();
           });
    script(c,
           {"reentransi-masuk", "reentransi-selesai",
            "counts{FindPed=1,GiveGoodies=1,}", "cheats73=0,79=0"},
           {"asing"},
           "bp adrenaline reentransi goodies",
           [&](int) {
               g_pre.reenterSink = kSGiveGoodies;
               invokeDump();
           });
}
void runDriveby(dt::Ctx& c) {
    script(c,
           {"GiveDelayed[sink](this=PED0,weapon=28,ammo=150)",
            "SetCurrent[sink](this=PED0,weapon=28)",
            "cheats73=0,79=0,81=1"},
           {"asing"},
           "bp driveby on grant",
           [&](int) { invokeDump(); });
    script(c,
           {"cheats73=0,79=0,81=0", "counts{"},
           {"GiveDelayed[sink]", "FindPed[sink]", "asing"},
           "bp driveby off return",
           [&](int side) {
               gbase(side, kGCheats)[81] = 1;
               invokeDump();
           });
    script(c,
           {"FindPed[sink](who=-1,ret=PED0)", "cheats73=0,79=0,81=1"},
           {"GiveDelayed[sink]", "asing"},
           "bp driveby int7b0 nonzero",
           [&](int side) {
               at<int32_t>(g_ped[side][0], 0x7B0) = 9;
               invokeDump();
           });
    script(c,
           {"mutasi(mode=1)", "cheats73=0,79=0,81=1"},
           {"GiveDelayed[sink]", "asing"},
           "bp driveby mutasi findped",
           [&](int) {
               g_pre.mutateMode = 1;
               invokeDump();
           });
    script(c,
           {"reentransi-masuk", "reentransi-selesai",
            "counts{FindPed=3,GiveDelayed=1,SetCurrent=1,}",
            "cheats73=0,79=0,81=0"},
           {"asing"},
           "bp driveby reentransi delayed",
           [&](int) {
               g_pre.reenterSink = kSGiveDelayed;
               invokeDump();
           });
}
void runWeapon(dt::Ctx& c) {
    if (g_curClaim == kWeapon4) {
        script(c,
               {"RequestModel[sink](model=369,flags=2",
                "RequestModel[sink](model=362,flags=2",
                "RequestModel[sink](model=322,flags=2",
                "GiveWeapon[sink](this=PED0,weapon=45,ammo=1,flag=1)",
                "GiveWeapon[sink](this=PED0,weapon=38,ammo=500,flag=1)",
                "GiveWeapon[sink](this=PED0,weapon=11,ammo=0,flag=1)",
                "nv=1",
                "counts{FindPed=3,GiveWeapon=3,RequestModel=3,"
                "LoadAll=1,}"},
               {"SetDeletable[sink]", "asing"},
               "bp weapon4 nv0",
               [&](int) { invokeDump(); });
        script(c,
               {"RequestModel[sink](model=368,flags=2",
                "GiveWeapon[sink](this=PED0,weapon=44,ammo=1,flag=1)",
                "nv=0"},
               {"SetDeletable[sink]", "asing"},
               "bp weapon4 nv1",
               [&](int side) {
                   *gbase(side, kGNv) = 1;
                   invokeDump();
               });
        script(c,
               {"RequestModel[sink](model=369,flags=2",
                "mutasi(mode=2)",
                "GiveWeapon[sink](this=PED0,weapon=44,ammo=1,flag=1)",
                "nv=0"},
               {"asing"},
               "bp weapon4 mutasi request nv dibaca ulang",
               [&](int) {
                   g_pre.watchModel = 369;
                   g_pre.mutateMode = 2;
                   invokeDump();
               });
        script(c,
               {"reentransi-masuk", "reentransi-selesai",
                "counts{FindPed=6,GiveWeapon=6,RequestModel=6,"
                "LoadAll=2,}"},
               {"asing"},
               "bp weapon4 reentransi request",
               [&](int) {
                   g_pre.reenterSink = kSRequestModel;
                   invokeDump();
               });
        return;
    }
    // Tabel persis per simbol (model pertama/terakhir,
    // senjata pertama, deletable pertama/terakhir).
    const char* firstModel = g_curClaim == kWeapon1
                                 ? "RequestModel[sink](model=331,flags=2"
                             : g_curClaim == kWeapon2
                                 ? "RequestModel[sink](model=335,flags=2"
                                 : "RequestModel[sink](model=341,flags=2";
    const char* firstWeapon =
        g_curClaim == kWeapon1
            ? "GiveWeapon[sink](this=PED0,weapon=1,ammo=1,flag=1)"
        : g_curClaim == kWeapon2
            ? "GiveWeapon[sink](this=PED0,weapon=4,ammo=0,flag=1)"
            : "GiveWeapon[sink](this=PED0,weapon=9,ammo=0,flag=1)";
    const char* countsBoth =
        g_curClaim == kWeapon1
            ? "counts{FindPed=21,GiveWeapon=20,RequestModel=10,"
              "LoadAll=1,SetDeletable=9,}"
        : g_curClaim == kWeapon2
            ? "counts{FindPed=19,GiveWeapon=18,RequestModel=9,"
              "LoadAll=1,SetDeletable=9,}"
            : "counts{FindPed=15,GiveWeapon=14,RequestModel=8,"
              "LoadAll=1,SetDeletable=8,}";
    const char* countsSolo =
        g_curClaim == kWeapon1
            ? "counts{FindPed=11,GiveWeapon=10,RequestModel=10,"
              "LoadAll=1,SetDeletable=9,}"
        : g_curClaim == kWeapon2
            ? "counts{FindPed=10,GiveWeapon=9,RequestModel=9,"
              "LoadAll=1,SetDeletable=9,}"
            : "counts{FindPed=8,GiveWeapon=7,RequestModel=8,"
              "LoadAll=1,SetDeletable=8,}";
    script(c, {firstModel, firstWeapon, countsBoth,
               "GiveWeapon[sink](this=PED1,"},
           {"asing"}, "bp weapon dua pemain",
           [&](int) { invokeDump(); });
    script(c, {firstModel, firstWeapon, countsSolo},
           {"this=PED1", "asing"}, "bp weapon pemain1 null",
           [&](int) {
               g_pre.findPed1Null = true;
               invokeDump();
           });
    script(c,
           {"mutasi(mode=3)", firstWeapon},
           {"asing"}, "bp weapon mutasi giveweapon",
           [&](int) {
               g_pre.mutateMode = 3;
               invokeDump();
           });
    script(c,
           {"reentransi-masuk", "reentransi-selesai", firstModel},
           {"asing"}, "bp weapon reentransi request",
           [&](int) {
               g_pre.reenterSink = kSRequestModel;
               invokeDump();
           });
}
void runSuicide(dt::Ctx& c) {
    script(c,
           {"CalcCtor[sink](this=CALC0,entity=NULL,"
            "damage=447a0000,weapon=0,piece=3,flag=0)",
            "EventCtor[sink](this=EVENT0,entity=NULL,"
            "time=11223344,weapon=0,piece=3,a=0,b=0,c=0)",
            "AffectsPed[sink](this=EVENT0,ped=PED0,ret=1)",
            "Compute[sink](this=CALC0,ped=PED0,"
            "responseDelta=64,flag=1)",
            "EventAdd[sink](this=INTEL+200,event=EVENT0,flag=0,"
            "byte4a=111,",
            "EventDtor[sink](this=EVENT0,byte4a=111,",
            "CalcDtor[sink](this=CALC0,",
            "counts{FindPed=3,CalcCtor=1,CalcDtor=1,Compute=1,"
            "EventCtor=1,EventDtor=1,AffectsPed=1,EventAdd=1,}"},
           {"asing"},
           "bp suicide affects",
           [&](int) { invokeDump(); });
    script(c,
           {"AffectsPed[sink](this=EVENT0,ped=PED0,ret=0)",
            "EventAdd[sink](this=INTEL+200,event=EVENT0,flag=0,"
            "byte4a=1,",
            "counts{FindPed=2,"},
           {"Compute[sink]", "asing"},
           "bp suicide tidak affects byte4a",
           [&](int) {
               g_pre.affectsRet = false;
               invokeDump();
           });
    script(c,
           {"mutasi(mode=20)",
            "EventAdd[sink](this=DATA+200,event=EVENT0"},
           {"asing"},
           "bp suicide mutasi affects intelligence",
           [&](int) {
               g_pre.mutateMode = 20;
               invokeDump();
           });
    script(c,
           {"mutasi(mode=21)", "EventDtor[sink](this=EVENT0,byte4a=9,"},
           {"asing"},
           "bp suicide mutasi eventadd",
           [&](int) {
               g_pre.mutateMode = 21;
               invokeDump();
           });
    script(c,
           {"reentransi-masuk", "reentransi-selesai",
            "CalcCtor[sink](this=CALC1,", "EventCtor[sink](this=EVENT1,",
            "counts{FindPed=6,CalcCtor=2,CalcDtor=2,Compute=2,"
            "EventCtor=2,EventDtor=2,AffectsPed=2,EventAdd=2,}"},
           {"asing"},
           "bp suicide reentransi affects",
           [&](int) {
               g_pre.reenterSink = kSAffectsPed;
               invokeDump();
           });
}
void runHandle(dt::Ctx& c) {
    bool game = g_curClaim == kHandleGame;
    int widgetId = game ? 154 : 152;
    script(c,
           {game ? "CreateList[sink](count=" : "CreateList[sink](count=212,",
            game ? ",id=154,a=0,b=0,c=1," : ",id=152,a=1,b=1,c=0,",
            game ? "\"WEAPON1\"" : "\"MODEL400\"",
            game ? "scroll=40200000/40200000/40600000"
                 : "scroll=40600000/40200000/40600000",
            "StartPause[sink]("},
           {"DeleteWidget[sink]", "asing"},
           "bp handle buka",
           [&](int) { invokeDump(); });
    script(c,
           {"DeleteWidget[sink](id=" + num(widgetId) + ",",
            "EndPause[sink](", "GetInputType[sink](ret=0",
            game ? "scroll=3fc00000/3fc00000/40600000"
                 : "scroll=3fc00000/40200000/3fc00000"},
           {"CreateList[sink]", "ClearTarget[sink]", "asing"},
           "bp handle tutup type0",
           [&](int side) {
               reinterpret_cast<void**>(gbase(side, kGWidgets))
                   [widgetId] = g_widget[side];
               invokeDump();
           });
    script(c,
           {"DeleteWidget[sink](id=" + num(widgetId) + ",",
            "GetInputType[sink](ret=1",
            "ClearTarget[sink](this=PED0)"},
           {"CreateList[sink]", "asing"},
           "bp handle tutup type1",
           [&](int side) {
               reinterpret_cast<void**>(gbase(side, kGWidgets))
                   [widgetId] = g_widget[side];
               g_pre.inputTypeRet[0] = 1;
               invokeDump();
           });
    if (!game)
        script(c,
               {"CreateList[sink](count=210,", "\"MODEL401\"",
                "\"MODEL611\""},
               {"\"MODEL400\"", "\"MODEL500\"", "asing"},
               "bp handlecar model null disaring",
               [&](int side) {
                   void** minfo = reinterpret_cast<void**>(
                       gbase(side, kGModelInfo));
                   minfo[400] = nullptr;
                   minfo[500] = nullptr;
                   invokeDump();
               });
    script(c,
           {"mutasi(mode=7)", "StartPause[sink]("},
           {"asing"},
           "bp handle mutasi createlist",
           [&](int) {
               g_pre.mutateMode = 7;
               invokeDump();
           });
    script(c,
           {"reentransi-masuk", "reentransi-selesai",
            "counts{StartPause=2,CreateList=2,}"},
           {"asing"},
           "bp handle reentransi createlist",
           [&](int) {
               g_pre.reenterSink = kSCreateList;
               invokeDump();
           });
}
void runWeaponSlot(dt::Ctx& c) {
    auto withWidget = [&](int side, int selected) {
        reinterpret_cast<void**>(gbase(side, kGWidgets))[154] =
            g_widget[side];
        g_pre.selectedRet = selected;
    };
    script(c,
           {"GetSelected[sink](this=WIDGET,buffer=STACKBUF,ret=100,",
            "DeleteWidget[sink](id=154,",
            "CreateList[sink](count=9,id=151,a=0,b=0,c=1,",
            "\"BRASS KNUCKLES\"", "\"CHAINSAW\"",
            "StartPause[sink](", "slot=0"},
           {"asing"},
           "bp weaponslot 0",
           [&](int side) {
               withWidget(side, 100);
               invokeDump();
           });
    script(c,
           {"CreateList[sink](count=6,id=151,", "\"PARACHUTE\"",
            "\"NIGHT-VISION GOGGLES\"", "slot=8"},
           {"asing"},
           "bp weaponslot 8",
           [&](int side) {
               withWidget(side, 108);
               invokeDump();
           });
    script(c,
           {"CreateList[sink](count=0,id=151,", "slot=10"},
           {"BRASS", "asing"},
           "bp weaponslot out of range",
           [&](int side) {
               withWidget(side, 110);
               invokeDump();
           });
    script(c,
           {"CreateList[sink](count=0,id=151,", "slot=-1"},
           {"asing"},
           "bp weaponslot negatif",
           [&](int side) {
               withWidget(side, 99);
               invokeDump();
           });
    // Semua slot 0..9: daftar persis dibandingkan log
    // kedua sisi; model-check count per slot.
    const int counts[10] = {9, 3, 3, 3, 2, 2, 4, 4, 6, 6};
    for (int slot = 0; slot < 10; ++slot) {
        script(c,
               {"CreateList[sink](count=" + num(counts[slot]) +
                    ",id=151,",
                "slot=" + num(slot)},
               {"asing"}, "bp weaponslot semua slot",
               [&, slot](int side) {
                   withWidget(side, 100 + slot);
                   invokeDump();
               });
    }
    script(c,
           {"mutasi(mode=8)", "slot=0", "widget152=NULL,154=NULL"},
           {"asing"},
           "bp weaponslot mutasi getselected",
           [&](int side) {
               withWidget(side, 100);
               g_pre.mutateMode = 8;
               invokeDump();
           });
    script(c,
           {"reentransi-masuk", "reentransi-selesai",
            "counts{StartPause=2,DeleteWidget=2,CreateList=2,"
            "GetSelected=2,}"},
           {"asing"},
           "bp weaponslot reentransi getselected",
           [&](int side) {
               withWidget(side, 100);
               g_pre.reenterSink = kSGetSelected;
               invokeDump();
           });
}
void runVehicleCheat(dt::Ctx& c) {
    auto base = [&](int side) {
        g_arg0 = 0x1B0;
        g_pre.watchModel = 0x1B0;
        (void)side;
    };
    script(c,
           {"FindPed[sink](who=-1,ret=PED0)",
            "RequestModel[sink](model=432,flags=2,streamFlags=0,"
            "streamStatus=1",
            "LoadAll[sink](flag=0",
            "SetDeletable[sink](model=432",
            "SetTxdDeletable[sink](model=432)",
            "VehNew[sink](size=3016,ret=VEH0)",
            "CtorAuto[sink](this=VEH0,model=432,createdBy=1,extra=1)",
            "SetRotate[sink](this=VMAT0,x=00000000,y=00000000,",
            "WorldAdd[sink](entity=VEH0,type734=0)",
            "ClearSpace[sink](pos=",
            "PlaceAuto[sink](this=VEH0)",
            "state ret=VEH0", "byte5a=35", "int684=1"},
           {"asing"},
           "bp vehiclecheat automobile matrix",
           [&](int side) {
               base(side);
               invokeDump();
           });
    script(c,
           {"state ret=NULL", "counts{FindPed=1,}"},
           {"RequestModel[sink]", "asing"},
           "bp vehiclecheat ped flag 4b",
           [&](int side) {
               base(side);
               at<unsigned char>(g_ped[side][0], 0x4B) = 1;
               invokeDump();
           });
    script(c,
           {"state ret=NULL", "poolSize=60"},
           {"RequestModel[sink]", "asing"},
           "bp vehiclecheat pool penuh",
           [&](int side) {
               base(side);
               at<int32_t>(g_pool[side], 0x10) = 60;
               for (int i = 0; i < 60; ++i) g_poolFlags[side][i] = 0;
               invokeDump();
           });
    script(c,
           {"RequestModel[sink](model=432", "state ret=NULL",
            "watch432flags=0,status=0"},
           {"VehNew[sink]", "asing"},
           "bp vehiclecheat status bukan 1",
           [&](int side) {
               base(side);
               gbase(side, kGStreamInfo)[0x1B0 * 20 + 0x10] = 0;
               invokeDump();
           });
    script(c,
           {"VehNew[sink](size=3016,ret=VEH0)", "state ret=VEH0"},
           {"SetDeletable[sink]", "SetTxdDeletable[sink]", "asing"},
           "bp vehiclecheat flags bit1 skip deletable",
           [&](int side) {
               base(side);
               gbase(side, kGStreamInfo)[0x1B0 * 20 + 6] = 2;
               invokeDump();
           });
    // Switch type model-info: ctor+ukuran persis per tipe.
    struct TypeCase {
        int type;
        const char* ctor;
        const char* size;
    };
    const TypeCase types[] = {
        {1, "CtorMonster[sink](this=VEH0,model=432,createdBy=1)",
         "VehNew[sink](size=3040,ret=VEH0)"},
        {2, "CtorQuad[sink](this=VEH0,model=432,createdBy=1)",
         "VehNew[sink](size=3072,ret=VEH0)"},
        {3, "CtorHeli[sink](this=VEH0,model=432,createdBy=1)",
         "VehNew[sink](size=3168,ret=VEH0)"},
        {4, "CtorPlane[sink](this=VEH0,model=432,createdBy=1)",
         "VehNew[sink](size=3176,ret=VEH0)"},
        {5, "CtorBoat[sink](this=VEH0,model=432,createdBy=1)",
         "VehNew[sink](size=2528,ret=VEH0)"},
        {9, "CtorBike[sink](this=VEH0,model=432,createdBy=1)",
         "VehNew[sink](size=2584,ret=VEH0)"},
        {10, "CtorBmx[sink](this=VEH0,model=432,createdBy=1)",
         "VehNew[sink](size=2624,ret=VEH0)"},
        {11, "CtorTrailer[sink](this=VEH0,model=432,createdBy=1)",
         "VehNew[sink](size=3128,ret=VEH0)"},
        {7, "CtorAuto[sink](this=VEH0,model=432,createdBy=1,extra=1)",
         "VehNew[sink](size=3016,ret=VEH0)"},
    };
    for (const TypeCase& tc : types) {
        script(c, {tc.ctor, tc.size, "state ret=VEH0"},
               {"asing"}, "bp vehiclecheat switch type",
               [&, tc](int side) {
                   base(side);
                   at<int32_t>(g_info[side][0x1B0 - 400], 0x6C) =
                       tc.type;
                   g_pre.ctorVehType = tc.type == 9 ? 9 : 0;
                   invokeDump();
               });
    }
    script(c,
           {"PlaceBike[sink](this=VEH0)", "byte800=21"},
           {"PlaceAuto[sink]", "asing"},
           "bp vehiclecheat bike byte800 placebike",
           [&](int side) {
               base(side);
               at<int32_t>(g_info[side][0x1B0 - 400], 0x6C) = 9;
               g_pre.ctorVehType = 9;
               invokeDump();
           });
    script(c,
           {"WorldAdd[sink](entity=VEH0,type734=5)",
            "state ret=VEH0"},
           {"PlaceAuto[sink]", "PlaceBike[sink]", "asing"},
           "bp vehiclecheat type734 5 skip place",
           [&](int side) {
               base(side);
               g_pre.ctorVehType = 5;
               invokeDump();
           });
    script(c,
           {"state ret=VEH0", "mat=NULL", "byte5a=35",
            "heading14="},
           {"SetRotate[sink]", "asing"},
           "bp vehiclecheat tanpa matrix heading",
           [&](int side) {
               base(side);
               g_pre.ctorMatNull = true;
               invokeDump();
           });
    script(c,
           {"VehNew[sink](size=3016,ret=NULL)",
            "CtorAuto[sink](this=NULL,model=432", "state ret=NULL"},
           {"WorldAdd[sink]", "asing"},
           "bp vehiclecheat operator-new null",
           [&](int side) {
               base(side);
               g_pre.vehNewRet[0] = -1;
               invokeDump();
           });
    script(c,
           {"mutasi(mode=28)", "state ret=NULL"},
           {"VehNew[sink]", "asing"},
           "bp vehiclecheat mutasi loadall status",
           [&](int side) {
               base(side);
               g_pre.mutateMode = 28;
               invokeDump();
           });
    script(c,
           {"mutasi(mode=12)", "WorldAdd[sink](entity=VEH0,type734=5)",
            "mat=NULL"},
           {"SetRotate[sink]", "PlaceAuto[sink]", "asing"},
           "bp vehiclecheat mutasi ctor",
           [&](int side) {
               base(side);
               g_pre.mutateMode = 12;
               invokeDump();
           });
    script(c,
           {"mutasi(mode=13)", "state ret=VEH0"},
           {"asing"},
           "bp vehiclecheat mutasi setrotate pos",
           [&](int side) {
               base(side);
               g_pre.mutateMode = 13;
               invokeDump();
           });
    script(c,
           {"mutasi(mode=14)", "PlaceBike[sink](this=VEH0)"},
           {"PlaceAuto[sink]", "asing"},
           "bp vehiclecheat mutasi worldadd type",
           [&](int side) {
               base(side);
               g_pre.mutateMode = 14;
               invokeDump();
           });
    script(c,
           {"reentransi-masuk", "reentransi-selesai",
            "CtorAuto[sink](this=VEH1,model=432",
            "state ret=VEH0"},
           {"asing"},
           "bp vehiclecheat reentransi ctor",
           [&](int side) {
               base(side);
               g_pre.reenterSink = kSCtorAuto;
               invokeDump();
           });
}
void runGetNewVehicle(dt::Ctx& c) {
    struct TypeCase {
        int type;
        const char* ctor;
        const char* size;
    };
    const TypeCase types[] = {
        {0, "CtorAuto[sink](this=VEH0,model=432,createdBy=3,extra=1)",
         "VehNew[sink](size=3016,ret=VEH0)"},
        {1, "CtorMonster[sink](this=VEH0,model=432,createdBy=3)",
         "VehNew[sink](size=3040,ret=VEH0)"},
        {2, "CtorQuad[sink](this=VEH0,model=432,createdBy=3)",
         "VehNew[sink](size=3072,ret=VEH0)"},
        {3, "CtorHeli[sink](this=VEH0,model=432,createdBy=3)",
         "VehNew[sink](size=3168,ret=VEH0)"},
        {4, "CtorPlane[sink](this=VEH0,model=432,createdBy=3)",
         "VehNew[sink](size=3176,ret=VEH0)"},
        {5, "CtorBoat[sink](this=VEH0,model=432,createdBy=3)",
         "VehNew[sink](size=2528,ret=VEH0)"},
        {6, "CtorTrain[sink](this=VEH0,model=432,createdBy=3)",
         "VehNew[sink](size=2232,ret=VEH0)"},
        {7, "CtorAuto[sink](this=VEH0,model=432,createdBy=3,extra=1)",
         "VehNew[sink](size=3016,ret=VEH0)"},
        {8, "CtorAuto[sink](this=VEH0,model=432,createdBy=3,extra=1)",
         "VehNew[sink](size=3016,ret=VEH0)"},
        {9, "CtorBike[sink](this=VEH0,model=432,createdBy=3)",
         "VehNew[sink](size=2584,ret=VEH0)"},
        {10, "CtorBmx[sink](this=VEH0,model=432,createdBy=3)",
         "VehNew[sink](size=2624,ret=VEH0)"},
        {11, "CtorTrailer[sink](this=VEH0,model=432,createdBy=3)",
         "VehNew[sink](size=3128,ret=VEH0)"},
        {99, "CtorAuto[sink](this=VEH0,model=432,createdBy=3,extra=1)",
         "VehNew[sink](size=3016,ret=VEH0)"},
        {-1, "CtorAuto[sink](this=VEH0,model=432,createdBy=3,extra=1)",
         "VehNew[sink](size=3016,ret=VEH0)"},
    };
    for (const TypeCase& tc : types) {
        script(c, {tc.ctor, tc.size, "state ret=VEH0"},
               {"asing"}, "bp getnewvehicle switch type",
               [&, tc](int side) {
                   g_arg0 = 432;
                   g_arg1 = 3;
                   g_pre.watchModel = 432;
                   at<int32_t>(g_info[side][32], 0x6C) = tc.type;
                   invokeDump();
               });
    }
    script(c,
           {"CtorBike[sink](this=VEH0", "byte800=21"},
           {"asing"},
           "bp getnewvehicle bike byte800",
           [&](int side) {
               g_arg0 = 432;
               g_arg1 = 3;
               at<int32_t>(g_info[side][32], 0x6C) = 9;
               invokeDump();
           });
    script(c,
           {"mutasi(mode=11)", "CtorAuto[sink](this=VEH0",
            "minfo=INFO432,type=3"},
           {"CtorHeli[sink]", "asing"},
           "bp getnewvehicle mutasi operator-new type",
           [&](int) {
               g_arg0 = 432;
               g_arg1 = 3;
               g_pre.watchModel = 432;
               g_pre.mutateMode = 11;
               invokeDump();
           });
    script(c,
           {"reentransi-masuk", "reentransi-selesai",
            "CtorAuto[sink](this=VEH1,model=432", "state ret=VEH0"},
           {"asing"},
           "bp getnewvehicle reentransi ctor",
           [&](int) {
               g_arg0 = 432;
               g_arg1 = 3;
               g_pre.reenterSink = kSCtorAuto;
               invokeDump();
           });
}
void runSwitchGhost(dt::Ctx& c) {
    auto seedVeh = [&](int side, int status, int type738,
                       int type734) {
        at<unsigned char>(g_veh[side][0], 0x65) = 0x40;
        at<unsigned char>(g_veh[side][0], 0x610) = 2;
        at<unsigned char>(g_veh[side][0], 0x5A) =
            (unsigned char)(3 | (status << 3));
        at<int32_t>(g_veh[side][0], 0x738) = type738;
        at<int32_t>(g_veh[side][0], 0x734) = type734;
    };
    script(c, {"counts{"}, {"HasCollision[sink]", "asing"},
           "bp switch flag65 clear",
           [&](int side) {
               seedVeh(side, 12, 0, 0);
               at<unsigned char>(g_veh[side][0], 0x65) = 0;
               invokeDump();
           });
    script(c, {"counts{"}, {"HasCollision[sink]", "asing"},
           "bp switch createdby bukan 2",
           [&](int side) {
               seedVeh(side, 12, 0, 0);
               at<unsigned char>(g_veh[side][0], 0x610) = 1;
               invokeDump();
           });
    for (int t = 3; t <= 5; ++t)
        script(c, {"counts{"}, {"HasCollision[sink]", "asing"},
               "bp switch type738 3-5 return",
               [&, t](int side) {
                   seedVeh(side, 12, t, 0);
                   invokeDump();
               });
    script(c,
           {"HasCollision[sink](posPtr=VMAT0+48,", "ret=1,vehStatus=12)",
            "PlaceAuto[sink](this=VEH0)", "byte5a=27"},
           {"PlaceBike[sink]", "asing"},
           "bp switch ghost ke physics auto",
           [&](int side) {
               seedVeh(side, 12, 0, 0);
               invokeDump();
           });
    script(c,
           {"PlaceBike[sink](this=VEH0)", "byte5a=27"},
           {"PlaceAuto[sink]", "asing"},
           "bp switch ghost ke physics bike",
           [&](int side) {
               seedVeh(side, 12, 0, 9);
               invokeDump();
           });
    script(c,
           {"HasCollision[sink](", "ret=0,vehStatus=12)", "byte5a=99"},
           {"PlaceAuto[sink]", "PlaceBike[sink]", "asing"},
           "bp switch ghost collision belum",
           [&](int side) {
               seedVeh(side, 12, 0, 0);
               g_pre.hasCollisionRet[0] = 0;
               invokeDump();
           });
    script(c,
           {"HasCollision[sink](", "ret=0,vehStatus=3)",
            "SetWheel[sink](this=VEH0+1880,wheel=0,status=0)",
            "SetWheel[sink](this=VEH0+1880,wheel=3,status=0)",
            "byte5a=99",
            "counts{HasCollision=1,SetWheel=4,}"},
           {"PlaceAuto[sink]", "asing"},
           "bp switch physics ke ghost wheels",
           [&](int side) {
               seedVeh(side, 3, 0, 0);
               g_pre.hasCollisionRet[0] = 0;
               invokeDump();
           });
    script(c,
           {"byte5a=99", "counts{HasCollision=1,}"},
           {"SetWheel[sink]", "asing"},
           "bp switch physics ke ghost type bukan 0",
           [&](int side) {
               seedVeh(side, 3, 1, 1);
               g_pre.hasCollisionRet[0] = 0;
               invokeDump();
           });
    script(c,
           {"byte5a=27", "counts{HasCollision=1,}"},
           {"SetWheel[sink]", "asing"},
           "bp switch physics collision ada return",
           [&](int side) {
               seedVeh(side, 3, 0, 0);
               g_pre.hasCollisionRet[0] = 1;
               invokeDump();
           });
    script(c, {"counts{"}, {"HasCollision[sink]", "asing"},
           "bp switch status lain",
           [&](int side) {
               seedVeh(side, 7, 0, 0);
               invokeDump();
           });
    script(c,
           {"mutasi(mode=15)", "PlaceBike[sink](this=VEH0)",
            "byte5a=27"},
           {"asing"},
           "bp switch mutasi hascollision",
           [&](int side) {
               seedVeh(side, 12, 0, 0);
               g_pre.mutateMode = 15;
               invokeDump();
           });
    script(c,
           {"mutasi(mode=16)", "SetWheel[sink](this=VEH0+1880,wheel=3",
            "byte5a=27"},
           {"asing"},
           "bp switch mutasi setwheel",
           [&](int side) {
               seedVeh(side, 3, 0, 0);
               g_pre.hasCollisionRet[0] = 0;
               g_pre.mutateMode = 16;
               invokeDump();
           });
    script(c,
           {"reentransi-masuk", "reentransi-selesai",
            "counts{PlaceAuto=2,HasCollision=2,}"},
           {"asing"},
           "bp switch reentransi hascollision",
           [&](int side) {
               seedVeh(side, 12, 0, 0);
               g_pre.reenterSink = kSHasCollision;
               invokeDump();
           });
}
void setLines(std::initializer_list<const char*> lines) {
    int i = 0;
    for (const char* l : lines) {
        if (i < 10) g_pre.lines[i++] = l;
    }
    g_pre.numLines = i;
}
void runFindSection(dt::Ctx& c) {
    auto prep = [&](int side, const char* name) {
        g_arg0 = 0x1122334455667788ull;
        std::strncpy(g_nameBuf[side], name, 127);
        g_argStr = g_nameBuf[side];
    };
    setLines({"# comment", "", "section prices", "item x", "end"});
    script(c,
           {"LoadLine[sink](file=1122334455667788,ret=LINE0",
            "Strncmp[sink](a=LINE2\"section prices\",b=\"section\",n=7,ret=0)",
            "Strtok[sink](str=LINE2,delim=\" \\x09\",ret=LINE2\"section\")",
            "Strtok[sink](str=NULL,delim=\" \\x09\",ret=LINE2+8\"prices\")",
            "Strcasecmp[sink](a=\"PRICES\",b=LINE2+8\"prices\",ret=0)",
            "state ret=true"},
           {"asing"},
           "bp findsection cocok case-insensitive",
           [&](int side) {
               prep(side, "PRICES");
               invokeDump();
           });
    setLines({"section outer", "section inner", "end", "end",
              "section target", "end"});
    script(c,
           {"Strcasecmp[sink](a=\"target\",b=LINE4+8\"target\",ret=0)",
            "state ret=true", "counts{LoadLine=5,"},
           {"b=LINE1+8", "asing"},
           "bp findsection nested dilewati",
           [&](int side) {
               prep(side, "target");
               invokeDump();
           });
    setLines({"section outer", "section target", "end", "end"});
    script(c,
           {"Strcasecmp[sink](a=\"target\",b=LINE0+8\"outer\",ret=",
            "state ret=false", "counts{LoadLine=4,"},
           {"b=LINE1+8", "asing"},
           "bp findsection target hanya nested",
           [&](int side) {
               prep(side, "target");
               invokeDump();
           });
    setLines({"end", "section prices"});
    script(c,
           {"Strncmp[sink](a=LINE0\"end\",b=\"section\",n=7,ret=",
            "state ret=false", "counts{LoadLine=1,"},
           {"Strtok[sink]", "asing"},
           "bp findsection end depth0",
           [&](int side) {
               prep(side, "prices");
               invokeDump();
           });
    setLines({"sectionx prices", "end"});
    script(c,
           {"Strtok[sink](str=LINE0,delim=\" \\x09\",ret=LINE0\"sectionx\")",
            "state ret=true"},
           {"asing"},
           "bp findsection sectionx strncmp7",
           [&](int side) {
               prep(side, "prices");
               invokeDump();
           });
    setLines({"item x"});
    script(c,
           {"mutasi(mode=9)", "state ret=true"},
           {"asing"},
           "bp findsection mutasi loadline baris berikut",
           [&](int side) {
               // Baris kedua disiapkan skrip lewat mutasi:
               // numLines dinaikkan agar LoadLine kedua
               // mengembalikan LINE1 hasil mutasi.
               g_pre.numLines = 2;
               prep(side, "mutated");
               g_pre.mutateMode = 9;
               invokeDump();
           });
    setLines({"section prices", "end"});
    script(c,
           {"reentransi-masuk", "reentransi-selesai", "state ret=true",
            "counts{LoadLine=2,"},
           {"asing"},
           "bp findsection reentransi loadline",
           [&](int side) {
               prep(side, "prices");
               g_pre.reenterSink = kSLoadLine;
               invokeDump();
           });
}
void runGetNextSection(dt::Ctx& c) {
    auto prep = [&]() { g_arg0 = 0x99; };
    setLines({"# c", "", "section clothes extra", "item"});
    script(c,
           {"LoadLine[sink](file=0000000000000099,ret=LINE0",
            "Strtok[sink](str=NULL,delim=\" \\x09\",ret=LINE2+8\"clothes\")",
            "state ret=LINE2+8\"clothes\""},
           {"Strcasecmp[sink]", "asing"},
           "bp getnextsection token",
           [&](int) {
               prep();
               invokeDump();
           });
    setLines({"item", "end", "section x"});
    script(c,
           {"state ret=NULL\"NULL\"", "counts{LoadLine=2,"},
           {"Strtok[sink]", "asing"},
           "bp getnextsection end",
           [&](int) {
               prep();
               invokeDump();
           });
    setLines({"item"});
    script(c,
           {"state ret=NULL\"NULL\"", "counts{LoadLine=2,"},
           {"asing"},
           "bp getnextsection eof",
           [&](int) {
               prep();
               invokeDump();
           });
    setLines({"section"});
    script(c,
           {"Strtok[sink](str=NULL,delim=\" \\x09\",ret=NULL\"NULL\")",
            "state ret=NULL\"NULL\""},
           {"asing"},
           "bp getnextsection tanpa token",
           [&](int) {
               prep();
               invokeDump();
           });
    setLines({"section prices", "section shops"});
    script(c,
           {"mutasi(mode=10)", "state ret=LINE0+8\"mutated\""},
           {"asing"},
           "bp getnextsection mutasi strtok",
           [&](int) {
               prep();
               g_pre.mutateMode = 10;
               invokeDump();
           });
    setLines({"section first", "section second", "end"});
    script(c,
           {"reentransi-masuk", "reentransi-selesai",
            "state ret=LINE0+8\"first\""},
           {"asing"},
           "bp getnextsection reentransi loadline",
           [&](int) {
               prep();
               g_pre.reenterSink = kSLoadLine;
               invokeDump();
           });
}

void runClaim(dt::Ctx& c, int claim) {
    g_curClaim = claim;
    g_arg0 = 0;
    g_arg1 = 0;
    g_argStr = nullptr;
    if (claim <= kHidKeyboardPc) runHid(c);
    else if (claim == kEndPause) runEndPause(c);
    else if (claim == kNotWanted) runNotWanted(c);
    else if (claim == kFat || claim == kMuscle ||
             claim == kSkinny) runStatCheat(c);
    else if (claim == kParachute) runParachute(c);
    else if (claim == kAdrenaline) runAdrenaline(c);
    else if (claim == kDriveby) runDriveby(c);
    else if (claim >= kWeapon1 && claim <= kWeapon4) runWeapon(c);
    else if (claim == kSuicide) runSuicide(c);
    else if (claim == kHandleGame || claim == kHandleCar)
        runHandle(c);
    else if (claim == kWeaponSlot) runWeaponSlot(c);
    else if (claim == kVehicleCheat) runVehicleCheat(c);
    else if (claim == kFindSection) runFindSection(c);
    else if (claim == kGetNextSection) runGetNextSection(c);
    else if (claim == kGetNewVehicle) runGetNewVehicle(c);
    else if (claim == kSwitchGhost) runSwitchGhost(c);
}
void runCase(dt::Ctx& c, int claim, const char* literal) {
    Sides sides;
    if (!setup(c, sides, claim, literal)) return;
    SavedGlobals saved;
    saved.save();
    runClaim(c, claim);
    saved.restore();
}
// Diag batch36 (0 klaim): setup + save/restore + seedAll
// kedua sisi, tanpa invoke klaim. Lulus = crash lama di
// badan klaim; crash = setup/seed/teardown.
void runDiagSetup(dt::Ctx& c) {
    Sides sides;
    if (!setup(c, sides, kHidAmazon,
               "_ZN18CHIDJoystickAmazonD0Ev"))
        return;
    c.check(true, "bp diag checkpoint sesudah setup");
    SavedGlobals saved;
    saved.save();
    for (int side = 0; side < 2; ++side) {
        g_side = side;
        seedAll(side);
    }
    c.check(true, "bp diag checkpoint sesudah seedAll");
    saved.restore();
    c.check(true, "bp diag checkpoint sesudah restore");
}

}  // namespace batch_platform

// ------------------------------------------------------------- case
DT_TEST(batch_platform, bp_hid_amazon_d0, "_ZN18CHIDJoystickAmazonD0Ev") {
    batch_platform::runCase(c, batch_platform::kHidAmazon,
                            "_ZN18CHIDJoystickAmazonD0Ev");
}
DT_TEST(batch_platform, bp_hid_androidtv_d0, "_ZN21CHIDJoystickAndroidTVD0Ev") {
    batch_platform::runCase(c, batch_platform::kHidAndroidTV,
                            "_ZN21CHIDJoystickAndroidTVD0Ev");
}
DT_TEST(batch_platform, bp_hid_ios_extended_d0, "_ZN23CHIDJoystickIOSExtendedD0Ev") {
    batch_platform::runCase(c, batch_platform::kHidIosExt,
                            "_ZN23CHIDJoystickIOSExtendedD0Ev");
}
DT_TEST(batch_platform, bp_hid_ios_simple_d0, "_ZN21CHIDJoystickIOSSimpleD0Ev") {
    batch_platform::runCase(c, batch_platform::kHidIosSimple,
                            "_ZN21CHIDJoystickIOSSimpleD0Ev");
}
DT_TEST(batch_platform, bp_hid_moga_pocket_d0, "_ZN22CHIDJoystickMogaPocketD0Ev") {
    batch_platform::runCase(c, batch_platform::kHidMogaPocket,
                            "_ZN22CHIDJoystickMogaPocketD0Ev");
}
DT_TEST(batch_platform, bp_hid_moga_pro_d0, "_ZN19CHIDJoystickMogaProD0Ev") {
    batch_platform::runCase(c, batch_platform::kHidMogaPro,
                            "_ZN19CHIDJoystickMogaProD0Ev");
}
DT_TEST(batch_platform, bp_hid_ps3_d0, "_ZN15CHIDJoystickPS3D0Ev") {
    batch_platform::runCase(c, batch_platform::kHidPs3,
                            "_ZN15CHIDJoystickPS3D0Ev");
}
DT_TEST(batch_platform, bp_hid_xbox360_d0, "_ZN19CHIDJoystickXbox360D0Ev") {
    batch_platform::runCase(c, batch_platform::kHidXbox360,
                            "_ZN19CHIDJoystickXbox360D0Ev");
}
DT_TEST(batch_platform, bp_hid_xbox360_std_d0, "_ZN27CHIDJoystickXbox360StandardD0Ev") {
    batch_platform::runCase(c, batch_platform::kHidXboxStd,
                            "_ZN27CHIDJoystickXbox360StandardD0Ev");
}
DT_TEST(batch_platform, bp_hid_keyboard_pc_d0, "_ZN14CHIDKeyboardPCD0Ev") {
    batch_platform::runCase(c, batch_platform::kHidKeyboardPc,
                            "_ZN14CHIDKeyboardPCD0Ev");
}
DT_TEST(batch_platform, bp_cheat_end_pause, "_ZN6CCheat8EndPauseEv") {
    batch_platform::runCase(c, batch_platform::kEndPause,
                            "_ZN6CCheat8EndPauseEv");
}
DT_TEST(batch_platform, bp_cheat_not_wanted, "_ZN6CCheat14NotWantedCheatEv") {
    batch_platform::runCase(c, batch_platform::kNotWanted,
                            "_ZN6CCheat14NotWantedCheatEv");
}
DT_TEST(batch_platform, bp_cheat_fat, "_ZN6CCheat8FatCheatEv") {
    batch_platform::runCase(c, batch_platform::kFat,
                            "_ZN6CCheat8FatCheatEv");
}
DT_TEST(batch_platform, bp_cheat_muscle, "_ZN6CCheat11MuscleCheatEv") {
    batch_platform::runCase(c, batch_platform::kMuscle,
                            "_ZN6CCheat11MuscleCheatEv");
}
DT_TEST(batch_platform, bp_cheat_skinny, "_ZN6CCheat11SkinnyCheatEv") {
    batch_platform::runCase(c, batch_platform::kSkinny,
                            "_ZN6CCheat11SkinnyCheatEv");
}
DT_TEST(batch_platform, bp_cheat_parachute, "_ZN6CCheat14ParachuteCheatEv") {
    batch_platform::runCase(c, batch_platform::kParachute,
                            "_ZN6CCheat14ParachuteCheatEv");
}
DT_TEST(batch_platform, bp_cheat_adrenaline, "_ZN6CCheat15AdrenalineCheatEv") {
    batch_platform::runCase(c, batch_platform::kAdrenaline,
                            "_ZN6CCheat15AdrenalineCheatEv");
}
DT_TEST(batch_platform, bp_cheat_driveby, "_ZN6CCheat12DrivebyCheatEv") {
    batch_platform::runCase(c, batch_platform::kDriveby,
                            "_ZN6CCheat12DrivebyCheatEv");
}
DT_TEST(batch_platform, bp_cheat_weapon1, "_ZN6CCheat12WeaponCheat1Ev") {
    batch_platform::runCase(c, batch_platform::kWeapon1,
                            "_ZN6CCheat12WeaponCheat1Ev");
}
DT_TEST(batch_platform, bp_cheat_weapon2, "_ZN6CCheat12WeaponCheat2Ev") {
    batch_platform::runCase(c, batch_platform::kWeapon2,
                            "_ZN6CCheat12WeaponCheat2Ev");
}
DT_TEST(batch_platform, bp_cheat_weapon3, "_ZN6CCheat12WeaponCheat3Ev") {
    batch_platform::runCase(c, batch_platform::kWeapon3,
                            "_ZN6CCheat12WeaponCheat3Ev");
}
DT_TEST(batch_platform, bp_cheat_weapon4, "_ZN6CCheat12WeaponCheat4Ev") {
    batch_platform::runCase(c, batch_platform::kWeapon4,
                            "_ZN6CCheat12WeaponCheat4Ev");
}
DT_TEST(batch_platform, bp_cheat_suicide, "_ZN6CCheat12SuicideCheatEv") {
    batch_platform::runCase(c, batch_platform::kSuicide,
                            "_ZN6CCheat12SuicideCheatEv");
}
DT_TEST(batch_platform, bp_cheat_handle_game, "_ZN6CCheat16HandleGameCheatsEv") {
    batch_platform::runCase(c, batch_platform::kHandleGame,
                            "_ZN6CCheat16HandleGameCheatsEv");
}
DT_TEST(batch_platform, bp_cheat_handle_car, "_ZN6CCheat14HandleCarCheatEv") {
    batch_platform::runCase(c, batch_platform::kHandleCar,
                            "_ZN6CCheat14HandleCarCheatEv");
}
DT_TEST(batch_platform, bp_cheat_weapon_slot, "_ZN6CCheat15WeaponSlotCheatEv") {
    batch_platform::runCase(c, batch_platform::kWeaponSlot,
                            "_ZN6CCheat15WeaponSlotCheatEv");
}
DT_TEST(batch_platform, bp_cheat_vehicle, "_ZN6CCheat12VehicleCheatEi") {
    batch_platform::runCase(c, batch_platform::kVehicleCheat,
                            "_ZN6CCheat12VehicleCheatEi");
}
DT_TEST(batch_platform, bp_shopping_find_section, "_ZN9CShopping11FindSectionEyPKc") {
    batch_platform::runCase(c, batch_platform::kFindSection,
                            "_ZN9CShopping11FindSectionEyPKc");
}
DT_TEST(batch_platform, bp_shopping_get_next_section, "_ZN9CShopping14GetNextSectionEy") {
    batch_platform::runCase(c, batch_platform::kGetNextSection,
                            "_ZN9CShopping14GetNextSectionEy");
}
DT_TEST(batch_platform, bp_carctrl_get_new_vehicle, "_ZN8CCarCtrl32GetNewVehicleDependingOnCarModelEih") {
    batch_platform::runCase(c, batch_platform::kGetNewVehicle,
                            "_ZN8CCarCtrl32GetNewVehicleDependingOnCarModelEih");
}
DT_TEST(batch_platform, bp_carctrl_switch_ghost, "_ZN8CCarCtrl28SwitchBetweenPhysicsAndGhostEP8CVehicle") {
    batch_platform::runCase(c, batch_platform::kSwitchGhost,
                            "_ZN8CCarCtrl28SwitchBetweenPhysicsAndGhostEP8CVehicle");
}

DT_TEST(batch_platform, bp_diag_setup) {
    batch_platform::runDiagSetup(c);
}
