// Differential A/B wave 104: upgrade parsial gelombang 74 --
// kantong blanket-avoid ProcObjects yang ditunjuk wave101-103:
// ProcObjectMan_c 5 simbol/1280 byte (Init 100, LoadDataFile
// 528, Exit 208, ProcessTriangleAdded 136,
// ProcessTriangleRemoved 308) plus dua simbol
// ProcSurfaceInfo_c yang berbagi infra perekam yang persis
// sama dan selama ini jadi permukaan internal tak-diklaimnya
// (Init 272, Exit 144). Total 7 simbol, 1696 byte, 242
// byte/simbol -- termurah di antara kantong >=2 simbol yang
// belum ter-cover sesudah wave103 (berikutnya CPed 4/1076 =
// 269/simbol, CShadowCamera 11/3140, CRealTimeShadow
// 4/1176; CCredits::RenderCredits 24804 satu simbol). HEAD
// f737e7c (wave103), verified 12.636/18.265 (69,18%).
//
// Audit ulang (ledger + regex DT_TEST gen_includes.py, klaim
// qualified mangled@alamat dihitung per baris, +
// status-overrides.csv saat file ini ditulis): sisa
// belum-terklaim 1.433 baris / 1.409 nama unik, semuanya
// `reversed`; sesudah file ini 1.426 / 1.402. Worker
// wave101-103 menilai ProcObjectMan_c dan menolaknya karena
// "Init memanggil LoadDataFile internal + pool AddItem 512x,
// Exit mengiterasi ProcSurfaceInfo_c::Exit internal,
// ProcessTriangleAdded/Removed menjalankan
// AddObjects/list/destroyEntity internal -- permukaan
// internal tak-diklaimnya jauh lebih besar per simbol" dari
// CHandObject/CFont/CIdleCam yang waktu itu lebih murah.
// Alasan itu gugur sekarang per simbol, dengan alasan baru
// eksplisit: (1) tidak ada lagi kantong yang lebih murah --
// pembanding yang dulu mengalahkannya sudah tuntas
// wave101-103, dan CPed berikutnya 269/simbol di atas 242;
// (2) seluruh permukaan internal itu ternyata sink yang
// bisa diganti perekam lewat slot GOT kedua DSO persis pola
// wave37-103: List_c::AddItem/RemoveItem/RemoveAll,
// ProcObjectMan_c::LoadDataFile (di case Init),
// ProcSurfaceInfo_c::Exit (di case Man Exit; badannya
// sendiri diklaim literal di case-nya),
// ProcSurfaceInfo_c::AddObjects (spawn di seberangnya tidak
// diklaim), CWorld::Remove, CFileMgr::OpenFile/CloseFile,
// CFileLoader::LoadLine (baris file preset perekam, tidak
// ada file asli), SurfaceInfos_c::GetSurfaceIdFromName,
// CModelInfo::GetModelInfo; destroyEntity yang ter-inline
// di ProcessTriangleRemoved/ProcSurfaceInfo_c::Exit adalah
// dispatch virtual slot 9 (DeleteRwObject) + slot 1 (D0)
// pada vtable fabrikasi (slot lain = trap), persis fake-VM
// wave81/101. Global dialihkan ke storage fabrikasi per
// sisi lewat slot GOT: g_procObjMan (pool tujuan item),
// g_surfaceInfos (this GetSurfaceIdFromName),
// CObject::nNoTempObjects. sscanf/fmin libc bersama yang
// sama di kedua sisi (preseden wave102), bukan sink yang
// diklaim. Jadi yang tersisa sebagai badan ketujuh fungsi
// persis teramati: urutan + argumen dispatch, hitungan
// loop/filter surface, parse + hitung field info
// (density/minDistSq cap 80/rot radian/trunkasi uint8),
// quirk count naik walau model tak dikenal, tanpa cap 128,
// return bool8 terpotong, decrement nNoTempObjects hanya
// nType==4, allocatedMatrix dibersihkan hanya di
// ProcessTriangleRemoved (bukan ProcSurfaceInfo_c::Exit).
// Asal parsial: proposals/saveloadetc/06-entity-break-proc.md
// memberi ketujuhnya tier parsial (guard/state saja; jalur
// sukses butuh file procobj.dat, pool global, entitas asli
// di world) dan daftar hindari wave39-103 memuatnya sebagai
// blanket "ProcObjects". Penolakan keluarga itu gugur hanya
// per simbol dengan alasan di atas; dua sisa
// ProcSurfaceInfo_c::AddObject 1452/AddObjects 1084 (spawn
// CBuilding/CObject + CreateRwObject + CWorld::Add) tetap
// di daftar hindari dan tidak diklaim -- AddObjects di sini
// hanya perekam sink ProcessTriangleAdded.
//
// Yang ditolak gelombang ini: sisa daftar hindari
// wave39-103 utuh (CCheat, NVEvent, RwIm2D sebagai klaim,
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
// nvGetSystemCapabilities, gate/skeleton kecil wave61-103,
// dtor 4/8-byte + D0/gate Shutdown, __cxx_global_array_dtor/
// _GLOBAL__sub_I/fragmen e843419/Java_ JNI, Rs*/skeleton
// ret, RQ/emu/ES2/OpenGL GL hidup, jpeg/png_image/mpg123/
// OpenAL/OAL state mesin, NvAPK/NVEvent JNI/EGL hidup,
// CStreaming/CFileLoader loader gate/cache, Interior_c/
// Group, CPostEffects/CWaterLevel/CGlass/CMirrors/
// CShadows render hidup, callback traversal Ped/Models
// lain, CHandObject D0 di luar wave101, CIdleCam/CCam sisa
// di luar wave103). Yang setara/lebih murah dari kantong
// ini ditolak per simbol: CCustomBuildingRenderer
// Initialise/Shutdown (gate delegasi CustomBuilding),
// MenuScreen dtor+OnBack (dtor/MobileMenu),
// CTaskComplexProstituteSolicit hanya dtor duplikat,
// CProjectile ctor/D0 (dtor/Projectile), RenderQueue (RQ),
// CPlayerSkin Shutdown skeleton + RenderFrontendSkinEdit
// trap clump, CAEStreamThread (AEStream), CCheat,
// OALSource/OALBuffer (OpenAL state), TextureDatabaseEntry,
// ES2Texture, CAEStaticChannel (AE), CPlantColEntEntry
// (PlantMgr), CTaskComplexPlayHandSignalAnim hanya dtor,
// ProcSurfaceInfo_c::AddObject/AddObjects (spawn di atas).
// CPed 4/1076 (CreateDeadPedMoney 168,
// CreateDeadPedWeaponPickups 584, SetupLighting 216, D0
// 108) dinilai dan lebih mahal per simbol -- kandidat
// berikutnya nilai ulang CPed per simbol (tanpa D0) sebelum
// CShadowCamera/CRealTimeShadow dan CCredits::RenderCredits
// 24804.
//
// Semantik perekam yang memutasi dinyatakan eksplisit:
// LoadDataFile perekam (case Init) mencatat
// numProcSurfaceInfos/numAllocatedMatrices saat masuk lalu
// menyetelnya 77/55 (membuktikan Init mengosongkan count
// sebelum dispatch dan counter matriks sesudahnya);
// ProcSurfaceInfo_c::Exit perekam (case Man Exit) pada satu
// skrip menurunkan numProcSurfaceInfos 3->2 (loop membaca
// ulang batas); AddObjects perekam mengembalikan count
// preset per indeks info dan pada satu skrip mengubah
// surfaceId info berikutnya (filter dibaca ulang per
// iterasi); LoadLine perekam mengembalikan baris preset
// bergiliran lalu null, OpenFile perekam mengembalikan
// handle preset (termasuk 0 pada satu skrip -- badan tidak
// memeriksa handle); GetSurfaceIdFromName perekam
// mengembalikan id preset per nama (termasuk 0x107 untuk
// membuktikan trunkasi uint8), GetModelInfo perekam menulis
// *index preset dan mengembalikan pointer fabrikasi/null
// per nama model; DeleteRwObject/CWorld::Remove perekam
// pada skrip mutasi mengganti/mengosongkan pData item
// (membuktikan destroyEntity membaca ulang pData sesudah
// tiap dispatch) dan DeleteRwObject pada case
// ProcSurfaceInfo_c::Exit mengubah next item (membuktikan
// next di-cache sebelum dispatch item berjalan, dibaca
// segar saat item berikutnya diproses). List_c/CWorld::
// Remove/D0 perekam hanya mencatat argumen persis (this/
// item/entitas ditag identitas fixture); tidak ada list/
// world/file/entitas hidup -- semua yang disentuh badan
// adalah log perekam + man/info/item/entitas/tri/global
// fabrikasi. Perilaku di seberang sink (isi List_c,
// AddObjects/spawn, DeleteRwObject/D0 asli, CWorld::Remove,
// tabel surface/model asli, file procobj.dat asli) bukan
// badan ketujuh fungsi ini dan tidak diklaim; model-check
// hadir+absen per skrip memastikan kedua sisi yang
// sama-sama no-op tidak lulus diam-diam. Cabang yang
// sengaja tidak dibandingkan: item cocok dengan pData null
// di ProcessTriangleRemoved (deref nType tanpa cek di kedua
// sisi, TERAMATI di source), numProcSurfaceInfos di luar
// 0..128 pada Exit/Added/Removed (membaca info di luar
// array), baris data pendek di LoadDataFile (sscanf gagal
// meninggalkan buffer tak terinisialisasi, quirk TERAMATI),
// spacing NaN/minDist NaN (fmin libc vs inline belum tentu
// identik antar compiler).
//
// Klaim file ini: 7 simbol, 7 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger +
// ledger/status-overrides.csv + seluruh native/tests/*.cpp
// dengan regex gen_includes.py saat file ini ditulis: sisa
// belum-terklaim 1.433 baris / 1.409 nama unik; sesudah
// file ini 1.426 baris / 1.402 nama), dipanggil literal di
// body case-nya pada cabang pembentuk badannya:
//   w104_man_init    ProcObjectMan_c::Init 0x540438
//   w104_man_load    ProcObjectMan_c::LoadDataFile 0x54049C
//   w104_man_exit    ProcObjectMan_c::Exit 0x5406AC
//   w104_man_added   ProcObjectMan_c::ProcessTriangleAdded
//                    0x540780
//   w104_man_removed ProcObjectMan_c::ProcessTriangleRemoved
//                    0x540808
//   w104_surf_init   ProcSurfaceInfo_c::Init 0x53F728
//   w104_surf_exit   ProcSurfaceInfo_c::Exit 0x53F838
//
// Cakupan cabang:
// - Man Init: 512 AddItem berurutan item0..511 ke pool
//   sendiri (pool tidak dibersihkan dulu), count=0 sebelum
//   LoadDataFile, counter matriks dikosongkan sesudahnya,
//   return 1 apa pun hasil perekam.
// - LoadDataFile: baris komentar/kosong dilewati, model
//   dikenal (semua field + cap minDist 80 + trunkasi
//   align/useGrid), model tak dikenal (count tetap naik,
//   field lain tak tersentuh), append dari count preset,
//   file kosong, handle OpenFile 0, 130 baris tanpa cap 128.
// - Man Exit: 3 info berurutan lalu RemoveAll pool sendiri,
//   0/negatif hanya RemoveAll, mutasi batas loop.
// - Added: filter surface, jumlah count trunkasi uint8
//   (300->44, negatif->251), tanpa info, mutasi surfaceId.
// - Removed: cocok/tidak cocok per info+item, decrement
//   nNoTempObjects hanya nType==4 (termasuk wrap uint16),
//   urutan RemoveItem->AddItem(gpool)->DeleteRwObject->
//   CWorld::Remove->D0, allocatedMatrix + counter matriks,
//   mutasi pData di tengah destroyEntity.
// - Surf Init: dikenal/ tak dikenal, spacing 0 (density
//   inf), minDist negatif, trunkasi surfaceId, useGrid 2.
// - Surf Exit: dua item berurutan ke gpool + destroy,
//   allocatedMatrix TIDAK dibersihkan, list kosong, mutasi
//   next di tengah jalan.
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
#include <limits>
#include <string>
#include <sys/mman.h>
#include <unistd.h>
#include <utility>
#include <vector>

namespace wave104 {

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
std::string qstr(const char* s) {
    return s ? std::string("\"") + s + "\"" : std::string("null");
}
std::string hexnum(uint64_t v) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "0x%llx", (unsigned long long)v);
    return buf;
}

// Layout TERAMATI source/game/Objects/ProcObjects.h:
// ProcObjectMan_c 0x7C20 (numAlloc 0, numInfos 4,
// infos[128] 0x8 stride 0x58, items[512] 0x2C08 stride 0x28,
// pool 0x7C08), ProcSurfaceInfo_c 0x58 (surfaceId 0,
// modelIndex 4, spacing 8, density 0xC, minDistSq 0x10,
// minRot 0x14, maxRot 0x18, minScale 0x1C, maxScale 0x20,
// minScaleZ 0x24, maxScaleZ 0x28, zOffMin 0x2C, zOffMax
// 0x30, alignObj 0x34, useGrid 0x38, entityList 0x40),
// EntityItem_c 0x28 (prev 0, next 8, pData 0x10, pLocTri
// 0x18, allocatedMatrix 0x20), List_c 0x18 (head 0, tail 8,
// numItems 0x10), CPlantLocTri 0x60 (surfaceType 0x46),
// CEntity m_info 0x5A (nType 3 bit rendah).
constexpr size_t kManSize = 0x7C20;
constexpr size_t kInfoOff = 0x8;
constexpr size_t kInfoStride = 0x58;
constexpr size_t kManItemsOff = 0x2C08;
constexpr size_t kItemStride = 0x28;
constexpr size_t kPoolOff = 0x7C08;

struct Fixture {
    alignas(16) unsigned char man[kManSize];
    alignas(16) unsigned char globalMan[kManSize];
    alignas(16) unsigned char surf[0x58];
    alignas(16) unsigned char items[6][0x28];
    alignas(16) unsigned char entities[6][0x60];
    alignas(16) unsigned char tri[0x60];
    alignas(16) unsigned char otherTri[0x60];
    alignas(16) unsigned char surfInfos[0x100];
    alignas(16) unsigned char modelInfo[0x40];
    uint16_t nNoTemp;
    char nameA[64];
    char nameB[64];
};
Fixture g_fix[2];
int g_side = 0;
void* g_vt[23];

std::vector<std::string> g_lines;
size_t g_lineIdx = 0;
char g_lineBuf[512];
uint64_t g_openRet = 0x1234;
int32_t g_loadSetInfos = 77;
int32_t g_addRet[8];
bool g_mutateManExit = false;
bool g_mutateAdded = false;
int g_mutateDestroy = 0; // 1=swap pData di DeleteRw, 2=null di Remove
bool g_mutateSurfNext = false;
bool g_mutatedOnce = false;

unsigned char* infoPtr(int side, int idx) {
    return g_fix[side].man + kInfoOff + (size_t)idx * kInfoStride;
}

std::string tagPtr(const void* p) {
    if (!p) return "null";
    Fixture& F = g_fix[g_side];
    uintptr_t v = reinterpret_cast<uintptr_t>(p);
    auto inside = [&](const unsigned char* base, size_t size) {
        uintptr_t b = reinterpret_cast<uintptr_t>(base);
        return v >= b && v < b + size;
    };
    if (p == F.man) return "man";
    if (p == F.globalMan) return "gman";
    if (p == F.man + kPoolOff) return "manPool";
    if (p == F.globalMan + kPoolOff) return "gpool";
    if (inside(F.man + kInfoOff, 128 * kInfoStride)) {
        size_t off = v - reinterpret_cast<uintptr_t>(F.man + kInfoOff);
        size_t idx = off / kInfoStride;
        size_t rem = off % kInfoStride;
        if (rem == 0) return "info" + num((long long)idx);
        if (rem == 0x40) return "info" + num((long long)idx) + "List";
        if (rem == 4) return "info" + num((long long)idx) + ".modelIndex";
        return "info" + num((long long)idx) + "+" + num((long long)rem);
    }
    if (inside(F.man + kManItemsOff, 512 * kItemStride)) {
        size_t off =
            v - reinterpret_cast<uintptr_t>(F.man + kManItemsOff);
        if (off % kItemStride == 0)
            return "manItem" + num((long long)(off / kItemStride));
    }
    if (p == F.surf) return "surf";
    if (p == F.surf + 0x40) return "surfList";
    if (p == F.surf + 4) return "surf.modelIndex";
    for (int i = 0; i < 6; ++i) {
        if (p == F.items[i]) return "item" + num(i);
        if (p == F.entities[i]) return "entity" + num(i);
    }
    if (p == F.tri) return "tri";
    if (p == F.otherTri) return "otherTri";
    if (p == F.surfInfos) return "g_surfaceInfos";
    if (p == F.modelInfo) return "modelInfo";
    return "other";
}

void resetRun() { g_out.clear(); }

// ---------------------------------------------------------- recorders
int32_t rec_AddItem(void* list, void* item) {
    out("List_c::AddItem[sink](" + tagPtr(list) + "," + tagPtr(item) +
        ")->42");
    return 42;
}
int32_t rec_RemoveItem(void* list, void* item) {
    out("List_c::RemoveItem[sink](" + tagPtr(list) + "," +
        tagPtr(item) + ",nNoTemp=" + num(g_fix[g_side].nNoTemp) +
        ")->43");
    return 43;
}
int32_t rec_RemoveAll(void* list) {
    out("List_c::RemoveAll[sink](" + tagPtr(list) + ",num=" +
        num(rd<int32_t>(list, 0x10)) + ")->44");
    return 44;
}
void rec_LoadDataFile(void* self) {
    out("ProcObjectMan_c::LoadDataFile[sink](" + tagPtr(self) +
        ",numInfos=" + num(rd<int32_t>(self, 4)) +
        ",numAlloc=" + num(rd<int32_t>(self, 0)) + ")");
    wr<int32_t>(self, 4, g_loadSetInfos);
    wr<int32_t>(self, 0, 55);
}
void rec_SurfExitSink(void* self) {
    out("ProcSurfaceInfo_c::Exit[sink](" + tagPtr(self) + ")");
    if (g_mutateManExit && !g_mutatedOnce) {
        g_mutatedOnce = true;
        wr<int32_t>(g_fix[g_side].man, 4, 2);
    }
}
int32_t rec_AddObjects(void* self, void* tri) {
    Fixture& F = g_fix[g_side];
    size_t idx = (size_t)(static_cast<unsigned char*>(self) -
                          (F.man + kInfoOff)) /
                 kInfoStride;
    int32_t ret = idx < 8 ? g_addRet[idx] : 0;
    out("ProcSurfaceInfo_c::AddObjects[sink](" + tagPtr(self) + "," +
        tagPtr(tri) + ")->" + num(ret));
    if (g_mutateAdded && !g_mutatedOnce) {
        g_mutatedOnce = true;
        infoPtr(g_side, 1)[0] = 7; // surfaceId info berikutnya
    }
    return ret;
}
void rec_WorldRemove(void* entity) {
    out("CWorld::Remove[sink](" + tagPtr(entity) + ")");
    if (g_mutateDestroy == 2 && !g_mutatedOnce) {
        g_mutatedOnce = true;
        wr<void*>(g_fix[g_side].items[0], 0x10, nullptr);
    }
}
uint64_t rec_OpenFile(const char* name, const char* mode) {
    out("CFileMgr::OpenFile[sink](" + qstr(name) + "," + qstr(mode) +
        ")->" + hexnum(g_openRet));
    return g_openRet;
}
char* rec_LoadLine(uint64_t file) {
    if (g_lineIdx >= g_lines.size()) {
        out("CFileLoader::LoadLine[sink](" + hexnum(file) + ")->null");
        return nullptr;
    }
    const std::string& line = g_lines[g_lineIdx++];
    std::snprintf(g_lineBuf, sizeof g_lineBuf, "%s", line.c_str());
    out("CFileLoader::LoadLine[sink](" + hexnum(file) + ")->" +
        qstr(line.c_str()));
    return g_lineBuf;
}
void rec_CloseFile(uint64_t file) {
    out("CFileMgr::CloseFile[sink](" + hexnum(file) + ")");
}
uint32_t rec_GetSurfaceId(void* self, char* name) {
    uint32_t ret = 200;
    if (name && std::strcmp(name, "grass") == 0) ret = 0x107;
    if (name && std::strcmp(name, "sand") == 0) ret = 9;
    if (name && std::strcmp(name, "rock") == 0) ret = 3;
    out("SurfaceInfos_c::GetSurfaceIdFromName[sink](" + tagPtr(self) +
        "," + qstr(name) + ")->" + num(ret));
    return ret;
}
void* rec_GetModelInfo(const char* name, int32_t* index) {
    Fixture& F = g_fix[g_side];
    void* ret = nullptr;
    int32_t idx = 777;
    if (name && std::strcmp(name, "known") == 0) {
        ret = F.modelInfo;
        idx = 1234;
    } else if (name && std::strcmp(name, "known2") == 0) {
        ret = F.modelInfo;
        idx = -5;
    }
    if (index) *index = idx;
    out("CModelInfo::GetModelInfo[sink](" + qstr(name) + "," +
        tagPtr(index) + ")->" + tagPtr(ret) + ",index=" + num(idx));
    return ret;
}
void rec_DeleteRwObject(void* entity) {
    out("vtable DeleteRwObject[sink](" + tagPtr(entity) + ")");
    Fixture& F = g_fix[g_side];
    if (g_mutateDestroy == 1 && !g_mutatedOnce) {
        g_mutatedOnce = true;
        wr<void*>(F.items[0], 0x10, (void*)F.entities[5]);
    }
    if (g_mutateSurfNext && !g_mutatedOnce) {
        g_mutatedOnce = true;
        wr<void*>(F.items[0], 8, (void*)F.items[5]);
        wr<void*>(F.items[1], 8, (void*)F.items[5]);
    }
}
void rec_D0(void* entity) {
    out("vtable D0[sink](" + tagPtr(entity) + ")");
}
void rec_Trap(void* entity) {
    out("vtable TRAP[sink](" + tagPtr(entity) + ")");
}

// ------------------------------------------------------------- seeding
void seedInfo(unsigned char* info, int side, uint8_t surface) {
    std::memset(info, 0, kInfoStride);
    info[0] = surface;
    wr<int32_t>(info, 4, -1);
    for (size_t off = 8; off <= 0x30; off += 4)
        wr<float>(info, off, -7.0f);
    info[0x34] = 9;
    wr<float>(info, 0x38, -7.0f);
    wr<void*>(info, 0x40, nullptr);
    wr<void*>(info, 0x48, (void*)g_fix[side].items[5]);
    wr<int32_t>(info, 0x50, 99);
}
void seedBase(int side) {
    Fixture& F = g_fix[side];
    std::memset(&F, 0, sizeof F);
    for (int i = 0; i < 23; ++i)
        g_vt[i] = reinterpret_cast<void*>(&rec_Trap);
    g_vt[1] = reinterpret_cast<void*>(&rec_D0);
    g_vt[9] = reinterpret_cast<void*>(&rec_DeleteRwObject);
    wr<int32_t>(F.man, 0, 10); // numAllocatedMatrices
    wr<int32_t>(F.man, 4, 0);  // numProcSurfaceInfos
    for (int i = 0; i < 4; ++i)
        seedInfo(infoPtr(side, i), side, (uint8_t)(50 + i));
    wr<void*>(F.man, kPoolOff, (void*)F.items[0]);
    wr<void*>(F.man, kPoolOff + 8, (void*)F.items[1]);
    wr<int32_t>(F.man, kPoolOff + 0x10, 7);
    wr<int32_t>(F.globalMan, 0, 777);
    wr<int32_t>(F.globalMan, 4, 88);
    wr<void*>(F.globalMan, kPoolOff, (void*)F.items[2]);
    wr<void*>(F.globalMan, kPoolOff + 8, (void*)F.items[3]);
    wr<int32_t>(F.globalMan, kPoolOff + 0x10, 5);
    seedInfo(F.surf, side, 60);
    for (int i = 0; i < 6; ++i) {
        wr<void*>(F.items[i], 0x10, (void*)F.entities[i]);
        wr<void*>(F.entities[i], 0, (void*)g_vt);
        F.entities[i][0x5A] = 0x24; // status 4, nType 4 object
    }
    F.tri[0x46] = 7;
    F.otherTri[0x46] = 9;
    F.nNoTemp = 2;
    std::snprintf(F.nameA, sizeof F.nameA, "%s", "grass");
    std::snprintf(F.nameB, sizeof F.nameB, "%s", "known");
    g_lines.clear();
    g_lineIdx = 0;
    g_openRet = 0x1234;
    g_loadSetInfos = 77;
    for (int i = 0; i < 8; ++i) g_addRet[i] = 0;
    g_mutateManExit = false;
    g_mutateAdded = false;
    g_mutateDestroy = 0;
    g_mutateSurfNext = false;
    g_mutatedOnce = false;
}
void dumpMan() {
    Fixture& F = g_fix[g_side];
    out("state numAlloc=" + num(rd<int32_t>(F.man, 0)) +
        " numInfos=" + num(rd<int32_t>(F.man, 4)) +
        " poolHead=" + tagPtr(rd<void*>(F.man, kPoolOff)) +
        " poolTail=" + tagPtr(rd<void*>(F.man, kPoolOff + 8)) +
        " poolNum=" + num(rd<int32_t>(F.man, kPoolOff + 0x10)) +
        " gpoolNum=" +
        num(rd<int32_t>(F.globalMan, kPoolOff + 0x10)) +
        " nNoTemp=" + num(F.nNoTemp));
}
void dumpInfoPtr(const unsigned char* info, const std::string& label) {
    out("state " + label + " surface=" + num(info[0]) +
        " model=" + num(rd<int32_t>(info, 4)) +
        " spacing=" + fnum(rd<float>(info, 8)) +
        " density=" + fnum(rd<float>(info, 0xC)) +
        " minDistSq=" + fnum(rd<float>(info, 0x10)) +
        " minRot=" + fnum(rd<float>(info, 0x14)) +
        " maxRot=" + fnum(rd<float>(info, 0x18)) +
        " minScale=" + fnum(rd<float>(info, 0x1C)) +
        " maxScale=" + fnum(rd<float>(info, 0x20)) +
        " minScaleZ=" + fnum(rd<float>(info, 0x24)) +
        " maxScaleZ=" + fnum(rd<float>(info, 0x28)) +
        " zOffMin=" + fnum(rd<float>(info, 0x2C)) +
        " zOffMax=" + fnum(rd<float>(info, 0x30)) +
        " align=" + num(info[0x34]) +
        " useGrid=" + fnum(rd<float>(info, 0x38)) +
        " listHead=" + tagPtr(rd<void*>(info, 0x40)) +
        " listNum=" + num(rd<int32_t>(info, 0x50)));
}
void dumpItems() {
    Fixture& F = g_fix[g_side];
    for (int i = 0; i < 6; ++i) {
        out("state item" + num(i) +
            " pData=" + tagPtr(rd<void*>(F.items[i], 0x10)) +
            " pLocTri=" + tagPtr(rd<void*>(F.items[i], 0x18)) +
            " alloc=" + num(F.items[i][0x20]) +
            " next=" + tagPtr(rd<void*>(F.items[i], 8)));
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

constexpr uint32_t kM_manInit = 1u << 0;
constexpr uint32_t kM_load = 1u << 1;
constexpr uint32_t kM_manExit = 1u << 2;
constexpr uint32_t kM_added = 1u << 3;
constexpr uint32_t kM_removed = 1u << 4;
constexpr uint32_t kM_surfInit = 1u << 5;
constexpr uint32_t kM_surfExit = 1u << 6;

struct Sink {
    const char* name;
    void* fn;
    uint32_t mask;
};
const Sink kSinks[] = {
    {"_ZN6List_c7AddItemEP10ListItem_c",
     reinterpret_cast<void*>(&rec_AddItem),
     kM_manInit | kM_removed | kM_surfExit},
    {"_ZN6List_c10RemoveItemEP10ListItem_c",
     reinterpret_cast<void*>(&rec_RemoveItem),
     kM_removed | kM_surfExit},
    {"_ZN6List_c9RemoveAllEv",
     reinterpret_cast<void*>(&rec_RemoveAll), kM_manExit},
    {"_ZN15ProcObjectMan_c12LoadDataFileEv",
     reinterpret_cast<void*>(&rec_LoadDataFile), kM_manInit},
    {"_ZN17ProcSurfaceInfo_c4ExitEv",
     reinterpret_cast<void*>(&rec_SurfExitSink), kM_manExit},
    {"_ZN17ProcSurfaceInfo_c10AddObjectsEP12CPlantLocTri",
     reinterpret_cast<void*>(&rec_AddObjects), kM_added},
    {"_ZN6CWorld6RemoveEP7CEntity",
     reinterpret_cast<void*>(&rec_WorldRemove),
     kM_removed | kM_surfExit},
    {"_ZN8CFileMgr8OpenFileEPKcS1_",
     reinterpret_cast<void*>(&rec_OpenFile), kM_load},
    {"_ZN11CFileLoader8LoadLineEy",
     reinterpret_cast<void*>(&rec_LoadLine), kM_load},
    {"_ZN8CFileMgr9CloseFileEy",
     reinterpret_cast<void*>(&rec_CloseFile), kM_load},
    {"_ZN14SurfaceInfos_c20GetSurfaceIdFromNameEPc",
     reinterpret_cast<void*>(&rec_GetSurfaceId),
     kM_load | kM_surfInit},
    {"_ZN10CModelInfo12GetModelInfoEPKcPi",
     reinterpret_cast<void*>(&rec_GetModelInfo),
     kM_load | kM_surfInit},
};

struct Fns {
    void* fn[7][2];
};
const char* const kClaimNames[7] = {
    "_ZN15ProcObjectMan_c4InitEv",
    "_ZN15ProcObjectMan_c12LoadDataFileEv",
    "_ZN15ProcObjectMan_c4ExitEv",
    "_ZN15ProcObjectMan_c20ProcessTriangleAddedEP12CPlantLocTri",
    "_ZN15ProcObjectMan_c22ProcessTriangleRemovedEP12CPlantLocTri",
    "_ZN17ProcSurfaceInfo_c4InitEPcS0_ffiiffffffhh",
    "_ZN17ProcSurfaceInfo_c4ExitEv",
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
                    (std::string("w104 slot GOT ") +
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
            {"g_procObjMan", (void*)F.globalMan,
             kM_removed | kM_surfExit},
            {"_ZN7CObject14nNoTempObjectsE", (void*)&F.nNoTemp,
             kM_removed},
            {"g_surfaceInfos", (void*)F.surfInfos,
             kM_load | kM_surfInit},
        };
        for (const Global& g : globals) {
            if (!(g.mask & want)) continue;
            bool found = false;
            patchName(side, g.name, g.value, found);
            c.check(found,
                    (std::string("w104 slot GOT data ") +
                     (side ? "rev " : "orig ") + g.name)
                        .c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w104 GOT patch sink+global ProcObjects");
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

} // namespace wave104

// ------------------------------------------------------------- cases
DT_TEST(wave104, w104_man_init, "_ZN15ProcObjectMan_c4InitEv") {
    using namespace wave104;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_manInit)) return;
    using Fn = uint8_t (*)(void*);
    auto call = [&](int side) {
        uint8_t ret =
            reinterpret_cast<Fn>(f.fn[0][side])(g_fix[side].man);
        out("ret=" + num(ret));
        dumpMan();
    };
    script(c,
           {"List_c::AddItem[sink](manPool,manItem0)->42",
            "List_c::AddItem[sink](manPool,manItem511)->42\n"
            "ProcObjectMan_c::LoadDataFile[sink](man,numInfos=0,"
            "numAlloc=1234)",
            "ret=1",
            "state numAlloc=0 numInfos=77 poolHead=item0 "
            "poolTail=item1 poolNum=7"},
           {"manItem512", "numInfos=99", "TRAP"},
           "w104 man init 512 pool load urutan",
           [&](int side) {
               wr<int32_t>(g_fix[side].man, 0, 1234);
               wr<int32_t>(g_fix[side].man, 4, 99);
               call(side);
           });
    script(c,
           {"ProcObjectMan_c::LoadDataFile[sink](man,numInfos=0,"
            "numAlloc=10)",
            "ret=1", "state numAlloc=0 numInfos=0"},
           {"numInfos=77"},
           "w104 man init load kosong tetap return 1",
           [&](int side) {
               g_loadSetInfos = 0;
               call(side);
           });
}

DT_TEST(wave104, w104_man_load,
        "_ZN15ProcObjectMan_c12LoadDataFileEv") {
    using namespace wave104;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_load)) return;
    using Fn = void (*)(void*);
    auto call = [&](int side) {
        reinterpret_cast<Fn>(f.fn[1][side])(g_fix[side].man);
        dumpMan();
    };
    script(c,
           {"CFileMgr::OpenFile[sink](\"data\\procobj.dat\",\"r\")"
            "->0x1234",
            "SurfaceInfos_c::GetSurfaceIdFromName[sink]"
            "(g_surfaceInfos,\"grass\")->263",
            "CModelInfo::GetModelInfo[sink](\"known\","
            "info0.modelIndex)->modelInfo,index=1234",
            "CModelInfo::GetModelInfo[sink](\"unknown\","
            "info1.modelIndex)->null,index=777",
            "CFileLoader::LoadLine[sink](0x1234)->null\n"
            "CFileMgr::CloseFile[sink](0x1234)",
            "state numAlloc=10 numInfos=3",
            "state info0 surface=7 model=1234 spacing=2.000000 "
            "density=0.250000 minDistSq=6400.000000 "
            "minRot=-1.570796 maxRot=1.570796 minScale=0.500000 "
            "maxScale=1.500000 minScaleZ=0.250000 "
            "maxScaleZ=2.000000 zOffMin=-0.500000 "
            "zOffMax=0.500000 align=1 useGrid=1.000000",
            "state info1 surface=9 model=777 spacing=-7.000000 "
            "density=-7.000000",
            "state info2 surface=7 model=-5 spacing=0.500000 "
            "density=4.000000 minDistSq=9.000000 "
            "minRot=3.141593 maxRot=-3.141593",
            "align=1 useGrid=2.000000",
            "state info3 surface=53 model=-1"},
           {"GetSurfaceIdFromName[sink](g_surfaceInfos,\"#\")",
            "numInfos=5", "TRAP"},
           "w104 load dikenal tak dikenal komentar kosong",
           [&](int side) {
               g_lines = {
                   "# komentar",
                   "",
                   "grass known 2.0 100.0 -90 90 0.5 1.5 0.25 "
                   "2.0 -0.5 0.5 1 1",
                   "sand unknown 4.0 10.0 0 45 1 1 1 1 0 0 0 0",
                   "grass known2 0.5 3.0 180 -180 0.1 0.2 0.3 "
                   "0.4 -1 1 257 258",
               };
               call(side);
               dumpInfoPtr(infoPtr(side, 0), "info0");
               dumpInfoPtr(infoPtr(side, 1), "info1");
               dumpInfoPtr(infoPtr(side, 2), "info2");
               dumpInfoPtr(infoPtr(side, 3), "info3");
           });
    script(c,
           {"CFileLoader::LoadLine[sink](0x1234)->null",
            "state numAlloc=10 numInfos=2",
            "state info1 surface=3 model=1234"},
           {"numInfos=1 "},
           "w104 load append dari count preset file kosong sesudah",
           [&](int side) {
               wr<int32_t>(g_fix[side].man, 4, 1);
               g_lines = {"rock known 1.0 1.0 0 0 1 1 1 1 0 0 0 0"};
               call(side);
               dumpInfoPtr(infoPtr(side, 1), "info1");
           });
    script(c,
           {"CFileMgr::OpenFile[sink](\"data\\procobj.dat\",\"r\")"
            "->0x0",
            "CFileLoader::LoadLine[sink](0x0)->null",
            "CFileMgr::CloseFile[sink](0x0)",
            "state numAlloc=10 numInfos=0"},
           {"GetModelInfo"},
           "w104 load handle gagal tidak diperiksa",
           [&](int side) {
               g_openRet = 0;
               call(side);
           });
    script(c,
           {"state numAlloc=10 numInfos=130",
            "state info129 surface=9 model=777"},
           {"numInfos=128"},
           "w104 load 130 baris tanpa cap",
           [&](int side) {
               g_lines.assign(
                   130, "sand unknown 4.0 10.0 0 45 1 1 1 1 0 0 0 0");
               call(side);
               dumpInfoPtr(infoPtr(side, 129), "info129");
           });
}

DT_TEST(wave104, w104_man_exit, "_ZN15ProcObjectMan_c4ExitEv") {
    using namespace wave104;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_manExit)) return;
    using Fn = void (*)(void*);
    auto call = [&](int side) {
        reinterpret_cast<Fn>(f.fn[2][side])(g_fix[side].man);
        dumpMan();
    };
    script(c,
           {"ProcSurfaceInfo_c::Exit[sink](info0)\n"
            "ProcSurfaceInfo_c::Exit[sink](info1)\n"
            "ProcSurfaceInfo_c::Exit[sink](info2)\n"
            "List_c::RemoveAll[sink](manPool,num=7)->44",
            "state numAlloc=10 numInfos=3 poolHead=item0"},
           {"info3", "gpool"},
           "w104 man exit tiga info lalu removeall",
           [&](int side) {
               wr<int32_t>(g_fix[side].man, 4, 3);
               call(side);
           });
    script(c,
           {"List_c::RemoveAll[sink](manPool,num=7)->44",
            "state numAlloc=10 numInfos=0"},
           {"ProcSurfaceInfo_c::Exit[sink]"},
           "w104 man exit nol info",
           [&](int side) { call(side); });
    script(c,
           {"List_c::RemoveAll[sink](manPool,num=7)->44",
            "numInfos=-2"},
           {"ProcSurfaceInfo_c::Exit[sink]"},
           "w104 man exit negatif",
           [&](int side) {
               wr<int32_t>(g_fix[side].man, 4, -2);
               call(side);
           });
    script(c,
           {"ProcSurfaceInfo_c::Exit[sink](info0)\n"
            "ProcSurfaceInfo_c::Exit[sink](info1)\n"
            "List_c::RemoveAll[sink](manPool,num=7)->44",
            "numInfos=2"},
           {"Exit[sink](info2)"},
           "w104 man exit mutasi batas loop",
           [&](int side) {
               wr<int32_t>(g_fix[side].man, 4, 3);
               g_mutateManExit = true;
               call(side);
           });
}

DT_TEST(wave104, w104_man_added,
        "_ZN15ProcObjectMan_c20ProcessTriangleAddedEP12CPlantLocTri") {
    using namespace wave104;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_added)) return;
    using Fn = uint8_t (*)(void*, void*);
    auto call = [&](int side) {
        uint8_t ret = reinterpret_cast<Fn>(f.fn[3][side])(
            g_fix[side].man, g_fix[side].tri);
        out("ret=" + num(ret));
        dumpMan();
    };
    auto seedSurfaces = [&](int side, int count) {
        wr<int32_t>(g_fix[side].man, 4, count);
        infoPtr(side, 0)[0] = 7;
        infoPtr(side, 1)[0] = 9;
        infoPtr(side, 2)[0] = 7;
    };
    script(c,
           {"ProcSurfaceInfo_c::AddObjects[sink](info0,tri)->200\n"
            "ProcSurfaceInfo_c::AddObjects[sink](info2,tri)->100",
            "ret=44"},
           {"AddObjects[sink](info1", "ret=300"},
           "w104 added filter trunkasi 300 ke 44",
           [&](int side) {
               seedSurfaces(side, 3);
               g_addRet[0] = 200;
               g_addRet[2] = 100;
               call(side);
           });
    script(c,
           {"ProcSurfaceInfo_c::AddObjects[sink](info0,tri)->-5",
            "ret=251"},
           {"ret=44"},
           "w104 added count negatif trunkasi",
           [&](int side) {
               seedSurfaces(side, 1);
               g_addRet[0] = -5;
               call(side);
           });
    script(c, {"ret=0", "numInfos=0"},
           {"AddObjects[sink]"},
           "w104 added tanpa info",
           [&](int side) { call(side); });
    script(c,
           {"ProcSurfaceInfo_c::AddObjects[sink](info0,tri)->1\n"
            "ProcSurfaceInfo_c::AddObjects[sink](info1,tri)->2\n"
            "ProcSurfaceInfo_c::AddObjects[sink](info2,tri)->4",
            "ret=7"},
           {"ret=5"},
           "w104 added mutasi surface info berikutnya",
           [&](int side) {
               seedSurfaces(side, 3);
               g_addRet[0] = 1;
               g_addRet[1] = 2;
               g_addRet[2] = 4;
               g_mutateAdded = true;
               call(side);
           });
}

DT_TEST(wave104, w104_man_removed,
        "_ZN15ProcObjectMan_c22ProcessTriangleRemovedEP12CPlantLocTri") {
    using namespace wave104;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_removed)) return;
    using Fn = void (*)(void*, void*);
    auto call = [&](int side) {
        reinterpret_cast<Fn>(f.fn[4][side])(g_fix[side].man,
                                            g_fix[side].tri);
        dumpMan();
        dumpItems();
    };
    auto seedMain = [&](int side) {
        Fixture& F = g_fix[side];
        wr<int32_t>(F.man, 4, 3);
        infoPtr(side, 0)[0] = 7;
        infoPtr(side, 1)[0] = 9;
        infoPtr(side, 2)[0] = 7;
        wr<void*>(infoPtr(side, 0), 0x40, (void*)F.items[0]);
        wr<void*>(infoPtr(side, 1), 0x40, (void*)F.items[3]);
        wr<void*>(infoPtr(side, 2), 0x40, (void*)F.items[4]);
        wr<void*>(F.items[0], 8, (void*)F.items[1]);
        wr<void*>(F.items[1], 8, (void*)F.items[2]);
        wr<void*>(F.items[4], 8, (void*)F.items[5]);
        wr<void*>(F.items[0], 0x18, (void*)F.tri);
        wr<void*>(F.items[1], 0x18, (void*)F.otherTri);
        wr<void*>(F.items[2], 0x18, (void*)F.tri);
        wr<void*>(F.items[3], 0x18, (void*)F.tri);
        wr<void*>(F.items[4], 0x18, (void*)F.tri);
        F.items[0][0x20] = 1;
        F.items[1][0x20] = 1;
        F.items[4][0x20] = 1;
        F.entities[2][0x5A] = 0x21; // nType 1 building
        F.entities[4][0x5A] = 0xE4; // status 28, nType 4
    };
    script(c,
           {"List_c::RemoveItem[sink](info0List,item0,nNoTemp=1)"
            "->43\n"
            "List_c::AddItem[sink](gpool,item0)->42\n"
            "vtable DeleteRwObject[sink](entity0)\n"
            "CWorld::Remove[sink](entity0)\n"
            "vtable D0[sink](entity0)\n"
            "List_c::RemoveItem[sink](info0List,item2,nNoTemp=1)"
            "->43",
            "List_c::RemoveItem[sink](info2List,item4,nNoTemp=0)"
            "->43",
            "state numAlloc=8 numInfos=3",
            "nNoTemp=0",
            "state item0 pData=null pLocTri=tri alloc=0",
            "state item1 pData=entity1 pLocTri=otherTri alloc=1",
            "state item2 pData=null pLocTri=tri alloc=0",
            "state item3 pData=entity3 pLocTri=tri alloc=0",
            "state item4 pData=null pLocTri=tri alloc=0",
            "state item5 pData=entity5 pLocTri=null alloc=0"},
           {"RemoveItem[sink](info0List,item1",
            "RemoveItem[sink](info1List", "TRAP"},
           "w104 removed cocok filter ntype urutan destroy",
           [&](int side) {
               seedMain(side);
               call(side);
           });
    script(c,
           {"state numAlloc=10 numInfos=3", "nNoTemp=2",
            "state item0 pData=entity0"},
           {"RemoveItem[sink]", "DeleteRwObject"},
           "w104 removed surface tidak cocok",
           [&](int side) {
               seedMain(side);
               g_fix[side].tri[0x46] = 99;
               call(side);
           });
    script(c,
           {"List_c::RemoveItem[sink](info0List,item0,"
            "nNoTemp=65535)->43",
            "nNoTemp=65535"},
           {"nNoTemp=0"},
           "w104 removed nnotemp wrap uint16",
           [&](int side) {
               seedMain(side);
               wr<int32_t>(g_fix[side].man, 4, 1);
               wr<void*>(g_fix[side].items[0], 8, nullptr);
               g_fix[side].nNoTemp = 0;
               call(side);
           });
    script(c,
           {"vtable DeleteRwObject[sink](entity0)\n"
            "CWorld::Remove[sink](entity5)\n"
            "vtable D0[sink](entity5)",
            "state item0 pData=null"},
           {"CWorld::Remove[sink](entity0)"},
           "w104 removed mutasi pdata sesudah deleterw",
           [&](int side) {
               seedMain(side);
               wr<int32_t>(g_fix[side].man, 4, 1);
               wr<void*>(g_fix[side].items[0], 8, nullptr);
               g_mutateDestroy = 1;
               call(side);
           });
    script(c,
           {"vtable DeleteRwObject[sink](entity0)\n"
            "CWorld::Remove[sink](entity0)",
            "state item0 pData=null"},
           {"vtable D0[sink]"},
           "w104 removed mutasi pdata null sesudah remove",
           [&](int side) {
               seedMain(side);
               wr<int32_t>(g_fix[side].man, 4, 1);
               wr<void*>(g_fix[side].items[0], 8, nullptr);
               g_mutateDestroy = 2;
               call(side);
           });
}

DT_TEST(wave104, w104_surf_init,
        "_ZN17ProcSurfaceInfo_c4InitEPcS0_ffiiffffffhh") {
    using namespace wave104;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_surfInit)) return;
    using Fn = uint8_t (*)(void*, char*, char*, float, float, int,
                           int, float, float, float, float, float,
                           float, uint8_t, uint8_t);
    auto call = [&](int side, float spacing, float minDist,
                    int minRot, int maxRot, uint8_t align,
                    uint8_t useGrid) {
        Fixture& F = g_fix[side];
        uint8_t ret = reinterpret_cast<Fn>(f.fn[5][side])(
            F.surf, F.nameA, F.nameB, spacing, minDist, minRot,
            maxRot, 0.5f, 1.5f, 0.25f, 2.0f, -0.5f, 0.5f, align,
            useGrid);
        out("ret=" + num(ret));
        dumpInfoPtr(F.surf, "surf");
    };
    script(c,
           {"SurfaceInfos_c::GetSurfaceIdFromName[sink]"
            "(g_surfaceInfos,\"grass\")->263\n"
            "CModelInfo::GetModelInfo[sink](\"known\","
            "surf.modelIndex)->modelInfo,index=1234",
            "ret=1",
            "state surf surface=7 model=1234 spacing=2.000000 "
            "density=0.250000 minDistSq=6400.000000 "
            "minRot=-1.570796 maxRot=1.570796",
            "align=1 useGrid=1.000000 listHead=null listNum=99"},
           {"ret=0", "surface=60"},
           "w104 surf init dikenal cap trunkasi",
           [&](int side) { call(side, 2.0f, 100.0f, -90, 90, 1, 1); });
    script(c,
           {"CModelInfo::GetModelInfo[sink](\"unknown\","
            "surf.modelIndex)->null,index=777",
            "ret=0",
            "state surf surface=9 model=777 spacing=-7.000000 "
            "density=-7.000000 minDistSq=-7.000000",
            "align=9 useGrid=-7.000000"},
           {"ret=1", "spacing=2.000000"},
           "w104 surf init tak dikenal field lain tak tersentuh",
           [&](int side) {
               std::snprintf(g_fix[side].nameA,
                             sizeof g_fix[side].nameA, "%s", "sand");
               std::snprintf(g_fix[side].nameB,
                             sizeof g_fix[side].nameB, "%s",
                             "unknown");
               call(side, 2.0f, 100.0f, -90, 90, 1, 1);
           });
    script(c,
           {"ret=1",
            "state surf surface=7 model=1234 spacing=0.000000 "
            "density=inf minDistSq=25.000000 "
            "minRot=3.141593 maxRot=-3.141593",
            "align=0 useGrid=2.000000"},
           {"density=0.000000", "minDistSq=6400"},
           "w104 surf init spacing nol mindist negatif usegrid 2",
           [&](int side) {
               call(side, 0.0f, -5.0f, 180, -180, 0, 2);
           });
}

DT_TEST(wave104, w104_surf_exit, "_ZN17ProcSurfaceInfo_c4ExitEv") {
    using namespace wave104;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_surfExit)) return;
    using Fn = void (*)(void*);
    auto call = [&](int side) {
        reinterpret_cast<Fn>(f.fn[6][side])(g_fix[side].surf);
        dumpMan();
        dumpItems();
        dumpInfoPtr(g_fix[side].surf, "surf");
    };
    auto seedList = [&](int side) {
        Fixture& F = g_fix[side];
        wr<void*>(F.surf, 0x40, (void*)F.items[0]);
        wr<void*>(F.items[0], 8, (void*)F.items[1]);
        F.items[0][0x20] = 1;
        F.items[1][0x20] = 1;
    };
    script(c,
           {"List_c::RemoveItem[sink](surfList,item0,nNoTemp=2)"
            "->43\n"
            "List_c::AddItem[sink](gpool,item0)->42\n"
            "vtable DeleteRwObject[sink](entity0)\n"
            "CWorld::Remove[sink](entity0)\n"
            "vtable D0[sink](entity0)\n"
            "List_c::RemoveItem[sink](surfList,item1,nNoTemp=2)"
            "->43",
            "state numAlloc=10 numInfos=0",
            "state item0 pData=null pLocTri=null alloc=1",
            "state item1 pData=null pLocTri=null alloc=1",
            "state surf surface=60"},
           {"alloc=0", "TRAP"},
           "w104 surf exit dua item alloc tidak dibersihkan",
           [&](int side) {
               seedList(side);
               call(side);
           });
    script(c,
           {"state numAlloc=10 numInfos=0",
            "state item0 pData=entity0"},
           {"RemoveItem[sink]", "DeleteRwObject"},
           "w104 surf exit list kosong",
           [&](int side) { call(side); });
    script(c,
           {"vtable D0[sink](entity1)\n"
            "List_c::RemoveItem[sink](surfList,item5,nNoTemp=2)"
            "->43",
            "state item5 pData=null"},
           {"RemoveItem[sink](surfList,item2"},
           "w104 surf exit mutasi next di tengah jalan",
           [&](int side) {
               seedList(side);
               g_mutateSurfNext = true;
               call(side);
           });
}
