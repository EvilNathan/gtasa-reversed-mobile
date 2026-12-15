// Host tests for CAttractorScanner (reversed, NOT verified on
// device). Stubs for already-reversed symbols are weak (front,
// out-of-line) so real definitions win when linked;
// TransformPoint, CScripted2dEffects::GetIndex and
// GetPedAttractorManager are not reversed yet, strong here, as
// are the globals no reversed TU defines yet (model-info
// table, ped pool, scripted-effect arrays). No
// libc/libm/std::/new/delete/vtable/typeinfo stubs: the
// scripted-event vtable is only referenced weakly.
#include "../source/game/Peds/AttractorScanner.h"

#include "../source/game/Core/World.h"       // CPtrList/CPtrNode, sectors
#include "../source/game/Maths/Matrix.h"     // CMatrix
#include "../source/game/ModelInfo/BaseModelInfo.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            failures++;                                                 \
        }                                                               \
    } while (0)
static bool Near(float a, float b) { return std::fabs(a - b) < 1e-4f; }

// ---- controllable stub state ----
static uint32 stubTimeMs = 0;
static float stubRain = 0.0f;
static int32 stubTaskType = -1; // -1: no active task
static bool stubEventAddResult = true;
static int eventCtorC1 = 0, eventCtorC2 = 0;
static int eventDtorD1 = 0, eventDtorD2 = 0;
static void* lastEventVptr = nullptr;
static C2dEffect* lastEventEffect = nullptr;
static std::vector<C2dEffect*> modelEffects;
static bool stubHasEmptySlot = true;
static bool stubApproachable = true;
static int approachableCalls = 0;
static int allocateMatrixCalls = 0;
static CMatrix allocatedMatrix;
static std::vector<CEntity*> findObjectsResult;
static float lastFindRadius = 0.0f;
static int32 scriptedIndex = 0;

// ---- weak globals: defined by reversed TUs ----
extern "C" __attribute__((weak)) const float stubSearchDistance
    asm("_ZN20CPedAttractorManager18ms_fSearchDistanceE") = 15.0f;
extern "C" __attribute__((weak)) uint32 stubTime
    asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 0;
extern "C" __attribute__((weak)) float stubRainVar
    asm("_ZN8CWeather4RainE") = 0.0f;
extern "C" __attribute__((weak)) CSector stubSectors[14400]
    asm("_ZN6CWorld11ms_aSectorsE") = {};
extern "C" __attribute__((weak)) CRepeatSector stubRepeatSectors[256]
    asm("_ZN6CWorld17ms_aRepeatSectorsE") = {};

// ---- strong globals: no reversed TU defines them yet ----
extern "C" CBaseModelInfo* stubModelInfoPtrs[20000]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
CBaseModelInfo* stubModelInfoPtrs[20000];
struct PedPoolView {
    char* m_aStorage;
    uint8* m_aFlags;
    int32 m_nSize;
};
extern "C" PedPoolView* stubPedPool asm("_ZN6CPools11ms_pPedPoolE");
PedPoolView* stubPedPool = nullptr;
struct EffectUserList {
    int32 m_userTypes[4];
    int32 m_userTypesByPedType[4];
    bool m_bUseList;
    uint8 m_pad21[3];
};
extern "C" bool stubScriptedActivated[64]
    asm("_ZN18CScripted2dEffects12ms_activatedE");
bool stubScriptedActivated[64];
extern "C" EffectUserList stubScriptedUserLists[64]
    asm("_ZN18CScripted2dEffects12ms_userListsE");
EffectUserList stubScriptedUserLists[64];
extern "C" alignas(8) char stubScriptedEffectsStorage[64 * 0x40]
    asm("_ZN18CScripted2dEffects10ms_effectsE");
alignas(8) char stubScriptedEffectsStorage[64 * 0x40];
static C2dEffect* const stubScriptedEffects =
    reinterpret_cast<C2dEffect*>(stubScriptedEffectsStorage);
extern "C" float stubScriptedRadii[64]
    asm("_ZN18CScripted2dEffects8ms_radiiE");
float stubScriptedRadii[64];

// ---- weak stubs: already-reversed symbols ----
struct FakeTask {
    void** vtable;
};
static int32 FakeGetTaskType(void*) { return stubTaskType; }
static void* fakeTaskVtable[6] = {nullptr, nullptr, nullptr,
                                  nullptr, nullptr,
                                  reinterpret_cast<void*>(
                                      &FakeGetTaskType)};
static FakeTask fakeTask{fakeTaskVtable};
extern "C" __attribute__((weak)) void* stub_GetActiveTask(const void*)
    asm("_ZNK12CTaskManager13GetActiveTaskEv");
extern "C" __attribute__((weak)) void* stub_GetActiveTask(const void*) {
    return stubTaskType < 0 ? nullptr : &fakeTask;
}
extern "C" __attribute__((weak)) bool stub_EventGroupAdd(void*, void*,
                                                          bool)
    asm("_ZN11CEventGroup3AddER6CEventb");
extern "C" __attribute__((weak)) bool stub_EventGroupAdd(void*,
                                                          void* event,
                                                          bool) {
    lastEventVptr = *reinterpret_cast<void**>(event);
    lastEventEffect =
        *reinterpret_cast<C2dEffect**>(static_cast<char*>(event) + 0x18);
    return stubEventAddResult;
}
extern "C" __attribute__((weak)) void stub_EventCtorC1(void*, C2dEffect*,
                                                        CEntity*, uint8)
    asm("_ZN15CEventAttractorC1EP9C2dEffectP7CEntityh");
extern "C" __attribute__((weak)) void stub_EventCtorC1(void* self,
                                                        C2dEffect* e,
                                                        CEntity* ent,
                                                        uint8) {
    eventCtorC1++;
    std::memset(self, 0, 0x30);
    *reinterpret_cast<C2dEffect**>(static_cast<char*>(self) + 0x18) = e;
    *reinterpret_cast<CEntity**>(static_cast<char*>(self) + 0x20) = ent;
}
extern "C" __attribute__((weak)) void stub_EventCtorC2(void*, C2dEffect*,
                                                        CEntity*, uint8)
    asm("_ZN15CEventAttractorC2EP9C2dEffectP7CEntityh");
extern "C" __attribute__((weak)) void stub_EventCtorC2(void* self,
                                                        C2dEffect* e,
                                                        CEntity* ent,
                                                        uint8) {
    eventCtorC2++;
    std::memset(self, 0, 0x30);
    *reinterpret_cast<C2dEffect**>(static_cast<char*>(self) + 0x18) = e;
    *reinterpret_cast<CEntity**>(static_cast<char*>(self) + 0x20) = ent;
}
extern "C" __attribute__((weak)) void stub_EventDtorD1(void*)
    asm("_ZN15CEventAttractorD1Ev");
extern "C" __attribute__((weak)) void stub_EventDtorD1(void*) {
    eventDtorD1++;
}
extern "C" __attribute__((weak)) void stub_EventDtorD2(void*)
    asm("_ZN15CEventAttractorD2Ev");
extern "C" __attribute__((weak)) void stub_EventDtorD2(void*) {
    eventDtorD2++;
}
extern "C" __attribute__((weak)) C2dEffect* stub_Get2dEffect(
    CBaseModelInfo*, int32) asm("_ZN14CBaseModelInfo11Get2dEffectEi");
extern "C" __attribute__((weak)) C2dEffect* stub_Get2dEffect(
    CBaseModelInfo*, int32 index) {
    return modelEffects[index];
}
extern "C" __attribute__((weak)) bool stub_HasEmptySlot(
    const void*, const C2dEffect*, const CEntity*)
    asm("_ZNK20CPedAttractorManager12HasEmptySlotEPK9C2dEffectPK7CEntity");
extern "C" __attribute__((weak)) bool stub_HasEmptySlot(
    const void*, const C2dEffect*, const CEntity*) {
    return stubHasEmptySlot;
}
extern "C" __attribute__((weak)) bool stub_IsApproachable(
    C2dEffect*, const CMatrix&, int32, CPed*)
    asm("_ZN20CPedAttractorManager14IsApproachableEP9C2dEffectRK7CMatrixiP4CPed");
extern "C" __attribute__((weak)) bool stub_IsApproachable(
    C2dEffect*, const CMatrix&, int32, CPed*) {
    approachableCalls++;
    return stubApproachable;
}
extern "C" __attribute__((weak)) void stub_AllocateMatrix(void*)
    asm("_ZN10CPlaceable14AllocateMatrixEv");
extern "C" __attribute__((weak)) void stub_AllocateMatrix(void* self) {
    allocateMatrixCalls++;
    *reinterpret_cast<CMatrix**>(static_cast<char*>(self) + 0x18) =
        &allocatedMatrix;
}
extern "C" __attribute__((weak)) void stub_UpdateMatrix(const void*,
                                                         CMatrix*)
    asm("_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix");
extern "C" __attribute__((weak)) void stub_UpdateMatrix(
    const void* transform, CMatrix* matrix) {
    const CVector& t = *reinterpret_cast<const CVector*>(transform);
    matrix->tx = t.x;
    matrix->ty = t.y;
    matrix->tz = t.z;
}
extern "C" __attribute__((weak)) void stub_FindObjectsInRange(
    const CVector&, float, bool, int16*, int16, CEntity**, bool, bool,
    bool, bool, bool)
    asm("_ZN6CWorld18FindObjectsInRangeERK7CVectorfbPssPP7CEntitybbbbb");
extern "C" __attribute__((weak)) void stub_FindObjectsInRange(
    const CVector&, float radius, bool, int16* count, int16,
    CEntity** entities, bool buildings, bool vehicles, bool peds,
    bool objects, bool dummies) {
    lastFindRadius = radius;
    CHECK(buildings && !vehicles && !peds && objects && !dummies);
    *count = static_cast<int16>(findObjectsResult.size());
    for (std::size_t i = 0; i < findObjectsResult.size(); i++)
        entities[i] = findObjectsResult[i];
}
__attribute__((weak)) void CMatrix::SetScale(float scale) {
    xx = yy = zz = scale;
    yx = zx = xy = zy = xz = yz = 0.0f;
    tx = ty = tz = 0.0f;
}
__attribute__((weak)) CMatrix& CMatrix::operator=(
    const CMatrix& other) {
    std::memcpy(&xx, &other.xx, 0x40);
    return *this;
}
__attribute__((weak)) CMatrix::~CMatrix() = default;
__attribute__((weak)) CVector operator*(const CMatrix& m,
                                        const CVector& v) {
    return CVector(m.tx + m.xx * v.x + m.xy * v.y + m.xz * v.z,
                   m.ty + m.yx * v.x + m.yy * v.y + m.yz * v.z,
                   m.tz + m.zx * v.x + m.zy * v.y + m.zz * v.z);
}

// ---- strong stubs: not yet reversed ----
extern "C" void stub_TransformPoint(CVector&, const void*,
                                    const CVector&)
    asm("_Z14TransformPointR5RwV3dRK16CSimpleTransformRKS_");
extern "C" void stub_TransformPoint(CVector& out,
                                    const void* transform,
                                    const CVector& point) {
    const CVector& t = *reinterpret_cast<const CVector*>(transform);
    out = CVector(t.x + point.x, t.y + point.y, t.z + point.z);
}
extern "C" int32 stub_ScriptedGetIndex(const C2dEffect*)
    asm("_ZN18CScripted2dEffects8GetIndexEPK9C2dEffect");
extern "C" int32 stub_ScriptedGetIndex(const C2dEffect*) {
    return scriptedIndex;
}
extern "C" void* stub_GetPedAttractorManager()
    asm("_Z22GetPedAttractorManagerv");
extern "C" void* stub_GetPedAttractorManager() {
    static char manager[8];
    return manager;
}

// Weak reference to the scripted vtable (never defined here).
extern char stubVTableScripted[]
    asm("_ZTV23CEventScriptedAttractor") __attribute__((weak));

// ---- fake objects ----
struct FakePed {
    alignas(8) char bytes[0x9C8];
    FakePed() { std::memset(bytes, 0, sizeof(bytes)); }
    CPed* ped() { return reinterpret_cast<CPed*>(bytes); }
    template <typename T>
    T& at(std::size_t off) {
        return *reinterpret_cast<T*>(bytes + off);
    }
    void setPos(float x, float y, float z) {
        at<CVector>(0x8) = CVector(x, y, z);
    }
};
struct FakeEntity {
    alignas(8) char bytes[0x1C0];
    FakeEntity() { std::memset(bytes, 0, sizeof(bytes)); }
    CEntity* entity() { return reinterpret_cast<CEntity*>(bytes); }
    template <typename T>
    T& at(std::size_t off) {
        return *reinterpret_cast<T*>(bytes + off);
    }
};
static char fakeIntelligence[0x440];
static void MakeEffect(C2dEffect& e, float x, float y, float z,
                       uint8 type, uint8 flags = 0) {
    std::memset(&e, 0, sizeof(e));
    e.m_posn = CVector(x, y, z);
    e.m_type = 3;
    e.attr.q.m_type = type;
    e.attr.q.m_flags = flags;
}
static void ResetStubs() {
    stubTime = stubTimeMs = 0;
    stubRainVar = stubRain = 0.0f;
    stubTaskType = -1;
    stubEventAddResult = true;
    stubHasEmptySlot = true;
    stubApproachable = true;
    approachableCalls = 0;
    eventCtorC1 = eventCtorC2 = eventDtorD1 = eventDtorD2 = 0;
    lastEventVptr = nullptr;
    lastEventEffect = nullptr;
    modelEffects.clear();
    findObjectsResult.clear();
    std::memset(stubScriptedActivated, 0, sizeof(stubScriptedActivated));
    std::memset(stubScriptedUserLists, 0, sizeof(stubScriptedUserLists));
    for (float& r : stubScriptedRadii)
        r = -1.0f;
    scriptedIndex = 0;
}

int main() {
    // ctor / Clear layout and distance seeds
    {
        ResetStubs();
        CAttractorScanner s;
        CHECK(s.m_bActivated);
        CHECK(s.m_timer.m_iStartTime == 0 && s.m_timer.m_iDuration == 0);
        CHECK(s.m_timer.m_bIsActive == 0 && s.m_timer.m_bIsStopped == 0);
        CHECK(s.m_pPreviousEffect == nullptr);
        CHECK(s.m_pPreviousEntity == nullptr);
        for (int i = 0; i < 10; i++) {
            CHECK(s.m_entities[i] == nullptr);
            CHECK(s.m_effects[i] == nullptr);
            CHECK(Near(s.m_minDistanceSquared[i],
                       (i == 4 || i == 7) ? 225.0f : 25.0f));
        }
        CHECK(CAttractorScanner::ms_iScanPeriod == 1500);
        CHECK(CAttractorScanner::ms_iScanLatency == 3000);
        // Clear keeps activated/timer/previous (quirk)
        alignas(8) char eBuf[0x40];
        C2dEffect& e = *reinterpret_cast<C2dEffect*>(eBuf);
        MakeEffect(e, 1, 0, 0, 0);
        s.m_pPreviousEffect = &e;
        s.m_timer.m_iDuration = 999;
        s.m_effects[0] = &e;
        s.Clear();
        CHECK(s.m_effects[0] == nullptr);
        CHECK(s.m_pPreviousEffect == &e);
        CHECK(s.m_timer.m_iDuration == 999);
        CHECK(s.m_bActivated);
    }
    // AddEffect: distance gate, rain gate, approachable gate
    {
        ResetStubs();
        CAttractorScanner s;
        FakePed ped;
        ped.setPos(0, 0, 0);
        alignas(8) char nearBuf[0x40];
        C2dEffect& near = *reinterpret_cast<C2dEffect*>(nearBuf);
        MakeEffect(near, 3, 0, 0, 0);
        s.AddEffect(&near, nullptr, *ped.ped());
        CHECK(s.m_effects[0] == &near);
        CHECK(Near(s.m_minDistanceSquared[0], 9.0f));
        alignas(8) char fartherBuf[0x40];
        C2dEffect& farther = *reinterpret_cast<C2dEffect*>(fartherBuf);
        MakeEffect(farther, 4, 0, 0, 0);
        s.AddEffect(&farther, nullptr, *ped.ped());
        CHECK(s.m_effects[0] == &near); // 16 >= 9 rejected
        alignas(8) char rainOnlyBuf[0x40];
        C2dEffect& rainOnly = *reinterpret_cast<C2dEffect*>(rainOnlyBuf);
        MakeEffect(rainOnly, 1, 0, 0, 4);
        s.AddEffect(&rainOnly, nullptr, *ped.ped());
        CHECK(s.m_effects[4] == nullptr); // subtype 4 needs rain
        stubRainVar = 0.5f;
        s.AddEffect(&rainOnly, nullptr, *ped.ped());
        CHECK(s.m_effects[4] == &rainOnly);
        alignas(8) char dryBuf[0x40];
        C2dEffect& dry = *reinterpret_cast<C2dEffect*>(dryBuf);
        MakeEffect(dry, 1, 0, 0, 1);
        s.AddEffect(&dry, nullptr, *ped.ped());
        CHECK(s.m_effects[1] == nullptr); // others blocked by rain
        stubRainVar = 0.0f;
        stubApproachable = false;
        s.AddEffect(&dry, nullptr, *ped.ped());
        CHECK(s.m_effects[1] == nullptr);
        stubApproachable = true;
        stubHasEmptySlot = false;
        s.AddEffect(&dry, nullptr, *ped.ped());
        CHECK(s.m_effects[1] == nullptr);
    }
    // AddEffect: entity matrix / transform / allocate paths,
    // scripted radius gate
    {
        ResetStubs();
        CAttractorScanner s;
        FakePed ped;
        ped.setPos(10, 0, 0);
        FakeEntity ent;
        ent.at<CVector>(0x8) = CVector(10, 0, 0); // transform
        alignas(8) char eBuf[0x40];
        C2dEffect& e = *reinterpret_cast<C2dEffect*>(eBuf);
        MakeEffect(e, 2, 0, 0, 2);
        allocateMatrixCalls = 0;
        s.AddEffect(&e, ent.entity(), *ped.ped());
        CHECK(allocateMatrixCalls == 1); // no matrix -> allocate
        CHECK(s.m_effects[2] == &e);     // world pos 12, distSq 4
        CHECK(Near(s.m_minDistanceSquared[2], 4.0f));
        // scripted subtype 7 radius
        alignas(8) char scriptedBuf[0x40];
        C2dEffect& scripted = *reinterpret_cast<C2dEffect*>(scriptedBuf);
        MakeEffect(scripted, 3, 0, 0, 7);
        ped.setPos(0, 0, 0);
        scriptedIndex = 5;
        stubScriptedRadii[5] = 2.0f; // distSq 9 >= 4 rejected
        s.AddEffect(&scripted, nullptr, *ped.ped());
        CHECK(s.m_effects[7] == nullptr);
        stubScriptedRadii[5] = -1.0f; // negative: no limit
        s.AddEffect(&scripted, nullptr, *ped.ped());
        CHECK(s.m_effects[7] == &scripted);
    }
    // GetNearestAttractorInRange: slot-4 priority quirk, min scan
    {
        ResetStubs();
        CAttractorScanner s;
        alignas(8) char e0Buf[0x40];
        C2dEffect& e0 = *reinterpret_cast<C2dEffect*>(e0Buf);
        MakeEffect(e0, 0, 0, 0, 0);
        alignas(8) char e1Buf[0x40];
        C2dEffect& e1 = *reinterpret_cast<C2dEffect*>(e1Buf);
        MakeEffect(e1, 0, 0, 0, 1);
        FakeEntity ent4;
        s.m_effects[0] = &e0;
        s.m_minDistanceSquared[0] = 1.0f;
        s.m_effects[1] = &e1;
        s.m_minDistanceSquared[1] = 0.5f;
        C2dEffect* outE = nullptr;
        CEntity* outEnt = nullptr;
        s.GetNearestAttractorInRange(outE, outEnt);
        CHECK(outE == &e1);
        s.m_entities[4] = ent4.entity(); // effect null: still wins
        s.GetNearestAttractorInRange(outE, outEnt);
        CHECK(outE == nullptr && outEnt == ent4.entity());
        CAttractorScanner empty;
        empty.GetNearestAttractorInRange(outE, outEnt);
        CHECK(outE == nullptr && outEnt == nullptr);
    }
    // ScanForAttractorsInPtrList: object gates + stale flag quirk
    {
        ResetStubs();
        CAttractorScanner s;
        FakePed ped;
        ped.setPos(0, 0, 0);
        alignas(8) char modelBytes[0x48] = {};
        auto* model = reinterpret_cast<CBaseModelInfo*>(modelBytes);
        model->m_num2dEffects = 1;
        stubModelInfoPtrs[100] = model;
        alignas(8) char flaggedBuf[0x40];
        C2dEffect& flagged = *reinterpret_cast<C2dEffect*>(flaggedBuf);
        MakeEffect(flagged, 1, 0, 0, 0, 1); // flag bit0
        modelEffects = {&flagged};
        FakeEntity building;
        building.at<int16>(0x32) = 100;
        building.bytes[0x5A] = 1; // building
        FakeEntity object;
        object.at<int16>(0x32) = 100;
        object.bytes[0x5A] = 4; // object
        object.at<uint64>(0x28) = 0x40004;
        object.at<uint32>(0x1A4) = 1u << 24; // sets carried flag
        CPtrNode nodeB{building.entity(), nullptr};
        CPtrNode nodeO{object.entity(), &nodeB};
        CPtrList list;
        list.m_pHead = &nodeO;
        s.ScanForAttractorsInPtrList(list, *ped.ped());
        CHECK(s.m_effects[0] == &flagged);
        // building alone: flag bit blocks it
        CAttractorScanner s2;
        CPtrList list2;
        list2.m_pHead = &nodeB;
        nodeB.m_pNext = nullptr;
        s2.ScanForAttractorsInPtrList(list2, *ped.ped());
        CHECK(s2.m_effects[0] == nullptr);
        // object with bit6 set is skipped entirely
        object.at<uint32>(0x1A4) = (1u << 24) | (1u << 6);
        CAttractorScanner s3;
        CPtrList list3;
        list3.m_pHead = &nodeO;
        nodeO.m_pNext = nullptr;
        s3.ScanForAttractorsInPtrList(list3, *ped.ped());
        CHECK(s3.m_effects[0] == nullptr);
    }
    // ScanForAttractorsInRange: timer gate, task 233 latency,
    // scripted effect -> scripted event, previous-pair dedupe
    {
        ResetStubs();
        std::memset(fakeIntelligence, 0, sizeof(fakeIntelligence));
        FakePed ped;
        ped.setPos(0, 0, 0);
        ped.at<void*>(0x538) = fakeIntelligence;
        ped.at<int16>(0x32) = 7;
        CAttractorScanner s;
        stubTime = 10000;
        s.ScanForAttractorsInRange(*ped.ped()); // arms timer only
        CHECK(s.m_timer.m_bIsActive == 1);
        CHECK(s.m_timer.m_iDuration == 1500);
        CHECK(eventCtorC1 == 0 && eventCtorC2 == 0);
        // scripted effect subtype 7 near the ped
        stubScriptedActivated[0] = true;
        MakeEffect(stubScriptedEffects[0], 1, 0, 0, 7);
        scriptedIndex = 0;
        // ped pool with just this ped for the nearest check
        static uint8 poolFlags[1] = {0};
        static PedPoolView pool{ped.bytes, poolFlags, 1};
        stubPedPool = &pool;
        stubTime = 10000 + 1500;
        s.ScanForAttractorsInRange(*ped.ped());
        CHECK(eventCtorC2 == 1 && eventDtorD2 == 1);
        CHECK(lastEventEffect == &stubScriptedEffects[0]);
        CHECK(lastEventVptr ==
              static_cast<void*>(stubVTableScripted + 0x10));
        CHECK(s.m_pPreviousEffect == &stubScriptedEffects[0]);
        // same nearest again: deduped by previous pair
        stubTime += 1500;
        s.ScanForAttractorsInRange(*ped.ped());
        CHECK(eventCtorC2 == 1);
        // task 233 defers with latency, stopped flag untouched
        stubTaskType = 233;
        s.m_timer.m_bIsStopped = 1;
        stubTime += 100000;
        s.ScanForAttractorsInRange(*ped.ped());
        CHECK(s.m_timer.m_iDuration == 3000);
        CHECK(s.m_timer.m_bIsStopped == 1);
        // in-vehicle and deactivated early-outs
        stubTaskType = -1;
        ped.bytes[0x585] = 1;
        s.m_timer.m_iDuration = 111;
        s.ScanForAttractorsInRange(*ped.ped());
        CHECK(s.m_timer.m_iDuration == 111);
        ped.bytes[0x585] = 0;
        s.m_bActivated = false;
        s.ScanForAttractorsInRange(*ped.ped());
        CHECK(s.m_timer.m_iDuration == 111);
    }
    // GetNearestPedNotUsingAttractor: pool scan, user list,
    // free-slot and task gates
    {
        ResetStubs();
        std::memset(fakeIntelligence, 0, sizeof(fakeIntelligence));
        static char poolStorage[3 * 0x9C8];
        std::memset(poolStorage, 0, sizeof(poolStorage));
        static uint8 poolFlags[3] = {0, 0x80, 0}; // middle free
        static PedPoolView pool{poolStorage, poolFlags, 3};
        stubPedPool = &pool;
        auto poolPed = [&](int i) {
            return reinterpret_cast<FakePed*>(poolStorage + i * 0x9C8);
        };
        for (int i = 0; i < 3; i++) {
            poolPed(i)->at<void*>(0x538) = fakeIntelligence;
            poolPed(i)->at<int16>(0x32) = 7;
        }
        poolPed(0)->setPos(4, 0, 0);
        poolPed(1)->setPos(1, 0, 0); // free slot, ignored
        poolPed(2)->setPos(2, 0, 0);
        alignas(8) char eBuf[0x40];
        C2dEffect& e = *reinterpret_cast<C2dEffect*>(eBuf);
        MakeEffect(e, 0, 0, 0, 7);
        scriptedIndex = 0;
        CPed* nearest =
            CAttractorScanner::GetNearestPedNotUsingAttractor(e);
        CHECK(nearest == poolPed(2)->ped());
        // user list restricts to model 99: nobody matches
        stubScriptedUserLists[0].m_bUseList = true;
        stubScriptedUserLists[0].m_userTypes[0] = 99;
        CHECK(CAttractorScanner::GetNearestPedNotUsingAttractor(e) ==
              nullptr);
        // -2 + ped type match
        stubScriptedUserLists[0].m_userTypes[0] = -2;
        stubScriptedUserLists[0].m_userTypesByPedType[0] = 5;
        poolPed(2)->at<int32>(0x720) = 5;
        CHECK(CAttractorScanner::GetNearestPedNotUsingAttractor(e) ==
              poolPed(2)->ped());
        pool.m_nSize = 0;
        CHECK(CAttractorScanner::GetNearestPedNotUsingAttractor(e) ==
              nullptr);
    }
    // GetClosestAttractorOfType: filters and nearest pick
    {
        ResetStubs();
        alignas(8) char modelBytes[0x48] = {};
        auto* model = reinterpret_cast<CBaseModelInfo*>(modelBytes);
        model->m_num2dEffects = 2;
        stubModelInfoPtrs[100] = model;
        alignas(8) char farBuf[0x40];
        C2dEffect& far = *reinterpret_cast<C2dEffect*>(farBuf);
        MakeEffect(far, 5, 0, 0, 3);
        std::strcpy(far.attr.q.m_scriptName, "ATM");
        alignas(8) char nearBuf[0x40];
        C2dEffect& near = *reinterpret_cast<C2dEffect*>(nearBuf);
        MakeEffect(near, 2, 0, 0, 3);
        std::strcpy(near.attr.q.m_scriptName, "atm");
        modelEffects = {&far, &near};
        FakeEntity ent;
        ent.at<int16>(0x32) = 100;
        ent.at<CVector>(0x8) = CVector(0, 0, 0);
        findObjectsResult = {ent.entity()};
        C2dEffect* outE = nullptr;
        CEntity* outEnt = nullptr;
        CHECK(CAttractorScanner::GetClosestAttractorOfType(
            CVector(0, 0, 0), 50.0f, -1, 3, "AtM", false, nullptr,
            outE, outEnt));
        CHECK(outE == &near && outEnt == ent.entity());
        CHECK(Near(lastFindRadius, 50.0f));
        // excluded nearest -> far wins; wrong type -> none
        CHECK(CAttractorScanner::GetClosestAttractorOfType(
            CVector(0, 0, 0), 50.0f, 100, 3, nullptr, false, &near,
            outE, outEnt));
        CHECK(outE == &far);
        CHECK(!CAttractorScanner::GetClosestAttractorOfType(
            CVector(0, 0, 0), 50.0f, -1, 4, nullptr, false, nullptr,
            outE, outEnt));
        CHECK(outE == nullptr && outEnt == nullptr);
        stubHasEmptySlot = false;
        CHECK(!CAttractorScanner::GetClosestAttractorOfType(
            CVector(0, 0, 0), 50.0f, -1, 3, nullptr, true, nullptr,
            outE, outEnt));
    }

    if (failures == 0)
        std::printf("test_attractor_scanner: all checks passed\n");
    return failures ? 1 : 0;
}
