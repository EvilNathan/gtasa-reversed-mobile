// Host tests for CWindModifiers (reversed, not
// device-verified). TheCamera is already reversed in
// Core/Camera.cpp, so its storage here is a weak stub (the
// strong definition wins if linked); only the CPlaceable
// fields RegisterOne reads are touched, by offset.

#include "../source/game/Renderer/WindModifiers.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <limits>

#undef NDEBUG
static int failures;
#define CHECK(cond)                                                        \
    do {                                                                   \
        if (!(cond)) {                                                     \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            failures++;                                                    \
        }                                                                  \
    } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 0.0001f)

// ---- TheCamera weak stub -------------------------------------------
__attribute__((weak)) alignas(16) char stub_TheCamera[0xDB0]
    asm("TheCamera");
alignas(16) static char g_cameraMat[0x50];

template <typename T>
static T& fieldAt(void* base, int32 offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
// m_pMat at 0x18, m_transform.m_translate at 0x08 (CPlaceable).
static void setCamTranslate(float x, float y, float z) {
    fieldAt<void*>(stub_TheCamera, 0x18) = nullptr;
    fieldAt<float>(stub_TheCamera, 0x08) = x;
    fieldAt<float>(stub_TheCamera, 0x0C) = y;
    fieldAt<float>(stub_TheCamera, 0x10) = z;
}
static void setCamMatrix(float x, float y, float z) {
    fieldAt<void*>(stub_TheCamera, 0x18) = g_cameraMat;
    fieldAt<float>(g_cameraMat, 0x30) = x; // CMatrix tx/ty/tz
    fieldAt<float>(g_cameraMat, 0x34) = y;
    fieldAt<float>(g_cameraMat, 0x38) = z;
}

static void reset() {
    CWindModifiers::Number = 0;
    for (auto& e : CWindModifiers::Array)
        e = CWindModifier{};
    setCamTranslate(0.0f, 0.0f, 0.0f);
}
static void addEntry(float x, float y, float z, int32 type,
                     float multiplier) {
    CWindModifier& e = CWindModifiers::Array[CWindModifiers::Number++];
    e.Coors = CVector{x, y, z};
    e.Type = type;
    e.Multiplier = multiplier;
}
// rand() scale FindWindModifier applies for the next rand()
// after srand(seed), replicated from the disassembly.
static float expectedScale(unsigned seed) {
    std::srand(seed);
    return 1.0f +
           static_cast<float>((std::rand() & 0x1F) - 16) * 0.0005f;
}

int main() {
    // ---- RegisterOne: basic store, unchecked type/multiplier ----
    reset();
    CWindModifiers::RegisterOne(CVector{10.0f, 20.0f, 30.0f}, 7, -2.5f);
    CHECK(CWindModifiers::Number == 1);
    CHECK_F(CWindModifiers::Array[0].Coors.x, 10.0f);
    CHECK_F(CWindModifiers::Array[0].Coors.y, 20.0f);
    CHECK_F(CWindModifiers::Array[0].Coors.z, 30.0f);
    CHECK(CWindModifiers::Array[0].Type == 7);
    CHECK_F(CWindModifiers::Array[0].Multiplier, -2.5f);

    // ---- RegisterOne: camera distance gate (>= 200 rejects) ----
    reset();
    CWindModifiers::RegisterOne(CVector{200.0f, 0.0f, 0.0f}, 1, 1.0f);
    CHECK(CWindModifiers::Number == 0);
    CWindModifiers::RegisterOne(CVector{0.0f, 0.0f, -250.0f}, 1, 1.0f);
    CHECK(CWindModifiers::Number == 0);
    CWindModifiers::RegisterOne(CVector{199.0f, 0.0f, 0.0f}, 1, 1.0f);
    CHECK(CWindModifiers::Number == 1);

    // NaN distance is not >= 200, so it registers (quirk).
    reset();
    const float nan = std::numeric_limits<float>::quiet_NaN();
    CWindModifiers::RegisterOne(CVector{nan, 0.0f, 0.0f}, 1, 1.0f);
    CHECK(CWindModifiers::Number == 1);
    CHECK(std::isnan(CWindModifiers::Array[0].Coors.x));

    // ---- RegisterOne: capacity (15 ok, 16th fills, then full) ----
    reset();
    for (int i = 0; i < 16; i++)
        CWindModifiers::RegisterOne(CVector{1.0f, 0.0f, 0.0f}, 1, 1.0f);
    CHECK(CWindModifiers::Number == 16);
    CWindModifiers::RegisterOne(CVector{1.0f, 0.0f, 0.0f}, 1, 9.0f);
    CHECK(CWindModifiers::Number == 16);
    CHECK_F(CWindModifiers::Array[15].Multiplier, 1.0f);

    // ---- RegisterOne: m_pMat position wins over m_translate ----
    reset();
    setCamTranslate(1000.0f, 0.0f, 0.0f); // far via translate
    setCamMatrix(0.0f, 0.0f, 0.0f);       // near via matrix
    CWindModifiers::RegisterOne(CVector{10.0f, 0.0f, 0.0f}, 1, 1.0f);
    CHECK(CWindModifiers::Number == 1);
    reset();
    setCamTranslate(0.0f, 0.0f, 0.0f);
    setCamMatrix(1000.0f, 0.0f, 0.0f);
    CWindModifiers::RegisterOne(CVector{10.0f, 0.0f, 0.0f}, 1, 1.0f);
    CHECK(CWindModifiers::Number == 0);

    // ---- FindWindModifier: no entries, outputs/rand untouched ----
    reset();
    float px = 3.0f, py = 4.0f;
    std::srand(42);
    CHECK(!CWindModifiers::FindWindModifier(CVector{0, 0, 0}, &px, &py));
    CHECK_F(px, 3.0f);
    CHECK_F(py, 4.0f);
    const int afterMiss = std::rand();
    std::srand(42);
    CHECK(std::rand() == afterMiss); // miss consumed no rand()

    CWindModifiers::Number = -3; // Number < 1 also misses
    CHECK(!CWindModifiers::FindWindModifier(CVector{0, 0, 0}, &px, &py));
    CHECK_F(px, 3.0f);

    // ---- FindWindModifier: only HELI, only Number entries ----
    reset();
    addEntry(0.0f, 0.0f, 0.0f, CWindModifier::EMPTY, 1.0f);
    addEntry(0.0f, 0.0f, 0.0f, 2, 1.0f);
    px = 3.0f;
    py = 4.0f;
    CHECK(!CWindModifiers::FindWindModifier(CVector{10, 0, 0}, &px, &py));
    CHECK_F(px, 3.0f);
    reset();
    addEntry(0.0f, 0.0f, 0.0f, CWindModifier::EMPTY, 1.0f);
    CWindModifiers::Array[1].Coors = CVector{0, 0, 0};
    CWindModifiers::Array[1].Type = CWindModifier::HELI;
    CWindModifiers::Array[1].Multiplier = 1.0f;
    CHECK(!CWindModifiers::FindWindModifier(CVector{10, 0, 0}, &px, &py));

    // ---- FindWindModifier: basic hit, added to outputs ----
    // heightDiff=|15-0|=15 -> 1-15/40=0.625; dist=10<20 ->
    // radial 1; factor=0.625*0.2=0.125; out=(10*0.125/10, 0).
    reset();
    addEntry(0.0f, 0.0f, 0.0f, CWindModifier::HELI, 1.0f);
    px = 1.0f;
    py = 2.0f;
    const float scale = expectedScale(12345);
    std::srand(12345);
    CHECK(CWindModifiers::FindWindModifier(CVector{10, 0, 0}, &px, &py));
    CHECK_F(px, 1.0f + 0.125f * scale);
    CHECK_F(py, 2.0f);
    // Exactly one rand() consumed.
    const int afterHit = std::rand();
    std::srand(12345);
    std::rand();
    CHECK(std::rand() == afterHit);

    // Multiplier and dy direction.
    reset();
    addEntry(0.0f, 0.0f, 0.0f, CWindModifier::HELI, 2.0f);
    px = 0.0f;
    py = 0.0f;
    std::srand(12345);
    CHECK(CWindModifiers::FindWindModifier(CVector{0, 10, 0}, &px, &py));
    CHECK_F(px, 0.0f);
    CHECK_F(py, 0.25f * scale);

    // Radial falloff 20..50: dist=35 -> radial=1-15/30=0.5,
    // factor=0.625*0.2*0.5=0.0625, dx/dist=1.
    reset();
    addEntry(0.0f, 0.0f, 0.0f, CWindModifier::HELI, 1.0f);
    px = 0.0f;
    py = 0.0f;
    std::srand(12345);
    CHECK(CWindModifiers::FindWindModifier(CVector{35, 0, 0}, &px, &py));
    CHECK_F(px, 0.0625f * scale);

    // ---- FindWindModifier: height gate (40 exact rejects) ----
    reset();
    addEntry(0.0f, 0.0f, 55.0f, CWindModifier::HELI, 1.0f);
    px = 3.0f;
    py = 4.0f;
    // |(0+15)-55| = 40, and dist would be < 50 in xy.
    CHECK(!CWindModifiers::FindWindModifier(CVector{10, 0, 0}, &px, &py));
    reset();
    addEntry(0.0f, 0.0f, -25.0f, CWindModifier::HELI, 1.0f);
    CHECK(!CWindModifiers::FindWindModifier(CVector{10, 0, 0}, &px, &py));
    CHECK_F(px, 3.0f);

    // ---- FindWindModifier: distance gate (50 exact rejects) ----
    reset();
    addEntry(0.0f, 0.0f, 0.0f, CWindModifier::HELI, 1.0f);
    px = 3.0f;
    py = 4.0f;
    CHECK(!CWindModifiers::FindWindModifier(CVector{30, 40, 0}, &px, &py));
    CHECK_F(px, 3.0f);
    CHECK_F(py, 4.0f);

    // ---- FindWindModifier: last match wins, never summed ----
    reset();
    addEntry(0.0f, 0.0f, 0.0f, CWindModifier::HELI, 1.0f);
    addEntry(20.0f, 0.0f, 0.0f, CWindModifier::HELI, 1.0f);
    px = 0.0f;
    py = 0.0f;
    std::srand(12345);
    // Second entry: dx=-10, same factor 0.125 -> outX=-0.125.
    CHECK(CWindModifiers::FindWindModifier(CVector{10, 0, 0}, &px, &py));
    CHECK_F(px, -0.125f * scale);
    CHECK_F(py, 0.0f);

    // ---- FindWindModifier: coincident coors -> NaN, still true ----
    reset();
    addEntry(5.0f, 5.0f, 5.0f, CWindModifier::HELI, 1.0f);
    px = 1.0f;
    py = 2.0f;
    CHECK(CWindModifiers::FindWindModifier(CVector{5, 5, 5}, &px, &py));
    CHECK(std::isnan(px));
    CHECK(std::isnan(py));

    if (failures == 0)
        std::printf("test_wind_modifiers: all checks passed\n");
    return failures ? 1 : 0;
}
