// Host tests for FxInfoFlat_c (Fx/FxInfoFlat.cpp).
// Symbols already reversed elsewhere (g_fxMan,
// FxMemoryPool_c::GetMem, FxInterpInfoFloat_c ctor/dtor/Load/
// GetVal) plus the external RenderWare RwMatrixUpdate are
// stubbed weak at the front, out-of-line; the not-yet-reversed
// bases FxInfo_c / FxInterpInfo_c are stubbed strong and
// inert. No libc/std::/new/delete or vtable/typeinfo stubs,
// no vptr asserts. Reversed, NOT verified.
#undef NDEBUG
#include <cstdio>
#include <cstring>
#include <new>

#include "../source/game/Fx/FxInfoFlat.h"
#include "../source/game/Fx/FxMemoryPool.h"
#include "../source/game/Maths/Matrix.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- weak stubs: reversed elsewhere / external ----
__attribute__((weak)) alignas(16) uint8 g_fxManStorage[0x118]
    asm("g_fxMan");

static uint8 poolBuffer[1024];
static int poolUsed = 0;
static int getMemCalls = 0;
static void* getMemPool = nullptr;
static int32 getMemSize = 0;
static int32 getMemAlign = 0;

__attribute__((weak)) uint8* FxMemoryPool_c::GetMem(int32 size,
                                                    int32 align) {
    getMemPool = this;
    getMemSize = size;
    getMemAlign = align;
    ++getMemCalls;
    if (align > 1)
        poolUsed = (poolUsed + align - 1) / align * align;
    uint8* p = poolBuffer + poolUsed;
    poolUsed += size;
    return p;
}

// Mimic the reversed FxInterpInfoFloat_c bodies' observable
// effects (ctor zeroes m_looped/m_times/m_keys only) while
// recording calls.
static int interpCtorCalls = 0;
static int interpDtorCalls = 0;
static int interpLoadCalls = 0;
static unsigned long long interpLoadFile = 0;
static int interpGetValCalls = 0;
static float interpGetValTime = 0.0f;

__attribute__((weak)) FxInterpInfoFloat_c::FxInterpInfoFloat_c()
    : m_keys(nullptr) {
    ++interpCtorCalls;
}
__attribute__((weak)) FxInterpInfoFloat_c::~FxInterpInfoFloat_c() {
    ++interpDtorCalls;
}
__attribute__((weak)) void
FxInterpInfoFloat_c::Load(unsigned long long file) {
    ++interpLoadCalls;
    interpLoadFile = file;
}
__attribute__((weak)) void FxInterpInfoFloat_c::GetVal(float* values,
                                                       float time) {
    ++interpGetValCalls;
    interpGetValTime = time;
    for (int32 i = 0; i < m_numAttribs; ++i)
        values[i] = time * 10.0f + static_cast<float>(i + 1);
}

// External RenderWare: record the matrix as seen at call time
// (proves the copy happens before the update).
static int matrixUpdateCalls = 0;
static RwMatrixTag* matrixUpdateArg = nullptr;
static float matrixSeenRightX = 0.0f;
static float matrixSeenAtZ = 0.0f;

__attribute__((weak)) RwMatrixTag* RwMatrixUpdate(RwMatrixTag* matrix) {
    ++matrixUpdateCalls;
    matrixUpdateArg = matrix;
    matrixSeenRightX = matrix->right.x;
    matrixSeenAtZ = matrix->at.z;
    return matrix;
}

// ---- strong stubs: bases not yet reversed, inert ----
FxInfo_c::~FxInfo_c() {}
FxInterpInfo_c::FxInterpInfo_c() : m_looped(0), m_times(nullptr) {}
FxInterpInfo_c::~FxInterpInfo_c() {}

int main() {
    // Ctor: type/numAttribs set, m_keys pool-allocated
    // (0x48 bytes, align 4, g_fxMan pool); m_timeModeParticle
    // and m_numKeys left uninitialised (0xAB sentinel kept).
    alignas(16) uint8 storage[sizeof(FxInfoFlat_c)];
    std::memset(storage, 0xAB, sizeof(storage));
    FxInfoFlat_c* info = new (storage) FxInfoFlat_c;
    CHECK(interpCtorCalls == 1);
    CHECK(info->m_type == 0x4020);
    CHECK(info->m_timeModeParticle == 0xAB);
    CHECK(info->m_interpInfo.m_looped == 0);
    CHECK(info->m_interpInfo.m_numKeys == static_cast<int8>(0xAB));
    CHECK(info->m_interpInfo.m_numAttribs == 9);
    CHECK(info->m_interpInfo.m_times == nullptr);
    CHECK(getMemCalls == 1);
    CHECK(getMemPool == g_fxManStorage + 0x100);
    CHECK(getMemSize == 0x48 && getMemAlign == 4);
    CHECK(info->m_interpInfo.m_keys ==
          reinterpret_cast<float**>(poolBuffer));

    // Load forwards the file and ignores the version.
    info->Load(0x1234, 0);
    CHECK(interpLoadCalls == 1 && interpLoadFile == 0x1234);
    info->Load(0x5678, 99);
    CHECK(interpLoadCalls == 2 && interpLoadFile == 0x5678);

    // GetValue, m_timeModeParticle == 0: time = a / d; isFlat
    // set, flatMat.right/up/at copied, flags/pads/pos and the
    // rest of RenderInfo_t untouched, RwMatrixUpdate last.
    RenderInfo_t render;
    std::memset(static_cast<void*>(&render), 0xAB, sizeof(render));
    render.colId = 7;
    render.flatMat.flags = 0x11223344;
    render.flatMat.pos.x = 5.0f;
    info->m_timeModeParticle = 0;
    info->GetValue(1.0f, 100.0f, -2.0f, 4.0f, 1, &render);
    CHECK(interpGetValCalls == 1 && interpGetValTime == 0.25f);
    CHECK(render.isFlat == 1);
    CHECK(render.flatMat.right.x == 3.5f);
    CHECK(render.flatMat.right.y == 4.5f);
    CHECK(render.flatMat.right.z == 5.5f);
    CHECK(render.flatMat.up.x == 6.5f);
    CHECK(render.flatMat.up.y == 7.5f);
    CHECK(render.flatMat.up.z == 8.5f);
    CHECK(render.flatMat.at.x == 9.5f);
    CHECK(render.flatMat.at.y == 10.5f);
    CHECK(render.flatMat.at.z == 11.5f);
    CHECK(render.flatMat.flags == 0x11223344);
    CHECK(render.flatMat.pad1 == 0xABABABAB);
    CHECK(render.flatMat.pad2 == 0xABABABAB);
    CHECK(render.flatMat.pos.x == 5.0f);
    CHECK(render.flatMat.pad3 == 0xABABABAB);
    CHECK(render.colId == 7);
    CHECK(matrixUpdateCalls == 1);
    CHECK(matrixUpdateArg == &render.flatMat);
    CHECK(matrixSeenRightX == 3.5f && matrixSeenAtZ == 11.5f);

    // GetValue, m_timeModeParticle != 0: time = b, even with
    // d == 0 (a / d is computed but discarded); c/flag ignored.
    info->m_timeModeParticle = 1;
    info->GetValue(1.0f, 2.0f, 123.0f, 0.0f, 0, &render);
    CHECK(interpGetValCalls == 2 && interpGetValTime == 2.0f);
    CHECK(render.flatMat.right.x == 21.0f);
    CHECK(render.flatMat.at.z == 29.0f);
    CHECK(matrixUpdateCalls == 2);
    CHECK(matrixSeenRightX == 21.0f && matrixSeenAtZ == 29.0f);

    // Dtor destroys m_interpInfo, frees no pool memory.
    const int getMemBefore = getMemCalls;
    info->~FxInfoFlat_c();
    CHECK(interpDtorCalls == 1);
    CHECK(getMemCalls == getMemBefore);

    // Deleting dtor through the base (D0 path).
    FxInfo_c* heap = new FxInfoFlat_c;
    CHECK(heap->m_type == 0x4020);
    delete heap;
    CHECK(interpDtorCalls == 2);

    if (failures == 0)
        std::printf("test_fx_info_flat: OK\n");
    return failures ? 1 : 0;
}
