// Host tests for CPedDebugVisualiser (reversed, NOT verified
// on device). Stubs for already-reversed symbols are weak so
// the real definitions win when linked; only the not-yet-
// reversed externals (FindPlayerPed, RwRenderStateSet, CRGBA
// ctor) are strong here. No libc/std::/new/delete/vtable/
// typeinfo stubs.
#include "../source/game/Peds/PedDebugVisualiser.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <new>

#include "../source/game/Peds/Ped.h" // CPed, CEntity, CPtrNode

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            failures++;                                                 \
        }                                                               \
    } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 1e-4f)

// ---- controllable stub state / call log ----
static int findPlayerCalls = 0;
static int32 findPlayerArg = 0;
static void* playerPedPtr = nullptr;
static int renderStateCalls = 0;
static int32 renderStates[32];
static unsigned long renderValues[32];
static char fontLog[512];
static float fontScale = -1.0f;
static uint32 fontColour = 0, fontDropColour = 0;
static bool calcResult = true;
static float calcH = 30.0f;
static CVector calcPos;
static int calcCalls = 0;
static const void* activeTaskArg = nullptr;
static int get2dEffectCalls = 0;
static void* effectPtrs[8];
static int allocateMatrixCalls = 0;
static int updateMatrixCalls = 0;
static int fromMultiplyCalls = 0;
static int fromMultiply3X3Calls = 0;
static CVector lastMultiplyOut;
static int cornersCalls = 0, centreCalls = 0;
static float cornersZ = 0.0f, centreZ = 0.0f;
static int hitSideCalls = 0, dirsCalls = 0;
static const void* hitSideEntity = nullptr;
static const void* dirsEntity = nullptr;

static void LogFont(const char* s) { std::strcat(fontLog, s); }

// ---- weak globals for already-reversed data ----
extern "C" __attribute__((weak)) char stub_TheCamera[0x1000]
    asm("TheCamera");
__attribute__((weak)) char stub_TheCamera[0x1000] = {};
extern "C" __attribute__((weak)) char stub_sectors[120 * 120 * 0x10]
    asm("_ZN6CWorld11ms_aSectorsE");
__attribute__((weak)) char stub_sectors[120 * 120 * 0x10] = {};
extern "C" __attribute__((weak)) char
    stub_repeatSectors[16 * 16 * 0x18]
    asm("_ZN6CWorld17ms_aRepeatSectorsE");
__attribute__((weak)) char stub_repeatSectors[16 * 16 * 0x18] = {};
extern "C" __attribute__((weak)) void* stub_modelInfoPtrs[20000]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
__attribute__((weak)) void* stub_modelInfoPtrs[20000] = {};
extern "C" __attribute__((weak)) const float stub_searchDistance
    asm("_ZN20CPedAttractorManager18ms_fSearchDistanceE");
extern "C" __attribute__((weak)) const float stub_searchDistance = 15.0f;

// ---- strong stubs: not yet reversed ----
extern "C" void* stub_FindPlayerPed(int32 player)
    asm("_Z13FindPlayerPedi");
extern "C" void* stub_FindPlayerPed(int32 player) {
    findPlayerCalls++;
    findPlayerArg = player;
    return playerPedPtr;
}
extern "C" int32 stub_RwRenderStateSet(int32 state, void* value)
    asm("_Z16RwRenderStateSet13RwRenderStatePv");
extern "C" int32 stub_RwRenderStateSet(int32 state, void* value) {
    renderStates[renderStateCalls] = state;
    renderValues[renderStateCalls] =
        static_cast<unsigned long>(reinterpret_cast<std::uintptr_t>(value));
    renderStateCalls++;
    return 0;
}
extern "C" void stub_RGBA_Ctor(void* self, uint8 r, uint8 g, uint8 b,
                               uint8 a) asm("_ZN5CRGBAC1Ehhhh");
extern "C" void stub_RGBA_Ctor(void* self, uint8 r, uint8 g, uint8 b,
                               uint8 a) {
    uint8* p = static_cast<uint8*>(self);
    p[0] = r;
    p[1] = g;
    p[2] = b;
    p[3] = a;
}

// ---- weak stubs: already reversed ----
extern "C" __attribute__((weak)) void* stub_Get2dEffect(void*, int32 i)
    asm("_ZN14CBaseModelInfo11Get2dEffectEi");
extern "C" __attribute__((weak)) void* stub_Get2dEffect(void*, int32 i) {
    get2dEffectCalls++;
    return effectPtrs[i];
}
alignas(16) static char stubMatrixStorage[sizeof(CMatrix)];
extern "C" __attribute__((weak)) void
stub_AllocateMatrix(CPlaceable* p)
    asm("_ZN10CPlaceable14AllocateMatrixEv");
extern "C" __attribute__((weak)) void stub_AllocateMatrix(CPlaceable* p) {
    allocateMatrixCalls++;
    p->m_pMat = reinterpret_cast<CMatrix*>(stubMatrixStorage);
}
extern "C" __attribute__((weak)) void stub_UpdateMatrix(
    const CSimpleTransform* t, CMatrix* m)
    asm("_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix");
extern "C" __attribute__((weak)) void stub_UpdateMatrix(
    const CSimpleTransform* t, CMatrix* m) {
    updateMatrixCalls++;
    std::memset(static_cast<void*>(m), 0, sizeof(CMatrix));
    m->xx = m->yy = m->zz = 1.0f;
    m->tx = t->m_translate.x;
    m->ty = t->m_translate.y;
    m->tz = t->m_translate.z;
}
extern "C" __attribute__((weak)) void stub_FromMultiply(
    CVector* out, const CMatrix& m, const CVector& v)
    asm("_ZN7CVector12FromMultiplyERK7CMatrixRKS_");
extern "C" __attribute__((weak)) void stub_FromMultiply(
    CVector* out, const CMatrix& m, const CVector& v) {
    fromMultiplyCalls++;
    *out = CVector(m.xx * v.x + m.xy * v.y + m.xz * v.z + m.tx,
                   m.yx * v.x + m.yy * v.y + m.yz * v.z + m.ty,
                   m.zx * v.x + m.zy * v.y + m.zz * v.z + m.tz);
    lastMultiplyOut = *out;
}
extern "C" __attribute__((weak)) void stub_FromMultiply3X3(
    CVector* out, const CMatrix& m, const CVector& v)
    asm("_ZN7CVector15FromMultiply3X3ERK7CMatrixRKS_");
extern "C" __attribute__((weak)) void stub_FromMultiply3X3(
    CVector* out, const CMatrix& m, const CVector& v) {
    fromMultiply3X3Calls++;
    *out = CVector(m.xx * v.x + m.xy * v.y + m.xz * v.z,
                   m.yx * v.x + m.yy * v.y + m.yz * v.z,
                   m.zx * v.x + m.zy * v.y + m.zz * v.z);
}
extern "C" __attribute__((weak)) void stub_SetFontStyle(uint8)
    asm("_ZN5CFont12SetFontStyleEh");
extern "C" __attribute__((weak)) void stub_SetFontStyle(uint8 v) {
    char buf[32];
    std::snprintf(buf, sizeof(buf), "style%u;", v);
    LogFont(buf);
}
extern "C" __attribute__((weak)) void stub_SetBackground(uint8 a, uint8 b)
    asm("_ZN5CFont13SetBackgroundEhh");
extern "C" __attribute__((weak)) void stub_SetBackground(uint8 a,
                                                          uint8 b) {
    char buf[32];
    std::snprintf(buf, sizeof(buf), "bg%u,%u;", a, b);
    LogFont(buf);
}
extern "C" __attribute__((weak)) void stub_SetWrapx(float v)
    asm("_ZN5CFont8SetWrapxEf");
extern "C" __attribute__((weak)) void stub_SetWrapx(float v) {
    char buf[32];
    std::snprintf(buf, sizeof(buf), "wrap%.0f;", v);
    LogFont(buf);
}
extern "C" __attribute__((weak)) void stub_SetOrientation(uint8 v)
    asm("_ZN5CFont14SetOrientationEh");
extern "C" __attribute__((weak)) void stub_SetOrientation(uint8 v) {
    char buf[32];
    std::snprintf(buf, sizeof(buf), "ori%u;", v);
    LogFont(buf);
}
extern "C" __attribute__((weak)) void stub_SetProportional(uint8 v)
    asm("_ZN5CFont15SetProportionalEh");
extern "C" __attribute__((weak)) void stub_SetProportional(uint8 v) {
    char buf[32];
    std::snprintf(buf, sizeof(buf), "prop%u;", v);
    LogFont(buf);
}
extern "C" __attribute__((weak)) void stub_SetScale(float v)
    asm("_ZN5CFont8SetScaleEf");
extern "C" __attribute__((weak)) void stub_SetScale(float v) {
    fontScale = v;
}
extern "C" __attribute__((weak)) void stub_SetEdge(int8 v)
    asm("_ZN5CFont7SetEdgeEa");
extern "C" __attribute__((weak)) void stub_SetEdge(int8 v) {
    char buf[32];
    std::snprintf(buf, sizeof(buf), "edge%d;", v);
    LogFont(buf);
}
// CRGBA has a user-declared ctor, so it is passed by
// invisible reference (batch54): the stub receives a
// pointer to the colour bytes, not the word by value.
extern "C" __attribute__((weak)) void stub_SetColor(const void* v)
    asm("_ZN5CFont8SetColorE5CRGBA");
extern "C" __attribute__((weak)) void stub_SetColor(const void* v) {
    fontColour = *static_cast<const uint32*>(v);
    LogFont("color;");
}
extern "C" __attribute__((weak)) void stub_SetDropColor(
    const void* v) asm("_ZN5CFont12SetDropColorE5CRGBA");
extern "C" __attribute__((weak)) void stub_SetDropColor(
    const void* v) {
    fontDropColour = *static_cast<const uint32*>(v);
    LogFont("drop;");
}
extern "C" __attribute__((weak)) bool stub_CalcScreenCoors(
    const CVector& pos, CVector* screen, float* w, float* h, bool,
    bool) asm("_ZN7CSprite15CalcScreenCoorsERK5RwV3dPS0_PfS4_bb");
extern "C" __attribute__((weak)) bool stub_CalcScreenCoors(
    const CVector& pos, CVector* screen, float* w, float* h, bool,
    bool) {
    calcCalls++;
    calcPos = pos;
    *screen = CVector(1.0f, 2.0f, 3.0f);
    *w = 10.0f;
    *h = calcH;
    return calcResult;
}
extern "C" __attribute__((weak)) void*
stub_GetActiveTask(const void* tm)
    asm("_ZNK12CTaskManager13GetActiveTaskEv");
extern "C" __attribute__((weak)) void* stub_GetActiveTask(const void* tm) {
    activeTaskArg = tm;
    return nullptr;
}
extern "C" __attribute__((weak)) bool stub_Corners(float z, CEntity&,
                                                    CVector*)
    asm("_ZN20CPedGeometryAnalyser31ComputeEntityBoundingBoxCornersEfR7CEntityP7CVector");
extern "C" __attribute__((weak)) bool stub_Corners(float z, CEntity&,
                                                    CVector*) {
    cornersCalls++;
    cornersZ = z;
    return true;
}
extern "C" __attribute__((weak)) void stub_Centre(float z, CEntity&,
                                                   CVector&)
    asm("_ZN20CPedGeometryAnalyser30ComputeEntityBoundingBoxCentreEfR7CEntityR7CVector");
extern "C" __attribute__((weak)) void stub_Centre(float z, CEntity&,
                                                   CVector&) {
    centreCalls++;
    centreZ = z;
}
extern "C" __attribute__((weak)) int32 stub_HitSide(const CPed&,
                                                     CEntity& e)
    asm("_ZN20CPedGeometryAnalyser20ComputeEntityHitSideERK4CPedR7CEntity");
extern "C" __attribute__((weak)) int32 stub_HitSide(const CPed&,
                                                     CEntity& e) {
    hitSideCalls++;
    hitSideEntity = &e;
    return 0;
}
extern "C" __attribute__((weak)) void stub_Dirs(const CEntity& e,
                                                 CVector*)
    asm("_ZN20CPedGeometryAnalyser17ComputeEntityDirsERK7CEntityP7CVector");
extern "C" __attribute__((weak)) void stub_Dirs(const CEntity& e,
                                                 CVector*) {
    dirsCalls++;
    dirsEntity = &e;
}

// ---- fixtures (raw storage; only the fields the original
// reads are set, at their TERAMATI offsets) ----
template <typename T>
T& At(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}

alignas(16) static char pedStorage[0x988];
alignas(16) static char intelligenceStorage[0x440];
alignas(16) static char vehicleStorage[0x200];
static CPed& MakePed(float x, float y, float z) {
    std::memset(pedStorage, 0, sizeof(pedStorage));
    std::memset(intelligenceStorage, 0, sizeof(intelligenceStorage));
    At<CVector>(pedStorage, 0x08) = CVector(x, y, z); // translate
    At<void*>(pedStorage, 0x18) = nullptr;            // m_pMat
    At<void*>(pedStorage, 0x538) = intelligenceStorage;
    return *reinterpret_cast<CPed*>(pedStorage);
}

alignas(16) static char entityStorage[0x200];
alignas(16) static char modelInfoStorage[0x48];
alignas(16) static char effectStorage[0x40];
static CEntity& MakeEntity(uint8 type, uint32 flags, uint8 numEffects,
                           uint8 effectType) {
    std::memset(entityStorage, 0, sizeof(entityStorage));
    std::memset(modelInfoStorage, 0, sizeof(modelInfoStorage));
    std::memset(effectStorage, 0, sizeof(effectStorage));
    At<CVector>(entityStorage, 0x08) = CVector(10.0f, 20.0f, 30.0f);
    At<uint32>(entityStorage, 0x28) = flags;
    At<int16>(entityStorage, 0x32) = 7; // model index
    At<uint8>(entityStorage, 0x5A) = type;
    At<uint8>(modelInfoStorage, 0x27) = numEffects;
    At<CVector>(effectStorage, 0x00) = CVector(1.0f, 2.0f, 3.0f);
    At<uint8>(effectStorage, 0x0C) = effectType;
    At<CVector>(effectStorage, 0x10) = CVector(1.0f, 0.0f, 0.0f);
    At<CVector>(effectStorage, 0x1C) = CVector(0.0f, 1.0f, 0.0f);
    At<CVector>(effectStorage, 0x28) = CVector(0.0f, 0.0f, 1.0f);
    stub_modelInfoPtrs[7] = modelInfoStorage;
    effectPtrs[0] = effectStorage;
    return *reinterpret_cast<CEntity*>(entityStorage);
}

static void ResetCounters() {
    findPlayerCalls = renderStateCalls = calcCalls = 0;
    get2dEffectCalls = allocateMatrixCalls = updateMatrixCalls = 0;
    fromMultiplyCalls = fromMultiply3X3Calls = 0;
    cornersCalls = centreCalls = hitSideCalls = dirsCalls = 0;
    fontLog[0] = '\0';
    fontScale = -1.0f;
    activeTaskArg = nullptr;
    hitSideEntity = dirsEntity = nullptr;
}

int main() {
    CPedDebugVisualiser vis;
    // CTextDisplayFlags ctor zeroes all four bools.
    {
        alignas(4) char buf[4];
        std::memset(buf, 0xFF, sizeof(buf));
        auto* flags = new (buf)
            CPedDebugVisualiser::CTextDisplayFlags();
        CHECK(!flags->m_bDisplayAnimList && !flags->m_bDisplayTasks &&
              !flags->m_bDisplayPersonality &&
              !flags->m_bDisplayMoveState);
    }
    CHECK(CPedDebugVisualiser::nDisplayDebugInfo == 0);
    CHECK(!CPedDebugVisualiser::m_textDisplayFlags.m_bDisplayTasks);

    // VisualisePedsNearPlayer: FindPlayerPed(-1) only when the
    // world viewer is not in use.
    ResetCounters();
    At<uint8>(stub_TheCamera, 0x5C) = 0;
    vis.VisualisePedsNearPlayer();
    CHECK(findPlayerCalls == 1 && findPlayerArg == -1);
    At<uint8>(stub_TheCamera, 0x5C) = 1;
    vis.VisualisePedsNearPlayer();
    CHECK(findPlayerCalls == 1);

    // VisualiseAttractorsInPtrList filtering + transforms.
    {
        CPed& ped = MakePed(0.0f, 0.0f, 0.0f);
        CPtrNode node{};
        alignas(8) char listStorage[8];
        At<void*>(listStorage, 0) = &node;
        CPtrList& list = *reinterpret_cast<CPtrList*>(listStorage);

        // Non-object entity, one type-3 effect: visited, matrix
        // allocated once, 1 + 3 transforms.
        ResetCounters();
        CEntity& e = MakeEntity(1, 0, 1, 3);
        node.item = &e;
        node.next = nullptr;
        vis.VisualiseAttractorsInPtrList(list, ped);
        CHECK(get2dEffectCalls == 1);
        CHECK(allocateMatrixCalls == 1 && updateMatrixCalls == 1);
        CHECK(fromMultiplyCalls == 1 && fromMultiply3X3Calls == 3);
        // Identity rotation + entity translate (10,20,30).
        CHECK_F(lastMultiplyOut.x, 11.0f);
        CHECK_F(lastMultiplyOut.y, 22.0f);
        CHECK_F(lastMultiplyOut.z, 33.0f);

        // Effect type != 3: no transforms.
        ResetCounters();
        MakeEntity(1, 0, 1, 2);
        vis.VisualiseAttractorsInPtrList(list, ped);
        CHECK(get2dEffectCalls == 1 && fromMultiplyCalls == 0);

        // No 2d effects: Get2dEffect never called.
        ResetCounters();
        MakeEntity(1, 0, 0, 3);
        vis.VisualiseAttractorsInPtrList(list, ped);
        CHECK(get2dEffectCalls == 0);

        // Object without static flags: skipped entirely.
        ResetCounters();
        MakeEntity(4, 0, 1, 3);
        vis.VisualiseAttractorsInPtrList(list, ped);
        CHECK(get2dEffectCalls == 0);

        // Object bIsStatic (bit 2): visited.
        ResetCounters();
        MakeEntity(4, 0x4, 1, 3);
        vis.VisualiseAttractorsInPtrList(list, ped);
        CHECK(get2dEffectCalls == 1);

        // Object bIsStaticWaitingForCollision (bit 18): visited.
        ResetCounters();
        MakeEntity(4, 0x40000, 1, 3);
        vis.VisualiseAttractorsInPtrList(list, ped);
        CHECK(get2dEffectCalls == 1);

        // Static object with object-flag bit 6: skipped.
        ResetCounters();
        MakeEntity(4, 0x4, 1, 3);
        At<uint8>(entityStorage, 0x1A4) = 0x40;
        vis.VisualiseAttractorsInPtrList(list, ped);
        CHECK(get2dEffectCalls == 0);

        // Empty list: nothing.
        ResetCounters();
        At<void*>(listStorage, 0) = nullptr;
        vis.VisualiseAttractorsInPtrList(list, ped);
        CHECK(get2dEffectCalls == 0);
    }

    // VisualiseNearbyAttractors: ped at origin covers sectors
    // x,y in [59,60]; entity in sector (59,59) building list and
    // repeat sector (59,59) object list is visited twice, an
    // entity in sector (0,0) is not visited.
    {
        std::memset(stub_sectors, 0, sizeof(stub_sectors));
        std::memset(stub_repeatSectors, 0, sizeof(stub_repeatSectors));
        CPed& ped = MakePed(0.0f, 0.0f, 0.0f);
        CEntity& e = MakeEntity(1, 0, 1, 3);
        CPtrNode nodeA{}, nodeB{}, nodeC{};
        nodeA.item = nodeB.item = nodeC.item = &e;
        At<void*>(stub_sectors, (59 * 120 + 59) * 0x10) = &nodeA;
        At<void*>(stub_repeatSectors,
                  (((59 & 15) | ((59 & 15) << 4)) * 0x18) + 0x10) =
            &nodeB;
        At<void*>(stub_sectors, 0) = &nodeC;
        ResetCounters();
        vis.VisualiseNearbyAttractors(ped);
        CHECK(get2dEffectCalls == 2);

        // Far outside the grid: no visits.
        ResetCounters();
        CPed& farPed = MakePed(-10000.0f, -10000.0f, 0.0f);
        vis.VisualiseNearbyAttractors(farPed);
        CHECK(get2dEffectCalls == 0);
        ResetCounters();
        CPed& farPed2 = MakePed(10000.0f, 0.0f, 0.0f);
        vis.VisualiseNearbyAttractors(farPed2);
        CHECK(get2dEffectCalls == 0);
    }

    // SetRenderStates: exact state/value sequence + font setup.
    {
        ResetCounters();
        vis.SetRenderStates();
        static const int32 wantStates[] = {2, 5, 6, 8, 6, 7, 9, 12,
                                           10, 11, 13, 14, 20, 29, 30};
        static const unsigned long wantValues[] = {
            1, 0, 0, 0, 0, 1, 2, 0, 5, 6, 0xFF000000ul, 0, 1, 5, 2};
        CHECK(renderStateCalls == 15);
        for (int i = 0; i < 15; i++) {
            CHECK(renderStates[i] == wantStates[i]);
            CHECK(renderValues[i] == wantValues[i]);
        }
        CHECK(std::strcmp(fontLog,
                          "style1;bg0,0;wrap640;ori0;prop1;color;"
                          "edge1;drop;") == 0);
        CHECK(fontColour == 0xC800FFFFu);     // 255,255,0,200
        CHECK(fontDropColour == 0xFF000000u); // 0,0,0,255
    }

    // VisualiseText.
    {
        At<uint8>(stub_TheCamera, 0x5C) = 1; // viewer: no FindPlayer
        At<void*>(stub_TheCamera, 0x18) = nullptr;
        At<CVector>(stub_TheCamera, 0x08) = CVector(0.0f, 0.0f, 0.0f);

        // Beyond 30 units: no projection.
        ResetCounters();
        CPed& farPed = MakePed(31.0f, 0.0f, 0.0f);
        vis.VisualiseText(farPed);
        CHECK(calcCalls == 0 && findPlayerCalls == 0);

        // Near, projection fails: no scale, no task fetch.
        ResetCounters();
        calcResult = false;
        CPed& ped = MakePed(3.0f, 4.0f, 0.0f);
        vis.VisualiseText(ped);
        CHECK(calcCalls == 1);
        CHECK_F(calcPos.x, 3.0f);
        CHECK_F(calcPos.z, 2.0f); // ped z + 2
        CHECK(fontScale == -1.0f && activeTaskArg == nullptr);

        // Near, h=30: scale 0.5, task manager at intelligence+8.
        ResetCounters();
        calcResult = true;
        calcH = 30.0f;
        vis.VisualiseText(ped);
        CHECK_F(fontScale, 0.5f);
        CHECK(activeTaskArg ==
              static_cast<const void*>(intelligenceStorage + 8));

        // h=120: scale clamped to 0.7.
        ResetCounters();
        calcH = 120.0f;
        vis.VisualiseText(ped);
        CHECK_F(fontScale, 0.7f);

        // World viewer off: FindPlayerPed(-1) called first.
        ResetCounters();
        At<uint8>(stub_TheCamera, 0x5C) = 0;
        vis.VisualiseText(ped);
        CHECK(findPlayerCalls == 1 && findPlayerArg == -1);
        At<uint8>(stub_TheCamera, 0x5C) = 1;
    }

    // VisualiseBoundingVolumes: corners + centre at ped z.
    {
        ResetCounters();
        CPed& ped = MakePed(0.0f, 0.0f, 7.5f);
        vis.VisualiseBoundingVolumes(ped);
        CHECK(cornersCalls == 1 && centreCalls == 1);
        CHECK_F(cornersZ, 7.5f);
        CHECK_F(centreZ, 7.5f);
    }

    // VisualiseHitSidesToPlayer: ped vs vehicle branch.
    {
        CPed& ped = MakePed(0.0f, 0.0f, 0.0f);
        playerPedPtr = pedStorage;

        ResetCounters();
        vis.VisualiseHitSidesToPlayer(ped);
        CHECK(findPlayerCalls == 1 && findPlayerArg == -1);
        CHECK(hitSideCalls == 1 && dirsCalls == 1);
        CHECK(hitSideEntity == pedStorage);
        CHECK(dirsEntity == pedStorage);

        // Vehicle set but bInVehicle clear: still the ped.
        ResetCounters();
        At<void*>(pedStorage, 0x708) = vehicleStorage;
        vis.VisualiseHitSidesToPlayer(ped);
        CHECK(hitSideEntity == pedStorage);

        // Vehicle + bInVehicle (flag byte 0x585 bit 0): vehicle.
        ResetCounters();
        At<uint8>(pedStorage, 0x585) = 0x01;
        vis.VisualiseHitSidesToPlayer(ped);
        CHECK(hitSideEntity == vehicleStorage);
        CHECK(dirsEntity == vehicleStorage);
    }

    // Empty methods are callable no-ops.
    {
        CPed& ped = MakePed(0.0f, 0.0f, 0.0f);
        CVector v(1.0f, 2.0f, 3.0f);
        vis.VisualiseOneAttractor(v, v, v, v);
        vis.VisualiseTextViaMenu(ped);
        vis.VisualiseEvents(ped);
        vis.VisualiseTasks(ped);
        vis.VisualiseFOV(ped);
        vis.VisualisePosition(ped);
    }

    if (failures == 0) {
        std::printf("test_ped_debug_visualiser: all checks passed\n");
    }
    return failures ? 1 : 0;
}
