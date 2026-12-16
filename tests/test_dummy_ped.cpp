// Host tests for CDummyPed (reversed, NOT verified on
// device). Already-reversed dependencies (CDummy in
// Core/Dummy.cpp, CEntity/CPlaceable in Entity.cpp/
// Placeable.cpp) are stubbed weak below, declared weak
// before their out-of-line definitions, so the strong real
// definitions win at integration. The stubs are real member
// definitions (not asm-label free functions), so the base
// vtables/typeinfos arrive via vague linkage — no explicit
// vtable/typeinfo, libc/libm/std:: or global new/delete
// stubs. vptr is never asserted.
#include "../source/game/Peds/DummyPed.h"
#include "../source/game/Peds/PedType.h" // ePedType values

#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <new>

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { \
    std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); \
    failures++; } } while (0)

#define WEAK __attribute__((weak))

static int cntPlaceableCtor, cntPlaceableDtor;
static int cntEntityCtor, cntEntityDtor;
static int cntDummyCtor, cntDummyDtor, cntDummyNew, cntDummyDelete;
static std::size_t lastNewSize;
static void* lastDeletePtr;
alignas(16) static unsigned char poolStorage[sizeof(CDummyPed)];

static void resetCounts() {
    cntPlaceableCtor = cntPlaceableDtor = 0;
    cntEntityCtor = cntEntityDtor = 0;
    cntDummyCtor = cntDummyDtor = cntDummyNew = cntDummyDelete = 0;
    lastNewSize = 0;
    lastDeletePtr = nullptr;
}

// ---- CPlaceable (reversed; weak stubs) ----
WEAK CPlaceable::CPlaceable() { cntPlaceableCtor++; }
WEAK CPlaceable::~CPlaceable() { cntPlaceableDtor++; }

// ---- CEntity (reversed; weak stubs) ----
// Mirrors the state the real base ctor leaves that CDummy
// relies on (m_info status bits), as in test_dummy.cpp.
WEAK CEntity::CEntity()
    : m_pRwObject(nullptr), RandomSeed(0), m_nModelIndex(-1),
      pReferences(nullptr), m_pLastRenderedLink(nullptr),
      m_nScanCode(0), m_iplIndex(0), m_areaCode(0), m_pLod(nullptr),
      numLodChildren(0), numLodChildrenRendered(0) {
    cntEntityCtor++;
    std::memset(&m_nFlags, 0, sizeof(m_nFlags));
    m_info.nType = 0;
    m_info.nStatus = 4;
}
WEAK CEntity::~CEntity() { cntEntityDtor++; }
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

// ---- CDummy (reversed; weak stubs) ----
// Ctor/dtor mirror Dummy.cpp's observable behaviour (type 5,
// status preserved); operator new/delete only record the
// call and hand back fixed storage (the real pool scan/free
// is covered by test_dummy.cpp).
WEAK CDummy::CDummy() {
    cntDummyCtor++;
    SetType(5); // dummy
}
WEAK CDummy::~CDummy() { cntDummyDtor++; }
WEAK void* CDummy::operator new(std::size_t size) noexcept {
    cntDummyNew++;
    lastNewSize = size;
    return poolStorage;
}
WEAK void CDummy::operator delete(void* ptr) {
    cntDummyDelete++;
    lastDeletePtr = ptr;
}

int main() {
    // ---- layout (DWARF TERAMATI) ----
    CHECK(sizeof(CDummyPed) == 0x68);
    CHECK(sizeof(CDummy) == 0x60);
    CHECK(offsetof(CDummyPed, m_nPedType) == 0x5C);
    CHECK(offsetof(CDummyPed, m_nPedOccupation) == 0x60);

    // ---- ctor: CDummy() only; members left untouched ----
    resetCounts();
    {
        alignas(16) unsigned char buf[sizeof(CDummyPed)];
        std::memset(buf, 0xAB, sizeof(buf));
        CDummyPed* ped = ::new (buf) CDummyPed();
        CHECK(cntDummyCtor == 1);
        CHECK(cntEntityCtor == 1);
        CHECK(cntPlaceableCtor == 1);
        // Type 5 from CDummy's ctor, status bits preserved.
        CHECK(ped->GetType() == 5);
        CHECK(ped->GetIsTypeDummy());
        CHECK(ped->GetStatus() == 4);
        // Quirk: neither own member is initialised — the
        // 0xAB fill survives construction.
        CHECK(static_cast<uint32>(ped->m_nPedType) == 0xABABABABu);
        CHECK(ped->m_nPedOccupation == 0xABABABABu);

        // Inline accessors round-trip both members.
        ped->SetPedType(PEDTYPE_CIVMALE);
        CHECK(ped->GetPedType() == PEDTYPE_CIVMALE);
        CHECK(ped->m_nPedType == PEDTYPE_CIVMALE);
        ped->SetPedOccupation(0xDEADBEEFu);
        CHECK(ped->GetPedOccupation() == 0xDEADBEEFu);
        // Writing one member does not disturb the other, nor
        // m_info in the base tail just below m_nPedType.
        ped->SetPedType(PEDTYPE_COP);
        CHECK(ped->GetPedOccupation() == 0xDEADBEEFu);
        CHECK(ped->GetType() == 5);
        CHECK(ped->GetStatus() == 4);

        ped->~CDummyPed();
        // Dtor forwards to CDummy (and on to CEntity/
        // CPlaceable), no operator delete.
        CHECK(cntDummyDtor == 1);
        CHECK(cntEntityDtor == 1);
        CHECK(cntPlaceableDtor == 1);
        CHECK(cntDummyDelete == 0);
    }

    // ---- new/delete: inherited CDummy pool pair ----
    resetCounts();
    {
        CDummyPed* ped = new CDummyPed();
        CHECK(cntDummyNew == 1);
        // The requested size is the full 0x68 even though the
        // real CDummy pool stride is 0x60 (quirk INFERENSI,
        // see DummyPed.h); the stub hands back fixed storage.
        CHECK(lastNewSize == sizeof(CDummyPed));
        CHECK(static_cast<void*>(ped) ==
              static_cast<void*>(poolStorage));
        CHECK(cntDummyCtor == 1);
        ped->SetPedType(PEDTYPE_GANG1);
        ped->SetPedOccupation(7);
        CHECK(ped->GetPedType() == PEDTYPE_GANG1);
        CHECK(ped->GetPedOccupation() == 7u);

        delete ped; // D0: ~CDummyPed + CDummy::operator delete
        CHECK(cntDummyDtor == 1);
        CHECK(cntEntityDtor == 1);
        CHECK(cntDummyDelete == 1);
        CHECK(lastDeletePtr == static_cast<void*>(poolStorage));
    }

    // ---- deleting through the base (virtual dtor slot) ----
    resetCounts();
    {
        CDummy* base = new CDummyPed();
        CHECK(cntDummyNew == 1);
        delete base;
        CHECK(cntDummyDtor == 1);
        CHECK(cntDummyDelete == 1);
    }

    if (failures == 0)
        std::printf("test_dummy_ped: all checks passed\n");
    return failures ? 1 : 0;
}
