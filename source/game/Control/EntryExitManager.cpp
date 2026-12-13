// CEntryExitManager — see EntryExitManager.h. Reimplemented
// from the arm64 disassembly of the locked target
// (0x3C9D1C..0x3CCDB0, Save 0x5815E0, Load 0x5817A4).
// Status: reversed, NOT verified on device.
//
// Quirks kept (TERAMATI): pool capacity 455 hard-coded in Init
// and Save; AddOne returns 0 on a full pool and ignores its 7th
// float; SetEnabled has no occupancy/bounds check and
// SetEntryExitFlagWithIndex dereferences the null entry of a
// free slot; GotoNextEntryExit wraps to index 1, never 0, and
// both Goto*EntryExit cycle forever with no candidate;
// ShutdownForRestart only resets ms_exitEnterState when an
// entry exit was active; Save truncates stack pointers to
// 32 bits when computing indices; every Save field goes through
// malloc+copy+free.

#include "EntryExitManager.h"

#include "../Maths/Matrix.h" // CMatrix (reversed)

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <strings.h>

// ---- external functions (asm labels, original mangling) ----
#define EXT(ret, name, mangled, args) \
    extern ret name args asm(mangled)
EXT(void*, ext_QuadTreeNew, "_ZN13CQuadTreeNodenwEm", (std::size_t));
EXT(void, ext_QuadTreeCtor, "_ZN13CQuadTreeNodeC1ERK5CRecti",
    (void*, const CRect&, int32));
EXT(void, ext_QuadTreeDtor, "_ZN13CQuadTreeNodeD1Ev", (void*));
EXT(void, ext_QuadTreeDelete, "_ZN13CQuadTreeNodedlEPv", (void*));
EXT(void, ext_QuadTreeAddItem, "_ZN13CQuadTreeNode7AddItemEPvRK5CRect",
    (void*, void*, const CRect&));
EXT(void, ext_QuadTreeDeleteItem, "_ZN13CQuadTreeNode10DeleteItemEPv",
    (void*, void*));
EXT(void, ext_QuadTreeGetAllRect,
    "_ZN13CQuadTreeNode14GetAllMatchingERK5CRectR18CPtrListSingleLink",
    (void*, const CRect&, void*&));
EXT(void, ext_QuadTreeGetAllPoint,
    "_ZN13CQuadTreeNode14GetAllMatchingERK9CVector2DR18CPtrListSingleLink",
    (void*, const CVector2D&, void*&));
EXT(void, ext_PtrListFlush, "_ZN18CPtrListSingleLink5FlushEv", (void*&));
EXT(void*, ext_GetPad, "_ZN4CPad6GetPadEi", (int32));
EXT(bool, ext_IsCoop, "_ZN10CGameLogic17IsCoopGameGoingOnEv", ());
EXT(bool, ext_IsSphereVisible, "_ZN7CCamera15IsSphereVisibleERK7CVectorf",
    (void*, const CVector&, float));
EXT(bool, ext_GetIsTimeInRange, "_ZN6CClock16GetIsTimeInRangeEhh",
    (uint8, uint8));
EXT(void, ext_PlaceMarkerCone,
    "_ZN10C3dMarkers15PlaceMarkerConeEyR7CVectorfhhhhtfsh",
    (uint64, CVector&, float, uint8, uint8, uint8, uint8, uint16,
     float, int16, uint8));
EXT(void*, ext_FindPlayerPed, "_Z13FindPlayerPedi", (int32));
EXT(CVector, ext_FindPlayerCoors, "_Z15FindPlayerCoorsi", (int32));
EXT(void, ext_MatrixSetRotateZ, "_ZN7CMatrix10SetRotateZEf",
    (CMatrix*, float));
EXT(void, ext_MatrixDtor, "_ZN7CMatrixD1Ev", (CMatrix*));
EXT(CVector, ext_MatrixMulVec, "_ZmlRK7CMatrixRK7CVector",
    (const CMatrix&, const CVector&));
EXT(void, ext_FindObjectsInRange,
    "_ZN6CWorld18FindObjectsInRangeERK7CVectorfbPssPP7CEntitybbbbb",
    (const CVector&, float, bool, int16*, int16, CEntity**, bool, bool,
     bool, bool, bool));
EXT(int32, ext_GetObjectsInFrustum,
    "_ZN9CRenderer19GetObjectsInFrustumEPP7CEntityfP11RwMatrixTag",
    (CEntity**, float, void*));
EXT(void, ext_SaveData, "_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi",
    (void*, int32));
EXT(void, ext_LoadData, "_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi",
    (void*, int32));
#undef EXT

// ---- external variables (asm labels) ----
#define EXTV(type, name, mangled) extern type name asm(mangled)
EXTV(bool, ext_cutsceneProcessing,
     "_ZN12CCutsceneMgr21ms_cutsceneProcessingE"); // 0xBA8926
EXTV(uint8, ext_TheCamera[0xDB0], "TheCamera");
EXTV(int32, ext_currArea, "_ZN5CGame8currAreaE");
EXTV(CEntryExit*, ext_ms_spawnPoint, "_ZN10CEntryExit13ms_spawnPointE");
EXTV(CEntity*, ext_ms_pDoor, "_ZN10CEntryExit8ms_pDoorE");
EXTV(bool, ext_ms_bWarping, "_ZN10CEntryExit11ms_bWarpingE");
EXTV(uint8, ext_PC_Scratch[], "PC_Scratch");
#undef EXTV

// ---- statics (DWARF entryexits.h:183-199) ----
CQuadTreeNode* CEntryExitManager::mp_QuadTree;
CEntryExit* CEntryExitManager::mp_Active;
CEntryExitPool* CEntryExitManager::mp_poolEntryExits;
CEntity* CEntryExitManager::ms_visibleEntityList[32];
int32 CEntryExitManager::ms_numVisibleEntities;
int32 CEntryExitManager::ms_oldAreaCode;
int32 CEntryExitManager::ms_exitEnterState;
bool CEntryExitManager::ms_bDisabled;
bool CEntryExitManager::ms_bBurglaryHousesEnabled;
CEntryExit* CEntryExitManager::ms_entryExitStack[4];
int32 CEntryExitManager::ms_entryExitStackPosn;

namespace {

constexpr int32 kPoolSize = 455; // 0x1C7, TERAMATI
constexpr uint16 kFlagLink = 0x0004;
constexpr uint16 kFlagRandomHours = 0x0400;
constexpr uint16 kFlagBurglary = 0x1000;
constexpr uint16 kFlagEnabled = 0x4000;
constexpr uint16 kFlagDeleteOnRestart = 0x8000;

// File-static in the original (0x982108, TERAMATI).
CEntryExit* gpEntryExitCycle = nullptr;

template <typename T>
T& field(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + offset);
}

// CPlaceable position (matrix translation or simple transform).
CVector entityPos(const void* entity) {
    void* matrix = field<void*>(const_cast<void*>(entity), 0x18);
    return matrix ? field<CVector>(matrix, 0x30)
                  : field<CVector>(const_cast<void*>(entity), 0x8);
}

bool occupied(int32 index) {
    return CEntryExitManager::mp_poolEntryExits->m_aFlags[index] >= 0;
}

// CPool::GetAt inlined everywhere: null for a free slot, no
// bounds check (TERAMATI).
CEntryExit* getAt(int32 index) {
    CEntryExitPool* pool = CEntryExitManager::mp_poolEntryExits;
    return occupied(index) ? &pool->m_pObjects[index] : nullptr;
}

void freeSlot(int32 index) {
    CEntryExitPool* pool = CEntryExitManager::mp_poolEntryExits;
    pool->m_aFlags[index] =
        static_cast<int8>(pool->m_aFlags[index] | 0x80);
    if (pool->m_nFreeIndex > index)
        pool->m_nFreeIndex = index;
}

// Reverse occupied-slot scan shared by the name/link searches;
// the original inlines it in each body (TERAMATI).
template <typename Fn>
void forEachReverse(Fn&& fn) {
    CEntryExitPool* pool = CEntryExitManager::mp_poolEntryExits;
    for (int32 i = pool->m_nSize - 1; i >= 0; --i) {
        if (!occupied(i))
            continue;
        CEntryExit* ee = &pool->m_pObjects[i];
        if (!ee)
            continue;
        if (fn(ee, i))
            return;
    }
}

bool titleMatches(const CEntryExit* ee, const char* name) {
    return strncasecmp(ee->cTitle, name, 8) == 0;
}

// Link ee to the first (reverse scan) same-title entry whose
// flags are exactly enabled-without-link-bit; the linked entry
// gets open/shut hours 0/24 (TERAMATI). Shared by AddOne,
// LinkEntryExit and PostEntryExitsCreation.
void linkToMatch(CEntryExit* ee) {
    forEachReverse([&](CEntryExit* other, int32 index) {
        if ((other->flags & (kFlagEnabled | kFlagLink)) != kFlagEnabled)
            return false;
        if (!titleMatches(other, ee->cTitle))
            return false;
        CEntryExit* linked = getAt(index);
        ee->pLink = linked;
        if (!linked->pLink)
            linked->pLink = ee;
        linked->openTime = 0;
        linked->shutTime = 24;
        return true;
    });
}

struct PtrNode {
    void* item;
    PtrNode* next;
};

template <typename T>
void saveValue(T value) {
    void* buffer = std::malloc(sizeof(T));
    *static_cast<T*>(buffer) = value;
    ext_SaveData(buffer, static_cast<int32>(sizeof(T)));
    std::free(buffer);
}

} // namespace

// 0x3C9D1C
void CEntryExitManager::Init() {
    CRect rect{-3000.0f, 3000.0f, 3000.0f, -3000.0f};
    void* quadTree = ext_QuadTreeNew(0x40);
    ext_QuadTreeCtor(quadTree, rect, 4);
    mp_QuadTree = static_cast<CQuadTreeNode*>(quadTree);
    ms_exitEnterState = 0;
    ms_bDisabled = false;
    ms_entryExitStackPosn = 0;
    ms_bBurglaryHousesEnabled = false;

    // CPool ctor inlined: raw arrays, no element ctors. The
    // original flag loop reads flags[1] uninitialised, then
    // ORs/ANDs 0x80 into every byte; result is all 0x80.
    CEntryExitPool* pool = static_cast<CEntryExitPool*>(
        ::operator new(sizeof(CEntryExitPool)));
    pool->m_pObjects = static_cast<CEntryExit*>(
        ::operator new[](kPoolSize * sizeof(CEntryExit)));
    pool->m_aFlags =
        static_cast<int8*>(::operator new[](kPoolSize));
    pool->m_nSize = kPoolSize;
    pool->m_nFreeIndex = -1;
    pool->m_bOwnsArrays = true;
    for (int32 i = 0; i < kPoolSize; ++i)
        pool->m_aFlags[i] = static_cast<int8>(0x80);
    pool->m_bDealWithNoMemory = true;
    mp_poolEntryExits = pool;
}

// 0x3C9E38
void CEntryExitManager::Shutdown() {
    CEntryExitPool* pool = mp_poolEntryExits;
    for (int32 i = pool->m_nSize - 1; i >= 0; --i) {
        if (!occupied(i))
            continue;
        CEntryExit* ee = &pool->m_pObjects[i];
        if (ee)
            ext_QuadTreeDeleteItem(mp_QuadTree, ee);
    }
    if (pool) {
        // CPool dtor inlined; arrays only freed when the pool
        // owns them and holds at least one slot (TERAMATI).
        if (pool->m_nSize >= 1) {
            if (pool->m_bOwnsArrays) {
                if (pool->m_pObjects)
                    ::operator delete[](pool->m_pObjects);
                if (pool->m_aFlags)
                    ::operator delete[](pool->m_aFlags);
            }
            pool->m_pObjects = nullptr;
            pool->m_aFlags = nullptr;
        }
        ::operator delete(pool);
    }
    mp_poolEntryExits = nullptr;
    if (mp_QuadTree) {
        ext_QuadTreeDtor(mp_QuadTree);
        ext_QuadTreeDelete(mp_QuadTree);
    }
    mp_QuadTree = nullptr;
    ms_entryExitStackPosn = 0;
}

// 0x3C9F40
void CEntryExitManager::ShutdownForRestart() {
    CEntryExitPool* pool = mp_poolEntryExits;
    for (int32 i = pool->m_nSize - 1; i >= 0; --i) {
        if (!occupied(i))
            continue;
        CEntryExit* ee = &pool->m_pObjects[i];
        if (!ee)
            continue;
        uint16 oldFlags = ee->flags;
        ee->flags = static_cast<uint16>(oldFlags | kFlagEnabled);
        if (oldFlags & kFlagDeleteOnRestart) {
            ext_QuadTreeDeleteItem(mp_QuadTree, ee);
            freeSlot(i);
        }
    }
    ms_bBurglaryHousesEnabled = false;
    for (int32 i = pool->m_nSize - 1; i >= 0; --i) {
        if (!occupied(i))
            continue;
        CEntryExit* ee = &pool->m_pObjects[i];
        if (!ee)
            continue;
        if (ee->flags & kFlagBurglary)
            ee->flags =
                static_cast<uint16>(ee->flags & ~kFlagEnabled);
    }
    if (mp_Active) {
        ResetAreaCodeForVisibleObjects();
        mp_Active = nullptr;
        ms_exitEnterState = 0;
    }
    ms_bDisabled = false;
    ms_entryExitStackPosn = 0;
}

// 0x3CA134
void CEntryExitManager::DeleteOne(int32 index) {
    if (!occupied(index))
        return;
    CEntryExit* ee = &mp_poolEntryExits->m_pObjects[index];
    ext_QuadTreeDeleteItem(mp_QuadTree, ee);
    freeSlot(index);
}

// 0x3CA1B4
void CEntryExitManager::EnableBurglaryHouses(bool enable) {
    ms_bBurglaryHousesEnabled = enable;
    forEachReverse([&](CEntryExit* ee, int32) {
        if (ee->flags & kFlagBurglary) {
            ee->flags = static_cast<uint16>(
                enable ? (ee->flags | kFlagEnabled)
                       : (ee->flags & ~kFlagEnabled));
        }
        return false;
    });
}

// 0x3CA244. Decrements first, so an empty list ends at -1 too;
// a non-empty list also ends at -1 (TERAMATI).
void CEntryExitManager::ResetAreaCodeForVisibleObjects() {
    int32 count = ms_numVisibleEntities;
    ms_numVisibleEntities = count - 1;
    if (count == 0)
        return;
    for (int32 i = count - 1; i >= 0; --i)
        field<uint8>(ms_visibleEntityList[i], 0x4B) =
            static_cast<uint8>(ms_oldAreaCode);
    ms_numVisibleEntities = -1;
}

// 0x3CA290
void CEntryExitManager::Update() {
    bool disabled;
    if (ext_cutsceneProcessing) {
        disabled = true;
    } else if (field<uint16>(ext_GetPad(0), 0x110) != 0) {
        disabled = true;
    } else if (ext_IsCoop()) {
        disabled = true;
    } else {
        disabled = ms_bDisabled;
    }

    if (ms_exitEnterState == 0) {
        // Marker pass over entry exits near the camera.
        CVector camPos = entityPos(ext_TheCamera);
        float frontX = field<float>(ext_TheCamera, 0x980);
        float frontY = field<float>(ext_TheCamera, 0x984);
        float centreX = camPos.x + frontX * 30.0f;
        float centreY = camPos.y + frontY * 30.0f;
        CRect rect{centreX - 30.0f, centreY + 30.0f,
                   centreX + 30.0f, centreY - 30.0f};
        void* list = nullptr;
        ext_QuadTreeGetAllRect(mp_QuadTree, rect, list);
        for (PtrNode* node = static_cast<PtrNode*>(list); node;
             node = node->next) {
            CEntryExit* ee = static_cast<CEntryExit*>(node->item);
            if (!(ee->flags & kFlagEnabled))
                continue;
            // Linked side shows in its own area, unlinked side
            // shows outside it (TERAMATI).
            bool inArea = ext_currArea == ee->areacode;
            if (ee->pLink ? !inArea : inArea)
                continue;
            CVector centre{(ee->rect.left + ee->rect.right) * 0.5f,
                           (ee->rect.top + ee->rect.bottom) * 0.5f,
                           ee->pz};
            if (disabled ||
                !ext_IsSphereVisible(ext_TheCamera, centre, 1.0f))
                continue;
            if (!ext_GetIsTimeInRange(ee->openTime, ee->shutTime))
                continue;
            float dx = centre.x - camPos.x;
            float dy = centre.y - camPos.y;
            if (dx * dx + dy * dy >= 1600.0f)
                continue;
            centre.z += 1.0f;
            ext_PlaceMarkerCone(
                static_cast<uint64>(
                    reinterpret_cast<uintptr_t>(ee)),
                centre, 2.0f, 255, 255, 0, 255, 0x400, 1.0f, 5,
                0);
        }
        ext_PtrListFlush(list);
    }

    void* ped = ext_FindPlayerPed(-1);
    if (mp_Active) {
        if (mp_Active->TransitionFinished(
                static_cast<CPed*>(ped)))
            mp_Active = nullptr;
        return;
    }

    // bInVehicle (CPedFlags bit 8) picks the vehicle position.
    void* posEntity = ped;
    if (field<uint8>(ped, 0x585) & 0x1)
        posEntity = field<void*>(ped, 0x708);
    CVector pos = entityPos(posEntity);
    void* list = nullptr;
    CVector2D pos2D(pos.x, pos.y);
    ext_QuadTreeGetAllPoint(mp_QuadTree, pos2D, list);
    bool stayInState = false;
    for (PtrNode* node = static_cast<PtrNode*>(list); node;
         node = node->next) {
        CEntryExit* ee = static_cast<CEntryExit*>(node->item);
        if (!ee->IsInArea(pos))
            continue;
        if (disabled || !(ee->flags & kFlagEnabled)) {
            stayInState = stayInState ||
                          ((ee->flags & kFlagEnabled) != 0);
            continue;
        }
        if (ee->TransitionStarted(static_cast<CPed*>(ped))) {
            mp_Active = ee;
            ext_PtrListFlush(list);
            return;
        }
        stayInState = true;
    }
    if (!stayInState)
        ms_exitEnterState = (ms_exitEnterState == 3) ? 4 : 0;
    ext_PtrListFlush(list);
}

// 0x3CB434. Every match is updated, no early break.
void CEntryExitManager::SetEnabledByName(const char* name,
                                         bool enable) {
    CEntryExitPool* pool = mp_poolEntryExits;
    for (int32 i = 0; i < pool->m_nSize; ++i) {
        if (!occupied(i))
            continue;
        CEntryExit* ee = &pool->m_pObjects[i];
        if (!titleMatches(ee, name))
            continue;
        ee->flags = static_cast<uint16>(
            enable ? (ee->flags | kFlagEnabled)
                   : (ee->flags & ~kFlagEnabled));
    }
}

// 0x3CB4F8. Flag is truncated to 16 bits (TERAMATI).
void CEntryExitManager::SetEntryExitFlag(const char* name,
                                         uint32 flag, bool set) {
    CEntryExitPool* pool = mp_poolEntryExits;
    for (int32 i = 0; i < pool->m_nSize; ++i) {
        if (!occupied(i))
            continue;
        CEntryExit* ee = &pool->m_pObjects[i];
        if (!titleMatches(ee, name))
            continue;
        ee->flags = static_cast<uint16>(
            set ? (ee->flags | flag) : (ee->flags & ~flag));
    }
}

// 0x3CB5C8
void CEntryExitManager::SetEnabled(int32 index, bool enable) {
    CEntryExit* ee = &mp_poolEntryExits->m_pObjects[index];
    ee->flags = static_cast<uint16>(
        enable ? (ee->flags | kFlagEnabled)
               : (ee->flags & ~kFlagEnabled));
}

// 0x3CB600
void CEntryExitManager::SetEntryExitFlagWithIndex(int32 index,
                                                  uint32 flag,
                                                  bool set) {
    CEntryExit* ee = getAt(index);
    ee->flags = static_cast<uint16>(
        set ? (ee->flags | flag) : (ee->flags & ~flag));
}

// 0x3CB650
int32 CEntryExitManager::AddOne(
    float x, float y, float z, float rot, float rectWidth,
    float rectDepth, float /*ignored*/, float spawnX, float spawnY,
    float spawnZ, float spawnRot, int32 areaCode, int32 flags,
    int32 extraColour, int32 openTime, int32 shutTime,
    int32 numRandomPeds, const char* title) {
    CEntryExitPool* pool = mp_poolEntryExits;
    // CPool allocation inlined: scan from m_nFreeIndex + 1,
    // wrapping once; a full pool returns 0 (TERAMATI).
    int32 index = pool->m_nFreeIndex;
    bool wrapped = false;
    while (true) {
        ++index;
        if (index == pool->m_nSize) {
            index = 0;
            pool->m_nFreeIndex = 0;
            if (wrapped)
                return 0;
            wrapped = true;
        } else {
            pool->m_nFreeIndex = index;
        }
        if (pool->m_aFlags[index] < 0)
            break;
    }
    pool->m_aFlags[index] =
        static_cast<int8>(pool->m_aFlags[index] & 0x7F);
    int8 flagByte = pool->m_aFlags[pool->m_nFreeIndex];
    pool->m_aFlags[pool->m_nFreeIndex] = static_cast<int8>(
        (flagByte & 0x80) | ((flagByte + 1) & 0x7F));
    CEntryExit* ee = &pool->m_pObjects[pool->m_nFreeIndex];
    if (!ee)
        return index;

    int32 open = openTime;
    int32 shut = shutTime;
    if (flags & kFlagBurglary) {
        open = 0;
        shut = 0x18;
    }
    if ((flags & (kFlagBurglary | kFlagRandomHours)) ==
            kFlagRandomHours &&
        (std::rand() & 1)) {
        open = 0;
        shut = 0;
    }
    uint16 storedFlags = static_cast<uint16>(flags);
    if ((flags & kFlagBurglary) && ms_bBurglaryHousesEnabled)
        storedFlags =
            static_cast<uint16>(storedFlags | kFlagEnabled);

    ee->rect.left = x - rectWidth * 0.5f;
    ee->rect.top = y + rectDepth * 0.5f;
    ee->rect.right = x + rectWidth * 0.5f;
    ee->rect.bottom = y - rectDepth * 0.5f;
    ee->pz = z + 1.0f;
    ee->prot = rot * 3.1415927410125732f / 180.0f;
    ee->spawnx = spawnX;
    ee->spawny = spawnY;
    ee->spawnz = spawnZ + 1.0f;
    ee->spawnrot = spawnRot;
    ee->flags = storedFlags;
    ee->areacode = static_cast<uint8>(areaCode);
    ee->extracol = static_cast<uint8>(extraColour);
    ee->openTime = static_cast<uint8>(open);
    ee->shutTime = static_cast<uint8>(shut);
    ee->NumRandomPedsToCreate = static_cast<int8>(numRandomPeds);
    ee->pLink = nullptr;
    if (title) {
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wstringop-truncation"
#endif
        std::strncpy(ee->cTitle, title, 8);
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic pop
#endif
    }
    else
        ee->cTitle[0] = '\0';

    // Quad-tree rect from the two rotated rect corners.
    // Raw storage: the original zeroes the owner fields on the
    // stack and calls ~CMatrix explicitly (TERAMATI).
    alignas(CMatrix) char matrixStorage[sizeof(CMatrix)] = {};
    CMatrix& matrix = *reinterpret_cast<CMatrix*>(matrixStorage);
    ext_MatrixSetRotateZ(&matrix, rot);
    CVector cornerA{-rectWidth * 0.5f, -rectDepth * 0.5f, 0.0f};
    CVector cornerB{rectWidth * 0.5f, rectDepth * 0.5f, 0.0f};
    CVector rotA = ext_MatrixMulVec(matrix, cornerA);
    rotA.x += x;
    rotA.y += y;
    rotA.z = z;
    CVector rotB = ext_MatrixMulVec(matrix, cornerB);
    rotB.x += x;
    rotB.y += y;
    rotB.z = z;
    CRect treeRect{std::fmin(rotA.x, rotB.x),
                   std::fmax(rotA.y, rotB.y),
                   std::fmax(rotA.x, rotB.x),
                   std::fmin(rotA.y, rotB.y)};
    ext_QuadTreeAddItem(mp_QuadTree, ee, treeRect);

    if (ee->flags & kFlagLink)
        linkToMatch(ee);
    int32 result = static_cast<int32>(ee - pool->m_pObjects);
    ext_MatrixDtor(&matrix);
    return result;
}

// 0x3CBA48
void CEntryExitManager::LinkEntryExit(CEntryExit* entryExit) {
    linkToMatch(entryExit);
}

// 0x3CBB44
int32 CEntryExitManager::GetEntryExitIndex(const char* name,
                                           uint16 wantFlags,
                                           uint16 rejectFlags) {
    int32 result = -1;
    forEachReverse([&](CEntryExit* ee, int32 index) {
        if ((ee->flags & wantFlags) != wantFlags)
            return false;
        if ((ee->flags & rejectFlags) != 0)
            return false;
        if (!titleMatches(ee, name))
            return false;
        result = index;
        return true;
    });
    return result;
}

// 0x3CBC14
void CEntryExitManager::PostEntryExitsCreation() {
    forEachReverse([](CEntryExit* ee, int32) {
        if ((ee->flags & kFlagLink) && !ee->pLink)
            linkToMatch(ee);
        return false;
    });
}

// 0x3CBD4C. The dummy entry exit is a function-local static
// whose rect is initialised once to a huge box; its other
// fields persist between calls (TERAMATI).
void CEntryExitManager::GotoEntryExit(CEntryExit* entryExit) {
    static CEntryExit gDummyEE = {
        {},
        {1000000.0f, -1000000.0f, -1000000.0f, 1000000.0f},
        0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
        0, 0, 0, 0, 0, 0, nullptr,
    };
    if (mp_Active)
        return;
    ms_entryExitStackPosn = 0;
    CVector pos = ext_FindPlayerCoors(0);
    ext_ms_bWarping = true;
    ext_ms_spawnPoint = entryExit;
    ext_ms_pDoor = nullptr;
    gDummyEE.spawnx = pos.x;
    gDummyEE.spawny = pos.y;
    gDummyEE.spawnz = pos.z;
    gDummyEE.extracol = 0;
    gDummyEE.areacode = static_cast<uint8>(ext_currArea);
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wstringop-truncation"
#endif
    std::strncpy(gDummyEE.cTitle, entryExit->cTitle, 7);
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic pop
#endif
    gDummyEE.flags = static_cast<uint16>(
        0x4002 | ((entryExit->flags & 0x0008) << 1));
    entryExit->pLink = &gDummyEE;
    gDummyEE.pLink = entryExit;
    mp_Active = &gDummyEE;
}

// 0x3CBE54. First reverse match without the link bit.
void CEntryExitManager::GotoEntryExitVC(const char* name) {
    forEachReverse([&](CEntryExit* ee, int32 index) {
        if (ee->flags & kFlagLink)
            return false;
        if (!titleMatches(ee, name))
            return false;
        GotoEntryExit(getAt(index));
        return true;
    });
}

// 0x3CBF44. Wrap goes to index 1, never 0 (TERAMATI quirk).
void CEntryExitManager::GotoNextEntryExit() {
    CEntryExitPool* pool = mp_poolEntryExits;
    int32 index = gpEntryExitCycle
                      ? static_cast<int32>(gpEntryExitCycle -
                                           pool->m_pObjects)
                      : 0;
    while (true) {
        index = (index + 1 == pool->m_nSize) ? 1 : index + 1;
        if (!occupied(index))
            continue;
        CEntryExit* ee = &pool->m_pObjects[index];
        if (!ee || !(ee->flags & kFlagLink) || !ee->pLink)
            continue;
        GotoEntryExit(ee->pLink);
        gpEntryExitCycle = ee;
        return;
    }
}

// 0x3CBFD8
void CEntryExitManager::GotoPreviousEntryExit() {
    CEntryExitPool* pool = mp_poolEntryExits;
    int32 index = gpEntryExitCycle
                      ? static_cast<int32>(gpEntryExitCycle -
                                           pool->m_pObjects)
                      : 0;
    while (true) {
        if (index == 0)
            index = pool->m_nSize;
        --index;
        if (!occupied(index))
            continue;
        CEntryExit* ee = &pool->m_pObjects[index];
        if (!ee || !(ee->flags & kFlagLink) || !ee->pLink)
            continue;
        GotoEntryExit(ee->pLink);
        gpEntryExitCycle = ee;
        return;
    }
}

// 0x3CC064
bool CEntryExitManager::WeAreInInteriorTransition() {
    return ms_exitEnterState != 0;
}

// 0x3CC07C. No stack bounds check (TERAMATI quirk).
void CEntryExitManager::AddEntryExitToStack(CEntryExit* entryExit) {
    CEntryExit* linked =
        entryExit->pLink ? entryExit->pLink : entryExit;
    if (ms_entryExitStackPosn >= 1 &&
        ms_entryExitStack[ms_entryExitStackPosn - 1] == linked) {
        --ms_entryExitStackPosn;
        return;
    }
    if (linked->areacode == 0) {
        ms_entryExitStackPosn = 0;
        return;
    }
    ms_entryExitStack[ms_entryExitStackPosn++] = entryExit;
}

// 0x3CC0E4
void CEntryExitManager::GetPositionRelativeToOutsideWorld(
    CVector& pos) {
    for (int32 i = ms_entryExitStackPosn - 1; i >= 0; --i) {
        CEntryExit* ee = ms_entryExitStack[i];
        CEntryExit* linked = ee->pLink ? ee->pLink : ee;
        if (linked->areacode == 0)
            continue;
        pos.x += (ee->rect.left + ee->rect.right) * 0.5f;
        pos.y += (ee->rect.top + ee->rect.bottom) * 0.5f;
        pos.z += ee->pz;
        pos.x -= linked->spawnx;
        pos.y -= linked->spawny;
        pos.z -= linked->spawnz;
    }
}

// 0x3CC1E8. Only entities with the door-physics flag bit
// (CPhysical flags bit 5 at +0x64) count (TERAMATI).
CEntity* CEntryExitManager::FindNearestDoor(
    const CEntryExit& entryExit, float range) {
    CVector centre{(entryExit.rect.left + entryExit.rect.right) *
                       0.5f,
                   (entryExit.rect.top + entryExit.rect.bottom) *
                       0.5f,
                   entryExit.pz};
    int16 num = 0;
    CEntity* entities[100];
    ext_FindObjectsInRange(centre, range, false, &num, 100,
                           entities, false, false, false, true,
                           false);
    CEntity* nearest = nullptr;
    float best = range;
    for (int32 i = num - 1; i >= 0; --i) {
        CEntity* entity = entities[i];
        if (!(field<uint8>(entity, 0x64) & 0x20))
            continue;
        CVector pos = entityPos(entity);
        float dx = centre.x - pos.x;
        float dy = centre.y - pos.y;
        float dz = centre.z - pos.z;
        float dist = std::sqrt(dx * dx + dy * dy + dz * dz);
        float oldBest = best;
        best = std::fmin(dist, best);
        if (dist < oldBest)
            nearest = entity;
    }
    return nearest;
}

// 0x3CC3AC
void CEntryExitManager::SetAreaCodeForVisibleObjects() {
    CEntity** buffer =
        reinterpret_cast<CEntity**>(ext_PC_Scratch + 0x400);
    int32 count = ext_GetObjectsInFrustum(buffer, 6.0f, nullptr);
    void* ped = ext_FindPlayerPed(-1);
    int32 area = ext_currArea;
    ms_numVisibleEntities = 0;
    for (int32 i = 0; i < count; ++i) {
        CEntity* entity = buffer[i];
        if (entity != ped &&
            field<uint8>(entity, 0x4B) ==
                static_cast<uint8>(area)) {
            ms_visibleEntityList[ms_numVisibleEntities++] = entity;
            field<uint8>(entity, 0x4B) = 13;
        }
        if (ms_numVisibleEntities >= 32)
            break;
    }
    ms_oldAreaCode = area;
}

// 0x3CCDB0
int32 CEntryExitManager::FindNearestEntryExit(const CVector2D& pos,
                                              float range,
                                              int32 areaCode) {
    CRect rect{pos.x - range, pos.y + range, pos.x + range,
               pos.y - range};
    void* list = nullptr;
    ext_QuadTreeGetAllRect(mp_QuadTree, rect, list);
    CEntryExit* nearest = nullptr;
    float best = range + range;
    for (PtrNode* node = static_cast<PtrNode*>(list); node;
         node = node->next) {
        CEntryExit* ee = static_cast<CEntryExit*>(node->item);
        uint8 area = ee->pLink ? ee->pLink->areacode : ee->areacode;
        if (area == areaCode)
            continue;
        float dx = pos.x - (ee->rect.left + ee->rect.right) * 0.5f;
        float dy = pos.y - (ee->rect.top + ee->rect.bottom) * 0.5f;
        float dist = std::sqrt(dx * dx + dy * dy);
        float oldBest = best;
        best = std::fmin(dist, best);
        if (dist < oldBest)
            nearest = ee;
    }
    int32 result = nearest ? static_cast<int32>(
                                 nearest - mp_poolEntryExits->m_pObjects)
                           : -1;
    ext_PtrListFlush(list);
    return result;
}

// 0x5815E0
bool CEntryExitManager::Save() {
    saveValue<int32>(ms_entryExitStackPosn);
    for (int32 i = 0; i < ms_entryExitStackPosn; ++i) {
        // Pointer truncated to 32 bits before the subtraction
        // (TERAMATI quirk).
        uint32 diff = static_cast<uint32>(reinterpret_cast<uintptr_t>(
                          ms_entryExitStack[i])) -
                      static_cast<uint32>(reinterpret_cast<uintptr_t>(
                          mp_poolEntryExits->m_pObjects));
        saveValue<uint16>(static_cast<uint16>(diff >> 6));
    }
    for (int32 i = 0; i < kPoolSize; ++i) {
        if (!occupied(i))
            continue;
        CEntryExit* ee = &mp_poolEntryExits->m_pObjects[i];
        if (!ee)
            continue;
        uint16 linkIndex = 0xFFFF;
        if (ee->pLink) {
            int64 diff = ee->pLink - mp_poolEntryExits->m_pObjects;
            if (diff >= 0 && diff < mp_poolEntryExits->m_nSize &&
                occupied(static_cast<int32>(diff)))
                linkIndex = static_cast<uint16>(diff);
        }
        saveValue<uint16>(static_cast<uint16>(i));
        saveValue<uint16>(ee->flags);
        saveValue<uint16>(linkIndex);
    }
    saveValue<uint16>(0xFFFF);
    return true;
}

// 0x5817A4
bool CEntryExitManager::Load() {
    ext_LoadData(&ms_entryExitStackPosn, 4);
    uint16 next = 0;
    ext_LoadData(&next, 2);
    for (int32 i = 0; i < ms_entryExitStackPosn; ++i) {
        ms_entryExitStack[i] =
            getAt(static_cast<int16>(next));
        ext_LoadData(&next, 2);
    }
    while (next != 0xFFFF) {
        CEntryExit* ee = getAt(static_cast<int16>(next));
        uint16 flags = 0;
        int16 linkIndex = 0;
        ext_LoadData(&flags, 2);
        ext_LoadData(&linkIndex, 2);
        if (ee) {
            ee->flags = flags;
            ee->pLink = (linkIndex == -1) ? nullptr
                                          : getAt(linkIndex);
        }
        ext_LoadData(&next, 2);
    }
    return true;
}
