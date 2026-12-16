// Host tests for FxEmitterPrt_c::operator new[]
// (Fx/FxEmitterPrt.cpp). No device, no game process. Symbols
// already reversed elsewhere (FxMemoryPool_c::GetMem,
// ListItem_c ctor/dtor, g_fxMan) are stubbed weak at the
// front, out-of-line; no libc/std::/global new/delete or
// vtable/typeinfo stubs.
#undef NDEBUG
#include <cstddef>
#include <cstdio>
#include <cstring>

#include "../source/game/Fx/FxEmitterPrt.h"
#include "../source/game/Fx/FxMemoryPool.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- weak stubs: already reversed elsewhere -------------------
static void* poolThis = nullptr;
static int32 poolSize = -1;
static int32 poolAlign = -1;
static int poolCalls = 0;
static uint8 poolMem[4096];
static bool poolReturnsNull = false;

__attribute__((weak)) uint8* FxMemoryPool_c::GetMem(int32 size,
                                                    int32 align) {
    poolThis = this;
    poolSize = size;
    poolAlign = align;
    ++poolCalls;
    if (poolReturnsNull)
        return nullptr;
    return poolMem;
}

__attribute__((weak)) ListItem_c::ListItem_c()
    : m_prev(nullptr), m_next(nullptr) {}
__attribute__((weak)) ListItem_c::~ListItem_c() {}

// g_fxMan (FxManager_c, 0x118; defined in FxManager.cpp).
asm(".weak g_fxMan\n.globl g_fxMan\n.data\ng_fxMan:\n"
    ".zero 280\n.text");
extern uint8 test_g_fxMan[] asm("g_fxMan");

int main() {
    // Layout (also static_asserted in the headers).
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
    CHECK(sizeof(FxEmitterPrt_c) == 0x48);
    CHECK(offsetof(FxEmitterPrt_c, m_life) == 0x10);
    CHECK(offsetof(FxEmitterPrt_c, m_pos) == 0x18);
    CHECK(offsetof(FxEmitterPrt_c, m_vel) == 0x24);
    CHECK(offsetof(FxEmitterPrt_c, m_fxSysPtr) == 0x30);
    CHECK(offsetof(FxEmitterPrt_c, m_multR) == 0x38);
    CHECK(offsetof(FxEmitterPrt_c, m_randR) == 0x3E);
    CHECK(offsetof(FxEmitterPrt_c, m_currRot) == 0x44);
#pragma GCC diagnostic pop

    // Pool-fill shape used by FxManager_c: 1000 particles +
    // 8-byte array cookie, from g_fxMan's pool at +0x100,
    // align 4, pointer passed through untouched.
    void* p = FxEmitterPrt_c::operator new[](
        1000 * sizeof(FxEmitterPrt_c) + 8);
    CHECK(p == poolMem);
    CHECK(poolThis == test_g_fxMan + 0x100);
    CHECK(poolSize == 1000 * 0x48 + 8);
    CHECK(poolAlign == 4);
    CHECK(poolCalls == 1);

    // Zero size is forwarded as-is (no minimum-size fixup).
    FxEmitterPrt_c::operator new[](0);
    CHECK(poolSize == 0);
    CHECK(poolAlign == 4);

    // Quirk: size truncated to int32 (mov w1, w9).
    FxEmitterPrt_c::operator new[](0x100000005UL);
    CHECK(poolSize == 5);
    FxEmitterPrt_c::operator new[](0x80000000UL);
    CHECK(poolSize == static_cast<int32>(0x80000000U));
    FxEmitterPrt_c::operator new[](~0UL);
    CHECK(poolSize == -1);

    // Quirk: nullptr from GetMem is returned unchecked (no
    // bad_alloc, no global-allocator fallback).
    poolReturnsNull = true;
    // Via a volatile function pointer: a direct call lets the
    // compiler assume a throwing operator new[] never returns
    // nullptr and optimise the check away.
    using NewArrayFn = void* (*)(unsigned long);
    static volatile NewArrayFn newArray =
        &FxEmitterPrt_c::operator new[];
    CHECK(newArray(0x48) == nullptr);
    poolReturnsNull = false;

    // Array new end-to-end: cookie + ListItem_c base ctor per
    // element. The pool memory is deliberately not delete[]d
    // (the original has no operator delete[]; the pool is
    // bump-allocated and leaked/reset wholesale).
    std::memset(poolMem, 0xA5, sizeof(poolMem));
    const int before = poolCalls;
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wmismatched-new-delete"
    FxEmitterPrt_c* arr = new FxEmitterPrt_c[3];
#pragma GCC diagnostic pop
    CHECK(poolCalls == before + 1);
    CHECK(poolSize == static_cast<int32>(3 * sizeof(FxEmitterPrt_c) + 8));
    CHECK(poolAlign == 4);
    CHECK(reinterpret_cast<uint8*>(arr) == poolMem + 8);
    for (int i = 0; i < 3; ++i) {
        CHECK(arr[i].m_prev == nullptr);
        CHECK(arr[i].m_next == nullptr);
    }

    if (failures == 0)
        std::printf("test_fx_emitter_prt: all checks passed\n");
    return failures ? 1 : 0;
}
