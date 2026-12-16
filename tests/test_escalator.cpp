// Host tests for CEscalator (reversed, not device-verified).
// Externals already reversed in other TUs are stubbed weak,
// out-of-line, up front so a future strong definition wins;
// globals the game defines are defined here as fakes. No
// libc/libm/std::/new/delete/vtable/typeinfo stubs; vptrs of
// fake steps are never asserted, only the deleting-dtor call
// through vtable slot 1 is observed.

#include "../source/game/Buildings/Escalator.h"

#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstring>

#undef NDEBUG
static int failures;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            failures++;                                                 \
        }                                                               \
    } while (0)
static bool Near(float a, float b) {
    return std::fabs(a - b) < 0.001f;
}

// ---- fake step objects --------------------------------------------------
// Raw CObject-sized buffers; fields touched by the bodies:
// m_transform +0x08, m_pMat +0x18, m_pRwObject +0x20,
// m_vecMoveSpeed +0x68, ObjectCreatedBy +0x1A0, test id +0x100.
struct FakeObject {
    alignas(16) char buf[0x1F8];
};
static FakeObject g_objects[64];
static CMatrix g_matrices[64];
static int g_objectCount;
static char g_rwObject[0x10];
static char g_rwParent[0x40];

static int FakeId(const void* object) {
    return *reinterpret_cast<const int*>(
        static_cast<const char*>(object) + 0x100);
}
static CMatrix*& FakeMat(void* object) {
    return *reinterpret_cast<CMatrix**>(
        static_cast<char*>(object) + 0x18);
}
static void*& FakeRwObject(void* object) {
    return *reinterpret_cast<void**>(
        static_cast<char*>(object) + 0x20);
}
static uint8& FakeCreatedBy(void* object) {
    return *reinterpret_cast<uint8*>(
        static_cast<char*>(object) + 0x1A0);
}
static CVector& FakeMoveSpeed(void* object) {
    return *reinterpret_cast<CVector*>(
        static_cast<char*>(object) + 0x68);
}

// ---- stub state ---------------------------------------------------------
static char g_seq[512];
static int g_seqLen;
static void seq(char c) {
    g_seq[g_seqLen++] = c;
    g_seq[g_seqLen] = '\0';
}
static int g_removeIds[64], g_removeCount;
static bool g_removeDeleting[64];
static int g_dtorIds[64], g_dtorCount;
static bool g_dtorDeleting[64];
static int g_addIds[64], g_addCount;
static int g_ctorModels[64], g_ctorCount, g_ctorNullCount;
static bool g_ctorCreateRw[64];
static int g_newCount;
static bool g_newReturnsNull;
static int g_normaliseCount;
static int g_matrixAssignCount;
static int g_updateRwMatrixCount;
static void* g_updateRwMatrixArg;
static int g_updateRwFrameIds[64], g_updateRwFrameCount;
static int g_removeAndAddIds[64], g_removeAndAddCount;
static void* g_registerOwner;
static void** g_registerRef;
static int g_registerCount;
// Remove() side-effect modes for the reload quirks.
static int g_removeMode; // 1 null slot, 2 shrink counts
static CEscalator* g_removeEscalator;
static int g_removeSlot;
// Ctor side effect: shrink NumBiggerStepsNeeded2 on first
// MI_ESCALATORSTEP8 creation (bound re-read probe).
static CEscalator* g_ctorShrinkEscalator;

static void fakeDeletingDtor(void* self) {
    seq('D');
    g_dtorIds[g_dtorCount] = FakeId(self);
    g_dtorDeleting[g_dtorCount] = deletingEscalator;
    g_dtorCount++;
}
static void* g_fakeVtable[2] = {
    nullptr, reinterpret_cast<void*>(&fakeDeletingDtor)};

static CObject* makeStep(int slot, int id) {
    char* buf = g_objects[slot].buf;
    std::memset(buf, 0, sizeof(g_objects[slot].buf));
    *reinterpret_cast<void**>(buf) = g_fakeVtable;
    *reinterpret_cast<int*>(buf + 0x100) = id;
    FakeMat(buf) = &g_matrices[slot];
    std::memset(&g_matrices[slot], 0, sizeof(CMatrix));
    FakeCreatedBy(buf) = 0xEE;
    return reinterpret_cast<CObject*>(buf);
}

// ---- weak stubs: already reversed externals -----------------------------
__attribute__((weak)) void stub_worldRemove(void* entity)
    asm("_ZN6CWorld6RemoveEP7CEntity");
__attribute__((weak)) void stub_worldRemove(void* entity) {
    seq('R');
    g_removeIds[g_removeCount] = FakeId(entity);
    g_removeDeleting[g_removeCount] = deletingEscalator;
    g_removeCount++;
    if (g_removeMode == 1 && g_removeEscalator)
        g_removeEscalator->pSteps[g_removeSlot] = nullptr;
    if (g_removeMode == 2 && g_removeEscalator)
        g_removeEscalator->NumNormalStepsNeeded = 1;
}

__attribute__((weak)) void stub_worldAdd(void* entity)
    asm("_ZN6CWorld3AddEP7CEntity");
__attribute__((weak)) void stub_worldAdd(void* entity) {
    seq('A');
    g_addIds[g_addCount++] = FakeId(entity);
}

__attribute__((weak)) void* stub_objectNew(std::size_t size)
    asm("_ZN7CObjectnwEm");
__attribute__((weak)) void* stub_objectNew(std::size_t size) {
    seq('N');
    CHECK(size == 0x1F8);
    if (g_newReturnsNull)
        return nullptr;
    int slot = g_objectCount++;
    std::memset(g_objects[slot].buf, 0,
                sizeof(g_objects[slot].buf));
    *reinterpret_cast<void**>(g_objects[slot].buf) = g_fakeVtable;
    *reinterpret_cast<int*>(g_objects[slot].buf + 0x100) =
        1000 + slot;
    g_newCount++;
    return g_objects[slot].buf;
}

__attribute__((weak)) void stub_objectCtor(void* self, int model,
                                           bool createRw)
    asm("_ZN7CObjectC1Eib");
__attribute__((weak)) void stub_objectCtor(void* self, int model,
                                           bool createRw) {
    seq('C');
    g_ctorModels[g_ctorCount] = model;
    g_ctorCreateRw[g_ctorCount] = createRw;
    g_ctorCount++;
    if (!self) {
        g_ctorNullCount++;
        return;
    }
    int slot = FakeId(self) - 1000;
    FakeMat(self) = &g_matrices[slot];
    std::memset(&g_matrices[slot], 0, sizeof(CMatrix));
    FakeRwObject(self) = g_rwObject;
    FakeCreatedBy(self) = 0xEE;
    if (g_ctorShrinkEscalator && model == 222) {
        g_ctorShrinkEscalator->NumBiggerStepsNeeded2 = 0;
        g_ctorShrinkEscalator = nullptr;
    }
}

__attribute__((weak)) void stub_normalise(void* self)
    asm("_ZN7CVector9NormaliseEv");
__attribute__((weak)) void stub_normalise(void* self) {
    g_normaliseCount++;
    CVector& v = *static_cast<CVector*>(self);
    float mag2 = v.x * v.x + v.y * v.y + v.z * v.z;
    if (mag2 <= 0.0f) {
        v.x = 1.0f; // original zero-length quirk
        return;
    }
    float mag = std::sqrt(mag2);
    v.x /= mag;
    v.y /= mag;
    v.z /= mag;
}

__attribute__((weak)) void stub_matrixAssign(void* self,
                                             const void* other)
    asm("_ZN7CMatrixaSERKS_");
__attribute__((weak)) void stub_matrixAssign(void* self,
                                             const void* other) {
    seq('M');
    g_matrixAssignCount++;
    if (self)
        std::memcpy(self, other, sizeof(CMatrix));
}

__attribute__((weak)) void stub_matrixUpdateRw(const void* self,
                                               void* rwMatrix)
    asm("_ZNK7CMatrix14UpdateRwMatrixEP11RwMatrixTag");
__attribute__((weak)) void stub_matrixUpdateRw(const void*,
                                               void* rwMatrix) {
    seq('W');
    g_updateRwMatrixCount++;
    g_updateRwMatrixArg = rwMatrix;
}

__attribute__((weak)) void stub_transformUpdateRw(const void*,
                                                  void*)
    asm("_ZNK16CSimpleTransform14UpdateRwMatrixEP11RwMatrixTag");
__attribute__((weak)) void stub_transformUpdateRw(const void*,
                                                  void*) {
    seq('w');
}

__attribute__((weak)) void stub_updateRwFrame(void* self)
    asm("_ZN7CEntity13UpdateRwFrameEv");
__attribute__((weak)) void stub_updateRwFrame(void* self) {
    seq('F');
    g_updateRwFrameIds[g_updateRwFrameCount++] = FakeId(self);
}

__attribute__((weak)) void stub_removeAndAdd(void* self)
    asm("_ZN9CPhysical12RemoveAndAddEv");
__attribute__((weak)) void stub_removeAndAdd(void* self) {
    seq('P');
    g_removeAndAddIds[g_removeAndAddCount++] = FakeId(self);
}

__attribute__((weak)) void stub_registerReference(void* self,
                                                  void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void stub_registerReference(void* self,
                                                  void** ref) {
    g_registerOwner = self;
    g_registerRef = ref;
    g_registerCount++;
}

// CMatrix dtor (reversed in Maths/Matrix.cpp): weak inert so
// CEscalator destruction links host-side.
__attribute__((weak)) void stub_matrixDtor(void*)
    asm("_ZN7CMatrixD1Ev");
__attribute__((weak)) void stub_matrixDtor(void*) {}
__attribute__((weak)) void stub_matrixDtor2(void*)
    asm("_ZN7CMatrixD2Ev");
__attribute__((weak)) void stub_matrixDtor2(void*) {}

// ---- globals the game defines -------------------------------------------
bool deletingEscalator;
alignas(16) char g_camera[0xDB0] asm("TheCamera");
float g_timeStep asm("_ZN6CTimer12ms_fTimeStepE");
void* g_objectPool asm("_ZN6CPools14ms_pObjectPoolE");
void* g_modelInfoPtrs[20000]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
uint16 g_miStep asm("MI_ESCALATORSTEP");
uint16 g_miStep8 asm("MI_ESCALATORSTEP8");

// Fake object pool: m_aFlags +0x08, m_nSize +0x10.
static char g_pool[0x20];
static uint8 g_poolFlags[256];
static void setPool(int size, int freeSlots) {
    std::memset(g_pool, 0, sizeof(g_pool));
    std::memset(g_poolFlags, 0, sizeof(g_poolFlags));
    for (int i = 0; i < freeSlots; i++)
        g_poolFlags[i] = 0x80; // bit 7 = free
    *reinterpret_cast<uint8**>(g_pool + 0x08) = g_poolFlags;
    *reinterpret_cast<int*>(g_pool + 0x10) = size;
    g_objectPool = g_pool;
}
static void setCamera(float x, float y, float z) {
    std::memset(g_camera, 0, sizeof(g_camera));
    CVector* translate =
        reinterpret_cast<CVector*>(g_camera + 0x08);
    *translate = CVector(x, y, z);
    // m_pMat (+0x18) stays null: transform path.
}

static void resetState() {
    g_seqLen = 0;
    g_seq[0] = '\0';
    g_removeCount = g_dtorCount = g_addCount = 0;
    g_ctorCount = g_ctorNullCount = g_newCount = 0;
    g_objectCount = 0;
    g_newReturnsNull = false;
    g_normaliseCount = 0;
    g_matrixAssignCount = 0;
    g_updateRwMatrixCount = 0;
    g_updateRwMatrixArg = nullptr;
    g_updateRwFrameCount = g_removeAndAddCount = 0;
    g_registerOwner = nullptr;
    g_registerRef = nullptr;
    g_registerCount = 0;
    g_removeMode = 0;
    g_removeEscalator = nullptr;
    g_ctorShrinkEscalator = nullptr;
    deletingEscalator = false;
    g_timeStep = 0.0f;
    g_miStep = 111;
    g_miStep8 = 222;
    std::memset(g_rwObject, 0, sizeof(g_rwObject));
    std::memset(g_rwParent, 0, sizeof(g_rwParent));
    *reinterpret_cast<void**>(g_rwObject + 0x08) = g_rwParent;
    setCamera(0, 0, 0);
    setPool(256, 256);
}

// Straight escalator along +x: P1(-4,0,0) P2(0,0,0)
// P3(4,0,0) P4(8,0,0), centre (2,0,0), size 5.
static void setupStraight(CEscalator& esc, int normal,
                          int bigger1, int bigger2) {
    esc = CEscalator();
    esc.bUsed = true;
    esc.bActive = false; // ctor leaves the rest stale
    esc.bGoingDown = false;
    esc.StepShift = 0.0f;
    esc.FractionPoint2 = esc.FractionPoint3 = 0.0f;
    esc.Point1 = CVector(-4, 0, 0);
    esc.Point2 = CVector(0, 0, 0);
    esc.Point3 = CVector(4, 0, 0);
    esc.Point4 = CVector(8, 0, 0);
    esc.SpriteCenter = CVector(2, 0, 0);
    esc.SpriteSize = 5.0f;
    esc.NumNormalStepsNeeded = normal;
    esc.NumBiggerStepsNeeded1 = bigger1;
    esc.NumBiggerStepsNeeded2 = bigger2;
}

int main() {
    CHECK(sizeof(CEscalator) == 0x208);
    CHECK(offsetof(CEscalator, StepMatrix) == 0x30);
    CHECK(offsetof(CEscalator, bGoingDown) == 0x82);
    CHECK(offsetof(CEscalator, SpriteCenter) == 0x98);
    CHECK(offsetof(CEscalator, pOwnerEntity) == 0xB0);

    // ---- SwitchOff ------------------------------------------
    {
        resetState();
        CEscalator esc;
        setupStraight(esc, 2, 1, 1); // bound 4
        esc.bActive = false;
        esc.pSteps[0] = makeStep(0, 10);
        esc.SwitchOff(); // inactive: no-op
        CHECK(g_removeCount == 0 && esc.pSteps[0] != nullptr);

        esc.bActive = true;
        esc.pSteps[1] = nullptr;
        esc.pSteps[2] = makeStep(2, 12);
        esc.pSteps[3] = makeStep(3, 13);
        esc.pSteps[4] = makeStep(4, 14); // past bound: kept
        esc.SwitchOff();
        CHECK(g_removeCount == 3 && g_dtorCount == 3);
        CHECK(g_removeIds[0] == 10 && g_removeIds[1] == 12 &&
              g_removeIds[2] == 13);
        for (int i = 0; i < 3; i++) {
            CHECK(g_removeDeleting[i] == false);
            CHECK(g_dtorDeleting[i] == true);
        }
        CHECK(deletingEscalator == false);
        CHECK(esc.bActive == false);
        CHECK(esc.bUsed == true); // not cleared here
        CHECK(esc.pSteps[0] == nullptr &&
              esc.pSteps[2] == nullptr &&
              esc.pSteps[3] == nullptr);
        CHECK(esc.pSteps[4] != nullptr);
    }
    {
        // Remove nulling the slot suppresses the destructor.
        resetState();
        CEscalator esc;
        setupStraight(esc, 1, 0, 0);
        esc.bActive = true;
        esc.pSteps[0] = makeStep(0, 20);
        g_removeMode = 1;
        g_removeEscalator = &esc;
        g_removeSlot = 0;
        esc.SwitchOff();
        CHECK(g_removeCount == 1 && g_dtorCount == 0);
        CHECK(esc.pSteps[0] == nullptr && esc.bActive == false);
    }
    {
        // Counts re-read after each delete: shrinking stops
        // the loop early.
        resetState();
        CEscalator esc;
        setupStraight(esc, 3, 0, 0);
        esc.bActive = true;
        esc.pSteps[0] = makeStep(0, 30);
        esc.pSteps[1] = makeStep(1, 31);
        esc.pSteps[2] = makeStep(2, 32);
        g_removeMode = 2;
        g_removeEscalator = &esc;
        esc.SwitchOff();
        CHECK(g_removeCount == 1);
        CHECK(esc.pSteps[1] != nullptr &&
              esc.pSteps[2] != nullptr);
    }

    // ---- AddThisOne -----------------------------------------
    {
        resetState();
        // Fake model info: m_pColModel at +0x30, box max z
        // (m_vecMax.z) at col +0x14.
        static char modelBuf[0x48];
        static char colBuf[0x38];
        std::memset(modelBuf, 0, sizeof(modelBuf));
        std::memset(colBuf, 0, sizeof(colBuf));
        *reinterpret_cast<void**>(modelBuf + 0x30) = colBuf;
        *reinterpret_cast<float*>(colBuf + 0x14) = 1.5f;
        g_modelInfoPtrs[111] = modelBuf;

        CEscalator esc;
        esc.bActive = true; // stale: must survive
        esc.FractionPoint2 = 7.0f;
        esc.FractionPoint3 = 8.0f;
        esc.StepShift = 9.0f;
        esc.pSteps[0] = makeStep(0, 40);
        esc.StepMatrix.pad1 = 101.0f;
        esc.StepMatrix.pad2 = 102.0f;
        esc.StepMatrix.pad3 = 103.0f;
        esc.StepMatrix.pad4 = 104.0f;
        esc.StepMatrix.m_owner = 105;
        CEntity* owner =
            reinterpret_cast<CEntity*>(g_objects[1].buf);
        esc.AddThisOne(CVector(0, 0, 10), CVector(6.4f, 0, 10),
                       CVector(6.4f, 0.8f, 10),
                       CVector(9.6f, 0.8f, 10), true, owner);
        CHECK(esc.bUsed == true && esc.bGoingDown == true);
        CHECK(esc.bActive == true); // untouched (quirk)
        CHECK(Near(esc.Point1.z, 8.5f) &&
              Near(esc.Point4.z, 8.5f));
        // len12 6.4/3.2=2 -> +1 = 3; len23 0.8/0.4+1 = 3;
        // len34 3.2/3.2=1 -> +1 = 2.
        CHECK(esc.NumNormalStepsNeeded == 3);
        CHECK(esc.NumBiggerStepsNeeded1 == 3);
        CHECK(esc.NumBiggerStepsNeeded2 == 2);
        // Direction P1-P2 = (-1,0): xx=0 yx=1 xy=-1 yy=0.
        CHECK(Near(esc.StepMatrix.xx, 0.0f) &&
              Near(esc.StepMatrix.yx, 1.0f) &&
              Near(esc.StepMatrix.xy, -1.0f) &&
              Near(esc.StepMatrix.yy, 0.0f) &&
              Near(esc.StepMatrix.zz, 1.0f) &&
              Near(esc.StepMatrix.tx, 0.0f));
        CHECK(esc.StepMatrix.pad1 == 101.0f &&
              esc.StepMatrix.pad4 == 104.0f &&
              esc.StepMatrix.m_owner == 105); // stale (quirk)
        CHECK(Near(esc.SpriteCenter.x, 4.8f) &&
              Near(esc.SpriteCenter.y, 0.4f) &&
              Near(esc.SpriteCenter.z, 8.5f));
        CHECK(Near(esc.SpriteSize,
                   std::sqrt(4.8f * 4.8f + 0.4f * 0.4f)));
        CHECK(esc.FractionPoint2 == 7.0f &&
              esc.StepShift == 9.0f &&
              esc.pSteps[0] != nullptr); // untouched
        CHECK(esc.pOwnerEntity == owner);
        CHECK(g_registerCount == 1 &&
              g_registerOwner == owner &&
              g_registerRef ==
                  reinterpret_cast<void**>(&esc.pOwnerEntity));
    }

    // ---- Update: activation gates ---------------------------
    {
        resetState();
        CEscalator esc;
        setupStraight(esc, 2, 1, 1);
        setCamera(100, 0, 0); // far: pool never consulted
        g_objectPool = nullptr;
        esc.Update();
        CHECK(esc.bActive == false && g_ctorCount == 0);

        // Hysteresis band (size+20 < dist <= size+23):
        // inactive stays inactive.
        resetState();
        setupStraight(esc, 2, 1, 1);
        setCamera(2 + 26, 0, 0); // dist 26, size 5
        esc.Update();
        CHECK(esc.bActive == false && g_ctorCount == 0);

        // Near but pool free slots == total + 10: no create.
        resetState();
        setupStraight(esc, 2, 1, 1); // total 4
        setCamera(2, 0, 0);
        setPool(64, 14);
        esc.Update();
        CHECK(esc.bActive == false && g_ctorCount == 0);

        // One more free slot: activates (zero steps here).
        resetState();
        setupStraight(esc, 0, 0, 0);
        setCamera(2, 0, 0);
        setPool(64, 11);
        esc.Update();
        CHECK(esc.bActive == true && g_ctorCount == 0);
    }

    // ---- Update: creation + placement -----------------------
    {
        resetState();
        CEscalator esc;
        setupStraight(esc, 2, 1, 1);
        esc.StepMatrix.xx = 42.0f; // copied to steps
        g_matrixAssignCount = 0; // setupStraight copy-assign
        setCamera(2, 0, 0);
        esc.Update();
        CHECK(esc.bActive == true);
        CHECK(esc.StepShift == 0.0f);
        CHECK(g_ctorCount == 4);
        CHECK(g_ctorModels[0] == 111 && g_ctorModels[1] == 111 &&
              g_ctorModels[2] == 222 && g_ctorModels[3] == 222);
        for (int i = 0; i < 4; i++)
            CHECK(g_ctorCreateRw[i] == true);
        CHECK(g_addCount == 4);
        for (int i = 0; i < 4; i++) {
            CHECK(esc.pSteps[i] != nullptr);
            CHECK(FakeCreatedBy(esc.pSteps[i]) == 5);
            CHECK(FakeMat(esc.pSteps[i])->xx == 42.0f);
            CHECK(Near(FakeMoveSpeed(esc.pSteps[i]).x, 0.016f));
        }
        // Normal: 3.6, 3.2; bigger1: -2.4; bigger2: 5.6.
        CHECK(Near(FakeMat(esc.pSteps[0])->tx, 3.6f));
        CHECK(Near(FakeMat(esc.pSteps[1])->tx, 3.2f));
        CHECK(Near(FakeMat(esc.pSteps[2])->tx, -2.4f));
        CHECK(Near(FakeMat(esc.pSteps[3])->tx, 5.6f));
        CHECK(g_normaliseCount == 4);
        CHECK(g_matrixAssignCount == 4);
        CHECK(g_updateRwMatrixCount == 4);
        CHECK(g_updateRwMatrixArg == g_rwParent + 0x20);
        CHECK(g_updateRwFrameCount == 4 &&
              g_removeAndAddCount == 4);
    }
    {
        // Null allocation: ctor still runs on null, slot
        // stays null, no Add, placement skips it.
        resetState();
        CEscalator esc;
        setupStraight(esc, 1, 0, 0);
        setCamera(2, 0, 0);
        g_newReturnsNull = true;
        esc.Update();
        CHECK(esc.bActive == true);
        CHECK(g_ctorCount == 1 && g_ctorNullCount == 1);
        CHECK(esc.pSteps[0] == nullptr && g_addCount == 0);
        CHECK(g_normaliseCount == 1); // before null check
    }
    {
        // Bigger-loop bound re-read: ctor shrinking
        // NumBiggerStepsNeeded2 stops creation early.
        resetState();
        CEscalator esc;
        setupStraight(esc, 0, 1, 2);
        setCamera(2, 0, 0);
        g_ctorShrinkEscalator = &esc;
        esc.Update();
        CHECK(g_ctorCount == 1); // only the first bigger step
        CHECK(esc.NumBiggerStepsNeeded2 == 0);
    }

    // ---- Update: active movement ----------------------------
    {
        // Going down wrap: 0.1 - 0.3 = -0.2, +1 -> 0.8.
        resetState();
        CEscalator esc;
        setupStraight(esc, 1, 0, 0);
        esc.bActive = true;
        esc.bGoingDown = true;
        esc.StepShift = 0.1f;
        g_timeStep = 7.5f; // delta 0.3
        esc.pSteps[0] = makeStep(0, 50);
        FakeRwObject(esc.pSteps[0]) = g_rwObject;
        setCamera(2, 0, 0);
        esc.Update();
        CHECK(Near(esc.StepShift, 0.8f));
        CHECK(Near(FakeMoveSpeed(esc.pSteps[0]).x, -0.016f));
        // along (0 - 0.8) * 0.4 + 0.4 = 0.08; pos 4 - 0.08.
        CHECK(Near(FakeMat(esc.pSteps[0])->tx, 3.92f));
        CHECK(esc.bActive == true);
    }
    {
        // Going up wrap: 0.9 + 0.3 = 1.2 -> 0.2. Null slot
        // still Normalises.
        resetState();
        CEscalator esc;
        setupStraight(esc, 2, 0, 0);
        esc.bActive = true;
        esc.StepShift = 0.9f;
        g_timeStep = 7.5f;
        esc.pSteps[0] = nullptr;
        esc.pSteps[1] = makeStep(1, 51);
        setCamera(2, 0, 0);
        esc.Update();
        CHECK(Near(esc.StepShift, 0.2f));
        CHECK(g_normaliseCount == 2);
        CHECK(g_updateRwFrameCount == 1);
        // along (1 - 0.2) * 0.4 + 0.4 = 0.72; pos 4 - 0.72.
        CHECK(Near(FakeMat(esc.pSteps[1])->tx, 3.28f));
    }
    {
        // Hysteresis band: active stays active; beyond
        // size + 23 it moves once, then switches off.
        resetState();
        CEscalator esc;
        setupStraight(esc, 1, 0, 0);
        esc.bActive = true;
        esc.pSteps[0] = makeStep(0, 60);
        setCamera(2 + 26, 0, 0); // dist 26 <= 5 + 23
        esc.Update();
        CHECK(esc.bActive == true && g_removeCount == 0);
        CHECK(g_updateRwFrameCount == 1);

        setCamera(100, 0, 0);
        esc.Update();
        CHECK(g_updateRwFrameCount == 2); // moved first
        CHECK(esc.bActive == false);
        CHECK(g_removeCount == 1 && g_dtorCount == 1);
        CHECK(esc.pSteps[0] == nullptr);
    }
    {
        // NaN sprite centre: inactive activates (b.ge) and
        // immediately switches off in the tail check (b.le).
        resetState();
        CEscalator esc;
        setupStraight(esc, 0, 0, 0);
        esc.SpriteCenter.x = std::nan("");
        setCamera(2, 0, 0);
        esc.Update();
        CHECK(esc.bActive == false);
    }

    if (failures == 0)
        std::printf("test_escalator: all checks passed\n");
    return failures ? 1 : 0;
}
