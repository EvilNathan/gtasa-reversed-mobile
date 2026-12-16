// Host tests for CWaterCannons (reversed, not
// device-verified). Every external is already reversed
// elsewhere, so all stubs are weak and come first; there is
// no not-yet-reversed base needing a strong inert stub. No
// libc/libm/std::/new/delete or vtable/typeinfo stubs; the
// vptr is never asserted.

#undef NDEBUG
#include "../source/game/Renderer/WaterCannons.h"

#include <cstdio>
#include <cstring>

static int failures;
#define CHECK(cond)                                                        \
    do {                                                                   \
        if (!(cond)) {                                                     \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            failures++;                                                    \
        }                                                                  \
    } while (0)

// ---- recording state ------------------------------------------------
// Order log entries are two chars: kind + cannon index digit.
// I=Init N=Update_NewInput O=Update_OncePerFrame R=Render
// S=audio Service.
static char g_log[128];
static int g_logLen;
static CVector* g_newInputPos;
static CVector* g_newInputSpeed;
static int16 g_onceIndex[3];
static int g_onceCalls;
static void* g_serviceEntity[3];
static int g_serviceCalls;

static int cannonIndex(const void* cannon) {
    return static_cast<int>(
        (static_cast<const char*>(cannon) -
         reinterpret_cast<const char*>(&CWaterCannons::aCannons[0])) /
        static_cast<int>(sizeof(CWaterCannon)));
}
static void logCall(char kind, const void* cannon) {
    g_log[g_logLen++] = kind;
    g_log[g_logLen++] = static_cast<char>('0' + cannonIndex(cannon));
    g_log[g_logLen] = '\0';
}
static void resetLog() {
    g_logLen = 0;
    g_log[0] = '\0';
    g_newInputPos = nullptr;
    g_newInputSpeed = nullptr;
    g_onceCalls = 0;
    g_serviceCalls = 0;
}
static void setIDs(uint32 a, uint32 b, uint32 c) {
    CWaterCannons::aCannons[0].ID = a;
    CWaterCannons::aCannons[1].ID = b;
    CWaterCannons::aCannons[2].ID = c;
    resetLog();
}

// ---- weak stubs: already reversed elsewhere -------------------------
__attribute__((weak)) void stub_cannonInit(void* self)
    asm("_ZN12CWaterCannon4InitEv");
__attribute__((weak)) void stub_cannonInit(void* self) {
    logCall('I', self);
    // Sentinel: proves UpdateOne assigns ID after Init.
    static_cast<CWaterCannon*>(self)->ID = 777;
}
__attribute__((weak)) void stub_newInput(void* self, CVector* pos,
                                         CVector* speed)
    asm("_ZN12CWaterCannon15Update_NewInputEP7CVectorS1_");
__attribute__((weak)) void stub_newInput(void* self, CVector* pos,
                                         CVector* speed) {
    logCall('N', self);
    g_newInputPos = pos;
    g_newInputSpeed = speed;
}
__attribute__((weak)) void stub_oncePerFrame(void* self, int16 index)
    asm("_ZN12CWaterCannon19Update_OncePerFrameEs");
__attribute__((weak)) void stub_oncePerFrame(void* self, int16 index) {
    logCall('O', self);
    g_onceIndex[g_onceCalls++] = index;
}
__attribute__((weak)) void stub_cannonRender(void* self)
    asm("_ZN12CWaterCannon6RenderEv");
__attribute__((weak)) void stub_cannonRender(void* self) {
    logCall('R', self);
}
__attribute__((weak)) void stub_audioService(void* entity)
    asm("_ZN25CAEWaterCannonAudioEntity7ServiceEv");
__attribute__((weak)) void stub_audioService(void* entity) {
    // Entity storage is at CWaterCannon+0x330.
    logCall('S', static_cast<char*>(entity) - 0x330);
    g_serviceEntity[g_serviceCalls++] = entity;
}

int main() {
    // aCannons stride is sizeof(CWaterCannon) = 0x3F8.
    CHECK(sizeof(CWaterCannons::aCannons) == 0xBE8);
    CHECK(reinterpret_cast<char*>(&CWaterCannons::aCannons[1]) -
              reinterpret_cast<char*>(&CWaterCannons::aCannons[0]) ==
          0x3F8);

    CVector pos{1.0f, 2.0f, 3.0f};
    CVector speed{4.0f, 5.0f, 6.0f};

    // Init: all three, in order, unconditionally.
    setIDs(1, 2, 3);
    CWaterCannons::Init();
    CHECK(std::strcmp(g_log, "I0I1I2") == 0);

    // UpdateOne match in a later cannon beats an earlier free
    // slot; no Init, pointers forwarded unchanged.
    setIDs(0, 42, 43);
    CWaterCannons::UpdateOne(43, &pos, &speed);
    CHECK(std::strcmp(g_log, "N2") == 0);
    CHECK(g_newInputPos == &pos && g_newInputSpeed == &speed);
    CHECK(CWaterCannons::aCannons[2].ID == 43);

    // UpdateOne id == 0 matches the first free cannon without
    // Init; its ID stays 0 (quirk).
    setIDs(9, 0, 0);
    CWaterCannons::UpdateOne(0, &pos, &speed);
    CHECK(std::strcmp(g_log, "N1") == 0);
    CHECK(CWaterCannons::aCannons[1].ID == 0);

    // UpdateOne claims the first free slot: Init first, then
    // ID = id (overwriting the stub sentinel), then input.
    setIDs(9, 0, 0);
    CWaterCannons::UpdateOne(55, &pos, &speed);
    CHECK(std::strcmp(g_log, "I1N1") == 0);
    CHECK(CWaterCannons::aCannons[1].ID == 55);
    CHECK(g_newInputPos == &pos && g_newInputSpeed == &speed);

    // UpdateOne with no match and no free slot drops the input.
    setIDs(1, 2, 3);
    CWaterCannons::UpdateOne(4, &pos, &speed);
    CHECK(g_logLen == 0);
    // Same for id == 0 when every cannon is claimed.
    CWaterCannons::UpdateOne(0, &pos, &speed);
    CHECK(g_logLen == 0);

    // Update: Service unconditional and interleaved per cannon;
    // Update_OncePerFrame only for ID != 0, with its index.
    setIDs(5, 0, 7);
    CWaterCannons::Update();
    CHECK(std::strcmp(g_log, "S0O0S1S2O2") == 0);
    CHECK(g_onceCalls == 2 && g_onceIndex[0] == 0 &&
          g_onceIndex[1] == 2);
    for (int i = 0; i < 3; i++)
        CHECK(g_serviceEntity[i] ==
              CWaterCannons::aCannons[i].m_AEWaterCannonAudioEntity);

    // Update with all ID == 0 still services every cannon.
    setIDs(0, 0, 0);
    CWaterCannons::Update();
    CHECK(std::strcmp(g_log, "S0S1S2") == 0);

    // Render: only ID != 0 cannons, in order, no Service.
    setIDs(0, 5, 0);
    CWaterCannons::Render();
    CHECK(std::strcmp(g_log, "R1") == 0);
    setIDs(0, 0, 0);
    CWaterCannons::Render();
    CHECK(g_logLen == 0);
    setIDs(1, 2, 3);
    CWaterCannons::Render();
    CHECK(std::strcmp(g_log, "R0R1R2") == 0);

    if (failures == 0)
        std::printf("test_water_cannons: all checks passed\n");
    return failures != 0;
}
