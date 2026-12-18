// L05GlobalCtors.cpp -- padanan 45 _GLOBAL__sub_I_* (chunk
// L05_global_ctors). Status reversed, BELUM verified.
// Semua nilai/urutan TERAMATI dari disassembly libGTASA.so
// (SHA-256 ab39a4ce...); tafsiran struktur ditandai INFERENSI.
// Byte yang tidak ditulis ctor asli tidak disentuh di sini
// (di binary asli byte itu nol dari .bss).
#include "L05GlobalCtors.h"

#include <cstring>

namespace gtasa_lib_l05 {
namespace {

void put8(unsigned char* p, std::size_t off, unsigned v) {
    p[off] = static_cast<unsigned char>(v);
}
void put16(unsigned char* p, std::size_t off, unsigned v) {
    std::uint16_t x = static_cast<std::uint16_t>(v);
    std::memcpy(p + off, &x, 2);
}
void put32(unsigned char* p, std::size_t off, std::uint32_t v) {
    std::memcpy(p + off, &v, 4);
}
void put64(unsigned char* p, std::size_t off, std::uint64_t v) {
    std::memcpy(p + off, &v, 8);
}
void putPtr(unsigned char* p, std::size_t off, const void* v) {
    std::memcpy(p + off, &v, sizeof(v));
}
void putF32(unsigned char* p, std::size_t off, float v) {
    std::memcpy(p + off, &v, 4);
}
void putVec(unsigned char* p, float x, float y, float z) {
    putF32(p, 0, x);
    putF32(p, 4, y);
    putF32(p, 8, z);
}
void putVec(float* p, float x, float y, float z) {
    p[0] = x;
    p[1] = y;
    p[2] = z;
}

// 4 CRGBA statis per TU, nilai sama di semua TU (TERAMATI):
// MARKER(255,0,0,255) ARROW(255,255,0,255) TUBE(255,0,0,100)
// TORUS(255,0,0,255).
void initColMission(unsigned char col[16]) {
    _ZN5CRGBAC1Ehhhh(col + 0, 0xff, 0, 0, 0xff);
    _ZN5CRGBAC1Ehhhh(col + 4, 0xff, 0xff, 0, 0xff);
    _ZN5CRGBAC1Ehhhh(col + 8, 0xff, 0, 0, 0x64);
    _ZN5CRGBAC1Ehhhh(col + 12, 0xff, 0, 0, 0xff);
}

void atexitArray(const char* name) {
    // __cxa_atexit(__cxx_global_array_dtor@ADDR, nullptr,
    //              &__dso_handle) -- TERAMATI.
    L05RegisterAtexit(nullptr, nullptr, name);
}

static const float kDupPos[69] = {
    -2080.44091796875f, 256.0150146484375f, 66.86900329589844f, -2080.44091796875f, 256.0069885253906f, 99.40799713134766f,
    -1582.4268798828125f, 89.07313537597656f, 26.93320083618164f, -1582.4268798828125f, 89.07313537597656f, 26.93320083618164f,
    -1582.4268798828125f, 89.07313537597656f, 26.93320083618164f, -1582.1239013671875f, 91.23703002929688f, 35.443199157714844f,
    2399.201904296875f, 1879.1390380859375f, 37.54999923706055f, 2399.201904296875f, 1879.1390380859375f, 70.07099914550781f,
    315.24798583984375f, 1086.9091796875f, 1908.6314697265625f, 316.4649963378906f, 1086.9091796875f, 1908.6314697265625f,
    316.4649963378906f, 1086.9091796875f, 1908.6314697265625f, -1547.9776611328125f, 123.98829650878906f, 26.93320083618164f,
    -1547.9776611328125f, 123.98829650878906f, 26.93320083618164f, -1547.9776611328125f, 123.98829650878906f, 26.93320083618164f,
    -1546.5731201171875f, 125.66210174560547f, 35.443199157714844f, -1610.625732421875f, 60.87417221069336f, 26.93320083618164f,
    -1610.625732421875f, 60.87417221069336f, 26.93320083618164f, -1610.625732421875f, 60.87417221069336f, 26.93320083618164f,
    -1609.04150390625f, 62.37894821166992f, 35.443199157714844f, -1578.6163330078125f, 92.88362884521484f, 26.93320083618164f,
    -1578.6163330078125f, 92.88362884521484f, 26.93320083618164f, -1578.6163330078125f, 92.88362884521484f, 26.93320083618164f,
    -1577.1788330078125f, 94.5291748046875f, 35.443199157714844f,
};
static const float kStdBonePos[96] = {
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.4000000059604645f,
    0.0f, 0.0f, 0.6000000238418579f, 0.0f, 0.0f, 0.699999988079071f,
    0.0f, 0.0f, 0.800000011920929f, 0.0f, 0.0f, 0.800000011920929f,
    0.0f, 0.0f, 0.699999988079071f, 0.10000000149011612f, 0.0f, 0.6000000238418579f,
    0.20000000298023224f, 0.0f, 0.6000000238418579f, 0.20000000298023224f, 0.0f, 0.4000000059604645f,
    0.20000000298023224f, 0.0f, 0.0f, 0.20000000298023224f, 0.0f, 0.0f,
    0.20000000298023224f, 0.0f, 0.0f, -0.10000000149011612f, 0.0f, 0.6000000238418579f,
    -0.20000000298023224f, 0.0f, 0.6000000238418579f, -0.20000000298023224f, 0.0f, 0.4000000059604645f,
    -0.20000000298023224f, 0.0f, 0.0f, -0.20000000298023224f, 0.0f, 0.0f,
    -0.20000000298023224f, 0.0f, 0.0f, -0.10000000149011612f, 0.0f, -0.30000001192092896f,
    -0.10000000149011612f, 0.0f, -0.5f, -0.10000000149011612f, 0.0f, -0.8999999761581421f,
    -0.10000000149011612f, 0.0f, -0.8999999761581421f, 0.10000000149011612f, 0.0f, -0.30000001192092896f,
    0.10000000149011612f, 0.0f, -0.5f, 0.10000000149011612f, 0.0f, -0.8999999761581421f,
    0.10000000149011612f, 0.0f, -0.8999999761581421f, 0.0f, 0.0f, 0.20000000298023224f,
    0.10000000149011612f, 0.0f, 0.5f, -0.10000000149011612f, 0.0f, 0.5f,
};
}  // namespace
// Storage TU-local (lihat header).
unsigned char L05Col_Init_overlay[16];
unsigned char L05Col_GenericGameStorage_overlap[16];
unsigned char L05Col_savegame_overlay[16];
unsigned char L05Col_Ped[16];
unsigned char L05Col_PedFight[16];
unsigned char L05Col_Population[16];
unsigned char L05Col_TaskAttack[16];
unsigned char L05Col_TaskCar[16];
unsigned char L05Col_Automobile[16];
unsigned char L05Col_Bike[16];
unsigned char L05Col_Planes[16];
unsigned char L05Col_Vehicle[16];
unsigned char L05Col_birds[16];
unsigned char L05Col_clouds[16];
unsigned char L05Col_Coronas[16];
unsigned char L05Col_PostEffects[16];
unsigned char L05Col_Shadows[16];
float L05DupPos[69];
float L05VecVehicleSeatPosOffset[3];
float L05VecTurretCentre[3];
float L05VecBarrelEnd[3];
float L05VecTurbar[3];
float L05VecRCBaronGunPos_Planes[3];
float L05S_HunterGunPos[3];
float L05S_MaverickGunPos[3];
float L05S_PoliceMaverickGunPos[3];
float L05S_SeaSparrowGunPos[3];
float L05S_CargoBobGunPos[3];
float L05S_MustangGunPos1[3];
float L05S_MustangGunOffset[3];
float L05S_HarrierGunPos[3];
float L05S_TornadoGunPos[3];
float L05S_RCBaronGunPos[3];
float L05S_HunterOrdnancePos[3];
float L05S_SeaSparrowOrdnancePos[3];
float L05S_MustangOrdnancePos[3];
float L05S_HarrierOrdnancePos1[3];
float L05S_HarrierOrdnancePos2[3];
float L05S_TornadoOrdnancePos[3];
float L05S_RCBaronOrdnancePos[3];
unsigned char L05TestBladeCol[56];
unsigned char L05TestBladeColData[88];
float L05GPedIkDiffDot;

// 0x23690C/60 _GLOBAL__sub_I_CutsceneMgr_overlay.cpp
void L05Init_CutsceneMgr_overlay() {
    _ZN20CAnimBlendAssocGroupC1Ev(
        _ZN12CCutsceneMgr23ms_cutsceneAssociationsE);
    L05RegisterAtexit(&_ZN20CAnimBlendAssocGroupD1Ev,
                      _ZN12CCutsceneMgr23ms_cutsceneAssociationsE,
                      "_ZN20CAnimBlendAssocGroupD1Ev");
}

// 0x236948/124 _GLOBAL__sub_I_Init_overlay.cpp
void L05Init_Init_overlay() { initColMission(L05Col_Init_overlay); }

// 0x2369C4/124 _GLOBAL__sub_I_GenericGameStorage_overlap.cpp
void L05Init_GenericGameStorage_overlap() {
    initColMission(L05Col_GenericGameStorage_overlap);
}

// 0x236A40/320 _GLOBAL__sub_I_savegame_overlay.cpp
// dupPos: 23 CVector disalin dari tabel .rodata (TERAMATI).
void L05Init_savegame_overlay() {
    initColMission(L05Col_savegame_overlay);
    std::memcpy(L05DupPos, kDupPos, sizeof(kDupPos));
}

// 0x236B84/156 _GLOBAL__sub_I_Gangs.cpp
// CGangs::Gang[10], elemen 16B: byte+0=0xff, qword+4=0
// (unaligned), word+0xc=0; byte+1..3 tidak disentuh.
void L05Init_Gangs() {
    for (int i = 0; i < 10; ++i) {
        unsigned char* g = _ZN6CGangs4GangE + i * 16;
        put8(g, 0, 0xff);
        put64(g, 4, 0);
        put32(g, 0xc, 0);
    }
    atexitArray("__cxx_global_array_dtor@0x236b80");
}

// 0x236C20/488 _GLOBAL__sub_I_Ped.cpp
// aStdBonePosisions: hanya 0x180 byte pertama ditulis
// (32 CVector); sisa 3636-0x180 byte tidak disentuh.
void L05Init_Ped() {
    initColMission(L05Col_Ped);
    std::memcpy(aStdBonePosisions, kStdBonePos, sizeof(kStdBonePos));
    putVec(vecTestTemp, -1.0f, -1.0f, -1.0f);
    putVec(L05VecVehicleSeatPosOffset, 0.0f, 0.0f, -0.5f);
}

// 0x236E08/84 _GLOBAL__sub_I_PedAttractor.cpp
// SArray 16B: dua qword nol (INFERENSI: ptr+count/capacity).
void L05Init_PedAttractor() {
    put64(_ZN13CPedAttractor8ms_tasksE, 0, 0);
    put64(_ZN13CPedAttractor8ms_tasksE, 8, 0);
    L05RegisterAtexit(&_ZN6SArrayIPK5CTaskED2Ev,
                      _ZN13CPedAttractor8ms_tasksE,
                      "_ZN6SArrayIPK5CTaskED2Ev");
    put64(_ZN20CPedShelterAttractor16ms_displacementsE, 0, 0);
    put64(_ZN20CPedShelterAttractor16ms_displacementsE, 8, 0);
    L05RegisterAtexit(&_ZN6SArrayI7CVectorED2Ev,
                      _ZN20CPedShelterAttractor16ms_displacementsE,
                      "_ZN6SArrayI7CVectorED2Ev");
}

// 0x236E5C/124 _GLOBAL__sub_I_PedFight.cpp
void L05Init_PedFight() { initColMission(L05Col_PedFight); }

// 0x236F94/848 _GLOBAL__sub_I_PedGroup.cpp
// 6 allocator statis hanya vptr (objek 8B). ms_groups[8],
// elemen 0x4a0: qword nol 0x18..0x58, float 60.0 di +0x58,
// CPedGroupIntelligence di +0x60 lalu qword pertamanya
// ditimpa &elemen (INFERENSI: m_pPedGroup), byte+0x498=0,
// qword+0x10=&elemen, qword+0=0, byte+8=1.
void L05Init_PedGroup() {
    putPtr(_ZN30CPedGroupDefaultTaskAllocators26ms_followAnyMeansAllocatorE,
           0, _ZTV43CPedGroupDefaultTaskAllocatorFollowAnyMeans + 0x10);
    putPtr(_ZN30CPedGroupDefaultTaskAllocators25ms_followLimitedAllocatorE,
           0, _ZTV42CPedGroupDefaultTaskAllocatorFollowLimited + 0x10);
    putPtr(_ZN30CPedGroupDefaultTaskAllocators22ms_standStillAllocatorE,
           0, _ZTV39CPedGroupDefaultTaskAllocatorStandStill + 0x10);
    putPtr(_ZN30CPedGroupDefaultTaskAllocators16ms_chatAllocatorE, 0,
           _ZTV33CPedGroupDefaultTaskAllocatorChat + 0x10);
    putPtr(_ZN30CPedGroupDefaultTaskAllocators18ms_randomAllocatorE, 0,
           _ZTV35CPedGroupDefaultTaskAllocatorRandom + 0x10);
    putPtr(_ZN30CPedGroupDefaultTaskAllocators26ms_sitInLeaderCarAllocatorE,
           0, _ZTV43CPedGroupDefaultTaskAllocatorSitInLeaderCar + 0x10);
    for (int i = 0; i < 8; ++i) {
        unsigned char* g = _ZN10CPedGroups9ms_groupsE + i * 0x4a0;
        std::memset(g + 0x18, 0, 0x40);
        putF32(g, 0x58, 60.0f);
        _ZN21CPedGroupIntelligenceC2Ev(g + 0x60);
        put8(g, 0x498, 0);
        putPtr(g, 0x10, g);
        putPtr(g, 0x60, g);
        put64(g, 0, 0);
        put8(g, 8, 1);
    }
    atexitArray("__cxx_global_array_dtor@0x236ed8");
}

// 0x2372E4/60 _GLOBAL__sub_I_PedIntelligence.cpp
void L05Init_PedIntelligence() {
    _ZN18CInterestingEventsC2Ev(g_InterestingEvents);
    L05RegisterAtexit(&_ZN18CInterestingEventsD2Ev, g_InterestingEvents,
                      "_ZN18CInterestingEventsD2Ev");
}

// 0x237324/76 _GLOBAL__sub_I_PedTaskRecord.cpp
// ms_scriptedTasks[128], elemen 0x28: word+0=-1, qword
// +8/+0x10/+0x18=0, word+0x20=3, word+0x24 tidak disentuh.
void L05Init_PedTaskRecord() {
    for (int i = 0; i < 128; ++i) {
        unsigned char* e =
            _ZN22CPedScriptedTaskRecord16ms_scriptedTasksE + i * 0x28;
        put32(e, 0, 0xffffffffu);
        put64(e, 8, 0);
        put64(e, 0x10, 0);
        put64(e, 0x18, 0);
        put32(e, 0x20, 3);
    }
    atexitArray("__cxx_global_array_dtor@0x237320");
}

// 0x237370/124 _GLOBAL__sub_I_Population.cpp
void L05Init_Population() { initColMission(L05Col_Population); }

// 0x2373EC/92 _GLOBAL__sub_I_BoneNode.cpp
// g_boneNodeMan: 128 elemen 0xc0 {ListItem_c@+0, List_c@+0x48},
// lalu satu List_c di +0x6000.
void L05Init_BoneNode() {
    for (int i = 0; i < 128; ++i) {
        unsigned char* e = g_boneNodeMan + i * 0xc0;
        _ZN10ListItem_cC2Ev(e);
        _ZN6List_cC1Ev(e + 0x48);
    }
    _ZN6List_cC1Ev(g_boneNodeMan + 0x6000);
    L05RegisterAtexit(&_ZN17BoneNodeManager_cD2Ev, g_boneNodeMan,
                      "_ZN17BoneNodeManager_cD2Ev");
}

// 0x237448/60 _GLOBAL__sub_I_IKChain.cpp
void L05Init_IKChain() {
    _ZN16IKChainManager_cC2Ev(g_ikChainMan);
    L05RegisterAtexit(&_ZN16IKChainManager_cD2Ev, g_ikChainMan,
                      "_ZN16IKChainManager_cD2Ev");
}

// 0x237484/32 _GLOBAL__sub_I_cover.cpp (DWARF: Core/PtrList.h)
void L05Init_cover() {
    put64(_ZN6CCover26m_ListOfProcessedBuildingsE, 0, 0);
    L05RegisterAtexit(&_ZN18CPtrListDoubleLinkD2Ev,
                      _ZN6CCover26m_ListOfProcessedBuildingsE,
                      "_ZN18CPtrListDoubleLinkD2Ev");
}

// 0x2374A4/184 _GLOBAL__sub_I_TaskAttack.cpp
// m_sStrikeColData tanpa atexit (TERAMATI).
void L05Init_TaskAttack() {
    initColMission(L05Col_TaskAttack);
    _ZN9CColModelC1Ev(_ZN16CTaskSimpleFight17m_sStrikeColModelE);
    L05RegisterAtexit(&_ZN9CColModelD1Ev,
                      _ZN16CTaskSimpleFight17m_sStrikeColModelE,
                      "_ZN9CColModelD1Ev");
    _ZN14CCollisionDataC1Ev(_ZN16CTaskSimpleFight16m_sStrikeColDataE);
}

// 0x2375C4/460 _GLOBAL__sub_I_TaskBasic.cpp
// ms_taskSequence[64] elemen 0x70: CTaskComplex C2, vptr
// CTaskComplexSequence, word+0x18=0, memset(+0x20,0,0x49),
// word+0x6c=0. ms_entries: qword nol di semua offset kelipatan
// 8 kecuali offset%0x18==8 (TERAMATI dari pola stp/str).
void L05Init_TaskBasic() {
    for (int i = 0; i < 64; ++i) {
        unsigned char* e = _ZN14CTaskSequences15ms_taskSequenceE + i * 0x70;
        _ZN12CTaskComplexC2Ev(e);
        putPtr(e, 0, _ZTV20CTaskComplexSequence + 0x10);
        put32(e, 0x18, 0);
        put32(e, 0x6c, 0);
        std::memset(e + 0x20, 0, 0x49);
    }
    atexitArray("__cxx_global_array_dtor@0x23755c");
    for (std::size_t off = 0; off <= 0x478; off += 8) {
        if (off % 0x18 == 8) continue;
        put64(_ZN23CScriptedBrainTaskStore10ms_entriesE, off, 0);
    }
    atexitArray("__cxx_global_array_dtor.16@0x2375c0");
}

// 0x237790/124 _GLOBAL__sub_I_TaskCar.cpp
void L05Init_TaskCar() { initColMission(L05Col_TaskCar); }

// 0x23780C/124 _GLOBAL__sub_I_TaskGoTo.cpp
// g_PedIkDiffDot bit 0x3f6c835e (~0.9239f). ms_pointRoute
// word+0=0. ms_patrolRoute word+0=0 + byte nol di offset
// terdaftar (INFERENSI: flag per titik rute).
void L05Init_TaskGoTo() {
    std::uint32_t bits = 0x3f6c835eu;
    std::memcpy(&L05GPedIkDiffDot, &bits, 4);
    put32(_ZN28CTaskComplexFollowPointRoute13ms_pointRouteE, 0, 0);
    unsigned char* r = _ZN29CTaskComplexFollowPatrolRoute14ms_patrolRouteE;
    put32(r, 0, 0);
    static const std::uint16_t kByteOff[] = {
        0x4, 0x1c, 0x2c, 0x44, 0x54, 0x6c, 0x7c, 0x94,
        0xa4, 0xbc, 0xcc, 0xe4, 0xf4, 0x10c, 0x11c, 0x134};
    for (std::uint16_t off : kByteOff) put8(r, off, 0);
    L05RegisterAtexit(&_ZN12CPatrolRouteD2Ev, r, "_ZN12CPatrolRouteD2Ev");
}

// 0x237888/172 _GLOBAL__sub_I_TaskJumpFall.cpp
void L05Init_TaskJumpFall() {
    unsigned char* models[4] = {
        _ZN16CTaskSimpleClimb16ms_ClimbColModelE,
        _ZN16CTaskSimpleClimb18ms_StandupColModelE,
        _ZN16CTaskSimpleClimb16ms_VaultColModelE,
        _ZN16CTaskSimpleClimb19ms_FindEdgeColModelE};
    for (unsigned char* m : models) {
        _ZN9CColModelC1Ev(m);
        L05RegisterAtexit(&_ZN9CColModelD1Ev, m, "_ZN9CColModelD1Ev");
    }
}

// 0x237934/124 _GLOBAL__sub_I_TaskSeekEntity.cpp
// ms_offsets: 11 CVector (TERAMATI dari store q/x/w).
void L05Init_TaskSeekEntity() {
    static const float kOffsets[33] = {
        -1, 1, 1, 1, 0, 1, -1, 0, 1, 0, -1,
        -1, 0, -1, 1, -1, -1, 0, 1, 0, 0, -1.25f,
        -1.25f, -1.25f, 1.25f, -1.25f, 0, -2.5f, -1, -2.5f, 1,
        -2.5f, 1};
    std::memcpy(_ZN35CTaskComplexFollowLeaderInFormation10ms_offsetsE,
                kOffsets, sizeof(kOffsets));
}

// 0x2379B0/96 _GLOBAL__sub_I_formation.cpp
// m_Destinations: word+0=0, qword +0x124/+0x12c/+0x134=0.
// m_DestinationPeds/m_Peds: word+0=0 lalu memset(+8,0,0xf0);
// byte+4..7 tidak disentuh.
void L05Init_formation() {
    unsigned char* d = _ZN10CFormation14m_DestinationsE;
    put32(d, 0, 0);
    put64(d, 0x124, 0);
    put64(d, 0x12c, 0);
    put64(d, 0x134, 0);
    put32(_ZN10CFormation17m_DestinationPedsE, 0, 0);
    std::memset(_ZN10CFormation17m_DestinationPedsE + 8, 0, 0xf0);
    put32(_ZN10CFormation6m_PedsE, 0, 0);
    std::memset(_ZN10CFormation6m_PedsE + 8, 0, 0xf0);
}

// 0x237A10/328 _GLOBAL__sub_I_messages.cpp (DWARF: Text/messages.h)
// PreviousBriefs[20] elemen 48: qword+8=0, +0x10/+0x18/+0x20=-1,
// +0x28=0; qword+0 tidak disentuh.
void L05Init_messages() {
    for (int i = 0; i < 20; ++i) {
        unsigned char* e = _ZN9CMessages14PreviousBriefsE + i * 48;
        put64(e, 8, 0);
        put64(e, 0x10, ~std::uint64_t{0});
        put64(e, 0x18, ~std::uint64_t{0});
        put64(e, 0x20, ~std::uint64_t{0});
        put64(e, 0x28, 0);
    }
}

// 0x237B58/104 _GLOBAL__sub_I_text.cpp (DWARF: Text/text.h)
// TheText: halfword+0x40='e'(0x65), byte 0..0x40 nol,
// qword+0x43=0 (unaligned), byte+0x4b=0, halfword+0xaac=0;
// byte+0x42 tidak disentuh. GxtErrorString 0..0x32 nol.
void L05Init_text() {
    put16(TheText, 0x40, 0x65);
    std::memset(GxtErrorString, 0, 0x32);
    std::memset(TheText, 0, 0x40);
    put16(TheText, 0xaac, 0);
    put64(TheText, 0x43, 0);
    put8(TheText, 0x4b, 0);
    L05RegisterAtexit(&_ZN5CTextD2Ev, TheText, "_ZN5CTextD2Ev");
}

// 0x237BC0/296 _GLOBAL__sub_I_Automobile.cpp
void L05Init_Automobile() {
    initColMission(L05Col_Automobile);
    putVec(DOZER_COL_PIVOT, 0.0f, 1.0f, -0.5f);
    putVec(L05VecTurretCentre, 0.0f, -1.394f, 2.296f);
    putVec(L05VecBarrelEnd, 0.0f, 2.95f, 2.97f);
    putVec(L05VecTurbar, 0.0f, 4.344f, 0.674f);
    putVec(PACKER_COL_PIVOT, 0.0f, 0.0f, 2.0f);
    putVec(TIGER_GUN_POS, 0.0f, 0.5f, 0.2f);
}

// 0x237CE8/320 _GLOBAL__sub_I_Bike.cpp
void L05Init_Bike() {
    initColMission(L05Col_Bike);
    putVec(vecTestResistance, 0.9f, 0.88f, 0.88f);
    putVec(vecBmxHandleBarPos, 0.25f, 0.29f, 0.525f);
    putVec(vecMtbHandleBarPos, 0.25f, 0.29f, 0.525f);
    putVec(vecChopperHandleBarPos, 0.25f, 0.21f, 0.69f);
    putVec(vecTweakHandleBarPos, 0.0f, -0.04f, 0.04f);
    putVec(vecTweakHandleBarPos2, -0.075f, -0.03f, 0.0f);
}

// 0x237E28/40 _GLOBAL__sub_I_boat.cpp
// fTimeMult = 1.2f / CBoat::WAKE_LIFETIME (konstanta .rodata
// 0x73da34 = 1.2f, TERAMATI).
void L05Init_boat() { fTimeMult = 1.2f / _ZN5CBoat13WAKE_LIFETIMEE; }

// 0x237E74/76 _GLOBAL__sub_I_handlingMgr.cpp
// QUIRK TERAMATI: 210 cTransmission (stride 0xe0 mulai +0x40)
// dikonstruksi DULU, lalu memset(mod_HandlingManager,0,0xc624)
// menimpa semuanya. Urutan dipertahankan apa adanya.
// Tanpa atexit.
void L05Init_handlingMgr() {
    for (int i = 0; i < 210; ++i)
        _ZN13cTransmissionC1Ev(mod_HandlingManager + 0x40 + i * 0xe0);
    std::memset(mod_HandlingManager, 0, 0xc624);
}

// 0x237EC0/36 _GLOBAL__sub_I_Heli.cpp (DWARF: Maths/vector.h)
void L05Init_Heli() {
    putVec(_ZN11CAutomobile15vecHunterGunPosE, 0.0f, 4.8f, -1.3f);
}

// 0x237EE4/152 _GLOBAL__sub_I_Planes.cpp
void L05Init_Planes() {
    initColMission(L05Col_Planes);
    putVec(L05VecRCBaronGunPos_Planes, 0.0f, 0.45f, 0.0f);
}

// 0x237FB8/712 _GLOBAL__sub_I_Vehicle.cpp
void L05Init_Vehicle() {
    initColMission(L05Col_Vehicle);
    for (int i = 0; i < 4; ++i)
        _ZN9CColModelC1Ev(_ZN8CVehicle18m_aSpecialColModelE + i * 56);
    atexitArray("__cxx_global_array_dtor@0x237f7c");
    _ZN9CColModelC1Ev(L05TestBladeCol);
    L05RegisterAtexit(&_ZN9CColModelD1Ev, L05TestBladeCol,
                      "_ZN9CColModelD1Ev");
    _ZN14CCollisionDataC1Ev(L05TestBladeColData);
    putVec(L05S_HunterGunPos, 0.0f, 4.41f, -1.27f);
    putVec(L05S_MaverickGunPos, 0.0f, 2.85f, -0.5f);
    putVec(L05S_PoliceMaverickGunPos, 0.0f, 2.85f, -0.5f);
    putVec(L05S_SeaSparrowGunPos, -0.5f, 2.4f, -0.785f);
    putVec(L05S_CargoBobGunPos, 0.0f, 6.87f, -1.65f);
    putVec(L05S_MustangGunPos1, 2.19f, 1.5f, -0.58f);
    putVec(L05S_MustangGunOffset, 0.2f, 0.0f, 0.0f);
    putVec(L05S_HarrierGunPos, 1.48f, 0.44f, -0.52f);
    putVec(L05S_TornadoGunPos, 0.0f, 0.0f, 0.0f);
    putVec(L05S_RCBaronGunPos, 0.0f, 0.0f, 0.0f);
    putVec(L05S_HunterOrdnancePos, 2.17f, 1.0f, -0.8f);
    putVec(L05S_SeaSparrowOrdnancePos, 0.0f, 0.0f, 0.0f);
    putVec(L05S_MustangOrdnancePos, 2.19f, 1.5f, -0.58f);
    putVec(L05S_HarrierOrdnancePos1, 3.7f, 0.98f, -1.02f);
    putVec(L05S_HarrierOrdnancePos2, 3.92f, 0.98f, -1.02f);
    putVec(L05S_TornadoOrdnancePos, 0.0f, 0.0f, 0.0f);
    putVec(L05S_RCBaronOrdnancePos, 0.0f, 0.0f, 0.0f);
}

// 0x238284/660 _GLOBAL__sub_I_VehicleAnimGroupData.cpp
// m_vehicleAnimGroups[30] elemen 148: halfword+0=0,
// memset(+4,0,0x78); byte+2..3 dan +0x7c..0x94 disentuh tidak.
void L05Init_VehicleAnimGroupData() {
    for (int i = 0; i < 30; ++i) {
        unsigned char* e =
            _ZN21CVehicleAnimGroupData19m_vehicleAnimGroupsE + i * 148;
        put16(e, 0, 0);
        std::memset(e + 4, 0, 0x78);
    }
    atexitArray("__cxx_global_array_dtor@0x238280");
}

// 0x238518/120 _GLOBAL__sub_I_WaterCreatures.cpp
// 128 elemen 0x48 {ListItem_c@+0, qword+0x10=0}, lalu List_c
// di +0x2400 dan +0x2418.
void L05Init_WaterCreatures() {
    for (int i = 0; i < 128; ++i) {
        unsigned char* e = g_waterCreatureMan + i * 0x48;
        _ZN10ListItem_cC2Ev(e);
        put64(e, 0x10, 0);
    }
    _ZN6List_cC1Ev(g_waterCreatureMan + 0x2400);
    _ZN6List_cC1Ev(g_waterCreatureMan + 0x2418);
    L05RegisterAtexit(&_ZN22WaterCreatureManager_cD2Ev,
                      g_waterCreatureMan,
                      "_ZN22WaterCreatureManager_cD2Ev");
}

// 0x238590/68 _GLOBAL__sub_I_WaterLevel.cpp
void L05Init_WaterLevel() {
    _ZN5CRGBAC1Ehhhh(_ZN11CWaterLevel13m_WaterFogColE, 0xff, 0xff,
                      0xff, 0x5);
    _ZN5CRGBAC1Ehhhh(_ZN11CWaterLevel19m_WaterFogInsideColE, 0xff,
                      0xff, 0xff, 0x28);
}

// 0x2385D4/20 _GLOBAL__sub_I_PlantSurfPropMgr.cpp
void L05Init_PlantSurfPropMgr() {
    std::memset(_ZN17CPlantSurfPropMgr13m_SurfPropTabE, 0, 0x1b9c);
}

// 0x2385F0/1872 _GLOBAL__sub_I_2dEffect.cpp
// ms_userLists[32] elemen 0x48: qword -1 di 0,8,0x10,0x18,
// byte+0x20=0, qword -1 unaligned di 0x24,0x2c,0x34,0x3c,
// byte+0x44=0. ms_effectPairs[64] elemen 0x94: word+0=0 lalu
// dua sub-pola 0x48 bergeser +4 (TERAMATI dari loop).
namespace {
void initUserListElem(unsigned char* e) {
    const std::uint64_t m1 = ~std::uint64_t{0};
    put64(e, 0, m1);
    put64(e, 8, m1);
    put64(e, 0x10, m1);
    put64(e, 0x18, m1);
    put8(e, 0x20, 0);
    put64(e, 0x24, m1);
    put64(e, 0x2c, m1);
    put64(e, 0x34, m1);
    put64(e, 0x3c, m1);
    put8(e, 0x44, 0);
}
void initEffectPairSub(unsigned char* e) {
    // e = awal sub-pola; word di e+0x20=-1, byte e+0x24=0,
    // qword e+0x28=-1, qword e+0x30/e+0x38=-1, word e+0x44=-1,
    // byte e+0x48=0, qword unaligned e+4/e+0xc/e+0x14=-1.
    const std::uint64_t m1 = ~std::uint64_t{0};
    put64(e, 4, m1);
    put64(e, 0xc, m1);
    put64(e, 0x14, m1);
    put32(e, 0x20, 0xffffffffu);
    put8(e, 0x24, 0);
    put64(e, 0x28, m1);
    put64(e, 0x30, m1);
    put64(e, 0x38, m1);
    put32(e, 0x44, 0xffffffffu);
    put8(e, 0x48, 0);
}
}  // namespace
void L05Init_2dEffect() {
    for (int i = 0; i < 32; ++i)
        initUserListElem(_ZN18CScripted2dEffects12ms_userListsE + i * 0x48);
    atexitArray("__cxx_global_array_dtor@0x2385e8");
    for (int i = 0; i < 64; ++i) {
        unsigned char* e =
            _ZN18CScripted2dEffects14ms_effectPairsE + i * 0x94;
        put32(e, 0, 0);
        initEffectPairSub(e);
        initEffectPairSub(e + 0x48);
    }
    atexitArray("__cxx_global_array_dtor.3@0x2385ec");
}

// 0x238D40/124 _GLOBAL__sub_I_birds.cpp
void L05Init_birds() { initColMission(L05Col_birds); }

// 0x238DBC/124 _GLOBAL__sub_I_clouds.cpp
void L05Init_clouds() { initColMission(L05Col_clouds); }

// 0x238E38/124 _GLOBAL__sub_I_Coronas.cpp
void L05Init_Coronas() { initColMission(L05Col_Coronas); }

// 0x239030/100 _GLOBAL__sub_I_fluff.cpp
// CEscalators::aArray[32] elemen 0x208: qword+0x70=0,
// word+0x78=0, byte+0x81=0, memset(+0xb8,0,0x150).
void L05Init_fluff() {
    for (int i = 0; i < 32; ++i) {
        unsigned char* e = _ZN11CEscalators6aArrayE + i * 0x208;
        put64(e, 0x70, 0);
        put32(e, 0x78, 0);
        put8(e, 0x81, 0);
        std::memset(e + 0xb8, 0, 0x150);
    }
    atexitArray("__cxx_global_array_dtor@0x238eb4");
}

// 0x23915C/228 _GLOBAL__sub_I_font.cpp
// CFont::Sprite[3], PS2Sprite[15], CSprite2d stride 8.
void L05Init_font() {
    for (int i = 0; i < 3; ++i) _ZN9CSprite2dC1Ev(_ZN5CFont6SpriteE + i * 8);
    atexitArray("__cxx_global_array_dtor@0x239094");
    for (int i = 0; i < 15; ++i)
        _ZN9CSprite2dC1Ev(_ZN5CFont9PS2SpriteE + i * 8);
    atexitArray("__cxx_global_array_dtor.4@0x2390c8");
}

// 0x239574/472 _GLOBAL__sub_I_PostEffects.cpp
// Urutan TERAMATI. RsGlobal+8/+0xc = int lebar/tinggi
// (INFERENSI). HeatHaze: (int)((float)w/640*24) untuk X,
// (int)((float)h/448*24) untuk Y; RenderSize = ScanSize.
void L05Init_PostEffects() {
    initColMission(L05Col_PostEffects);
    _ZN5CRGBAC1Ehhhh(_ZN12CPostEffects20m_NightVisionMainColE, 0, 0x82,
                      0, 0xff);
    std::memcpy(_ZN12CPostEffects29m_fNightVisionSwitchOnFXCountE,
                _ZN12CPostEffects28m_fNightVisionSwitchOnFXTimeE, 4);
    std::memcpy(_ZN12CPostEffects32m_fInfraredVisionSwitchOnFXCountE,
                _ZN12CPostEffects28m_fNightVisionSwitchOnFXTimeE, 4);
    _ZN5CRGBAC1Ehhhh(_ZN12CPostEffects19m_InfraredVisionColE, 0x6e,
                      0x28, 0x3c, 0xff);
    _ZN5CRGBAC1Ehhhh(_ZN12CPostEffects23m_InfraredVisionMainColE, 0x64,
                      0, 0xc8, 0xff);
    std::int32_t w, h;
    std::memcpy(&w, RsGlobal + 8, 4);
    std::memcpy(&h, RsGlobal + 0xc, 4);
    std::int32_t scanX =
        static_cast<std::int32_t>(static_cast<float>(w) / 640.0f * 24.0f);
    std::int32_t scanY =
        static_cast<std::int32_t>(static_cast<float>(h) / 448.0f * 24.0f);
    std::memcpy(_ZN12CPostEffects21m_HeatHazeFXScanSizeXE, &scanX, 4);
    std::memcpy(_ZN12CPostEffects23m_HeatHazeFXRenderSizeXE, &scanX, 4);
    std::memcpy(_ZN12CPostEffects21m_HeatHazeFXScanSizeYE, &scanY, 4);
    std::memcpy(_ZN12CPostEffects23m_HeatHazeFXRenderSizeYE, &scanY, 4);
    std::memcpy(_ZN12CPostEffects21m_DarknessFilterAlphaE,
                _ZN12CPostEffects28m_DarknessFilterAlphaDefaultE, 4);
    _ZN5CRGBAC1Ehhhh(_ZN12CPostEffects9m_CCTVcolE, 0, 0, 0, 0x40);
    std::memcpy(_ZN12CPostEffects18m_RadiosityPixelsXE, &w, 4);
    std::memcpy(_ZN12CPostEffects18m_RadiosityPixelsYE, &h, 4);
    _ZN5CRGBAC1Ehhhh(_ZN12CPostEffects10m_waterColE, 0x40, 0x40, 0x40,
                      0x40);
}

// 0x23974C/80 _GLOBAL__sub_I_RealTimeShadow.cpp
// byte+0=0, memset(+8,0,0x141), qword nol +0x150..0x170.
void L05Init_RealTimeShadow() {
    put8(g_realTimeShadowMan, 0, 0);
    std::memset(g_realTimeShadowMan + 8, 0, 0x141);
    put64(g_realTimeShadowMan, 0x150, 0);
    put64(g_realTimeShadowMan, 0x158, 0);
    put64(g_realTimeShadowMan, 0x160, 0);
    put64(g_realTimeShadowMan, 0x168, 0);
    L05RegisterAtexit(&_ZN22CRealTimeShadowManagerD2Ev,
                      g_realTimeShadowMan,
                      "_ZN22CRealTimeShadowManagerD2Ev");
}

// 0x23979C/188 _GLOBAL__sub_I_Shadows.cpp
// MAX_DISTANCE_PED_SHADOWS = (MobileSettings::settings+0xd8
// == 2) ? 15.0f : 32.0f; SQR = kuadratnya (TERAMATI).
void L05Init_Shadows() {
    initColMission(L05Col_Shadows);
    std::int32_t setting;
    std::memcpy(&setting, _ZN14MobileSettings8settingsE + 0xd8, 4);
    float dist = (setting == 2) ? 15.0f : 32.0f;
    MAX_DISTANCE_PED_SHADOWS = dist;
    MAX_DISTANCE_PED_SHADOWS_SQR = dist * dist;
}

// 0x239858/124 _GLOBAL__sub_I_skidmarks.cpp
void L05Init_skidmarks() {
    _ZN5CRGBAC1Ehhhh(SKID_COLOR_DEFAULT, 0, 0, 0, 0xff);
    _ZN5CRGBAC1Ehhhh(SKID_COLOR_SAND, 0x45, 0x45, 0x3d, 0xff);
    _ZN5CRGBAC1Ehhhh(SKID_COLOR_MUD, 0x2d, 0x1f, 0x4, 0xff);
    _ZN5CRGBAC1Ehhhh(SKID_COLOR_BLOOD, 0x20, 0, 0, 0xff);
}


// __cxx_global_array_dtor 0x236ED8 (PedGroup.cpp):
// ms_groups[7..0], stride 0x4A0; per group
// CPedGroupIntelligence::Flush(group+0x60) then
// CPedGroupMembership::Flush(group+0x10), unrolled reverse
// (TERAMATI disasm ab39a4ce).
void GlobalArrayDtor_PedGroup() {
    for (int i = 7; i >= 0; --i) {
        unsigned char* g = _ZN10CPedGroups9ms_groupsE + i * 0x4A0;
        _ZN21CPedGroupIntelligence5FlushEv(g + 0x60);
        _ZN19CPedGroupMembership5FlushEv(g + 0x10);
    }
}

// __cxx_global_array_dtor 0x23755C (TaskBasic.cpp): loop
// ms_taskSequence[63..0], stride 0x70; per element store
// CTaskComplexSequence vtable+0x10 at element+0, then
// CTaskComplexSequence::Flush(element), then
// CTaskComplex::~CTaskComplex(element) (TERAMATI).
void GlobalArrayDtor_TaskBasic() {
    for (int i = 63; i >= 0; --i) {
        unsigned char* e =
            _ZN14CTaskSequences15ms_taskSequenceE + i * 0x70;
        putPtr(e, 0, _ZTV20CTaskComplexSequence + 0x10);
        _ZN20CTaskComplexSequence5FlushEv(e);
        _ZN12CTaskComplexD2Ev(e);
    }
}

// __cxx_global_array_dtor 0x237F7C (Vehicle.cpp):
// CColModel::~CColModel on m_aSpecialColModel[3..0], stride
// 0x38, unrolled reverse (TERAMATI).
void GlobalArrayDtor_Vehicle() {
    for (int i = 3; i >= 0; --i)
        _ZN9CColModelD1Ev(_ZN8CVehicle18m_aSpecialColModelE +
                          i * 0x38);
}

// __cxx_global_array_dtor 0x238EB4 (fluff.cpp):
// CMatrix::~CMatrix on CEscalators::aArray[31..0]+0x30,
// stride 0x208, unrolled reverse (TERAMATI).
void GlobalArrayDtor_Fluff() {
    for (int i = 31; i >= 0; --i)
        _ZN7CMatrixD1Ev(_ZN11CEscalators6aArrayE + i * 0x208 +
                        0x30);
}

// Bare-ret __cxx_global_array_dtor bodies (batch16): compiler-
// generated array dtors whose element dtors are empty; each is
// a plain `ret`, size 4 (TERAMATI, wave30/batch15). Which array
// each belongs to is BELUM TERBUKTI; observable behaviour is
// empty. Asm-label TU suffixes (pattern PCPlantsMgrFree/
// Effect2dFree) give each ledger row its own callable rev
// symbol; `used` keeps the local symbols, as in the original.
// The __cxa_atexit registrations above still report the
// "__cxx_global_array_dtor@0xADDR" name string (unchanged);
// these bodies exist so device A/B can pairAt each row
// qualified by address.
// 0x236B80, Peds/Gangs.cpp (DWARF TU).
__attribute__((used)) static void CxxGlobalArrayDtorGangs()
    asm("__cxx_global_array_dtor.Gangs");
static void CxxGlobalArrayDtorGangs() {}
// 0x237320, Peds/PedTaskRecord.cpp (DWARF TU).
__attribute__((used)) static void CxxGlobalArrayDtorPedTaskRecord()
    asm("__cxx_global_array_dtor.PedTaskRecord");
static void CxxGlobalArrayDtorPedTaskRecord() {}
// 0x238280, Vehicles/VehicleAnimGroupData.cpp (DWARF TU).
__attribute__((used)) static void
CxxGlobalArrayDtorVehicleAnimGroupData()
    asm("__cxx_global_array_dtor.VehicleAnimGroupData");
static void CxxGlobalArrayDtorVehicleAnimGroupData() {}

}  // namespace gtasa_lib_l05


// Storage global game yang definisinya tidak ada di TU game
// mana pun (TERAMATI: simbol undefined di libgtarev.a, sehingga
// referensi chunk mengikat objek libGTASA.so asli saat link
// libdtrev). Didefinisikan di sini dengan ukuran symtab persis;
// inisial .bss nol seperti aslinya. Dua allocator follow juga
// belum terdefinisi di PedGroupDefaultTaskAllocators.cpp
// (konflik header di sana); vptr-nya dipasang ctor PedGroup.
extern "C" {
unsigned char g_boneNodeMan[24600];
unsigned char g_ikChainMan[3888];
float fTimeMult;
unsigned char mod_HandlingManager[50724];
unsigned char g_waterCreatureMan[9272];
unsigned char
    _ZN30CPedGroupDefaultTaskAllocators26ms_followAnyMeansAllocatorE[8];
unsigned char
    _ZN30CPedGroupDefaultTaskAllocators25ms_followLimitedAllocatorE[8];
// Sisa kelas yang sama (audit storage rev tak terdefinisi):
// direferensi chunk ini + adapter wave26, belum terdefinisi
// di TU mana pun. Ukuran symtab asli persis, .bss nol;
// alignas(8) agar akses CVector/float TU game sejajar
// seperti alamat aslinya.
alignas(8) unsigned char DOZER_COL_PIVOT[12];   // 0xCA1E28
alignas(8) unsigned char PACKER_COL_PIVOT[12];  // 0xCA1E1C
alignas(8) unsigned char TIGER_GUN_POS[12];     // 0xCA20D4
alignas(8) unsigned char vecTestResistance[12]; // 0xCA20F0
alignas(8) unsigned char vecBmxHandleBarPos[12];     // 0xCA2698
alignas(8) unsigned char vecMtbHandleBarPos[12];     // 0xCA26A4
alignas(8) unsigned char vecChopperHandleBarPos[12]; // 0xCA26B0
alignas(8) unsigned char vecTweakHandleBarPos[12];   // 0xCA26BC
alignas(8) unsigned char vecTweakHandleBarPos2[12];  // 0xCA26C8
alignas(8) unsigned char vecTestTemp[12];            // 0xC88D8C
alignas(8) unsigned char aStdBonePosisions[3636];    // 0xC88D98
alignas(8) unsigned char g_realTimeShadowMan[368];   // 0xCEB040
alignas(8) unsigned char
    _ZN11CAutomobile15vecHunterGunPosE[12];          // 0xCB2FB4
alignas(8) unsigned char
    _ZN21CVehicleAnimGroupData19m_vehicleAnimGroupsE[4440]; // 0xCB33E8
alignas(8) unsigned char
    _ZN35CTaskComplexFollowLeaderInFormation10ms_offsetsE[132]; // 0xC9F594
}
