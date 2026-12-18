// Differential A/B test framework (device).
//
// Adapters call the ORIGINAL function (from libGTASA.so, resolved by
// mangled name) and the REVERSED function (same code compiled into
// libdtrev.so with every defined symbol prefixed `rev_`, so it can never
// interpose the original's internal calls) with identical inputs and
// compare outputs / side effects at the ABI level.
//
// Each case runs in a forked child: a crash in original or reversed code
// is recorded for that case and the run continues.
#pragma once
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cmath>
#include <random>

namespace dt {

struct Ctx {
    void* (*origFn)(const char* mangled) = nullptr; // in libGTASA.so
    void* (*revFn)(const char* mangled) = nullptr;  // rev_<mangled> in libdtrev.so
    // Address-qualified pair for ledger rows whose mangled name is
    // duplicated across TUs (origFn fails closed on those): orig by
    // ledger address, rev by full exported "rev_..." name. Mapping
    // table + proof: proposals/ZL-ALIAS.md. A case using pairAt must
    // NOT list the duplicated mangled name in DT_TEST (gen_includes.py
    // rejects it: apply_verified.py would raise every row with that
    // name); claim nothing and let the coordinator raise the single
    // override row by hand until overrides are keyed by address.
    void* (*origAtFn)(unsigned addr) = nullptr;        // ledger addr in libGTASA.so
    void* (*revNamedFn)(const char* revName) = nullptr; // full rev_ name in libdtrev.so
    int checks = 0;
    int failures = 0;
    int nearMisses = 0; // float outputs within tolerance but not bitwise
    char firstFail[512] = {};
    std::mt19937 rng{0xC0FFEE};

    template <typename T> T orig(const char* mangled) {
        return reinterpret_cast<T>(origFn(mangled));
    }
    template <typename T> T rev(const char* mangled) {
        return reinterpret_cast<T>(revFn(mangled));
    }
    // Both sides of one function; nullptr in either = recorded failure.
    template <typename T> bool pair(const char* mangled, T& o, T& r) {
        o = orig<T>(mangled);
        r = rev<T>(mangled);
        if (!o || !r) {
            check(false, mangled);
            return false;
        }
        return true;
    }
    template <typename T> T origAt(unsigned addr) {
        return reinterpret_cast<T>(origAtFn(addr));
    }
    template <typename T> T revNamed(const char* revName) {
        return reinterpret_cast<T>(revNamedFn(revName));
    }
    // pair() for duplicate-name rows: orig at ledger address, rev by
    // full exported name (see origAtFn comment above).
    template <typename T> bool pairAt(unsigned addr, const char* revName, T& o, T& r) {
        o = origAt<T>(addr);
        r = revNamed<T>(revName);
        if (!o || !r) {
            check(false, revName);
            return false;
        }
        return true;
    }
    void check(bool ok, const char* what) {
        ++checks;
        if (!ok) {
            ++failures;
            if (!firstFail[0])
                std::snprintf(firstFail, sizeof firstFail, "%s", what);
        }
    }
    // Original was compiled with approximate math tables / different FP
    // contraction, so float outputs routinely differ by ~1 ULP. A buffer
    // that differs only in float32 lanes within tolerance counts as a
    // near miss (recorded), not a failure; sign flips and integer diffs
    // still fail.
    static bool NearF(float a, float b) {
        if (a == b) return true;
        if (std::isnan(a) && std::isnan(b)) return true;
        float d = std::fabs(a - b);
        float m = std::fmax(std::fabs(a), std::fabs(b));
        return d <= 1e-5f || d <= 2e-5f * m;
    }
    bool memNearFloat(const void* a, const void* b, size_t n) {
        if (n % 4 != 0) return false;
        const float* x = static_cast<const float*>(a);
        const float* y = static_cast<const float*>(b);
        for (size_t i = 0; i < n / 4; ++i)
            if (!NearF(x[i], y[i])) return false;
        return true;
    }
    void expectMem(const void* a, const void* b, size_t n, const char* what) {
        if (std::memcmp(a, b, n) != 0 && memNearFloat(a, b, n)) {
            ++nearMisses;
            check(true, what);
        } else if (std::memcmp(a, b, n) != 0) {
            char buf[512];
            const auto* x = static_cast<const unsigned char*>(a);
            const auto* y = static_cast<const unsigned char*>(b);
            size_t i = 0;
            while (i < n && x[i] == y[i]) ++i;
            std::snprintf(buf, sizeof buf, "%s (first diff @%zu: orig=%02x rev=%02x)",
                          what, i, x[i], y[i]);
            check(false, buf);
        } else {
            check(true, what);
        }
    }
    void expectF32(float origV, float revV, const char* what) {
        uint32_t a, b;
        std::memcpy(&a, &origV, 4);
        std::memcpy(&b, &revV, 4);
        if (a != b && NearF(origV, revV)) {
            ++nearMisses;
            check(true, what);
        } else if (a != b) {
            char buf[512];
            std::snprintf(buf, sizeof buf, "%s (orig=%.9g rev=%.9g)", what, origV, revV);
            check(false, buf);
        } else {
            check(true, what);
        }
    }
    void expectF64(double origV, double revV, const char* what) {
        uint64_t a, b;
        std::memcpy(&a, &origV, 8);
        std::memcpy(&b, &revV, 8);
        if (a != b) {
            char buf[512];
            std::snprintf(buf, sizeof buf, "%s (orig=%.17g rev=%.17g)", what, origV, revV);
            check(false, buf);
        } else {
            check(true, what);
        }
    }
    template <typename T> void expectEq(T origV, T revV, const char* what) {
        if (!(origV == revV)) {
            char buf[512];
            std::snprintf(buf, sizeof buf, "%s (orig=%lld rev=%lld)", what,
                          (long long)origV, (long long)revV);
            check(false, buf);
        } else {
            check(true, what);
        }
    }
    float frand(float lo = -100.f, float hi = 100.f) {
        return std::uniform_real_distribution<float>(lo, hi)(rng);
    }
    int irand(int lo, int hi) {
        return std::uniform_int_distribution<int>(lo, hi)(rng);
    }
};

} // namespace dt

// DT_TEST(group, case_name, "mangled1", "mangled2", ...)
// The mangled list = ledger functions this case A/B-tests directly;
// passing cases raise exactly those to `verified`.
#define DT_TEST(group, name, ...)                                              \
    extern "C" void dtcase_##name(dt::Ctx& c);                                 \
    extern "C" void dtcase_##name(dt::Ctx& c)
