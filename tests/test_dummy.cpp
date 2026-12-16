// Host tests for CDummy. No device. The already-reversed
// dependencies (CEntity/CPlaceable bodies in Entity.cpp /
// Placeable.cpp, CPools::ms_pDummyPool in Pools.cpp) are
// stubbed weak below, first and out-of-line, so the strong
// real definitions win if they are ever linked in; the stubs
// are inert apart from the base-ctor state CDummy relies on
// (m_info status bits) and call counters.
#undef NDEBUG
#include <cstdio>
#include <cstring>

#include "../source/game/Core/Dummy.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

#define WEAK __attribute__((weak))

static int g_entityCtor = 0, g_entityDtor = 0;

// --- weak stubs: CPlaceable / CEntity (already reversed) ------
WEAK CPlaceable::CPlaceable() = default;
WEAK CPlaceable::~CPlaceable() = default;

WEAK CEntity::CEntity()
    : m_pRwObject(nullptr), RandomSeed(0), m_nModelIndex(-1),
      pReferences(nullptr), m_pLastRenderedLink(nullptr),
      m_nScanCode(0), m_iplIndex(0), m_areaCode(0), m_pLod(nullptr),
      numLodChildren(0), numLodChildrenRendered(0) {
    ++g_entityCtor;
    std::memset(&m_nFlags, 0, sizeof(m_nFlags));
    m_info.nType = 0;
    m_info.nStatus = 4; // as the real base ctor leaves it
}
WEAK CEntity::~CEntity() { ++g_entityDtor; }
WEAK void CEntity::Add() {}
WEAK void CEntity::Add(const CRect&) {}
WEAK void CEntity::Remove() {}
WEAK void CEntity::SetIsStatic(bool) {}
WEAK void CEntity::SetModelIndex(uint32) {}
WEAK void CEntity::SetModelIndexNoCreate(uint32) {}
WEAK void CEntity::CreateRwObject() {}
WEAK void CEntity::DeleteRwObject() {}
WEAK CRect CEntity::GetBoundRect() const { return CRect(); }
WEAK void CEntity::ProcessControl() {}
WEAK void CEntity::ProcessCollision() {}
WEAK void CEntity::ProcessShift() {}
WEAK bool CEntity::TestCollision(bool) { return false; }
WEAK void CEntity::Teleport(CVector, uint8) {}
WEAK void CEntity::SpecialEntityPreCollisionStuff(CPhysical*, bool,
                                                  bool&, bool&, bool&,
                                                  bool&) {}
WEAK uint8 CEntity::SpecialEntityCalcCollisionSteps(bool&, bool&) {
    return 1;
}
WEAK void CEntity::PreRender() {}
WEAK void CEntity::Render() {}
WEAK bool CEntity::SetupLighting() { return false; }
WEAK void CEntity::RemoveLighting(bool) {}
WEAK void CEntity::FlagToDestroyWhenNextProcessed() {}

// --- weak stub: dummy pool pointer (Pools.cpp owns it) --------
WEAK CDummyPool* CPools::ms_pDummyPool = nullptr;

namespace {

constexpr int32 kSlots = 4;
alignas(CDummy) char g_storage[kSlots * sizeof(CDummy)];
uint8 g_flags[kSlots];
CDummyPool g_pool;

void ResetPool(int32 freeIndex) {
    std::memset(g_storage, 0, sizeof(g_storage));
    for (int32 i = 0; i < kSlots; ++i)
        g_flags[i] = 0x80; // free, generation 0
    g_pool.m_aStorage = reinterpret_cast<CDummy*>(g_storage);
    g_pool.m_aFlags = g_flags;
    g_pool.m_nSize = kSlots;
    g_pool.m_nFreeIndex = freeIndex;
    g_pool.m_bOwnsArrays = false;
    g_pool.m_bDealWithNoMemory = false;
    CPools::ms_pDummyPool = &g_pool;
}

int32 SlotOf(void* ptr) {
    return static_cast<int32>(
        (static_cast<char*>(ptr) - g_storage) / sizeof(CDummy));
}

} // namespace

int main() {
    CHECK(sizeof(CDummy) == 0x60);
    CHECK(sizeof(CDummy) == sizeof(CEntity));

    // Ctor: base runs once, type becomes 5, status preserved.
    {
        const int before = g_entityCtor;
        CDummy dummy;
        CHECK(g_entityCtor == before + 1);
        CHECK(dummy.GetType() == 5);
        CHECK(dummy.GetIsTypeDummy());
        CHECK(dummy.GetStatus() == 4);
        CHECK(dummy.m_nModelIndex == -1);
    }

    // operator new: scan starts at m_nFreeIndex + 1 (slot 0 is
    // skipped on the first pass when the hint is 0), the size
    // argument is ignored, claiming bumps the generation.
    ResetPool(0);
    void* a = CDummy::operator new(1);
    CHECK(SlotOf(a) == 1);
    CHECK(g_pool.m_nFreeIndex == 1);
    CHECK(g_flags[1] == 0x01); // occupied, generation 0 -> 1
    void* b = CDummy::operator new(9999);
    CHECK(SlotOf(b) == 2);
    CHECK(g_flags[2] == 0x01);

    // operator delete: frees the slot, keeps the generation,
    // pulls the hint back to the freed slot.
    CDummy::operator delete(a);
    CHECK(g_flags[1] == 0x81);
    CHECK(g_pool.m_nFreeIndex == 1);
    // Deleting a slot past the hint does not move the hint.
    CDummy::operator delete(b);
    CHECK(g_flags[2] == 0x81);
    CHECK(g_pool.m_nFreeIndex == 1);

    // Rescan from hint + 1: slot 2 again, generation 1 -> 2.
    void* c = CDummy::operator new(sizeof(CDummy));
    CHECK(SlotOf(c) == 2);
    CHECK(g_flags[2] == 0x02);

    // Wrap: fill the rest, then allocation wraps to slot 0.
    void* d = CDummy::operator new(sizeof(CDummy));
    CHECK(SlotOf(d) == 3);
    void* e = CDummy::operator new(sizeof(CDummy));
    CHECK(SlotOf(e) == 0);
    CHECK(g_pool.m_nFreeIndex == 0);

    // Full pool (slot 1 still free? no: a was freed, never
    // reclaimed) — claim it, then the next new wraps once and
    // returns nullptr, leaving the hint at 0.
    void* f = CDummy::operator new(sizeof(CDummy));
    CHECK(SlotOf(f) == 1);
    CHECK(g_flags[1] == 0x02);
    CHECK(CDummy::operator new(sizeof(CDummy)) == nullptr);
    CHECK(g_pool.m_nFreeIndex == 0);

    // Generation wraps 0x7F -> 0 on claim.
    ResetPool(0);
    g_flags[1] = 0xFF; // free, generation 0x7F
    void* g = CDummy::operator new(sizeof(CDummy));
    CHECK(SlotOf(g) == 1);
    CHECK(g_flags[1] == 0x00);

    // new/delete expression: ctor tags the slot, delete runs
    // the base dtor and frees the slot back to the pool.
    ResetPool(0);
    const int ctorBefore = g_entityCtor;
    const int dtorBefore = g_entityDtor;
    CDummy* dummy = new CDummy();
    CHECK(SlotOf(dummy) == 1);
    CHECK(dummy->GetType() == 5);
    CHECK(g_entityCtor == ctorBefore + 1);
    delete dummy;
    CHECK(g_entityDtor == dtorBefore + 1);
    CHECK(g_flags[1] == 0x81);
    CHECK(g_pool.m_nFreeIndex == 1);

    // Deleting through the base pointer reaches CDummy's
    // deleting destructor and the pool free.
    CDummy* dummy2 = new CDummy();
    CHECK(SlotOf(dummy2) == 2);
    CEntity* base = dummy2;
    delete base;
    CHECK(g_flags[2] == 0x81);
    CHECK(g_pool.m_nFreeIndex == 2);

    if (failures == 0)
        std::printf("test_dummy: all checks passed\n");
    return failures ? 1 : 0;
}
