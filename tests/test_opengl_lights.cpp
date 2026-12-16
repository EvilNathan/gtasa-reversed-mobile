// Host tests for OpenGLLights (opengllights.cpp, 16
// functions; reversed, NOT verified on device). Externals
// are stubbed weak here, ahead of the out-of-line
// definitions under test, so the real definitions win when
// linked. No libc/libm/std::/new/delete/vtable/typeinfo
// stubs.

#undef NDEBUG
#include "../source/game/Renderer/OpenGLLights.h"

#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

// ---- weak stubs for the externals ---------------------------

__attribute__((weak)) void* RwEngineInstance;

static float fakeMatrix[16];
__attribute__((weak)) RwMatrixTag* RwFrameGetLTM(RwFrame*) {
    return reinterpret_cast<RwMatrixTag*>(fakeMatrix);
}

static float coneAngle = 0.5f;
__attribute__((weak)) float RpLightGetConeAngle(const RpLight*) {
    return coneAngle;
}

using ConstructCB = void* (*)(void*, int32, int32);
using DestructCB = void* (*)(void*, int32, int32);
using CopyCB = void* (*)(void*, const void*, int32, int32);
static ConstructCB capturedCtor;
static DestructCB capturedDtor;
static CopyCB capturedCopy;
static int32 registerSize;
static uint32 registerPluginID;
static int32 registerReturn = 0x68;
__attribute__((weak)) int32 RpLightRegisterPlugin(
    int32 size, uint32 pluginID, ConstructCB constructCB,
    DestructCB destructCB, CopyCB copyCB) {
    registerSize = size;
    registerPluginID = pluginID;
    capturedCtor = constructCB;
    capturedDtor = destructCB;
    capturedCopy = copyCB;
    return registerReturn;
}

struct GlCall {
    const char* fn;
    uint32 a;
    uint32 b;
    float v[4];
};
static GlCall glCalls[256];
static int glCallCount;
static void Record(const char* fn, uint32 a, uint32 b,
                   const float* v) {
    GlCall& call = glCalls[glCallCount++];
    call.fn = fn;
    call.a = a;
    call.b = b;
    for (int i = 0; i < 4; i++)
        call.v[i] = v ? v[i] : 0.0f;
}
static uint32 isEnabledReturn;
__attribute__((weak)) uint32 emu_glIsEnabled(uint32 cap) {
    Record("IsEnabled", cap, 0, nullptr);
    return isEnabledReturn;
}
__attribute__((weak)) void emu_glEnable(uint32 cap) {
    Record("Enable", cap, 0, nullptr);
}
__attribute__((weak)) void emu_glDisable(uint32 cap) {
    Record("Disable", cap, 0, nullptr);
}
__attribute__((weak)) void emu_glLightf(uint32 light,
                                         uint32 pname,
                                         float param) {
    float v[4] = {param, 0, 0, 0};
    Record("Lightf", light, pname, v);
}
__attribute__((weak)) void emu_glLightfv(uint32 light,
                                          uint32 pname,
                                          const float* params) {
    Record("Lightfv", light, pname, params);
}
__attribute__((weak)) void emu_glLightModelfv(
    uint32 pname, const float* params) {
    Record("LightModelfv", pname, 0, params);
}
__attribute__((weak)) void emu_glMaterialfv(
    uint32 face, uint32 pname, const float* params) {
    Record("Materialfv", face, pname, params);
}
__attribute__((weak)) void emu_glColorMaterial(uint32 face,
                                                uint32 mode) {
    Record("ColorMaterial", face, mode, nullptr);
}

// ---- fake engine / world / lights ---------------------------

static char engineBuffer[0x260];
static RpWorld fakeWorld;
static int mallocCalls;
static uint32 mallocSize;
static bool mallocFail;
static int freeCalls;
static void* FakeMalloc(uint32 size) {
    mallocCalls++;
    mallocSize = size;
    return mallocFail ? nullptr : std::calloc(1, size);
}
static void FakeFree(void* ptr) {
    freeCalls++;
    std::free(ptr);
}
static void SetupEngine() {
    std::memset(engineBuffer, 0, sizeof(engineBuffer));
    *reinterpret_cast<RpWorld**>(engineBuffer + 0x8) =
        &fakeWorld;
    *reinterpret_cast<void**>(engineBuffer + 0x248) =
        reinterpret_cast<void*>(&FakeMalloc);
    *reinterpret_cast<void**>(engineBuffer + 0x250) =
        reinterpret_cast<void*>(&FakeFree);
    RwEngineInstance = engineBuffer;
    std::memset(&fakeWorld, 0, sizeof(fakeWorld));
    RwLLLink* head = &fakeWorld.directionalLightList.link;
    head->next = head;
    head->prev = head;
}

struct FakeLight {
    RpLight light;
    RpOpenGLLightPlugin plugin;
};
static void InitLight(FakeLight* fake, uint8 subType,
                      uint8 flags, bool main) {
    std::memset(fake, 0, sizeof(*fake));
    fake->light.object.object.subType = subType;
    fake->light.object.object.flags = flags;
    fake->light.isMainLight = main ? 1 : 0;
    fake->light.radius = 2.0f;
    fake->light.color[0] = 0.1f;
    fake->light.color[1] = 0.2f;
    fake->light.color[2] = 0.3f;
    fake->light.color[3] = 1.0f;
    capturedCtor(&fake->light, 0, 0);
}
static void AddToWorld(FakeLight* fake) {
    RwLLLink* head = &fakeWorld.directionalLightList.link;
    RwLLLink* node = &fake->light.inWorld;
    node->next = head;
    node->prev = head->prev;
    head->prev->next = node;
    head->prev = node;
}
static bool Near(float a, float b) {
    return std::fabs(a - b) < 1e-5f;
}

int main() {
    SetupEngine();

    // Plugin attach + ctor/dtor/copy + accessors.
    assert(_rpOpenGLLightPluginAttach() == 1);
    assert(registerSize == 0x10 && registerPluginID == 0x505);
    FakeLight light;
    InitLight(&light, rpLIGHTSPOTSOFT, 3, false);
    assert(Near(light.plugin.softSpotExponent, 5.0f));
    assert(Near(light.plugin.attenuation.constant, 1.0f));
    assert(Near(light.plugin.attenuation.linear, 0.0f));
    assert(Near(light.plugin.attenuation.quadratic, 5.0f));
    assert(capturedCtor(nullptr, 0, 0) == nullptr);
    assert(capturedDtor(&light.light, 0, 0) == &light.light);
    FakeLight other;
    InitLight(&other, rpLIGHTPOINT, 3, false);
    RpOpenGLLightAttentuation params = {2.0f, 3.0f, 4.0f};
    RpOpenGLLightSetAttenuationParams(&light.light, &params);
    RpOpenGLLightAttentuation got =
        RpOpenGLLightGetAttenuationParams(&light.light);
    assert(Near(got.constant, 2.0f) && Near(got.linear, 3.0f) &&
           Near(got.quadratic, 4.0f));
    assert(capturedCopy(&other.light, &light.light, 0, 0) ==
           &other.light);
    assert(Near(other.plugin.attenuation.quadratic, 4.0f));
    assert(capturedCopy(&other.light, nullptr, 0, 0) ==
           nullptr); // quirk
    assert(capturedCopy(nullptr, &light.light, 0, 0) ==
           nullptr);
    RpOpenGLLightSetSoftSpotExponent(&light.light, 7.5f);
    assert(Near(RpOpenGLLightGetSoftSpotExponent(&light.light),
                7.5f));
    RpOpenGLLightSetSoftSpotExponent(&other.light, 9.0f);
    assert(Near(RpOpenGLLightGetSoftSpotExponent(&other.light),
                0.0f)); // not soft-spot: untouched, reads 0
    registerReturn = -1;
    assert(_rpOpenGLLightPluginAttach() == 0);
    registerReturn = 0x68;
    assert(_rpOpenGLLightPluginAttach() == 1);

    // GetNextLightApplied / ClearLightApplied quirks.
    ClearLightApplied();
    assert(GetNextLightApplied() == 1); // slot 0 unchecked
    openglLightApplied[0] = 1;
    assert(GetNextLightApplied() == 1);
    for (int i = 1; i < 7; i++)
        openglLightApplied[i] = 1;
    assert(GetNextLightApplied() == -1); // slot 7 free: -1
    openglLightApplied[7] = 1;
    assert(GetNextLightApplied() == 7); // slot 7 taken: 7
    ClearLightApplied();
    for (int i = 0; i < 8; i++)
        assert(openglLightApplied[i] == 0);

    // Open / Close.
    isEnabledReturn = 0x101; // & 0xFF quirk -> enabled
    glCallCount = 0;
    assert(_rwOpenGLLightsOpen() == 1);
    assert(mallocSize == 0x20);
    assert(_rwOpenGLLightingEnabled == 1);
    assert(_rwOpenGLColorMaterialEnabled == 1);
    assert(_rwOpenGLNormalizeEnabled == 1);
    assert(Near(_rwOpenGLOpaqueBlack[3], 1.0f));
    assert(glCallCount == 11); // 3 caps + 8 lights
    glCallCount = 0;
    assert(_rwOpenGLLightsClose() == 1);
    assert(glCallCount == 8); // all 8 were enabled
    assert(freeCalls == 1);
    assert(_rwOpenGLLightsClose() == 1); // no status: still 1
    assert(freeCalls == 1);
    mallocFail = true;
    isEnabledReturn = 0;
    assert(_rwOpenGLLightsOpen() == 0);
    assert(_rwOpenGLLightingEnabled == 0);
    mallocFail = false;
    assert(_rwOpenGLLightsOpen() == 1); // status all zero now

    // Enable / disable lighting.
    glCallCount = 0;
    _rwOpenGLLightsEnable(1);
    assert(glCallCount == 2);
    assert(std::strcmp(glCalls[0].fn, "LightModelfv") == 0);
    assert(glCalls[0].a == 0xB53);
    assert(Near(glCalls[0].v[0], 0.0f)); // opaque black
    assert(std::strcmp(glCalls[1].fn, "Enable") == 0 &&
           glCalls[1].a == 0xB50);
    assert(_rwOpenGLLightingEnabled == 1);
    _rwOpenGLLightsEnable(0);
    assert(_rwOpenGLLightingEnabled == 0);
    glCallCount = 0;
    _rwOpenGLLightsEnable(0); // already off: no calls
    assert(glCallCount == 0);

    // Global lights: ambient + directional main + filtered.
    std::memset(fakeMatrix, 0, sizeof(fakeMatrix));
    fakeMatrix[8] = 1.0f;  // at
    fakeMatrix[9] = 2.0f;
    fakeMatrix[10] = 3.0f;
    FakeLight ambient, directional, filtered;
    InitLight(&ambient, rpLIGHTAMBIENT, 3, false);
    InitLight(&directional, rpLIGHTDIRECTIONAL, 3, true);
    InitLight(&filtered, rpLIGHTDIRECTIONAL, 0, false);
    AddToWorld(&ambient);
    AddToWorld(&directional);
    AddToWorld(&filtered);
    glCallCount = 0;
    assert(_rwOpenGLLightsGlobalLightsEnable(
               static_cast<RpLightFlag>(3)) == 1);
    assert(Near(openglAmbientLight.red, 0.1f));
    assert(Near(openglAmbientLight.alpha, 1.0f));
    assert(openglLightApplied[0] == 1);
    assert(glCallCount == 5); // pos/ambient/diffuse/cutoff/enable
    assert(glCalls[0].a == 0x4000 && glCalls[0].b == 0x1203);
    assert(Near(glCalls[0].v[0], -1.0f) &&
           Near(glCalls[0].v[2], -3.0f) &&
           Near(glCalls[0].v[3], 0.0f));
    assert(glCalls[3].b == 0x1206 &&
           Near(glCalls[3].v[0], 180.0f));
    // Ambient applied -> light model uses opaque white.
    glCallCount = 0;
    _rwOpenGLLightsEnable(1);
    assert(Near(glCalls[0].v[0], 1.0f));
    // Empty world: applied cleared, GL light 0 disabled.
    SetupEngine();
    glCallCount = 0;
    assert(_rwOpenGLLightsGlobalLightsEnable(
               static_cast<RpLightFlag>(3)) == 0);
    assert(openglLightApplied[0] == 0);
    assert(glCallCount == 1 &&
           std::strcmp(glCalls[0].fn, "Disable") == 0 &&
           glCalls[0].a == 0x4000);

    // Local light: point, soft spot, unknown, radius 0, full.
    fakeMatrix[12] = 4.0f; // pos
    fakeMatrix[13] = 5.0f;
    fakeMatrix[14] = 6.0f;
    FakeLight point;
    InitLight(&point, rpLIGHTPOINT, 3, false);
    RpOpenGLLightSetAttenuationParams(&point.light, &params);
    ClearLightApplied();
    glCallCount = 0;
    assert(_rwOpenGLLightsLocalLightEnable(&point.light) == 1);
    assert(openglLightApplied[1] == 1);
    // diffuse, position, 3 attenuation, cutoff, enable
    assert(glCallCount == 7);
    assert(glCalls[1].b == 0x1203 &&
           Near(glCalls[1].v[0], 4.0f) &&
           Near(glCalls[1].v[3], 1.0f));
    assert(glCalls[2].b == 0x1207 &&
           Near(glCalls[2].v[0], 2.0f));
    assert(glCalls[3].b == 0x1208 &&
           Near(glCalls[3].v[0], 1.5f)); // 3 / radius
    assert(glCalls[4].b == 0x1209 &&
           Near(glCalls[4].v[0], 1.0f)); // 4 / radius^2
    assert(glCalls[5].b == 0x1206 &&
           Near(glCalls[5].v[0], 180.0f));

    FakeLight soft;
    InitLight(&soft, rpLIGHTSPOTSOFT, 3, false);
    RpOpenGLLightSetSoftSpotExponent(&soft.light, 7.5f);
    glCallCount = 0;
    assert(_rwOpenGLLightsLocalLightEnable(&soft.light) == 1);
    assert(openglLightApplied[2] == 1);
    assert(glCalls[5].b == 0x1204 &&
           Near(glCalls[5].v[0], 1.0f)); // at, unnegated
    assert(glCalls[6].b == 0x1206 &&
           Near(glCalls[6].v[0], 0.5f * 57.29578f));
    assert(glCalls[7].b == 0x1205 &&
           Near(glCalls[7].v[0], 7.5f));

    FakeLight unknown;
    InitLight(&unknown, rpLIGHTDIRECTIONAL, 3, false);
    glCallCount = 0;
    assert(_rwOpenGLLightsLocalLightEnable(&unknown.light) ==
           0);
    assert(glCallCount == 5); // state sent before the switch
    assert(openglLightApplied[3] == 0);

    FakeLight zeroRadius;
    InitLight(&zeroRadius, rpLIGHTPOINT, 3, false);
    zeroRadius.light.radius = 0.0f;
    glCallCount = 0;
    assert(_rwOpenGLLightsLocalLightEnable(
               &zeroRadius.light) == 1);
    assert(glCallCount == 0);
    assert(openglLightApplied[3] == 0);

    for (int i = 1; i < 8; i++)
        openglLightApplied[i] = 1;
    glCallCount = 0;
    assert(_rwOpenGLLightsLocalLightEnable(&point.light) ==
           1); // full table quirk
    assert(glCallCount == 0);
    ClearLightApplied();

    // Material properties: plain, vertex colour, emission.
    openglAmbientLight = {0.5f, 0.25f, 0.125f, 0.75f};
    RpMaterial material;
    std::memset(&material, 0, sizeof(material));
    material.color = {255, 255, 255, 255};
    material.ambient = 0.5f;
    material.specular = 9.0f; // ignored
    material.diffuse = 0.8f;
    _rwOpenGLColorMaterialEnabled = 1;
    glCallCount = 0;
    _rwOpenGLLightsSetMaterialProperties(&material, 0);
    assert(glCallCount == 4); // diffuse, ambient, disable, emis.
    assert(glCalls[0].b == 0x1201 &&
           Near(glCalls[0].v[0], 0.8f) &&
           Near(glCalls[0].v[3], 1.0f));
    assert(glCalls[1].b == 0x1200 &&
           Near(glCalls[1].v[0], 0.25f) &&
           Near(glCalls[1].v[3], 1.0f)); // alpha forced 1
    assert(std::strcmp(glCalls[2].fn, "Disable") == 0);
    assert(glCalls[3].b == 0x1600 &&
           Near(glCalls[3].v[3], 1.0f)); // opaque black
    assert(_rwOpenGLColorMaterialEnabled == 0);

    material.color = {128, 64, 32, 200};
    material.ambient = 1.0f;
    material.diffuse = 1.0f;
    glCallCount = 0;
    _rwOpenGLLightsSetMaterialProperties(&material, 0x48);
    assert(glCallCount == 4); // diffuse, ambient, enable, CM
    assert(Near(glCalls[0].v[0], 128.0f / 255.0f));
    assert(Near(glCalls[0].v[3], 200.0f / 255.0f));
    assert(Near(glCalls[1].v[0],
                0.5f * 128.0f / 255.0f));
    assert(Near(glCalls[1].v[3], 200.0f / 255.0f));
    assert(std::strcmp(glCalls[3].fn, "ColorMaterial") == 0 &&
           glCalls[3].b == 0x1600);
    assert(_rwOpenGLColorMaterialEnabled == 1);

    // White colour takes the plain path even with flag 0x40.
    material.color = {255, 255, 255, 255};
    material.ambient = 1.0f;
    material.diffuse = 0.8f;
    glCallCount = 0;
    _rwOpenGLLightsSetMaterialProperties(&material, 0x40);
    assert(Near(glCalls[0].v[0], 0.8f));
    assert(Near(glCalls[1].v[0], 0.5f)); // ambient untouched
    assert(Near(glCalls[1].v[3], 1.0f));

    assert(_rwOpenGLLightsClose() == 1);
    std::printf("test_opengl_lights OK\n");
    return 0;
}
