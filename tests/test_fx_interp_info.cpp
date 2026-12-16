// Host tests for FxInterpInfo_c (Fx/FxInterpInfo.cpp).
// The class touches no external symbols, so there is
// nothing to stub: no weak/strong stubs, and no
// libc/std::/new/delete or vtable/typeinfo stubs. The
// pure-virtual Load is overridden by the concrete test
// derived class below (strong, out of line, as a real
// derived class would). vptr is never asserted.
// Reversed, NOT verified.
#undef NDEBUG
#include <cstdio>
#include <cstring>
#include <new>

#include "../source/game/Fx/FxInterpInfo.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// Concrete derived class to instantiate the abstract base.
class TestInterp : public FxInterpInfo_c {
public:
    static unsigned long long loadFile;
    static int loadCalls;

    void Load(unsigned long long file) override;
};
unsigned long long TestInterp::loadFile = 0;
int TestInterp::loadCalls = 0;
void TestInterp::Load(unsigned long long file) {
    loadFile = file;
    ++loadCalls;
}
VALIDATE_SIZE(TestInterp, 0x18);

// noinline so the optimiser cannot fold post-dtor byte
// reads back to the pre-dtor stores.
__attribute__((noinline)) static uint8 ByteAt(const uint8* buf,
                                              int offset) {
    return buf[offset];
}

int main() {
    // Ctor zeroes m_looped/m_times only (vptr not asserted);
    // m_numKeys/m_numAttribs and padding keep their poison.
    {
        alignas(16) uint8 buf[0x18];
        std::memset(buf, 0xAB, sizeof(buf));
        // No () here: value-initialisation would zero the
        // whole object before the ctor.
        TestInterp* info = new (buf) TestInterp;
        CHECK(info->m_looped == 0);
        CHECK(info->m_times == nullptr);
        CHECK(info->m_numKeys == static_cast<int8>(0xAB));
        CHECK(info->m_numAttribs == static_cast<int8>(0xAB));
        for (int i = 0x0B; i < 0x10; ++i)
            CHECK(buf[i] == 0xAB);
        info->~TestInterp();
    }

    // Dtor is empty: every field, m_times included, keeps
    // its bytes (pool memory is not freed or cleared).
    {
        alignas(16) uint8 buf[0x18];
        TestInterp* info = new (buf) TestInterp;
        uint16 sentinel = 0;
        info->m_looped = 1;
        info->m_numKeys = 7;
        info->m_numAttribs = 3;
        info->m_times = &sentinel; // never dereferenced
        info->~TestInterp();
        CHECK(ByteAt(buf, 0x08) == 1);
        CHECK(ByteAt(buf, 0x09) == 7);
        CHECK(ByteAt(buf, 0x0A) == 3);
        uint16* timesAfter = nullptr;
        std::memcpy(&timesAfter, buf + 0x10, sizeof(timesAfter));
        CHECK(timesAfter == &sentinel);
    }

    // Load dispatches through the base pointer (slot 2)
    // with the u_native argument intact.
    {
        TestInterp info;
        FxInterpInfo_c* base = &info;
        base->Load(0x123456789ULL);
        CHECK(TestInterp::loadCalls == 1);
        CHECK(TestInterp::loadFile == 0x123456789ULL);
    }

    // Deleting through the base pointer runs the derived
    // deleting dtor (slots 0/1), never the base D0 trap.
    delete static_cast<FxInterpInfo_c*>(new TestInterp);

    if (failures == 0)
        std::printf("test_fx_interp_info: OK\n");
    return failures ? 1 : 0;
}
