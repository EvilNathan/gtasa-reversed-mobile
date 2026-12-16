// Host tests for WaterCreature_c (Vehicles/WaterCreature.cpp).
// No device, no game process. CHECK is used instead of assert so
// the tests still bite under -DNDEBUG.
#undef NDEBUG
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "../source/game/Core/Entity.h"    // CPlaceable/CMatrix layout
#include "../source/game/Core/General.h"   // CGeneral (weak stub)
#include "../source/game/Core/WaterLevel.h" // CWaterLevel (weak stub)
#include "../source/game/Vehicles/WaterCreature.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)
static bool Near(float a, float b, float eps = 1e-4f) {
    return std::fabs(a - b) <= eps;
}

// ---- strong stubs: unmapped base / free function ----
// ListItem_c ctor/dtor (weak inert stubs exist in
// collision_stubs.cpp, so these are strong). Bodies match the
// originals (ctor zeroes links 0x43D7B8, dtor empty 0x43D7C0).
ListItem_c::ListItem_c() : m_prev(nullptr), m_next(nullptr) {}
ListItem_c::~ListItem_c() {}

alignas(16) static char playerBuf[0x100];
void* StubFindPlayerPed(int32) asm("_Z13FindPlayerPedi");
void* StubFindPlayerPed(int32) { return playerBuf; }
static void SetPlayerPos(float x, float y, float z) {
    std::memset(playerBuf, 0, sizeof(playerBuf));
    *reinterpret_cast<float*>(playerBuf + 0x08) = x;
    *reinterpret_cast<float*>(playerBuf + 0x0C) = y;
    *reinterpret_cast<float*>(playerBuf + 0x10) = z;
    // m_pMat at 0x18 stays nullptr.
}

// ---- weak stubs: already-reversed symbols ----
// List_c AddItem/RemoveItem with the original semantics
// (prepend / unlink, return old count).
__attribute__((weak)) int32 List_c::AddItem(ListItem_c* item) {
    const int32 old = m_numItems;
    item->m_prev = nullptr;
    item->m_next = m_head;
    if (m_head)
        m_head->m_prev = item;
    else
        m_tail = item;
    m_head = item;
    ++m_numItems;
    return old;
}
__attribute__((weak)) int32 List_c::RemoveItem(ListItem_c* item) {
    const int32 old = m_numItems;
    if (item->m_prev)
        item->m_prev->m_next = item->m_next;
    else
        m_head = item->m_next;
    if (item->m_next)
        item->m_next->m_prev = item->m_prev;
    else
        m_tail = item->m_prev;
    --m_numItems;
    return old;
}

static int tryExitCalls = 0;
static WaterCreature_c* lastTryExit = nullptr;
__attribute__((weak)) void
WaterCreatureManager_c::TryToExitGroup(WaterCreature_c* creature) {
    ++tryExitCalls;
    lastTryExit = creature;
}

// Info table (weak: the real one is in WaterCreatureManager.cpp).
// turnFreq is 0 so random turns never fire; collCheckDist is 0
// except id 1, so collision is opt-in per test.
static uint16 modelIndices[7] = {101, 102, 103, 104, 105, 106, 107};
__attribute__((weak)) WaterCreatureInfo_t
    WaterCreatureManager_c::ms_waterCreatureInfos[7] = {
        {&modelIndices[0], 1, 20, 4.0f, 10.0f, 0.5f, 3.0f, 1.0f,
         3.5f, 0.1f, 0.0f, 0.0f},
        {&modelIndices[1], 1, 20, 4.0f, 10.0f, 0.5f, 3.0f, 1.0f,
         3.5f, 0.1f, 0.0f, 8.0f},
        {&modelIndices[2], 1, 2, 6.0f, 20.0f, 3.0f, 6.0f, 2.0f,
         5.0f, 0.07f, 0.0f, 12.0f},
        {&modelIndices[3], 10, 25, 0.0f, 20.0f, 0.5f, 5.0f, 0.0f,
         0.0f, 0.0f, 0.0f, 0.0f},
        {&modelIndices[4], 10, 25, 0.0f, 20.0f, 0.5f, 5.0f, 0.0f,
         0.0f, 0.0f, 0.0f, 0.0f},
        {&modelIndices[5], 1, 2, 6.0f, 20.0f, 3.0f, 6.0f, 2.0f,
         5.0f, 0.07f, 0.0f, 12.0f},
        {&modelIndices[6], 1, 1, 8.0f, 30.0f, 8.0f, 10.0f, 4.0f,
         7.0f, 0.05f, 0.0f, 20.0f},
    };

// Globals reached by the TU under test.
__attribute__((weak)) alignas(16) char stubGWaterCreatureMan[0x2438]
    asm("g_waterCreatureMan");
__attribute__((weak)) alignas(16) char stubTheCamera[0x200]
    asm("TheCamera");
__attribute__((weak)) uint16 stubNoTempObjects
    asm("_ZN7CObject14nNoTempObjectsE");
__attribute__((weak)) int32 stubCurrArea asm("_ZN5CGame8currAreaE");
alignas(16) static char poolBuf[0x20];
__attribute__((weak)) void* stubObjectPool
    asm("_ZN6CPools14ms_pObjectPoolE");

static List_c& GlobalList() {
    return *reinterpret_cast<List_c*>(stubGWaterCreatureMan + 0x2418);
}
static List_c& GlobalPool() {
    return *reinterpret_cast<List_c*>(stubGWaterCreatureMan + 0x2400);
}
static void SetCameraPos(float x, float y, float z) {
    std::memset(stubTheCamera, 0, sizeof(stubTheCamera));
    *reinterpret_cast<float*>(stubTheCamera + 0x08) = x;
    *reinterpret_cast<float*>(stubTheCamera + 0x0C) = y;
    *reinterpret_cast<float*>(stubTheCamera + 0x10) = z;
}

// Fake CObject buffers (0x1F8, original offsets).
alignas(16) static char fakeObjs[64][0x1F8];
alignas(16) static char fakeMats[64][sizeof(CMatrix)];
alignas(16) static char fakeRw[64][0x40];
alignas(16) static char fakeFrames[64][0x60];
static int fakeNext = 0;
static bool fakeUseMatrix = false;
static bool fakeUseRw = false;
static bool allocFail = false;
static int allocCalls = 0;
static std::size_t lastAllocSize = 0;
static int poolFlagDuringAlloc = -1;
static int objectCtorCalls = 0;
static int32 lastCtorModel = -1;
static bool lastCtorCreateRw = true;
static bool ctorSawNull = false;
static int deleteCalls = 0;
static void* lastDeleted = nullptr;
static int setIsStaticCalls = 0;
static bool lastSetIsStatic = false;

static void FakeDeletingDtor(void* obj) {
    ++deleteCalls;
    lastDeleted = obj;
}
static void FakeSetIsStatic(void*, bool value) {
    ++setIsStaticCalls;
    lastSetIsStatic = value;
}
static void* fakeVtable[8] = {
    nullptr, reinterpret_cast<void*>(&FakeDeletingDtor), nullptr,
    nullptr, nullptr, reinterpret_cast<void*>(&FakeSetIsStatic),
    nullptr, nullptr};

static char* InitFake(char* obj, int idx) {
    std::memset(obj, 0, 0x1F8);
    *reinterpret_cast<void**>(obj) = fakeVtable;
    // Preset flags Init must clear/preserve around.
    *reinterpret_cast<uint32*>(obj + 0x28) =
        (1u << 0) | (1u << 2); // bUsesCollision | bIsStatic
    *reinterpret_cast<uint32*>(obj + 0x64) =
        (1u << 1) | (1u << 5); // bDoGravity | bDoorPhysics
    if (fakeUseMatrix) {
        std::memset(fakeMats[idx], 0, sizeof(CMatrix));
        CMatrix* mat = reinterpret_cast<CMatrix*>(fakeMats[idx]);
        mat->xx = 1.0f;
        mat->yy = 1.0f;
        mat->zz = 1.0f;
        *reinterpret_cast<CMatrix**>(obj + 0x18) = mat;
    }
    if (fakeUseRw) {
        std::memset(fakeRw[idx], 0, sizeof(fakeRw[idx]));
        std::memset(fakeFrames[idx], 0, sizeof(fakeFrames[idx]));
        *reinterpret_cast<void**>(fakeRw[idx] + 0x08) =
            fakeFrames[idx];
        *reinterpret_cast<void**>(obj + 0x20) = fakeRw[idx];
    }
    return obj;
}
static char* NewFakeRaw() {
    const int idx = fakeNext++;
    return InitFake(fakeObjs[idx], idx);
}

__attribute__((weak)) void* StubObjectNew(std::size_t size)
    asm("_ZN7CObjectnwEm");
__attribute__((weak)) void* StubObjectNew(std::size_t size) {
    ++allocCalls;
    lastAllocSize = size;
    poolFlagDuringAlloc =
        static_cast<uint8>(poolBuf[0x19]);
    if (allocFail)
        return nullptr;
    return NewFakeRaw();
}
__attribute__((weak)) void StubObjectCtor(void* obj, int32 model,
                                          bool createRw)
    asm("_ZN7CObjectC1Eib");
__attribute__((weak)) void StubObjectCtor(void* obj, int32 model,
                                          bool createRw) {
    ++objectCtorCalls;
    lastCtorModel = model;
    lastCtorCreateRw = createRw;
    if (!obj)
        ctorSawNull = true;
    // Buffer already initialised by StubObjectNew.
}

static int worldAddCalls = 0;
static int worldRemoveCalls = 0;
static void* lastWorldAdded = nullptr;
static void* lastWorldRemoved = nullptr;
__attribute__((weak)) void StubWorldAdd(void* entity)
    asm("_ZN6CWorld3AddEP7CEntity");
__attribute__((weak)) void StubWorldAdd(void* entity) {
    ++worldAddCalls;
    lastWorldAdded = entity;
}
__attribute__((weak)) void StubWorldRemove(void* entity)
    asm("_ZN6CWorld6RemoveEP7CEntity");
__attribute__((weak)) void StubWorldRemove(void* entity) {
    ++worldRemoveCalls;
    lastWorldRemoved = entity;
}

static bool losHit = false;
static int losCalls = 0;
static CVector losStart, losEnd;
static bool losBools[8] = {};
static float losNormalX = 1.0f, losNormalY = 0.0f;
__attribute__((weak)) bool StubProcessLineOfSight(
    const CVector& start, const CVector& end, void* colPoint,
    void*& entity, bool b0, bool b1, bool b2, bool b3, bool b4,
    bool b5, bool b6, bool b7)
    asm("_ZN6CWorld18ProcessLineOfSightERK7CVectorS2_R9CColPointRP7CEntitybbbbbbbb");
__attribute__((weak)) bool StubProcessLineOfSight(
    const CVector& start, const CVector& end, void* colPoint,
    void*& entity, bool b0, bool b1, bool b2, bool b3, bool b4,
    bool b5, bool b6, bool b7) {
    ++losCalls;
    losStart = start;
    losEnd = end;
    losBools[0] = b0; losBools[1] = b1; losBools[2] = b2;
    losBools[3] = b3; losBools[4] = b4; losBools[5] = b5;
    losBools[6] = b6; losBools[7] = b7;
    entity = nullptr;
    float* normal =
        reinterpret_cast<float*>(static_cast<char*>(colPoint) + 0x10);
    normal[0] = losNormalX;
    normal[1] = losNormalY;
    normal[2] = 0.0f;
    return losHit;
}

static int updateRwFrameCalls = 0;
__attribute__((weak)) void StubUpdateRwFrame(void*)
    asm("_ZN7CEntity13UpdateRwFrameEv");
__attribute__((weak)) void StubUpdateRwFrame(void*) {
    ++updateRwFrameCalls;
}

__attribute__((weak)) void CMatrix::SetRotateZOnly(float angle) {
    const float c = std::cos(angle), s = std::sin(angle);
    xx = c;  yx = s;  zx = 0.0f;
    xy = -s; yy = c;  zy = 0.0f;
    xz = 0.0f; yz = 0.0f; zz = 1.0f;
}
static int matrixRwCalls = 0;
static int transformRwCalls = 0;
__attribute__((weak)) void
CMatrix::UpdateRwMatrix(RwMatrixTag*) const {
    ++matrixRwCalls;
}
__attribute__((weak)) void
CSimpleTransform::UpdateRwMatrix(RwMatrixTag*) const {
    ++transformRwCalls;
}

__attribute__((weak)) float CVector::NormaliseAndMag() {
    const float magSq = y * y + x * x + z * z;
    if (magSq <= 0.0f) {
        x = 1.0f;
        return 1.0f;
    }
    const float invMag = 1.0f / std::sqrt(magSq);
    x *= invMag;
    y *= invMag;
    z *= invMag;
    return 1.0f / invMag;
}

__attribute__((weak)) float
CGeneral::GetRadianAngleBetweenPoints(float x1, float y1, float x2,
                                      float y2) {
    const float dx = x2 - x1, dy = y2 - y1;
    const float dySafe = dy == 0.0f ? 0.0001f : dy;
    const float a = std::atan(dx / dySafe);
    if (dx > 0.0f)
        return dySafe > 0.0f ? 3.1415927f - a : -a;
    return dySafe > 0.0f ? -3.1415927f - a : -a;
}
__attribute__((weak)) float CGeneral::LimitRadianAngle(float angle) {
    angle = std::fmax(angle, -25.0f);
    angle = std::fmin(angle, 25.0f);
    while (angle >= 3.1415927f)
        angle += -6.2831855f;
    while (angle < -3.1415927f)
        angle += 6.2831855f;
    return angle;
}

static bool waterLevelOk = true;
static float stubWaterLevel = -2.0f;
static int waterLevelCalls = 0;
__attribute__((weak)) bool CWaterLevel::GetWaterLevel(
    float, float, float, float* pfLevel, bool touchingWater,
    CVector* pNormal) {
    ++waterLevelCalls;
    CHECK(touchingWater);
    CHECK(pNormal == nullptr);
    if (!waterLevelOk)
        return false;
    *pfLevel = stubWaterLevel;
    return true;
}

// Creature fixture: raw buffer + the out-of-line ctor symbol, so
// the defaulted inline ctor in WaterCreatureManager.h (which
// zeroes m_offsetPos) is not what runs.
void CreatureCtor(WaterCreature_c*) asm("_ZN15WaterCreature_cC2Ev");
void CreatureCtorC1(WaterCreature_c*) asm("_ZN15WaterCreature_cC1Ev");
void CreatureDtor(WaterCreature_c*) asm("_ZN15WaterCreature_cD2Ev");
struct Fixture {
    alignas(16) char buf[sizeof(WaterCreature_c)];
    WaterCreature_c* c;
    Fixture() : c(reinterpret_cast<WaterCreature_c*>(buf)) {
        std::memset(buf, 0, sizeof(buf));
        CreatureCtor(c);
    }
    ~Fixture() { CreatureDtor(c); }
};

static float ObjX(const void* o) {
    const char* p = static_cast<const char*>(o);
    const CMatrix* mat = *reinterpret_cast<CMatrix* const*>(p + 0x18);
    return mat ? mat->tx : *reinterpret_cast<const float*>(p + 0x08);
}
static float ObjY(const void* o) {
    const char* p = static_cast<const char*>(o);
    const CMatrix* mat = *reinterpret_cast<CMatrix* const*>(p + 0x18);
    return mat ? mat->ty : *reinterpret_cast<const float*>(p + 0x0C);
}
static float ObjZ(const void* o) {
    const char* p = static_cast<const char*>(o);
    const CMatrix* mat = *reinterpret_cast<CMatrix* const*>(p + 0x18);
    return mat ? mat->tz : *reinterpret_cast<const float*>(p + 0x10);
}
static float ObjHeading(const void* o) {
    const char* p = static_cast<const char*>(o);
    const CMatrix* mat = *reinterpret_cast<CMatrix* const*>(p + 0x18);
    return mat ? std::atan2(-mat->xy, mat->yy)
               : *reinterpret_cast<const float*>(p + 0x14);
}
static void SetObjPos(void* o, float x, float y, float z) {
    char* p = static_cast<char*>(o);
    CMatrix* mat = *reinterpret_cast<CMatrix**>(p + 0x18);
    if (mat) {
        mat->tx = x; mat->ty = y; mat->tz = z;
    } else {
        *reinterpret_cast<float*>(p + 0x08) = x;
        *reinterpret_cast<float*>(p + 0x0C) = y;
        *reinterpret_cast<float*>(p + 0x10) = z;
    }
}
static void SetObjHeading(void* o, float heading) {
    char* p = static_cast<char*>(o);
    CMatrix* mat = *reinterpret_cast<CMatrix**>(p + 0x18);
    if (mat) {
        mat->xy = -std::sin(heading);
        mat->yy = std::cos(heading);
        mat->zy = 0.0f;
    } else {
        *reinterpret_cast<float*>(p + 0x14) = heading;
    }
}
static CObject* MakeFake(float x, float y, float z, float heading) {
    char* obj = NewFakeRaw();
    SetObjPos(obj, x, y, z);
    SetObjHeading(obj, heading);
    return reinterpret_cast<CObject*>(obj);
}

static void Reset() {
    std::memset(stubGWaterCreatureMan, 0, sizeof(stubGWaterCreatureMan));
    SetCameraPos(0.0f, 0.0f, 0.0f);
    SetPlayerPos(1000.0f, 1000.0f, 0.0f);
    std::memset(poolBuf, 0, sizeof(poolBuf));
    stubObjectPool = poolBuf;
    stubNoTempObjects = 0;
    stubCurrArea = 7;
    fakeUseMatrix = false;
    fakeUseRw = false;
    allocFail = false;
    allocCalls = 0;
    objectCtorCalls = 0;
    ctorSawNull = false;
    deleteCalls = 0;
    setIsStaticCalls = 0;
    worldAddCalls = 0;
    worldRemoveCalls = 0;
    losCalls = 0;
    losHit = false;
    updateRwFrameCalls = 0;
    matrixRwCalls = 0;
    transformRwCalls = 0;
    tryExitCalls = 0;
    lastTryExit = nullptr;
    waterLevelOk = true;
    stubWaterLevel = -2.0f;
    waterLevelCalls = 0;
    std::srand(12345);
}

// Find a seed whose first RandRoll(100) satisfies pred, so the
// collision-roll branches are exercised deterministically.
static unsigned SeedForRoll(bool wantBelow10) {
    for (unsigned seed = 1; seed < 100000; ++seed) {
        std::srand(seed);
        const int roll = static_cast<int>(
            (std::rand() & 0xFFFF) * (1.0f / 65536.0f) * 100.0f);
        if ((roll < 10) == wantBelow10)
            return seed;
    }
    return 1;
}

int main() {
    // Ctor/dtor: links + m_pObject only; the rest is untouched.
    {
        alignas(16) char buf[sizeof(WaterCreature_c)];
        std::memset(buf, 0xAB, sizeof(buf));
        WaterCreature_c* c =
            reinterpret_cast<WaterCreature_c*>(buf);
        CreatureCtor(c);
        CHECK(c->m_prev == nullptr && c->m_next == nullptr);
        CHECK(c->m_pObject == nullptr);
        // Quirk: m_offsetPos / m_id keep the poison bytes.
        CHECK(static_cast<uint8>(buf[0x30]) == 0xAB);
        CHECK(c->m_id == 0xAB);
        c->m_prev = reinterpret_cast<ListItem_c*>(buf);
        CreatureDtor(c);
        CHECK(c->m_prev == reinterpret_cast<ListItem_c*>(buf));
        // C1 alias reaches the same body.
        std::memset(buf, 0xAB, sizeof(buf));
        CreatureCtorC1(c);
        CHECK(c->m_pObject == nullptr && c->m_next == nullptr);
    }

    // Init, leaderless success with exact rand sequence.
    {
        Reset();
        Fixture f;
        CVector pos(10.0f, 20.0f, 0.0f);
        std::srand(42);
        CHECK(f.c->Init(0, &pos, nullptr, 0.0f, 10.0f) == 1);
        std::srand(42);
        const float scale = 1.0f / 2147483648.0f;
        const float expectZ =
            (-4.0f - -8.0f) * (std::rand() * scale) + -8.0f;
        const float expectHeading =
            std::rand() * scale * 6.2831855f - 3.1415927f;
        const float expectSpeed =
            (3.5f - 1.0f) * (std::rand() * scale) + 1.0f;
        CHECK(Near(pos.z, expectZ, 1e-5f));
        CHECK(Near(f.c->m_targetHeading, expectHeading, 1e-5f));
        CHECK(Near(f.c->m_speed, expectSpeed, 1e-5f));
        CHECK(f.c->m_id == 0 && f.c->m_pLeader == nullptr);
        CHECK(f.c->m_delete == 0 && f.c->m_processingCollision == 1);
        CHECK(f.c->m_speedBurstMult == 0);
        CHECK(f.c->m_offsetPos.x == 0.0f &&
              f.c->m_offsetPos.y == 0.0f &&
              f.c->m_offsetPos.z == 0.0f);
        CHECK(f.c->m_pObject != nullptr);
        CHECK(Near(ObjX(f.c->m_pObject), 10.0f));
        CHECK(Near(ObjY(f.c->m_pObject), 20.0f));
        CHECK(Near(ObjZ(f.c->m_pObject), expectZ, 1e-5f));
        CHECK(Near(ObjHeading(f.c->m_pObject), expectHeading, 1e-5f));
        const char* obj =
            reinterpret_cast<const char*>(f.c->m_pObject);
        CHECK(static_cast<uint8>(obj[0x4B]) == 7); // m_areaCode
        CHECK(static_cast<uint8>(obj[0x1A0]) == 5);
        const uint32 flags = *reinterpret_cast<const uint32*>(obj + 0x28);
        CHECK(flags & (1u << 20));   // bUnderwater set
        CHECK(!(flags & (1u << 0))); // bUsesCollision cleared
        CHECK(!(flags & (1u << 14))); // no shadow flag for fish
        CHECK(flags & (1u << 2));    // other bits preserved
        const uint32 phys = *reinterpret_cast<const uint32*>(obj + 0x64);
        CHECK(!(phys & (1u << 1))); // bDoGravity cleared
        CHECK(phys & (1u << 5));    // other bits preserved
        CHECK(setIsStaticCalls == 1 && lastSetIsStatic);
        CHECK(allocCalls == 1 && lastAllocSize == 0x1F8);
        CHECK(poolFlagDuringAlloc == 1);
        CHECK(static_cast<uint8>(poolBuf[0x19]) == 0);
        CHECK(lastCtorModel == 101 && !lastCtorCreateRw);
        CHECK(worldAddCalls == 1 && lastWorldAdded == f.c->m_pObject);
        CHECK(updateRwFrameCalls == 1);
        CHECK(stubNoTempObjects == 1);
    }

    // Init gates: shallow water, temp-object cap, alloc failure.
    {
        Reset();
        Fixture f;
        CVector pos(0.0f, 0.0f, 123.0f);
        // low = max(0-1+2, -50) = 1 > high = -4: refuse.
        CHECK(f.c->Init(0, &pos, nullptr, 0.0f, 1.0f) == 0);
        CHECK(pos.z == 123.0f); // untouched on gate failure
        CHECK(allocCalls == 0 && stubNoTempObjects == 0);
        stubNoTempObjects = 150;
        CHECK(f.c->Init(0, &pos, nullptr, 0.0f, 10.0f) == 0);
        CHECK(allocCalls == 0);
        stubNoTempObjects = 149; // boundary: allowed
        CHECK(f.c->Init(0, &pos, nullptr, 0.0f, 10.0f) == 1);
        CHECK(stubNoTempObjects == 150);
    }
    {
        Reset();
        Fixture f;
        f.c->m_id = 99;
        allocFail = true;
        CVector pos(0.0f, 0.0f, 0.0f);
        CHECK(f.c->Init(0, &pos, nullptr, 0.0f, 10.0f) == 0);
        CHECK(ctorSawNull); // ctor runs even on nullptr (quirk)
        CHECK(f.c->m_pObject == nullptr);
        CHECK(f.c->m_id == 99); // stale fields untouched
        CHECK(static_cast<uint8>(poolBuf[0x19]) == 0);
        CHECK(stubNoTempObjects == 0 && worldAddCalls == 0);
    }

    // Init jellyfish: shadow flag, minDepth 0.
    {
        Reset();
        Fixture f;
        CVector pos(0.0f, 0.0f, 0.0f);
        CHECK(f.c->Init(3, &pos, nullptr, 0.0f, 10.0f) == 1);
        const char* obj =
            reinterpret_cast<const char*>(f.c->m_pObject);
        const uint32 flags = *reinterpret_cast<const uint32*>(obj + 0x28);
        CHECK(flags & (1u << 14)); // bDrawLast
        CHECK(pos.z >= -8.0f && pos.z <= 0.0f);
        CHECK(f.c->m_speed == 0.0f); // min == max == 0
    }

    // Init follower: offset/heading/speed from the leader.
    {
        Reset();
        Fixture leader;
        leader.c->m_pObject = MakeFake(0.0f, 0.0f, -5.0f, 0.7f);
        leader.c->m_speed = 2.0f;
        Fixture f;
        CVector pos(0.0f, 0.0f, -5.0f);
        std::srand(7);
        CHECK(f.c->Init(0, &pos, leader.c, 0.0f, 10.0f) == 1);
        std::srand(7);
        const float scale = 1.0f / 2147483648.0f;
        const float a = std::rand() * scale * 2.0f - 1.0f;
        const float b = std::rand() * scale * 2.0f - 1.0f;
        const float cc = std::rand() * scale - 0.5f;
        const float dist =
            (3.0f - 0.5f) * (std::rand() * scale) + 0.5f;
        const float expectSpeed =
            (2.0f - 1.0f) * (std::rand() * scale) + 1.0f;
        CHECK(Near(ObjX(f.c->m_pObject), a * dist, 1e-5f));
        CHECK(Near(ObjY(f.c->m_pObject), b * dist, 1e-5f));
        CHECK(Near(ObjZ(f.c->m_pObject), cc * dist - 5.0f, 1e-5f));
        CHECK(Near(f.c->m_offsetPos.x, -a * dist, 1e-5f));
        CHECK(Near(f.c->m_offsetPos.y, -b * dist, 1e-5f));
        CHECK(Near(f.c->m_offsetPos.z, -cc * dist, 1e-5f));
        CHECK(f.c->m_pLeader == leader.c);
        CHECK(Near(f.c->m_targetHeading, 0.7f));
        CHECK(Near(ObjHeading(f.c->m_pObject), 0.7f));
        CHECK(Near(f.c->m_speed, expectSpeed, 1e-5f));
        CHECK(pos.z == -5.0f); // followers skip the depth gate
    }

    // Init with matrix + RwObject: matrix position/heading and
    // the RwMatrix refresh path.
    {
        Reset();
        fakeUseMatrix = true;
        fakeUseRw = true;
        Fixture f;
        CVector pos(1.0f, 2.0f, 0.0f);
        CHECK(f.c->Init(0, &pos, nullptr, 0.0f, 10.0f) == 1);
        CHECK(Near(ObjX(f.c->m_pObject), 1.0f));
        CHECK(Near(ObjHeading(f.c->m_pObject),
                   f.c->m_targetHeading, 1e-5f));
        CHECK(matrixRwCalls == 1 && transformRwCalls == 0);
    }

    // Exit: global lists, delete, count; nullptr quirk.
    {
        Reset();
        Fixture f;
        f.c->m_pObject = MakeFake(0.0f, 0.0f, 0.0f, 0.0f);
        void* obj = f.c->m_pObject;
        GlobalList().AddItem(f.c);
        stubNoTempObjects = 3;
        f.c->Exit();
        CHECK(GlobalList().m_numItems == 0);
        CHECK(GlobalPool().m_numItems == 1);
        CHECK(GlobalPool().m_head == f.c);
        CHECK(worldRemoveCalls == 1 && lastWorldRemoved == obj);
        CHECK(deleteCalls == 1 && lastDeleted == obj);
        CHECK(f.c->m_pObject == nullptr);
        CHECK(stubNoTempObjects == 2);
        // Second Exit with nullptr object: Remove(nullptr) and
        // the decrement still happen, delete does not.
        GlobalPool().RemoveItem(f.c);
        GlobalList().AddItem(f.c);
        f.c->Exit();
        CHECK(worldRemoveCalls == 2 && lastWorldRemoved == nullptr);
        CHECK(deleteCalls == 1);
        CHECK(stubNoTempObjects == 1);
    }

    // Update follower: chase, step clamp, detach.
    {
        Reset();
        Fixture leader;
        leader.c->m_pObject = MakeFake(0.0f, 10.0f, 0.0f, 0.0f);
        leader.c->m_speedBurstMult = 1;
        leader.c->m_speedBurst = 2.0f;
        Fixture f;
        f.c->m_id = 0;
        f.c->m_pLeader = leader.c;
        f.c->m_pObject = MakeFake(0.0f, 0.0f, 0.0f, 0.0f);
        f.c->m_speed = 99.0f; // ignored while leader bursts
        SetCameraPos(0.0f, 10.0f, 0.0f);
        f.c->Update(1.0f);
        // mag 10, speed (10-2)*1.1*2 = 17.6, step clamped 9.99.
        CHECK(Near(ObjY(f.c->m_pObject), 9.99f, 1e-3f));
        CHECK(Near(ObjHeading(f.c->m_pObject), 0.0f, 1e-3f));
        CHECK(f.c->m_pLeader == leader.c); // 10 <= 3*5, stays
        CHECK(worldRemoveCalls == 1 && worldAddCalls == 1);
        CHECK(tryExitCalls == 0);
        // Far leader: detach after the move.
        SetObjPos(leader.c->m_pObject, 0.0f, 100.0f, 0.0f);
        SetObjPos(f.c->m_pObject, 0.0f, 0.0f, 0.0f);
        SetCameraPos(0.0f, 0.0f, 0.0f);
        f.c->Update(0.1f);
        CHECK(f.c->m_pLeader == nullptr); // mag 100 > 15
    }

    // Update leaderless: steering clamp + wrap, movement.
    {
        Reset();
        Fixture f;
        f.c->m_id = 0; // collCheckDist 0, turnFreq 0
        f.c->m_pObject = MakeFake(0.0f, 0.0f, 0.0f, 0.0f);
        f.c->m_targetHeading = 0.5f;
        f.c->m_speed = 2.0f;
        f.c->m_processingCollision = 0;
        f.c->Update(0.5f);
        CHECK(Near(ObjHeading(f.c->m_pObject), 0.1f)); // maxTurn
        CHECK(Near(ObjX(f.c->m_pObject), -std::sin(0.1f), 1e-4f));
        CHECK(Near(ObjY(f.c->m_pObject), std::cos(0.1f), 1e-4f));
        CHECK(losCalls == 0);
        // Wrap: heading 3.0, target -3.0 -> target += 2pi, turn +.
        SetObjPos(f.c->m_pObject, 0.0f, 0.0f, 0.0f);
        SetObjHeading(f.c->m_pObject, 3.0f);
        f.c->m_targetHeading = -3.0f;
        f.c->m_speed = 0.0f;
        f.c->Update(0.5f);
        CHECK(Near(f.c->m_targetHeading, -3.0f + 6.2831855f, 1e-4f));
        CHECK(Near(ObjHeading(f.c->m_pObject), 3.1f, 1e-4f));
    }

    // Rand consumption: turn roll + collision roll happen even
    // with collCheckDist == 0 (leaderless, not processing).
    {
        Reset();
        Fixture f;
        f.c->m_id = 0;
        f.c->m_pObject = MakeFake(0.0f, 0.0f, 0.0f, 0.0f);
        f.c->m_processingCollision = 0;
        std::srand(999);
        f.c->Update(0.0f);
        const int after = std::rand();
        std::srand(999);
        std::rand(); // turn-frequency roll
        std::rand(); // collision roll
        CHECK(after == std::rand());
    }

    // Collision: forced while processing, hit sets heading from
    // the normal; roll gate skips/runs otherwise.
    {
        Reset();
        Fixture f;
        f.c->m_id = 1; // collCheckDist 8
        f.c->m_pObject = MakeFake(0.0f, 0.0f, 0.0f, 0.0f);
        f.c->m_processingCollision = 1;
        f.c->m_speedBurstMult = 1; // avoid burst-start roll path
        f.c->m_speedBurstLength = 10000;
        losHit = true;
        losNormalX = 1.0f;
        losNormalY = 0.0f;
        f.c->Update(0.0f);
        CHECK(losCalls == 1);
        CHECK(Near(losStart.x, 0.0f) && Near(losStart.y, 0.0f));
        CHECK(Near(losEnd.x, 0.0f) && Near(losEnd.y, 8.0f));
        CHECK(losBools[0] && !losBools[1] && !losBools[2] &&
              !losBools[3] && !losBools[4] && !losBools[5] &&
              !losBools[6] && !losBools[7]);
        CHECK(f.c->m_processingCollision == 1);
        CHECK(Near(f.c->m_targetHeading, -1.5707964f, 1e-3f));
        losHit = false;
        f.c->Update(0.0f);
        CHECK(losCalls == 2);
        CHECK(f.c->m_processingCollision == 0);
    }
    {
        Reset();
        Fixture f;
        f.c->m_id = 1;
        f.c->m_pObject = MakeFake(0.0f, 0.0f, 0.0f, 0.0f);
        f.c->m_processingCollision = 0;
        f.c->m_speedBurstMult = 1; // no turn roll consumed
        f.c->m_speedBurstLength = 10000;
        std::srand(SeedForRoll(false)); // roll >= 10: skip
        f.c->Update(0.0f);
        CHECK(losCalls == 0);
        std::srand(SeedForRoll(true)); // roll < 10: run
        f.c->Update(0.0f);
        CHECK(losCalls == 1);
    }

    // Burst decay and expiry.
    {
        Reset();
        Fixture f;
        f.c->m_id = 0;
        f.c->m_pObject = MakeFake(0.0f, 0.0f, 0.0f, 0.0f);
        f.c->m_processingCollision = 1;
        f.c->m_speed = 2.0f;
        f.c->m_speedBurstMult = 10;
        f.c->m_speedBurstTime = 0;
        f.c->m_speedBurstLength = 1000;
        f.c->Update(0.5f);
        CHECK(f.c->m_speedBurstTime == 500);
        CHECK(Near(f.c->m_speedBurst, 3.0f)); // 2 + 2*1*0.5
        CHECK(Near(ObjY(f.c->m_pObject), 1.5f, 1e-4f));
        CHECK(f.c->m_speedBurstMult == 10);
        f.c->Update(0.5f);
        CHECK(f.c->m_speedBurstTime == 1000);
        CHECK(Near(f.c->m_speedBurst, 2.0f));
        CHECK(f.c->m_speedBurstMult == 0); // expired
    }

    // Player proximity burst + heading snap (id <= 2 only).
    {
        Reset();
        Fixture f;
        f.c->m_id = 0;
        f.c->m_pObject = MakeFake(0.0f, 0.0f, 0.0f, 0.0f);
        f.c->m_processingCollision = 0;
        f.c->m_speed = 1.0f;
        SetPlayerPos(0.0f, 3.0f, 0.0f); // 3 < 5 away
        f.c->Update(0.0f);
        CHECK(f.c->m_speedBurstMult >= 35 &&
              f.c->m_speedBurstMult <= 49);
        CHECK(f.c->m_speedBurstLength >= 2000 &&
              f.c->m_speedBurstLength <= 4499);
        CHECK(f.c->m_speedBurstTime == 0);
        CHECK(Near(f.c->m_targetHeading, -3.1415927f, 1e-3f));
        CHECK(Near(ObjHeading(f.c->m_pObject), -3.1415927f, 1e-3f));
    }
    {
        Reset();
        Fixture f;
        f.c->m_id = 3; // jellyfish: no heading snap, water snap
        f.c->m_pObject = MakeFake(0.0f, 0.0f, -5.0f, 0.0f);
        f.c->m_processingCollision = 0;
        SetPlayerPos(0.0f, 3.0f, -5.0f);
        stubWaterLevel = -2.0f;
        f.c->Update(0.0f);
        CHECK(Near(f.c->m_targetHeading, -3.1415927f, 1e-3f));
        CHECK(Near(ObjHeading(f.c->m_pObject), 0.0f, 1e-4f));
        CHECK(waterLevelCalls == 1);
        CHECK(Near(ObjZ(f.c->m_pObject), -2.2f, 1e-4f));
        // GetWaterLevel failure leaves z alone.
        waterLevelOk = false;
        SetObjPos(f.c->m_pObject, 0.0f, 0.0f, -5.0f);
        SetPlayerPos(1000.0f, 1000.0f, 0.0f);
        f.c->m_speedBurstMult = 0;
        f.c->Update(0.0f);
        CHECK(Near(ObjZ(f.c->m_pObject), -5.0f));
    }

    // Camera distance gate for TryToExitGroup (strictly > 60).
    {
        Reset();
        Fixture f;
        f.c->m_id = 0;
        f.c->m_pObject = MakeFake(60.0f, 0.0f, 0.0f, 0.0f);
        f.c->m_processingCollision = 1;
        f.c->m_speedBurstMult = 1;
        f.c->m_speedBurstLength = 10000;
        f.c->m_speed = 0.0f;
        SetCameraPos(0.0f, 0.0f, 0.0f);
        f.c->Update(0.0f);
        CHECK(tryExitCalls == 0); // exactly 60 keeps the group
        SetObjPos(f.c->m_pObject, 60.1f, 0.0f, 0.0f);
        f.c->Update(0.0f);
        CHECK(tryExitCalls == 1 && lastTryExit == f.c);
    }

    if (failures == 0)
        std::printf("test_water_creature: all checks passed\n");
    return failures ? 1 : 0;
}
