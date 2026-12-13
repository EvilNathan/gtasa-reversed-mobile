// On-device A/B selftest (arm64 Android executable, no game process).
//
// Usage: gtarev_selftest /path/to/libGTASA.so
// The library's dependencies (libSCAnd.so, libOpenAL64.so) must be
// findable, e.g. LD_LIBRARY_PATH=<dir with those libs>.
//
// Checks, in order:
//   1. the file hashes to the locked build (docs/TARGET.md)
//   2. original CVector::Normalise/NormaliseAndMag vs the reversed
//      implementations, bitwise, over edge + random inputs
//   3. hook install -> calls through the patched original reach the
//      replacement, trampoline still reaches the original
//   4. hook remove -> original behaviour restored
// Prints PASS/FAIL lines; exit code 0 only when everything passes.
// This is the evidence that may raise a function to `verified`.
#include <cmath>
#include <cstdio>
#include <cstring>
#include <dlfcn.h>
#include <random>

#include "../../source/game/Core/Vector.h"
#include "../../source/hook/InlineHookArm64.h"
#include "../../source/hook/Sha256.h"
#include "../../source/hook/Target.h"

namespace {

int failures = 0;
void Check(bool cond, const char* what) {
    std::printf("%s %s\n", cond ? "PASS" : "FAIL", what);
    if (!cond) ++failures;
}

using NormaliseFn = void (*)(CVector*);
using NormaliseAndMagFn = float (*)(CVector*);

// Hook replacements are free functions with the original ABI
// (`this` arrives as the first argument), never member pointers.
void NormaliseReplacement(CVector* v) { v->Normalise(); }

bool SameBits(const CVector& a, const CVector& b) {
    return std::memcmp(&a, &b, sizeof(CVector)) == 0;
}

} // namespace

int main(int argc, char** argv) {
    if (argc < 2) {
        std::printf("usage: %s /path/to/libGTASA.so\n", argv[0]);
        return 2;
    }
    const char* path = argv[1];

    const std::string digest = gtarev::Sha256FileHex(path);
    std::printf("sha256 %s\n", digest.c_str());
    Check(digest == gtarev::kTargetSha256Arm64, "locked build hash");

    void* handle = dlopen(path, RTLD_NOW);
    if (!handle) {
        std::printf("FAIL dlopen: %s\n", dlerror());
        return 1;
    }
    auto origNormalise = reinterpret_cast<NormaliseFn>(
        dlsym(handle, "_ZN7CVector9NormaliseEv"));
    auto origNormaliseAndMag = reinterpret_cast<NormaliseAndMagFn>(
        dlsym(handle, "_ZN7CVector15NormaliseAndMagEv"));
    Check(origNormalise && origNormaliseAndMag, "symbols resolved");
    if (!origNormalise || !origNormaliseAndMag) return 1;

    // Edge cases first, then random vectors.
    CVector cases[][1] = {{{0, 0, 0}}, {{1, 0, 0}}, {{3, 4, 0}},
                          {{-1, -2, -3}}, {{1e-30f, 0, 0}}, {{1e30f, 1e30f, 0}}};
    bool equal = true;
    for (auto& c : cases) {
        CVector a = c[0], b = c[0];
        origNormalise(&a);
        b.Normalise();
        equal &= SameBits(a, b);
        CVector d = c[0], e = c[0];
        const float ma = origNormaliseAndMag(&d);
        const float mb = e.NormaliseAndMag();
        equal &= SameBits(d, e) && std::memcmp(&ma, &mb, 4) == 0;
    }
    std::mt19937 rng(12345);
    std::uniform_real_distribution<float> dist(-1000.0f, 1000.0f);
    for (int i = 0; i < 100000 && equal; ++i) {
        CVector v(dist(rng), dist(rng), dist(rng));
        CVector a = v, b = v;
        origNormalise(&a);
        b.Normalise();
        equal &= SameBits(a, b);
    }
    Check(equal, "original vs reversed bitwise (edge + 100k random)");

    // Hook round-trip through the registry + arm64 backend. The base is
    // derived from the symbol address minus its ledger offset.
    const auto symbolAddr = reinterpret_cast<std::uintptr_t>(origNormalise);
    // TargetBase() scans loaded libraries; in this process libGTASA.so
    // was dlopened by path, so it is found the same way.
    Check(gtarev::TargetBase() == symbolAddr - 0x5390C8, "target base");
    Check(gtarev::TargetMatchesLockedBuild(), "loaded build matches lock");

    gtarev::InlineHookBackendArm64 backend;
    gtarev::HookRegistry registry(backend);
    void* originalSlot = nullptr;
    gtarev::HookEntry entry;
    entry.mangled = "_ZN7CVector9NormaliseEv";
    entry.offsetArm64 = 0x5390C8;
    entry.replacement = reinterpret_cast<void*>(&NormaliseReplacement);
    entry.original = &originalSlot;
    Check(registry.Register(entry), "register hook");
    Check(registry.Enable(entry.mangled), "install hook");

    CVector viaHook(3, 4, 0), viaTrampoline(3, 4, 0), expected(3, 4, 0);
    origNormalise(&viaHook); // patched: reaches replacement
    reinterpret_cast<NormaliseFn>(originalSlot)(&viaTrampoline);
    expected.Normalise();
    Check(SameBits(viaHook, expected), "hooked call reaches replacement");
    Check(SameBits(viaTrampoline, expected), "trampoline reaches original");

    Check(registry.Disable(entry.mangled), "remove hook");
    CVector afterRemove(3, 4, 0);
    origNormalise(&afterRemove);
    Check(SameBits(afterRemove, expected), "original restored after remove");

    std::printf(failures == 0 ? "SELFTEST PASS\n" : "SELFTEST FAIL (%d)\n",
                failures);
    return failures == 0 ? 0 : 1;
}
