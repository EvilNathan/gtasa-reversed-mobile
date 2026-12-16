// OpenGLLights.cpp — see OpenGLLights.h. Bodies from the
// arm64 disassembly of RWMBR/SDK/world/pipe/p2/mbr/
// opengllights.cpp in the locked target (0x2CC584..0x2CD0EC).
// Status: reversed, NOT verified on device.

#include "OpenGLLights.h"

#include <cstring>

// GL constants (values TERAMATI, names INFERENSI from the
// standard OpenGL enums).
namespace {
constexpr uint32 GL_LIGHT0 = 0x4000;
constexpr uint32 GL_AMBIENT = 0x1200;
constexpr uint32 GL_DIFFUSE = 0x1201;
constexpr uint32 GL_POSITION = 0x1203;
constexpr uint32 GL_SPOT_DIRECTION = 0x1204;
constexpr uint32 GL_SPOT_EXPONENT = 0x1205;
constexpr uint32 GL_SPOT_CUTOFF = 0x1206;
constexpr uint32 GL_CONSTANT_ATTENUATION = 0x1207;
constexpr uint32 GL_LINEAR_ATTENUATION = 0x1208;
constexpr uint32 GL_QUADRATIC_ATTENUATION = 0x1209;
constexpr uint32 GL_FRONT = 0x404;
constexpr uint32 GL_EMISSION = 0x1600;
constexpr uint32 GL_LIGHTING = 0xB50;
constexpr uint32 GL_LIGHT_MODEL_AMBIENT = 0xB53;
constexpr uint32 GL_COLOR_MATERIAL = 0xB57;
constexpr uint32 GL_NORMALIZE = 0xBA1;

char* Engine() {
    return static_cast<char*>(RwEngineInstance);
}
RpWorld* CurrentWorld() { // engine +0x08
    return *reinterpret_cast<RpWorld**>(Engine() + 0x8);
}
using RwMallocFn = void* (*)(uint32 size);
using RwFreeFn = void (*)(void* ptr);
RwMallocFn EngineMalloc() { // engine +0x248
    return *reinterpret_cast<RwMallocFn*>(Engine() + 0x248);
}
RwFreeFn EngineFree() { // engine +0x250
    return *reinterpret_cast<RwFreeFn*>(Engine() + 0x250);
}
// RwMatrixTag at (+0x20) / pos (+0x30) by offset, see header.
const float* MatrixAt(const RwMatrixTag* matrix) {
    return reinterpret_cast<const float*>(matrix) + 8;
}
const float* MatrixPos(const RwMatrixTag* matrix) {
    return reinterpret_cast<const float*>(matrix) + 12;
}
} // namespace

// ---- module state (addresses in the header) -----------------
uint32 openglLightApplied[8];
RwRGBAReal openglAmbientLight;
float _rwOpenGLOpaqueBlack[4];
RwBool _rwOpenGLLightingEnabled;
RwBool _rwOpenGLColorMaterialEnabled;
RwBool _rwOpenGLNormalizeEnabled;

static int32 rpOpenGLLightOffset;   // 0x89B2EC
static bool openglLightsMaxLights;     // 0x89B2F0
static float openglOpaqueWhite[4];  // 0x89B300
static RwBool* openglLightStatus;   // 0x89B310
static bool openglUseAmbientLight;   // 0x89B318

static RpOpenGLLightPlugin* PluginData(void* light) {
    return reinterpret_cast<RpOpenGLLightPlugin*>(
        static_cast<char*>(light) + rpOpenGLLightOffset);
}
static const RpOpenGLLightPlugin* PluginData(const void* light) {
    return reinterpret_cast<const RpOpenGLLightPlugin*>(
        static_cast<const char*>(light) + rpOpenGLLightOffset);
}

// 0x2CC584. Slot 0 is never checked and the slot-7 test is
// inverted: free slot 7 returns -1, taken slot 7 returns 7.
int32 GetNextLightApplied() {
    for (int32 i = 1; i < 7; i++) {
        if (!openglLightApplied[i])
            return i;
    }
    return openglLightApplied[7] ? 7 : -1;
}

// 0x2CC600
void ClearLightApplied() {
    std::memset(openglLightApplied, 0,
                sizeof(openglLightApplied));
}

// 0x2CC614
RwBool _rpOpenGLLightPluginAttach() {
    rpOpenGLLightOffset = RpLightRegisterPlugin(
        0x10, 0x505, openglLightConstructor,
        openglLightDestructor, openglLightCopy);
    return rpOpenGLLightOffset >= 0;
}

// 0x2CC65C. Default { softSpotExponent 5, attenuation
// { 1, 0, 5 } } (rodata 0x71A250, TERAMATI).
static void* openglLightConstructor(void* object, int32, int32) {
    if (object) {
        *PluginData(object) = {5.0f, {1.0f, 0.0f, 5.0f}};
    }
    return object;
}

// 0x2CC678: bare ret, object returned unchanged.
static void* openglLightDestructor(void* object, int32, int32) {
    return object;
}

// 0x2CC67C. Returns nullptr when either side is null.
static void* openglLightCopy(void* dst, const void* src, int32,
                             int32) {
    if (!dst || !src)
        return nullptr;
    *PluginData(dst) = *PluginData(src);
    return dst;
}

// 0x2CC6A4
RwBool _rwOpenGLLightsOpen() {
    openglLightsMaxLights = true;
    _rwOpenGLOpaqueBlack[0] = 0.0f;
    _rwOpenGLOpaqueBlack[1] = 0.0f;
    _rwOpenGLOpaqueBlack[2] = 0.0f;
    _rwOpenGLOpaqueBlack[3] = 1.0f;
    openglOpaqueWhite[0] = 1.0f;
    openglOpaqueWhite[1] = 1.0f;
    openglOpaqueWhite[2] = 1.0f;
    openglOpaqueWhite[3] = 1.0f;
    _rwOpenGLLightingEnabled =
        (emu_glIsEnabled(GL_LIGHTING) & 0xFF) != 0;
    _rwOpenGLColorMaterialEnabled =
        (emu_glIsEnabled(GL_COLOR_MATERIAL) & 0xFF) != 0;
    _rwOpenGLNormalizeEnabled =
        (emu_glIsEnabled(GL_NORMALIZE) & 0xFF) != 0;
    openglLightStatus = static_cast<RwBool*>(
        EngineMalloc()(openglLightsMaxLights ? 0x20 : 0));
    if (!openglLightStatus)
        return 0;
    if (openglLightsMaxLights) {
        for (int32 i = 0; i < (openglLightsMaxLights ? 8 : 0);
             i++) {
            openglLightStatus[i] =
                (emu_glIsEnabled(GL_LIGHT0 + i) & 0xFF) != 0;
        }
    }
    return 1;
}

// 0x2CC7BC. Always returns 1.
RwBool _rwOpenGLLightsClose() {
    if (openglLightStatus) {
        if (openglLightsMaxLights) {
            for (int32 i = 0;
                 i < ((openglLightsMaxLights & 1) ? 8 : 0); i++) {
                if (openglLightStatus[i]) {
                    emu_glDisable(GL_LIGHT0 + i);
                    openglLightStatus[i] = 0;
                }
            }
        }
        EngineFree()(openglLightStatus);
        openglLightStatus = nullptr;
    }
    return 1;
}

// 0x2CC850
void _rwOpenGLLightsEnable(int32 enable) {
    if (enable) {
        emu_glLightModelfv(GL_LIGHT_MODEL_AMBIENT,
                           openglUseAmbientLight
                               ? openglOpaqueWhite
                               : _rwOpenGLOpaqueBlack);
        if (!_rwOpenGLLightingEnabled) {
            emu_glEnable(GL_LIGHTING);
            _rwOpenGLLightingEnabled = 1;
        }
    } else if (_rwOpenGLLightingEnabled) {
        emu_glDisable(GL_LIGHTING);
        _rwOpenGLLightingEnabled = 0;
    }
}

// 0x2CC8D8
RwBool _rwOpenGLLightsGlobalLightsEnable(RpLightFlag flags) {
    RpWorld* world = CurrentWorld();
    RwBool result = 0;
    openglUseAmbientLight = false;
    openglAmbientLight = {0.0f, 0.0f, 0.0f, 1.0f};
    ClearLightApplied();

    RwLLLink* head = &world->directionalLightList.link;
    for (RwLLLink* node = head->next; node != head;
         node = node->next) {
        // inWorld link sits at RpLight +0x50.
        RpLight* light = reinterpret_cast<RpLight*>(
            reinterpret_cast<char*>(node) - 0x50);
        if (!(light->object.object.flags & flags))
            continue;
        if (light->object.object.subType != rpLIGHTDIRECTIONAL) {
            // Ambient path for every non-directional type;
            // alpha is never accumulated.
            openglAmbientLight.red += light->color[0];
            openglAmbientLight.green += light->color[1];
            openglAmbientLight.blue += light->color[2];
            openglUseAmbientLight = true;
            result = 1;
            continue;
        }
        int32 slot;
        if (light->isMainLight) {
            slot = 0;
        } else {
            // Inlined GetNextLightApplied, but a free slot 7
            // is used here and a full table skips the light.
            slot = -1;
            for (int32 i = 1; i < 8; i++) {
                if (!openglLightApplied[i]) {
                    slot = i;
                    break;
                }
            }
            if (slot < 0) {
                result = 1;
                continue;
            }
        }
        const RwMatrixTag* ltm = RwFrameGetLTM(
            static_cast<RwFrame*>(light->object.object.parent));
        const float* at = MatrixAt(ltm);
        float position[4] = {-at[0], -at[1], -at[2], 0.0f};
        emu_glLightfv(GL_LIGHT0 + slot, GL_POSITION, position);
        emu_glLightfv(GL_LIGHT0 + slot, GL_AMBIENT,
                      _rwOpenGLOpaqueBlack);
        emu_glLightfv(GL_LIGHT0 + slot, GL_DIFFUSE, light->color);
        emu_glLightf(GL_LIGHT0 + slot, GL_SPOT_CUTOFF, 180.0f);
        if (!openglLightStatus[slot]) {
            emu_glEnable(GL_LIGHT0 + slot);
            openglLightStatus[slot] = 1;
        }
        result = 1;
        openglLightApplied[slot] = 1;
    }

    for (int32 slot = 0; slot < 8; slot++) {
        if (!openglLightApplied[slot] &&
            openglLightStatus[slot]) {
            emu_glDisable(GL_LIGHT0 + slot);
            openglLightStatus[slot] = 0;
        }
    }
    return result;
}

// 0x2CCC48
RwBool _rwOpenGLLightsLocalLightEnable(const RpLight* light) {
    int32 slot;
    if (light->isMainLight) {
        slot = 0;
    } else {
        slot = -1;
        for (int32 i = 1; i < 8; i++) {
            if (!openglLightApplied[i]) {
                slot = i;
                break;
            }
        }
        if (slot < 0)
            return 1; // full table: success, nothing applied
    }
    if (light->radius == 0.0f)
        return 1; // slot left unmarked
    const float invRadius = 1.0f / light->radius;
    emu_glLightfv(GL_LIGHT0 + slot, GL_DIFFUSE, light->color);
    const RwMatrixTag* ltm = RwFrameGetLTM(
        static_cast<RwFrame*>(light->object.object.parent));
    const float* pos = MatrixPos(ltm);
    float position[4] = {pos[0], pos[1], pos[2], 1.0f};
    emu_glLightfv(GL_LIGHT0 + slot, GL_POSITION, position);
    const RpOpenGLLightPlugin* plugin = PluginData(light);
    emu_glLightf(GL_LIGHT0 + slot, GL_CONSTANT_ATTENUATION,
                 plugin->attenuation.constant);
    emu_glLightf(GL_LIGHT0 + slot, GL_LINEAR_ATTENUATION,
                 invRadius * plugin->attenuation.linear);
    emu_glLightf(GL_LIGHT0 + slot, GL_QUADRATIC_ATTENUATION,
                 invRadius * invRadius *
                     plugin->attenuation.quadratic);

    const float* at = MatrixAt(ltm);
    float direction[3] = {at[0], at[1], at[2]};
    switch (light->object.object.subType) {
    case rpLIGHTSPOTSOFT:
        emu_glLightfv(GL_LIGHT0 + slot, GL_SPOT_DIRECTION,
                      direction);
        emu_glLightf(GL_LIGHT0 + slot, GL_SPOT_CUTOFF,
                     RpLightGetConeAngle(light) * 57.29578f);
        emu_glLightf(GL_LIGHT0 + slot, GL_SPOT_EXPONENT,
                     plugin->softSpotExponent);
        break;
    case rpLIGHTSPOT:
        emu_glLightfv(GL_LIGHT0 + slot, GL_SPOT_DIRECTION,
                      direction);
        emu_glLightf(GL_LIGHT0 + slot, GL_SPOT_CUTOFF,
                     RpLightGetConeAngle(light) * 57.29578f);
        emu_glLightf(GL_LIGHT0 + slot, GL_SPOT_EXPONENT, 0.0f);
        break;
    case rpLIGHTPOINT:
        // No spot-exponent call for point lights.
        emu_glLightf(GL_LIGHT0 + slot, GL_SPOT_CUTOFF, 180.0f);
        break;
    default:
        return 0; // GL state above already sent, slot unmarked
    }

    if (!openglLightStatus[slot]) {
        emu_glEnable(GL_LIGHT0 + slot);
        openglLightStatus[slot] = 1;
    }
    openglLightApplied[slot] = 1;
    return 1;
}

// 0x2CCED0
void _rwOpenGLLightsSetMaterialProperties(
    const RpMaterial* material, uint32 flags) {
    float ambient[4] = {openglAmbientLight.red,
                        openglAmbientLight.green,
                        openglAmbientLight.blue,
                        openglAmbientLight.alpha};
    float diffuse[4] = {openglAmbientLight.red,
                        openglAmbientLight.green,
                        openglAmbientLight.blue,
                        openglAmbientLight.alpha};
    const uint32 color = *reinterpret_cast<const uint32*>(
        &material->color);
    if ((flags & 0x40) && color != 0xFFFFFFFFu) {
        constexpr float inv255 = 0.0039215689f;
        const float diffuseScale = material->diffuse * inv255;
        diffuse[0] = diffuseScale * material->color.r;
        diffuse[1] = diffuseScale * material->color.g;
        diffuse[2] = diffuseScale * material->color.b;
        diffuse[3] = material->color.a * inv255;
        const float ambientScale = material->ambient * inv255;
        ambient[0] = openglAmbientLight.red *
                     (ambientScale * material->color.r);
        ambient[1] = openglAmbientLight.green *
                     (ambientScale * material->color.g);
        ambient[2] = openglAmbientLight.blue *
                     (ambientScale * material->color.b);
        ambient[3] = diffuse[3];
    } else {
        diffuse[0] = material->diffuse;
        diffuse[1] = material->diffuse;
        diffuse[2] = material->diffuse;
        diffuse[3] = 1.0f;
        if (material->ambient != 1.0f) {
            ambient[0] =
                material->ambient * openglAmbientLight.red;
            ambient[1] =
                material->ambient * openglAmbientLight.green;
            ambient[2] =
                material->ambient * openglAmbientLight.blue;
        }
        ambient[3] = 1.0f;
    }
    emu_glMaterialfv(GL_FRONT, GL_DIFFUSE, diffuse);
    emu_glMaterialfv(GL_FRONT, GL_AMBIENT, ambient);
    if (flags & 0x8) {
        if (!_rwOpenGLColorMaterialEnabled) {
            emu_glEnable(GL_COLOR_MATERIAL);
            _rwOpenGLColorMaterialEnabled = 1;
        }
        emu_glColorMaterial(GL_FRONT, GL_EMISSION);
    } else {
        if (_rwOpenGLColorMaterialEnabled) {
            emu_glDisable(GL_COLOR_MATERIAL);
            _rwOpenGLColorMaterialEnabled = 0;
        }
        emu_glMaterialfv(GL_FRONT, GL_EMISSION,
                         _rwOpenGLOpaqueBlack);
    }
}

// 0x2CD07C
void RpOpenGLLightSetAttenuationParams(
    void* light, const RpOpenGLLightAttentuation* params) {
    PluginData(light)->attenuation = *params;
}

// 0x2CD09C
RpOpenGLLightAttentuation RpOpenGLLightGetAttenuationParams(
    const void* light) {
    return PluginData(light)->attenuation;
}

// 0x2CD0B4: only for soft-spot lights (subType 130).
void RpOpenGLLightSetSoftSpotExponent(void* light,
                                      float exponent) {
    if (static_cast<const RpLight*>(light)
            ->object.object.subType == rpLIGHTSPOTSOFT) {
        PluginData(light)->softSpotExponent = exponent;
    }
}

// 0x2CD0D0
float RpOpenGLLightGetSoftSpotExponent(const void* light) {
    if (static_cast<const RpLight*>(light)
            ->object.object.subType == rpLIGHTSPOTSOFT) {
        return PluginData(light)->softSpotExponent;
    }
    return 0.0f;
}
