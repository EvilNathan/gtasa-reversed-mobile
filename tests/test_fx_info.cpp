// Host tests for FxInfo_c (Fx/FxInfo.cpp). The class
// touches no external symbols, so there is nothing to
// stub: no weak/strong stubs, and no libc/std::/new/delete
// or vtable/typeinfo stubs. The pure-virtual slots are
// overridden by the concrete test derived class below
// (strong, out of line, as a real derived class would).
// vptr is never asserted. Reversed, NOT verified.
#undef NDEBUG
#include <cstdio>
#include <cstring>
#include <new>

#include "../source/game/Fx/FxInfo.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// Concrete derived class to instantiate the abstract base.
class TestFxInfo : public FxInfo_c {
public:
    ~TestFxInfo() override;
    void Load(unsigned long long file, int32 version) override;
    void GetValue(float a, float b, float c, float d, uint8 flag,
                  void* out) override;
};

static int derivedDtorCalls = 0;
static int loadCalls = 0;
static unsigned long long loadFile = 0;
static int32 loadVersion = 0;
static int getValueCalls = 0;
static float getValueSum = 0.0f;
static uint8 getValueFlag = 0;
static void* getValueOut = nullptr;

TestFxInfo::~TestFxInfo() { ++derivedDtorCalls; }
void TestFxInfo::Load(unsigned long long file, int32 version) {
    ++loadCalls;
    loadFile = file;
    loadVersion = version;
}
void TestFxInfo::GetValue(float a, float b, float c, float d,
                          uint8 flag, void* out) {
    ++getValueCalls;
    getValueSum = a + b + c + d;
    getValueFlag = flag;
    getValueOut = out;
}

// noinline so the optimiser cannot fold post-dtor byte
// reads back to the pre-dtor stores.
__attribute__((noinline)) static uint8 ByteAt(const uint8* buf,
                                              int offset) {
    return buf[offset];
}

int main() {
    // No ctor in the original: m_type, m_timeModeParticle
    // and the tail padding stay uninitialised (0xAB
    // sentinel kept); only the vptr is written.
    alignas(16) uint8 storage[sizeof(TestFxInfo)];
    std::memset(storage, 0xAB, sizeof(storage));
    TestFxInfo* info = new (storage) TestFxInfo;
    CHECK(info->m_type == 0xABAB);
    CHECK(info->m_timeModeParticle == 0xAB);
    for (int i = 0xB; i < 0x10; ++i)
        CHECK(ByteAt(storage, i) == 0xAB);

    // Virtual dispatch through the base (Load slot 2,
    // GetValue slot 3) reaches the derived overrides with
    // arguments intact.
    FxInfo_c* base = info;
    base->Load(0x1234, 7);
    CHECK(loadCalls == 1 && loadFile == 0x1234 && loadVersion == 7);
    int out = 0;
    base->GetValue(1.0f, 2.0f, 3.0f, 4.0f, 0x5A, &out);
    CHECK(getValueCalls == 1 && getValueSum == 10.0f);
    CHECK(getValueFlag == 0x5A && getValueOut == &out);

    // Base dtor (D1/D2) is a bare ret: explicit call leaves
    // every byte from m_type on untouched.
    info->m_type = 0x2200;
    info->m_timeModeParticle = 1;
    base->FxInfo_c::~FxInfo_c();
    CHECK(ByteAt(storage, 0x8) == 0x00);
    CHECK(ByteAt(storage, 0x9) == 0x22);
    CHECK(ByteAt(storage, 0xA) == 1);
    for (int i = 0xB; i < 0x10; ++i)
        CHECK(ByteAt(storage, i) == 0xAB);
    CHECK(derivedDtorCalls == 0);

    // Deleting through the base uses the derived D0 (the
    // base D0 trap is unreachable), which runs the derived
    // dtor and then the inert base dtor.
    FxInfo_c* heap = new TestFxInfo;
    heap->m_type = 0x4001;
    heap->m_timeModeParticle = 0;
    delete heap;
    CHECK(derivedDtorCalls == 1);

    if (failures == 0)
        std::printf("test_fx_info: OK\n");
    return failures ? 1 : 0;
}
