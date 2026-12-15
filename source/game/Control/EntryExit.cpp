// CEntryExit — see EntryExit.h. Reimplemented from the arm64
// disassembly of the locked target (0x3CA600..0x3CCC68).
// Status: reversed, NOT verified on device.
//
// Quirks kept (TERAMATI): TransitionStarted rewrites
// pLink->pLink to this and mutates ms_spawnPoint before the
// CanPlayerStartMission check can still reject; ms_bWarping is
// only ever set (never cleared) on the flag 0x0100/0x0202 path
// when the spawn is far; TransitionFinished state 2 advances
// to the common tail indoors but just returns outdoors-path;
// a missing ped group skips the zone name on one path but not
// the other; RequestObjectsInFrustum / FindValidTeleportPoint
// read ms_spawnPoint, not this; title compares use
// strcasecmp on the non-terminated cTitle; WarpGangWithPlayer
// aborts remaining members when one cannot be placed;
// GenerateAmbientPeds dereferences ms_spawnPoint outdoors
// with no null check.

#include "EntryExit.h"

#include "../Maths/Matrix.h" // CMatrix (reversed)

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
#include <strings.h>

struct OpaqueEvent;

// ---- external functions (asm labels, original mangling) ----
#define EXT(ret, name, mangled, args) \
    extern ret name args asm(mangled)
EXT(void, ext_MatrixSetRotateZ, "_ZN7CMatrix10SetRotateZEf",
    (CMatrix*, float));
EXT(void, ext_MatrixDtor, "_ZN7CMatrixD1Ev", (CMatrix*));
EXT(CVector, ext_MatrixMulVec, "_ZmlRK7CMatrixRK7CVector",
    (const CMatrix&, const CVector&));
EXT(void, ext_MatrixSetRotateZOnly, "_ZN7CMatrix14SetRotateZOnlyEf",
    (CMatrix*, float));
EXT(void, ext_VectorNormalise, "_ZN7CVector9NormaliseEv", (CVector*));
EXT(bool, ext_GetIsTimeInRange, "_ZN6CClock16GetIsTimeInRangeEhh",
    (uint8, uint8));
EXT(bool, ext_CanPlayerStartMission,
    "_ZN10CPlayerPed21CanPlayerStartMissionEv", (void*));
EXT(CEntity*, ext_FindNearestDoor,
    "_ZN17CEntryExitManager15FindNearestDoorERK10CEntryExitf",
    (const CEntryExit&, float));
EXT(void*, ext_TaskNew, "_ZN5CTasknwEm", (std::size_t));
EXT(void, ext_GotoDoorCtorObject,
    "_ZN27CTaskComplexGotoDoorAndOpenC1EP7CObject", (void*, void*));
EXT(void, ext_GotoDoorCtorVectors,
    "_ZN27CTaskComplexGotoDoorAndOpenC1ERK7CVectorS2_",
    (void*, const CVector&, const CVector&));
EXT(void, ext_EventScriptCommandCtor,
    "_ZN19CEventScriptCommandC1EiP5CTaskb",
    (void*, int32, void*, bool));
EXT(void, ext_EventScriptCommandDtor,
    "_ZN19CEventScriptCommandD1Ev", (void*));
EXT(void, ext_EventGroupAdd, "_ZN11CEventGroup3AddER6CEventb",
    (void*, OpaqueEvent&, bool));
EXT(void, ext_TaskSimpleCtor, "_ZN11CTaskSimpleC2Ev", (void*));
EXT(void*, ext_GetPad, "_ZN4CPad6GetPadEi", (int32));
EXT(void*, ext_GetHeldEntity,
    "_ZN4CPed29GetEntityThatThisPedIsHoldingEv", (void*));
EXT(void, ext_AddCollisionNeeded,
    "_ZN9CColStore24AddCollisionNeededAtPosnERK7CVector",
    (const CVector&));
EXT(void, ext_AddIplsNeeded,
    "_ZN9CIplStore19AddIplsNeededAtPosnERK7CVector",
    (const CVector&));
EXT(void, ext_AddModelsToRequestList,
    "_ZN10CStreaming22AddModelsToRequestListERK7CVectorj",
    (const CVector&, uint32));
EXT(void, ext_RequestObjectsInDirection,
    "_ZN9CRenderer25RequestObjectsInDirectionERK7CVectorfi",
    (const CVector&, float, int32));
EXT(void, ext_SetPathsNeeded,
    "_ZN9CPathFind24SetPathsNeededAtPositionERK7CVector",
    (void*, const CVector&));
EXT(void*, ext_FindPlayerPed, "_Z13FindPlayerPedi", (int32));
EXT(int32, ext_GetObjectsInFrustum,
    "_ZN9CRenderer19GetObjectsInFrustumEPP7CEntityfP11RwMatrixTag",
    (CEntity**, float, void*));
EXT(void*, ext_GetPedsGroup, "_ZN10CPedGroups12GetPedsGroupEPK4CPed",
    (const void*));
EXT(void*, ext_EventNew, "_ZN6CEventnwEm", (std::size_t));
EXT(void, ext_EventAreaCodesCtor, "_ZN15CEventAreaCodesC2EP4CPed",
    (void*, void*));
EXT(void, ext_EventGroupEventCtor,
    "_ZN16CEventGroupEventC1EP4CPedP6CEvent", (void*, void*, void*));
EXT(void, ext_EventGroupEventDtor, "_ZN16CEventGroupEventD1Ev",
    (void*));
EXT(void, ext_GroupIntelligenceAddEvent,
    "_ZN21CPedGroupIntelligence8AddEventER6CEvent",
    (void*, OpaqueEvent&));
EXT(void, ext_CameraSetFadeColour, "_ZN7CCamera13SetFadeColourEhhh",
    (void*, uint8, uint8, uint8));
EXT(void, ext_CameraFade, "_ZN7CCamera4FadeEfs",
    (void*, float, int16));
EXT(bool, ext_CameraGetFading, "_ZN7CCamera9GetFadingEv", (void*));
EXT(void, ext_CameraSetCamPositionForFixedMode,
    "_ZN7CCamera26SetCamPositionForFixedModeERK7CVectorS2_",
    (void*, const CVector&, const CVector&));
EXT(void, ext_CameraTakeControlNoEntity,
    "_ZN7CCamera19TakeControlNoEntityERK7CVectorsi",
    (void*, const CVector&, int16, int32));
EXT(void, ext_CameraRestoreWithJumpCut,
    "_ZN7CCamera18RestoreWithJumpCutEv", (void*));
EXT(void, ext_RebuildPlayerIfNeeded,
    "_ZN8CClothes21RebuildPlayerIfNeededEP10CPlayerPed", (void*));
EXT(void, ext_AudioZonesUpdate, "_ZN11CAudioZones6UpdateEb7CVector",
    (bool, CVector));
EXT(void, ext_FindNearestWater,
    "_ZN11CWaterLevel26FindNearestWaterAndItsFlowEv", ());
EXT(void, ext_CloseHideOutGarages,
    "_ZN8CGarages29CloseHideOutGaragesBeforeSaveEv", ());
EXT(void, ext_InteriorSetEntryExitPtr,
    "_ZN17InteriorManager_c15SetEntryExitPtrEP10CEntryExit",
    (void*, CEntryExit*));
EXT(bool, ext_InteriorUpdate, "_ZN17InteriorManager_c6UpdateEv",
    (void*));
EXT(int32, ext_FindStealableObjectId,
    "_ZN17InteriorManager_c21FindStealableObjectIdEP7CEntity",
    (void*, void*));
EXT(void, ext_SetStealableObjectStolen,
    "_ZN17InteriorManager_c24SetStealableObjectStolenEP7CEntityh",
    (void*, void*, uint8));
EXT(void, ext_RemoveAllRandomPeds,
    "_ZN11CPopulation19RemoveAllRandomPedsEv", ());
EXT(void, ext_PopulateInterior,
    "_ZN11CPopulation16PopulateInteriorEi7CVector", (int32, CVector));
EXT(void, ext_CreateWaitingCoppers,
    "_ZN11CPopulation20CreateWaitingCoppersE7CVectorf",
    (CVector, float));
EXT(void, ext_ManageAllPopulation,
    "_ZN11CPopulation19ManageAllPopulationEv", ());
EXT(void, ext_LoadAllRequestedModels,
    "_ZN10CStreaming22LoadAllRequestedModelsEb", (bool));
EXT(void, ext_LoadScene, "_ZN10CStreaming9LoadSceneERK7CVector",
    (const CVector&));
EXT(void, ext_SetLoadVehiclesInLoadScene,
    "_ZN10CStreaming26SetLoadVehiclesInLoadSceneEb", (bool));
EXT(void, ext_ClearFlagForAll, "_ZN10CStreaming15ClearFlagForAllEj",
    (uint32));
EXT(void, ext_StreamPedsIntoRandomSlots,
    "_ZN10CStreaming25StreamPedsIntoRandomSlotsEPi", (int32*));
EXT(void, ext_RemoveDodgyPeds,
    "_ZN10CStreaming30RemoveDodgyPedsFromRandomSlotsEv", ());
EXT(void, ext_TimerSuspend, "_ZN6CTimer7SuspendEv", ());
EXT(void, ext_TimerResume, "_ZN6CTimer6ResumeEv", ());
EXT(float, ext_FindFarClipForCoors,
    "_ZN10CTimeCycle19FindFarClipForCoorsE7CVector", (CVector));
EXT(void, ext_RwCameraSetFarClipPlane,
    "_Z23RwCameraSetFarClipPlaneP8RwCameraf", (void*, float));
EXT(void, ext_StartExtraColour,
    "_ZN10CTimeCycle16StartExtraColourEib", (int32, bool));
EXT(void, ext_StopExtraColour, "_ZN10CTimeCycle15StopExtraColourEb",
    (bool));
EXT(void, ext_RubbishSetVisibility, "_ZN8CRubbish13SetVisibilityEb",
    (bool));
EXT(void, ext_ClearSpaceForMissionEntity,
    "_ZN11CTheScripts26ClearSpaceForMissionEntityERK7CVectorP7CEntity",
    (const CVector&, void*));
EXT(void, ext_ScriptsProcess, "_ZN11CTheScripts7ProcessEv", ());
EXT(void, ext_LoadShop, "_ZN9CShopping8LoadShopEPKc", (const char*));
EXT(void, ext_RemoveLoadedShop, "_ZN9CShopping16RemoveLoadedShopEv",
    ());
EXT(void*, ext_GetTaskSecondary,
    "_ZNK12CTaskManager16GetTaskSecondaryEi", (const void*, int32));
EXT(void, ext_FacialStopAll, "_ZN18CTaskComplexFacial7StopAllEv",
    (void*));
EXT(void, ext_TidyUpMemory, "_ZN5CGame12TidyUpMemoryEbb",
    (bool, bool));
EXT(void, ext_QuadTreeDeleteItem,
    "_ZN13CQuadTreeNode10DeleteItemEPv", (void*, void*));
EXT(void*, ext_TestSphereAgainstWorld,
    "_ZN6CWorld22TestSphereAgainstWorldE7CVectorfP7CEntitybbbbbb",
    (CVector, float, void*, bool, bool, bool, bool, bool, bool));
EXT(bool, ext_GetIsLineOfSightClear,
    "_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb",
    (const CVector&, const CVector&, bool, bool, bool, bool, bool,
     bool, bool));
EXT(bool, ext_GroupIsLeader,
    "_ZNK19CPedGroupMembership8IsLeaderEPK4CPed",
    (const void*, const void*));
EXT(void*, ext_GroupGetMember,
    "_ZNK19CPedGroupMembership9GetMemberEi", (const void*, int32));
EXT(float, ext_GetRadianAngleBetweenPoints,
    "_ZN8CGeneral27GetRadianAngleBetweenPointsEffff",
    (float, float, float, float));
EXT(float, ext_LimitRadianAngle, "_ZN8CGeneral16LimitRadianAngleEf",
    (float));
EXT(void, ext_FlushImmediately,
    "_ZN16CPedIntelligence16FlushImmediatelyEb", (void*, bool));
EXT(uint16*, ext_TextGet, "_ZN5CText3GetEPKc", (void*, const char*));
EXT(void, ext_HudSetZoneName, "_ZN4CHud11SetZoneNameEPth",
    (uint16*, uint8));
#undef EXT

// ---- external variables (asm labels) ----
#define EXTV(type, name, mangled) extern type name asm(mangled)
EXTV(int32, ext_currArea, "_ZN5CGame8currAreaE"); // 0xBCF1B8
EXTV(int32, ext_exitEnterState,
     "_ZN17CEntryExitManager17ms_exitEnterStateE");
EXTV(CEntryExit*, ext_entryExitStack[4],
     "_ZN17CEntryExitManager17ms_entryExitStackE");
EXTV(int32, ext_entryExitStackPosn,
     "_ZN17CEntryExitManager21ms_entryExitStackPosnE");
EXTV(CEntity*, ext_visibleEntityList[32],
     "_ZN17CEntryExitManager20ms_visibleEntityListE");
EXTV(int32, ext_numVisibleEntities,
     "_ZN17CEntryExitManager21ms_numVisibleEntitiesE");
EXTV(int32, ext_oldAreaCode,
     "_ZN17CEntryExitManager14ms_oldAreaCodeE");
EXTV(void*, ext_poolEntryExits,
     "_ZN17CEntryExitManager17mp_poolEntryExitsE");
EXTV(void*, ext_quadTree, "_ZN17CEntryExitManager11mp_QuadTreeE");
EXTV(uint8, ext_TheCamera[0xDB0], "TheCamera");
EXTV(uint8, ext_ThePaths[], "ThePaths");
EXTV(uint8, ext_PC_Scratch[], "PC_Scratch");
EXTV(uint8, ext_TheText[], "TheText");
EXTV(uint8, ext_interiorMan[], "g_interiorMan");
EXTV(bool, ext_loadingPriority, "_ZN9CRenderer17m_loadingPriorityE");
EXTV(bool, ext_bLoadingScene, "bLoadingScene");
EXTV(bool, ext_bInPoliceStation, "_ZN11CPopulation16bInPoliceStationE");
EXTV(int32, ext_numberOfPedsInUseInterior,
     "_ZN11CPopulation25NumberOfPedsInUseInteriorE");
EXTV(uint8, ext_activeGroups[], "_ZN10CPedGroups15ms_activeGroupsE");
EXTV(uint8, ext_groups[], "_ZN10CPedGroups9ms_groupsE");
EXTV(float, ext_formationOffsets[][2],
     "_ZN35CTaskComplexFollowLeaderInFormation10ms_offsetsE");
EXTV(uint8, ext_vtableTaskSimpleUninterruptable[],
     "_ZTV26CTaskSimpleUninterruptable");
EXTV(uint8, ext_vtableEventLeaderEntryExit[],
     "_ZTV21CEventLeaderEntryExit");
#undef EXTV

// ---- statics (DWARF entryexits.h:97-99) ----
CEntryExit* CEntryExit::ms_spawnPoint; // 0x981F58
CEntity* CEntryExit::ms_pDoor;         // 0x981F60
bool CEntryExit::ms_bWarping;          // 0x981F68

namespace {

constexpr float kPi = 3.1415927410125732f; // rodata 0x70C190

template <typename T>
T& field(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + offset);
}
template <typename T>
const T& field(const void* base, std::size_t offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(base) + offset);
}

// CPlaceable position (matrix translation or simple transform).
CVector entityPos(const void* entity) {
    const void* matrix = field<const void*>(entity, 0x18);
    return matrix ? field<CVector>(matrix, 0x30)
                  : field<CVector>(entity, 0x8);
}

CVector spawnPos(const CEntryExit* ee) {
    return CVector{ee->spawnx, ee->spawny, ee->spawnz};
}

bool inVehicle(const void* ped) {
    return (field<uint8>(ped, 0x585) & 0x1) != 0;
}

// Virtual call through vtable slot byte offset (TERAMATI slot;
// INFERENSI name). 0x78 = teleport/set-position style call
// (entity, x, y, z, 0) at every use here.
void virtualTeleport(void* entity, const CVector& pos) {
    void** vtable = field<void**>(entity, 0x0);
    using Fn = void (*)(void*, float, float, float, int32);
    reinterpret_cast<Fn>(vtable[0x78 / 8])(entity, pos.x, pos.y,
                                           pos.z, 0);
}

// Set heading: ped/member angle fields + matrix or simple
// transform rotation (TERAMATI offsets 0x6C4/0x6C8/0x14).
void setHeading(void* ped, float angle, bool pedFields) {
    if (pedFields) {
        field<float>(ped, 0x6C4) = angle;
        field<float>(ped, 0x6C8) = angle;
    }
    void* matrix = field<void*>(ped, 0x18);
    if (matrix)
        ext_MatrixSetRotateZOnly(
            static_cast<CMatrix*>(matrix), angle);
    else
        field<float>(ped, 0x14) = angle;
}

// Script-command event wrapping a task, added to the ped
// intelligence event group (TERAMATI: command 3, flag false,
// group at intelligence + 0xC8).
void addScriptTask(void* ped, void* task) {
    alignas(16) uint8 event[0x40] = {};
    ext_EventScriptCommandCtor(event, 3, task, false);
    void* intelligence = field<void*>(ped, 0x538);
    ext_EventGroupAdd(static_cast<uint8*>(intelligence) + 0xC8,
                      *reinterpret_cast<OpaqueEvent*>(event), false);
    ext_EventScriptCommandDtor(event);
}

// Leader-entry-exit group event (TERAMATI: CEventAreaCodes
// allocation with its vtable overwritten by
// CEventLeaderEntryExit's). Returns false when ped has no
// group.
bool addLeaderEntryExitEvent(void* ped) {
    void* group = ext_GetPedsGroup(ped);
    if (!group)
        return false;
    void* event = ext_EventNew(0x18);
    ext_EventAreaCodesCtor(event, ped);
    field<void*>(event, 0x0) =
        ext_vtableEventLeaderEntryExit + 0x10;
    alignas(16) uint8 groupEvent[0x40] = {};
    ext_EventGroupEventCtor(groupEvent, ped, event);
    ext_GroupIntelligenceAddEvent(
        static_cast<uint8*>(group) + 0x60,
        *reinterpret_cast<OpaqueEvent*>(groupEvent));
    ext_EventGroupEventDtor(groupEvent);
    return true;
}

// Zone-name display via GetEntryExitToDisplayNameOf inlined
// in the original (TERAMATI).
void showZoneName(CEntryExit* self) {
    CEntryExit* ee = CEntryExit_GetEntryExitToDisplayNameOf(self);
    if (ee)
        ext_HudSetZoneName(ext_TextGet(ext_TheText, ee->cTitle), 1);
}

} // namespace

// 0x3CAED8
bool CEntryExit::IsInArea(const CVector& pos) {
    CVector test = pos;
    if (prot != 0.0f) {
        float centreX = (rect.right - rect.left) * 0.5f + rect.left;
        float centreY = (rect.top - rect.bottom) * 0.5f + rect.bottom;
        CVector delta{pos.x - centreX, pos.y - centreY, pos.z};
        // Raw storage: the original zeroes the owner fields on
        // the stack and calls ~CMatrix explicitly (TERAMATI).
        alignas(CMatrix) char storage[sizeof(CMatrix)] = {};
        CMatrix& matrix = *reinterpret_cast<CMatrix*>(storage);
        ext_MatrixSetRotateZ(&matrix, prot);
        CVector rotated = ext_MatrixMulVec(matrix, delta);
        test.x = centreX + rotated.x;
        test.y = centreY + rotated.y;
        test.z = rotated.z + 0.0f;
        ext_MatrixDtor(&matrix);
    }
    if (test.x < rect.left || test.x > rect.right ||
        test.y < rect.bottom || test.y > rect.top)
        return false;
    // Z test uses the original pos, not the rotated point
    // (TERAMATI).
    return std::fabs(pos.z - pz) < 1.0f;
}

// 0x3CC180. Same body the manager inlines per stack entry.
void CEntryExit::GetPositionRelativeToOutsideWorld(CVector& pos) {
    CEntryExit* linked = pLink ? pLink : this;
    if (linked->areacode == 0)
        return;
    pos.x += (rect.left + rect.right) * 0.5f;
    pos.y += (rect.top + rect.bottom) * 0.5f;
    pos.z += pz;
    pos.x -= linked->spawnx;
    pos.y -= linked->spawny;
    pos.z -= linked->spawnz;
}

// 0x3CC2FC
CEntryExit* CEntryExit_GetEntryExitToDisplayNameOf(CEntryExit* self) {
    if (CEntryExit::ms_spawnPoint->areacode == 0)
        return nullptr;
    if (self->cTitle[0] == '\0')
        return nullptr;
    if (self->areacode == 0)
        return self;
    int32 posn = ext_entryExitStackPosn;
    if (posn < 2)
        return self;
    if (ext_entryExitStack[posn - 1] != CEntryExit::ms_spawnPoint)
        return self;
    return ext_entryExitStack[posn - 2];
}

// 0x3CC368
void CEntryExit_RequestObjectsInFrustum(CEntryExit* self) {
    CVector pos = spawnPos(CEntryExit::ms_spawnPoint);
    ext_RequestObjectsInDirection(pos, self->spawnrot, 0x20);
}

// 0x3CC46C. Independent title checks, not else-if (TERAMATI);
// model slot arrays are rodata 0x7402E4.. (8 int32 each).
void CEntryExit_RequestAmbientPeds(CEntryExit* self) {
    if (ext_currArea == 0) {
        ext_RemoveDodgyPeds();
        return;
    }
    struct TitleSlots {
        const char* title;
        int32 slots[8];
    };
    static const TitleSlots kTitles[] = {
        {"bar1", {12, 56, 93, 101, 20, 22, 58, 60}},
        {"strip2", {256, 257, -1, -1, -1, -1, -1, -1}},
        {"LAstrip", {87, 244, 246, -1, -1, -1, -1, -1}},
        {"MAFCAS", {9, 40, 59, 98, 56, 82, 95, 14}},
        {"TRICAS", {12, 20, 38, 43, 94, 91, 58, 83}},
    };
    for (const TitleSlots& entry : kTitles) {
        if (strcasecmp(entry.title, self->cTitle) == 0) {
            int32 slots[8];
            std::memcpy(slots, entry.slots, sizeof(slots));
            ext_StreamPedsIntoRandomSlots(slots);
        }
    }
}

// 0x3CC58C
void CEntryExit_GenerateAmbientPeds(CEntryExit* self,
                                    const CVector& pos) {
    if (ext_currArea == 0) {
        ext_numberOfPedsInUseInterior = 0;
        ext_bInPoliceStation = false;
        float angle = CEntryExit::ms_spawnPoint->spawnrot * kPi /
                      180.0f;
        ext_CreateWaitingCoppers(pos, angle);
        return;
    }
    ext_bInPoliceStation = false;
    for (const char* title :
         {"POLICE1", "POLICE2", "POLICE3", "POLICE4"}) {
        if (strcasecmp(title, self->cTitle) == 0) {
            ext_bInPoliceStation = true;
            break;
        }
    }
    CEntryExit* linked = self->pLink ? self->pLink : self;
    int32 num = linked->NumRandomPedsToCreate;
    for (const char* title : {"LAstrip", "MAFCAS", "TRICAS"}) {
        if (strcasecmp(title, self->cTitle) == 0) {
            num = 40;
            break;
        }
    }
    ext_numberOfPedsInUseInterior = num;
    ext_PopulateInterior(num, pos);
}

// 0x3CCC68
void CEntryExit_ProcessStealableObjects(CEntryExit* /*self*/,
                                        CPed* ped) {
    void* held = ext_GetHeldEntity(ped);
    if (!held)
        return;
    // Object type 4 with flag bit 0x20 at +0x1A5 (TERAMATI;
    // INFERENSI names).
    if ((field<uint8>(held, 0x5A) & 0x7) != 4)
        return;
    if (!(field<uint8>(held, 0x1A5) & 0x20))
        return;
    if ((field<uint8>(held, 0x1A0) | 0x4) == 6) {
        // Already stolen state: only the area code below.
    } else if (CEntryExit::ms_spawnPoint->areacode == 0) {
        ext_SetStealableObjectStolen(ext_interiorMan, held, 1);
    } else if (ext_FindStealableObjectId(ext_interiorMan, held) !=
               -1) {
        ext_SetStealableObjectStolen(ext_interiorMan, held, 0);
    }
    field<uint8>(held, 0x4B) = CEntryExit::ms_spawnPoint->areacode;
}

// 0x3CC6E8
void CEntryExit_FindValidTeleportPoint(CEntryExit* /*self*/,
                                       CVector& pos) {
    pos = spawnPos(CEntryExit::ms_spawnPoint);
    auto blocked = [](const CVector& p) {
        return ext_TestSphereAgainstWorld(p, 0.35f, nullptr, true,
                                          true, true, true, true,
                                          false) != nullptr;
    };
    if (!blocked(pos))
        return;
    for (float radius : {1.25f, 2.0f}) {
        for (int32 i = 0; i < 8; ++i) {
            float angle = static_cast<float>(i) * kPi * 2.0f *
                          0.125f;
            CVector candidate{
                pos.x + std::cos(angle) * radius,
                pos.y + std::sin(angle) * radius, pos.z};
            if (blocked(candidate))
                continue;
            if (ext_GetIsLineOfSightClear(pos, candidate, true,
                                          true, false, true, true,
                                          false, false)) {
                pos = candidate;
                return;
            }
        }
    }
}

// 0x3CC900
void CEntryExit_WarpGangWithPlayer(CEntryExit* /*self*/, CPed* ped) {
    // Group id via ped + 0x540 pointer, +0x4C (TERAMATI
    // offsets; INFERENSI name).
    void* groupInfo = field<void*>(ped, 0x540);
    int32 groupId = field<int32>(groupInfo, 0x4C);
    if (!ext_activeGroups[groupId])
        return;
    // CPedGroup stride 0x4A0, membership at +0x10 (TERAMATI).
    const void* membership = ext_groups + groupId * 0x4A0 + 0x10;
    if (!ext_GroupIsLeader(membership, ped))
        return;
    int32 offsetIndex = 0;
    for (int32 i = 0; i < 7; ++i) {
        void* member = ext_GroupGetMember(membership, i);
        if (!member || offsetIndex > 7 || member == ped)
            continue;
        CVector leaderPos = entityPos(ped);
        CVector candidate;
        bool placed = false;
        for (int32 attempt = 0; attempt < 3; ++attempt) {
            int32 k = offsetIndex + attempt;
            candidate = CVector{
                leaderPos.x + ext_formationOffsets[k][0],
                leaderPos.y + ext_formationOffsets[k][1],
                leaderPos.z};
            bool clear =
                ext_TestSphereAgainstWorld(
                    candidate, 0.35f, nullptr, true, true, true,
                    true, true, false) == nullptr &&
                ext_GetIsLineOfSightClear(
                    leaderPos, candidate, true, true, false, true,
                    true, false, false);
            if (clear) {
                offsetIndex = k + 1;
                placed = true;
                break;
            }
            // Failure past the last usable offset aborts the
            // whole warp, remaining members included
            // (TERAMATI quirk).
            if (offsetIndex > 6 - attempt)
                return;
        }
        if (!placed)
            return;
        CVector memberPos = entityPos(member);
        CVector dir{leaderPos.x - memberPos.x,
                    leaderPos.y - memberPos.y, 0.0f};
        ext_VectorNormalise(&dir);
        float angle = ext_LimitRadianAngle(
            ext_GetRadianAngleBetweenPoints(dir.x, dir.y, 0.0f,
                                            0.0f));
        virtualTeleport(member, candidate);
        ext_FlushImmediately(field<void*>(member, 0x538), false);
        setHeading(member, angle, true);
        field<uint8>(member, 0x4B) = field<uint8>(ped, 0x4B);
        field<void*>(member, 0x970) = field<void*>(ped, 0x970);
    }
}

// 0x3CB040
bool CEntryExit::TransitionStarted(CPed* ped) {
    if (!(flags & 0x4000))
        return false;
    if (ext_exitEnterState != 0)
        return false;
    if (!ext_GetIsTimeInRange(openTime, shutTime))
        return false;
    if (inVehicle(ped)) {
        void* vehicle = field<void*>(ped, 0x708);
        int32 vehicleType = field<int32>(vehicle, 0x734);
        if (vehicleType != 9 && vehicleType != 0)
            return false;
        void* modelInfo = field<void*>(vehicle, 0x4A8);
        if (field<uint8>(modelInfo, 0xCC) & 0x8)
            return false;
        if (!(flags & 0x20) && vehicleType == 0)
            return false;
        if (!(flags & 0x40) && vehicleType == 9)
            return false;
    } else if (flags & 0x0800) {
        return false;
    }

    // Spawn link is rewired before any later rejection
    // (TERAMATI quirk).
    if (pLink) {
        ms_spawnPoint = pLink;
        pLink->pLink = this;
    } else {
        ms_spawnPoint = this;
    }
    CVector centre{(rect.left + rect.right) * 0.5f,
                   (rect.top + rect.bottom) * 0.5f, pz};
    CVector delta = spawnPos(ms_spawnPoint);
    delta.x -= centre.x;
    delta.y -= centre.y;
    delta.z -= centre.z;
    if (!ext_CanPlayerStartMission(ped))
        return false;

    flags = static_cast<uint16>(flags | 0x2000);
    ms_pDoor = nullptr;
    // Ped flag qword at +0x58C, bit 58 cleared (TERAMATI).
    field<uint64>(ped, 0x58C) &= ~0x0400000000000000ULL;
    float dist = std::sqrt(delta.x * delta.x + delta.y * delta.y +
                           delta.z * delta.z);

    if ((flags & 0x0100) || (flags & 0x0202)) {
        if (dist > 10.0f)
            ms_bWarping = true;
    } else {
        ms_bWarping = dist > 10.0f;
        ext_VectorNormalise(&delta);
        CEntity* door = ext_FindNearestDoor(*this, 10.0f);
        CVector dir;
        if (door) {
            void* task = ext_TaskNew(0x48);
            ext_GotoDoorCtorObject(task, door);
            addScriptTask(ped, task);
            ms_pDoor = door;
            CVector doorPos = entityPos(door);
            dir = CVector{doorPos.x - centre.x,
                          doorPos.y - centre.y, 0.0f};
            ext_VectorNormalise(&dir);
        } else if (ms_bWarping) {
            flags = static_cast<uint16>(flags | 0x0002);
            return true;
        } else {
            CVector target{centre.x + delta.x * 4.0f,
                           centre.y + delta.y * 4.0f,
                           centre.z + delta.z * 4.0f};
            void* task = ext_TaskNew(0x48);
            ext_GotoDoorCtorVectors(task, centre, target);
            addScriptTask(ped, task);
            dir = delta;
        }
        CVector camPos{centre.x - dir.x * 3.0f,
                       centre.y - dir.y * 3.0f,
                       centre.z - dir.z * 3.0f + 1.0f};
        CVector lookAt{centre.x + dir.x, centre.y + dir.y,
                       centre.z + dir.z};
        // Fixed-mode camera nudge near x = 2229 (TERAMATI
        // rodata constant -2229.0f).
        if (std::fabs(lookAt.x - 2229.0f) < 1.0f) {
            lookAt.x += 1.875f;
            lookAt.y -= 0.5f;
        }
        CVector zero{0.0f, 0.0f, 0.0f};
        ext_CameraSetCamPositionForFixedMode(ext_TheCamera, camPos,
                                             zero);
        ext_CameraTakeControlNoEntity(ext_TheCamera, lookAt, 2, 1);
    }

    void* pad = ext_GetPad(0);
    field<uint16>(pad, 0x110) =
        static_cast<uint16>(field<uint16>(pad, 0x110) | 0x8);
    if (!inVehicle(ped)) {
        void* task = ext_TaskNew(0x10);
        ext_TaskSimpleCtor(task);
        field<void*>(task, 0x0) =
            ext_vtableTaskSimpleUninterruptable + 0x10;
        addScriptTask(ped, task);
    }
    return true;
}

// 0x3CA600
bool CEntryExit::TransitionFinished(CPed* ped) {
    CVector spawn = spawnPos(ms_spawnPoint);
    void* held = ext_GetHeldEntity(ped);
    if (held)
        field<uint8>(held, 0x4B) = ms_spawnPoint->areacode;

    auto commonTail = [&]() -> bool {
        field<uint8>(ped, 0x4B) = static_cast<uint8>(ext_currArea);
        void* vehicle = field<void*>(ped, 0x708);
        if (vehicle && inVehicle(ped))
            field<uint8>(vehicle, 0x4B) =
                static_cast<uint8>(ext_currArea);
        field<CEntryExit*>(ped, 0x970) =
            ext_currArea == 0 ? nullptr : this;
        // AddEntryExitToStack inlined (TERAMATI).
        {
            CEntryExit* linked = pLink ? pLink : this;
            if (ext_entryExitStackPosn >= 1 &&
                ext_entryExitStack[ext_entryExitStackPosn - 1] ==
                    linked) {
                --ext_entryExitStackPosn;
            } else if (linked->areacode == 0) {
                ext_entryExitStackPosn = 0;
            } else {
                ext_entryExitStack[ext_entryExitStackPosn++] = this;
            }
        }
        field<uint64>(ped, 0x58C) |= 0x4000000ULL;
        void* pad = ext_GetPad(0);
        field<uint16>(pad, 0x110) =
            static_cast<uint16>(field<uint16>(pad, 0x110) & ~0x8);
        ext_RebuildPlayerIfNeeded(ped);
        if (flags & 0x2000) {
            ms_spawnPoint->flags = static_cast<uint16>(
                ms_spawnPoint->flags & ~0x2000);
            return true;
        }
        // Camera position = spawn (TERAMATI).
        void* camMatrix = field<void*>(ext_TheCamera, 0x18);
        if (camMatrix)
            field<CVector>(camMatrix, 0x30) = spawn;
        else
            field<CVector>(ext_TheCamera, 0x8) = spawn;
        ext_CameraRestoreWithJumpCut(ext_TheCamera);
        ext_AudioZonesUpdate(true, spawn);
        ext_FindNearestWater();
        ext_CloseHideOutGarages();
        // ResetAreaCodeForVisibleObjects inlined (TERAMATI).
        {
            int32 count = ext_numVisibleEntities;
            ext_numVisibleEntities = count - 1;
            if (count != 0) {
                for (int32 i = count - 1; i >= 0; --i)
                    field<uint8>(ext_visibleEntityList[i], 0x4B) =
                        static_cast<uint8>(ext_oldAreaCode);
                ext_numVisibleEntities = -1;
            }
        }
        ext_InteriorSetEntryExitPtr(ext_interiorMan, this);
        ext_RemoveAllRandomPeds();
        CEntryExit_RequestAmbientPeds(this);
        ext_bLoadingScene = true;
        ext_LoadAllRequestedModels(false);
        ext_bLoadingScene = false;
        ext_TimerSuspend();
        if (ext_currArea == 0) {
            float farClip = ext_FindFarClipForCoors(spawn);
            ext_RwCameraSetFarClipPlane(
                field<void*>(ext_TheCamera, 0x930), farClip);
        }
        ext_RequestObjectsInDirection(spawn, ms_spawnPoint->spawnrot,
                                      0x20);
        ext_LoadScene(spawn);
        ext_LoadAllRequestedModels(false);
        CEntryExit_GenerateAmbientPeds(this, spawn);
        if (ext_InteriorUpdate(ext_interiorMan)) {
            ext_SetLoadVehiclesInLoadScene(false);
            ext_LoadScene(spawn);
            ext_SetLoadVehiclesInLoadScene(true);
        }
        ext_TimerResume();
        ext_ClearFlagForAll(0x20);
        if (ms_spawnPoint->extracol != 0)
            ext_StartExtraColour(ms_spawnPoint->extracol - 1, false);
        else
            ext_StopExtraColour(false);
        ext_RubbishSetVisibility((ms_spawnPoint->flags & 0x1) != 0);

        float angle = ms_spawnPoint->spawnrot * kPi / 180.0f;
        if (!inVehicle(ped)) {
            CVector target = spawn;
            CEntryExit_FindValidTeleportPoint(this, target);
            virtualTeleport(ped, target);
            setHeading(ped, angle, true);
        } else {
            void* veh = field<void*>(ped, 0x708);
            // Virtual slot 0x1B0 (veh, spawn.z, -1) -> float;
            // teleport z = spawn.z - 1 + result (TERAMATI
            // arithmetic; BELUM TERBUKTI callee identity).
            void** vtable = field<void**>(veh, 0x0);
            using Fn = float (*)(void*, float, float);
            float extra = reinterpret_cast<Fn>(vtable[0x1B0 / 8])(
                veh, spawn.z, -1.0f);
            CVector target{spawn.x, spawn.y, spawn.z - 1.0f + extra};
            virtualTeleport(veh, target);
            setHeading(veh, angle, false);
        }
        ext_CameraFade(ext_TheCamera, 1.0f, 1);
        CVector pedPos = entityPos(ped);
        ext_ClearSpaceForMissionEntity(pedPos, ped);
        if (ms_spawnPoint->flags & 0x10) {
            ext_RemoveLoadedShop();
        } else if (ms_spawnPoint->flags & 0x8) {
            ext_LoadShop(cTitle);
            if (pLink)
                flags = static_cast<uint16>(flags | 0x10);
        }
        ext_ManageAllPopulation();
        ext_ScriptsProcess();
        if (ms_spawnPoint->flags & 0x100)
            CEntryExit_WarpGangWithPlayer(this, ped);
        CEntryExit_ProcessStealableObjects(this, ped);

        uint16 spawnFlags = ms_spawnPoint->flags;
        ms_spawnPoint->flags =
            static_cast<uint16>(spawnFlags & ~0x2000);
        if (spawnFlags & 0x8000) {
            // DeleteOne(ms_spawnPoint) inlined (TERAMATI).
            void* pool = ext_poolEntryExits;
            CEntryExit* objects = field<CEntryExit*>(pool, 0x0);
            int8* poolFlags = field<int8*>(pool, 0x8);
            int32 index = static_cast<int32>(ms_spawnPoint - objects);
            if (poolFlags[index] >= 0) {
                ext_QuadTreeDeleteItem(ext_quadTree, ms_spawnPoint);
                poolFlags[index] =
                    static_cast<int8>(poolFlags[index] | 0x80);
                if (field<int32>(pool, 0x14) > index)
                    field<int32>(pool, 0x14) = index;
            }
        }
        void* intelligence = field<void*>(ped, 0x538);
        void* facial = ext_GetTaskSecondary(
            static_cast<uint8*>(intelligence) + 0x8, 3);
        ext_FacialStopAll(facial);
        ext_TidyUpMemory(true, true);
        return true;
    };

    bool normalPath = (flags & 0x0202) == 0 && !inVehicle(ped);
    if (normalPath) {
        ext_AddCollisionNeeded(spawn);
        ext_AddIplsNeeded(spawn);
        if (ms_bWarping) {
            ext_loadingPriority = false;
            ext_AddModelsToRequestList(spawn, 0x20);
            ext_RequestObjectsInDirection(
                spawn, ms_spawnPoint->spawnrot, 0x20);
            ext_SetPathsNeeded(ext_ThePaths, spawn);
        }
        int32 state = ext_exitEnterState;
        if (state == 2) {
            if (ext_CameraGetFading(ext_TheCamera))
                return false;
            ext_exitEnterState = 3;
            return commonTail();
        }
        if (state == 1) {
            void* intelligence = field<void*>(ped, 0x538);
            void* task = field<void*>(intelligence, 0x20);
            bool skipFade = false;
            if (task) {
                void** vtable = field<void**>(task, 0x0);
                using Fn = int32 (*)(void*);
                skipFade = reinterpret_cast<Fn>(vtable[0x28 / 8])(
                               task) == 0x3A4;
            }
            if (!skipFade) {
                ext_CameraSetFadeColour(ext_TheCamera, 0, 0, 0);
                ext_CameraFade(ext_TheCamera, 1.0f, 0);
                ext_exitEnterState = 2;
            }
            showZoneName(this);
            return false;
        }
        if (state != 0)
            return commonTail();
        // State 0: SetAreaCodeForVisibleObjects inlined, then
        // currArea switches to the spawn area (TERAMATI).
        {
            CEntity** buffer = reinterpret_cast<CEntity**>(
                ext_PC_Scratch + 0x400);
            int32 count =
                ext_GetObjectsInFrustum(buffer, 6.0f, nullptr);
            void* playerPed = ext_FindPlayerPed(-1);
            int32 area = ext_currArea;
            ext_numVisibleEntities = 0;
            for (int32 i = 0; i < count; ++i) {
                CEntity* entity = buffer[i];
                if (entity != playerPed &&
                    field<uint8>(entity, 0x4B) ==
                        static_cast<uint8>(area)) {
                    ext_visibleEntityList[ext_numVisibleEntities++] =
                        entity;
                    field<uint8>(entity, 0x4B) = 13;
                }
                if (ext_numVisibleEntities >= 32)
                    break;
            }
            ext_oldAreaCode = area;
        }
        ext_exitEnterState = 1;
        ext_currArea = ms_spawnPoint->areacode;
        // Missing group: no zone name on this path (TERAMATI).
        if (!addLeaderEntryExitEvent(ped))
            return false;
        return false;
    }

    // Flag 0x0202 or in-vehicle path.
    int32 state = ext_exitEnterState;
    if (state == 2) {
        if (ext_CameraGetFading(ext_TheCamera))
            return false;
        ext_exitEnterState = 3;
        return false;
    }
    if (state != 0) {
        ext_currArea = ms_spawnPoint->areacode;
        ext_numVisibleEntities = 0;
        return commonTail();
    }
    ext_CameraSetFadeColour(ext_TheCamera, 0, 0, 0);
    ext_CameraFade(ext_TheCamera, 0.5f, 0);
    ext_exitEnterState = 2;
    addLeaderEntryExitEvent(ped);
    showZoneName(this);
    return false;
}
