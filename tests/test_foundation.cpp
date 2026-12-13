// Host tests for the foundation: hook registry logic and the first
// reversed class. No device, no game process.
#include <cmath>
#include <cstdio>

#include "../source/game/Core/Vector.h"
#include "../source/hook/HookRegistry.h"
#include "../source/hook/Target.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

static bool Near(float a, float b) { return std::fabs(a - b) < 1e-6f; }

struct FakeBackend : gtarev::IHookBackend {
    int installs = 0;
    int removes = 0;
    bool failNext = false;
    bool Install(gtarev::HookEntry&) override {
        if (failNext) { failNext = false; return false; }
        ++installs;
        return true;
    }
    bool Remove(gtarev::HookEntry&) override { ++removes; return true; }
};

static void DummyReplacement() {}

int main() {
    // CVector::Normalise — ordinary case.
    {
        CVector v(3.0f, 4.0f, 0.0f);
        v.Normalise();
        CHECK(Near(v.x, 0.6f) && Near(v.y, 0.8f) && Near(v.z, 0.0f));
    }
    // CVector::Normalise — zero-length quirk: x := 1, y/z untouched.
    {
        CVector v(0.0f, 0.0f, 0.0f);
        v.Normalise();
        CHECK(v.x == 1.0f && v.y == 0.0f && v.z == 0.0f);
    }
    // CVector::NormaliseAndMag — returns original magnitude.
    {
        CVector v(0.0f, 3.0f, 4.0f);
        const float mag = v.NormaliseAndMag();
        CHECK(Near(mag, 5.0f));
        CHECK(Near(v.y, 0.6f) && Near(v.z, 0.8f));
    }
    // CVector::NormaliseAndMag — zero-length quirk returns 1.
    {
        CVector v(0.0f, 0.0f, 0.0f);
        CHECK(v.NormaliseAndMag() == 1.0f && v.x == 1.0f);
    }

    // HookRegistry: registration guards.
    {
        FakeBackend backend;
        gtarev::HookRegistry registry(backend);
        gtarev::HookEntry entry;
        entry.mangled = "_ZN7CVector9NormaliseEv";
        entry.offsetArm64 = 0x5390C8;
        entry.replacement = reinterpret_cast<void*>(&DummyReplacement);
        CHECK(registry.Register(entry));
        CHECK(!registry.Register(entry)); // duplicate mangled + offset

        gtarev::HookEntry dupOffset = entry;
        dupOffset.mangled = "_ZN7CVector15NormaliseAndMagEv";
        CHECK(!registry.Register(dupOffset)); // duplicate offset

        CHECK(registry.Enable(entry.mangled));
        CHECK(registry.Enable(entry.mangled)); // idempotent
        CHECK(backend.installs == 1);
        CHECK(registry.Disable(entry.mangled));
        CHECK(backend.removes == 1);
        CHECK(!registry.Enable("_ZN7CVector9TidakAdaEv"));

        backend.failNext = true;
        CHECK(!registry.Enable(entry.mangled)); // backend failure surfaces
        CHECK(!registry.Find(entry.mangled)->enabled);
    }

    // Host target resolution is inert.
    CHECK(gtarev::TargetBase() == 0);
    CHECK(gtarev::ResolveOffset(0x5390C8) == nullptr);

    if (failures == 0) {
        std::printf("all foundation tests passed\n");
        return 0;
    }
    std::printf("%d check(s) failed\n", failures);
    return 1;
}
