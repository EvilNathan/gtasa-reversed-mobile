// Host tests for RwVector (bavector.cpp). No device, no game
// process. RwEngineInstance is already reversed in
// Renderer/RwTexture.cpp, so its stub here is weak and
// out-of-line at the front (the strong definition there wins
// when linked together). _rwerror / RwErrorSet are not
// reversed yet (ledger unmapped; weak-inert stubs in
// tests/collision_stubs.cpp), so the recording stubs below
// are strong definitions that win over those.
// No libc/libm/std::/new/delete/vtable/typeinfo stubs.
#undef NDEBUG
#include "../source/game/Renderer/RwVector.h"

#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

// ---- weak stub (already reversed elsewhere) -----------------
__attribute__((weak)) void* stub_RwEngineInstance
    asm("RwEngineInstance") = nullptr;
extern "C" void* RwEngineInstance;

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)
static bool Near(float a, float b) {
    return std::fabs(a - b) < 2e-3f;
}
template <typename T>
static T& At(void* base, int32 offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) +
                                 offset);
}

// ---- strong recording stubs (not yet reversed) --------------
struct RwError { // completes the forward declaration
    int32 pluginID;
    int32 errorCode;
};
static int g_errorCalls;
static int32 g_errorCode;
static int32 g_errorArg;
static int g_errorSetCalls;
static int32 g_errorSetPlugin, g_errorSetCode;
int32 _rwerror(int32 code, ...) {
    g_errorCalls++;
    g_errorCode = code;
    if (code == static_cast<int32>(0x80000013u)) {
        va_list args;
        va_start(args, code);
        g_errorArg = va_arg(args, int32);
        va_end(args);
    }
    return 777;
}
void RwErrorSet(RwError* error) {
    g_errorSetCalls++;
    g_errorSetPlugin = error->pluginID;
    g_errorSetCode = error->errorCode;
}

// ---- engine block -------------------------------------------
alignas(16) static unsigned char g_engine[0x400];
static const int32 kGlobals = 0x300;
static void*& SqrtTable() {
    return At<void*>(g_engine, kGlobals);
}
static void*& InvSqrtTable() {
    return At<void*>(g_engine, kGlobals + 8);
}
static void*& MultFn(int32 slot) {
    return At<void*>(g_engine, kGlobals + 0x10 + slot * 8);
}
static std::vector<uint64> g_mallocSizes;
static std::vector<void*> g_mallocPtrs;
static std::vector<void*> g_freePtrs;
static int g_failMallocOnCall; // 1-based, 0 = never
static void* FakeMalloc(uint64 size) {
    g_mallocSizes.push_back(size);
    if (g_failMallocOnCall ==
        static_cast<int>(g_mallocSizes.size()))
        return nullptr;
    void* ptr = std::malloc(size);
    g_mallocPtrs.push_back(ptr);
    return ptr;
}
static void FakeFree(void* ptr) {
    g_freePtrs.push_back(ptr);
    std::free(ptr);
}
static void InstallEngineFns() {
    At<void*>(g_engine, 0x248) =
        reinterpret_cast<void*>(&FakeMalloc);
    At<void*>(g_engine, 0x250) =
        reinterpret_cast<void*>(&FakeFree);
}

static RwMatrixTag TestMatrix() {
    RwMatrixTag matrix;
    matrix.right = {1, 2, 3};
    matrix.flags = 0;
    matrix.up = {4, 5, 6};
    matrix.pad1 = 0;
    matrix.at = {7, 8, 9};
    matrix.pad2 = 0;
    matrix.pos = {10, 11, 12};
    matrix.pad3 = 0;
    return matrix;
}
static bool NearV(const RwV3d& v, float x, float y, float z) {
    return Near(v.x, x) && Near(v.y, y) && Near(v.z, z);
}

static int g_customCalls;
static RwV3d* CustomMultPoint(RwV3d* out, const RwV3d*,
                              const RwMatrixTag*) {
    g_customCalls++;
    out->x = 42.0f;
    return nullptr; // wrapper must ignore this
}

int main() {
    RwEngineInstance = g_engine;
    std::memset(g_engine, 0, sizeof(g_engine));
    InstallEngineFns();

    // Open: installs defaults + both tables, returns instance.
    CHECK(_rwVectorOpen(g_engine, kGlobals, 999) == g_engine);
    CHECK(g_mallocSizes.size() == 2);
    CHECK(g_mallocSizes[0] == 0x4000 &&
          g_mallocSizes[1] == 0x4000);
    CHECK(SqrtTable() != nullptr && InvSqrtTable() != nullptr);
    CHECK(SqrtTable() != InvSqrtTable());
    for (int32 slot = 0; slot < 4; slot++)
        CHECK(MultFn(slot) != nullptr);

    // Table approximations: exact at powers of four, close
    // elsewhere; +0 input is special, -0/-1 go through the
    // table (quirk).
    CHECK(_rwSqrt(0.0f) == 0.0f);
    CHECK(_rwInvSqrt(0.0f) == 0.0f);
    CHECK(_rwSqrt(1.0f) == 1.0f);
    CHECK(_rwSqrt(4.0f) == 2.0f);
    CHECK(_rwInvSqrt(1.0f) == 1.0f);
    CHECK(_rwInvSqrt(4.0f) == 0.5f);
    CHECK(Near(_rwSqrt(2.0f), std::sqrt(2.0f)));
    CHECK(Near(_rwSqrt(9.0f), 3.0f));
    CHECK(Near(_rwInvSqrt(2.0f), 1.0f / std::sqrt(2.0f)));
    CHECK(Near(_rwSqrt(0.25f), 0.5f));
    CHECK(_rwSqrt(-1.0f) == 1.0f);
    const float negZero = _rwSqrt(-0.0f);
    CHECK(negZero > 0.0f && negZero < 1e-18f);

    // Lengths.
    const RwV3d v34{3, 4, 0};
    const RwV2d v2{3, 4};
    const RwV3d zero3{0, 0, 0};
    CHECK(Near(RwV3dLength(&v34), 5.0f));
    CHECK(Near(RwV2dLength(&v2), 5.0f));
    CHECK(RwV3dLength(&zero3) == 0.0f);

    // _rwV3dNormalize returns inverse length, never errors.
    RwV3d out;
    CHECK(Near(_rwV3dNormalize(&out, &v34), 0.2f));
    CHECK(NearV(out, 0.6f, 0.8f, 0.0f));
    int errorsBefore = g_errorCalls;
    CHECK(_rwV3dNormalize(&out, &zero3) == 0.0f);
    CHECK(NearV(out, 0, 0, 0));
    CHECK(g_errorCalls == errorsBefore);

    // RwV3dNormalize returns length; zero writes the output
    // then reports _rwerror(0x19) with pluginID 0.
    CHECK(Near(RwV3dNormalize(&out, &v34), 5.0f));
    CHECK(NearV(out, 0.6f, 0.8f, 0.0f));
    out = {9, 9, 9};
    CHECK(RwV3dNormalize(&out, &zero3) == 0.0f);
    CHECK(NearV(out, 0, 0, 0));
    CHECK(g_errorCalls == errorsBefore + 1);
    CHECK(g_errorCode == 0x19);
    CHECK(g_errorSetPlugin == 0 && g_errorSetCode == 777);
    // NaN squared length goes through the table and yields a
    // huge finite "length", so no error is reported (quirk).
    const RwV3d nanV{NAN, 0, 0};
    errorsBefore = g_errorCalls;
    const float nanLength = RwV3dNormalize(&out, &nanV);
    CHECK(nanLength > 0.0f && std::isfinite(nanLength));
    CHECK(std::isnan(out.x));
    CHECK(g_errorCalls == errorsBefore);

    // RwV2dNormalize, same contract.
    RwV2d out2;
    CHECK(Near(RwV2dNormalize(&out2, &v2), 5.0f));
    CHECK(Near(out2.x, 0.6f) && Near(out2.y, 0.8f));
    const RwV2d zero2{0, 0};
    errorsBefore = g_errorCalls;
    CHECK(RwV2dNormalize(&out2, &zero2) == 0.0f);
    CHECK(out2.x == 0.0f && out2.y == 0.0f);
    CHECK(g_errorCalls == errorsBefore + 1 &&
          g_errorCode == 0x19);

    // Transforms through the installed defaults.
    const RwMatrixTag matrix = TestMatrix();
    const RwV3d one{1, 1, 1};
    CHECK(RwV3dTransformPoint(&out, &one, &matrix) == &out);
    CHECK(NearV(out, 22, 26, 30));
    CHECK(RwV3dTransformVector(&out, &one, &matrix) == &out);
    CHECK(NearV(out, 12, 15, 18));
    RwV3d alias = one;
    RwV3dTransformPoint(&alias, &alias, &matrix);
    CHECK(NearV(alias, 22, 26, 30));

    RwV3d ins[3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};
    RwV3d outs[3];
    CHECK(RwV3dTransformPoints(outs, ins, 3, &matrix) == outs);
    CHECK(NearV(outs[0], 11, 13, 15));
    CHECK(NearV(outs[1], 14, 16, 18));
    CHECK(NearV(outs[2], 17, 19, 21));
    CHECK(RwV3dTransformVectors(outs, ins, 3, &matrix) == outs);
    CHECK(NearV(outs[0], 1, 2, 3));
    CHECK(NearV(outs[1], 4, 5, 6));
    CHECK(NearV(outs[2], 7, 8, 9));
    // Non-positive counts write nothing.
    outs[0] = {9, 9, 9};
    RwV3dTransformPoints(outs, ins, 0, &matrix);
    RwV3dTransformVectors(outs, ins, -5, &matrix);
    CHECK(NearV(outs[0], 9, 9, 9));

    // Custom mult fn: wrapper ignores its return value;
    // nullptr restores the default.
    CHECK(_rwVectorSetMultFn(&CustomMultPoint, nullptr,
                             nullptr, nullptr) == 1);
    CHECK(RwV3dTransformPoint(&out, &one, &matrix) == &out);
    CHECK(g_customCalls == 1 && out.x == 42.0f);
    CHECK(_rwVectorSetMultFn(nullptr, nullptr, nullptr,
                             nullptr) == 1);
    RwV3dTransformPoint(&out, &one, &matrix);
    CHECK(NearV(out, 22, 26, 30));

    // Close frees invSqrtTable before sqrtTable and nulls
    // both; a second close frees nothing.
    void* sqrtPtr = SqrtTable();
    void* invPtr = InvSqrtTable();
    CHECK(_rwVectorClose(g_engine, 123, 456) == g_engine);
    CHECK(g_freePtrs.size() == 2);
    CHECK(g_freePtrs[0] == invPtr && g_freePtrs[1] == sqrtPtr);
    CHECK(SqrtTable() == nullptr && InvSqrtTable() == nullptr);
    CHECK(_rwVectorClose(g_engine, 0, 0) == g_engine);
    CHECK(g_freePtrs.size() == 2);

    // Failed first allocation: null return, error
    // 0x80000013/0x4000, defaults still installed, no table.
    g_failMallocOnCall =
        static_cast<int>(g_mallocSizes.size()) + 1;
    errorsBefore = g_errorCalls;
    CHECK(_rwVectorOpen(g_engine, kGlobals, 0) == nullptr);
    CHECK(g_errorCalls == errorsBefore + 1);
    CHECK(g_errorCode ==
          static_cast<int32>(0x80000013u));
    CHECK(g_errorArg == 0x4000);
    CHECK(g_errorSetPlugin == 0 && g_errorSetCode == 777);
    CHECK(SqrtTable() == nullptr);
    for (int32 slot = 0; slot < 4; slot++)
        CHECK(MultFn(slot) != nullptr);

    // Failed second allocation: sqrtTable stays stored
    // (quirk); Close then frees only it.
    g_failMallocOnCall =
        static_cast<int>(g_mallocSizes.size()) + 2;
    CHECK(_rwVectorOpen(g_engine, kGlobals, 0) == nullptr);
    g_failMallocOnCall = 0;
    CHECK(SqrtTable() != nullptr && InvSqrtTable() == nullptr);
    const size_t freesBefore = g_freePtrs.size();
    void* orphan = SqrtTable();
    CHECK(_rwVectorClose(g_engine, 0, 0) == g_engine);
    CHECK(g_freePtrs.size() == freesBefore + 1);
    CHECK(g_freePtrs.back() == orphan);
    CHECK(SqrtTable() == nullptr);

    // Reopen after all that still works.
    CHECK(_rwVectorOpen(g_engine, kGlobals, 0) == g_engine);
    CHECK(Near(_rwSqrt(2.0f), std::sqrt(2.0f)));
    CHECK(_rwVectorClose(g_engine, 0, 0) == g_engine);

    if (failures == 0)
        std::printf("test_rw_vector: all checks passed\n");
    return failures ? 1 : 0;
}
