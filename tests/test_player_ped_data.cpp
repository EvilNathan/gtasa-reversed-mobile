// Host tests for CPlayerPedData
// (source/game/Core/PlayerPedData.cpp). Weak recording fakes
// for the already-reversed externals (attribute in front of
// the out-of-line definition, so the strong definitions in
// the real TUs win when linked together). No
// libc/libm/std::/new/delete/vtable/typeinfo stubs; the
// scanner vptr written by AllocateData is not asserted.
// Reversed != verified.
#undef NDEBUG
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "game/Core/PlayerPedData.h"
#include "game/Core/Stats.h"
#include "game/Core/Wanted.h"
#include "game/Peds/PedClothesDesc.h"

#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::fprintf(stderr, "CHECK failed %s:%d: %s\n", __FILE__,  \
                         __LINE__, #cond);                              \
            std::abort();                                               \
        }                                                               \
    } while (0)

namespace {

std::vector<std::string> g_log;
std::vector<int> g_abilities;
void* g_wantedInitialiseThis;
void* g_clothesCtorThis;
void* g_clothesInitialiseThis;
void* g_scannerDtorThis;
int g_wantedInitialiseCalls;
int g_clothesCtorCalls;
int g_clothesInitialiseCalls;
int g_scannerDtorCalls;

void ResetFakes() {
    g_log.clear();
    g_abilities.clear();
    g_wantedInitialiseThis = nullptr;
    g_clothesCtorThis = nullptr;
    g_clothesInitialiseThis = nullptr;
    g_scannerDtorThis = nullptr;
    g_wantedInitialiseCalls = 0;
    g_clothesCtorCalls = 0;
    g_clothesInitialiseCalls = 0;
    g_scannerDtorCalls = 0;
}

struct Storage {
    alignas(16) unsigned char bytes[sizeof(CPlayerPedData)];
    CPlayerPedData* Poison() {
        std::memset(bytes, 0xA5, sizeof(bytes));
        return reinterpret_cast<CPlayerPedData*>(bytes);
    }
    CPlayerPedData* Get() {
        return reinterpret_cast<CPlayerPedData*>(bytes);
    }
};

uint16 FlagsAt(const CPlayerPedData* d) {
    uint16 v;
    std::memcpy(&v, reinterpret_cast<const char*>(d) + 0x48,
                sizeof(v));
    return v;
}
uint32 WordAt(const void* base, std::size_t off) {
    uint32 v;
    std::memcpy(&v, static_cast<const char*>(base) + off,
                sizeof(v));
    return v;
}

} // namespace

// Weak fakes for reversed externals.
__attribute__((weak)) float
CStats::GetFatAndMuscleModifier(eStatModAbilities ability) {
    g_abilities.push_back(static_cast<int>(ability));
    return 100.0f + static_cast<float>(ability);
}
__attribute__((weak)) void CWanted::Initialise() {
    ++g_wantedInitialiseCalls;
    g_wantedInitialiseThis = this;
    g_log.push_back("wanted-initialise");
}
__attribute__((weak)) CPedClothesDesc::CPedClothesDesc() {
    ++g_clothesCtorCalls;
    g_clothesCtorThis = this;
    g_log.push_back("clothes-ctor");
    std::memset(this, 0, sizeof(*this)); // as the real ctor
}
__attribute__((weak)) void CPedClothesDesc::Initialise() {
    ++g_clothesInitialiseCalls;
    g_clothesInitialiseThis = this;
    g_log.push_back("clothes-initialise");
}
__attribute__((weak)) void FakeScannerDtor(void* scanner)
    asm("_ZN27CAEPoliceScannerAudioEntityD1Ev");
__attribute__((weak)) void FakeScannerDtor(void* scanner) {
    ++g_scannerDtorCalls;
    g_scannerDtorThis = scanner;
    g_log.push_back("scanner-dtor");
}

namespace {

void CheckCommonReset(CPlayerPedData* d) {
    CHECK(d->m_nScriptLimitToGangSize == 99);
    CHECK(d->m_playersGangActive == 1);
    CHECK(d->m_nChosenWeapon == 0);
    CHECK(d->m_nCarDangerCounter == 0);
    CHECK(d->m_nStandStillTimer == 0);
    CHECK(d->m_moveBlendRatio == 0.0f);
    CHECK(d->m_pDangerCar == nullptr);
    CHECK(d->m_nHitAnimDelayTimer == 0);
    CHECK(d->m_fAttackButtonCounter == 0.0f);
    CHECK(d->m_nDrugLevel == 0);
    CHECK(d->m_nDrunkenness == 0);
    CHECK(d->m_bFadeDrunkenness == 0);
    CHECK(d->m_AdrenalineEndTime == 0);
    CHECK(d->m_fFPSMoveHeading == 0.0f);
    CHECK(d->m_fLookPitch == 0.0f);
    CHECK(d->m_fSkateBoardSpeed == 0.0f);
    CHECK(d->m_bPlayerSprintDisabled == false);
    CHECK(d->m_bDontAllowWeaponChange == false);
    CHECK(d->m_bForceInteriorLighting == false);
    CHECK(d->m_DPadDownPressedInMilliseconds == 0);
    CHECK(d->m_DPadUpPressedInMilliseconds == 0);
    CHECK(d->m_ArrestingOfficer == nullptr);
    CHECK(d->m_vecFightMovement.x == 0.0f);
    CHECK(d->m_vecFightMovement.y == 0.0f);
    CHECK(d->m_fGunSpinSpeed == 0.0f);
    CHECK(d->m_fGunSpinAngle == 0.0f);
    CHECK(d->m_LastTimeFiring == 0);
    CHECK(d->m_nTargetBone == 0);
    CHECK(d->m_vecTargetBoneOffset.x == 0.0f);
    CHECK(d->m_vecTargetBoneOffset.y == 0.0f);
    CHECK(d->m_vecTargetBoneOffset.z == 0.0f);
    CHECK(d->m_busFaresCollected == 0);
    CHECK(d->m_wetness == 0);
    CHECK(d->m_FireHSMissilePressedTime == 0);
    CHECK(d->m_pCurrentProstitutePed == nullptr);
    CHECK(d->m_pLastProstituteShagged == nullptr);
    CHECK(d->m_LastHSMissileTarget == nullptr);
    CHECK(d->m_nModelIndexOfLastBuildingShot == -1);
    // +0xC4 word: LOS bit 31 set, time bits 0..30 zero.
    CHECK(WordAt(d, 0xC4) == 0x80000000u);
    CHECK(d->m_bLastHSMissileLOS == 1);
    CHECK(d->m_LastHSMissileLOSTime == 0);
    // Energy stats: sprint (ability 7) then breath (8).
    CHECK(d->m_fSprintEnergy == 107.0f);
    CHECK(d->m_fSprintControlCounter == 0.0f);
    CHECK(d->m_fBreath == 108.0f);
    CHECK(g_abilities.size() == 2);
    CHECK(g_abilities[0] == 7);
    CHECK(g_abilities[1] == 8);
    // Flag transform of poison 0xA5A5:
    // ((0xA5A5 & 0xE7A0) | 0x1010) & ~0x80 == 0xB530.
    CHECK(FlagsAt(d) == 0xB530);
    CHECK(d->bCanBeDamaged == 1);
    CHECK(d->m_bRenderWeapon == 1);
    CHECK(d->m_bRequireHandleBreath == 0);
    CHECK(d->m_bStoppedMoving == 0);
    // Preserved poison bits survive (quirk).
    CHECK(d->bAllMeleeAttackPtsBlocked == 1); // bit 5
    CHECK(d->m_GroupStuffDisabled == 1);      // bit 8
    CHECK(d->m_GroupAlwaysFollow == 0);       // bit 9 of 0xA5A5
    CHECK(d->m_GroupNeverFollow == 1);        // bit 10
    // Untouched by both bodies (quirks): PlayerGroup, skate
    // lean, water cover/height, flag container upper half,
    // and padding keep the poison.
    CHECK(WordAt(d, 0x4C) == 0xA5A5A5A5u);
    CHECK(WordAt(d, 0x70) == 0xA5A5A5A5u);
    CHECK(d->m_waterCoverPerc == 0xA5);
    CHECK(WordAt(d, 0xAC) == 0xA5A5A5A5u);
    CHECK(WordAt(d, 0x48) == 0xA5A5B530u);
    CHECK(WordAt(d, 0x2C) == 0xA5A50000u); // +0x2E pad poison
    CHECK(WordAt(d, 0x3C) == 0xA5A5A5A5u);
    CHECK(WordAt(d, 0x74) == 0xA5A5A5A5u);
    CHECK(WordAt(d, 0xB4) == 0xA5A5A5A5u);
}

void TestCtor() {
    ResetFakes();
    Storage s;
    CPlayerPedData* d = s.Poison();
    CPlayerPedDataCtor(d);
    CheckCommonReset(d);
    CHECK(d->m_Wanted == nullptr);
    CHECK(d->m_pClothes == nullptr);
    CHECK(d->m_MeleeWeaponAnimReferenced == 0);
    CHECK(d->m_MeleeWeaponAnimReferencedExtra == 0);
    CHECK(d->m_pSpecialAtomic == nullptr);
    // C2 alias body behaves the same.
    ResetFakes();
    Storage s2;
    CPlayerPedData* d2 = s2.Poison();
    CPlayerPedDataCtor2(d2);
    CheckCommonReset(d2);
    CHECK(d2->m_Wanted == nullptr);
}

void TestSetInitialState() {
    ResetFakes();
    Storage s;
    CPlayerPedData* d = s.Poison();
    // Sentinels that SetInitialState must preserve.
    void* wanted = ::operator new(sizeof(CWanted));
    void* clothes = ::operator new(sizeof(CPedClothesDesc));
    d->m_Wanted = static_cast<CWanted*>(wanted);
    d->m_pClothes = static_cast<CPedClothesDesc*>(clothes);
    d->m_MeleeWeaponAnimReferenced = 0x11223344;
    d->m_MeleeWeaponAnimReferencedExtra = 0x55667788;
    void* atomic = &s;
    d->m_pSpecialAtomic = static_cast<RpAtomic*>(atomic);
    CPlayerPedDataSetInitialState(d);
    CheckCommonReset(d);
    CHECK(d->m_Wanted == wanted);
    CHECK(d->m_pClothes == clothes);
    CHECK(d->m_MeleeWeaponAnimReferenced == 0x11223344);
    CHECK(d->m_MeleeWeaponAnimReferencedExtra == 0x55667788);
    CHECK(d->m_pSpecialAtomic ==
          static_cast<RpAtomic*>(atomic));
    ::operator delete(wanted);
    ::operator delete(clothes);
}

void TestAllocateAndDeAllocate() {
    ResetFakes();
    Storage s;
    CPlayerPedData* d = s.Poison();
    CPlayerPedDataCtor(d);
    ResetFakes();
    CPlayerPedDataAllocateData(d);
    CHECK(d->m_Wanted != nullptr);
    CHECK(d->m_pClothes != nullptr);
    CHECK(g_wantedInitialiseCalls == 1);
    CHECK(g_wantedInitialiseThis == d->m_Wanted);
    CHECK(g_clothesCtorCalls == 1);
    CHECK(g_clothesCtorThis == d->m_pClothes);
    CHECK(g_clothesInitialiseCalls == 1);
    CHECK(g_clothesInitialiseThis == d->m_pClothes);
    CHECK(g_log.size() == 3);
    CHECK(g_log[0] == "wanted-initialise");
    CHECK(g_log[1] == "clothes-ctor");
    CHECK(g_log[2] == "clothes-initialise");
    // CWanted allocation is zeroed (vptr slot at +0x308 not
    // asserted); clothes desc zeroed by its ctor.
    CHECK(WordAt(d->m_Wanted, 0x00) == 0);
    CHECK(WordAt(d->m_Wanted, 0x300) == 0);
    CHECK(WordAt(d->m_Wanted, 0x310) == 0);
    CHECK(WordAt(d->m_Wanted, sizeof(CWanted) - 4) == 0);
    CHECK(WordAt(d->m_pClothes, 0x00) == 0);
    CHECK(d->m_pClothes->m_fatStat == 0.0f);

    // Second AllocateData: same allocations, no new clothes
    // ctor, but both Initialise calls run again.
    CWanted* wanted = d->m_Wanted;
    CPedClothesDesc* clothes = d->m_pClothes;
    CPlayerPedDataAllocateData(d);
    CHECK(d->m_Wanted == wanted);
    CHECK(d->m_pClothes == clothes);
    CHECK(g_wantedInitialiseCalls == 2);
    CHECK(g_clothesCtorCalls == 1);
    CHECK(g_clothesInitialiseCalls == 2);

    // DeAllocateData destroys the embedded scanner, frees
    // both, and nulls both pointers.
    CPlayerPedDataDeAllocateData(d);
    CHECK(g_scannerDtorCalls == 1);
    CHECK(g_scannerDtorThis ==
          reinterpret_cast<char*>(wanted) + 0x308);
    CHECK(d->m_Wanted == nullptr);
    CHECK(d->m_pClothes == nullptr);
    // Again on nulls: no further scanner destruction.
    CPlayerPedDataDeAllocateData(d);
    CHECK(g_scannerDtorCalls == 1);
    CHECK(d->m_Wanted == nullptr);
    CHECK(d->m_pClothes == nullptr);
}

void TestAllocatePreExisting() {
    ResetFakes();
    Storage s;
    CPlayerPedData* d = s.Poison();
    CPlayerPedDataCtor(d);
    void* wanted = ::operator new(sizeof(CWanted));
    void* clothes = ::operator new(sizeof(CPedClothesDesc));
    std::memset(wanted, 0x3C, sizeof(CWanted));
    std::memset(clothes, 0x3C, sizeof(CPedClothesDesc));
    d->m_Wanted = static_cast<CWanted*>(wanted);
    d->m_pClothes = static_cast<CPedClothesDesc*>(clothes);
    ResetFakes();
    CPlayerPedDataAllocateData(d);
    // No reallocation, no re-zeroing, no clothes ctor; both
    // Initialise calls still run on the existing objects.
    CHECK(d->m_Wanted == wanted);
    CHECK(d->m_pClothes == clothes);
    CHECK(WordAt(wanted, 0x00) == 0x3C3C3C3Cu);
    CHECK(WordAt(clothes, 0x00) == 0x3C3C3C3Cu);
    CHECK(g_clothesCtorCalls == 0);
    CHECK(g_wantedInitialiseCalls == 1);
    CHECK(g_wantedInitialiseThis == wanted);
    CHECK(g_clothesInitialiseCalls == 1);
    CHECK(g_clothesInitialiseThis == clothes);
    CPlayerPedDataDeAllocateData(d);
    CHECK(g_scannerDtorCalls == 1);
    CHECK(d->m_Wanted == nullptr);
    CHECK(d->m_pClothes == nullptr);
}

void TestDtor() {
    ResetFakes();
    Storage s;
    CPlayerPedData* d = s.Poison();
    CPlayerPedDataCtor(d);
    CPlayerPedDataAllocateData(d);
    CWanted* wanted = d->m_Wanted;
    ResetFakes();
    CPlayerPedDataDtor(d);
    CHECK(g_scannerDtorCalls == 1);
    CHECK(g_scannerDtorThis ==
          reinterpret_cast<char*>(wanted) + 0x308);
    CHECK(d->m_Wanted == nullptr);
    CHECK(d->m_pClothes == nullptr);
    // D2 on already-null data is a no-op.
    CPlayerPedDataDtor2(d);
    CHECK(g_scannerDtorCalls == 1);
    // Dtor with only clothes present frees just that.
    void* clothes = ::operator new(sizeof(CPedClothesDesc));
    d->m_pClothes = static_cast<CPedClothesDesc*>(clothes);
    CPlayerPedDataDtor(d);
    CHECK(g_scannerDtorCalls == 1);
    CHECK(d->m_pClothes == nullptr);
}

} // namespace

int main() {
    TestCtor();
    TestSetInitialState();
    TestAllocateAndDeAllocate();
    TestAllocatePreExisting();
    TestDtor();
    std::printf("test_player_ped_data: all checks passed\n");
    return 0;
}
