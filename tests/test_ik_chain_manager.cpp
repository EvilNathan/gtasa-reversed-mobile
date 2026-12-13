// Host tests for IKChainManager_c (reversed, NOT verified
// on device). Stubs for already-reversed symbols (IKChain_c,
// CWorld, CEntity, CPed, RpAnimBlend, CTaskManager) are weak
// so real definitions win when linked; List_c/ListItem_c and
// the CTaskSimpleIK* tasks are not reversed yet, strong here.
// No libc/std::/global new/delete/vtable/typeinfo stubs
// (CTask::operator new is the game's own allocator symbol).
#include "../source/game/Peds/IKChainManager.h"

#include <cmath>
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

// ---- controllable stub state ----
static bool8 chainInitResult = 1;
static int chainExitCalls = 0;
static IKChain_c* chainUpdateOrder[16];
static int chainUpdateCalls = 0;
static bool8 chainFacing = 1;
static int clearScanCalls = 0;
static int updateRpHAnimCalls = 0;
static bool pedAlive = true;
static bool pedOnScreen = true;
static uint32 assocAnimId = 0; // nonzero: that id "playing"
static int getSecondaryCalls = 0;
static std::size_t lastAllocSize = 0;
static int ikMgrCtorCalls = 0;
static void* getTaskAtSlotLastThis = nullptr;
static int addChainTaskSlot = -1;
static int blendOutCalls = 0;
static int32 blendOutTime = 0;
static IKChain_c* stubChain = nullptr;
static int lookCtorCalls = 0;
static RwV3d lookCtorOffset = {};
static int lookUpdateCalls = 0;
static bool8 lookUpdateKeep = 0;
static int pointCtorCalls = 0;
static int pointUpdateCalls = 0;
static CEntity* lookEntity = nullptr;

// ---- weak stubs for already-reversed symbols ----
__attribute__((weak)) IKChain_c::IKChain_c() = default;
__attribute__((weak)) IKChain_c::~IKChain_c() = default;
__attribute__((weak)) bool8 IKChain_c::Init(
    char*, int32 slotId, CPed* ped, int32, RwV3d, int32, CEntity*,
    int32, RwV3d, float, int32) {
    m_pPed = ped;
    m_slotId = static_cast<uint8>(slotId);
    return chainInitResult;
}
__attribute__((weak)) void IKChain_c::Exit() { chainExitCalls++; }
__attribute__((weak)) void IKChain_c::Update(float) {
    chainUpdateOrder[chainUpdateCalls++] = this;
}
__attribute__((weak)) bool8 IKChain_c::IsFacingTarget() {
    return chainFacing;
}

extern "C" __attribute__((weak)) uint16 stub_scanCode
    asm("_ZN6CWorld19ms_nCurrentScanCodeE");
__attribute__((weak)) uint16 stub_scanCode = 0;
extern "C" __attribute__((weak)) void stub_ClearScanCodes()
    asm("_ZN6CWorld14ClearScanCodesEv");
extern "C" __attribute__((weak)) void stub_ClearScanCodes() {
    clearScanCalls++;
}
extern "C" __attribute__((weak)) void stub_UpdateRpHAnim(void*)
    asm("_ZN7CEntity13UpdateRpHAnimEv");
extern "C" __attribute__((weak)) void stub_UpdateRpHAnim(void*) {
    updateRpHAnimCalls++;
}
extern "C" __attribute__((weak)) bool stub_GetIsOnScreen(void*)
    asm("_ZN7CEntity13GetIsOnScreenEv");
extern "C" __attribute__((weak)) bool stub_GetIsOnScreen(void*) {
    return pedOnScreen;
}
extern "C" __attribute__((weak)) bool stub_IsAlive(const void*)
    asm("_ZNK4CPed7IsAliveEv");
extern "C" __attribute__((weak)) bool stub_IsAlive(const void*) {
    return pedAlive;
}
extern "C" __attribute__((weak)) void* stub_GetAssociation(void*,
                                                            uint32)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
extern "C" __attribute__((weak)) void* stub_GetAssociation(
    void*, uint32 animId) {
    return animId == assocAnimId ? reinterpret_cast<void*>(1)
                                  : nullptr;
}
extern "C" __attribute__((weak)) void* stub_GetTaskSecondary(
    const void*, int32) asm("_ZNK12CTaskManager16GetTaskSecondaryEi");
extern "C" __attribute__((weak)) void* stub_GetTaskSecondary(
    const void* tm, int32 slot) {
    getSecondaryCalls++;
    return static_cast<void* const*>(tm)[slot];
}
extern "C" __attribute__((weak)) void stub_SetTaskSecondary(void*,
                                                             void*,
                                                             int32)
    asm("_ZN12CTaskManager16SetTaskSecondaryEP5CTaski");
extern "C" __attribute__((weak)) void stub_SetTaskSecondary(
    void* tm, void* task, int32 slot) {
    static_cast<void**>(tm)[slot] = task;
}

// ---- strong stubs: List_c/ListItem_c (fxList, faithful) ----
ListItem_c::ListItem_c() : m_prev(nullptr), m_next(nullptr) {}
ListItem_c::~ListItem_c() = default;

extern "C" void stub_ListCtor(void*) asm("_ZN6List_cC1Ev");
extern "C" void stub_ListCtor(void* p) {
    auto* list = static_cast<List_c*>(p);
    list->m_head = list->m_tail = nullptr;
    list->m_numItems = 0;
}
extern "C" void stub_ListDtor(void*) asm("_ZN6List_cD1Ev");
extern "C" void stub_ListDtor(void*) {}
extern "C" int32 stub_AddItem(void*, ListItem_c*)
    asm("_ZN6List_c7AddItemEP10ListItem_c");
extern "C" int32 stub_AddItem(void* p, ListItem_c* item) {
    auto* list = static_cast<List_c*>(p);
    ListItem_c* old = list->m_head;
    list->m_head = item;
    item->m_prev = nullptr;
    item->m_next = old;
    if (old)
        old->m_prev = item;
    else
        list->m_tail = item;
    return list->m_numItems++;
}
extern "C" int32 stub_RemoveItem(void*, ListItem_c*)
    asm("_ZN6List_c10RemoveItemEP10ListItem_c");
extern "C" int32 stub_RemoveItem(void* p, ListItem_c* item) {
    auto* list = static_cast<List_c*>(p);
    if (item->m_next)
        item->m_next->m_prev = item->m_prev;
    else
        list->m_tail = item->m_prev;
    if (item->m_prev)
        item->m_prev->m_next = item->m_next;
    else
        list->m_head = item->m_next;
    return list->m_numItems--;
}
extern "C" ListItem_c* stub_RemoveHead(void*)
    asm("_ZN6List_c10RemoveHeadEv");
extern "C" ListItem_c* stub_RemoveHead(void* p) {
    auto* list = static_cast<List_c*>(p);
    ListItem_c* item = list->m_head;
    if (!item)
        return nullptr;
    if (item == list->m_tail) {
        list->m_tail = nullptr;
        list->m_head = nullptr;
    } else {
        list->m_head = item->m_next;
        if (list->m_head)
            list->m_head->m_prev = nullptr;
    }
    list->m_numItems--;
    return item;
}
extern "C" int32 stub_RemoveAll(void*) asm("_ZN6List_c9RemoveAllEv");
extern "C" int32 stub_RemoveAll(void* p) {
    auto* list = static_cast<List_c*>(p);
    list->m_head = list->m_tail = nullptr;
    list->m_numItems = 0;
    return 0;
}

// ---- strong stubs: camera + IK tasks ----
extern "C" alignas(8) uint8 stub_TheCamera[0x900] asm("TheCamera");
alignas(8) uint8 stub_TheCamera[0x900] = {};

extern "C" void* stub_CTaskNew(std::size_t) asm("_ZN5CTasknwEm");
extern "C" void* stub_CTaskNew(std::size_t size) {
    lastAllocSize = size;
    void* p = std::calloc(1, size);
    return p;
}
extern "C" void stub_IKMgrCtor(void*)
    asm("_ZN20CTaskSimpleIKManagerC1Ev");
extern "C" void stub_IKMgrCtor(void*) { ikMgrCtorCalls++; }
extern "C" void* stub_GetTaskAtSlot(void*, int32)
    asm("_ZN20CTaskSimpleIKManager13GetTaskAtSlotEi");
extern "C" void* stub_GetTaskAtSlot(void* mgr, int32 slot) {
    getTaskAtSlotLastThis = mgr;
    if (!mgr)
        return nullptr; // original would deref null (quirk)
    return static_cast<void**>(mgr)[slot];
}
extern "C" void stub_AddIKChainTask(void*, void*, int32)
    asm("_ZN20CTaskSimpleIKManager14AddIKChainTaskEP18CTaskSimpleIKChaini");
extern "C" void stub_AddIKChainTask(void* mgr, void* task,
                                    int32 slot) {
    addChainTaskSlot = slot;
    static_cast<void**>(mgr)[slot] = task;
}
extern "C" void stub_BlendOut(void*, int32)
    asm("_ZN18CTaskSimpleIKChain8BlendOutEi");
extern "C" void stub_BlendOut(void*, int32 time) {
    blendOutCalls++;
    blendOutTime = time;
}
extern "C" IKChain_c* stub_GetIKChain(void*)
    asm("_ZN18CTaskSimpleIKChain10GetIKChainEv");
extern "C" IKChain_c* stub_GetIKChain(void*) { return stubChain; }
extern "C" void stub_LookCtor(void*, char*, CEntity*, int32, int32,
                              RwV3d, bool8, float, int32, int32)
    asm("_ZN19CTaskSimpleIKLookAtC1EPcP7CEntityii5RwV3dhfii");
extern "C" void stub_LookCtor(void* task, char*, CEntity*, int32,
                              int32, RwV3d offset, bool8 keep,
                              float, int32, int32 priority) {
    lookCtorCalls++;
    lookCtorOffset = offset;
    static_cast<uint8*>(task)[0x6C] = keep;
    static_cast<int8*>(task)[0x6D] = static_cast<int8>(priority);
}
extern "C" void stub_LookUpdate(void*, char*, CPed*, CEntity*,
                                int32, int32, RwV3d, bool8, float,
                                int32, int32)
    asm("_ZN19CTaskSimpleIKLookAt16UpdateLookAtInfoEPcP4CPedP7CEntityii5RwV3dhfii");
extern "C" void stub_LookUpdate(void*, char*, CPed*, CEntity*,
                                int32, int32, RwV3d, bool8 keep,
                                float, int32, int32) {
    lookUpdateCalls++;
    lookUpdateKeep = keep;
}
extern "C" CEntity* stub_GetLookAtEntity(void*)
    asm("_ZN19CTaskSimpleIKLookAt15GetLookAtEntityEv");
extern "C" CEntity* stub_GetLookAtEntity(void*) {
    return lookEntity;
}
CVector stub_GetLookAtOffset(void*)
    asm("_ZN19CTaskSimpleIKLookAt15GetLookAtOffsetEv");
CVector stub_GetLookAtOffset(void*) {
    return CVector(1.0f, 2.0f, 3.0f);
}
extern "C" void stub_PointCtor(void*, char*, int32, CEntity*,
                               int32, RwV3d, float, int32)
    asm("_ZN21CTaskSimpleIKPointArmC1EPciP7CEntityi5RwV3dfi");
extern "C" void stub_PointCtor(void*, char*, int32, CEntity*,
                               int32, RwV3d, float, int32) {
    pointCtorCalls++;
}
extern "C" void stub_PointUpdate(void*, char*, CEntity*, int32,
                                 RwV3d, float, int32)
    asm("_ZN21CTaskSimpleIKPointArm18UpdatePointArmInfoEPcP7CEntityi5RwV3dfi");
extern "C" void stub_PointUpdate(void*, char*, CEntity*, int32,
                                 RwV3d, float, int32) {
    pointUpdateCalls++;
}

// ---- fake ped ----
alignas(8) static uint8 pedBuf[0x700];
alignas(8) static uint8 intelBuf[0x100];
alignas(8) static uint8 clumpBuf[0x40];

static CPed* FakePed(float x = 0.0f) {
    std::memset(pedBuf, 0, sizeof(pedBuf));
    std::memset(intelBuf, 0, sizeof(intelBuf));
    *reinterpret_cast<void**>(pedBuf + 0x20) = clumpBuf;
    *reinterpret_cast<void**>(pedBuf + 0x538) = intelBuf;
    *reinterpret_cast<RwV3d*>(pedBuf + 0x8) = {x, 0.0f, 0.0f};
    return reinterpret_cast<CPed*>(pedBuf);
}
static void SetCamMode(uint16 mode) {
    *reinterpret_cast<uint16*>(stub_TheCamera + 0x80C) = mode;
}

int main() {
    CPed* ped = FakePed();
    char name[] = "test";

    // Ctor/Init/Add/Remove/pool order (AddItem prepends).
    {
        IKChainManager_c mgr;
        CHECK(mgr.m_ikChainPool.m_numItems == 0);
        CHECK(mgr.Init() == 1);
        CHECK(mgr.m_ikChainPool.m_numItems == 32);
        CHECK(mgr.m_ikChainPool.m_head == &mgr.m_ikChains[31]);
        IKChain_c* chain = mgr.AddIKChain(
            name, 2, ped, 1, {}, 0, nullptr, -1, {}, 1.0f, 3);
        CHECK(chain == &mgr.m_ikChains[31]);
        CHECK(mgr.m_ikChainList.m_numItems == 1);
        CHECK(mgr.m_ikChainPool.m_numItems == 31);
        chainInitResult = 0;
        CHECK(mgr.AddIKChain(name, 0, ped, 1, {}, 0, nullptr, -1,
                             {}, 1.0f, 3) == nullptr);
        CHECK(mgr.m_ikChainPool.m_numItems == 31);
        CHECK(mgr.m_ikChainPool.m_head == &mgr.m_ikChains[30]);
        chainInitResult = 1;
        int exits = chainExitCalls;
        mgr.RemoveIKChain(chain);
        CHECK(chainExitCalls == exits + 1);
        CHECK(mgr.m_ikChainList.m_numItems == 0);
        CHECK(mgr.m_ikChainPool.m_numItems == 32);
        // Reset: exit actives, re-pool all.
        mgr.AddIKChain(name, 0, ped, 1, {}, 0, nullptr, -1, {},
                       1.0f, 3);
        mgr.AddIKChain(name, 1, ped, 1, {}, 0, nullptr, -1, {},
                       1.0f, 3);
        exits = chainExitCalls;
        mgr.Reset();
        CHECK(chainExitCalls == exits + 2);
        CHECK(mgr.m_ikChainList.m_numItems == 0);
        CHECK(mgr.m_ikChainPool.m_numItems == 32);
        // Exit alone leaves pool drained of actives.
        mgr.AddIKChain(name, 0, ped, 1, {}, 0, nullptr, -1, {},
                       1.0f, 3);
        mgr.Exit();
        CHECK(mgr.m_ikChainList.m_numItems == 0);
        CHECK(mgr.m_ikChainPool.m_numItems == 0);
        CHECK(mgr.AddIKChain(name, 0, ped, 1, {}, 0, nullptr, -1,
                             {}, 1.0f, 3) == nullptr);
    }

    // Update: slot order, scan-code wrap, RpHAnim dedupe.
    {
        ped = FakePed();
        IKChainManager_c mgr;
        mgr.Init();
        IKChain_c* c1 = mgr.AddIKChain(name, 1, ped, 1, {}, 0,
                                       nullptr, -1, {}, 1.0f, 3);
        IKChain_c* a = mgr.AddIKChain(name, 0, ped, 1, {}, 0,
                                      nullptr, -1, {}, 1.0f, 3);
        IKChain_c* b = mgr.AddIKChain(name, 0, ped, 1, {}, 0,
                                      nullptr, -1, {}, 1.0f, 3);
        stub_scanCode = 0xFFFE;
        clearScanCalls = updateRpHAnimCalls = chainUpdateCalls = 0;
        mgr.Update(0.5f);
        // slot0: scan 0xFFFF, slot1: clear+1, slot2: 2, slot3: 3
        CHECK(clearScanCalls == 1);
        CHECK(stub_scanCode == 3);
        CHECK(chainUpdateCalls == 3);
        // list order is b,a,c1; slot0 first (b,a), then c1
        CHECK(chainUpdateOrder[0] == b);
        CHECK(chainUpdateOrder[1] == a);
        CHECK(chainUpdateOrder[2] == c1);
        // same ped: once in slot0, once in slot1
        CHECK(updateRpHAnimCalls == 2);
        CHECK(*reinterpret_cast<uint16*>(pedBuf + 0x48) == 1);
    }

    // CanAccept / CanAcceptLookAt gates.
    {
        ped = FakePed(30.0f);
        IKChainManager_c mgr;
        SetCamMode(0);
        CHECK(mgr.CanAccept(ped, 20.0f) == 0);
        CHECK(mgr.CanAccept(ped, 30.0f) == 1);
        CHECK(mgr.CanAccept(ped, 999.0f) == 1);
        SetCamMode(7);
        CHECK(mgr.CanAccept(ped, 1.0f) == 1);
        SetCamMode(0);
        pedAlive = false;
        CHECK(mgr.CanAccept(ped, 999.0f) == 0);
        pedAlive = true;
        pedOnScreen = false;
        CHECK(mgr.CanAccept(ped, 999.0f) == 0);
        pedOnScreen = true;
        *reinterpret_cast<void**>(pedBuf + 0x20) = nullptr;
        CHECK(mgr.CanAccept(ped, 999.0f) == 0);
        *reinterpret_cast<void**>(pedBuf + 0x20) = clumpBuf;

        CHECK(mgr.CanAcceptLookAt(ped) == 0); // 30 > 20 units
        ped = FakePed(10.0f);
        CHECK(mgr.CanAcceptLookAt(ped) == 1);
        assocAnimId = 0x12C;
        CHECK(mgr.CanAcceptLookAt(ped) == 0);
        assocAnimId = 0;
        pedBuf[0x698] |= 0x10;
        CHECK(mgr.CanAcceptLookAt(ped) == 0);
        pedBuf[0x698] &= ~0x10;
        // bDontAcceptIKLookAts: no manager -> 0; with look
        // task -> BlendOut(250) and still 0.
        pedBuf[0x58E] |= 0x40;
        CHECK(mgr.CanAcceptLookAt(ped) == 0);
        mgr.LookAt(name, ped, nullptr, 1000, 5, nullptr, 1, 0.25f,
                   500, 3, 1); // force creates manager+task
        int blends = blendOutCalls;
        CHECK(mgr.CanAcceptLookAt(ped) == 0);
        CHECK(blendOutCalls == blends + 1);
        CHECK(blendOutTime == 250);
        pedBuf[0x58E] &= ~0x40;
    }

    // LookAt create/update/priority/keepHeadStill + queries.
    {
        ped = FakePed();
        IKChainManager_c mgr;
        CHECK(mgr.IsLooking(ped) == 0);
        CHECK(mgr.GetLookAtEntity(ped) == nullptr);
        CVector off(9.0f, 9.0f, 9.0f);
        mgr.GetLookAtOffset(ped, &off);
        CHECK(off.x == 0.0f && off.y == 0.0f && off.z == 0.0f);
        int ctors = ikMgrCtorCalls;
        mgr.LookAt(name, ped, nullptr, 1000, 5, nullptr, 1, 0.25f,
                   500, 3, 0);
        CHECK(ikMgrCtorCalls == ctors + 1);
        CHECK(lastAllocSize == 0x70);
        CHECK(addChainTaskSlot == 0);
        CHECK(lookCtorOffset.x == 0.0f);
        CHECK(mgr.IsLooking(ped) == 1);
        lookEntity = reinterpret_cast<CEntity*>(clumpBuf);
        CHECK(mgr.GetLookAtEntity(ped) == lookEntity);
        mgr.GetLookAtOffset(ped, &off);
        CHECK(off.x == 1.0f && off.y == 2.0f && off.z == 3.0f);
        // Higher existing priority (3) beats new 2.
        int updates = lookUpdateCalls;
        mgr.LookAt(name, ped, nullptr, 1000, 5, nullptr, 1, 0.25f,
                   500, 2, 0);
        CHECK(lookUpdateCalls == updates);
        // Equal priority updates; keep = new && old.
        mgr.LookAt(name, ped, nullptr, 1000, 5, nullptr, 1, 0.25f,
                   500, 3, 0);
        CHECK(lookUpdateCalls == updates + 1);
        CHECK(lookUpdateKeep == 1);
        // keepHeadStill 0 vs task 1: blend out, no update.
        int blends = blendOutCalls;
        mgr.LookAt(name, ped, nullptr, 1000, 5, nullptr, 0, 0.25f,
                   500, 3, 0);
        CHECK(lookUpdateCalls == updates + 1);
        CHECK(blendOutCalls == blends + 1);
        CHECK(blendOutTime == 250);
        // Abort forwards blend time.
        mgr.AbortLookAt(ped, 123);
        CHECK(blendOutTime == 123);
    }
    // AbortLookAt quirk: null manager forwarded.
    {
        ped = FakePed();
        IKChainManager_c mgr;
        getTaskAtSlotLastThis = reinterpret_cast<void*>(1);
        mgr.AbortLookAt(ped, 250);
        CHECK(getTaskAtSlotLastThis == nullptr);
    }

    // PointArm create/update, IsArmPointing, Abort, facing.
    {
        ped = FakePed(500.0f);
        IKChainManager_c mgr;
        int ctors = pointCtorCalls;
        mgr.PointArm(name, 0, ped, nullptr, 5, nullptr, 1.0f, 250,
                     100.0f);
        CHECK(pointCtorCalls == ctors); // too far
        ped = FakePed(10.0f);
        mgr.PointArm(name, 1, ped, nullptr, 5, nullptr, 1.0f, 250,
                     100.0f);
        CHECK(pointCtorCalls == ctors + 1);
        CHECK(addChainTaskSlot == 2); // arm 1 -> slot 2
        CHECK(mgr.IsArmPointing(1, ped) == 1);
        CHECK(mgr.IsArmPointing(0, ped) == 0);
        int updates = pointUpdateCalls;
        mgr.PointArm(name, 1, ped, nullptr, 5, nullptr, 1.0f, 250,
                     100.0f);
        CHECK(pointUpdateCalls == updates + 1);
        CHECK(pointCtorCalls == ctors + 1);
        mgr.AbortPointArm(1, ped, 77);
        CHECK(blendOutTime == 77);
        // IsFacingTarget via task chain.
        IKChain_c chain;
        stubChain = &chain;
        chainFacing = 1;
        CHECK(mgr.IsFacingTarget(ped, 2) == 1);
        chainFacing = 0;
        CHECK(mgr.IsFacingTarget(ped, 2) == 0);
        CHECK(mgr.IsFacingTarget(ped, 1) == 0); // empty slot
        ped = FakePed();
        CHECK(mgr.IsFacingTarget(ped, 0) == 0); // no manager
    }

    if (failures == 0)
        std::printf("test_ik_chain_manager: all checks passed\n");
    return failures ? 1 : 0;
}
