// Differential A/B wave 48: upgrade parsial gelombang 18 --
// cluster InteriorManager_c (8 simbol sisa TU
// Interiors/InteriorManager.cpp + Init overlay).
// HEAD ea18a8a, verified 12.636/18.265.
//
// Asal parsial: proposals/worldaudio/02-world-interior.md
// memberi 4 langsung + 4 parsial ke kelas ini: Exit (grup
// Exit + g_furnitureMan.Exit), Update (freeze=false saja
// langsung; penuh butuh player+task vtable+
// GetVisibleEffects+pool grup/interior+Setup+CTimer),
// GetVisibleEffects (CWorld::FindObjectsInRange atas sector
// lists), Init (mengembalikan interior ke pool GLOBAL
// g_interiorMan + g_furnitureMan.Init -> LoadFurniture file
// IO). Alasan-alasan itu gugur dengan perekam GOT pola
// wave37-47: 24 sink diganti perekam model lewat slot GOT
// di kedua DSO (slot rev "rev_<mangled>", fallback nama
// polos, keduanya dipatch bila dua-duanya ada):
// List_c::AddItem/RemoveItem/RemoveHead/RemoveAll (model
// setia FxList.cpp: AddItem prepend + return count lama,
// RemoveItem tanpa cek membership + link item dibiarkan,
// RemoveHead, RemoveAll), FurnitureManager_c::Exit,

// InteriorManager_c::ReturnInteriorToPool,
// InteriorGroup_c::Init/Exit/Update/AddInterior/Setup
// (Init/AddInterior model setia Interior.cpp: Init
// mengosongkan pInteriors/pPeds, menulis pEntity/groupId/
// numInteriors/byte visible+setup, m_pEntryExit dibiarkan;
// AddInterior slot kosong pertama + numInteriors++),
// Interior_c::Init/GetFurnitureEntity/GetBoundingBox,
// FindPlayerPed, CTaskManager::GetActiveTask (+ getType
// lewat vtable palsu task, slot +0x28), CWorld::
// FindObjectsInRange (mengisi array entity + count preset),
// CBaseModelInfo::Get2dEffect (peta preset model->effect),
// CPlaceable::AllocateMatrix (menulis m_pMat preset),
// CSimpleTransform::UpdateMatrix (model identitas +
// translasi transform), operator*(CMatrix,CVector) (model
// Multiply3x3 + translasi, Maths.cpp). Global di-seed dua
// sisi: TheCamera (pos transform +0x8 / mat +0x18),
// CGame::currArea, CTimer::m_snTimeInMilliseconds,
// CModelInfo::ms_modelInfoPtrs[100..107] -> model fabrikasi
// (m_num2dEffects +0x27, m_pColModel +0x30 -> bound
// min/max), daftar pool g_interiorMan +0x4200 (head/tail/
// num; alamat g_interiorMan/g_furnitureMan hanya tag).
// Manager/entity/ped/effect/info/matrik fabrikasi per sisi
// dengan layout TERAMATI InteriorManager.h/Interior.h/
// Entity.h (manager 0x5340, interior 0x840, grup 0x178,
// info 0x78, effect type +0xC group +0x11, entity m_pMat
// +0x18 m_pRwObject +0x20 modelIndex +0x32 areaCode +0x4A,
// ped taskMgr +0x538). Perilaku di seberang sink (furniture
// file IO, streaming/sector dunia, task ped sungguhan,
// setup grup/interior) bukan badan fungsi-fungsi ini dan
// tidak diklaim; semantik perekam dinyatakan eksplisit di
// atas dan model-check per skrip memastikan kedua sisi yang
// sama-sama no-op/gagal seeding tidak lulus diam-diam.
// FurnitureManager_c::Init BUKAN sink (batch34 cluster
// D): slot GOT-nya absen di orig (direct-bl se-TU dari
// InteriorManager_c::Init), jadi kedua sisi menjalankan
// Init asli atas g_furnitureMan yang di-seed nol per
// skrip (512 AddItem pool + 9 group Init teramati lewat
// perekam List); hanya lapisan file LoadFurniture yang
// direkam (CFileMgr::OpenFile -> 0, CFileLoader::
// LoadLine -> null, CFileMgr::CloseFile; slot GOT
// ketiganya ada di kedua DSO, TERAMATI relokasi ELF)
// agar tidak ada IO file sungguhan / ketergantungan
// ms_dirName per DSO. Isi furnitur.dat tidak diklaim.
// Satu pengecualian slot wajib: ReturnInteriorToPool
// (12 byte, se-TU rev dengan Init) boleh ter-inline di
// salah satu DSO, jadi slotnya opsional -- perekamnya
// meniru persis badannya (AddItem ke pool global) dan
// mencatat dengan format yang sama dengan perekam
// List::AddItem, sehingga jalur PLT maupun inline
// menghasilkan log+state identik. Dua cabang TIDAK
// tercover dan tidak diklaim sebagai teramati: exists.Test
// di Update (tidak terjangkau: grup yang lolos fase drop
// selalu cocok entity+groupId info non-culled, dan info
// se-entity dari GetVisibleEffects selalu se-group karena
// counter duplikatnya, jadi counter exists selalu berakhir
// 0/tanpa observasi) dan groupPool kosong saat creation
// (RemoveHead null lalu group->Init deref null, crash
// asli -- fixture selalu menyediakan grup pool).
//
// Alasan termurah sesudah wave47: tepat 8 simbol (batas
// bawah cluster), satu TU, fixture fabrikasi + perekam GOT
// tanpa file/JNI/konteks GL/infra baru, menutup sisa
// InteriorManager_c. Pembanding yang ditolak: Building.cpp
// 9 baris (4 di antaranya D0 deleting-dtor: rantai
// ~CEntity/~CObject/~CPhysical + pool delete + dispatch
// virtual DeleteRwObject/SetModelIndexNoCreate yang tidak
// lewat GOT, jauh lebih mahal dan rapuh per simbol),
// CRope/CRopes 8 (Update 5.588 byte fisika node/crane/
// pad/audio), CCollision 13 (sector cache kamera + entity
// hidup), CAEPedSpeechAudioEntity 11 (sound entity +
// percakapan ped), Interior_c 10 (furnish/place furniture
// + RNG), CPlayerInfo 13 (Process 7.420 byte), Fire/
// ProjectileInfo/Coronas/InteriorOffice 7 (di bawah batas
// cluster sendirian), dan daftar hindari wave39-47 tetap:
// CCheat (tail-branch tanpa slot GOT), NVEvent, RwIm2D/
// CFont, jpeg controller/wrapper, deflate/trees,
// png_image_*, mpg123, OpenAL, NvAPK*, RQ, CdStream,
// EmuRenderTarget/barstate, OAL, InteriorShop/BreakObject/
// clouds/fluff, skeleton Rs*, baintogl/basprigl,
// ImplShader/EmuShader, RQES2, CGlass/C3dMarkers/CMirrors,
// im3dpipe, callback CClumpModelInfo/VehicleFree/Vehicle,
// CustomBuilding, RwRenderState, OpenGLLights,
// CShadowCamera, TextureDatabaseRuntime, PlantMgr/
// PostEffects/WaterLevel, PC_GrassRenderer,
// CustomCarPlateMgr, CFileLoader, CAEAudioHardware,
// p2core, ProcObjects, AEMP3BankLoader, AEStreamThread,
// ColStore/IplStore, Shopping.
//
// Klaim file ini: 8 simbol, 8 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger +
// status-overrides.csv + seluruh native/tests/*.cpp dengan
// regex gen_includes.py saat file ini ditulis: sisa
// belum-terklaim 1.870 baris / 1.869 nama unik menurut
// hitungan regex itu -- header wave47 mencatat 1.896
// sesudah wave47, selisih 26 baris dari hitungan ulang ini
// tidak terjelaskan dari file di HEAD, jadi angka yang
// dipakai di sini yang bisa direproduksi; sesudah file ini
// sisa 1.862 baris), dipanggil literal di body case-nya
// pada cabang pembentuk badannya:
//   w48_exit        InteriorManager_c::Exit
//                   0x5338C0
//   w48_update      InteriorManager_c::Update
//                   0x53392C
//   w48_visible     InteriorManager_c::GetVisibleEffects
//                   0x533C84
//   w48_prune       InteriorManager_c::PruneVisibleEffects
//                   0x533F48
//   w48_bbox        InteriorManager_c::GetBoundingBox
//                   0x534250
//   w48_is_visible  InteriorManager_c::
//                   IsInteriorEffectVisible 0x5349B4
//   w48_same_group  InteriorManager_c::
//                   AddSameGroupEffectInfos 0x534C2C
//   w48_init        InteriorManager_c::Init
//                   0x561D00
//
// Cakupan cabang:
// - Exit: daftar grup kosong/1/3; m_next dibaca SESUDAH
//   group Exit (perekam mengalihkan next G0->G2, G1
//   terlewat); RemoveAll tiga daftar berurutan +
//   g_furnitureMan.Exit.
// - Init: freeze/active/activePeds di-reset, 8 interior
//   kembali ke pool global (urutan prepend INT7..INT0),
//   m_id grup 0..7 + AddItem pool grup (G7..G0, juga di
//   atas isi pool lama), g_furnitureMan.Init asli
//   (return 1 diabaikan; pool furnitur 512 entity,
//   file kosong lewat perekam lapisan file),
//   pEntryExit null, steal count 0,
//   pedsAlive 1 semua, timeLast -180000, daftar
//   interiorPool/groupList tak disentuh, ret 1.
// - GetBoundingBox: traversal grup/interior (slot null
//   dilewati), GetFurnitureEntity null lalu hit ->
//   Interior GetBoundingBox preset 1/0 + corners ditulis;
//   semua null / daftar kosong -> ret 0 corners utuh.
// - GetVisibleEffects: count 0/-1 ret 0; entity rw null
//   dilewati, areaCode bukan 13 dan != currArea dilewati,
//   area 13 dan area==currArea diterima; effect type!=5
//   dilewati; tidak visible dilewati; counter duplikat
//   (group beda se-entity ditolak, group sama se-entity
//   diterima jadi info kedua -- quirk); cap maxInfos
//   (IsVisible tetap dipanggil sebelum cap); AddSameGroup
//   per info di akhir.
// - IsInteriorEffectVisible: kamera di dalam box, player0
//   di dalam, player1 di dalam (FindPlayerPed(1) dua
//   kali), semua di luar -> 0; entity m_pMat null ->
//   AllocateMatrix+UpdateMatrix; matrik rotasi/skala
//   (box dunia hasil 8 corner); argumen effect diabaikan
//   (null/sentinel).
// - AddSameGroupEffectInfos: i==effectIds[0] dilewati
//   tanpa Get2dEffect, type!=5 dan group beda dilewati,
//   cap numEffects>7 (berhenti di 8), numEffects awal 8,
//   model tanpa effect, argumen kedua diabaikan.
// - PruneVisibleEffects: total<=max no-op utuh (distSq/
//   culled sentinel); distSq 2D (z diabaikan), sort
//   menaik, cull kapasitas dan cull maxDistSq, culled
//   info yang lolos TIDAK dibersihkan (quirk); entity
//   m_pMat null -> AllocateMatrix+UpdateMatrix.
// - Update: freeze ret false tanpa FindPlayerPed; player
//   areaCode 0 / m_active 0 / task null / task type
//   0x2C5 (GetActiveTask dua kali) -> numInfos 0, grup
//   lama di-drop (Exit+RemoveItem+AddItem pool); creation
//   penuh: grup cocok yang lolos drop tetap memicu grup
//   baru (counter exists quirk), grup drop dipakai ulang
//   dari kepala pool, Init grup + pEntryExit + AddItem,
//   interior dari pool (id = effectId + int(x*y*z) posisi
//   entity, box/pGroup/areaCode, Interior Init posisi
//   effect, AddInterior), info culled dilewati, Setup,
//   timeLast = CTimer preset, loop Update grup (m_next
//   dibaca sesudah Update: pengalihan melewati grup
//   kedua), ret true; pool interior kurang (RemoveHead
//   null dilewati, created tetap true); FindObjects
//   count 0.
//
// Kalau slot GOT sink wajib mana pun tidak ada di salah
// satu DSO (panggilan BL langsung / nama slot rev beda
// dari dua kandidat) atau global seeding tidak ter-resolve,
// setup gagal eksplisit: klaim tidak diturunkan ke bukti
// state-akhir saja dan simbol tetap reversed.
//
// BELUM TERBUKTI: belum di-build/dijalankan di perangkat
// (tugas worker: tulis saja, jangan build/run/commit);
// keberadaan slot GOT ke-24 sink di kedua DSO, nama slot
// rev-nya, resolusi global seeding di orig/rev, dan
// apakah ReturnInteriorToPool ter-inline di salah satu
// DSO belum terverifikasi tanpa run (model log AddItem
// membuatnya gagal eksplisit, bukan lulus diam-diam, bila
// bentuknya beda). Integrator: regen cases.inc/ledger.inc
// lewat device-test/tools/gen_includes.py. Case yang lulus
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

namespace wave48 {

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
struct Vec3 {
    float x, y, z;
};
std::string vecLog(const Vec3& v) {
    return "(" + fbits(v.x) + "," + fbits(v.y) + "," +
           fbits(v.z) + ")";
}
template <typename T> T rd(const void* p, size_t off) {
    T v;
    std::memcpy(&v, static_cast<const char*>(p) + off,
                sizeof v);
    return v;
}
template <typename T> void wr(void* p, size_t off, T v) {
    std::memcpy(static_cast<char*>(p) + off, &v, sizeof v);
}

// Layout TERAMATI (lihat header file).
constexpr size_t kMgrSize = 0x5340;
constexpr size_t kIntSize = 0x840;   // Interior_c
constexpr size_t kGrpSize = 0x178;   // InteriorGroup_c
constexpr size_t kPoolInt = 0x4200;  // m_interiorPool
constexpr size_t kGroups = 0x4218;   // m_interiorGroups[8]
constexpr size_t kListGrp = 0x4DD8;  // m_interiorGroupList
constexpr size_t kPoolGrp = 0x4DF0;  // m_interiorGroupPool
constexpr size_t kInfoSize = 0x78;

struct Fixture {
    alignas(16) unsigned char mgr[kMgrSize];
    alignas(16) unsigned char ent[8][0x60];
    alignas(16) unsigned char ped[3][0x600];
    alignas(16) unsigned char taskMgr[0x20];
    alignas(16) unsigned char task[0x20];
    alignas(16) unsigned char fx[16][0x40];
    alignas(16) unsigned char model[8][0x40];
    alignas(16) unsigned char col[8][0x20];
    alignas(16) unsigned char mat[8][0x50];
    alignas(16) unsigned char info[8][kInfoSize];
    float corners[24];
    alignas(16) unsigned char furn[0x40];
    alignas(16) unsigned char entry[0x40];
    alignas(16) unsigned char dummy[2][0x10];
};
Fixture g_fix[2];
int g_side = 0;

unsigned char* mgrP(int side) { return g_fix[side].mgr; }
unsigned char* intP(int side, int i) {
    return mgrP(side) + i * kIntSize;
}
unsigned char* grpP(int side, int i) {
    return mgrP(side) + kGroups + i * kGrpSize;
}
unsigned char* entP(int side, int i) {
    return g_fix[side].ent[i];
}
unsigned char* fxP(int side, int i) { return g_fix[side].fx[i]; }
unsigned char* modelP(int side, int i) {
    return g_fix[side].model[i];
}
unsigned char* matP(int side, int i) {
    return g_fix[side].mat[i];
}
unsigned char* infoP(int side, int i) {
    return g_fix[side].info[i];
}
void* rwSent(int i) {
    return reinterpret_cast<void*>(uintptr_t(0x72000 + i * 0x10));
}

// Global yang di-seed per sisi.
struct Seed {
    unsigned char* gIntMan[2] = {};
    unsigned char* gFurnMan[2] = {};
    unsigned char* camera[2] = {};
    int32_t* currArea[2] = {};
    uint32_t* timerMs[2] = {};
    void** modelPtrs[2] = {};
    unsigned char savedCamera[2][0x28] = {};
    int32_t savedCurrArea[2] = {};
    uint32_t savedTimer[2] = {};
    void* savedModelPtrs[2][8] = {};
    unsigned char savedGPool[2][0x18] = {};
    // g_furnitureMan utuh (0x40F0): Init asli memutasi
    // pool/entity-nya, wajib dipulihkan sesudah case.
    unsigned char savedFurnMan[2][0x40F0] = {};
    bool resolved = false;

    template <typename T>
    T* pick(dt::Ctx& c, int side, const char* name) {
        return side ? c.rev<T*>(name) : c.orig<T*>(name);
    }
    bool resolve(dt::Ctx& c) {
        for (int side = 0; side < 2; ++side) {
            gIntMan[side] =
                pick<unsigned char>(c, side, "g_interiorMan");
            gFurnMan[side] =
                pick<unsigned char>(c, side, "g_furnitureMan");
            camera[side] =
                pick<unsigned char>(c, side, "TheCamera");
            currArea[side] = pick<int32_t>(
                c, side, "_ZN5CGame8currAreaE");
            timerMs[side] = pick<uint32_t>(
                c, side, "_ZN6CTimer22m_snTimeInMillisecondsE");
            modelPtrs[side] = pick<void*>(
                c, side, "_ZN10CModelInfo16ms_modelInfoPtrsE");
            if (!gIntMan[side] || !gFurnMan[side] ||
                !camera[side] || !currArea[side] ||
                !timerMs[side] || !modelPtrs[side]) {
                c.check(false,
                        side ? "w48 global rev tidak ter-resolve"
                             : "w48 global orig tidak ter-resolve");
                return false;
            }
            std::memcpy(savedCamera[side], camera[side], 0x28);
            savedCurrArea[side] = *currArea[side];
            savedTimer[side] = *timerMs[side];
            for (int i = 0; i < 8; ++i)
                savedModelPtrs[side][i] =
                    modelPtrs[side][100 + i];
            std::memcpy(savedGPool[side],
                        gIntMan[side] + kPoolInt, 0x18);
            std::memcpy(savedFurnMan[side], gFurnMan[side],
                        0x40F0);
        }
        resolved = true;
        return true;
    }
    void restore() {
        if (!resolved) return;
        for (int side = 0; side < 2; ++side) {
            std::memcpy(camera[side], savedCamera[side], 0x28);
            *currArea[side] = savedCurrArea[side];
            *timerMs[side] = savedTimer[side];
            for (int i = 0; i < 8; ++i)
                modelPtrs[side][100 + i] =
                    savedModelPtrs[side][i];
            std::memcpy(gIntMan[side] + kPoolInt,
                        savedGPool[side], 0x18);
            std::memcpy(gFurnMan[side], savedFurnMan[side],
                        0x40F0);
        }
        resolved = false;
    }
};
Seed* g_seed = nullptr;

void setListRaw(void* list, const std::vector<void*>& items) {
    wr<void*>(list, 0,
              items.empty() ? nullptr : items.front());
    wr<void*>(list, 8, items.empty() ? nullptr : items.back());
    wr<int32_t>(list, 0x10, (int32_t)items.size());
    for (size_t i = 0; i < items.size(); ++i) {
        wr<void*>(items[i], 0, i ? items[i - 1] : nullptr);
        wr<void*>(items[i], 8,
                  i + 1 < items.size() ? items[i + 1] : nullptr);
    }
}
void setGrpList(int side, size_t off,
                const std::vector<int>& idx) {
    std::vector<void*> items;
    for (int i : idx) items.push_back(grpP(side, i));
    setListRaw(mgrP(side) + off, items);
}
void setIntList(int side, size_t off,
                const std::vector<int>& idx) {
    std::vector<void*> items;
    for (int i : idx) items.push_back(intP(side, i));
    setListRaw(mgrP(side) + off, items);
}
void setMat(int side, int i, float xx, float xy, float xz,
            float yx, float yy, float yz, float zx, float zy,
            float zz, Vec3 t) {
    unsigned char* m = matP(side, i);
    std::memset(m, 0, 0x50);
    float f[16] = {xx, yx, zx, 0, xy, yy, zy, 0,
                   xz, yz, zz, 0, t.x, t.y, t.z, 0};
    std::memcpy(m, f, sizeof f);
}
void setMatIdent(int side, int i, Vec3 t) {
    setMat(side, i, 1, 0, 0, 0, 1, 0, 0, 0, 1, t);
}
void setEnt(int side, int i, int area, int modelIdx, bool rw,
            Vec3 pos, int matIdx) {
    unsigned char* e = entP(side, i);
    wr<Vec3>(e, 0x8, pos);
    wr<float>(e, 0x14, 0.0f); // heading
    wr<void*>(e, 0x18, matIdx >= 0 ? (void*)matP(side, matIdx)
                                   : nullptr);
    wr<void*>(e, 0x20, rw ? rwSent(i) : nullptr);
    wr<int16_t>(e, 0x32, (int16_t)modelIdx);
    wr<uint8_t>(e, 0x4A, (uint8_t)area);
}
void setFx(int side, int i, Vec3 pos, int type, int group) {
    unsigned char* f = fxP(side, i);
    wr<Vec3>(f, 0, pos);
    wr<uint8_t>(f, 0xC, (uint8_t)type);
    wr<uint8_t>(f, 0x10, 0); // attr m_type
    wr<int8_t>(f, 0x11, (int8_t)group);
}
void setModel(int side, int i, int numFx, Vec3 boundMin,
              Vec3 boundMax) {
    wr<uint8_t>(modelP(side, i), 0x27, (uint8_t)numFx);
    wr<void*>(modelP(side, i), 0x30, g_fix[side].col[i]);
    wr<Vec3>(g_fix[side].col[i], 0, boundMin);
    wr<Vec3>(g_fix[side].col[i], 0xC, boundMax);
}
void setInfo(int side, int i, int entIdx, int numFx,
             const std::vector<int>& fxIdx,
             const std::vector<int>& ids, int culled,
             float distSq) {
    unsigned char* in = infoP(side, i);
    std::memset(in, 0xA5, kInfoSize);
    wr<void*>(in, 0, entP(side, entIdx));
    wr<int32_t>(in, 8, numFx);
    for (size_t j = 0; j < fxIdx.size(); ++j)
        wr<void*>(in, 0x10 + j * 8, fxP(side, fxIdx[j]));
    for (size_t j = 0; j < ids.size(); ++j)
        wr<int32_t>(in, 0x50 + j * 4, ids[j]);
    wr<float>(in, 0x70, distSq);
    wr<uint8_t>(in, 0x74, (uint8_t)culled);
}

// Seed dasar tiap skrip: nilai dikenal, bukan asumsi nilai
// awal (ctor orig jalan saat dlopen, rev tidak).
void seedBase(int side) {
    g_side = side;
    Fixture& F = g_fix[side];
    std::memset(F.mgr, 0xA5, kMgrSize);
    for (int i = 0; i < 8; ++i) {
        unsigned char* in = intP(side, i);
        wr<void*>(in, 0, nullptr);
        wr<void*>(in, 8, nullptr);
        wr<int32_t>(in, 0x10, -100 - i); // m_id
        wr<void*>(in, 0x18, nullptr);    // m_pInteriorGroup
        wr<int32_t>(in, 0x20, 0);        // m_areaCode
        wr<void*>(in, 0x28, nullptr);    // m_box
        unsigned char* g = grpP(side, i);
        wr<void*>(g, 0, nullptr);
        wr<void*>(g, 8, nullptr);
        wr<void*>(g, 0x10, nullptr);     // m_pEntity
        wr<int8_t>(g, 0x18, (int8_t)(50 + i)); // m_id
        wr<int8_t>(g, 0x19, (int8_t)(60 + i)); // m_groupId
        wr<int8_t>(g, 0x1A, (int8_t)(70 + i)); // m_groupType
        wr<int8_t>(g, 0x1B, 0);               // m_numInteriors
        for (int j = 0; j < 8; ++j)
            wr<void*>(g, 0x20 + j * 8, nullptr);
        wr<void*>(g, 0x60, nullptr); // m_pEntryExit
        wr<uint8_t>(g, 0x68, 0x5A);
        wr<uint8_t>(g, 0x69, 0x5A);
        wr<int8_t>(g, 0x6A, 0); // m_numPeds
        wr<uint8_t>(g, 0x170, 0x5A);
        wr<uint8_t>(g, 0x171, 0x5A);
        wr<uint8_t>(g, 0x172, 0x5A);
    }
    setListRaw(mgrP(side) + kPoolInt, {});
    setListRaw(mgrP(side) + kListGrp, {});
    setListRaw(mgrP(side) + kPoolGrp, {});
    wr<int32_t>(mgrP(side), 0x4E08, 3); // numStealInfosIds
    wr<int32_t>(mgrP(side), 0x4F0C, 4); // numStealableObjects
    std::memset(mgrP(side) + 0x5310, 0x5A, 16); // pedsAlive
    wr<void*>(mgrP(side), 0x5320, F.entry);      // pEntryExit
    float rect[4] = {1.0f, 2.0f, 3.0f, 4.0f};
    std::memcpy(mgrP(side) + 0x5328, rect, 16);
    wr<uint8_t>(mgrP(side), 0x5338, 0); // freeze
    wr<uint8_t>(mgrP(side), 0x5339, 1); // active
    wr<uint8_t>(mgrP(side), 0x533A, 1); // activePeds
    wr<uint8_t>(mgrP(side), 0x533B, 0xA5);
    wr<int32_t>(mgrP(side), 0x533C, 111); // timeLast

    for (int i = 0; i < 8; ++i) {
        std::memset(F.ent[i], 0, 0x60);
        setMatIdent(side, i, {0, 0, 0});
        setEnt(side, i, 13, 100 + i, true, {0, 0, 0}, i);
        std::memset(F.model[i], 0, 0x40);
        std::memset(F.col[i], 0, 0x20);
        setModel(side, i, 0, {-1, -1, -1}, {1, 1, 1});
    }
    for (int i = 0; i < 16; ++i) {
        std::memset(F.fx[i], 0, 0x40);
        setFx(side, i, {0, 0, 0}, 5, 3);
    }
    for (int i = 0; i < 3; ++i) {
        std::memset(F.ped[i], 0, 0x600);
        wr<Vec3>(F.ped[i], 0x8, {0, 0, 0});
        wr<void*>(F.ped[i], 0x18, nullptr); // m_pMat
        wr<uint8_t>(F.ped[i], 0x4A, 0);     // areaCode
        wr<void*>(F.ped[i], 0x538, F.taskMgr);
    }
    std::memset(F.taskMgr, 0xA5, sizeof F.taskMgr);
    std::memset(F.task, 0xA5, sizeof F.task);
    for (int i = 0; i < 8; ++i)
        std::memset(F.info[i], 0xA5, kInfoSize);
    for (float& v : F.corners) v = -777.0f;
    std::memset(F.furn, 0xA5, sizeof F.furn);
    std::memset(F.entry, 0xA5, sizeof F.entry);
    std::memset(F.dummy, 0xA5, sizeof F.dummy);
    wr<void*>(F.dummy[0], 0, nullptr);
    wr<void*>(F.dummy[0], 8, nullptr);
    wr<void*>(F.dummy[1], 0, nullptr);
    wr<void*>(F.dummy[1], 8, nullptr);

    Seed& s = *g_seed;
    std::memset(s.camera[side], 0xA5, 0x28);
    wr<Vec3>(s.camera[side], 0x8, {0, 0, 0});
    wr<void*>(s.camera[side], 0x18, nullptr);
    *s.currArea[side] = 9;
    *s.timerMs[side] = 424242;
    for (int i = 0; i < 8; ++i)
        s.modelPtrs[side][100 + i] = modelP(side, i);
    setListRaw(s.gIntMan[side] + kPoolInt, {});
    // g_furnitureMan di-nol-kan: FurnitureManager::Init
    // asli (bukan sink) prepend 512 entity ke pool-nya
    // dari keadaan dikenal yang sama di kedua sisi.
    std::memset(s.gFurnMan[side], 0, 0x40F0);
}

std::string tagPtr(const void* p) {
    if (!p) return "null";
    for (int i = 0; i < 8; ++i)
        if (p == rwSent(i)) return "RWOBJ" + num(i);
    int side = g_side;
    Fixture& F = g_fix[side];
    Seed& s = *g_seed;
    const unsigned char* q =
        static_cast<const unsigned char*>(p);
    auto inRange = [&](const unsigned char* base, size_t n) {
        return q >= base && q < base + n;
    };
    if (p == s.gIntMan[side]) return "GINTMAN";
    if (p == s.gIntMan[side] + kPoolInt) return "GPOOL";
    if (p == s.gFurnMan[side]) return "GFURNMAN";
    if (inRange(s.gFurnMan[side], 0x40F0)) {
        size_t off = q - s.gFurnMan[side];
        if (off == 0x40D8) return "FURNPOOL";
        if (off >= 0xD8 && off < 0x40D8 &&
            (off - 0xD8) % 0x20 == 0)
            return "FURNENT" + num((off - 0xD8) / 0x20);
        if (off < 0xD8 && off % 0x18 == 0)
            return "FURNGROUP" + num(off / 0x18);
        return "GFURNMAN+" + hexOff(off);
    }
    if (p == s.camera[side]) return "THECAMERA";
    if (inRange(F.mgr, kMgrSize)) {
        size_t off = q - F.mgr;
        if (off == kPoolInt) return "POOL_INT";
        if (off == kListGrp) return "LIST_GRP";
        if (off == kPoolGrp) return "POOL_GRP";
        if (off < kPoolInt && off % kIntSize == 0)
            return "INT" + num(off / kIntSize);
        if (off >= kGroups && off < kListGrp &&
            (off - kGroups) % kGrpSize == 0)
            return "G" + num((off - kGroups) / kGrpSize);
        return "MGR+" + hexOff(off);
    }
    struct Range {
        const unsigned char* base;
        size_t n;
        const char* name;
    };
    const Range ranges[] = {
        {F.ent[0], sizeof F.ent, "E"},
        {F.ped[0], sizeof F.ped, "PED"},
        {F.fx[0], sizeof F.fx, "FX"},
        {F.model[0], sizeof F.model, "MODEL"},
        {F.col[0], sizeof F.col, "COL"},
        {F.mat[0], sizeof F.mat, "MT"},
        {F.info[0], sizeof F.info, "INFO"},
    };
    const size_t strides[] = {0x60, 0x600, 0x40, 0x40,
                              0x20, 0x50,  kInfoSize};
    for (int r = 0; r < 7; ++r) {
        if (!inRange(ranges[r].base, ranges[r].n)) continue;
        size_t off = q - ranges[r].base;
        size_t idx = off / strides[r];
        size_t sub = off % strides[r];
        std::string t = ranges[r].name + num(idx);
        if (sub) t += "+" + hexOff(sub);
        return t;
    }
    if (p == F.taskMgr) return "TASKMGR";
    if (q == F.taskMgr + 8) return "TASKMGR+8";
    if (p == F.task) return "TASK";
    if (p == F.furn) return "FURN";
    if (p == F.entry) return "ENTRY";
    if (p == F.dummy[0]) return "DUMMY0";
    if (p == F.dummy[1]) return "DUMMY1";
    if (q == reinterpret_cast<unsigned char*>(F.corners))
        return "CORNERS";
    return "BADPTR";
}
std::string walkLog(const char* name, const void* list) {
    std::string t = std::string(name) + "[";
    const void* item = rd<void*>(list, 0);
    for (int n = 0; item && n < 12; ++n) {
        if (n) t += ">";
        t += tagPtr(item);
        item = rd<void*>(item, 8);
    }
    if (item) t += ">...";
    t += "]n=" + num(rd<int32_t>(list, 0x10)) +
         "tail=" + tagPtr(rd<void*>(list, 8));
    return t;
}
std::string stateLog(int side) {
    g_side = side;
    unsigned char* m = mgrP(side);
    std::string alive;
    for (int i = 0; i < 16; ++i) {
        char buf[4];
        std::snprintf(buf, sizeof buf, "%02x", m[0x5310 + i]);
        alive += buf;
    }
    std::string t =
        "state(freeze=" + num(m[0x5338]) +
        ",active=" + num(m[0x5339]) +
        ",activePeds=" + num(m[0x533A]) +
        ",entry=" + tagPtr(rd<void*>(m, 0x5320)) +
        ",stealIds=" + num(rd<int32_t>(m, 0x4E08)) +
        ",stealable=" + num(rd<int32_t>(m, 0x4F0C)) +
        ",pedsAlive=" + alive +
        ",time=" + num(rd<int32_t>(m, 0x533C)) + ",lists{" +
        walkLog("LIST_GRP", m + kListGrp) + "," +
        walkLog("POOL_GRP", m + kPoolGrp) + "," +
        walkLog("POOL_INT", m + kPoolInt) + "," +
        walkLog("GPOOL", g_seed->gIntMan[side] + kPoolInt) +
        "," +
        walkLog("FURNPOOL", g_seed->gFurnMan[side] + 0x40D8) +
        "},groups[";
    for (int i = 0; i < 8; ++i) {
        unsigned char* g = grpP(side, i);
        if (i) t += ";";
        t += "G" + num(i) + "{id=" + num(rd<int8_t>(g, 0x18)) +
             ",gid=" + num(rd<int8_t>(g, 0x19)) +
             ",ent=" + tagPtr(rd<void*>(g, 0x10)) +
             ",entry=" + tagPtr(rd<void*>(g, 0x60)) +
             ",nint=" + num(rd<int8_t>(g, 0x1B)) + ",ints=[";
        for (int j = 0; j < 8; ++j) {
            if (j) t += ",";
            t += tagPtr(rd<void*>(g, 0x20 + j * 8));
        }
        t += "]}";
    }
    t += "],ints[";
    for (int i = 0; i < 8; ++i) {
        unsigned char* in = intP(side, i);
        if (i) t += ";";
        t += "INT" + num(i) +
             "{id=" + num(rd<int32_t>(in, 0x10)) +
             ",box=" + tagPtr(rd<void*>(in, 0x28)) +
             ",grp=" + tagPtr(rd<void*>(in, 0x18)) +
             ",area=" + num(rd<int32_t>(in, 0x20)) + "}";
    }
    t += "])";
    return t;
}
std::string infoLog(int side, int n) {
    g_side = side;
    std::string t = "infos[n=" + num(n);
    for (int i = 0; i < n && i < 8; ++i) {
        unsigned char* in = infoP(side, i);
        int32_t nfx = rd<int32_t>(in, 8);
        t += ";" + num(i) +
             "{ent=" + tagPtr(rd<void*>(in, 0)) +
             ",nfx=" + num(nfx) + ",fx=[";
        for (int j = 0; j < nfx && j < 8; ++j) {
            if (j) t += ",";
            t += tagPtr(rd<void*>(in, 0x10 + j * 8));
        }
        t += "],ids=[";
        for (int j = 0; j < nfx && j < 8; ++j) {
            if (j) t += ",";
            t += num(rd<int32_t>(in, 0x50 + j * 4));
        }
        t += "],dist=" + fbits(rd<float>(in, 0x70)) +
             ",culled=" + num(rd<uint8_t>(in, 0x74)) + "}";
    }
    t += "]";
    return t;
}
std::string cornersLog(int side) {
    std::string t = "corners[";
    for (int i = 0; i < 8; ++i) {
        if (i) t += ";";
        Vec3 v{g_fix[side].corners[i * 3],
               g_fix[side].corners[i * 3 + 1],
               g_fix[side].corners[i * 3 + 2]};
        t += vecLog(v);
    }
    t += "]";
    return t;
}

// ------------------------------------------------------- preset sink
int g_presetPlayer[3]; // arg -1,0,1 -> ped idx / -1 null
std::vector<int> g_taskQueue; // 0 null, 1 task
size_t g_taskIdx = 0;
int32_t g_taskType = 0x123;
int32_t g_intInitRet = 1;
std::vector<int> g_furnQueue; // -1 null, 0 FURN
size_t g_furnIdx = 0;
int32_t g_bboxRet = 1;
std::vector<int> g_findEnts;
int32_t g_findCount = 0;
std::vector<int> g_fxMap[8]; // model idx -> fx idx per index
int g_allocMatIdx = 0;
int g_exitNext[8];   // grup -> next grup / -1 null / -2 tetap
int g_updateNext[8];

void resetRun() {
    g_out.clear();
    g_presetPlayer[0] = 2;
    g_presetPlayer[1] = 0;
    g_presetPlayer[2] = -1;
    g_taskQueue.clear();
    g_taskIdx = 0;
    g_taskType = 0x123;
    g_intInitRet = 1;
    g_furnQueue.clear();
    g_furnIdx = 0;
    g_bboxRet = 1;
    g_findEnts.clear();
    g_findCount = 0;
    for (auto& v : g_fxMap) v.clear();
    g_allocMatIdx = 0;
    for (int i = 0; i < 8; ++i)
        g_exitNext[i] = g_updateNext[i] = -2;
}
int grpIndexOf(const void* p) {
    const unsigned char* q =
        static_cast<const unsigned char*>(p);
    const unsigned char* base = mgrP(g_side) + kGroups;
    if (q < base || q >= base + 8 * kGrpSize) return -1;
    size_t off = q - base;
    return off % kGrpSize == 0 ? int(off / kGrpSize) : -1;
}
void applyNextOverride(void* item, const int* table) {
    int idx = grpIndexOf(item);
    if (idx < 0 || table[idx] == -2) return;
    wr<void*>(item, 8,
              table[idx] >= 0 ? (void*)grpP(g_side, table[idx])
                              : nullptr);
}

// ---------------------------------------------------------- perekam
int32_t addItemModel(void* list, void* item) {
    void* oldHead = rd<void*>(list, 0);
    wr<void*>(list, 0, item);
    wr<void*>(item, 0, nullptr);
    wr<void*>(item, 8, oldHead);
    if (oldHead)
        wr<void*>(oldHead, 0, item);
    else
        wr<void*>(list, 8, item);
    int32_t old = rd<int32_t>(list, 0x10);
    wr<int32_t>(list, 0x10, old + 1);
    out("List::AddItem(" + tagPtr(list) + "," + tagPtr(item) +
        ")->" + num(old));
    return old;
}
int32_t recAddItem(void* list, void* item) {
    return addItemModel(list, item);
}
int32_t recRemoveItem(void* list, void* item) {
    void* next = rd<void*>(item, 8);
    void* prev = rd<void*>(item, 0);
    if (next)
        wr<void*>(next, 0, prev);
    else
        wr<void*>(list, 8, prev);
    if (prev)
        wr<void*>(prev, 8, next);
    else
        wr<void*>(list, 0, next);
    int32_t old = rd<int32_t>(list, 0x10);
    wr<int32_t>(list, 0x10, old - 1);
    out("List::RemoveItem(" + tagPtr(list) + "," +
        tagPtr(item) + ")->" + num(old));
    return old;
}
void* recRemoveHead(void* list) {
    void* head = rd<void*>(list, 0);
    if (head) {
        if (head == rd<void*>(list, 8)) {
            wr<void*>(list, 8, nullptr);
            wr<void*>(list, 0, nullptr);
        } else {
            void* next = rd<void*>(head, 8);
            wr<void*>(list, 0, next);
            if (next) wr<void*>(next, 0, nullptr);
        }
        wr<int32_t>(list, 0x10, rd<int32_t>(list, 0x10) - 1);
    }
    out("List::RemoveHead(" + tagPtr(list) + ")->" +
        tagPtr(head));
    return head;
}
int32_t recRemoveAll(void* list) {
    wr<int32_t>(list, 0x10, 0);
    wr<void*>(list, 0, nullptr);
    wr<void*>(list, 8, nullptr);
    out("List::RemoveAll(" + tagPtr(list) + ")->0");
    return 0;
}
// Lapisan file LoadFurniture: file kosong deterministik.
uint64_t recOpenFile(const char* name, const char* mode) {
    out(std::string("CFileMgr::OpenFile(") +
        (name ? name : "null") + "," + (mode ? mode : "null") +
        ")->0");
    return 0;
}
char* recLoadLine(uint64_t file) {
    out("CFileLoader::LoadLine(" + num((long long)file) +
        ")->null");
    return nullptr;
}
int32_t recCloseFile(uint64_t file) {
    out("CFileMgr::CloseFile(" + num((long long)file) + ")");
    return 0;
}
void recFurnExit(void* self) {
    out("FurnitureManager::Exit(" + tagPtr(self) + ")");
}
// Model persis badan ReturnInteriorToPool: AddItem ke pool
// global (lihat header soal inline).
void recReturnInterior(void* self, void* interior) {
    (void)self;
    addItemModel(g_seed->gIntMan[g_side] + kPoolInt, interior);
}
void recGroupInit(void* self, void* entity, int32_t groupId) {
    for (int j = 0; j < 8; ++j)
        wr<void*>(self, 0x20 + j * 8, nullptr);
    std::memset(static_cast<char*>(self) + 0x70, 0, 0x100);
    wr<void*>(self, 0x10, entity);
    wr<int8_t>(self, 0x19, (int8_t)groupId);
    wr<int8_t>(self, 0x1B, 0);
    wr<uint8_t>(self, 0x68, 0);
    wr<uint8_t>(self, 0x69, 0);
    wr<uint8_t>(self, 0x170, 0);
    wr<uint8_t>(self, 0x171, 0);
    wr<uint8_t>(self, 0x172, 0);
    out("InteriorGroup::Init(" + tagPtr(self) + "," +
        tagPtr(entity) + "," + num(groupId) + ")");
}
void recGroupExit(void* self) {
    out("InteriorGroup::Exit(" + tagPtr(self) + ")");
    applyNextOverride(self, g_exitNext);
}
void recGroupUpdate(void* self) {
    out("InteriorGroup::Update(" + tagPtr(self) + ")");
    applyNextOverride(self, g_updateNext);
}
void recGroupSetup(void* self) {
    out("InteriorGroup::Setup(" + tagPtr(self) + ")");
}
void recGroupAddInterior(void* self, void* interior) {
    for (int j = 0; j < 8; ++j) {
        if (!rd<void*>(self, 0x20 + j * 8)) {
            wr<void*>(self, 0x20 + j * 8, interior);
            wr<int8_t>(self, 0x1B,
                       (int8_t)(rd<int8_t>(self, 0x1B) + 1));
            break;
        }
    }
    out("InteriorGroup::AddInterior(" + tagPtr(self) + "," +
        tagPtr(interior) + ")");
}
int32_t recInteriorInit(void* self, const Vec3* pos) {
    out("Interior::Init(" + tagPtr(self) + "," + tagPtr(pos) +
        "=" + vecLog(*pos) + ")->" + num(g_intInitRet));
    return g_intInitRet;
}
void* recGetFurniture(void* self, void* entity) {
    int v = g_furnIdx < g_furnQueue.size()
                ? g_furnQueue[g_furnIdx++]
                : -99;
    void* ret = v == 0 ? (void*)g_fix[g_side].furn : nullptr;
    out("Interior::GetFurnitureEntity(" + tagPtr(self) + "," +
        tagPtr(entity) + ")->" +
        (v == -99 ? std::string("BADQUEUE") : tagPtr(ret)));
    return ret;
}
int32_t recInteriorBBox(void* self, void* furn, Vec3* corners) {
    for (int i = 0; i < 8; ++i)
        corners[i] = {i * 1.5f, i * -2.0f, i + 0.25f};
    out("Interior::GetBoundingBox(" + tagPtr(self) + "," +
        tagPtr(furn) + "," + tagPtr(corners) + ")->" +
        num(g_bboxRet));
    return g_bboxRet;
}
void* recFindPlayer(int32_t idx) {
    int v = (idx >= -1 && idx <= 1) ? g_presetPlayer[idx + 1]
                                    : -99;
    void* ret = v >= 0 ? (void*)g_fix[g_side].ped[v] : nullptr;
    out("FindPlayerPed(" + num(idx) + ")->" +
        (v == -99 ? std::string("BADARG") : tagPtr(ret)));
    return ret;
}
void* recGetTask(void* mgr) {
    int v = g_taskIdx < g_taskQueue.size()
                ? g_taskQueue[g_taskIdx++]
                : -99;
    void* ret = v == 1 ? (void*)g_fix[g_side].task : nullptr;
    out("CTaskManager::GetActiveTask(" + tagPtr(mgr) + ")->" +
        (v == -99 ? std::string("BADQUEUE") : tagPtr(ret)));
    return ret;
}
int32_t recGetTaskType(void* task) {
    out("Task::GetType(" + tagPtr(task) + ")->" +
        num(g_taskType));
    return g_taskType;
}
void recFindObjects(const Vec3* pos, float radius,
                    int32_t dist2D, int16_t* count,
                    int32_t maxCount, void** entities,
                    int32_t b0, int32_t b1, int32_t b2,
                    int32_t b3, int32_t b4) {
    for (size_t i = 0; i < g_findEnts.size(); ++i)
        entities[i] = entP(g_side, g_findEnts[i]);
    *count = (int16_t)g_findCount;
    // dist2D + 5 flag adalah bool di tanda tangan asli:
    // compiler hanya menjamin byte rendah, bit atas register
    // sampah (batch34 w48_visible: rev flags berisi sampah
    // vs orig 10000). Mask &0xFF agar log membandingkan
    // nilai bool, bukan sampah register.
    std::string t = "CWorld::FindObjectsInRange(" +
                    vecLog(*pos) + "," + fbits(radius) + "," +
                    num(dist2D & 0xFF) + ",max=" + num(maxCount) +
                    ",flags=" + num(b0 & 0xFF) + num(b1 & 0xFF) +
                    num(b2 & 0xFF) + num(b3 & 0xFF) +
                    num(b4 & 0xFF) + ")->count=" +
                    num(g_findCount) + "[";
    for (size_t i = 0; i < g_findEnts.size(); ++i) {
        if (i) t += ",";
        t += "E" + num(g_findEnts[i]);
    }
    t += "]";
    out(t);
}
void* recGet2dEffect(void* model, int32_t index) {
    const unsigned char* q =
        static_cast<const unsigned char*>(model);
    int mi = -1;
    if (q >= g_fix[g_side].model[0] &&
        q < g_fix[g_side].model[0] + sizeof g_fix[g_side].model)
        mi = int((q - g_fix[g_side].model[0]) / 0x40);
    void* ret = nullptr;
    std::string tag = "BADMAP";
    if (mi >= 0 && index >= 0 &&
        index < (int32_t)g_fxMap[mi].size()) {
        ret = fxP(g_side, g_fxMap[mi][index]);
        tag = tagPtr(ret);
    }
    out("CBaseModelInfo::Get2dEffect(" + tagPtr(model) + "," +
        num(index) + ")->" + tag);
    return ret;
}
void recAllocMatrix(void* entity) {
    void* m = matP(g_side, g_allocMatIdx);
    wr<void*>(entity, 0x18, m);
    out("CPlaceable::AllocateMatrix(" + tagPtr(entity) +
        ")->" + tagPtr(m));
}
void recUpdateMatrix(const void* transform, void* matrix) {
    Vec3 pos = rd<Vec3>(transform, 0);
    float heading = rd<float>(transform, 0xC);
    float f[16] = {1, 0, 0, 0, 0, 1, 0, 0,
                   0, 0, 1, 0, pos.x, pos.y, pos.z, 0};
    std::memcpy(matrix, f, sizeof f);
    out("CSimpleTransform::UpdateMatrix(" + tagPtr(transform) +
        "=" + vecLog(pos) + "/" + fbits(heading) + "," +
        tagPtr(matrix) + ")");
}
Vec3 recMatVec(const float* m, const Vec3* v) {
    Vec3 r{m[0] * v->x + m[4] * v->y + m[8] * v->z + m[12],
           m[1] * v->x + m[5] * v->y + m[9] * v->z + m[13],
           m[2] * v->x + m[6] * v->y + m[10] * v->z + m[14]};
    out("MatVec(" + tagPtr(m) + "," + vecLog(*v) + ")->" +
        vecLog(r));
    return r;
}

// ------------------------------------------------------- GOT perekam
void** findGotSlot(void* fnPtr, const char* name) {
    Dl_info info{};
    if (!fnPtr || !dladdr(fnPtr, &info) || !info.dli_fbase)
        return nullptr;
    uintptr_t base = reinterpret_cast<uintptr_t>(info.dli_fbase);
    const auto* eh = reinterpret_cast<const Elf64_Ehdr*>(base);
    if (std::memcmp(eh->e_ident, ELFMAG, SELFMAG) != 0)
        return nullptr;
    const Elf64_Dyn* dyn = nullptr;
    for (int i = 0; i < eh->e_phnum; ++i) {
        const auto* ph = reinterpret_cast<const Elf64_Phdr*>(
            base + eh->e_phoff + i * eh->e_phentsize);
        if (ph->p_type == PT_DYNAMIC)
            dyn = reinterpret_cast<const Elf64_Dyn*>(base +
                                                     ph->p_vaddr);
    }
    if (!dyn) return nullptr;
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
    if (!symtab || !strtab) return nullptr;
    for (int r = 0; r < 2; ++r) {
        if (!ranges[r]) continue;
        for (size_t off = 0; off + sizeof(Elf64_Rela) <= sizes[r];
             off += sizeof(Elf64_Rela)) {
            const auto* rel = reinterpret_cast<const Elf64_Rela*>(
                ranges[r] + off);
            unsigned sym = ELF64_R_SYM(rel->r_info);
            if (!sym) continue;
            const auto* s = reinterpret_cast<const Elf64_Sym*>(
                symtab + sym * sizeof(Elf64_Sym));
            const char* symName =
                reinterpret_cast<const char*>(strtab + s->st_name);
            if (std::strcmp(symName, name) == 0)
                return reinterpret_cast<void**>(base +
                                                 rel->r_offset);
        }
    }
    return nullptr;
}

struct GotPatch {
    void** slot = nullptr;
    void* old = nullptr;
    bool ok = false;
    bool apply(void** s, void* value) {
        slot = s;
        long ps = sysconf(_SC_PAGESIZE);
        if (!slot || ps <= 0) return false;
        uintptr_t page = reinterpret_cast<uintptr_t>(slot) &
                         ~(uintptr_t)(ps - 1);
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
    Seed seed;
    ~Sides() {
        for (auto& p : patches) p.restore();
        seed.restore();
        g_seed = nullptr;
    }
};

using ExitFn = void (*)(void*);
using UpdateFn = bool (*)(void*);
using VisibleFn = int32_t (*)(void*, void*, int32_t);
using PruneFn = void (*)(void*, void*, int32_t, int32_t, float);
using BBoxFn = uint8_t (*)(void*, void*, void*);
using IsVisFn = uint8_t (*)(void*, void*, void*);
using SameFn = void (*)(void*, void*, int32_t);
using InitFn = uint8_t (*)(void*);

struct Fns {
    ExitFn exitFn[2];
    UpdateFn update[2];
    VisibleFn visible[2];
    PruneFn prune[2];
    BBoxFn bbox[2];
    IsVisFn isVis[2];
    SameFn same[2];
    InitFn init[2];
};

// Patch ke-22 slot sink kedua DSO (ReturnInteriorToPool
// opsional, lihat header); anchor = Update per sisi
// (setup, klaimnya di case w48_update).
bool setup(dt::Ctx& c, Sides& s, Fns& f) {
    if (!c.pair("_ZN17InteriorManager_c4ExitEv", f.exitFn[0],
                f.exitFn[1]) ||
        !c.pair("_ZN17InteriorManager_c6UpdateEv", f.update[0],
                f.update[1]) ||
        !c.pair("_ZN17InteriorManager_c17GetVisibleEffects"
                "EP20InteriorEffectInfo_ti",
                f.visible[0], f.visible[1]) ||
        !c.pair("_ZN17InteriorManager_c19PruneVisibleEffects"
                "EP20InteriorEffectInfo_tiif",
                f.prune[0], f.prune[1]) ||
        !c.pair("_ZN17InteriorManager_c14GetBoundingBox"
                "EP7CEntityP7CVector",
                f.bbox[0], f.bbox[1]) ||
        !c.pair("_ZN17InteriorManager_c23IsInteriorEffect"
                "VisibleEP9C2dEffectP7CEntity",
                f.isVis[0], f.isVis[1]) ||
        !c.pair("_ZN17InteriorManager_c23AddSameGroupEffect"
                "InfosEP20InteriorEffectInfo_ti",
                f.same[0], f.same[1]) ||
        !c.pair("_ZN17InteriorManager_c4InitEv", f.init[0],
                f.init[1]))
        return false;
    if (!s.seed.resolve(c)) return false;
    g_seed = &s.seed;
    struct Sink {
        const char* mangled;
        void* fn;
        bool required;
    };
    const Sink sinks[] = {
        {"_ZN6List_c7AddItemEP10ListItem_c",
         reinterpret_cast<void*>(&recAddItem), true},
        {"_ZN6List_c10RemoveItemEP10ListItem_c",
         reinterpret_cast<void*>(&recRemoveItem), true},
        {"_ZN6List_c10RemoveHeadEv",
         reinterpret_cast<void*>(&recRemoveHead), true},
        {"_ZN6List_c9RemoveAllEv",
         reinterpret_cast<void*>(&recRemoveAll), true},
        {"_ZN8CFileMgr8OpenFileEPKcS1_",
         reinterpret_cast<void*>(&recOpenFile), true},
        {"_ZN11CFileLoader8LoadLineEy",
         reinterpret_cast<void*>(&recLoadLine), true},
        {"_ZN8CFileMgr9CloseFileEy",
         reinterpret_cast<void*>(&recCloseFile), true},
        {"_ZN18FurnitureManager_c4ExitEv",
         reinterpret_cast<void*>(&recFurnExit), true},
        {"_ZN17InteriorManager_c20ReturnInteriorToPool"
         "EP10Interior_c",
         reinterpret_cast<void*>(&recReturnInterior), false},
        {"_ZN15InteriorGroup_c4InitEP7CEntityi",
         reinterpret_cast<void*>(&recGroupInit), true},
        {"_ZN15InteriorGroup_c4ExitEv",
         reinterpret_cast<void*>(&recGroupExit), true},
        {"_ZN15InteriorGroup_c6UpdateEv",
         reinterpret_cast<void*>(&recGroupUpdate), true},
        {"_ZN15InteriorGroup_c11AddInteriorEP10Interior_c",
         reinterpret_cast<void*>(&recGroupAddInterior), true},
        {"_ZN15InteriorGroup_c5SetupEv",
         reinterpret_cast<void*>(&recGroupSetup), true},
        {"_ZN10Interior_c4InitEP5RwV3d",
         reinterpret_cast<void*>(&recInteriorInit), true},
        {"_ZN10Interior_c18GetFurnitureEntityEP7CEntity",
         reinterpret_cast<void*>(&recGetFurniture), true},
        {"_ZN10Interior_c14GetBoundingBoxEP17FurnitureEntity_c"
         "P7CVector",
         reinterpret_cast<void*>(&recInteriorBBox), true},
        {"_Z13FindPlayerPedi",
         reinterpret_cast<void*>(&recFindPlayer), true},
        {"_ZNK12CTaskManager13GetActiveTaskEv",
         reinterpret_cast<void*>(&recGetTask), true},
        {"_ZN6CWorld18FindObjectsInRangeERK7CVectorfbPss"
         "PP7CEntitybbbbb",
         reinterpret_cast<void*>(&recFindObjects), true},
        {"_ZN14CBaseModelInfo11Get2dEffectEi",
         reinterpret_cast<void*>(&recGet2dEffect), true},
        {"_ZN10CPlaceable14AllocateMatrixEv",
         reinterpret_cast<void*>(&recAllocMatrix), true},
        {"_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix",
         reinterpret_cast<void*>(&recUpdateMatrix), true},
        {"_ZmlRK7CMatrixRK7CVector",
         reinterpret_cast<void*>(&recMatVec), true},
    };
    bool ok = true;
    for (int side = 0; side < 2; ++side) {
        void* anchor = reinterpret_cast<void*>(f.update[side]);
        for (const Sink& sink : sinks) {
            std::vector<void**> slots;
            if (side) {
                std::string revName =
                    std::string("rev_") + sink.mangled;
                if (void** slot =
                        findGotSlot(anchor, revName.c_str()))
                    slots.push_back(slot);
                if (void** slot =
                        findGotSlot(anchor, sink.mangled))
                    slots.push_back(slot);
            } else if (void** slot =
                           findGotSlot(anchor, sink.mangled)) {
                slots.push_back(slot);
            }
            if (sink.required)
                c.check(!slots.empty(),
                        (std::string("w48 slot GOT ") +
                         (side ? "rev " : "orig ") + sink.mangled)
                            .c_str());
            if (slots.empty()) {
                if (sink.required) ok = false;
                continue;
            }
            for (void** slot : slots) {
                bool dup = false;
                for (auto& p : s.patches)
                    if (p.slot == slot) dup = true;
                if (dup) continue;
                s.patches.emplace_back();
                if (!s.patches.back().apply(slot, sink.fn))
                    ok = false;
            }
        }
    }
    c.check(ok, "w48 GOT patch sink interior-manager");
    return ok;
}

// Jalankan skrip yang sama di kedua sisi, bandingkan log
// gabungan persis + model substring wajib (anti no-op).
template <typename F>
void script(dt::Ctx& c, const std::vector<std::string>& want,
            const char* what, F&& fn) {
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
        std::string msg = std::string(what) + " log beda @" +
                          num((long long)i) + " orig=" +
                          (i < logs[0].size() ? logs[0][i]
                                              : "<habis>") +
                          " rev=" +
                          (i < logs[1].size() ? logs[1][i]
                                              : "<habis>");
        c.check(false, msg.c_str());
        return;
    }
    std::string joined;
    for (const auto& line : logs[0]) joined += line + "\n";
    for (const std::string& w : want) {
        if (joined.find(w) == std::string::npos) {
            c.check(false,
                    (std::string(what) + " model hilang: " + w)
                        .c_str());
            return;
        }
    }
    c.check(true, what);
}

} // namespace wave48

// ------------------------------------------------------------- cases
DT_TEST(wave48, w48_exit, "_ZN17InteriorManager_c4ExitEv") {
    using namespace wave48;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    script(c,
           {"List::RemoveAll(LIST_GRP)->0",
            "List::RemoveAll(POOL_INT)->0",
            "List::RemoveAll(POOL_GRP)->0",
            "FurnitureManager::Exit(GFURNMAN)"},
           "w48 exit kosong", [&](int side) {
               f.exitFn[side](mgrP(side));
               out(stateLog(side));
           });
    script(c,
           {"InteriorGroup::Exit(G0)",
            "InteriorGroup::Exit(G2)",
            "FurnitureManager::Exit(GFURNMAN)",
            "lists{LIST_GRP[]n=0tail=null"},
           "w48 exit next sesudah Exit", [&](int side) {
               setGrpList(side, kListGrp, {0, 1, 2});
               setIntList(side, kPoolInt, {0, 1});
               setGrpList(side, kPoolGrp, {3});
               g_exitNext[0] = 2; // G1 terlewat
               f.exitFn[side](mgrP(side));
               out(stateLog(side));
           });
    script(c, {"InteriorGroup::Exit(G3)"}, "w48 exit satu",
           [&](int side) {
               setGrpList(side, kListGrp, {3});
               f.exitFn[side](mgrP(side));
               out(stateLog(side));
           });
}

DT_TEST(wave48, w48_init, "_ZN17InteriorManager_c4InitEv") {
    using namespace wave48;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    script(c,
           {"List::AddItem(GPOOL,INT0)->0",
            "List::AddItem(GPOOL,INT7)->7",
            "List::AddItem(POOL_GRP,G0)->0",
            "List::AddItem(POOL_GRP,G7)->7",
            "List::AddItem(FURNPOOL,FURNENT0)->0",
            "List::AddItem(FURNPOOL,FURNENT511)->511",
            "CFileMgr::OpenFile(data\\furnitur.dat,rb)->0",
            "CFileLoader::LoadLine(0)->null",
            "CFileMgr::CloseFile(0)",
            "FURNPOOL[FURNENT511>FURNENT510",
            "ret=1",
            "state(freeze=0,active=1,activePeds=1,entry=null,"
            "stealIds=0,stealable=0,"
            "pedsAlive=01010101010101010101010101010101,"
            "time=-180000",
            "POOL_GRP[G7>G6>G5>G4>G3>G2>G1>G0]n=8tail=G0",
            "GPOOL[INT7>INT6>INT5>INT4>INT3>INT2>INT1>INT0]"
            "n=8tail=INT0",
            "G0{id=0,gid=60", "G7{id=7,gid=67"},
           "w48 init penuh", [&](int side) {
               wr<uint8_t>(mgrP(side), 0x5338, 9);
               wr<uint8_t>(mgrP(side), 0x5339, 9);
               wr<uint8_t>(mgrP(side), 0x533A, 9);
               wr<int32_t>(mgrP(side), 0x4E08, 7);
               wr<int32_t>(mgrP(side), 0x4F0C, 9);
               std::memset(mgrP(side) + 0x5310, 0xAA, 16);
               wr<int32_t>(mgrP(side), 0x533C, 123);
               uint8_t ret = f.init[side](mgrP(side));
               out("ret=" + num(ret));
               out(stateLog(side));
           });
    script(c,
           {"List::AddItem(FURNPOOL,FURNENT511)->511",
            "CFileMgr::CloseFile(0)", "ret=1",
            "POOL_INT[DUMMY0]n=1tail=DUMMY0",
            "LIST_GRP[DUMMY1]n=1tail=DUMMY1",
            "POOL_GRP[G7>G6>G5>G4>G3>G2>G1>G0>DUMMY0]n=9"
            "tail=DUMMY0"},
           "w48 init pool lama", [&](int side) {
               setListRaw(mgrP(side) + kPoolInt,
                          {g_fix[side].dummy[0]});
               setListRaw(mgrP(side) + kListGrp,
                          {g_fix[side].dummy[1]});
               setListRaw(mgrP(side) + kPoolGrp,
                          {g_fix[side].dummy[0]});
               uint8_t ret = f.init[side](mgrP(side));
               out("ret=" + num(ret));
               out(stateLog(side));
           });
}

DT_TEST(wave48, w48_bbox,
        "_ZN17InteriorManager_c14GetBoundingBoxEP7CEntityP7CVector") {
    using namespace wave48;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    script(c,
           {"Interior::GetFurnitureEntity(INT0,E0)->null",
            "Interior::GetFurnitureEntity(INT1,E0)->FURN",
            "Interior::GetBoundingBox(INT1,FURN,CORNERS)->1",
            "ret=1"},
           "w48 bbox hit kedua", [&](int side) {
               setGrpList(side, kListGrp, {0, 1});
               wr<void*>(grpP(side, 0), 0x20, intP(side, 0));
               wr<void*>(grpP(side, 0), 0x30, intP(side, 1));
               wr<void*>(grpP(side, 1), 0x20, intP(side, 2));
               g_furnQueue = {-1, 0};
               uint8_t ret = f.bbox[side](mgrP(side),
                                          entP(side, 0),
                                          g_fix[side].corners);
               out("ret=" + num(ret));
               out(cornersLog(side));
               out(stateLog(side));
           });
    script(c,
           {"Interior::GetFurnitureEntity(INT2,E1)->null",
            "ret=0"},
           "w48 bbox semua null", [&](int side) {
               setGrpList(side, kListGrp, {0, 1});
               wr<void*>(grpP(side, 0), 0x20, intP(side, 0));
               wr<void*>(grpP(side, 0), 0x30, intP(side, 1));
               wr<void*>(grpP(side, 1), 0x20, intP(side, 2));
               g_furnQueue = {-1, -1, -1};
               uint8_t ret = f.bbox[side](mgrP(side),
                                          entP(side, 1),
                                          g_fix[side].corners);
               out("ret=" + num(ret));
               out(cornersLog(side));
               out(stateLog(side));
           });
    script(c, {"ret=0", "lists{LIST_GRP[]n=0tail=null"},
           "w48 bbox daftar kosong", [&](int side) {
               uint8_t ret = f.bbox[side](mgrP(side),
                                          entP(side, 0),
                                          g_fix[side].corners);
               out("ret=" + num(ret));
               out(cornersLog(side));
               out(stateLog(side));
           });
    script(c,
           {"Interior::GetBoundingBox(INT0,FURN,CORNERS)->0",
            "ret=0"},
           "w48 bbox hit ret nol", [&](int side) {
               setGrpList(side, kListGrp, {0});
               wr<void*>(grpP(side, 0), 0x20, intP(side, 0));
               g_furnQueue = {0};
               g_bboxRet = 0;
               uint8_t ret = f.bbox[side](mgrP(side),
                                          entP(side, 0),
                                          g_fix[side].corners);
               out("ret=" + num(ret));
               out(cornersLog(side));
               out(stateLog(side));
           });
}

DT_TEST(wave48, w48_is_visible,
        "_ZN17InteriorManager_c23IsInteriorEffectVisibleEP9C2dEffectP7CEntity") {
    using namespace wave48;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    auto run = [&](int side, void* effect) {
        uint8_t ret = f.isVis[side](mgrP(side), effect,
                                    entP(side, 0));
        out("ret=" + num(ret));
        out(stateLog(side));
    };
    script(c,
           {"FindPlayerPed(0)->PED0", "FindPlayerPed(1)->null",
            "ret=1"},
           "w48 visible kamera", [&](int side) {
               wr<Vec3>(g_fix[side].ped[0], 0x8, {50, 0, 0});
               run(side, nullptr); // effect diabaikan
           });
    script(c, {"FindPlayerPed(1)->null", "ret=1"},
           "w48 visible player0", [&](int side) {
               wr<Vec3>(g_seed->camera[side], 0x8, {50, 0, 0});
               wr<Vec3>(g_fix[side].ped[0], 0x8, {0, 0, 0});
               run(side, fxP(side, 0));
           });
    script(c,
           {"FindPlayerPed(1)->PED1", "ret=1"},
           "w48 visible player1", [&](int side) {
               wr<Vec3>(g_seed->camera[side], 0x8, {50, 0, 0});
               wr<Vec3>(g_fix[side].ped[0], 0x8, {60, 0, 0});
               wr<Vec3>(g_fix[side].ped[1], 0x8, {0, 0, 0});
               g_presetPlayer[2] = 1;
               run(side, fxP(side, 0));
           });
    script(c, {"FindPlayerPed(1)->PED1", "ret=0"},
           "w48 visible semua luar", [&](int side) {
               wr<Vec3>(g_seed->camera[side], 0x8, {50, 0, 0});
               wr<Vec3>(g_fix[side].ped[0], 0x8, {60, 0, 0});
               wr<Vec3>(g_fix[side].ped[1], 0x8, {70, 0, 0});
               g_presetPlayer[2] = 1;
               run(side, fxP(side, 0));
           });
    script(c,
           {"CPlaceable::AllocateMatrix(E0)->MT1",
            "CSimpleTransform::UpdateMatrix(E0+0x8=",
            "ret=1"},
           "w48 visible allocate matrix", [&](int side) {
               setEnt(side, 0, 13, 100, true, {5, 0, 0}, -1);
               g_allocMatIdx = 1;
               wr<Vec3>(g_seed->camera[side], 0x8, {5, 0, 0});
               wr<Vec3>(g_fix[side].ped[0], 0x8, {50, 0, 0});
               run(side, fxP(side, 0));
           });
    script(c, {"ret=1"}, "w48 visible rotasi dalam",
           [&](int side) {
               // x' = 10 - y, y' = x: box x[9,10] y[0,2]
               setMat(side, 0, 0, -1, 0, 1, 0, 0, 0, 0, 1,
                      {10, 0, 0});
               setModel(side, 0, 0, {0, 0, 0}, {2, 1, 1});
               wr<Vec3>(g_seed->camera[side], 0x8,
                        {9.5f, 1, 0.5f});
               wr<Vec3>(g_fix[side].ped[0], 0x8, {50, 0, 0});
               run(side, fxP(side, 0));
           });
    script(c, {"ret=0"}, "w48 visible rotasi luar",
           [&](int side) {
               setMat(side, 0, 0, -1, 0, 1, 0, 0, 0, 0, 1,
                      {10, 0, 0});
               setModel(side, 0, 0, {0, 0, 0}, {2, 1, 1});
               wr<Vec3>(g_seed->camera[side], 0x8,
                        {10.5f, 1, 0.5f});
               wr<Vec3>(g_fix[side].ped[0], 0x8, {50, 0, 0});
               run(side, fxP(side, 0));
           });
}

DT_TEST(wave48, w48_same_group,
        "_ZN17InteriorManager_c23AddSameGroupEffectInfosEP20InteriorEffectInfo_ti") {
    using namespace wave48;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    script(c,
           {"CBaseModelInfo::Get2dEffect(MODEL0,0)->FX1",
            "CBaseModelInfo::Get2dEffect(MODEL0,11)->FX12",
            "infos[n=1;0{ent=E0,nfx=8,fx=[FX0,FX1,FX5,FX6,"
            "FX7,FX8,FX9,FX10],ids=[1,0,4,5,6,7,8,9]"},
           "w48 same-group cap", [&](int side) {
               setModel(side, 0, 12, {-1, -1, -1}, {1, 1, 1});
               setFx(side, 3, {0, 0, 0}, 4, 3); // type != 5
               setFx(side, 4, {0, 0, 0}, 5, 9); // group beda
               g_fxMap[0] = {1, 2, 3, 4, 5, 6,
                             7, 8, 9, 10, 11, 12};
               setInfo(side, 0, 0, 1, {0}, {1}, 0, 777.0f);
               f.same[side](mgrP(side), infoP(side, 0), -5);
               out(infoLog(side, 1));
               out(stateLog(side));
           });
    script(c,
           {"infos[n=1;0{ent=E0,nfx=8,fx=[FX0,FX1,FX2,FX3,"
            "FX4,FX5,FX6,FX7],ids=[0,1,2,3,4,5,6,7]"},
           "w48 same-group penuh", [&](int side) {
               setModel(side, 0, 3, {-1, -1, -1}, {1, 1, 1});
               g_fxMap[0] = {8, 9, 10};
               setInfo(side, 0, 0, 8, {0, 1, 2, 3, 4, 5, 6, 7},
                       {0, 1, 2, 3, 4, 5, 6, 7}, 0, 777.0f);
               f.same[side](mgrP(side), infoP(side, 0), 99);
               out(infoLog(side, 1));
               out(stateLog(side));
           });
    script(c, {"infos[n=1;0{ent=E0,nfx=1,fx=[FX0],ids=[0]"},
           "w48 same-group model kosong", [&](int side) {
               setInfo(side, 0, 0, 1, {0}, {0}, 0, 777.0f);
               f.same[side](mgrP(side), infoP(side, 0), 0);
               out(infoLog(side, 1));
               out(stateLog(side));
           });
}

DT_TEST(wave48, w48_prune,
        "_ZN17InteriorManager_c19PruneVisibleEffectsEP20InteriorEffectInfo_tiif") {
    using namespace wave48;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    script(c,
           {"infos[n=2;0{ent=E0,nfx=2,fx=[FX0,FX1],"
            "ids=[0,1],dist=0x44424000,culled=1};"
            "1{ent=E1,nfx=1,fx=[FX2],ids=[0],"
            "dist=0x44424000,culled=0}]"},
           "w48 prune no-op", [&](int side) {
               setInfo(side, 0, 0, 2, {0, 1}, {0, 1}, 1,
                       777.0f);
               setInfo(side, 1, 1, 1, {2}, {0}, 0, 777.0f);
               f.prune[side](mgrP(side), infoP(side, 0), 2, 8,
                             20.0f);
               out(infoLog(side, 2));
               out(stateLog(side));
           });
    script(c,
           {"MatVec(MT0,",
            "infos[n=4;0{ent=E1,nfx=1,fx=[FX2],ids=[0],"
            "dist=0x3f800000,culled=1};"
            "1{ent=E2,nfx=2,fx=[FX3,FX4],ids=[0,1],"
            "dist=0x40800000,culled=0};"
            "2{ent=E0,nfx=2,fx=[FX0,FX1],ids=[0,1],"
            "dist=0x41c80000,culled=1};"
            "3{ent=E3,nfx=1,fx=[FX5],ids=[0],"
            "dist=0x461c4000,culled=1}]"},
           "w48 prune sort+kapasitas", [&](int side) {
               setFx(side, 0, {3, 4, 999}, 5, 3); // z diabaikan
               setFx(side, 1, {6, 8, 0}, 5, 3);
               setFx(side, 2, {1, 0, 0}, 5, 3);
               setFx(side, 3, {2, 0, 0}, 5, 3);
               setFx(side, 4, {0, 3, 0}, 5, 3);
               setFx(side, 5, {100, 0, 0}, 5, 3);
               setInfo(side, 0, 0, 2, {0, 1}, {0, 1}, 0,
                       777.0f);
               setInfo(side, 1, 1, 1, {2}, {0}, 1, 777.0f);
               setInfo(side, 2, 2, 2, {3, 4}, {0, 1}, 0,
                       777.0f);
               setInfo(side, 3, 3, 1, {5}, {0}, 0, 777.0f);
               f.prune[side](mgrP(side), infoP(side, 0), 4, 3,
                             10.0f);
               out(infoLog(side, 4));
               out(stateLog(side));
           });
    script(c,
           {"infos[n=3;0{ent=E0,nfx=1,fx=[FX0],ids=[0],"
            "dist=0x3f800000,culled=0};"
            "1{ent=E1,nfx=1,fx=[FX1],ids=[0],"
            "dist=0x41c80000,culled=1};"
            "2{ent=E2,nfx=1,fx=[FX2],ids=[0],"
            "dist=0x41d00000,culled=1}]"},
           "w48 prune cull jarak", [&](int side) {
               setFx(side, 0, {1, 0, 0}, 5, 3);
               setFx(side, 1, {5, 0, 0}, 5, 3);
               setFx(side, 2, {5, 1, 0}, 5, 3);
               setInfo(side, 0, 0, 1, {0}, {0}, 0, 777.0f);
               setInfo(side, 1, 1, 1, {1}, {0}, 0, 777.0f);
               setInfo(side, 2, 2, 1, {2}, {0}, 0, 777.0f);
               f.prune[side](mgrP(side), infoP(side, 0), 3, 2,
                             4.0f);
               out(infoLog(side, 3));
               out(stateLog(side));
           });
    script(c,
           {"CPlaceable::AllocateMatrix(E0)->MT1",
            "infos[n=2;0{ent=E0,nfx=1,fx=[FX0],ids=[0],"
            "dist=0x3f800000,culled=0};"
            "1{ent=E1,nfx=1,fx=[FX1],ids=[0],"
            "dist=0x42c80000,culled=1}]"},
           "w48 prune allocate matrix", [&](int side) {
               setEnt(side, 0, 13, 100, true, {1, 0, 0}, -1);
               g_allocMatIdx = 1;
               setFx(side, 0, {0, 0, 0}, 5, 3);
               setFx(side, 1, {10, 0, 0}, 5, 3);
               setInfo(side, 0, 0, 1, {0}, {0}, 0, 777.0f);
               setInfo(side, 1, 1, 1, {1}, {0}, 0, 777.0f);
               f.prune[side](mgrP(side), infoP(side, 0), 2, 1,
                             20.0f);
               out(infoLog(side, 2));
               out(stateLog(side));
           });
}

DT_TEST(wave48, w48_visible,
        "_ZN17InteriorManager_c17GetVisibleEffectsEP20InteriorEffectInfo_ti") {
    using namespace wave48;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    auto setupMain = [&](int side) {
        setEnt(side, 0, 13, 100, false, {0, 0, 0}, 0);
        setEnt(side, 1, 5, 101, true, {0, 0, 0}, 1);
        setEnt(side, 2, 13, 102, true, {0, 0, 0}, 2);
        setEnt(side, 3, 9, 103, true, {0, 0, 0}, 3);
        setEnt(side, 4, 13, 104, true, {0, 0, 0}, 4);
        setMatIdent(side, 4, {100, 0, 0});
        setModel(side, 2, 4, {-1, -1, -1}, {1, 1, 1});
        setModel(side, 3, 2, {-1, -1, -1}, {1, 1, 1});
        setModel(side, 4, 1, {-1, -1, -1}, {1, 1, 1});
        setFx(side, 0, {0, 0, 0}, 4, 3);
        setFx(side, 1, {0, 0, 0}, 5, 3);
        setFx(side, 2, {0, 0, 0}, 5, 3);
        setFx(side, 3, {0, 0, 0}, 5, 9);
        setFx(side, 4, {0, 0, 0}, 5, 3);
        setFx(side, 5, {0, 0, 0}, 5, 4);
        setFx(side, 6, {0, 0, 0}, 5, 7);
        g_fxMap[2] = {0, 1, 2, 3};
        g_fxMap[3] = {4, 5};
        g_fxMap[4] = {6};
        g_findEnts = {0, 1, 2, 3, 4};
        g_findCount = 5;
    };
    script(c,
           {"CWorld::FindObjectsInRange(",
            "flags=10000)->count=5[E0,E1,E2,E3,E4]",
            "ret=3",
            "infos[n=3;0{ent=E2,nfx=2,fx=[FX1,FX2],"
            "ids=[1,2]",
            "1{ent=E2,nfx=2,fx=[FX2,FX1],ids=[2,1]",
            "2{ent=E3,nfx=1,fx=[FX4],ids=[0]"},
           "w48 visible utama", [&](int side) {
               setupMain(side);
               int32_t ret = f.visible[side](mgrP(side),
                                             infoP(side, 0), 32);
               out("ret=" + num(ret));
               out(infoLog(side, ret > 0 ? ret : 0));
               out(stateLog(side));
           });
    script(c, {"->count=0[]", "ret=0"}, "w48 visible count nol",
           [&](int side) {
               g_findCount = 0;
               int32_t ret = f.visible[side](mgrP(side),
                                             infoP(side, 0), 32);
               out("ret=" + num(ret));
               out(stateLog(side));
           });
    script(c, {"->count=-1[]", "ret=0"},
           "w48 visible count negatif", [&](int side) {
               g_findCount = -1;
               int32_t ret = f.visible[side](mgrP(side),
                                             infoP(side, 0), 32);
               out("ret=" + num(ret));
               out(stateLog(side));
           });
    script(c,
           {"ret=1",
            "infos[n=1;0{ent=E2,nfx=1,fx=[FX1],ids=[0]"},
           "w48 visible cap", [&](int side) {
               setEnt(side, 2, 13, 102, true, {0, 0, 0}, 2);
               setEnt(side, 3, 9, 103, true, {0, 0, 0}, 3);
               setModel(side, 2, 1, {-1, -1, -1}, {1, 1, 1});
               setModel(side, 3, 1, {-1, -1, -1}, {1, 1, 1});
               g_fxMap[2] = {1};
               g_fxMap[3] = {4};
               g_findEnts = {2, 3};
               g_findCount = 2;
               int32_t ret = f.visible[side](mgrP(side),
                                             infoP(side, 0), 1);
               out("ret=" + num(ret));
               out(infoLog(side, ret > 0 ? ret : 0));
               out(stateLog(side));
           });
    script(c,
           {"ret=2",
            "infos[n=2;0{ent=E2,nfx=2,fx=[FX1,FX2],"
            "ids=[0,1]",
            "1{ent=E2,nfx=2,fx=[FX2,FX1],ids=[1,0]"},
           "w48 visible duplikat se-group", [&](int side) {
               setEnt(side, 2, 13, 102, true, {0, 0, 0}, 2);
               setModel(side, 2, 2, {-1, -1, -1}, {1, 1, 1});
               g_fxMap[2] = {1, 2};
               g_findEnts = {2};
               g_findCount = 1;
               int32_t ret = f.visible[side](mgrP(side),
                                             infoP(side, 0), 32);
               out("ret=" + num(ret));
               out(infoLog(side, ret > 0 ? ret : 0));
               out(stateLog(side));
           });
}

DT_TEST(wave48, w48_update, "_ZN17InteriorManager_c6UpdateEv") {
    using namespace wave48;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    auto run = [&](int side) {
        bool ret = f.update[side](mgrP(side));
        out(std::string("ret=") + (ret ? "1" : "0"));
        out(stateLog(side));
    };
    script(c,
           {"ret=0", "state(freeze=1",
            "LIST_GRP[G0]n=1tail=G0"},
           "w48 update freeze", [&](int side) {
               wr<uint8_t>(mgrP(side), 0x5338, 1);
               setGrpList(side, kListGrp, {0});
               run(side);
           });
    script(c,
           {"FindPlayerPed(-1)->PED2",
            "InteriorGroup::Exit(G0)",
            "List::RemoveItem(LIST_GRP,G0)->2",
            "List::AddItem(POOL_GRP,G0)->1",
            "InteriorGroup::Exit(G1)",
            "List::AddItem(POOL_GRP,G1)->2",
            "ret=0",
            "POOL_GRP[G1>G0>G2]n=3tail=G2"},
           "w48 update player area nol", [&](int side) {
               setGrpList(side, kListGrp, {0, 1});
               setGrpList(side, kPoolGrp, {2});
               setIntList(side, kPoolInt, {0});
               run(side); // ped2 areaCode 0
           });
    script(c, {"FindPlayerPed(-1)->PED2", "ret=0"},
           "w48 update tidak aktif", [&](int side) {
               wr<uint8_t>(g_fix[side].ped[2], 0x4A, 5);
               wr<uint8_t>(mgrP(side), 0x5339, 0);
               run(side);
           });
    script(c,
           {"CTaskManager::GetActiveTask(TASKMGR+8)->null",
            "ret=0"},
           "w48 update task null", [&](int side) {
               wr<uint8_t>(g_fix[side].ped[2], 0x4A, 5);
               g_taskQueue = {0};
               run(side);
           });
    script(c,
           {"Task::GetType(TASK)->709", "ret=0"},
           "w48 update task type 0x2C5", [&](int side) {
               wr<uint8_t>(g_fix[side].ped[2], 0x4A, 5);
               g_taskQueue = {1, 1};
               g_taskType = 0x2C5;
               // vtable palsu task: getType di +0x28
               static void* vtable[8];
               vtable[5] =
                   reinterpret_cast<void*>(&recGetTaskType);
               wr<void*>(g_fix[side].task, 0, vtable);
               run(side);
           });

    auto setupFull = [&](int side, bool overrideNext) {
        wr<uint8_t>(g_fix[side].ped[2], 0x4A, 5);
        g_taskQueue = {1, 1};
        g_taskType = 0x123;
        static void* vtable[8];
        vtable[5] = reinterpret_cast<void*>(&recGetTaskType);
        wr<void*>(g_fix[side].task, 0, vtable);
        *g_seed->timerMs[side] = 987654;
        setEnt(side, 2, 13, 102, true, {2, 3, 4}, 2);
        setMatIdent(side, 2, {2, 3, 4});
        setEnt(side, 3, 9, 103, true, {0, 0, 0}, 3);
        setModel(side, 2, 2, {-10, -10, -10}, {10, 10, 10});
        setModel(side, 3, 1, {-1, -1, -1}, {1, 1, 1});
        setFx(side, 1, {1, 2, 3}, 5, 3);
        setFx(side, 2, {4, 5, 6}, 5, 3);
        setFx(side, 4, {100, 0, 0}, 5, 4); // culled Prune
        // E4: 6 effect jauh agar total Prune > 8 (kalau
        // tidak, Prune no-op dan info jauh tidak culled).
        setEnt(side, 4, 13, 104, true, {0, 0, 0}, 4);
        setModel(side, 4, 6, {-1, -1, -1}, {1, 1, 1});
        for (int i = 7; i <= 12; ++i)
            setFx(side, i, {100, 0, 0}, 5, 7);
        g_fxMap[2] = {1, 2};
        g_fxMap[3] = {4};
        g_fxMap[4] = {7, 8, 9, 10, 11, 12};
        g_findEnts = {2, 3, 4};
        g_findCount = 3;
        setGrpList(side, kListGrp, {0, 1});
        wr<void*>(grpP(side, 0), 0x10, entP(side, 2));
        wr<int8_t>(grpP(side, 0), 0x19, 3);
        wr<void*>(grpP(side, 1), 0x10, entP(side, 3));
        wr<int8_t>(grpP(side, 1), 0x19, 4);
        setGrpList(side, kPoolGrp, {5, 6});
        setIntList(side, kPoolInt, {0, 1, 2});
        if (overrideNext) g_updateNext[5] = -1;
    };
    script(c,
           {"InteriorGroup::Exit(G1)",
            "List::RemoveHead(POOL_GRP)->G1",
            "InteriorGroup::Init(G1,E2,3)",
            "List::AddItem(LIST_GRP,G1)->1",
            "List::RemoveHead(POOL_INT)->INT0",
            "Interior::Init(INT0,FX1=",
            "InteriorGroup::AddInterior(G1,INT0)",
            "Interior::Init(INT1,FX2=",
            "InteriorGroup::Setup(G1)",
            "InteriorGroup::Init(G5,E2,3)",
            "InteriorGroup::Setup(G5)",
            "InteriorGroup::Update(G5)",
            "InteriorGroup::Update(G1)",
            "InteriorGroup::Update(G0)",
            "ret=1", "time=987654",
            "INT0{id=24,box=FX1+0x10,grp=G1,area=13}",
            "INT1{id=25,box=FX2+0x10,grp=G1,area=13}",
            "INT2{id=25,box=FX2+0x10,grp=G5,area=13}",
            "G1{id=51,gid=3,ent=E2,entry=ENTRY,nint=2,"
            "ints=[INT0,INT1,null,null,null,null,null,null]}",
            "G5{id=55,gid=3,ent=E2,entry=ENTRY,nint=1,"
            "ints=[INT2,null,null,null,null,null,null,null]}"},
           "w48 update creation penuh", [&](int side) {
               setupFull(side, false);
               run(side);
           });
    script(c,
           {"InteriorGroup::Update(G5)", "ret=1",
            "LIST_GRP[G5]n=3tail=G0"},
           "w48 update next sesudah Update", [&](int side) {
               setupFull(side, true);
               run(side);
           });
    script(c,
           {"List::RemoveHead(POOL_INT)->null",
            "InteriorGroup::Setup(G5)",
            "InteriorGroup::Setup(G6)", "ret=1"},
           "w48 update pool interior kurang", [&](int side) {
               wr<uint8_t>(g_fix[side].ped[2], 0x4A, 5);
               g_taskQueue = {1, 1};
               static void* vtable[8];
               vtable[5] =
                   reinterpret_cast<void*>(&recGetTaskType);
               wr<void*>(g_fix[side].task, 0, vtable);
               setEnt(side, 2, 13, 102, true, {2, 3, 4}, 2);
               setMatIdent(side, 2, {2, 3, 4});
               setModel(side, 2, 2, {-10, -10, -10},
                        {10, 10, 10});
               setFx(side, 1, {1, 2, 3}, 5, 3);
               setFx(side, 2, {4, 5, 6}, 5, 3);
               g_fxMap[2] = {1, 2};
               g_findEnts = {2};
               g_findCount = 1;
               setGrpList(side, kPoolGrp, {5, 6});
               setIntList(side, kPoolInt, {0});
               run(side);
           });
    script(c,
           {"CWorld::FindObjectsInRange(", "->count=0[]",
            "InteriorGroup::Exit(G0)", "ret=0"},
           "w48 update visible kosong", [&](int side) {
               wr<uint8_t>(g_fix[side].ped[2], 0x4A, 5);
               g_taskQueue = {1, 1};
               static void* vtable[8];
               vtable[5] =
                   reinterpret_cast<void*>(&recGetTaskType);
               wr<void*>(g_fix[side].task, 0, vtable);
               g_findCount = 0;
               setGrpList(side, kListGrp, {0});
               run(side);
           });
}
