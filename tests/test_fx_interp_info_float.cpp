// Host tests for FxInterpInfoFloat_c (Fx/FxInterpInfoFloat.cpp).
// Symbols already reversed elsewhere (g_fxMan, FxMemoryPool_c::
// GetMem) are stubbed weak at the front, out-of-line; the
// not-yet-reversed base FxInterpInfo_c ctor/dtor and ReadLine
// are stubbed strong. No libc/std::/new/delete or vtable/
// typeinfo stubs. Reversed, NOT verified.
#undef NDEBUG
#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>

#include "../source/game/Fx/FxInterpInfoFloat.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)
#define CHECK_NEAR(a, b) CHECK(std::fabs((a) - (b)) < 0.001f)

// ---- weak stubs: already reversed elsewhere ----
__attribute__((weak)) alignas(16) uint8 g_fxManStorage[0x118]
    asm("g_fxMan");

static uint8 poolBuffer[1024];
static int poolUsed = 0;
static int getMemCalls = 0;
static void* getMemPool[8];
static int32 getMemSize[8];
static int32 getMemAlign[8];

__attribute__((weak)) uint8* PoolGetMemStub(void* pool, int32 size,
                                            int32 align)
    asm("_ZN14FxMemoryPool_c6GetMemEii");
__attribute__((weak)) uint8* PoolGetMemStub(void* pool, int32 size,
                                            int32 align) {
    getMemPool[getMemCalls] = pool;
    getMemSize[getMemCalls] = size;
    getMemAlign[getMemCalls] = align;
    ++getMemCalls;
    if (align > 1)
        poolUsed = (poolUsed + align - 1) / align * align;
    uint8* p = poolBuffer + poolUsed;
    poolUsed += size;
    return p;
}

// ---- strong stubs: base not yet reversed, ReadLine unreversed ----
// Matching the original bodies (0x43CE34 zeroes m_looped/m_times
// only; 0x43CE50 dtor empty). Defining the dtor here also emits
// the base vtable/typeinfo naturally.
FxInterpInfo_c::FxInterpInfo_c() : m_looped(0), m_times(nullptr) {}
FxInterpInfo_c::~FxInterpInfo_c() {}

static const char* loadLines[64];
static int loadLineCount = 0;
static int loadLineIndex = 0;
static int readLineCalls = 0;
static unsigned long long readLineFile = 0;
static int32 readLineSize = 0;

uint8 ReadLineStub(unsigned long long file, char* buf, int32 size)
    asm("_Z8ReadLineyPci");
uint8 ReadLineStub(unsigned long long file, char* buf, int32 size) {
    ++readLineCalls;
    readLineFile = file;
    readLineSize = size;
    if (loadLineIndex >= loadLineCount) {
        buf[0] = '\0';
        return 0;
    }
    std::strncpy(buf, loadLines[loadLineIndex++], size - 1);
    buf[size - 1] = '\0';
    return 1;
}

int main() {
    // Ctor zeroes m_looped/m_times/m_keys (vptr not asserted).
    {
        FxInterpInfoFloat_c info;
        CHECK(info.m_looped == 0);
        CHECK(info.m_times == nullptr);
        CHECK(info.m_keys == nullptr);
    }
    // Deleting dtor smoke test.
    delete new FxInterpInfoFloat_c();

    // Curve: times 0/1/2, attrib0 keys 0/10/20, attrib1 100/0/100.
    uint16 times[3] = {0, 256, 512};
    float keys0[3] = {0.0f, 10.0f, 20.0f};
    float keys1[3] = {100.0f, 0.0f, 100.0f};
    float* keys[2] = {keys0, keys1};
    FxInterpInfoFloat_c info;
    info.m_looped = 0;
    info.m_numKeys = 3;
    info.m_numAttribs = 2;
    info.m_times = times;
    info.m_keys = keys;

    float out[2] = {-1.0f, -1.0f};
    info.GetVal(out, 0.5f);
    CHECK_NEAR(out[0], 5.0f);
    CHECK_NEAR(out[1], 50.0f);
    info.GetVal(out, 1.5f);
    CHECK_NEAR(out[0], 15.0f);
    CHECK_NEAR(out[1], 50.0f);
    info.GetVal(out, 2.0f); // at last key: past-the-end branch
    CHECK_NEAR(out[0], 20.0f);
    CHECK_NEAR(out[1], 100.0f);
    info.GetVal(out, 5.0f);
    CHECK_NEAR(out[0], 20.0f);
    info.GetVal(out, -1.0f); // extrapolates before first segment
    CHECK_NEAR(out[0], -10.0f);
    CHECK_NEAR(out[1], 200.0f);
    info.GetVal(out, std::numeric_limits<float>::quiet_NaN());
    // NaN time: fcmp/b.lt is taken for unordered, so
    // interpolation runs and the value is NaN (TERAMATI
    // FxInterpInfoFloat_c::GetVal 0x43CF18).
    CHECK(std::isnan(out[0]));

    // Looped wrap by last key time (2.0), truncating quotient.
    info.m_looped = 1;
    info.GetVal(out, 2.5f);
    CHECK_NEAR(out[0], 5.0f);
    info.GetVal(out, -0.5f); // trunc(-0.25) == 0: no wrap
    CHECK_NEAR(out[0], -5.0f);
    info.m_looped = 0;

    // Single key: first key of every attrib, time ignored.
    info.m_numKeys = 1;
    info.GetVal(out, 99.0f);
    CHECK_NEAR(out[0], 0.0f);
    CHECK_NEAR(out[1], 100.0f);
    info.m_numKeys = 3;

    // m_numKeys == 0 quirk: reads m_keys[attrib][-1].
    {
        float guarded[2] = {42.0f, 7.0f};
        float* gkeys[1] = {guarded + 1};
        FxInterpInfoFloat_c zero;
        zero.m_looped = 0;
        zero.m_numKeys = 0;
        zero.m_numAttribs = 1;
        zero.m_times = nullptr;
        zero.m_keys = gkeys;
        float zout = -1.0f;
        zero.GetVal(&zout, 1.0f);
        CHECK_NEAR(zout, 42.0f);
        CHECK_NEAR(zero.GetVal(0, 1.0f, 2.0f), 84.0f); // 42 * delta
        // m_numKeys < 0: integral form returns 0 without reading.
        zero.m_numKeys = -1;
        zero.m_keys = nullptr;
        CHECK_NEAR(zero.GetVal(0, 1.0f, 2.0f), 0.0f);
    }

    // Integral form over [time - delta, time], attrib 0 ramp.
    CHECK_NEAR(info.GetVal(0, 1.0f, 1.0f), 5.0f);
    CHECK_NEAR(info.GetVal(0, 2.0f, 2.0f), 20.0f);
    CHECK_NEAR(info.GetVal(0, 1.5f, 1.0f), 10.0f);
    CHECK_NEAR(info.GetVal(0, 0.5f, 0.5f), 1.25f);
    CHECK_NEAR(info.GetVal(0, 5.0f, 1.0f), 20.0f); // past end: last*delta
    CHECK_NEAR(info.GetVal(0, 3.0f, 3.0f), 20.0f); // no extension past last
    info.m_numKeys = 1;
    CHECK_NEAR(info.GetVal(1, 9.0f, 3.0f), 300.0f); // keys[1][0] * delta
    info.m_numKeys = 3;

    // Integral form, first key after `time`: interpolates from
    // m_times[-1]/m_keys[attrib][-1] (quirk, guarded buffers).
    {
        uint16 gtimes[3] = {0, 256, 512};       // [-1]=0, then 1/2
        float gvals[3] = {-10.0f, 10.0f, 20.0f}; // [-1]=-10
        float* gkeys[1] = {gvals + 1};
        FxInterpInfoFloat_c late;
        late.m_looped = 0;
        late.m_numKeys = 2;
        late.m_numAttribs = 1;
        late.m_times = gtimes + 1;
        late.m_keys = gkeys;
        CHECK_NEAR(late.GetVal(0, 0.5f, 0.25f), 1.25f);
    }

    // Load: caller presets m_numAttribs + m_keys array; header
    // (looped/numKeys) re-read and m_times re-filled per attrib,
    // m_times allocated only for attrib 0, from g_fxMan's pool.
    {
        const char* lines[] = {
            "NAME", "TYPE", "LOOPED 1", "NUMKEYS 3",
            "KEY", "TIME 0.0", "VAL 1.5",
            "KEY", "TIME 0.5", "VAL 2.5",
            "KEY", "TIME 1.25", "VAL -3.0",
            "NAME", "TYPE", "LOOPED 0", "NUMKEYS 3",
            "KEY", "TIME 0.0", "VAL 10.0",
            "KEY", "TIME 0.25", "VAL 20.0",
            "KEY", "TIME 2.0", "VAL 30.0",
        };
        loadLineCount = 26;
        for (int i = 0; i < loadLineCount; ++i)
            loadLines[i] = lines[i];
        loadLineIndex = 0;
        readLineCalls = 0;
        getMemCalls = 0;
        poolUsed = 0;

        float* loadedKeys[2] = {nullptr, nullptr};
        FxInterpInfoFloat_c loaded;
        loaded.m_numAttribs = 2; // preset by caller
        loaded.m_keys = loadedKeys;
        loaded.Load(0x1234);

        CHECK(readLineCalls == 26);
        CHECK(readLineFile == 0x1234);
        CHECK(readLineSize == 0x100);
        CHECK(loaded.m_looped == 0); // overwritten by attrib 1
        CHECK(loaded.m_numKeys == 3);
        CHECK(getMemCalls == 3);
        CHECK(getMemPool[0] == g_fxManStorage + 0x100);
        CHECK(getMemSize[0] == 6 && getMemAlign[0] == 2);   // times
        CHECK(getMemSize[1] == 12 && getMemAlign[1] == 4);  // keys[0]
        CHECK(getMemSize[2] == 12 && getMemAlign[2] == 4);  // keys[1]
        CHECK(loaded.m_times[0] == 0);
        CHECK(loaded.m_times[1] == 64);  // 0.25 * 256, attrib 1 wins
        CHECK(loaded.m_times[2] == 512);
        CHECK_NEAR(loaded.m_keys[0][0], 1.5f);
        CHECK_NEAR(loaded.m_keys[0][1], 2.5f);
        CHECK_NEAR(loaded.m_keys[0][2], -3.0f);
        CHECK_NEAR(loaded.m_keys[1][0], 10.0f);
        CHECK_NEAR(loaded.m_keys[1][1], 20.0f);
        CHECK_NEAR(loaded.m_keys[1][2], 30.0f);

        // m_numAttribs == 0: Load reads nothing.
        FxInterpInfoFloat_c empty;
        empty.m_numAttribs = 0;
        empty.m_keys = nullptr;
        const int callsBefore = readLineCalls;
        empty.Load(0x1234);
        CHECK(readLineCalls == callsBefore);
    }

    if (failures == 0)
        std::printf("test_fx_interp_info_float: OK\n");
    return failures ? 1 : 0;
}
