// Host tests for the foundation: hook registry logic and the first
// reversed class. No device, no game process.
#include <cmath>
#include <cstdio>

#include "../source/game/Core/Vector.h"
#include "../source/game/Maths/Quaternion.h"
#include "../source/hook/HookRegistry.h"
#include "../source/hook/InlineHookArm64.h"
#include "../source/hook/Sha256.h"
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

    // CQuaternion: axis-angle Set + matrix Get (90 deg about z).
    {
        RwV3d axis{0.0f, 0.0f, 1.0f};
        CQuaternion q;
        q.Set(&axis, 1.5707964f);
        CHECK(Near(q.x, 0.0f) && Near(q.y, 0.0f) &&
              Near(q.z, 0.7071068f) && Near(q.w, 0.7071068f));
        RwMatrixTag m{};
        m.flags = 0xDEADBEEF;
        q.Get(&m);
        CHECK(Near(m.right.x, 0.0f) && Near(m.right.y, 1.0f) &&
              Near(m.up.x, -1.0f) && Near(m.up.y, 0.0f) &&
              Near(m.at.z, 1.0f));
        CHECK(m.flags == 0xDEADBEEF); // Get leaves flags/pos alone
    }
    // CQuaternion: Get(matrix) -> Set(matrix) roundtrip, trace branch
    // and x/z-dominant branches.
    for (CQuaternion orig : {CQuaternion(0.1f, 0.2f, 0.3f, 0.9273618f),
                             CQuaternion(1.0f, 0.0f, 0.0f, 0.0f),
                             CQuaternion(0.0f, 0.0f, 1.0f, 0.0f)}) {
        RwMatrixTag m{};
        orig.Get(&m);
        CQuaternion back;
        back.Set(m);
        CHECK(Near(back.x, orig.x) && Near(back.y, orig.y) &&
              Near(back.z, orig.z) && Near(back.w, orig.w));
    }
    // CQuaternion: y-dominant Set branch quirk — x uses up.x-right.y
    // (fsub in original), so roundtrip does not recover x there.
    {
        CQuaternion orig(0.3f, 0.9f, 0.1f, 0.3f);
        RwMatrixTag m{};
        orig.Get(&m);
        CQuaternion back;
        back.Set(m);
        const float s = std::sqrt(m.up.y - m.right.x - m.at.z + 1.0f);
        CHECK(Near(back.y, orig.y));
        CHECK(Near(back.x, (0.5f / s) * (m.up.x - m.right.y)));
        CHECK(!Near(back.x, orig.x));
    }
    // CQuaternion: Euler Set mapping (single nonzero angle -> y/w).
    {
        CQuaternion q;
        q.Set(0.0f, 0.0f, 0.0f);
        CHECK(q.x == 0.0f && q.y == 0.0f && q.z == 0.0f && q.w == 1.0f);
        q.Set(1.0f, 0.0f, 0.0f);
        CHECK(Near(q.x, 0.0f) && Near(q.y, std::sin(0.5f)) &&
              Near(q.z, 0.0f) && Near(q.w, std::cos(0.5f)));
    }
    // CQuaternion: Euler Get of identity, and [0, 2pi) wrap.
    {
        float a = -1.0f, b = -1.0f, c = -1.0f;
        CQuaternion(0.0f, 0.0f, 0.0f, 1.0f).Get(&a, &b, &c);
        CHECK(a == 0.0f && b == 0.0f && c == 0.0f);
        CQuaternion(0.1f, -0.2f, 0.3f, -0.9273618f).Get(&a, &b, &c);
        CHECK(a >= 0.0f && a < 6.2831855f && b >= 0.0f &&
              b < 6.2831855f && c >= 0.0f && c < 6.2831855f);
    }
    // CQuaternion: axis/angle Get quirk angle = acos(2w).
    {
        RwV3d axis{};
        float angle = 0.0f;
        CQuaternion(0.0f, 0.0f, 0.6f, 0.4f).Get(&axis, &angle);
        CHECK(Near(angle, std::acos(0.8f)));
        CHECK(Near(axis.z, 1.0f));
    }
    // CQuaternion: Multiply — (0,0,0,1) is identity, (0,0,0,-1)
    // negates everything (device A/B 2026-12-17).
    {
        const CQuaternion q(0.1f, 0.2f, 0.3f, 0.4f);
        CQuaternion r;
        r.Multiply(q, CQuaternion(0.0f, 0.0f, 0.0f, -1.0f));
        CHECK(Near(r.x, -q.x) && Near(r.y, -q.y) && Near(r.z, -q.z) &&
              Near(r.w, -q.w));
        r.Multiply(q, CQuaternion(0.0f, 0.0f, 0.0f, 1.0f));
        CHECK(Near(r.x, q.x) && Near(r.y, q.y) && Near(r.z, q.z) &&
              Near(r.w, q.w));
    }
    // CQuaternion: Slerp endpoints (t=0 -> a, t=1 -> b; coeffA sign
    // fixed from device A/B 2026-12-17) and
    // zero-angle copy of b.
    {
        const CQuaternion a(0.0f, 0.0f, 0.0f, 1.0f);
        const CQuaternion b(0.0f, 0.0f, 0.7071068f, 0.7071068f);
        CQuaternion r;
        r.Slerp(a, b, 0.0f);
        CHECK(Near(r.w, 1.0f) && Near(r.z, 0.0f));
        r.Slerp(a, b, 1.0f);
        CHECK(Near(r.z, b.z) && Near(r.w, b.w));
        r.Slerp(b, b, 0.5f);
        CHECK(r.z == b.z && r.w == b.w);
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

    // Inline-hook guard: PC-relative heads are refused, plain ones pass.
    CHECK(gtarev::IsPcRelativeArm64(0x90000000u)); // ADRP
    CHECK(gtarev::IsPcRelativeArm64(0x14000001u)); // B
    CHECK(gtarev::IsPcRelativeArm64(0x54000060u)); // B.cond
    CHECK(gtarev::IsPcRelativeArm64(0x34000060u)); // CBZ
    CHECK(gtarev::IsPcRelativeArm64(0x18000060u)); // LDR literal
    CHECK(!gtarev::IsPcRelativeArm64(0x2D400002u)); // LDP (Normalise head)
    CHECK(!gtarev::IsPcRelativeArm64(0xD65F03C0u)); // RET
    {
        std::uint32_t jump[4];
        gtarev::EncodeAbsoluteJumpArm64(jump, 0x123456789ABCDEF0ull);
        CHECK(jump[0] == 0x58000050u && jump[1] == 0xD61F0200u);
        CHECK(jump[2] == 0x9ABCDEF0u && jump[3] == 0x12345678u);
    }

    // SHA-256 known vector: "abc".
    {
        const char* tmp = "/tmp/gtarev-sha256-test.txt";
        if (FILE* f = std::fopen(tmp, "wb")) {
            std::fputs("abc", f);
            std::fclose(f);
            CHECK(gtarev::Sha256FileHex(tmp) ==
                  "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
        }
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
