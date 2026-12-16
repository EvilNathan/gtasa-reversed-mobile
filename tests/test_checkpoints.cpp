// Host tests for CCheckpoints (reversed, NOT verified on device).
// Stub policy: CVector::Normalise is already reversed elsewhere,
// so its stub is weak (attribute in front of the out-of-line
// definition). The rest are not reversed yet and have weak-inert
// stubs in collision_stubs.cpp (FindPlayerCoors,
// FindPlayerCentreOfWorld, RwRenderStateSet) or none at all
// (CCheckpoint::Render), so their recording stubs are strong.
// No libc/libm/std::/new/delete/vtable/typeinfo stubs; no vptr
// is asserted (there is none).
#include "../source/game/Control/Checkpoints.h"

#include <cmath>
#include <cstdio>
#include <limits>

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            failures++;                                                 \
        }                                                               \
    } while (0)
#define CHECK_NEAR(a, b) CHECK(std::fabs((a) - (b)) < 0.001f)
#define WEAK __attribute__((weak))

// ---- recording stubs ----
static int g_normaliseCalls;
WEAK void CVector::Normalise() {
    g_normaliseCalls++;
    const float mag = std::sqrt(x * x + y * y + z * z);
    if (mag > 0.0f) {
        x /= mag;
        y /= mag;
        z /= mag;
    } else {
        x = 1.0f; // original zero-length quirk
    }
}

static int g_renderCalls;
static int g_renderIdx[40];
void CCheckpoint::Render() { // strong: not reversed yet
    g_renderIdx[g_renderCalls++] =
        static_cast<int>(this - CCheckpoints::m_aCheckPtArray);
}

static CVector g_coorsQueue[8];
static int g_coorsCalls;
static int g_coorsArg;
CVector FindPlayerCoors(int32 player) { // strong
    g_coorsArg = player;
    return g_coorsQueue[g_coorsCalls++ & 7];
}

static CVector g_centre;
static int g_centreCalls;
static int g_centreArg;
CVector* FindPlayerCentreOfWorld(int32 player) { // strong
    g_centreCalls++;
    g_centreArg = player;
    return &g_centre;
}

static int g_stateCalls;
static int32 g_stateState;
static void* g_stateValue;
int32 RwRenderStateSet(RwRenderState state, void* value) { // strong
    g_stateCalls++;
    g_stateState = state;
    g_stateValue = value;
    return 1;
}

static void Reset(CVector player = CVector(0, 0, 0)) {
    CCheckpoints::Init();
    for (int i = 0; i < 8; i++)
        g_coorsQueue[i] = player;
    g_centre = player;
    g_normaliseCalls = 0;
    g_renderCalls = 0;
    g_coorsCalls = 0;
    g_centreCalls = 0;
    g_stateCalls = 0;
}

static CCheckpoint* Place(uint32 id, uint16 type, CVector pos,
                          CVector pointTo = CVector(0, 0, 0)) {
    return CCheckpoints::PlaceMarker(id, type, pos, pointTo, 2.0f,
                                     10, 20, 30, 40, 1024, 0.5f, 5);
}

int main() {
    const float nan = std::numeric_limits<float>::quiet_NaN();

    // Init: every slot reset, NumActiveCPts zeroed.
    Reset();
    CCheckpoints::m_aCheckPtArray[3].m_nType = 1;
    CCheckpoints::NumActiveCPts = 9;
    CCheckpoints::Init();
    const CCheckpoint& s0 = CCheckpoints::m_aCheckPtArray[0];
    CHECK(s0.m_nType == 257 && !s0.m_bIsUsed && s0.m_rotFlag);
    CHECK(s0.m_nIdentifier == 0);
    CHECK(s0.rwColour.r == 255 && s0.rwColour.a == 255);
    CHECK(s0.m_nPulsePeriod == 1024 && s0.m_nRotateRate == 5);
    CHECK(s0.m_pos.x == 0.0f && s0.m_pointDir.z == 0.0f);
    CHECK(s0.m_fPulseFraction == 0.25f && s0.m_fSize == 1.0f);
    CHECK(s0.m_fCameraRange == 0.0f && s0.m_multiSize == 0.0f);
    CHECK(CCheckpoints::m_aCheckPtArray[3].m_nType == 257);
    CHECK(CCheckpoints::NumActiveCPts == 0);

    // Shutdown: no-op.
    CCheckpoints::m_aCheckPtArray[0].m_nType = 4;
    CCheckpoints::Shutdown();
    CHECK(CCheckpoints::m_aCheckPtArray[0].m_nType == 4);

    // PlaceMarker basic: fills fields, pointDir = pointTo-pos
    // normalised, cameraRange = 2D distance from centre,
    // rotFlag/multiSize/NumActiveCPts untouched.
    Reset(CVector(0, 0, 99));
    CCheckpoints::m_aCheckPtArray[0].m_multiSize = 7.0f;
    CCheckpoints::m_aCheckPtArray[0].m_rotFlag = false;
    CCheckpoint* cp = Place(42, 1, CVector(3, 4, 5),
                            CVector(3, 4, 15));
    CHECK(cp == &CCheckpoints::m_aCheckPtArray[0]);
    CHECK(cp->m_bIsUsed && cp->m_nType == 1 && cp->m_nIdentifier == 42);
    CHECK(cp->rwColour.r == 10 && cp->rwColour.g == 20 &&
          cp->rwColour.b == 30 && cp->rwColour.a == 40);
    CHECK(cp->m_nPulsePeriod == 1024 && cp->m_nRotateRate == 5);
    CHECK(cp->m_fPulseFraction == 0.5f && cp->m_fSize == 2.0f);
    CHECK_NEAR(cp->m_fCameraRange, 5.0f);
    CHECK_NEAR(cp->m_pointDir.z, 1.0f);
    CHECK(cp->m_multiSize == 7.0f && !cp->m_rotFlag);
    CHECK(CCheckpoints::NumActiveCPts == 0);
    CHECK(g_centreCalls == 1 && g_centreArg == 0);
    CHECK(g_normaliseCalls == 1);

    // Existing id reuses slot; type 3 near player -> 6 (4 coors
    // samples), far -> stays 3; type 7 near -> 8; type 1 kept.
    Reset(CVector(0, 0, 0));
    cp = Place(1, 1, CVector(10, 0, 0));
    CCheckpoint* again = Place(1, 3, CVector(1, 0, 0));
    CHECK(again == cp && cp->m_nType == 6);
    CHECK(g_coorsCalls == 4 && g_coorsArg == -1);
    again = Place(1, 3, CVector(10, 0, 0));
    CHECK(cp->m_nType == 3);
    again = Place(1, 7, CVector(0, 1, 0));
    CHECK(cp->m_nType == 8);
    again = Place(1, 1, CVector(0, 0, 0));
    CHECK(cp->m_nType == 1);
    // Mixed-component sampling: x from calls 1-2, y from 3-4.
    g_coorsQueue[0] = CVector(0, 100, 0);
    g_coorsQueue[1] = CVector(0, 100, 0);
    g_coorsQueue[2] = CVector(100, 0, 0);
    g_coorsQueue[3] = CVector(100, 0, 0);
    g_coorsCalls = 0;
    again = Place(1, 5, CVector(1, 1, 0));
    CHECK(cp->m_nType == 6); // dist sqrt(1+1) < 2 despite decoys

    // Free-slot scan is by type 257, even if used (quirk).
    Reset();
    for (auto& s : CCheckpoints::m_aCheckPtArray) {
        s.m_nType = 1;
        s.m_bIsUsed = true;
        s.m_nIdentifier = 1000;
    }
    CCheckpoints::m_aCheckPtArray[5].m_nType = 257; // still used
    cp = Place(2, 1, CVector(0, 0, 0));
    CHECK(cp == &CCheckpoints::m_aCheckPtArray[5]);

    // No free slot: evict largest cameraRange exceeding new
    // distance; ties keep earlier; none exceeding -> nullptr.
    Reset(CVector(0, 0, 0));
    for (int i = 0; i < 32; i++) {
        auto& s = CCheckpoints::m_aCheckPtArray[i];
        s.m_nType = 1;
        s.m_bIsUsed = true;
        s.m_nIdentifier = 2000 + i;
        s.m_fCameraRange = 10.0f;
    }
    CCheckpoints::m_aCheckPtArray[7].m_fCameraRange = 50.0f;
    CCheckpoints::m_aCheckPtArray[9].m_fCameraRange = 50.0f;
    cp = Place(3, 1, CVector(3, 4, 0)); // distance 5
    CHECK(cp == &CCheckpoints::m_aCheckPtArray[7]);
    CHECK(cp->m_nIdentifier == 3 && cp->m_nType == 1);
    Reset(CVector(0, 0, 0));
    for (int i = 0; i < 32; i++) {
        auto& s = CCheckpoints::m_aCheckPtArray[i];
        s.m_nType = 1;
        s.m_bIsUsed = true;
        s.m_nIdentifier = 2000 + i;
        s.m_fCameraRange = 5.0f; // not > distance 5
    }
    CHECK(Place(3, 1, CVector(3, 4, 0)) == nullptr);
    CCheckpoints::m_aCheckPtArray[2].m_fCameraRange = nan;
    CHECK(Place(3, 1, CVector(3, 4, 0)) ==
          &CCheckpoints::m_aCheckPtArray[2]); // NaN range evicted

    // UpdatePos: identifier only, first match, z by type.
    Reset();
    cp = Place(10, 7, CVector(0, 0, 0));
    cp->m_multiSize = 1.5f;
    CVector p(1, 2, 3);
    CCheckpoints::UpdatePos(10, p);
    CHECK(cp->m_pos.x == 1.0f && cp->m_pos.z == 4.5f);
    cp->m_nType = 8;
    p = CVector(4, 5, 6);
    CCheckpoints::UpdatePos(10, p);
    CHECK(cp->m_pos.x == 4.0f && cp->m_pos.z == 4.5f); // z kept
    cp->m_nType = 1;
    CCheckpoints::UpdatePos(10, p);
    CHECK(cp->m_pos.z == 6.0f);
    CCheckpoints::UpdatePos(999, p); // no match: nothing
    // id 0 matches first unused slot (used not checked).
    CCheckpoints::UpdatePos(0, p);
    CHECK(CCheckpoints::m_aCheckPtArray[1].m_pos.x == 4.0f);
    CHECK(!CCheckpoints::m_aCheckPtArray[1].m_bIsUsed);

    // SetHeading: degrees, (cos, sin), normalised, z kept input.
    Reset();
    cp = Place(11, 1, CVector(0, 0, 0), CVector(0, 0, 0));
    cp->m_pointDir = CVector(0, 0, 0);
    CCheckpoints::SetHeading(11, 90.0f);
    CHECK_NEAR(cp->m_pointDir.x, 0.0f);
    CHECK_NEAR(cp->m_pointDir.y, 1.0f);
    CCheckpoints::SetHeading(11, 0.0f);
    CHECK_NEAR(cp->m_pointDir.x, 1.0f);
    CHECK_NEAR(cp->m_pointDir.y, 0.0f);
    CCheckpoints::SetHeading(999, 45.0f);
    CHECK_NEAR(cp->m_pointDir.x, 1.0f);

    // DeleteCP: every match, type+id+used, NumActive untouched.
    Reset();
    Place(20, 1, CVector(0, 0, 0));
    Place(21, 1, CVector(0, 0, 0));
    CCheckpoints::m_aCheckPtArray[2] =
        CCheckpoints::m_aCheckPtArray[0]; // duplicate id+type
    CCheckpoints::NumActiveCPts = 3;
    CCheckpoints::DeleteCP(20, 2); // wrong type
    CHECK(CCheckpoints::m_aCheckPtArray[0].m_bIsUsed);
    CCheckpoints::DeleteCP(20, 1);
    CHECK(!CCheckpoints::m_aCheckPtArray[0].m_bIsUsed);
    CHECK(CCheckpoints::m_aCheckPtArray[0].m_nType == 257);
    CHECK(CCheckpoints::m_aCheckPtArray[0].m_nIdentifier == 0);
    CHECK(!CCheckpoints::m_aCheckPtArray[2].m_bIsUsed);
    CHECK(CCheckpoints::m_aCheckPtArray[1].m_bIsUsed);
    CHECK(CCheckpoints::NumActiveCPts == 3);

    // Render: used slots in order, then cullMode=2.
    Reset();
    Place(30, 1, CVector(0, 0, 0));
    Place(31, 1, CVector(0, 0, 0));
    CCheckpoints::m_aCheckPtArray[0].m_bIsUsed = false;
    CCheckpoints::Render();
    CHECK(g_renderCalls == 1 && g_renderIdx[0] == 1);
    CHECK(g_stateCalls == 1 && g_stateState == 20);
    CHECK(g_stateValue == reinterpret_cast<void*>(
                              static_cast<std::uintptr_t>(2)));

    // Update type 5: multiSize assigned +/-0.1, added to all
    // pointDir components, normalised; unused slots still run.
    Reset(CVector(0, 0, 0));
    auto& t5 = CCheckpoints::m_aCheckPtArray[0];
    t5.m_nType = 5; // not used
    t5.m_multiSize = 0.6f;
    t5.m_rotFlag = true;
    t5.m_pointDir = CVector(1, 0, 0);
    CCheckpoints::Update();
    CHECK(!t5.m_rotFlag); // above 0.5 clears
    CHECK_NEAR(t5.m_multiSize, -0.1f);
    CHECK(t5.m_pointDir.x < 1.0f && t5.m_pointDir.y < 0.0f);
    CHECK(g_coorsCalls == 1 && g_coorsArg == -1);
    t5.m_multiSize = -0.6f;
    CCheckpoints::Update();
    CHECK(t5.m_rotFlag); // below -0.5 sets
    CHECK_NEAR(t5.m_multiSize, 0.1f);

    // Update type 6: step 0.01 by flag, expiry to 257 below 0.
    Reset();
    auto& t6 = CCheckpoints::m_aCheckPtArray[0];
    t6.m_nType = 6;
    t6.m_multiSize = 0.005f;
    t6.m_rotFlag = false;
    CCheckpoints::Update();
    CHECK(t6.m_nType == 257);
    CHECK_NEAR(t6.m_multiSize, -0.005f);
    t6.m_nType = 6;
    t6.m_multiSize = 0.8f;
    t6.m_rotFlag = true;
    CCheckpoints::Update();
    CHECK(!t6.m_rotFlag && t6.m_nType == 6);
    CHECK_NEAR(t6.m_multiSize, 0.79f);
    t6.m_multiSize = nan;
    t6.m_rotFlag = true;
    CCheckpoints::Update();
    CHECK(!t6.m_rotFlag && t6.m_nType == 6); // NaN: clear, no expiry

    // Update type 7 far: z rises by multiSize step 0.02.
    Reset(CVector(0, 0, 0));
    cp = Place(40, 7, CVector(10, 0, 1));
    cp->m_fSize = 2.0f;
    cp->m_multiSize = 0.0f;
    cp->m_rotFlag = true;
    CCheckpoints::Update();
    CHECK(cp->m_nType == 7);
    CHECK_NEAR(cp->m_multiSize, 0.02f);
    CHECK_NEAR(cp->m_pos.z, 1.02f);
    // Type 7 near: becomes 8, multiSize -0.1, z check applies.
    Reset(CVector(0, 0, 0));
    cp = Place(40, 7, CVector(1, 0, 1));
    cp->m_fSize = 2.0f;
    CCheckpoints::Update();
    CHECK(cp->m_nType == 8);
    CHECK_NEAR(cp->m_multiSize, -0.1f);
    CHECK_NEAR(cp->m_pos.z, 0.9f); // 1 > 0-0.75, adds -0.1

    // Update type 8 far: becomes 7, rotFlag set, multiSize 0.02,
    // z rises if above player.z-0.75. Near+low: unchanged.
    Reset(CVector(0, 0, 0));
    cp = Place(41, 8, CVector(10, 0, 1));
    cp->m_fSize = 2.0f;
    cp->m_rotFlag = false;
    CCheckpoints::Update();
    CHECK(cp->m_nType == 7 && cp->m_rotFlag);
    CHECK_NEAR(cp->m_multiSize, 0.02f);
    CHECK_NEAR(cp->m_pos.z, 1.02f);
    Reset(CVector(0, 0, 10));
    cp = Place(41, 8, CVector(1, 0, 1));
    cp->m_fSize = 2.0f;
    cp->m_multiSize = 0.5f;
    CCheckpoints::Update();
    CHECK(cp->m_nType == 8 && cp->m_pos.z == 1.0f);

    // Other types untouched by Update.
    Reset();
    cp = Place(50, 1, CVector(10, 0, 1));
    cp->m_multiSize = 3.0f;
    CCheckpoints::Update();
    CHECK(cp->m_nType == 1 && cp->m_multiSize == 3.0f &&
          cp->m_pos.z == 1.0f);

    if (failures == 0)
        std::printf("all checkpoints tests passed\n");
    return failures ? 1 : 0;
}
