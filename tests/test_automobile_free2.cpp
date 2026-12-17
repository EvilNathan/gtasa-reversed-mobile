// Host tests for the Vehicles/Automobile.cpp free functions
// (AutomobileFree2, reversed, not device-verified). Weak stub
// for the already-reversed external RpMatFXMaterialSetEffects
// (Renderer/RpMatFx.cpp); no libc/libm/std::/new/delete/vtable
// stubs.
#include "../source/game/Vehicles/AutomobileFree2.h"

#include <cstdio>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

// ---- weak stub: reversed external ----
// Original symbol carries the RpMatFXMaterialFlags enum type;
// declare the stub by asm label so the test does not need the
// enum definition.
static int g_setEffectsCalls;
static RpMaterial* g_lastMaterial;
static int32 g_lastEffects;
static char g_setEffectsReturn;
__attribute__((weak)) RpMaterial* stubSetEffects(RpMaterial* material,
                                                 int32 effects)
    asm("_Z25RpMatFXMaterialSetEffectsP10RpMaterial"
        "20RpMatFXMaterialFlags");
__attribute__((weak)) RpMaterial* stubSetEffects(RpMaterial* material,
                                                 int32 effects) {
    g_setEffectsCalls++;
    g_lastMaterial = material;
    g_lastEffects = effects;
    // Deliberately not `material`: DisableMatFx must return its
    // argument, not this result.
    return reinterpret_cast<RpMaterial*>(&g_setEffectsReturn);
}

int main() {
    // GetCurrentAtomicObjectCB: only bit 2 of byte +0x02 counts.
    alignas(16) char objectBytes[0x10] = {};
    RwObject* object = reinterpret_cast<RwObject*>(objectBytes);
    void* found = nullptr;

    objectBytes[2] = 0x04;
    CHECK(GetCurrentAtomicObjectCB(object, &found) == object);
    CHECK(found == objectBytes);

    // Other bits / other bytes do not match, and data is left
    // untouched; the object is still returned.
    for (int32 i = 0; i < 0x10; i++)
        objectBytes[i] = char(0xFF);
    objectBytes[2] = char(0xFB); // every bit except bit 2
    found = nullptr;
    CHECK(GetCurrentAtomicObjectCB(object, &found) == object);
    CHECK(found == nullptr);

    objectBytes[2] = 0x00;
    CHECK(GetCurrentAtomicObjectCB(object, &found) == object);
    CHECK(found == nullptr);

    // A later match overwrites an earlier one (last wins, as
    // RwFrameForAllObjects walks the frame's objects).
    objectBytes[2] = 0x04;
    alignas(16) char otherBytes[0x10] = {};
    otherBytes[2] = 0x04;
    RwObject* other = reinterpret_cast<RwObject*>(otherBytes);
    found = nullptr;
    GetCurrentAtomicObjectCB(object, &found);
    GetCurrentAtomicObjectCB(other, &found);
    CHECK(found == otherBytes);

    // DisableMatFx: effects cleared to 0, data ignored, the
    // material argument returned (not the callee's result).
    alignas(16) char materialBytes[0x28] = {};
    RpMaterial* material =
        reinterpret_cast<RpMaterial*>(materialBytes);
    char data = 0;
    g_setEffectsCalls = 0;
    CHECK(DisableMatFx(material, &data) == material);
    CHECK(g_setEffectsCalls == 1);
    CHECK(g_lastMaterial == material);
    CHECK(g_lastEffects == 0);

    // Null material/data pass straight through.
    CHECK(DisableMatFx(nullptr, nullptr) == nullptr);
    CHECK(g_setEffectsCalls == 2);
    CHECK(g_lastMaterial == nullptr);
    CHECK(g_lastEffects == 0);

    if (failures == 0)
        std::printf("test_automobile_free2: all checks passed\n");
    return failures != 0;
}
