// Host tests for CLoadedCarGroup (reversed, NOT verified
// on device). Already-reversed externals stubbed here
// (CModelInfo::ms_modelInfoPtrs data, the two CTheScripts
// checks, CStreaming::WeAreTryingToPhaseVehicleOut) are
// weak, out-of-line, attribute in front, so the real
// definitions win when linked. No libc/std::/new/delete/
// vtable/typeinfo stubs (rand/srand are the real libc
// ones), and no vptr assertions (no vtable).
#include "../source/game/Peds/LoadedCarGroup.h"

#include "../source/game/ModelInfo/ModelInfo.h"
#include "../source/game/Scripts/TheScripts.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            failures++;                                                 \
        }                                                               \
    } while (0)

// ---- weak stubs: already-reversed externals ----
__attribute__((weak))
CBaseModelInfo* CModelInfo::ms_modelInfoPtrs[20000];

static int suppressedCalls = 0, blockedCalls = 0, phaseCalls = 0;
static int suppressedUntil = 0; // reject while call # < this
static bool blocked = false, phaseOut = false;

__attribute__((weak)) bool
CTheScripts::HasCarModelBeenSuppressed(int32) {
    return suppressedCalls++ < suppressedUntil;
}
__attribute__((weak)) bool
CTheScripts::HasVehicleModelBeenBlockedByScript(int32) {
    blockedCalls++;
    return blocked;
}
__attribute__((weak)) bool
CStreaming::WeAreTryingToPhaseVehicleOut(int32) {
    phaseCalls++;
    return phaseOut;
}

// Fake CVehicleModelInfo storage: raw bytes, fields poked
// at their TERAMATI offsets (m_numRefs +0x22, m_inList
// +0x7D, m_NumTimesUsed +0x80, m_freq +0x82).
static unsigned char infoStorage[16][0x90];

static void SetInfo(int32 model, int16 numRefs, int8 inList,
                    int8 numTimesUsed, int16 freq) {
    unsigned char* p = infoStorage[model - 400];
    std::memset(p, 0, sizeof(infoStorage[0]));
    std::memcpy(p + 0x22, &numRefs, 2);
    p[0x7D] = static_cast<unsigned char>(inList);
    p[0x80] = static_cast<unsigned char>(numTimesUsed);
    std::memcpy(p + 0x82, &freq, 2);
    CModelInfo::ms_modelInfoPtrs[model] =
        reinterpret_cast<CBaseModelInfo*>(p);
}

static CLoadedCarGroup GroupOf(const int16* members, int32 n) {
    CLoadedCarGroup g;
    g.Clear();
    for (int32 i = 0; i < n; i++)
        g.aMembers[i] = members[i];
    return g;
}

int main() {
    // Layout (also pinned by VALIDATE_* in the header).
    CHECK(sizeof(CLoadedCarGroup) == 0x2E);

    // Clear / CountMembers / GetMember / AddMember.
    CLoadedCarGroup g;
    g.Clear();
    CHECK(g.CountMembers() == 0);
    CHECK(g.GetMember(0) == -1 && g.GetMember(22) == -1);
    g.AddMember(400);
    g.AddMember(401);
    g.AddMember(400); // duplicate kept (quirk)
    CHECK(g.CountMembers() == 3);
    CHECK(g.GetMember(0) == 400 && g.GetMember(2) == 400);
    // Any negative slot is the empty terminator.
    g.aMembers[1] = -5;
    CHECK(g.CountMembers() == 1);
    g.AddMember(402); // fills slot 1, not the tail
    CHECK(g.GetMember(1) == 402 && g.CountMembers() == 3);
    // Full group: AddMember is a no-op; count 23.
    for (int32 i = 0; i < 23; i++)
        g.aMembers[i] = static_cast<int16>(400 + i);
    CHECK(g.CountMembers() == 23);
    g.AddMember(499);
    CHECK(g.GetMember(22) == 422);
    // Model truncates to int16 on store.
    g.Clear();
    g.AddMember(0x10000 + 400);
    CHECK(g.GetMember(0) == 400);

    // RemoveMember: first match only, shift left, tail -1.
    const int16 m1[] = {400, 401, 400, 402};
    g = GroupOf(m1, 4);
    g.RemoveMember(400);
    CHECK(g.CountMembers() == 3);
    CHECK(g.GetMember(0) == 401 && g.GetMember(1) == 400 &&
          g.GetMember(2) == 402 && g.GetMember(3) == -1);
    g.RemoveMember(499); // absent: no-op
    CHECK(g.CountMembers() == 3 && g.GetMember(0) == 401);
    // Full int32 compare: 0x10000+401 never matches 401.
    g.RemoveMember(0x10000 + 401);
    CHECK(g.CountMembers() == 3);
    // Removing -1 shifts from the first empty slot (quirk):
    // visible members unchanged, tail stays -1.
    g.RemoveMember(-1);
    CHECK(g.CountMembers() == 3 && g.GetMember(2) == 402);
    // Last-slot member.
    for (int32 i = 0; i < 23; i++)
        g.aMembers[i] = static_cast<int16>(400 + i);
    g.RemoveMember(422);
    CHECK(g.CountMembers() == 22 && g.GetMember(22) == -1);

    // SortBasedOnUsage: descending m_NumTimesUsed, stable.
    SetInfo(400, 0, 0, 5, 10);
    SetInfo(401, 0, 0, 9, 10);
    SetInfo(402, 0, 0, 9, 10);
    SetInfo(403, 0, 0, -1, 10);
    const int16 m2[] = {400, 401, 402, 403};
    g = GroupOf(m2, 4);
    g.SortBasedOnUsage();
    CHECK(g.GetMember(0) == 401 && g.GetMember(1) == 402 &&
          g.GetMember(2) == 400 && g.GetMember(3) == 403);
    g.Clear();
    g.SortBasedOnUsage(); // empty: no-op, no deref
    CHECK(g.CountMembers() == 0);

    // PickLeastUsedModel: refs first, usage second, first
    // wins ties; returns pick only if usage <= arg.
    SetInfo(400, 2, 0, 1, 10);
    SetInfo(401, 1, 0, 7, 10);
    SetInfo(402, 1, 0, 3, 10);
    SetInfo(403, 1, 0, 3, 10);
    g = GroupOf(m2, 4);
    CHECK(g.PickLeastUsedModel(3) == 402);
    CHECK(g.PickLeastUsedModel(2) == -1); // usage 3 > arg
    g.Clear();
    CHECK(g.PickLeastUsedModel(1000) == -1);
    // m_numRefs > 999 can never be picked (quirk).
    SetInfo(400, 1000, 0, 0, 10);
    const int16 m3[] = {400};
    g = GroupOf(m3, 1);
    CHECK(g.PickLeastUsedModel(1000) == -1);
    // m_numRefs == 999 still picks via the equal branch.
    SetInfo(400, 999, 0, 4, 10);
    CHECK(g.PickLeastUsedModel(4) == 400);

    // PickRandomCar: empty / zero total weight.
    g.Clear();
    CHECK(g.PickRandomCar(false, false) == -1);
    SetInfo(400, 0, 0, 0, 0);
    g = GroupOf(m3, 1);
    CHECK(g.PickRandomCar(false, false) == -1);
    // Single member, positive weight: always picked.
    SetInfo(400, 0, 0, 0, 10);
    std::srand(1);
    CHECK(g.PickRandomCar(false, false) == 400);

    // Weighted walk boundary: threshold == m_freq of the
    // first member still picks it (<= quirk). Peek at the
    // first rand() for a seed, then reseed so the pick
    // consumes the same value.
    int32 threshold = 0;
    unsigned seed = 1;
    for (; seed < 1000; seed++) {
        std::srand(seed);
        const int32 r = std::rand() & 0xFFFF;
        threshold = static_cast<int32>(
            static_cast<float>(r) * (1.0f / 65536.0f) * 100.0f);
        if (threshold >= 1 && threshold <= 99)
            break;
    }
    CHECK(seed < 1000);
    SetInfo(400, 0, 0, 0, static_cast<int16>(threshold));
    SetInfo(401, 0, 0, 0, static_cast<int16>(100 - threshold));
    const int16 m4[] = {400, 401};
    g = GroupOf(m4, 2);
    std::srand(seed);
    CHECK(g.PickRandomCar(false, false) == 400);

    // second=true filters m_inList to {0,1,2,8}: only 402
    // (inList 8) survives here, so it is always picked.
    SetInfo(400, 0, 3, 0, 10);
    SetInfo(401, 0, -1, 0, 10);
    SetInfo(402, 0, 8, 0, 10);
    SetInfo(403, 0, 9, 0, 10);
    g = GroupOf(m2, 4);
    std::srand(7);
    CHECK(g.PickRandomCar(false, true) == 402);
    // Filtered total 0 -> -1.
    SetInfo(402, 0, 4, 0, 10);
    CHECK(g.PickRandomCar(false, true) == -1);

    // Rejection checks + 10-attempt cap.
    SetInfo(400, 0, 0, 0, 10);
    g = GroupOf(m3, 1);
    suppressedCalls = 0;
    suppressedUntil = 3; // reject 3 attempts, then accept
    std::srand(3);
    CHECK(g.PickRandomCar(false, false) == 400);
    CHECK(suppressedCalls == 4);
    suppressedCalls = 0;
    suppressedUntil = 100; // always reject: 10 attempts
    CHECK(g.PickRandomCar(false, false) == -1);
    CHECK(suppressedCalls == 10);
    suppressedUntil = 0;
    blocked = true;
    blockedCalls = 0;
    CHECK(g.PickRandomCar(false, false) == -1);
    CHECK(blockedCalls == 10);
    blocked = false;
    phaseOut = true;
    phaseCalls = 0;
    CHECK(g.PickRandomCar(false, false) == -1);
    CHECK(phaseCalls == 10);
    phaseOut = false;

    // first=true rejects m_numRefs >= 3; first=false not.
    SetInfo(400, 3, 0, 0, 10);
    CHECK(g.PickRandomCar(false, false) == 400);
    CHECK(g.PickRandomCar(true, false) == -1);
    SetInfo(400, 2, 0, 0, 10);
    CHECK(g.PickRandomCar(true, false) == 400);

    if (failures == 0)
        std::printf("test_loaded_car_group: all checks pass\n");
    return failures ? 1 : 0;
}
