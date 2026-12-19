// CPointLights — reimplemented from the arm64 disassembly of
// the locked target (0x6D5B80..0x6D68C0). Reversed, NOT
// verified. All offsets/constants TERAMATI unless marked
// otherwise.

#include "PointLights.h"

#include <cmath>
#include <cstring>

// ---- statics (addresses in PointLights.h) --------------------------
CRegisteredPointLight CPointLights::aLights[32];
int32 CPointLights::NumLights;
CVector CPointLights::aCachedMapReads[32];
float CPointLights::aCachedMapReadResults[32];
int32 CPointLights::NextCachedValue;

// ---- externals (asm-label = original mangled name) -----------------
extern char TheCamera[] asm("TheCamera"); // 0xBBA8D0
extern char Scene[] asm("Scene");         // 0xC9B370, world at +0
extern RwTexture* gpCloudTex[2] asm("gpCloudTex"); // 0xCC4CD8

extern bool ext_cutsceneRunning
    asm("_ZN12CCutsceneMgr10ms_runningE"); // 0xBA8925
extern uint32 ext_timeMs
    asm("_ZN6CTimer22m_snTimeInMillisecondsE"); // 0xBDC558

void ext_renderStateSet(int32 state, void* value)
    asm("_Z16RwRenderStateSet13RwRenderStatePv"); // RenderWare
void ext_addExtraDirectionalLight(void* world, float x, float y,
                                  float z, float r, float g, float b)
    asm("_Z26AddAnExtraDirectionalLightP7RpWorldffffff"); // 0x6F61D0
void ext_removeExtraDirectionalLights(void* world)
    asm("_Z28RemoveExtraDirectionalLightsP7RpWorld"); // 0x6F6300
bool ext_processVerticalLine(const CVector& pos, float distZ,
                             void* colPoint, CEntity*& entity,
                             bool buildings, bool vehicles, bool peds,
                             bool objects, bool dummies,
                             bool seeThrough, void* storedPoly)
    asm("_ZN6CWorld19ProcessVerticalLineERK7CVectorfR9CColPointRP7"
        "CEntitybbbbbbP15CStoredCollPoly"); // 0x50A700

// ---- helpers ---------------------------------------------------------
template <typename T>
static T& fieldAt(void* base, int32 offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
template <typename T>
static const T& fieldAt(const void* base, int32 offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}

// Camera world position: matrix translation (TheCamera+0x18 ->
// +0x30) when a matrix exists, else the simple transform at
// TheCamera+0x08 (TERAMATI in AddLight / RenderFogEffect).
static const CVector& CamPos() {
    const void* matrix = fieldAt<const void*>(TheCamera, 0x18);
    if (!matrix)
        return fieldAt<const CVector>(TheCamera, 0x08);
    return fieldAt<const CVector>(matrix, 0x30);
}

// Original grid-bound arithmetic (TERAMATI): truncate toward
// zero, add (step - 1) when the truncated value is negative,
// then mask off the low bits. This is NOT floor for negative
// inputs (e.g. trunc(-6.2) -> -6 + 3 = -3 -> -4 at step 4).
static int32 GridStart(float value, int32 step) {
    int32 v = static_cast<int32>(value);
    if (v < 0)
        v += step - 1;
    return v & ~(step - 1);
}

// Sprite size factors indexed by the checkerboard hash
// (rodata 0x7647E8, TERAMATI).
static const float kSizeFactors[8] = {1.3f, 2.0f, 1.7f, 2.0f,
                                      1.4f, 2.1f, 1.5f, 2.3f};

// ---- Init (0x6D5B80) -------------------------------------------------
// Clears only the vertical-line cache; NumLights is untouched
// (quirk, TERAMATI).
void CPointLights::Init() {
    std::memset(static_cast<void*>(aCachedMapReads), 0,
                sizeof(aCachedMapReads));
    std::memset(aCachedMapReadResults, 0,
                sizeof(aCachedMapReadResults));
    NextCachedValue = 0;
}

// ---- AddLight (0x6D5BC4) ---------------------------------------------
void CPointLights::AddLight(uint8 type, CVector pos, CVector dir,
                            float range, float red, float green,
                            float blue, uint8 fogEffect,
                            bool castsShadow, CEntity* entity) {
    const CVector& cam = CamPos();
    const float rangePlus = range + 15.0f;
    const float dx = pos.x - cam.x;
    if (dx >= rangePlus || dx <= -rangePlus)
        return;
    const float dy = pos.y - cam.y;
    if (dy >= rangePlus || dy <= -rangePlus)
        return;
    if (NumLights > 31)
        return;
    const float dz = pos.z - cam.z;
    const float dist = std::sqrt(dx * dx + dy * dy + dz * dz);
    if (dist >= rangePlus)
        return;

    CRegisteredPointLight& light = aLights[NumLights];
    light.Type = type;
    light.FogEffect = fogEffect;
    light.Coors = pos;
    light.Dir = dir;
    light.Range = range;
    light.bCastsShadowFromPlayerCarAndPed = castsShadow;
    light.pCastingEntity = entity;
    if (dist < 0.75f * rangePlus) {
        light.Red = red;
        light.Green = green;
        light.Blue = blue;
    } else {
        // 1 at 0.75 * rangePlus, 0 at rangePlus (TERAMATI
        // fmadd form: 1 + (dist / rangePlus - 0.75) * -4).
        const float factor =
            1.0f + (dist / rangePlus - 0.75f) * -4.0f;
        light.Red = factor * red;
        light.Green = factor * green;
        light.Blue = factor * blue;
    }
    NumLights++;
}

// ---- GenerateLightsAffectingObject (0x6D5CF8) ------------------------
// The loop counter is sign-extended from int16 every iteration
// (TERAMATI sxth); replicated without signed-overflow UB.
float CPointLights::GenerateLightsAffectingObject(const CVector* pos,
                                                  float* brightness,
                                                  CEntity* entity) {
    float multiplier = 1.0f;
    if (NumLights < 1)
        return multiplier;
    for (int32 raw = 0;;) {
        const int16 i = static_cast<int16>(raw);
        const CRegisteredPointLight& light = aLights[i];
        // Types 3/4 (only-fog) never affect objects; type 5
        // (smog) is NOT skipped here (TERAMATI unsigned test).
        if (static_cast<uint32>(light.Type - 3) >= 2) {
            const float dx = light.Coors.x - pos->x;
            const float dy = light.Coors.y - pos->y;
            const float dz = light.Coors.z - pos->z;
            const float range = light.Range;
            if (dx > -range && dx < range && dy > -range &&
                dy < range && dz > -range && dz < range) {
                const float dist =
                    std::sqrt(dx * dx + dy * dy + dz * dz);
                if (dist < range) {
                    const float ratio = dist / range;
                    if (light.Type == PLTYPE_ANTILIGHT) {
                        multiplier *= ratio;
                    } else {
                        const float falloff = 1.0f - ratio;
                        if (brightness) {
                            // Sequential per channel with the
                            // rodata 1/3 factor (TERAMATI).
                            *brightness +=
                                falloff * light.Red * (1.0f / 3.0f);
                            *brightness += falloff * light.Green *
                                           (1.0f / 3.0f);
                            *brightness +=
                                falloff * light.Blue * (1.0f / 3.0f);
                        }
                        if (dist != 0.0f) {
                            const float inv = 1.0f / dist;
                            const float nx = dx * inv;
                            const float ny = dy * inv;
                            const float nz = dz * inv;
                            float intensity = falloff * falloff;
                            if (light.Type == PLTYPE_DIRECTIONAL &&
                                light.pCastingEntity != entity) {
                                const float dot = nx * light.Dir.x +
                                                  ny * light.Dir.y +
                                                  nz * light.Dir.z;
                                // max(-1 - 2*dot, 0); fmaxnm in
                                // the original (TERAMATI).
                                intensity *=
                                    std::fmax(-0.5f - dot +
                                                  (-0.5f - dot),
                                              0.0f);
                            }
                            if (intensity > 0.0f) {
                                ext_addExtraDirectionalLight(
                                    fieldAt<void*>(Scene, 0), nx, ny,
                                    nz, intensity * light.Red,
                                    intensity * light.Green,
                                    intensity * light.Blue);
                            }
                        }
                    }
                }
            }
        }
        raw = i + 1;
        if (!(NumLights > static_cast<int16>(raw)))
            break;
    }
    return multiplier;
}

// ---- GetLightMultiplier (0x6D5F28) -----------------------------------
float CPointLights::GetLightMultiplier(const CVector* pos) {
    float sum = 0.0f;
    float multiplier = 1.0f;
    if (NumLights >= 1) {
        for (int32 raw = 0;;) {
            const int16 i = static_cast<int16>(raw);
            const CRegisteredPointLight& light = aLights[i];
            if (static_cast<uint32>(light.Type - 3) >= 2) {
                const float dx = light.Coors.x - pos->x;
                const float dy = light.Coors.y - pos->y;
                const float dz = light.Coors.z - pos->z;
                const float range = light.Range;
                if (dx > -range && dx < range && dy > -range &&
                    dy < range && dz > -range && dz < range) {
                    const float dist =
                        std::sqrt(dx * dx + dy * dy + dz * dz);
                    if (dist < range) {
                        const float ratio = dist / range;
                        if (light.Type == PLTYPE_ANTILIGHT) {
                            multiplier *= ratio;
                        } else {
                            const float falloff = 1.0f - ratio;
                            sum += falloff * light.Red *
                                   (1.0f / 3.0f);
                            sum += falloff * light.Green *
                                   (1.0f / 3.0f);
                            sum += falloff * light.Blue *
                                   (1.0f / 3.0f);
                        }
                    }
                }
            }
            raw = i + 1;
            if (!(NumLights > static_cast<int16>(raw)))
                break;
        }
    }
    return sum + multiplier;
}

// ---- RemoveLightsAffectingObject (0x6D6058) --------------------------
void CPointLights::RemoveLightsAffectingObject() {
    ext_removeExtraDirectionalLights(fieldAt<void*>(Scene, 0));
}

// ---- ProcessVerticalLineUsingCache (0x6D67A0) ------------------------
bool CPointLights::ProcessVerticalLineUsingCache(CVector pos,
                                                 float* result) {
    for (int32 i = 0; i < 32; i++) {
        const CVector& cached = aCachedMapReads[i];
        // Exact float equality per component (TERAMATI fcmp);
        // NaN therefore never matches.
        if (cached.x == pos.x && cached.y == pos.y &&
            cached.z == pos.z) {
            *result = aCachedMapReadResults[i];
            return true;
        }
    }
    // CColPoint layout is canonical in Collision/ColPrimitives.h
    // (size 0x2C, position at +0); only position.z (+8) is read
    // here (TERAMATI), so a raw buffer avoids the heavy header.
    alignas(16) char colPoint[0x2C];
    CEntity* entity = nullptr;
    if (!ext_processVerticalLine(pos, pos.z - 20.0f, colPoint,
                                 entity, true, false, false, false,
                                 true, false, nullptr))
        return false;
    const float groundZ = fieldAt<float>(colPoint, 0x8);
    const int32 index = NextCachedValue;
    aCachedMapReads[index] = pos;
    aCachedMapReadResults[index] = groundZ;
    // Original advance arithmetic (TERAMATI): for a normal
    // 0..31 index this is (index + 1) % 32.
    const int32 nextPlus = index + 1;
    const int32 maskBase = nextPlus < 0 ? index + 33 : nextPlus;
    NextCachedValue = nextPlus - (maskBase & ~31);
    *result = groundZ;
    return true;
}

// ---- RenderFogEffect (0x6D6068) --------------------------------------
void CPointLights::RenderFogEffect() {
    if (ext_cutsceneRunning)
        return;
    // Render states (TERAMATI order/values; state names are
    // RenderWare's, INFERENSI).
    ext_renderStateSet(14, nullptr);
    ext_renderStateSet(8, nullptr);
    ext_renderStateSet(6, reinterpret_cast<void*>(1));
    ext_renderStateSet(12, reinterpret_cast<void*>(1));
    ext_renderStateSet(10, reinterpret_cast<void*>(2));
    ext_renderStateSet(11, reinterpret_cast<void*>(2));
    ext_renderStateSet(1, gpCloudTex[0]->raster);
    CSprite::InitSpriteBuffer();

    for (int64 i = 0; i < NumLights; i++) {
        const CRegisteredPointLight& light = aLights[i];
        if (static_cast<uint32>(light.FogEffect - 1) > 1)
            continue;
        const bool fogOn = light.FogEffect == FOGEFF_ON;
        const float fogFactor = fogOn ? CWeather::Foggyness : 0.4f;
        const float radius = fogOn ? 9.0f : 3.0f;
        if (fogFactor == 0.0f)
            continue;

        if (static_cast<uint32>(light.Type - 3) < 2 ||
            light.Type == PLTYPE_POINTLIGHT) {
            // Point / only-fog grid (step 2, checkerboard).
            float groundZ;
            if (!ProcessVerticalLineUsingCache(light.Coors,
                                               &groundZ))
                continue;
            const int32 startX = GridStart(light.Coors.x - radius, 2);
            const int32 endX =
                static_cast<int32>(light.Coors.x + radius) + 2;
            if (startX > endX)
                continue;
            const int32 startY = GridStart(light.Coors.y - radius, 2);
            const int32 endY =
                static_cast<int32>(light.Coors.y + radius) + 2;
            const float intensityBase = fogFactor * 37.0f;
            const float spriteZ = groundZ + 1.6f;
            for (int32 x = startX; x <= endX; x += 2) {
                const int32 halfX =
                    (x < 0 ? x + 1 : x) >> 1;
                for (int32 y = startY; y <= endY; y += 2) {
                    const int32 hash =
                        halfX ^ ((y < 0 ? y + 1 : y) >> 1);
                    if (!(hash & 1))
                        continue;
                    const float dx =
                        static_cast<float>(x) - light.Coors.x;
                    const float dy =
                        static_cast<float>(y) - light.Coors.y;
                    const float dist = std::sqrt(dx * dx + dy * dy);
                    if (dist >= radius)
                        continue;
                    const CVector& cam = CamPos();
                    const float camDx =
                        static_cast<float>(x) - cam.x;
                    const float camDy =
                        static_cast<float>(y) - cam.y;
                    const float camDist =
                        std::sqrt(camDx * camDx + camDy * camDy);
                    if (camDist >= 15.0f)
                        continue;
                    float fade = 1.0f;
                    if (camDist >= 7.5f)
                        fade = 1.0f + (camDist - 7.5f) / -7.5f;
                    RwV3d screen;
                    float w, h;
                    const RwV3d point{static_cast<float>(x),
                                      static_cast<float>(y),
                                      spriteZ};
                    if (!CSprite::CalcScreenCoors(point, &screen, &w,
                                                  &h, true, true))
                        continue;
                    const float ratio = dist / radius;
                    float intensity =
                        intensityBase - ratio * ratio * intensityBase;
                    intensity *= fade;
                    const int32 tableIndex = (hash >> 1) & 7;
                    const float sizeFactor =
                        kSizeFactors[tableIndex];
                    const uint32 angleTicks =
                        (static_cast<uint32>(tableIndex) * 0x8FCu +
                         ext_timeMs) &
                        0x7FFFu;
                    const float angle = static_cast<float>(
                        static_cast<double>(angleTicks) *
                        0.000191650390625);
                    CSprite::RenderBufferedOneXLUSprite_Rotate_Aspect(
                        screen.x, screen.y, screen.z,
                        sizeFactor * w, sizeFactor * h * 0.7f,
                        static_cast<uint8>(
                            static_cast<int32>(intensity * light.Red)),
                        static_cast<uint8>(static_cast<int32>(
                            intensity * light.Green)),
                        static_cast<uint8>(static_cast<int32>(
                            intensity * light.Blue)),
                        static_cast<int16>(
                            static_cast<int32>(intensity)),
                        1.0f / screen.z, angle, 0xFF);
                }
            }
        } else if (light.Type == PLTYPE_DIRECTIONAL) {
            // Directional shaft grid (step 4, checkerboard on
            // bit 2 of x ^ y), 12 units along Dir, radius 5.
            const float endXf = light.Coors.x + light.Dir.x * 12.0f;
            // fminnm/fmaxnm in the original (TERAMATI).
            const float loX = std::fmin(endXf, light.Coors.x);
            const float hiX = std::fmax(endXf, light.Coors.x);
            const int32 startX = GridStart(loX - 5.0f, 4);
            const int32 endX = static_cast<int32>(hiX + 5.0f) + 4;
            if (startX > endX)
                continue;
            const float endYf = light.Coors.y + light.Dir.y * 12.0f;
            const float loY = std::fmin(endYf, light.Coors.y);
            const float hiY = std::fmax(endYf, light.Coors.y);
            const int32 startY = GridStart(loY - 5.0f, 4);
            const int32 endY = static_cast<int32>(hiY + 5.0f) + 4;
            const float intensityBase = fogFactor * 50.0f;
            for (int32 x = startX; x <= endX; x += 4) {
                for (int32 y = startY; y <= endY; y += 4) {
                    const int32 hash = y ^ x;
                    if (!(hash & 4))
                        continue;
                    const float dx =
                        static_cast<float>(x) - light.Coors.x;
                    const float dy =
                        static_cast<float>(y) - light.Coors.y;
                    float proj = dy * light.Dir.y + dx * light.Dir.x;
                    if (proj <= 0.0f || proj >= 12.0f)
                        continue;
                    if (dy * dy + dx * dx - proj * proj >= 25.0f)
                        continue;
                    alignas(16) char colPoint[0x2C];
                    CEntity* entity = nullptr;
                    const CVector probe{static_cast<float>(x),
                                        static_cast<float>(y),
                                        light.Coors.z + 10.0f};
                    if (!ext_processVerticalLine(
                            probe, light.Coors.z - 10.0f, colPoint,
                            entity, true, false, false, false, true,
                            false, nullptr))
                        continue;
                    const float spriteZ =
                        fieldAt<float>(colPoint, 0x8) + 1.3f;
                    const float dz = spriteZ - light.Coors.z;
                    proj += dz * light.Dir.z;
                    if (proj <= 0.0f || proj >= 12.0f)
                        continue;
                    const float dist2 = dx * dx + dy * dy + dz * dz;
                    const float perp2 = dist2 - proj * proj;
                    if (perp2 >= 25.0f)
                        continue;
                    RwV3d screen;
                    float w, h;
                    const RwV3d point{static_cast<float>(x),
                                      static_cast<float>(y),
                                      spriteZ};
                    if (!CSprite::CalcScreenCoors(point, &screen, &w,
                                                  &h, true, true))
                        continue;
                    float intensity = intensityBase * proj /
                                      std::sqrt(dist2);
                    const float projRatio = proj / 12.0f;
                    intensity -= projRatio * projRatio * intensity;
                    const float perpRatio =
                        std::sqrt(perp2) / 5.0f;
                    intensity -= perpRatio * perpRatio * intensity;
                    const int32 tableIndex = (hash >> 3) & 7;
                    const float sizeFactor =
                        kSizeFactors[tableIndex];
                    // Konstanta directional TERAMATI rodata orig
                    // 0x7647E0 = 0.0007666015625 (ldr d6 di
                    // 0x6D64B8, mask 0x1FFF di 0x6D64C4); grid
                    // point memakai 0x7647D8 = 0.000191650390625.
                    const float angle = static_cast<float>(
                        static_cast<double>(ext_timeMs & 0x1FFFu) *
                        0.0007666015625);
                    CSprite::RenderBufferedOneXLUSprite_Rotate_Aspect(
                        screen.x, screen.y, screen.z,
                        sizeFactor * w, sizeFactor * h,
                        static_cast<uint8>(
                            static_cast<int32>(intensity * light.Red)),
                        static_cast<uint8>(static_cast<int32>(
                            intensity * light.Green)),
                        static_cast<uint8>(static_cast<int32>(
                            intensity * light.Blue)),
                        static_cast<int16>(
                            static_cast<int32>(intensity)),
                        1.0f / screen.z, angle, 0xFF);
                }
            }
        }
        // Other types (2 antilight, 5 smog, ...) render nothing.
    }
    CSprite::FlushSpriteBuffer();
}
