#include "PedDebugVisualiser.h"

#include <cmath>
#include <cstdint>

#include "Ped.h"                  // CPed, CEntity, CPtrNode
#include "PedGeometryAnalyser.h"  // ComputeEntity* (reversed)

// CPedDebugVisualiser — see header. Bodies from the arm64
// disassembly 0x5A5878..0x5A5EB8 of the locked target build.
// Status: reversed, NOT verified on device.
//
// Externals reached by asm label (their headers collide with
// Ped.h — see header note; dedupe when integrating):
// FindPlayerPed, TheCamera, CWorld sector arrays,
// CPedAttractorManager::ms_fSearchDistance,
// CModelInfo::ms_modelInfoPtrs, CBaseModelInfo::Get2dEffect,
// RwRenderStateSet, CFont setters, CRGBA ctor,
// CSprite::CalcScreenCoors, CTaskManager::GetActiveTask.
extern char TheCameraStorage[] asm("TheCamera"); // CCamera @0xBBA8D0
extern char ms_aSectorsStorage[]
    asm("_ZN6CWorld11ms_aSectorsE"); // CSector[120*120], stride 0x10
extern char ms_aRepeatSectorsStorage[]
    asm("_ZN6CWorld17ms_aRepeatSectorsE"); // CRepeatSector[16*16], 0x18
extern const float ms_fSearchDistance
    asm("_ZN20CPedAttractorManager18ms_fSearchDistanceE"); // 15.0
extern void* ms_modelInfoPtrs[]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");

namespace {

extern "C" {
CPed* FindPlayerPed(int32 player) asm("_Z13FindPlayerPedi");
void* BaseModelInfo_Get2dEffect(void* modelInfo, int32 index)
    asm("_ZN14CBaseModelInfo11Get2dEffectEi");
int32 RwRenderStateSet(int32 state, void* value)
    asm("_Z16RwRenderStateSet13RwRenderStatePv");
void Font_SetFontStyle(uint8 style) asm("_ZN5CFont12SetFontStyleEh");
void Font_SetBackground(uint8 on, uint8 outline)
    asm("_ZN5CFont13SetBackgroundEhh");
void Font_SetWrapx(float wrap) asm("_ZN5CFont8SetWrapxEf");
void Font_SetOrientation(uint8 orientation)
    asm("_ZN5CFont14SetOrientationEh");
void Font_SetProportional(uint8 on) asm("_ZN5CFont15SetProportionalEh");
void Font_SetScale(float scale) asm("_ZN5CFont8SetScaleEf");
void Font_SetEdge(int8 amount) asm("_ZN5CFont7SetEdgeEa");
// CRGBA has a user-declared ctor, so it is passed by
// invisible reference: orig SetRenderStates passes the
// stack address (sp+8/sp, disasm 0x5A5CA0/0x5A5CC8) and
// SetColor/SetDropColor read the bytes through [x0]
// (0x6CF0F4). Declaring uint32 by value passed the colour
// word as a pointer and crashed (batch54 ped frontier).
void Font_SetColor(const void* colour)
    asm("_ZN5CFont8SetColorE5CRGBA");
void Font_SetDropColor(const void* colour)
    asm("_ZN5CFont12SetDropColorE5CRGBA");
void RGBA_Ctor(void* self, uint8 r, uint8 g, uint8 b, uint8 a)
    asm("_ZN5CRGBAC1Ehhhh");
bool Sprite_CalcScreenCoors(const CVector& pos, CVector* screen,
                            float* w, float* h, bool checkFar,
                            bool checkNear)
    asm("_ZN7CSprite15CalcScreenCoorsERK5RwV3dPS0_PfS4_bb");
void* TaskManager_GetActiveTask(const void* taskManager)
    asm("_ZNK12CTaskManager13GetActiveTaskEv");
} // extern "C"

template <typename T>
T& Field(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}

// CCamera fields used here (TERAMATI offsets; names from
// Core/Camera.h): WorldViewerBeingUsed bool at +0x5C, and the
// CPlaceable position pattern (m_pMat +0x18, else translate
// at +0x08, matrix translation at +0x30).
bool WorldViewerBeingUsed() {
    return Field<uint8>(TheCameraStorage, 0x5C) != 0;
}
CVector CameraPosition() {
    char* mat = Field<char*>(TheCameraStorage, 0x18);
    return mat ? Field<CVector>(mat, 0x30)
               : Field<CVector>(TheCameraStorage, 0x08);
}

int32 SectorCoord(float v) {
    // fcvtms in the original: floor(v / 50 + 60) (TERAMATI).
    return static_cast<int32>(std::floor(v / 50.0f + 60.0f));
}

} // namespace

uint8 CPedDebugVisualiser::nDisplayDebugInfo;
CPedDebugVisualiser::CTextDisplayFlags
    CPedDebugVisualiser::m_textDisplayFlags;

CPedDebugVisualiser::CTextDisplayFlags::CTextDisplayFlags()
    : m_bDisplayAnimList(false), m_bDisplayTasks(false),
      m_bDisplayPersonality(false), m_bDisplayMoveState(false) {}

void CPedDebugVisualiser::VisualisePedsNearPlayer() {
    if (!WorldViewerBeingUsed()) {
        // Result discarded; the visualisation loop over the
        // nearby peds is compiled out (TERAMATI).
        FindPlayerPed(-1);
    }
}

void CPedDebugVisualiser::VisualiseNearbyAttractors(
    const CPed& ped) const {
    const CVector pos = ped.GetPosition();
    const float dist = ms_fSearchDistance;
    // Start coords are clamped only from below, end coords
    // only from above (TERAMATI quirk); the sector index
    // computation below clamps the high side again.
    const int32 startY = SectorCoord(pos.y - dist);
    const int32 clampedStartY = startY < 0 ? 0 : startY;
    const int32 endXRaw = SectorCoord(pos.x + dist);
    const int32 endX = endXRaw < 119 ? endXRaw : 119;
    const int32 endYRaw = SectorCoord(pos.y + dist);
    const int32 endY = endYRaw < 119 ? endYRaw : 119;
    if (clampedStartY > endY) {
        return;
    }
    const int32 startXRaw = SectorCoord(pos.x - dist);
    const int32 startX = startXRaw < 0 ? 0 : startXRaw;
    for (int32 y = clampedStartY; y <= endY; y++) {
        for (int32 x = startX; x <= endX; x++) {
            const int32 sectorX = x < 119 ? x : 119;
            const int32 sectorY = y < 119 ? y : 119;
            // CSector::m_buildingPtrListArray at +0x00.
            CPtrList& buildingList = Field<CPtrList>(
                ms_aSectorsStorage,
                static_cast<std::size_t>(sectorY * 120 + sectorX) *
                    0x10);
            VisualiseAttractorsInPtrList(buildingList, ped);
            // CRepeatSector::m_ptrListArray[2] (objects) at
            // +0x10 (TERAMATI).
            CPtrList& objectList = Field<CPtrList>(
                ms_aRepeatSectorsStorage,
                static_cast<std::size_t>((x & 15) | ((y & 15) << 4)) *
                        0x18 +
                    0x10);
            VisualiseAttractorsInPtrList(objectList, ped);
        }
    }
}

void CPedDebugVisualiser::VisualiseAttractorsInPtrList(
    CPtrList& list, const CPed& /*ped*/) const {
    // CPtrList::m_pHead at +0x00; node item/next at +0x00/+0x08.
    for (CPtrNode* node = Field<CPtrNode*>(&list, 0); node;) {
        // Next node is loaded before processing (TERAMATI).
        CPtrNode* next = node->next;
        CEntity* entity = static_cast<CEntity*>(node->item);
        node = next;
        if (entity->m_info.nType == 4) { // object
            // Mask 0x40004 in the original (TERAMATI):
            // bIsStatic (bit 2) | bIsStaticWaitingForCollision
            // (bit 18).
            if (!entity->m_nFlags.bIsStatic &&
                !entity->m_nFlags.bIsStaticWaitingForCollision) {
                continue;
            }
            // CObject::m_nObjectFlags byte at +0x1A4, bit 6
            // bHasExploded (name INFERENSI from Objects/Object.h).
            if (Field<uint8>(entity, 0x1A4) & 0x40) {
                continue;
            }
        }
        void* modelInfo = ms_modelInfoPtrs[entity->m_nModelIndex];
        // CBaseModelInfo::m_num2dEffects at +0x27, re-read on
        // every iteration in the original (TERAMATI).
        for (int32 i = 0; i < Field<uint8>(modelInfo, 0x27); i++) {
            void* effect = BaseModelInfo_Get2dEffect(modelInfo, i);
            // C2dEffect::m_type at +0x0C; 3 = ped attractor
            // (name INFERENSI).
            if (Field<uint8>(effect, 0x0C) != 3) {
                continue;
            }
            // The three attr vectors at +0x10/+0x1C/+0x28 have
            // no proven names (BELUM TERBUKTI); the matrix is
            // re-ensured before every transform (TERAMATI).
            CVector attractorPos;
            attractorPos.FromMultiply(entity->GetMatrix(),
                                      Field<CVector>(effect, 0x00));
            CVector v1, v2, v3;
            v1.FromMultiply3X3(entity->GetMatrix(),
                               Field<CVector>(effect, 0x10));
            v2.FromMultiply3X3(entity->GetMatrix(),
                               Field<CVector>(effect, 0x1C));
            v3.FromMultiply3X3(entity->GetMatrix(),
                               Field<CVector>(effect, 0x28));
            VisualiseOneAttractor(attractorPos, v1, v2, v3);
        }
    }
}

void CPedDebugVisualiser::VisualiseOneAttractor(
    const CVector& /*pos*/, const CVector& /*v1*/,
    const CVector& /*v2*/, const CVector& /*v3*/) const {}

void CPedDebugVisualiser::SetRenderStates() {
    // State/value pairs exactly as issued, including the
    // duplicated (6, 0) (TERAMATI quirk). Enum names for the
    // states are BELUM TERBUKTI here; see Renderer headers.
    RwRenderStateSet(2, reinterpret_cast<void*>(
                            static_cast<std::uintptr_t>(1)));
    RwRenderStateSet(5, nullptr);
    RwRenderStateSet(6, nullptr);
    RwRenderStateSet(8, nullptr);
    RwRenderStateSet(6, nullptr);
    RwRenderStateSet(7, reinterpret_cast<void*>(
                            static_cast<std::uintptr_t>(1)));
    RwRenderStateSet(9, reinterpret_cast<void*>(
                            static_cast<std::uintptr_t>(2)));
    RwRenderStateSet(12, nullptr);
    RwRenderStateSet(10, reinterpret_cast<void*>(
                             static_cast<std::uintptr_t>(5)));
    RwRenderStateSet(11, reinterpret_cast<void*>(
                             static_cast<std::uintptr_t>(6)));
    RwRenderStateSet(13, reinterpret_cast<void*>(
                             static_cast<std::uintptr_t>(0xFF000000u)));
    RwRenderStateSet(14, nullptr);
    RwRenderStateSet(20, reinterpret_cast<void*>(
                             static_cast<std::uintptr_t>(1)));
    RwRenderStateSet(29, reinterpret_cast<void*>(
                             static_cast<std::uintptr_t>(5)));
    RwRenderStateSet(30, reinterpret_cast<void*>(
                             static_cast<std::uintptr_t>(2)));
    Font_SetFontStyle(1);
    Font_SetBackground(0, 0);
    Font_SetWrapx(640.0f);
    Font_SetOrientation(0);
    Font_SetProportional(1);
    uint32 colour;
    RGBA_Ctor(&colour, 255, 255, 0, 200);
    Font_SetColor(&colour);
    Font_SetEdge(1);
    uint32 dropColour;
    RGBA_Ctor(&dropColour, 0, 0, 0, 255);
    Font_SetDropColor(&dropColour);
}

void CPedDebugVisualiser::VisualiseText(const CPed& ped) const {
    if (!WorldViewerBeingUsed()) {
        FindPlayerPed(-1); // result discarded (TERAMATI)
    }
    const CVector pedPos = ped.GetPosition();
    const CVector camPos = CameraPosition();
    const float dx = pedPos.x - camPos.x;
    const float dy = pedPos.y - camPos.y;
    const float dz = pedPos.z - camPos.z;
    if (dy * dy + dx * dx + dz * dz > 900.0f) { // 30^2
        return;
    }
    CVector pos = pedPos;
    pos.z += 2.0f;
    CVector screen;
    float w, h;
    if (!Sprite_CalcScreenCoors(pos, &screen, &w, &h, true, true)) {
        return;
    }
    Font_SetScale(std::fmin(h / 60.0f, 0.7f));
    // Fetched and discarded; no text is printed in this build
    // (TERAMATI). m_taskManager is at CPedIntelligence +0x08.
    TaskManager_GetActiveTask(&ped.m_pPedIntelligence->m_taskManager);
}

void CPedDebugVisualiser::VisualiseTextViaMenu(
    const CPed& /*ped*/) const {}

void CPedDebugVisualiser::VisualiseBoundingVolumes(CPed& ped) const {
    CVector corners[4];
    CPedGeometryAnalyser::ComputeEntityBoundingBoxCorners(
        ped.GetPosition().z, ped, corners);
    CVector centre;
    CPedGeometryAnalyser::ComputeEntityBoundingBoxCentre(
        ped.GetPosition().z, ped, centre);
    // Both results discarded (TERAMATI).
}

void CPedDebugVisualiser::VisualiseHitSidesToPlayer(CPed& ped) const {
    CPed* player = FindPlayerPed(-1);
    CVector dirs[4];
    if (ped.m_pMyVehicle && ped.m_nPedFlags.bInVehicle) {
        CEntity& vehicle =
            *reinterpret_cast<CEntity*>(ped.m_pMyVehicle);
        CPedGeometryAnalyser::ComputeEntityHitSide(*player, vehicle);
        CPedGeometryAnalyser::ComputeEntityDirs(vehicle, dirs);
    } else {
        CPedGeometryAnalyser::ComputeEntityHitSide(*player, ped);
        CPedGeometryAnalyser::ComputeEntityDirs(ped, dirs);
    }
    // Both results discarded (TERAMATI).
}

void CPedDebugVisualiser::VisualiseEvents(const CPed& /*ped*/) const {}
void CPedDebugVisualiser::VisualiseTasks(const CPed& /*ped*/) const {}
void CPedDebugVisualiser::VisualiseFOV(const CPed& /*ped*/) const {}
void CPedDebugVisualiser::VisualisePosition(const CPed& /*ped*/) const {}
