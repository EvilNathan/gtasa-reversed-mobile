// CTrafficLights — see TrafficLights.h. Bodies from the
// arm64 disassembly of the locked target build,
// 0x4323E4..0x433AA4. Status: reversed, NOT verified.
//
// Quirks preserved (TERAMATI):
// - GetVehicleAppearance() is called twice in both
//   ShouldCarStop* functions (heli, then plane).
// - LightForCars*_Visual and DisplayActualLight call
//   LaRiotsActiveHere() again inside the inlined
//   LightForCars* body; DisplayActualLight's riot flash
//   state is 1/3 while *_Visual returns 1/4.
// - ShouldCarStopForLight checks OldLink, NewLink, then
//   VeryOldLink (distance 12, 12, 6); a link whose
//   TrafficLightsCycle is 3 (or whose cycle light is green
//   when checkDistance is false) makes the whole function
//   return false instead of trying the next link.
// - DisplayActualLight accumulates the average corona
//   position over every type-0 2d effect that passes the
//   MobileSettings gate, including ones then rejected by
//   colour/sign; the corona id is (char*)entity + index.
// - aTrafficLightColours{R,G,B} are 3 bytes each in the
//   target (R/G in .data, B zero-filled in .bss, so blue
//   is always 0); the riot flash state 3 never reaches
//   the colour arrays (no effect classifies as 3 and the
//   point-light/shadow block requires state <= 2).
// - CClouds::ms_vc floats at +0x40/+0x44/+0x58 scale the
//   corona/shadow; their field names are BELUM TERBUKTI
//   (Renderer/Clouds.h lays volumeClouds out differently),
//   so they are read by raw offset here.
// - CVehicle fields are read by offset (AutoPilot at
//   +0x4C0: Old/New/VeryOldNode +0x00/+0x04/+0x08,
//   Old/New/VeryOldLink +0x14/+0x16/+0x18, invert bytes
//   +0x24/+0x25/+0x26; m_info.nStatus at +0x5A) because
//   Vehicles/Vehicle.h (via CarCtrl.h) and Core/PathFind.h
//   define conflicting CNodeAddress/CLinkAddress copies.

#include "TrafficLights.h"

#include <cstdint>

#include "../Core/Cheat.h"
#include "../Core/Entity.h"
#include "../Core/GameLogic.h"
#include "../Core/General.h"
#include "../Core/PathFind.h"
#include "../Core/Timer.h"
#include "../Maths/Maths.h" // operator*(CMatrix, CVector)
#include "../ModelInfo/BaseModelInfo.h"
#include "../Renderer/Clouds.h"
#include "../Renderer/Shadows.h"
#include "../Renderer/Weather.h"

// --- externals not yet reversed (original mangled names) ---
class CCoronas {
public:
    static void RegisterCorona(unsigned long long id,
        CEntity* entity,
        uint8 r, uint8 g, uint8 b, uint8 a, const CVector& pos,
        float radius, float range, uint8 c, uint8 d, uint8 e,
        uint8 f, uint8 g2, float h, bool i, float j, bool k,
        float l, bool m, bool n);
};
class CBrightLights {
public:
    static void RegisterOne(CVector pos, CVector at,
                            CVector right, CVector zero,
                            uint8 a, uint8 b, uint8 c, uint8 d);
};
class CPointLights {
public:
    static void AddLight(uint8 type, CVector pos, CVector dir,
                         float radius, float r, float g, float b,
                         uint8 a, bool b2, CEntity* entity);
};
class CShinyTexts {
public:
    static void RegisterOne(CVector a, CVector b, CVector c,
                            CVector d, float f0, float f1,
                            float f2, float f3, float f4,
                            float f5, float f6, float f7,
                            uint8 h0, uint8 h1, uint8 h2,
                            uint8 h3, float f8);
};
class CVehicleAppearanceView {
public:
    int32 GetVehicleAppearance() const
        asm("_ZNK8CVehicle20GetVehicleAppearanceEv");
};

extern uint16 MI_TRAFFICLIGHTS;            // 0x8861C0
extern uint16 MI_TRAFFICLIGHTS_VERTICAL;   // 0x8861C2
extern uint16 MI_TRAFFICLIGHTS_MIAMI;      // 0x8861C4
extern uint16 MI_TRAFFICLIGHTS_VEGAS;      // 0x8861C6
extern uint16 MI_TRAFFICLIGHTS_TWOVERTICAL; // 0x8861C8
extern uint16 MI_TRAFFICLIGHTS_3;          // 0x8861CA
extern uint16 MI_TRAFFICLIGHTS_4;          // 0x8861CC
extern uint16 MI_TRAFFICLIGHTS_5;          // 0x8861CE
extern uint16 MI_TRAFFICLIGHTS_GAY;        // 0x8861D0
extern uint8 aTrafficLightColoursR[];      // 0x85F900, 3 bytes
extern uint8 aTrafficLightColoursG[];      // 0x85F903, 3 bytes
extern uint8 aTrafficLightColoursB[];      // 0xA06248, 3 bytes
extern RwTexture* gpShadowExplosionTex;    // 0xCEB1E8
extern char ext_TheCamera[] asm("TheCamera"); // 0xBBA8D0
extern char ext_MobileSettings[]
    asm("_ZN14MobileSettings8settingsE");  // 0x8BEB38
extern CBaseModelInfo* ext_ms_modelInfoPtrs[]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE"); // 0xB666E0

namespace {

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + off);
}
template <typename T>
const T& At(const void* base, std::size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + off);
}

float MsVcFloat(std::size_t off) {
    return At<float>(&CClouds::ms_vc, off);
}

uint32 Phase() {
    return CTimer::m_snTimeInMilliseconds & 0x7FFF;
}

bool GreenLightCheatOrRiots() {
    // Order in the original: LaRiotsActiveHere() is called
    // first, then the cheat byte is tested, then the riot
    // result. Callers that need that exact order do it
    // themselves; here the call still happens first.
    const bool riots = CGameLogic::LaRiotsActiveHere();
    return CCheat::m_aCheatsActive[CCheat::TRAFFICLIGHTS_CHEAT] ||
           riots;
}

} // namespace

// 0x4329CC
uint8 CTrafficLights::LightForCars1() {
    if (GreenLightCheatOrRiots())
        return 0;
    const uint32 phase = Phase();
    if (phase < 10000)
        return 0;
    return phase < 12000 ? 1 : 2;
}

// 0x432A38
uint8 CTrafficLights::LightForCars2() {
    if (GreenLightCheatOrRiots())
        return 0;
    const uint32 phase = Phase();
    if (phase < 12000)
        return 2;
    if (phase < 22000)
        return 0;
    return phase < 24000 ? 1 : 2;
}

// 0x432ABC
uint8 CTrafficLights::LightForCars1_Visual() {
    if (CGameLogic::LaRiotsActiveHere())
        return (CTimer::m_snTimeInMilliseconds & 0x400) ? 4 : 1;
    return LightForCars1();
}

// 0x432B50
uint8 CTrafficLights::LightForCars2_Visual() {
    if (CGameLogic::LaRiotsActiveHere())
        return (CTimer::m_snTimeInMilliseconds & 0x400) ? 4 : 1;
    return LightForCars2();
}

// 0x432BFC
uint8 CTrafficLights::LightForPeds() {
    const uint32 phase = Phase();
    if (phase < 24000)
        return 2;
    return phase >= 30768 ? 1 : 0;
}

// 0x433910
int32 CTrafficLights::FindTrafficLightTypeFromOrientation(
    float orientation) {
    if ((orientation > 60.0f && orientation < 150.0f) ||
        (orientation > 240.0f && orientation < 330.0f))
        return 1;
    return 2;
}

// 0x43395C. GetMatrix() is evaluated twice in the
// original (once per component).
float CTrafficLights::FindOrientationForTrafficLightType(
    CEntity* entity) {
    return CGeneral::GetATanOfXY(entity->GetMatrix().xy,
                                 entity->GetMatrix().yy) *
           57.295776f;
}

// 0x433784
int32 CTrafficLights::FindTrafficLightType(CEntity* entity) {
    return FindTrafficLightTypeFromOrientation(
        FindOrientationForTrafficLightType(entity));
}

// 0x4339E4
bool CTrafficLights::IsMITrafficLight(int32 modelIndex) {
    return modelIndex == MI_TRAFFICLIGHTS ||
           modelIndex == MI_TRAFFICLIGHTS_VERTICAL ||
           modelIndex == MI_TRAFFICLIGHTS_MIAMI ||
           modelIndex == MI_TRAFFICLIGHTS_VEGAS ||
           modelIndex == MI_TRAFFICLIGHTS_TWOVERTICAL ||
           modelIndex == MI_TRAFFICLIGHTS_3 ||
           modelIndex == MI_TRAFFICLIGHTS_4 ||
           modelIndex == MI_TRAFFICLIGHTS_GAY ||
           modelIndex == MI_TRAFFICLIGHTS_5;
}

namespace {

bool IsHeliOrPlane(CVehicle* vehicle) {
    const auto* view =
        reinterpret_cast<const CVehicleAppearanceView*>(vehicle);
    // APR_HELI = 3, APR_PLANE = 5 (Vehicles/Vehicle.h).
    if (view->GetVehicleAppearance() == 3)
        return true;
    return view->GetVehicleAppearance() == 5;
}

} // namespace

// 0x43384C
bool CTrafficLights::ShouldCarStopForBridge(CVehicle* vehicle) {
    if (IsHeliOrPlane(vehicle))
        return false;
    const CLinkAddress newLink = At<CLinkAddress>(vehicle, 0x4D6);
    if (newLink.IsEmpty() ||
        !ThePaths.pNodes[newLink.GetRegion()])
        return false;
    const CLinkAddress oldLink = At<CLinkAddress>(vehicle, 0x4D4);
    if (oldLink.IsEmpty() ||
        !ThePaths.pNodes[oldLink.GetRegion()])
        return false;
    if (!ThePaths.pLinks[newLink.GetRegion()]
                        [newLink.GetIndex()]
                            .BridgeLights)
        return false;
    return !ThePaths.pLinks[oldLink.GetRegion()]
                           [oldLink.GetIndex()]
                               .BridgeLights;
}

// 0x4323E4
bool CTrafficLights::ShouldCarStopForLight(CVehicle* vehicle,
                                           bool checkDistance) {
    if (IsHeliOrPlane(vehicle))
        return false;
    // Old, New, VeryOld (TERAMATI order/offsets).
    struct LinkSlot {
        std::size_t linkOff;
        std::size_t nodeOff;
        std::size_t invertOff;
        float distance;
        bool requireStatus3;
    };
    static const LinkSlot kSlots[3] = {
        {0x4D4, 0x4C0, 0x4E5, 12.0f, false},
        {0x4D6, 0x4C4, 0x4E6, 12.0f, false},
        {0x4D8, 0x4C8, 0x4E4, 6.0f, true},
    };
    for (const LinkSlot& slot : kSlots) {
        const CLinkAddress link =
            At<CLinkAddress>(vehicle, slot.linkOff);
        if (link.IsEmpty() ||
            !ThePaths.pNodes[link.GetRegion()])
            continue;
        if (slot.requireStatus3 &&
            At<uint8>(vehicle, 0x5A) >> 3 != 3)
            return false;
        CCarPathLink& pathLink =
            ThePaths.pLinks[link.GetRegion()][link.GetIndex()];
        const uint32 cycle = pathLink.TrafficLightsCycle;
        if (cycle == 0)
            continue;
        const CNodeAddress node =
            At<CNodeAddress>(vehicle, slot.nodeOff);
        const bool nodeMatches = pathLink.Node1 == node;
        // With more neighbours the light applies on the
        // link's own node, otherwise on any other node.
        if (pathLink.TrafficLightsNode1HasMoreNeighbours
                ? !nodeMatches
                : nodeMatches)
            continue;
        if (!checkDistance) {
            if (cycle == 1) {
                if (LightForCars1() == 0)
                    return false;
            } else if (cycle == 2) {
                if (LightForCars2() == 0)
                    return false;
            } else {
                return false;
            }
        }
        const CVector pos =
            reinterpret_cast<CEntity*>(vehicle)->GetPosition();
        const float dot =
            (pos.x - pathLink.GetCoorsX()) *
                (pathLink.DirXb * 0.01f) +
            (pos.y - pathLink.GetCoorsY()) *
                (pathLink.DirYb * 0.01f);
        if (At<int8>(vehicle, slot.invertOff) == -1) {
            if (dot > 0.0f && dot < slot.distance)
                return true;
        } else {
            if (dot < 0.0f && dot > -slot.distance)
                return true;
        }
    }
    return false;
}

// 0x432C2C
void CTrafficLights::DisplayActualLight(CEntity* entity) {
    CMatrix& matrix = entity->GetMatrix();
    if (matrix.zz < 0.96f)
        return;
    if (entity->m_nFlags.bRenderDamaged)
        return;
    const int32 modelIndex = entity->m_nModelIndex;
    int32 brightId = 1;
    if (modelIndex == MI_TRAFFICLIGHTS_3 ||
        modelIndex == MI_TRAFFICLIGHTS_4 ||
        modelIndex == MI_TRAFFICLIGHTS_5 ||
        modelIndex == MI_TRAFFICLIGHTS_GAY ||
        modelIndex == MI_TRAFFICLIGHTS_MIAMI)
        brightId = 13;
    const int32 type = FindTrafficLightType(entity);
    uint32 state;
    if (CGameLogic::LaRiotsActiveHere()) {
        state = ((CTimer::m_snTimeInMilliseconds >> 9) & 2) | 1;
    } else if (type == 1) {
        state = LightForCars1();
    } else {
        state = LightForCars2();
    }

    CBaseModelInfo* modelInfo = ext_ms_modelInfoPtrs[modelIndex];
    const uint32 numEffects = modelInfo->m_num2dEffects;
    // dot(entity up, camera up); camera matrix at
    // TheCamera+0x970, its xy/yy/zy row at +0x980.
    const float upDot = matrix.xy * At<float>(ext_TheCamera, 0x980) +
                        matrix.yy * At<float>(ext_TheCamera, 0x984) +
                        matrix.zy * At<float>(ext_TheCamera, 0x988);
    CVector sumPos(0.0f, 0.0f, 0.0f);
    if (numEffects != 0) {
        brightId += static_cast<int32>(state);
        for (uint32 i = 0; i < numEffects; ++i) {
            C2dEffect* effect =
                modelInfo->Get2dEffect(static_cast<int32>(i));
            // C2dEffect layout (ModelInfo/ModelInfo.h):
            // m_posn +0x00, m_type +0x0C, attr +0x10
            // (light colour bytes at attr+0/+1).
            if (At<uint8>(effect, 0xC) != 0)
                continue;
            if (At<int32>(ext_MobileSettings, 0x10) < 2)
                continue;
            const CVector effectPos = At<CVector>(effect, 0x0);
            const CVector worldPos =
                entity->GetMatrix() * effectPos;
            sumPos.x += worldPos.x;
            sumPos.y += worldPos.y;
            sumPos.z += worldPos.z;
            uint32 effectState;
            if (At<uint8>(effect, 0x10) < 201)
                effectState = 0;
            else
                effectState = At<uint8>(effect, 0x11) <= 100 ? 2 : 1;
            if (effectState != state)
                continue;
            if ((upDot > 0.0f) == (effectPos.z > 0.0f))
                continue;
            const float scale = MsVcFloat(0x44) / 10.0f * 0.7f;
            CCoronas::RegisterCorona(
                static_cast<unsigned long long>(
                    reinterpret_cast<std::uintptr_t>(
                        reinterpret_cast<char*>(entity) + i)),
                nullptr,
                static_cast<uint8>(
                    scale * aTrafficLightColoursR[state]),
                static_cast<uint8>(
                    scale * aTrafficLightColoursG[state]),
                static_cast<uint8>(
                    scale * aTrafficLightColoursB[state]),
                255, worldPos, MsVcFloat(0x40) / 10.0f * 1.75f,
                50.0f, 0, 0, 1, 0, 0, 0.0f, false, 1.5f, false,
                15.0f, false, false);
            const CMatrix& m = entity->GetMatrix();
            CBrightLights::RegisterOne(
                worldPos, CVector(m.xz, m.yz, m.zz),
                CVector(m.xx, m.yx, m.zx), CVector(0.0f, 0.0f, 0.0f),
                static_cast<uint8>(brightId), 0, 0, 0);
        }
        const float inv = 1.0f / static_cast<float>(numEffects);
        CVector avgPos(sumPos.x * inv, sumPos.y * inv,
                       sumPos.z * inv);
        if (state <= 2) {
            const float brightness =
                CWeather::TrafficLightsBrightness;
            if (brightness > 0.5f) {
                const uint8 r = aTrafficLightColoursR[state];
                const uint8 g = aTrafficLightColoursG[state];
                const uint8 b = aTrafficLightColoursB[state];
                CPointLights::AddLight(
                    0, avgPos, CVector(0.0f, 0.0f, 0.0f), 14.0f,
                    (r < 50 ? r : 50) * 0.0015686274f,
                    (g < 50 ? g : 50) * 0.0015686274f,
                    b < 50 ? 0.07843137f : b * 0.0015686274f,
                    1, true, nullptr);
            }
            if (brightness > 0.05f) {
                const float scale = MsVcFloat(0x58) / 10.0f;
                CShadows::StoreStaticShadow(
                    static_cast<uint64>(
                        reinterpret_cast<std::uintptr_t>(entity)),
                    2, gpShadowExplosionTex, &avgPos, 8.0f, 0.0f,
                    0.0f, -8.0f, 128,
                    static_cast<uint8>(
                        brightness * aTrafficLightColoursR[state] *
                        scale * 0.125f),
                    static_cast<uint8>(
                        brightness * aTrafficLightColoursG[state] *
                        scale * 0.125f),
                    static_cast<uint8>(
                        brightness * aTrafficLightColoursB[state] *
                        scale * 0.125f),
                    12.0f, 1.0f, 40.0f, false, 0.0f);
            }
        }
    }

    // Pedestrian signal quad (only three model families).
    CVector a, b;
    if (modelIndex == MI_TRAFFICLIGHTS_4 ||
        modelIndex == MI_TRAFFICLIGHTS_GAY) {
        a = CVector(-0.141f, -0.157f, 1.607f);
        b = CVector(0.189f, -0.157f, 1.848f);
    } else if (modelIndex == MI_TRAFFICLIGHTS_5) {
        a = CVector(-0.044f, -0.261f, 1.561f);
        b = CVector(0.222f, -0.261f, 1.867f);
    } else if (modelIndex == MI_TRAFFICLIGHTS) {
        a = CVector(2.673f, 1.262f, -0.539f);
        b = CVector(2.673f, 0.713f, -0.127f);
    } else {
        return;
    }
    const uint32 pedState = LightForPeds();
    const float midX = (a.x + b.x) * 0.5f;
    const float midY = (a.y + b.y) * 0.5f;
    if (pedState == 2) {
        CShinyTexts::RegisterOne(
            entity->GetMatrix() * CVector(a.x, a.y, b.z),
            entity->GetMatrix() * CVector(midX, midY, b.z),
            entity->GetMatrix() * CVector(a.x, a.y, a.z),
            entity->GetMatrix() * CVector(midX, midY, a.z),
            0.5f, 0.0f, 0.0f, 0.0f, 0.5f, 1.0f, 0.0f, 1.0f,
            1, 255, 0, 0, 60.0f);
    } else if (pedState == 0 ||
               (CTimer::m_snTimeInMilliseconds & 0x100)) {
        CShinyTexts::RegisterOne(
            entity->GetMatrix() * CVector(midX, midY, b.z),
            entity->GetMatrix() * CVector(b.x, b.y, b.z),
            entity->GetMatrix() * CVector(midX, midY, a.z),
            entity->GetMatrix() * CVector(b.x, b.y, a.z),
            1.0f, 0.0f, 0.5f, 0.0f, 1.0f, 1.0f, 0.5f, 1.0f,
            1, 255, 255, 255, 60.0f);
    }
}
