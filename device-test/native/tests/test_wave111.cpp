// Differential A/B wave 111: kantong dtor Tasks substantif
// yang terlewat blanket-avoid "dtor" --
// CTaskComplexPlayHandSignalAnim D1/D2 (308 byte, alias
// satu badan 0x5D889C) + CTaskComplexProstituteSolicit
// D1/D2 (104 byte, alias satu badan 0x62FAF0) = 4 simbol,
// 824 byte baris ledger, 2 badan. HEAD 26519dd (wave110),
// verified 12.636/18.265 (69,18%).
//
// Audit ulang (ledger + regex DT_TEST gen_includes.py +
// status-overrides.csv saat file ini ditulis): sisa
// belum-terklaim 1.403 baris / 1.379 nama unik / 900.516
// byte, semuanya `reversed`; sesudah file ini 1.399 /
// 1.375, cases 15.263 -> 15.265. Rekonsiliasi per
// subsystem sisa: Core/Math 244/246.520, RenderWare
// 232/100.392, World/Streaming 213/143.292, Library/CRT
// 200/163.088, Audio 106/76.420, Platform/Input
// 104/76.380, Game/Other 102/12.924, Entity/Physics
// 36/16.216, Weapons 36/37.112, Models 32/6.980, Vehicle
// 31/9.564, Collision 22/9.720, Tasks 15/1.008, HUD/UI
// 9/196, Ped 8/336, FX 5/20, Events 5/20, Animation
// 3/280. Dtor seluruh sisa 120 baris/8.088 byte (41x
// 4-byte, 23x 36-byte, sisanya rantai vtable/base atau
// D0); Tasks sisa persis 9 dtor abstrak 4-byte + 2 badan
// ini + 2 D0-nya.
//
// Kenapa kantong ini terlewat (pola wave92): penolakan
// lama pra-GOT-recorder -- wave6/11: PlayHandSignalAnim
// D0/D1/D2 "dtor reads the ms_modelInfoPtrs global array
// (state differs per lib)", ProstituteSolicit D0/D1/D2
// "dtor calls FindPlayerPed(-1) (live player state)".
// Wave101-110 mengulang blanket "hanya dtor". Alasan itu
// gugur per simbol oleh infra wave37-110: TERAMATI disasm
// + relokasi libGTASA.so ab39a4ce di samptest (alamat+
// ukuran sama ledger; hash terkunci 12527bfd BELUM
// TERBUKTI untuk rincian slot ini) -- kedua badan hanya
// menyentuh self fabrikasi, global slot GLOB_DAT
// (ms_modelInfoPtrs, ms_aAnimBlocks, ms_animBlock,
// vtable kedua kelas), dan sink slot JUMP_SLOT
// (CBaseModelInfo::RemoveRef, CAnimManager::
// RemoveAnimBlockRef, CStreaming::RemoveModel,
// FindPlayerPed, CEntity::CleanUpOldReference, tail-call
// CTaskComplex D2). Semua diganti perekam/storage
// fabrikasi per sisi pola wave108-110; tidak ada
// gate/skeleton/live-state. D0 kedua kelas (36/112 byte)
// TIDAK ikut: deleting-dtor daftar hindari. Dtor lain
// yang lebih besar sisa: CObject D1/D2 504 (sisa besar
// CObject), TextureDatabaseRuntime 444, ES2Texture 288,
// OALBuffer 128 -- semua keluarga hindari; CPlaceable/
// CAnimBlendAssociation/CPed/CVehicle dst. hanya D0
// tersisa (D1/D2 sudah diklaim gelombang lama).
//
// Alasan jujur per badan (TERAMATI source/game/Task/
// TaskComplexPlayHandSignalAnim.{h,cpp} +
// TaskComplexProstituteSolicit.{h,cpp} + disasm):
// PlayHandSignalAnim self 0x28, flag byte +0x20 (bit0
// referencedLeft, bit1 referencedRight, bit2
// referencedAnims, bit3 useFatHands; bit4-7 tak disentuh):
// vtable+0x10 ditulis ke self+0, model kiri/kanan
// 394/395 atau 396/397 (fat) dari ms_modelInfoPtrs,
// RemoveRef per flag referenced dengan flag byte dibaca
// ulang sesudah tiap sink, lalu referencedAnims ->
// RemoveAnimBlockRef(ms_animBlock dibaca ulang), selain
// itu refcount uint16 +0x22 kedua model dibaca SESUDAH
// RemoveRef dan bila salah satu 0 serta ms_animBlock
// != -1 dan refcount blok animasi (stride 0x20, +0x12)
// 0 -> RemoveModel(ms_animBlock+25575); ekor tail-call
// CTaskComplex D2. ProstituteSolicit self 0x40: vtable
// ditulis, FindPlayerPed(-1) sekali, bila player ada:
// intelligence = player+0x540, slot intelligence+0xC8
// bila non-null -> CleanUpOldReference(slot, &slot) lalu
// slot=null (store sesudah sink, menimpa mutasi perekam),
// lalu bit8 flag uint16 +0x3C (m_bSexCamModeEnabled)
// dibersihkan hanya bila terpasang saat dibaca sesudah
// sink (bit lain utuh, tanpa store bila sudah bersih);
// ekor tail-call CTaskComplex D2. Perilaku di seberang
// sink (isi RemoveRef/RemoveAnimBlockRef/RemoveModel/
// FindPlayerPed/CleanUpOldReference/base-dtor asli)
// bukan badan kedua dtor ini dan tidak diklaim.
//
// Yang ditolak gelombang ini: D0 kedua kelas ini; sisa
// daftar hindari wave39-110 utuh (CCheat, NVEvent/
// AppEventHandler/RsEventHandler, RwIm2D/CFont
// render-print, jpeg, deflate/trees, png_image, mpg123,
// OpenAL/OAL, NvAPKInit/Size/Close, RQ draw/texture-
// target-shader/rqInit/SwapBuffers, CdStream/CStreaming
// sebagai klaim, EmuRenderTarget/barstate/ImplShader/
// EmuShader/ES2Shader, InteriorShop/BreakObject/clouds/
// fluff, Rs*/skeleton, baintogl/basprigl, RQES2Texture/
// Shader, CGlass/C3dMarkers/CMirrors, im3dpipe, callback
// traversal Clump/Ped/Models, CustomBuilding renderer
// gate, RwRenderState, OpenGLLights, CShadowCamera
// D1/D2, TextureDatabaseRuntime/Entry, PlantMgr/
// PostEffects/WaterLevel, CFileLoader, CAEAudioHardware,
// p2core (StalacAlloc gate statik TU wave22),
// textureCompare (staticOffsets statik TU wave22),
// MP3Bank, AEStream, ColStore/IplStore, Shopping, D0
// deleting-dtor, CRope/CRopes, CCollision sisa,
// CAEPedSpeech, Interior_c/Group, CPlayerInfo, Fire/
// Projectile/Coronas/InteriorOffice, Main/Entity/
// Renderer/World, Roadsign/MobileMenu, nested Init/Fx
// Init, loader Init_overlay, sisa besar CObject/CCarCtrl/
// CCamera/CCam/CVehicleModelInfo/Models/Vehicle/Audio/
// Radio, LoadPathSplines, CWeapon/CShadows/CPhysical/
// CAEVehicleAudioEntity mahal, CopyObjectsCB,
// CMemoryMgr::InternalRealloc, CGridRef::Init,
// CPad::UpdatePads/Update, TexelToColor8888,
// SecuromStateDisplay, DoGameState, AND_SystemInitialize,
// CAEStreamingChannel, CAESoundManager::Service,
// nvGetSystemCapabilities, MenuScreen, CPlayerSkin,
// CAEStreamThread, TextureDatabaseEntry,
// CPlantColEntEntry, C3dMarker, DrawBorderAroundTexture/
// GetShadowRwTexture, gate/skeleton kecil wave61-110,
// kantong wave92-110 yang sudah tuntas). Kandidat
// berikutnya: audit ulang dtor template CPool<COctTree>
// D2 96 + CStore<CPedModelInfo,278> D2 92 dan
// CSpecialFX::AddWeaponStreak 640 per sink sebelum
// simbol besar berikutnya; jangan paksa bila gate.
//
// Semantik perekam yang memutasi dinyatakan eksplisit:
// RemoveRef mode dec mengurangi refcount model yang
// diterima (membuktikan refcount dibaca sesudah sink);
// mode lain hanya pada panggilan pertama: membersihkan
// bit1, memasang bit2, membalik bit3 fat (model kanan
// berubah), mengganti ms_animBlock, menukar entri
// ms_modelInfoPtrs[394] (sumber refcount berubah).
// RemoveAnimBlockRef/RemoveModel mode mutasi mengotori
// flag+ms_animBlock sesudahnya (badan tak menulis ulang,
// hanya tail base-dtor). FindPlayerPed mengembalikan
// preset null/player fabrikasi dan mode mutasi memasang/
// membersihkan bit8, menukar slot, atau menukar
// intelligence player sebelum badan membacanya.
// CleanUpOldReference mode mutasi menulis *slot atau
// mengubah bit8 (badan membaca flag sesudahnya dan
// men-null-kan slot apa pun isi mutasi). Perekam lain
// hanya mencatat argumen persis (pointer ditag nama
// fabrikasinya) + snapshot flag. Model-check hadir+absen
// per skrip memastikan kedua sisi yang sama-sama no-op
// tidak lulus diam-diam (vtable+0x10 dan base-dtor wajib
// hadir di setiap panggilan). Cabang yang sengaja tidak
// dibandingkan: entri ms_modelInfoPtrs null pada jalur
// refcount else (deref unchecked; null hanya diteruskan
// ke sink RemoveRef pada jalur referenced+anims),
// ms_animBlock negatif selain -1 atau di luar fabrikasi
// pada jalur else (indeks unchecked; nilai ekstrem hanya
// diteruskan ke sink RemoveAnimBlockRef), intelligence
// null saat player ada (deref unchecked), dan isi di
// seberang semua sink.
//
// Klaim file ini: 4 simbol, 2 case, semua `reversed`,
// dipanggil literal di body case-nya (D1 dan D2
// keduanya dipanggil tiap skrip):
//   w111_task_dtor_handsignal
//     CTaskComplexPlayHandSignalAnim D1/D2 0x5D889C
//   w111_task_dtor_prostitute
//     CTaskComplexProstituteSolicit D1/D2 0x62FAF0
//
// BELUM TERBUKTI: file ini belum dijalankan di perangkat
// (ADB offline saat ditulis); slot GOT sink+global di
// DSO terkunci 12527bfd dan di libdtrev.so belum
// terverifikasi (setup gagal eksplisit bila slot wajib
// hilang, termasuk bila rev meng-inline base-dtor);
// verified tidak naik karena file ini ditulis.
// Integrator: regen cases.inc/ledger.inc lewat
// device-test/tools/gen_includes.py; case yang lulus
// menaikkan tepat simbol daftarnya.
#define _GNU_SOURCE 1
#include "../framework.h"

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

namespace wave111 {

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
std::string hex8(unsigned v) {
    char buf[8];
    std::snprintf(buf, sizeof buf, "%02x", v & 0xFFu);
    return buf;
}
std::string hex16(unsigned v) {
    char buf[8];
    std::snprintf(buf, sizeof buf, "%04x", v & 0xFFFFu);
    return buf;
}

// Layout TERAMATI header kedua kelas + disasm:
// PlayHandSignalAnim self 0x28 (vtable +0, animId +0x18,
// blend +0x1C, flag byte +0x20); model refcount uint16
// +0x22; blok animasi stride 0x20 refcount +0x12;
// ProstituteSolicit self 0x40 (punter +0x18, flag uint16
// +0x3C bit8); player intelligence +0x540; intelligence
// slot +0xC8.
struct Fixture {
    alignas(16) unsigned char self[0x40];
    alignas(16) unsigned char vtable[0x80];
    alignas(16) void* modelPtrs[400];
    alignas(16) unsigned char models[4][0x30];
    alignas(16) unsigned char animBlocks[6 * 0x20];
    alignas(8) int32_t animBlock;
    alignas(16) unsigned char player[0x600];
    alignas(16) unsigned char intel[2][0x100];
    alignas(16) unsigned char entities[2][0x40];
};
Fixture g_fix[2];
int g_side = 0;

int g_counts[6] = {0};
int g_removeRefCalls = 0;
int g_mutRemoveRef = 0; // 1 dec, 2 clear bit1, 3 set bit2,
                        // 4 toggle fat, 5 animBlock=mutVal,
                        // 6 swap ptrs[394]
int32_t g_mutVal = 0;
bool g_mutTailSink = false;
int g_playerRet = 0;    // 0 null, 1 player fabrikasi
int g_mutFindPlayer = 0; // 1 set bit8, 2 clear bit8,
                         // 3 slot=entity1, 4 intel=intel1
int g_mutCleanUp = 0;   // 1 *slot=entity1, 2 set bit8,
                        // 3 clear bit8

std::string tagPtr(const void* p) {
    if (!p) return "null";
    Fixture& F = g_fix[g_side];
    if (p == F.self) return "self";
    if (p == F.vtable) return "vtable";
    if (p == F.vtable + 0x10) return "vtable+10";
    if (p == F.modelPtrs) return "modelPtrs";
    for (int i = 0; i < 4; ++i)
        if (p == F.models[i]) return "model" + num(i);
    if (p == F.animBlocks) return "animBlocks";
    if (p == &F.animBlock) return "animBlock";
    if (p == F.player) return "player";
    for (int i = 0; i < 2; ++i) {
        if (p == F.intel[i]) return "intel" + num(i);
        if (p == F.intel[i] + 0xC8)
            return "intel" + num(i) + ".slot";
        if (p == F.entities[i]) return "entity" + num(i);
    }
    return "other";
}

void resetRun() {
    g_out.clear();
    std::memset(g_counts, 0, sizeof g_counts);
}

// ---------------------------------------------------------- recorders
void rec_removeRef(void* model) {
    ++g_counts[0];
    ++g_removeRefCalls;
    Fixture& F = g_fix[g_side];
    out("CBaseModelInfo::RemoveRef[sink](" + tagPtr(model) +
        ",flags=" + hex8(F.self[0x20]) +
        (g_mutRemoveRef ? ",mut" + num(g_mutRemoveRef) : "") +
        ")");
    if (g_mutRemoveRef == 1) {
        if (model)
            wr<uint16_t>(model, 0x22,
                         (uint16_t)(rd<uint16_t>(model, 0x22) - 1));
    } else if (g_removeRefCalls == 1) {
        if (g_mutRemoveRef == 2)
            F.self[0x20] &= (unsigned char)~0x02u;
        else if (g_mutRemoveRef == 3)
            F.self[0x20] |= 0x04u;
        else if (g_mutRemoveRef == 4)
            F.self[0x20] ^= 0x08u;
        else if (g_mutRemoveRef == 5)
            F.animBlock = g_mutVal;
        else if (g_mutRemoveRef == 6)
            F.modelPtrs[394] = (void*)F.models[2];
    }
}
void mutTail() {
    if (!g_mutTailSink) return;
    Fixture& F = g_fix[g_side];
    F.self[0x20] = 0xFF;
    F.animBlock = 99;
}
void rec_removeAnimBlockRef(int32_t block) {
    ++g_counts[1];
    out("CAnimManager::RemoveAnimBlockRef[sink](" + num(block) +
        (g_mutTailSink ? ",mutate" : "") + ")");
    mutTail();
}
void rec_removeModel(int32_t model) {
    ++g_counts[2];
    out("CStreaming::RemoveModel[sink](" + num(model) +
        (g_mutTailSink ? ",mutate" : "") + ")");
    mutTail();
}
void* rec_findPlayerPed(int32_t index) {
    ++g_counts[4];
    Fixture& F = g_fix[g_side];
    out("FindPlayerPed[sink](" + num(index) +
        (g_mutFindPlayer ? ",mut" + num(g_mutFindPlayer) : "") +
        ")->" + (g_playerRet ? "player" : "null"));
    if (g_mutFindPlayer == 1)
        wr<uint16_t>(F.self, 0x3C,
                     (uint16_t)(rd<uint16_t>(F.self, 0x3C) | 0x100u));
    else if (g_mutFindPlayer == 2)
        wr<uint16_t>(F.self, 0x3C,
                     (uint16_t)(rd<uint16_t>(F.self, 0x3C) &
                                ~0x100u));
    else if (g_mutFindPlayer == 3)
        wr<void*>(F.intel[0], 0xC8, (void*)F.entities[1]);
    else if (g_mutFindPlayer == 4)
        wr<void*>(F.player, 0x540, (void*)F.intel[1]);
    return g_playerRet ? (void*)F.player : nullptr;
}
void rec_cleanUp(void* entity, void** slot) {
    ++g_counts[5];
    Fixture& F = g_fix[g_side];
    out("CEntity::CleanUpOldReference[sink](" + tagPtr(entity) +
        "," + tagPtr(slot) + ",slotVal=" +
        tagPtr(slot ? *slot : nullptr) +
        ",flags16=" + hex16(rd<uint16_t>(F.self, 0x3C)) +
        (g_mutCleanUp ? ",mut" + num(g_mutCleanUp) : "") + ")");
    if (g_mutCleanUp == 1 && slot)
        *slot = (void*)F.entities[1];
    else if (g_mutCleanUp == 2)
        wr<uint16_t>(F.self, 0x3C,
                     (uint16_t)(rd<uint16_t>(F.self, 0x3C) | 0x100u));
    else if (g_mutCleanUp == 3)
        wr<uint16_t>(F.self, 0x3C,
                     (uint16_t)(rd<uint16_t>(F.self, 0x3C) &
                                ~0x100u));
}
void rec_baseDtor(void* self) {
    ++g_counts[3];
    out("CTaskComplex::D2[sink](" + tagPtr(self) +
        ",vtable=" + tagPtr(rd<void*>(self, 0)) + ")");
}

// ------------------------------------------------------------- seeding
void seedBase(int side) {
    Fixture& F = g_fix[side];
    std::memset(&F, 0, sizeof F);
    for (int i = 0; i < 0x40; ++i)
        F.self[i] = (unsigned char)(0xA0 + i);
    wr<void*>(F.self, 0, (void*)F.entities[0]);
    wr<void*>(F.self, 0x18, (void*)F.entities[1]);
    F.self[0x20] = 0;
    wr<uint16_t>(F.self, 0x3C, 0);
    for (int i = 0; i < 400; ++i) F.modelPtrs[i] = nullptr;
    for (int i = 0; i < 4; ++i) {
        F.modelPtrs[394 + i] = (void*)F.models[i];
        for (int k = 0; k < 0x30; ++k)
            F.models[i][k] = (unsigned char)(0xB0 + k);
        wr<uint16_t>(F.models[i], 0x22, (uint16_t)(i + 1));
    }
    for (int i = 0; i < 6 * 0x20; ++i)
        F.animBlocks[i] = (unsigned char)(0xC0 + (i & 0xF));
    for (int i = 0; i < 6; ++i)
        wr<uint16_t>(F.animBlocks, i * 0x20 + 0x12,
                     (uint16_t)(10 + i));
    F.animBlock = 3;
    for (int i = 0; i < 0x600; ++i)
        F.player[i] = (unsigned char)(0xD0 + (i & 0xF));
    wr<void*>(F.player, 0x540, (void*)F.intel[0]);
    for (int j = 0; j < 2; ++j) {
        for (int i = 0; i < 0x100; ++i)
            F.intel[j][i] = (unsigned char)(0xE0 + (i & 0xF));
        wr<void*>(F.intel[j], 0xC8, (void*)F.entities[j]);
    }
    g_mutRemoveRef = 0;
    g_mutVal = 0;
    g_mutTailSink = false;
    g_playerRet = 0;
    g_mutFindPlayer = 0;
    g_mutCleanUp = 0;
}
void setHand(int side, unsigned flags, int r0, int r1, int r2,
             int r3, int32_t animBlock, int blockRef) {
    Fixture& F = g_fix[side];
    // animId +0x18 nilai int tetap: seedBase mengisi pointer
    // punter di offset sama, dumpHand membacanya sebagai
    // int32 (low32 alamat fixture beda per sisi -> fail
    // wave111 2026-12-19 animId orig != rev).
    wr<int32_t>(F.self, 0x18, 321);
    F.self[0x20] = (unsigned char)flags;
    const int refs[4] = {r0, r1, r2, r3};
    for (int i = 0; i < 4; ++i)
        wr<uint16_t>(F.models[i], 0x22, (uint16_t)refs[i]);
    F.animBlock = animBlock;
    for (int i = 0; i < 6; ++i)
        wr<uint16_t>(F.animBlocks, i * 0x20 + 0x12,
                     (uint16_t)blockRef);
}
void setProst(int side, int playerRet, int slotEntity,
              unsigned flags16) {
    Fixture& F = g_fix[side];
    g_playerRet = playerRet;
    wr<void*>(F.intel[0], 0xC8,
              slotEntity < 0 ? nullptr
                             : (void*)F.entities[slotEntity]);
    wr<uint16_t>(F.self, 0x3C, (uint16_t)flags16);
}
void dumpCounts() {
    out("counts removeRef=" + num(g_counts[0]) +
        " removeAnimBlockRef=" + num(g_counts[1]) +
        " removeModel=" + num(g_counts[2]) +
        " baseDtor=" + num(g_counts[3]) +
        " findPlayer=" + num(g_counts[4]) +
        " cleanUp=" + num(g_counts[5]));
}
void dumpHand() {
    Fixture& F = g_fix[g_side];
    std::string refs, ptrs, blocks;
    for (int i = 0; i < 4; ++i) {
        refs += (i ? "," : "") +
                num(rd<uint16_t>(F.models[i], 0x22));
        ptrs += (i ? "," : "") + tagPtr(F.modelPtrs[394 + i]);
    }
    for (int i = 0; i < 6; ++i)
        blocks += (i ? "," : "") +
                  num(rd<uint16_t>(F.animBlocks, i * 0x20 + 0x12));
    out("self vtable=" + tagPtr(rd<void*>(F.self, 0)) +
        " flags=" + hex8(F.self[0x20]) +
        " animId=" + num(rd<int32_t>(F.self, 0x18)) +
        " refs=" + refs + " ptrs=" + ptrs +
        " animBlock=" + num(F.animBlock) +
        " blockRefs=" + blocks);
    dumpCounts();
}
void dumpProst() {
    Fixture& F = g_fix[g_side];
    out("self vtable=" + tagPtr(rd<void*>(F.self, 0)) +
        " punter=" + tagPtr(rd<void*>(F.self, 0x18)) +
        " flags16=" + hex16(rd<uint16_t>(F.self, 0x3C)) +
        " intel=" + tagPtr(rd<void*>(F.player, 0x540)) +
        " slot0=" + tagPtr(rd<void*>(F.intel[0], 0xC8)) +
        " slot1=" + tagPtr(rd<void*>(F.intel[1], 0xC8)));
    dumpCounts();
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

constexpr uint32_t kM_hand = 1u << 0;
constexpr uint32_t kM_prost = 1u << 1;

struct Sink {
    const char* name;
    void* fn;
    uint32_t mask;
};
const Sink kSinks[] = {
    {"_ZN14CBaseModelInfo9RemoveRefEv",
     reinterpret_cast<void*>(&rec_removeRef), kM_hand},
    {"_ZN12CAnimManager18RemoveAnimBlockRefEi",
     reinterpret_cast<void*>(&rec_removeAnimBlockRef), kM_hand},
    {"_ZN10CStreaming11RemoveModelEi",
     reinterpret_cast<void*>(&rec_removeModel), kM_hand},
    {"_Z13FindPlayerPedi",
     reinterpret_cast<void*>(&rec_findPlayerPed), kM_prost},
    {"_ZN7CEntity19CleanUpOldReferenceEPPS_",
     reinterpret_cast<void*>(&rec_cleanUp), kM_prost},
    {"_ZN12CTaskComplexD2Ev",
     reinterpret_cast<void*>(&rec_baseDtor), kM_hand | kM_prost},
};

struct Fns {
    void* fn[4][2];
};
const char* const kClaimNames[4] = {
    "_ZN30CTaskComplexPlayHandSignalAnimD1Ev",
    "_ZN30CTaskComplexPlayHandSignalAnimD2Ev",
    "_ZN29CTaskComplexProstituteSolicitD1Ev",
    "_ZN29CTaskComplexProstituteSolicitD2Ev",
};

bool setup(dt::Ctx& c, Sides& s, Fns& f, uint32_t want) {
    for (int i = 0; i < 4; ++i) {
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
                    (std::string("w111 slot GOT ") +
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
            {"_ZN10CModelInfo16ms_modelInfoPtrsE",
             (void*)F.modelPtrs, kM_hand},
            {"_ZN12CAnimManager14ms_aAnimBlocksE",
             (void*)F.animBlocks, kM_hand},
            {"_ZN30CTaskComplexPlayHandSignalAnim12ms_animBlockE",
             (void*)&F.animBlock, kM_hand},
            {"_ZTV30CTaskComplexPlayHandSignalAnim",
             (void*)F.vtable, kM_hand},
            {"_ZTV29CTaskComplexProstituteSolicit",
             (void*)F.vtable, kM_prost},
        };
        for (const Global& g : globals) {
            if (!(g.mask & want)) continue;
            bool found = false;
            patchName(side, g.name, g.value, found);
            c.check(found,
                    (std::string("w111 slot GOT data ") +
                     (side ? "rev " : "orig ") + g.name)
                        .c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w111 GOT patch sink+global dtor Tasks");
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

} // namespace wave111

// ------------------------------------------------------------- cases
DT_TEST(wave111, w111_task_dtor_handsignal,
        "_ZN30CTaskComplexPlayHandSignalAnimD1Ev",
        "_ZN30CTaskComplexPlayHandSignalAnimD2Ev") {
    using namespace wave111;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_hand)) return;
    using Fn = void (*)(void*);
    auto call = [&](int side, int which) {
        std::memset(g_counts, 0, sizeof g_counts);
        g_removeRefCalls = 0;
        out(which ? "call D2" : "call D1");
        reinterpret_cast<Fn>(f.fn[which][side])(g_fix[side].self);
        dumpHand();
    };
    script(c,
           {"call D1", "call D2",
            "CTaskComplex::D2[sink](self,vtable=vtable+10)",
            "self vtable=vtable+10 flags=00",
            "counts removeRef=0 removeAnimBlockRef=0 "
            "removeModel=0 baseDtor=1"},
           {"RemoveRef[sink]", "RemoveModel[sink]",
            "RemoveAnimBlockRef[sink]"},
           "w111 handsignal tanpa referenced refcount hidup",
           [&](int side) {
               for (int v = 0; v < 2; ++v) {
                   seedBase(side);
                   setHand(side, 0, 1, 2, 3, 4, 3, 7);
                   call(side, v);
               }
           });
    script(c,
           {"CStreaming::RemoveModel[sink](25578)",
            "counts removeRef=0 removeAnimBlockRef=0 "
            "removeModel=1 baseDtor=1",
            "counts removeRef=0 removeAnimBlockRef=0 "
            "removeModel=0 baseDtor=1"},
           {"RemoveRef[sink]", "RemoveAnimBlockRef[sink]"},
           "w111 handsignal refcount nol remove model gerbang",
           [&](int side) {
               // Kiri 0 + blok 0 -> RemoveModel(3+25575).
               for (int v = 0; v < 2; ++v) {
                   seedBase(side);
                   setHand(side, 0, 0, 2, 3, 4, 3, 0);
                   call(side, v);
               }
               // Kanan 0 tapi ms_animBlock -1 -> tidak.
               for (int v = 0; v < 2; ++v) {
                   seedBase(side);
                   setHand(side, 0, 1, 0, 3, 4, -1, 0);
                   call(side, v);
               }
               // Kiri 0 tapi refcount blok hidup -> tidak.
               for (int v = 0; v < 2; ++v) {
                   seedBase(side);
                   setHand(side, 0, 0, 0, 3, 4, 3, 5);
                   call(side, v);
               }
           });
    script(c,
           {"CStreaming::RemoveModel[sink](25575)",
            "flags=08", "flags=f8"},
           {"RemoveRef[sink]", "RemoveAnimBlockRef[sink]"},
           "w111 handsignal fat indeks 396 397 bit tinggi utuh",
           [&](int side) {
               // Fat: 396 refcount 0 (394/395 nol tak relevan).
               for (int v = 0; v < 2; ++v) {
                   seedBase(side);
                   setHand(side, 0x08, 0, 0, 0, 9, 0, 0);
                   call(side, v);
               }
               // Fat + bit tinggi: 396/397 hidup -> diam.
               for (int v = 0; v < 2; ++v) {
                   seedBase(side);
                   setHand(side, 0xF8, 0, 0, 1, 1, 0, 0);
                   call(side, v);
               }
           });
    script(c,
           {"CBaseModelInfo::RemoveRef[sink](model0,flags=03)",
            "CBaseModelInfo::RemoveRef[sink](model1,flags=03)",
            "counts removeRef=2 removeAnimBlockRef=0 "
            "removeModel=0 baseDtor=1",
            "CStreaming::RemoveModel[sink](25578)",
            "refs=0,0,3,4"},
           {"RemoveAnimBlockRef[sink]"},
           "w111 handsignal referenced urutan refcount sesudah",
           [&](int side) {
               // Refcount tetap hidup sesudah RemoveRef.
               for (int v = 0; v < 2; ++v) {
                   seedBase(side);
                   setHand(side, 0x03, 5, 6, 3, 4, 3, 0);
                   call(side, v);
               }
               // Perekam dec: 1,1 -> 0,0 -> RemoveModel.
               for (int v = 0; v < 2; ++v) {
                   seedBase(side);
                   setHand(side, 0x03, 1, 1, 3, 4, 3, 0);
                   g_mutRemoveRef = 1;
                   call(side, v);
               }
           });
    script(c,
           {"CAnimManager::RemoveAnimBlockRef[sink](-1)",
            "CAnimManager::RemoveAnimBlockRef[sink](5)",
            "counts removeRef=2 removeAnimBlockRef=1 "
            "removeModel=0 baseDtor=1",
            "counts removeRef=0 removeAnimBlockRef=1 "
            "removeModel=0 baseDtor=1"},
           {"RemoveModel[sink]"},
           "w111 handsignal referencedAnims jalur anim block",
           [&](int side) {
               for (int v = 0; v < 2; ++v) {
                   seedBase(side);
                   setHand(side, 0x07, 0, 0, 3, 4, -1, 0);
                   call(side, v);
               }
               for (int v = 0; v < 2; ++v) {
                   seedBase(side);
                   setHand(side, 0x04, 0, 0, 3, 4, 5, 0);
                   call(side, v);
               }
           });
    script(c,
           {"RemoveRef[sink](model0,flags=03,mut2)",
            "counts removeRef=1",
            "RemoveAnimBlockRef[sink](3)",
            "RemoveRef[sink](model3,flags=0b,mut4)"},
           {"RemoveRef[sink](model1,flags=0b"},
           "w111 handsignal mutasi flag dibaca ulang",
           [&](int side) {
               // Clear bit1: kanan tak di-RemoveRef.
               for (int v = 0; v < 2; ++v) {
                   seedBase(side);
                   setHand(side, 0x03, 5, 6, 3, 4, 3, 7);
                   g_mutRemoveRef = 2;
                   call(side, v);
               }
               // Set bit2: jalur anims, bukan else.
               for (int v = 0; v < 2; ++v) {
                   seedBase(side);
                   setHand(side, 0x03, 0, 0, 3, 4, 3, 0);
                   g_mutRemoveRef = 3;
                   call(side, v);
               }
               // Toggle fat: kanan jadi model3 (397).
               for (int v = 0; v < 2; ++v) {
                   seedBase(side);
                   setHand(side, 0x03, 5, 6, 3, 4, 3, 7);
                   g_mutRemoveRef = 4;
                   call(side, v);
               }
           });
    script(c,
           {"CStreaming::RemoveModel[sink](25579)",
            "CAnimManager::RemoveAnimBlockRef[sink](2)",
            "ptrs=model2,model1,model2,model3"},
           {},
           "w111 handsignal mutasi animBlock dan entri model",
           [&](int side) {
               // ms_animBlock 3 -> 4 oleh RemoveRef pertama;
               // blok 4 refcount 0 -> RemoveModel(25579).
               for (int v = 0; v < 2; ++v) {
                   seedBase(side);
                   setHand(side, 0x03, 0, 0, 3, 4, 3, 0);
                   wr<uint16_t>(g_fix[side].animBlocks,
                                3 * 0x20 + 0x12, 9);
                   g_mutRemoveRef = 5;
                   g_mutVal = 4;
                   call(side, v);
               }
               // Jalur anims membaca ms_animBlock baru.
               for (int v = 0; v < 2; ++v) {
                   seedBase(side);
                   setHand(side, 0x07, 5, 6, 3, 4, 3, 0);
                   g_mutRemoveRef = 5;
                   g_mutVal = 2;
                   call(side, v);
               }
               // Entri 394 ditukar ke model2 (refcount 0):
               // else membaca refcount dari entri baru.
               for (int v = 0; v < 2; ++v) {
                   seedBase(side);
                   setHand(side, 0x01, 7, 6, 0, 4, 3, 0);
                   g_mutRemoveRef = 6;
                   call(side, v);
               }
           });
    script(c,
           {"RemoveRef[sink](null,flags=07)",
            "RemoveAnimBlockRef[sink](3,mutate)",
            "flags=ff", "animBlock=99",
            "counts removeRef=2 removeAnimBlockRef=1 "
            "removeModel=0 baseDtor=1"},
           {"RemoveModel[sink]"},
           "w111 handsignal model null ke sink mutasi ekor",
           [&](int side) {
               for (int v = 0; v < 2; ++v) {
                   seedBase(side);
                   setHand(side, 0x07, 0, 0, 3, 4, 3, 0);
                   g_fix[side].modelPtrs[394] = nullptr;
                   g_mutTailSink = true;
                   call(side, v);
               }
           });
}

DT_TEST(wave111, w111_task_dtor_prostitute,
        "_ZN29CTaskComplexProstituteSolicitD1Ev",
        "_ZN29CTaskComplexProstituteSolicitD2Ev") {
    using namespace wave111;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_prost)) return;
    using Fn = void (*)(void*);
    auto call = [&](int side, int which) {
        std::memset(g_counts, 0, sizeof g_counts);
        g_removeRefCalls = 0;
        out(which ? "call D2" : "call D1");
        reinterpret_cast<Fn>(f.fn[2 + which][side])(
            g_fix[side].self);
        dumpProst();
    };
    script(c,
           {"call D1", "call D2",
            "FindPlayerPed[sink](-1)->null",
            "CTaskComplex::D2[sink](self,vtable=vtable+10)",
            "flags16=feff",
            "counts removeRef=0 removeAnimBlockRef=0 "
            "removeModel=0 baseDtor=1 findPlayer=1 cleanUp=0"},
           {"CleanUpOldReference[sink]"},
           "w111 prostitute player null bit8 dibersihkan",
           [&](int side) {
               for (int v = 0; v < 2; ++v) {
                   seedBase(side);
                   setProst(side, 0, 0, 0xFFFF);
                   call(side, v);
               }
               // Bit8 sudah bersih: flag utuh persis.
               for (int v = 0; v < 2; ++v) {
                   seedBase(side);
                   setProst(side, 0, 0, 0xFEFF);
                   call(side, v);
               }
           });
    script(c,
           {"FindPlayerPed[sink](-1)->player",
            "flags16=0001", "slot0=null",
            "CEntity::CleanUpOldReference[sink](entity0,"
            "intel0.slot,slotVal=entity0,flags16=0000)",
            "counts removeRef=0 removeAnimBlockRef=0 "
            "removeModel=0 baseDtor=1 findPlayer=1 cleanUp=1"},
           {},
           "w111 prostitute slot null dan entity dibersihkan",
           [&](int side) {
               for (int v = 0; v < 2; ++v) {
                   seedBase(side);
                   setProst(side, 1, -1, 0x0101);
                   call(side, v);
               }
               for (int v = 0; v < 2; ++v) {
                   seedBase(side);
                   setProst(side, 1, 0, 0x0000);
                   call(side, v);
               }
           });
    script(c,
           {"CleanUpOldReference[sink](entity0,intel0.slot,"
            "slotVal=entity0,flags16=0000,mut1)",
            "slot0=null",
            "CleanUpOldReference[sink](entity0,intel0.slot,"
            "slotVal=entity0,flags16=0000,mut2)",
            "flags16=0000"},
           {},
           "w111 prostitute mutasi cleanup slot dan bit8",
           [&](int side) {
               // *slot ditukar perekam: badan tetap null-kan.
               for (int v = 0; v < 2; ++v) {
                   seedBase(side);
                   setProst(side, 1, 0, 0x0000);
                   g_mutCleanUp = 1;
                   call(side, v);
               }
               // Bit8 dipasang perekam: badan membersihkan.
               for (int v = 0; v < 2; ++v) {
                   seedBase(side);
                   setProst(side, 1, 0, 0x0000);
                   g_mutCleanUp = 2;
                   call(side, v);
               }
               // Bit8 dibersihkan perekam sebelum dibaca.
               for (int v = 0; v < 2; ++v) {
                   seedBase(side);
                   setProst(side, 1, 0, 0x0100);
                   g_mutCleanUp = 3;
                   call(side, v);
               }
           });
    script(c,
           {"FindPlayerPed[sink](-1,mut1)->null",
            "FindPlayerPed[sink](-1,mut3)->player",
            "CleanUpOldReference[sink](entity1,intel0.slot",
            "FindPlayerPed[sink](-1,mut4)->player",
            "CleanUpOldReference[sink](entity1,intel1.slot",
            "slot0=entity0", "intel=intel1"},
           {},
           "w111 prostitute mutasi findplayer dibaca ulang",
           [&](int side) {
               // Bit8 dipasang sesudah FindPlayerPed.
               for (int v = 0; v < 2; ++v) {
                   seedBase(side);
                   setProst(side, 0, 0, 0x0000);
                   g_mutFindPlayer = 1;
                   call(side, v);
               }
               // Slot ditukar sebelum dibaca.
               for (int v = 0; v < 2; ++v) {
                   seedBase(side);
                   setProst(side, 1, 0, 0x0000);
                   g_mutFindPlayer = 3;
                   call(side, v);
               }
               // Intelligence ditukar: slot intel1 yang jalan,
               // slot intel0 utuh.
               for (int v = 0; v < 2; ++v) {
                   seedBase(side);
                   setProst(side, 1, 0, 0x0000);
                   g_mutFindPlayer = 4;
                   call(side, v);
               }
           });
}
