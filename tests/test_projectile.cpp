// Host tests for CProjectile (reversed, NOT verified on device).
// Externals already reversed in other TUs get weak stubs here
// (strong definitions there win when linked into the full lib);
// the recording checks below only run when the weak stubs are
// the ones actually called. Build with -fno-rtti: the original
// binary carries no typeinfo for this hierarchy.

#include "../source/game/Objects/Projectile.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>

#undef NDEBUG
static int failures;
#define CHECK(cond)                                                        \
    do {                                                                   \
        if (!(cond)) {                                                     \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            failures++;                                                    \
        }                                                                  \
    } while (0)

// ---- recording weak stubs (reversed elsewhere) --------------------------
static char g_order[16];
static int g_orderLen;
static void note(char c) { g_order[g_orderLen++] = c; g_order[g_orderLen] = 0; }
static bool g_setIsStaticArg = true;
static uint32 g_modelIndexArg;
static int g_deleteCalls;
static std::size_t g_newSize;

__attribute__((weak)) void stub_objectCtor(void* self)
    asm("_ZN7CObjectC2Ev");
__attribute__((weak)) void stub_objectCtor(void* self) {
    note('C');
    std::memset(self, 0, sizeof(CObject));
    CObject* o = static_cast<CObject*>(self);
    o->m_nFlags.bdummy = 0xA5A5A5A5u;      // must survive the OR
    o->m_nFlags.bIsVisible = 1;             // must survive the OR
    o->m_nPhysicalFlags.bExtraHeavy = 1;    // must survive the OR
    o->m_fMass = -1.0f;
    o->ObjectCreatedBy = 0;
}
__attribute__((weak)) void stub_objectDtor(void*) asm("_ZN7CObjectD2Ev");
__attribute__((weak)) void stub_objectDtor(void*) { note('D'); }
__attribute__((weak)) void stub_setIsStatic(void*, bool v)
    asm("_ZN7CObject11SetIsStaticEb");
__attribute__((weak)) void stub_setIsStatic(void*, bool v) {
    note('S');
    g_setIsStaticArg = v;
}
__attribute__((weak)) void stub_setModelIndex(void*, uint32 v)
    asm("_ZN7CEntity13SetModelIndexEj");
__attribute__((weak)) void stub_setModelIndex(void*, uint32 v) {
    note('M');
    g_modelIndexArg = v;
}
__attribute__((weak)) void* stub_objectNew(std::size_t size)
    asm("_ZN7CObjectnwEm");
__attribute__((weak)) void* stub_objectNew(std::size_t size) {
    g_newSize = size;
    return std::malloc(size);
}
__attribute__((weak)) void stub_objectDelete(void* p) asm("_ZN7CObjectdlEPv");
__attribute__((weak)) void stub_objectDelete(void* p) {
    g_deleteCalls++;
    std::free(p);
}

// ---- weak inert stubs for the remaining vtable slots --------------------
#define STUB(mangled)                                                      \
    extern "C" __attribute__((weak)) void stub_##mangled()                 \
        asm(#mangled);                                                     \
    extern "C" __attribute__((weak)) void stub_##mangled() {}
STUB(_ZN7CEntity3AddERK5CRect)
STUB(_ZN7CEntity14DeleteRwObjectEv)
STUB(_ZN7CEntity21SetModelIndexNoCreateEj)
STUB(_ZN7CEntity30FlagToDestroyWhenNextProcessedEv)
STUB(_ZN7CObject13SetupLightingEv)
STUB(_ZN7CObject14CreateRwObjectEv)
STUB(_ZN7CObject14ProcessControlEv)
STUB(_ZN7CObject14RemoveLightingEb)
STUB(_ZN7CObject30SpecialEntityPreCollisionStuffEP9CPhysicalbRbS2_S2_S2_)
STUB(_ZN7CObject31SpecialEntityCalcCollisionStepsERbS0_)
STUB(_ZN7CObject6RenderEv)
STUB(_ZN7CObject8TeleportE7CVectorh)
STUB(_ZN7CObject9PreRenderEv)
STUB(_ZN9CPhysical3AddEv)
STUB(_ZN9CPhysical6RemoveEv)
STUB(_ZN9CPhysical12ProcessShiftEv)
STUB(_ZN9CPhysical13TestCollisionEb)
STUB(_ZN9CPhysical16ProcessCollisionEv)
STUB(_ZNK9CPhysical12GetBoundRectEv)
#undef STUB

static uint32 floatBits(float f) {
    uint32 u;
    std::memcpy(&u, &f, sizeof(u));
    return u;
}

extern void* StubModelInfoPtrs[] asm("_ZN10CModelInfo16ms_modelInfoPtrsE");

int main() {
    // When linked against the full lib the real CEntity::SetModelIndex
    // runs and dereferences ms_modelInfoPtrs[index]; give it a zeroed
    // fake model info (flags 0) for the indices used below.
    alignas(16) static char fakeModel[512];
    static void* fakeVtable[16];
    for (auto& slot : fakeVtable)
        slot = reinterpret_cast<void*>(+[]() -> void* { return nullptr; });
    *reinterpret_cast<void**>(fakeModel) = fakeVtable;
    StubModelInfoPtrs[1234] = fakeModel;
    StubModelInfoPtrs[7] = fakeModel;
    gMatrixList.Init(4); // real CPhysical ctor allocates a static matrix
    CHECK(sizeof(CProjectile) == 0x1F8);
    CHECK(sizeof(CProjectile) == sizeof(CObject));

    alignas(16) static char buf[sizeof(CProjectile)];
    // ::new: CObject's operator-new overloads hide placement new.
    CProjectile* p = ::new (buf) CProjectile(1234);

    // Physics constants, exact bits (buoyancy quirk: one ulp
    // above 0.0008f).
    CHECK(floatBits(p->m_fBuoyancyConstant) == 0x3A51B718u);
    CHECK(p->m_fMass == 1.0f);
    CHECK(p->m_fTurnMass == 1.0f);
    CHECK(floatBits(p->m_fAirResistance) == 0x3F7FFF58u);
    CHECK(p->m_fElasticity == 0.75f);
    CHECK(p->m_nFlags.bTunnelTransition == 1);
    CHECK(p->m_nPhysicalFlags.bIgnoresExplosions == 1);
    CHECK(p->ObjectCreatedBy == 5);

    if (g_orderLen > 0) { // weak stubs ran (standalone link)
        CHECK(std::strcmp(g_order, "CSM") == 0);
        CHECK(g_setIsStaticArg == false);
        CHECK(g_modelIndexArg == 1234u);
        CHECK(p->m_nFlags.bdummy == 0xA5A5A5A5u);
        CHECK(p->m_nFlags.bIsVisible == 1);
        CHECK(p->m_nPhysicalFlags.bExtraHeavy == 1);
    }

    // Real CObject dtor needs the object pool (not initialised on
    // host); only destruct on the weak-stub standalone link.
    if (g_orderLen > 0) {
        p->~CProjectile();
        CHECK(std::strcmp(g_order, "CSMD") == 0);
    }

    // Heap path uses inherited CObject::operator new/delete (D0);
    // the real operator new needs the object pool, so this part
    // only runs on the weak-stub standalone link.
    if (g_orderLen > 0) {
        g_orderLen = 0;
        g_order[0] = 0;
        CProjectile* q = new CProjectile(7);
        CHECK(g_modelIndexArg == 7u);
        CHECK(g_newSize == sizeof(CProjectile));
        delete q;
        CHECK(std::strcmp(g_order, "CSMD") == 0);
        CHECK(g_deleteCalls == 1);
    }

    if (failures == 0)
        std::printf("test_projectile: all checks passed\n");
    return failures ? 1 : 0;
}
