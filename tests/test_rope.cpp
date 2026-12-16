// Host tests for Rope.cpp (CRope, 8 ledger symbols).
// Externals already reversed elsewhere get weak stubs so the
// real definitions win when linked against the whole library;
// RenderWare/touch stubs are weak too. No global new/delete,
// vtable or typeinfo stubs; fake entities carry a hand-made
// vtable (slots 0/1 dtor, 5 SetIsStatic) that is never
// asserted on, only called through.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "../source/game/Core/Rope.h"

#define WEAK __attribute__((weak))

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            ++failures;                                                 \
        }                                                               \
    } while (0)
#define CHECK_NEAR(a, b) CHECK(std::fabs((a) - (b)) < 0.01f)

// --- Weak storage for reversed globals ---
WEAK alignas(16) char stub_camera[0x100] asm("TheCamera");
extern char cameraStorage[] asm("TheCamera");
WEAK alignas(16) char stub_audio[0x100] asm("AudioEngine");
WEAK int32 stub_crane asm("_ZN6CRopes19PlayerControlsCraneE");
extern int32 playerControlsCrane
    asm("_ZN6CRopes19PlayerControlsCraneE");
WEAK alignas(16) char stub_timerStep[16]
    asm("_ZN6CTimer12ms_fTimeStepE");
extern float timeStep asm("_ZN6CTimer12ms_fTimeStepE");
WEAK alignas(16) char stub_timerMs[16]
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern uint32 timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
WEAK alignas(16) char stub_frame[16]
    asm("_ZN6CTimer14m_FrameCounterE");
extern uint32 frameCounter asm("_ZN6CTimer14m_FrameCounterE");
WEAK alignas(16) char stub_modelPtrs[20000 * 8]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
extern void* modelPtrs[] asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
WEAK uint8 stub_raise asm("_ZN11CTheScripts17bEnableCraneRaiseE");
extern uint8 enableRaise asm("_ZN11CTheScripts17bEnableCraneRaiseE");
WEAK uint8 stub_lower asm("_ZN11CTheScripts17bEnableCraneLowerE");
extern uint8 enableLower asm("_ZN11CTheScripts17bEnableCraneLowerE");
WEAK uint8 stub_release
    asm("_ZN11CTheScripts19bEnableCraneReleaseE");
extern uint8 enableRelease
    asm("_ZN11CTheScripts19bEnableCraneReleaseE");
WEAK int16 MI_CRANE_MAGNET, MI_CRANE_HARNESS, MI_MINI_MAGNET,
    MI_WRECKING_BALL, MI_OBJECTFORMAGNOCRANE1,
    MI_OBJECTFORMAGNOCRANE2, MI_OBJECTFORMAGNOCRANE3,
    MI_OBJECTFORMAGNOCRANE4, MI_OBJECTFORMAGNOCRANE5,
    MI_OBJECTFORBUILDINGSITECRANE1, MI_QUARY_ROCK1,
    MI_QUARY_ROCK2, MI_QUARY_ROCK3, MI_DEAD_TIED_COP,
    MI_WONG_DISH, MI_KMB_ROCK, MI_KMB_PLANK, MI_KMB_BOMB;
WEAK uint16 RopeIndices[62];
WEAK alignas(16) char stub_vertices[64 * 0x24]
    asm("TempVertexBuffer");
extern char vertexBuffer[] asm("TempVertexBuffer");
struct PoolHead {
    uint8* storage;
    int8* flags;
    int32 size;
};
WEAK PoolHead* stub_pedPool asm("_ZN6CPools11ms_pPedPoolE");
extern PoolHead* pedPool asm("_ZN6CPools11ms_pPedPoolE");
WEAK PoolHead* stub_vehiclePool
    asm("_ZN6CPools15ms_pVehiclePoolE");
extern PoolHead* vehiclePool asm("_ZN6CPools15ms_pVehiclePoolE");
WEAK PoolHead* stub_objectPool asm("_ZN6CPools14ms_pObjectPoolE");
extern PoolHead* objectPool asm("_ZN6CPools14ms_pObjectPoolE");

// --- Recording state ---
static int worldAddCount, worldRemoveCount, registerRefCount;
static int definedStateCount, transformCount, renderPrimCount;
static int im3dEndCount, audioCount, addMovingCount;
static int setStaticCount, deleteCount, groundCount;
static int32 lastPrimCount, lastObjectModel;
static int32 renderStates[16][2];
static int renderStateCount;
static bool sphereVisible = true;
static bool transformOk = true;
static float groundZ = 7.0f;
static int16 gunValue = 0;
static int16 craneReleaseValue = 0;
static bool touched[64];
static void* playerVehicle = nullptr;
static bool pedIsPlayer = false;
alignas(16) static char fakePad[0x100];
alignas(16) static char objectMemory[0x400];

static void fakeNoop(void*) {}
static void fakeDelete(void*) { ++deleteCount; }
static void fakeSetStatic(void*, bool) { ++setStaticCount; }
static void* fakeVtable[8] = {
    reinterpret_cast<void*>(&fakeNoop),
    reinterpret_cast<void*>(&fakeDelete),
    reinterpret_cast<void*>(&fakeNoop),
    reinterpret_cast<void*>(&fakeNoop),
    reinterpret_cast<void*>(&fakeNoop),
    reinterpret_cast<void*>(&fakeSetStatic),
    reinterpret_cast<void*>(&fakeNoop),
    reinterpret_cast<void*>(&fakeNoop),
};

// --- Weak function stubs (original mangled names) ---
WEAK bool stub_Sphere(void*, const CVector&, float)
    asm("_ZN7CCamera15IsSphereVisibleERK7CVectorf");
WEAK bool stub_Sphere(void*, const CVector&, float) {
    return sphereVisible;
}
WEAK void stub_DefinedState() asm("_Z12DefinedStatev");
WEAK void stub_DefinedState() { ++definedStateCount; }
WEAK int32 stub_RenderState(int32 state, void* value)
    asm("_Z16RwRenderStateSet13RwRenderStatePv");
WEAK int32 stub_RenderState(int32 state, void* value) {
    if (renderStateCount < 16) {
        renderStates[renderStateCount][0] = state;
        renderStates[renderStateCount][1] =
            static_cast<int32>(reinterpret_cast<intptr_t>(value));
    }
    ++renderStateCount;
    return 1;
}
WEAK void* stub_Transform(void* vertices, uint32, void*, uint32)
    asm("_Z15RwIm3DTransformP18RxObjSpace3DVertexjP11RwMatrixTagj");
WEAK void* stub_Transform(void* vertices, uint32, void*, uint32) {
    ++transformCount;
    return transformOk ? vertices : nullptr;
}
WEAK int32 stub_RenderPrim(int32, uint16*, int32 count)
    asm("_Z28RwIm3DRenderIndexedPrimitive15RwPrimitiveTypePti");
WEAK int32 stub_RenderPrim(int32, uint16*, int32 count) {
    ++renderPrimCount;
    lastPrimCount = count;
    return 1;
}
WEAK int32 stub_Im3dEnd() asm("_Z9RwIm3DEndv");
WEAK int32 stub_Im3dEnd() {
    ++im3dEndCount;
    return 1;
}
WEAK void* stub_ObjectNew(std::size_t) asm("_ZN7CObjectnwEm");
WEAK void* stub_ObjectNew(std::size_t) { return objectMemory; }
WEAK void stub_ObjectCtor(void* self, int32 model, bool)
    asm("_ZN7CObjectC1Eib");
WEAK void stub_ObjectCtor(void* self, int32 model, bool) {
    std::memset(self, 0, 0x400);
    *reinterpret_cast<void**>(self) = fakeVtable;
    lastObjectModel = model;
}
WEAK float stub_GroundZ(float, float, float, bool*, void**)
    asm("_ZN6CWorld21FindGroundZFor3DCoordEfffPbPP7CEntity");
WEAK float stub_GroundZ(float, float, float, bool*, void**) {
    ++groundCount;
    return groundZ;
}
WEAK void stub_WorldAdd(void*) asm("_ZN6CWorld3AddEP7CEntity");
WEAK void stub_WorldAdd(void*) { ++worldAddCount; }
WEAK void stub_WorldRemove(void*) asm("_ZN6CWorld6RemoveEP7CEntity");
WEAK void stub_WorldRemove(void*) { ++worldRemoveCount; }
WEAK void stub_RegisterRef(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
WEAK void stub_RegisterRef(void*, void*) { ++registerRefCount; }
WEAK void* stub_GetPad(int32) asm("_ZN4CPad6GetPadEi");
WEAK void* stub_GetPad(int32) { return fakePad; }
WEAK int16 stub_Gun(void*, bool, void*, float, bool)
    asm("_ZN4CPad15GetCarGunUpDownEbP11CAutomobilefb");
WEAK int16 stub_Gun(void*, bool, void*, float, bool) {
    return gunValue;
}
WEAK int16 stub_CraneRelease(void*)
    asm("_ZN4CPad20CraneReleaseJustDownEv");
WEAK int16 stub_CraneRelease(void*) { return craneReleaseValue; }
WEAK bool stub_Touched(int32 widget, void*, int32)
    asm("_ZN15CTouchInterface9IsTouchedENS_9WidgetIDsEP9CVector2Di");
WEAK bool stub_Touched(int32 widget, void*, int32) {
    return widget >= 0 && widget < 64 && touched[widget];
}
WEAK void stub_Audio(void*, uint16, void*, float, float)
    asm("_ZN12CAudioEngine23ReportMissionAudioEventEtP9CPhysicalff");
WEAK void stub_Audio(void*, uint16, void*, float, float) {
    ++audioCount;
}
WEAK bool stub_IsPlayer(void*) asm("_ZNK4CPed8IsPlayerEv");
WEAK bool stub_IsPlayer(void*) { return pedIsPlayer; }
WEAK void* stub_FindVehicle(int32, bool)
    asm("_Z17FindPlayerVehicleib");
WEAK void* stub_FindVehicle(int32, bool) { return playerVehicle; }
WEAK void stub_AddMoving(void*)
    asm("_ZN9CPhysical15AddToMovingListEv");
WEAK void stub_AddMoving(void*) { ++addMovingCount; }
WEAK CVector stub_GetSpeed(void* self, CVector)
    asm("_ZN9CPhysical8GetSpeedE7CVector");
WEAK CVector stub_GetSpeed(void* self, CVector) {
    return *reinterpret_cast<CVector*>(
        static_cast<uint8*>(self) + 0x68);
}
WEAK void CVector::Normalise() {
    const float mag = std::sqrt(x * x + y * y + z * z);
    if (mag <= 0.0f) {
        x = 1.0f;
        return;
    }
    x /= mag;
    y /= mag;
    z /= mag;
}
// CMatrix raw-float stubs (0x50 bytes, pos at +0x30).
WEAK void stub_MatrixCopy(void* self, const void* other)
    asm("_ZN7CMatrixC1ERKS_");
WEAK void stub_MatrixCopy(void* self, const void* other) {
    std::memcpy(self, other, 0x50);
}
WEAK void stub_MatrixDtor(void*) asm("_ZN7CMatrixD1Ev");
WEAK void stub_MatrixDtor(void*) {}
WEAK void* stub_MatrixAssign(void* self, const void* other)
    asm("_ZN7CMatrixaSERKS_");
WEAK void* stub_MatrixAssign(void* self, const void* other) {
    std::memcpy(self, other, 0x50);
    return self;
}
WEAK void stub_ForceUp(void* self, CVector up)
    asm("_ZN7CMatrix13ForceUpVectorE7CVector");
WEAK void stub_ForceUp(void* self, CVector up) {
    up.Normalise();
    float* m = static_cast<float*>(self);
    m[8] = up.x;
    m[9] = up.y;
    m[10] = up.z;
}
WEAK CVector stub_MatrixMul(const void* matrix, const CVector& vec)
    asm("_ZmlRK7CMatrixRK7CVector");
WEAK CVector stub_MatrixMul(const void* matrix,
                            const CVector& vec) {
    const float* m = static_cast<const float*>(matrix);
    return CVector(m[0] * vec.x + m[4] * vec.y + m[8] * vec.z +
                       m[12],
                   m[1] * vec.x + m[5] * vec.y + m[9] * vec.z +
                       m[13],
                   m[2] * vec.x + m[6] * vec.y + m[10] * vec.z +
                       m[14]);
}

// --- Fake entity helpers (raw offsets) ---
template <typename T>
static T& At(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) +
                                 offset);
}
struct FakeEntity {
    alignas(16) char storage[0xC80];
    alignas(16) float matrix[20];
    void Init(CVector pos, int16 model, uint8 typeStatus) {
        std::memset(storage, 0, sizeof(storage));
        std::memset(matrix, 0, sizeof(matrix));
        matrix[0] = matrix[5] = matrix[10] = 1.0f;
        matrix[12] = pos.x;
        matrix[13] = pos.y;
        matrix[14] = pos.z;
        *reinterpret_cast<void**>(storage) = fakeVtable;
        At<void*>(storage, 0x18) = matrix;
        At<int16>(storage, 0x32) = model;
        At<uint8>(storage, 0x5A) = typeStatus;
        At<float>(storage, 0xB0) = 1000.0f; // mass
    }
    void* Ptr() { return storage; }
    CPhysical* Physical() {
        return reinterpret_cast<CPhysical*>(storage);
    }
    CEntity* Entity() {
        return reinterpret_cast<CEntity*>(storage);
    }
    CObject* Object() {
        return reinterpret_cast<CObject*>(storage);
    }
};
static FakeEntity hook, carried, connected, candidate;
alignas(16) static char fakeModelInfo[0x100];
alignas(16) static char fakeColModel[0x100];
static PoolHead pedHead, vehicleHead, objectHead;
alignas(16) static char pedStorage[0x9C8];
alignas(16) static char vehicleStorage[0xC68];
alignas(16) static char objectStorage[0x220];
static int8 pedFlags[1], vehicleFlags[1], objectFlags[1];

static void SetColMaxZ(float z) {
    std::memset(fakeModelInfo, 0, sizeof(fakeModelInfo));
    std::memset(fakeColModel, 0, sizeof(fakeColModel));
    At<void*>(fakeModelInfo, 0x30) = fakeColModel;
    At<float>(fakeColModel, 0x14) = z;
    for (int i = 0; i < 20000; ++i)
        modelPtrs[i] = fakeModelInfo;
}

static CRope rope;
static void Reset() {
    std::memset(&rope, 0, sizeof(rope));
    rope.m_SegmentLength = 1.0f;
    rope.m_RopeLength = 31.0f;
    rope.m_fWinchHeight = 0.5f;
    hook.Init(CVector(0, 0, -31), 100, 4);
    carried.Init(CVector(0, 0, -31), 101, 4);
    connected.Init(CVector(0, 0, 0), 102, 2);
    candidate.Init(CVector(0, 0, -31), 103, 4);
    rope.m_pWinchHookObject = hook.Object();
    rope.pConnectedTo = connected.Physical();
    std::memset(cameraStorage, 0, 0x100);
    timeStep = 1.0f;
    timerMs = 100000;
    frameCounter = 0;
    playerControlsCrane = 0;
    enableRaise = enableLower = enableRelease = 0;
    sphereVisible = transformOk = true;
    gunValue = craneReleaseValue = 0;
    std::memset(touched, 0, sizeof(touched));
    std::memset(fakePad, 0, sizeof(fakePad));
    playerVehicle = nullptr;
    pedIsPlayer = false;
    worldAddCount = worldRemoveCount = registerRefCount = 0;
    definedStateCount = transformCount = renderPrimCount = 0;
    im3dEndCount = audioCount = addMovingCount = 0;
    setStaticCount = deleteCount = groundCount = 0;
    renderStateCount = 0;
    SetColMaxZ(1.0f);
    MI_CRANE_MAGNET = 1001;
    MI_CRANE_HARNESS = 1002;
    MI_MINI_MAGNET = 1003;
    MI_WRECKING_BALL = 1005;
    MI_OBJECTFORMAGNOCRANE1 = 2001;
    MI_OBJECTFORMAGNOCRANE2 = 2002;
    MI_OBJECTFORMAGNOCRANE3 = 2003;
    MI_OBJECTFORMAGNOCRANE4 = 2004;
    MI_OBJECTFORMAGNOCRANE5 = 2005;
    MI_OBJECTFORBUILDINGSITECRANE1 = 2006;
    MI_QUARY_ROCK1 = 2007;
    MI_QUARY_ROCK2 = 2008;
    MI_QUARY_ROCK3 = 2009;
    MI_DEAD_TIED_COP = 2010;
    MI_WONG_DISH = 2011;
    MI_KMB_ROCK = 2012;
    MI_KMB_PLANK = 2013;
    MI_KMB_BOMB = 2014;
    for (int i = 0; i < 62; ++i)
        RopeIndices[i] = static_cast<uint16>((i + 1) / 2);
    pedHead = {reinterpret_cast<uint8*>(pedStorage), pedFlags, 0};
    vehicleHead = {reinterpret_cast<uint8*>(vehicleStorage),
                   vehicleFlags, 0};
    objectHead = {reinterpret_cast<uint8*>(objectStorage),
                  objectFlags, 0};
    pedPool = &pedHead;
    vehiclePool = &vehicleHead;
    objectPool = &objectHead;
    pedFlags[0] = vehicleFlags[0] = objectFlags[0] = 0;
    std::srand(42);
}

int main() {
    // DoControlsApply matrix.
    Reset();
    const struct {
        uint8 type;
        int32 crane;
        bool want;
    } controls[] = {{1, 0, true}, {2, 9, true}, {3, 0, true},
                    {4, 1, true}, {4, 2, false}, {5, 2, true},
                    {6, 4, true}, {6, 3, false}, {7, 3, true},
                    {7, 4, false}, {0, 0, false}, {8, 0, false}};
    for (auto c : controls) {
        rope.RopeType = c.type;
        playerControlsCrane = c.crane;
        CHECK(rope.DoControlsApply() == c.want);
    }

    // ReleasePickedUpObject: carried and not.
    Reset();
    rope.m_pWinchCarriedObject = carried.Physical();
    At<uint32>(carried.Ptr(), 0x64) = 0xFFFFFFFFu;
    rope.ReleasePickedUpObject();
    CHECK(rope.m_pWinchCarriedObject == nullptr);
    CHECK(At<uint32>(carried.Ptr(), 0x64) ==
          (0xFFFFFFFFu & ~0x82000000u));
    CHECK(At<uint64>(hook.Ptr(), 0x28) & 1u);
    CHECK(rope.m_WinchDisabled == 60);
    rope.m_WinchDisabled = 3;
    At<uint64>(hook.Ptr(), 0x28) = 0;
    rope.ReleasePickedUpObject();
    CHECK(rope.m_WinchDisabled == 60);
    CHECK(At<uint64>(hook.Ptr(), 0x28) & 1u);

    // Remove: type zeroed, hook removed+deleted+nulled.
    Reset();
    rope.RopeType = 4;
    rope.Remove();
    CHECK(rope.RopeType == 0);
    CHECK(worldRemoveCount == 1 && deleteCount == 1);
    CHECK(rope.m_pWinchHookObject == nullptr);

    // CreateHookObjectForRope: model per type, guards.
    const int16 wantModel[8] = {0,    1001, 1002, 1003,
                                1001, 1005, 1001, 1001};
    for (uint8 type = 1; type <= 7; ++type) {
        Reset();
        rope.RopeType = type;
        rope.m_pWinchHookObject = nullptr;
        rope.m_pWinchCarriedObject = carried.Physical();
        rope.m_WinchDisabled = 9;
        rope.aCoors[31] = CVector(1, 2, 3);
        rope.CreateHookObjectForRope();
        CHECK(lastObjectModel == wantModel[type]);
        CHECK(rope.m_pWinchHookObject != nullptr);
        CHECK(At<uint8>(rope.m_pWinchHookObject, 0x1A0) == 5);
        CHECK(rope.m_pWinchCarriedObject == nullptr);
        CHECK(rope.m_WinchDisabled == 0);
        CHECK(worldAddCount == 1 && registerRefCount == 1);
        CHECK(setStaticCount == 1);
    }
    Reset();
    rope.RopeType = 8;
    rope.m_pWinchHookObject = nullptr;
    rope.CreateHookObjectForRope();
    CHECK(rope.m_pWinchHookObject == nullptr);
    Reset();
    rope.RopeType = 4; // hook already exists: no-op
    rope.CreateHookObjectForRope();
    CHECK(worldAddCount == 0);

    // PickUpObject: static object, vehicle status, same, swap.
    Reset();
    candidate.Init(CVector(1, 2, 3), 103, 4);
    At<uint64>(candidate.Ptr(), 0x28) = 4; // bIsStatic
    At<uint8>(candidate.Ptr(), 0xE8) = 9;
    SetColMaxZ(2.0f);
    rope.PickUpObject(candidate.Entity());
    CHECK(rope.m_pWinchCarriedObject == candidate.Physical());
    CHECK_NEAR(hook.matrix[14], 5.0f);
    CHECK(!(At<uint64>(hook.Ptr(), 0x28) & 1u));
    CHECK(At<uint32>(candidate.Ptr(), 0x64) & 0x02000000u);
    CHECK(!(At<uint32>(candidate.Ptr(), 0x64) & 0x80000000u));
    CHECK(setStaticCount == 1 && addMovingCount == 1);
    CHECK(At<uint8>(candidate.Ptr(), 0xE8) == 0);
    registerRefCount = 0;
    rope.PickUpObject(candidate.Entity()); // same: no-op
    CHECK(registerRefCount == 0);
    FakeEntity vehicle;
    vehicle.Init(CVector(0, 0, 0), 104,
                 static_cast<uint8>(2 | (2 << 3)));
    rope.PickUpObject(vehicle.Entity()); // swap + status 2->3
    CHECK(rope.m_pWinchCarriedObject == vehicle.Physical());
    CHECK((At<uint8>(vehicle.Ptr(), 0x5A) >> 3) == 3);
    CHECK(rope.m_WinchDisabled == 60); // from releasing previous

    // UpdateWeightInRope: taut, slack, weight ignored.
    Reset();
    rope.FixedAtNode = 0;
    CVector out(9, 9, 9);
    CHECK(rope.UpdateWeightInRope(CVector(0, 0, -40), 123.0f,
                                  &out));
    CHECK_NEAR(out.z, -31.0f);
    CHECK_NEAR(rope.aCoors[31].z, -31.0f);
    CHECK_NEAR(rope.aCoors[15].z, -15.0f);
    Reset();
    for (int i = 0; i < 32; ++i)
        rope.aCoors[i] = CVector(0, 0, -static_cast<float>(i));
    CHECK(!rope.UpdateWeightInRope(CVector(0, 0, -10), 0.0f,
                                   &out));
    CHECK_NEAR(rope.aCoors[31].z, -10.0f);
    CHECK_NEAR(rope.aCoors[20].z, -20.0f);

    // Render: invisible, far, normal, type 6 extra line.
    Reset();
    rope.RopeType = 4;
    for (int i = 0; i < 32; ++i)
        rope.aCoors[i] = CVector(static_cast<float>(i), 0, 0);
    sphereVisible = false;
    rope.Render();
    CHECK(definedStateCount == 0);
    sphereVisible = true;
    At<float>(cameraStorage, 8) = 500.0f; // camera x far
    rope.Render();
    CHECK(definedStateCount == 0);
    At<float>(cameraStorage, 8) = 0.0f;
    rope.Render();
    CHECK(definedStateCount == 1);
    CHECK(renderStateCount == 6);
    CHECK(renderStates[0][0] == 8 && renderStates[0][1] == 1);
    CHECK(renderStates[5][0] == 1 && renderStates[5][1] == 0);
    CHECK(transformCount == 1 && renderPrimCount == 1);
    CHECK(lastPrimCount == 62 && im3dEndCount == 1);
    CHECK_NEAR(At<float>(vertexBuffer, 31 * 0x24), 31.0f);
    CHECK(At<uint32>(vertexBuffer, 0x18) == 0x80000000u);
    rope.RopeType = 6;
    rope.Render();
    CHECK(transformCount == 3 && lastPrimCount == 2);
    CHECK_NEAR(At<float>(vertexBuffer, 0x24), 709.32f);
    CHECK_NEAR(At<float>(vertexBuffer, 0x28), 916.2f);
    CHECK_NEAR(At<float>(vertexBuffer, 0x2C), 53.0f);
    transformOk = false;
    rope.Render();
    CHECK(renderPrimCount == 3); // no new primitive

    // Update far: early return, bUpdatedThisFrame stays set.
    Reset();
    rope.RopeType = 8;
    rope.bUpdatedThisFrame = 1;
    At<float>(cameraStorage, 8) = 500.0f;
    rope.Update();
    CHECK(rope.bUpdatedThisFrame == 1);

    // Update node loop: constraint keeps segment length.
    Reset();
    rope.RopeType = 8;
    rope.bUpdatedThisFrame = 1;
    for (int i = 0; i < 32; ++i)
        rope.aCoors[i] = CVector(0, 0, -static_cast<float>(i));
    rope.Update();
    const float seg = std::sqrt(
        std::pow(rope.aCoors[1].x - rope.aCoors[0].x, 2) +
        std::pow(rope.aCoors[1].y - rope.aCoors[0].y, 2) +
        std::pow(rope.aCoors[1].z - rope.aCoors[0].z, 2));
    CHECK_NEAR(seg, 1.0f);
    CHECK(rope.bUpdatedThisFrame == 0);

    // Update tail: top below -50 and not updated -> Remove.
    Reset();
    rope.RopeType = 8;
    rope.FixedAtNode = 31;
    rope.aCoors[0] = CVector(0, 0, -60);
    rope.Update();
    CHECK(rope.RopeType == 0);
    CHECK(worldRemoveCount == 1 && deleteCount == 1);

    // Update crane controls (type 4, touch raise) + clamp +
    // disabled countdown instead of pickup search.
    Reset();
    rope.RopeType = 4;
    rope.FixedAtNode = 31;
    rope.bUpdatedThisFrame = 1;
    playerControlsCrane = 1;
    enableRaise = 1;
    touched[0x2C] = true;
    rope.m_WinchDisabled = 5;
    rope.Update();
    CHECK_NEAR(rope.m_fWinchHeight, 0.5f + 0.00255f);
    CHECK(audioCount == 1);
    CHECK(rope.m_WinchDisabled == 4);
    CHECK_NEAR(rope.aCoors[31].z, -31.0f); // hook pos copied

    // Update heli controls (type 1, gun input, lower gate).
    Reset();
    rope.RopeType = 1;
    rope.FixedAtNode = 31;
    rope.bUpdatedThisFrame = 1;
    gunValue = 100;
    enableLower = 1;
    rope.m_WinchDisabled = 5;
    rope.Update();
    CHECK_NEAR(rope.m_fWinchHeight, 0.5f - 0.001f);

    // Update crane release + scorched release.
    Reset();
    rope.RopeType = 4;
    rope.FixedAtNode = 31;
    rope.bUpdatedThisFrame = 1;
    playerControlsCrane = 1;
    enableRelease = 1;
    craneReleaseValue = 1;
    rope.m_pWinchCarriedObject = carried.Physical();
    rope.Update();
    CHECK(rope.m_pWinchCarriedObject == nullptr);
    CHECK(rope.m_WinchDisabled == 60);
    Reset();
    rope.RopeType = 5;
    rope.FixedAtNode = 31;
    rope.bUpdatedThisFrame = 1;
    rope.m_pWinchCarriedObject = carried.Physical();
    At<uint32>(carried.Ptr(), 0x64) = 1u << 29; // bRenderScorched
    rope.Update();
    CHECK(rope.m_pWinchCarriedObject == nullptr);

    // Pickup search: building-site object (type 7).
    Reset();
    rope.RopeType = 7;
    rope.FixedAtNode = 31;
    rope.bUpdatedThisFrame = 1;
    rope.aCoors[31] = CVector(0, 0, -31);
    candidate.Init(CVector(0, 0, -31), 2006, 4);
    std::memcpy(objectStorage, candidate.storage, 0x220);
    At<void*>(objectStorage, 0x18) = candidate.matrix;
    At<uint8>(objectStorage, 0x1A6) = 4;
    objectHead.size = 1;
    rope.Update();
    CHECK(rope.m_pWinchCarriedObject ==
          reinterpret_cast<CPhysical*>(objectStorage));
    CHECK(At<uint32>(objectStorage, 0x64) & 0x80000000u);
    CHECK(At<uint32>(objectStorage, 0x64) & 0x02000000u);

    // Pickup search: vehicle (type 1, status 2 -> 3).
    Reset();
    rope.RopeType = 1;
    rope.FixedAtNode = 31;
    rope.bUpdatedThisFrame = 1;
    rope.aCoors[31] = CVector(0, 0, -31);
    candidate.Init(CVector(0, 0, -31), 400,
                   static_cast<uint8>(2 | (2 << 3)));
    std::memcpy(vehicleStorage, candidate.storage, 0xC68);
    At<void*>(vehicleStorage, 0x18) = candidate.matrix;
    At<int32>(vehicleStorage, 0x738) = 0;
    At<uint8>(vehicleStorage, 0x56D) = 0x10;
    vehicleHead.size = 1;
    rope.Update();
    CHECK(rope.m_pWinchCarriedObject ==
          reinterpret_cast<CPhysical*>(vehicleStorage));
    CHECK((At<uint8>(vehicleStorage, 0x5A) >> 3) == 3);

    // Pickup search: ped (type 2); player ped skipped.
    Reset();
    rope.RopeType = 2;
    rope.FixedAtNode = 31;
    rope.bUpdatedThisFrame = 1;
    rope.aCoors[31] = CVector(0, 0, -31);
    candidate.Init(CVector(0, 0, -31), 105, 3);
    std::memcpy(pedStorage, candidate.storage, 0x9C8);
    At<void*>(pedStorage, 0x18) = candidate.matrix;
    pedHead.size = 1;
    pedIsPlayer = true;
    rope.Update();
    CHECK(rope.m_pWinchCarriedObject == nullptr);
    pedIsPlayer = false;
    rope.bUpdatedThisFrame = 1;
    // FixedAtNode 31 makes maxDist 0, so the first Update's
    // taut branch wrote NaN into the hook position (original
    // 0/0 quirk); restore it before the second Update.
    hook.Init(CVector(0, 0, -31), 100, 4);
    rope.Update();
    CHECK(rope.m_pWinchCarriedObject ==
          reinterpret_cast<CPhysical*>(pedStorage));

    if (failures == 0)
        std::printf("test_rope: all checks passed\n");
    return failures ? 1 : 0;
}
