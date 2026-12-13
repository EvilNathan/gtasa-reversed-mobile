// CColStore + CTempColModels + CCollisionPlugin reimplemented from
// the arm64 disassembly of the locked target build (see ColStore.h).
// Addresses in comments are the original function starts.
#include "ColStore.h"

#include <cstring>
#include <new>
#include <strings.h>

// External dependencies, not yet reversed in this repo; declared here
// only so these classes link, with the original mangled name and
// address. Move to their own headers when those classes are reversed.
class CPed;
class CVehicle;
CPed* FindPlayerPed(int32 player);                    // 0x4EFAE0
CVehicle* FindPlayerVehicle(int32 player, bool arg2);  // 0x4EFDEC

extern CBaseModelInfo* g_modelInfoPtrs[]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");  // 0xB666E0
extern bool g_disableStreaming
    asm("_ZN10CStreaming19ms_disableStreamingE");  // 0x8F2180
// CStreamingInfo array, stride 0x14; only byte 0 (load state,
// INFERENSI) and the byte 10 before each entry (RemoveAllCollision,
// field name BELUM TERBUKTI) are read here.
extern uint8 g_aInfoForModel[]
    asm("_ZN10CStreaming16ms_aInfoForModelE");  // 0x8F2184
extern int32 g_currArea asm("_ZN5CGame8currAreaE");  // 0xBC2418

void CStreaming_RequestModel(int32 model, int32 flags)
    asm("_ZN10CStreaming12RequestModelEii");  // 0x3949E0
void CStreaming_RemoveModel(int32 model)
    asm("_ZN10CStreaming11RemoveModelEi");  // 0x391FF0
void CStreaming_LoadAllRequestedModels(bool arg)
    asm("_ZN10CStreaming22LoadAllRequestedModelsEb");  // 0x396B28

void CFileLoader_LoadCollisionFile(const char* name, uint8 slot)
    asm("_ZN11CFileLoader17LoadCollisionFileEPKch");  // 0x5522DC
bool CFileLoader_LoadCollisionFile(uint8* buffer, uint32 size, uint8 slot)
    asm("_ZN11CFileLoader17LoadCollisionFileEPhjh");  // 0x4D0840
bool CFileLoader_LoadCollisionFileFirstTime(uint8* buffer, uint32 size,
                                            uint8 slot)
    asm("_ZN11CFileLoader26LoadCollisionFileFirstTimeEPhjh");  // 0x5570C0
void CFileLoader_LoadCollisionModel(uint8* buffer, CColModel& model,
                                    const char* name)
    asm("_ZN11CFileLoader18LoadCollisionModelEPhR9CColModelPKc");  // 0x4D0AA0
void CFileLoader_LoadCollisionModelVer2(uint8* buffer, uint32 size,
                                        CColModel& model, const char* name)
    asm("_ZN11CFileLoader22LoadCollisionModelVer2EPhjR9CColModelPKc");  // 0x4D0E74
void CFileLoader_LoadCollisionModelVer3(uint8* buffer, uint32 size,
                                        CColModel& model, const char* name)
    asm("_ZN11CFileLoader22LoadCollisionModelVer3EPhjR9CColModelPKc");  // 0x4D1294

bool CColAccel_isCacheLoading()
    asm("_ZN9CColAccel14isCacheLoadingEv");  // 0x55151C
void CColAccel_cacheLoadCol() asm("_ZN9CColAccel12cacheLoadColEv");  // 0x551760
void CColAccel_addColDef(ColDef def)
    asm("_ZN9CColAccel9addColDefE6ColDef");  // 0x551860
void CColAccel_getColDef(ColDef& def)
    asm("_ZN9CColAccel9getColDefER6ColDef");  // 0x5518B8

void CMemoryMgr_LockScratchPad()
    asm("_ZN10CMemoryMgr14LockScratchPadEv");  // 0x6F7C48
void CMemoryMgr_ReleaseScratchPad()
    asm("_ZN10CMemoryMgr17ReleaseScratchPadEv");  // 0x6F7C4C
extern uint8 PC_Scratch[] asm("PC_Scratch");  // 0xD2D638
uint32 RwStreamRead(RwStream* stream, void* buffer, uint32 size);  // 0x28091C

int32 RpClumpRegisterPlugin(
    int32 size, uint32 pluginId, void* (*ctor)(void*, int32, int32),
    void* (*dtor)(void*, int32, int32),
    void* (*copy)(void*, const void*, int32, int32));  // 0x2BC0F0
int32 RpClumpRegisterPluginStream(
    uint32 pluginId,
    RwStream* (*read)(RwStream*, int32, void*, int32, int32),
    RwStream* (*write)(RwStream*, int32, const void*, int32, int32),
    int32 (*getSize)(const void*, int32, int32));  // 0x2BC198

extern uint8 TheCamera[] asm("TheCamera");  // 0xBBA8D0
int32 CCamera_GetScreenFadeStatus(void* camera)
    asm("_ZN7CCamera19GetScreenFadeStatusEv");  // 0x4B9D58
extern uint8 FrontEndMenuManager[] asm("FrontEndMenuManager");  // 0xC1DE40
void CMenuManager_MessageScreen(void* manager, char* text, bool arg2,
                                bool arg3)
    asm("_ZN12CMenuManager13MessageScreenEPcbb");  // 0x5163D8
void CTimer_Suspend() asm("_ZN6CTimer7SuspendEv");  // 0x5047A4
void CTimer_Resume() asm("_ZN6CTimer6ResumeEv");    // 0x5047F4

// CTheScripts::MissionCleanUp entries (stride 8, 75 of them in
// LoadCollision; type 1 = vehicle, 2 = ped, INFERENSI from the pool
// each branch resolves the handle against).
struct MissionCleanUpEntry {
    uint8 type;    // 0x00
    uint8 pad[3];
    int32 handle;  // 0x04
};
extern MissionCleanUpEntry g_missionCleanUp[]
    asm("_ZN11CTheScripts14MissionCleanUpE");  // 0x9F5C70

// CPool<CPed>/CPool<CVehicle> heads; only objects/byteMap are read
// by the inlined GetAtHandle in LoadCollision (TERAMATI).
struct CEntityPool {
    uint8* m_pObjects;  // 0x00
    int8* m_byteMap;    // 0x08
};
extern CEntityPool* g_pPedPool asm("_ZN6CPools11ms_pPedPoolE");  // 0xBC3BB8
extern CEntityPool* g_pVehiclePool
    asm("_ZN6CPools15ms_pVehiclePoolE");  // 0xBC3BC0

namespace {

// File-local statics from ColStore.cpp.
int32 entityAreaCode = 0;       // 0x9760BC
CVector gCollisionPosn;         // 0x9760AC
bool gCheckCollisionPosn = false;  // 0x9760B8
CClumpModelInfo* gpCollisionModelInfo = nullptr;  // 0x976088

// Inlined CPool<ColDef> operations (TERAMATI at every call site).
ColDef* GetAt(int32 slot) {
    return CColStore::ms_pColPool->m_byteMap[slot] < 0
               ? nullptr
               : &CColStore::ms_pColPool->m_pObjects[slot];
}

int32 GetIndex(const ColDef* def) {
    return static_cast<int32>(
        (reinterpret_cast<std::uintptr_t>(def) -
         reinterpret_cast<std::uintptr_t>(
             CColStore::ms_pColPool->m_pObjects)) /
        sizeof(ColDef));
}

// CPool::New: scan from m_nFirstFree, wrapping once; the generation
// counter in the low 7 bits is incremented on allocation.
ColDef* PoolNew() {
    CColPool* pool = CColStore::ms_pColPool;
    bool wrapped = false;
    int32 index;
    for (;;) {
        index = pool->m_nFirstFree + 1;
        pool->m_nFirstFree = index;
        if (index == pool->m_nSize) {
            pool->m_nFirstFree = 0;
            if (wrapped)
                return nullptr;
            wrapped = true;
            index = 0;
        }
        if (pool->m_byteMap[index] < 0)
            break;
    }
    pool->m_byteMap[index] &= 0x7F;
    uint8 generation = static_cast<uint8>(pool->m_byteMap[pool->m_nFirstFree]);
    pool->m_byteMap[pool->m_nFirstFree] = static_cast<int8>(
        (generation & 0x80) | ((generation + 1) & 0x7F));
    return &pool->m_pObjects[pool->m_nFirstFree];
}

// CPool::Delete. A null def (free slot) produces a negative index
// and writes before the byte map, as in the original (TERAMATI
// 0x3A5638); callers do not guard against it.
void PoolDelete(ColDef* def) {
    CColPool* pool = CColStore::ms_pColPool;
    int32 index = GetIndex(def);
    pool->m_byteMap[index] |= static_cast<int8>(0x80);
    if (pool->m_nFirstFree > index)
        pool->m_nFirstFree = index;
}

// Shared tail of RemoveCol / RemoveColSlot: unload every model in
// [firstModel, lastModel] whose col model belongs to this slot.
void RemoveColModels(ColDef* def, int32 slot) {
    def->loaded = false;
    if (def->firstModel > def->lastModel)
        return;
    for (int32 model = def->firstModel;; ++model) {
        CBaseModelInfo* info = g_modelInfoPtrs[model];
        if (info && info->m_pColModel && (info->m_flags & 0x80) &&
            info->m_pColModel->m_level == slot)
            info->m_pColModel->RemoveCollisionVolumes();
        if (model >= static_cast<uint16>(def->lastModel))
            break;
    }
}

bool PointInBox(const CVector2D& point, const CRect& bb) {
    // Written with negated comparisons so NaN passes, like the
    // original's b.lt/b.gt branches (TERAMATI).
    return !(point.x < bb.left) && !(point.x > bb.right) &&
           !(point.y < bb.bottom) && !(point.y > bb.top);
}

// Bounding box shrunk by 110 units on every side (RequestCollision,
// HasCollisionLoaded, EnsureCollisionIsInMemory).
bool PointInShrunkBox(const CVector& posn, const CRect& bb) {
    return !(posn.x < bb.left + 110.0f) && !(posn.x > bb.right - 110.0f) &&
           !(posn.y < bb.bottom + 110.0f) && !(posn.y > bb.top - 110.0f);
}

uint8 EntityArea(const void* entity) {
    return static_cast<const uint8*>(entity)[0x4B];
}

}  // namespace

CColPool* CColStore::ms_pColPool = nullptr;
CQuadTreeNode* CColStore::ms_pQuadTree = nullptr;
bool CColStore::m_onlyBB = false;

// 0x3A50C8. m_onlyBB is not reset here (TERAMATI).
void CColStore::Initialise() {
    CRect rect{-3000.0f, 3000.0f, 3000.0f, -3000.0f};
    gCheckCollisionPosn = false;
    if (!ms_pColPool) {
        // Inlined CPool<ColDef>(255): raw allocations, every slot
        // free with generation 0, ownsAllocations set.
        CColPool* pool = static_cast<CColPool*>(::operator new(0x20));
        pool->m_pObjects =
            static_cast<ColDef*>(::operator new[](255 * sizeof(ColDef)));
        pool->m_byteMap = static_cast<int8*>(::operator new[](255));
        pool->m_nSize = 255;
        pool->m_nFirstFree = 0;
        pool->m_bOwnsAllocations = true;
        std::memset(pool->m_byteMap, 0x80, 255);
        ms_pColPool = pool;
    }
    AddColSlot("generic");
    ms_pQuadTree = new CQuadTreeNode(rect, 3);
}

// 0x3A51C4. The name is only inspected, never stored (TERAMATI: no
// store to ColDef::name anywhere in the body).
int32 CColStore::AddColSlot(const char* name) {
    ColDef* def = PoolNew();
    def->bb = CRect{1000000.0f, -1000000.0f, -1000000.0f, 1000000.0f};
    def->loaded = false;
    def->required = false;
    def->inMemoryAlways = false;
    def->interior = false;
    def->firstModel = 32767;
    def->lastModel = -32768;
    def->refCount = 0;

    if (!strcasecmp(name, "procobj") || !strcasecmp(name, "proc_int") ||
        !strcasecmp(name, "proc_int2"))
        def->inMemoryAlways = true;

    static const struct {
        const char* prefix;
        std::size_t length;  // 0 = whole-name compare
    } kInteriorNames[] = {
        {"int_la", 6},   {"int_sf", 6},   {"int_veg", 7},
        {"int_cont", 8}, {"gen_int1", 8}, {"gen_int2", 8},
        {"gen_int3", 8}, {"gen_int4", 8}, {"gen_int5", 8},
        {"gen_intb", 8}, {"savehous", 8}, {"props", 0},
        {"props2", 0},   {"levelmap", 8}, {"stadint", 7},
    };
    for (const auto& entry : kInteriorNames) {
        bool match = entry.length
                         ? !strncasecmp(name, entry.prefix, entry.length)
                         : !strcasecmp(name, entry.prefix);
        if (match) {
            def->interior = true;
            break;
        }
    }
    return GetIndex(def);
}

// 0x3A544C
void CColStore::Shutdown() {
    for (int32 i = 0; i < 255; ++i) {
        if (ms_pColPool->m_byteMap[i] >= 0 && GetAt(i))
            RemoveColSlot(i);
    }
    if (CColPool* pool = ms_pColPool) {
        // Inlined CPool destructor.
        if (pool->m_nSize >= 1) {
            if (pool->m_bOwnsAllocations) {
                if (pool->m_pObjects)
                    ::operator delete[](pool->m_pObjects);
                if (pool->m_byteMap)
                    ::operator delete[](pool->m_byteMap);
            }
            pool->m_pObjects = nullptr;
            pool->m_byteMap = nullptr;
            pool->m_nSize = 0;
            pool->m_nFirstFree = 0;
        }
        ::operator delete(pool);
    }
    ms_pColPool = nullptr;
    if (ms_pQuadTree) {
        ms_pQuadTree->~CQuadTreeNode();
        CQuadTreeNode::operator delete(ms_pQuadTree);
    }
    ms_pQuadTree = nullptr;
}

// 0x3A552C
void CColStore::RemoveColSlot(int32 slot) {
    if (ms_pColPool->m_pObjects[slot].loaded)
        RemoveColModels(GetAt(slot), slot);
    ms_pQuadTree->DeleteItem(GetAt(slot));
    PoolDelete(GetAt(slot));
}

// 0x3A5688
void CColStore::RemoveCol(int32 slot) {
    RemoveColModels(GetAt(slot), slot);
}

// 0x3A5734: stub in this build, always -1 (TERAMATI).
int32 CColStore::FindColSlot(const char* /*name*/) {
    return -1;
}

// 0x3A573C
void CColStore::LoadCol(int32 slot, const char* name) {
    ColDef* def = GetAt(slot);
    CFileLoader_LoadCollisionFile(name, static_cast<uint8>(slot));
    def->loaded = true;
}

// 0x3A579C. First load (no models included yet) goes through the
// FirstTime variant; loaded is only set on success.
bool CColStore::LoadCol(int32 slot, uint8* buffer, int32 size) {
    ColDef* def = GetAt(slot);
    bool ok = def->firstModel > def->lastModel
                  ? CFileLoader_LoadCollisionFileFirstTime(
                        buffer, static_cast<uint32>(size),
                        static_cast<uint8>(slot))
                  : CFileLoader_LoadCollisionFile(
                        buffer, static_cast<uint32>(size),
                        static_cast<uint8>(slot));
    if (!ok)
        return false;
    def->loaded = true;
    return true;
}

// 0x3A5824 / 0x3A5850: direct slot access, no validity check,
// refCount wraps as uint16 (TERAMATI).
void CColStore::AddRef(int32 slot) {
    ColDef& def = ms_pColPool->m_pObjects[slot];
    def.refCount = static_cast<int16>(static_cast<uint16>(def.refCount) + 1);
}

void CColStore::RemoveRef(int32 slot) {
    ColDef& def = ms_pColPool->m_pObjects[slot];
    def.refCount = static_cast<int16>(static_cast<uint16>(def.refCount) - 1);
}

// 0x3A587C: a free slot returns a reference to address 0 (TERAMATI).
CRect& CColStore::GetBoundingBox(int32 slot) {
    return GetAt(slot)->bb;
}

// 0x3A58B0
void CColStore::IncludeModelIndex(int32 slot, int32 modelIndex) {
    ColDef* def = GetAt(slot);
    if (def->firstModel > modelIndex)
        def->firstModel = static_cast<int16>(modelIndex);
    if (def->lastModel < modelIndex)
        def->lastModel = static_cast<int16>(modelIndex);
}

// 0x3A5904
void CColStore::AddCollisionNeededAtPosn(const CVector& posn) {
    gCheckCollisionPosn = true;
    gCollisionPosn = posn;
}

// 0x3A592C. Outside an interior (entityAreaCode == 0) interior
// slots are skipped; inside, every slot is considered (TERAMATI
// asymmetry vs the ReducedBB callback).
void SetIfCollisionIsRequired(const CVector2D& point, void* data) {
    ColDef* def = static_cast<ColDef*>(data);
    if (entityAreaCode == 0 && def->interior)
        return;
    if (PointInBox(point, def->bb))
        def->required = true;
}

// 0x3A5988
void SetIfInteriorCollisionIsRequired(const CVector2D& point, void* data) {
    ColDef* def = static_cast<ColDef*>(data);
    if (!def->interior)
        return;
    if (PointInBox(point, def->bb))
        def->required = true;
}

// 0x3A59D4: box shrunk by 80 units; required only when the slot's
// interior flag matches being inside an interior (TERAMATI).
void SetIfCollisionIsRequiredReducedBB(const CVector2D& point, void* data) {
    ColDef* def = static_cast<ColDef*>(data);
    CRect shrunk{def->bb.left + 80.0f, def->bb.top - 80.0f,
                 def->bb.right - 80.0f, def->bb.bottom + 80.0f};
    if (!PointInBox(point, shrunk))
        return;
    if ((entityAreaCode != 0) == def->interior)
        def->required = true;
}

// 0x3A5A54. area -1 resolves to the player ped's area (or currArea
// without a ped). Same-area queries use the full box, cross-area
// queries the reduced box.
void CColStore::SetCollisionRequired(const CVector& posn, int32 area) {
    if (area == -1) {
        CPed* ped = FindPlayerPed(-1);
        area = ped ? EntityArea(ped) : g_currArea;
    }
    entityAreaCode = area;
    CVector2D point(posn.x, posn.y);
    ms_pQuadTree->ForAllMatching(
        point, area == g_currArea ? SetIfCollisionIsRequired
                                  : SetIfCollisionIsRequiredReducedBB);
}

// 0x3A5AFC. arg2 suppresses both the vehicle look-ahead and the
// clearing of gCheckCollisionPosn at the end (TERAMATI).
void CColStore::LoadCollision(CVector posn, bool arg2) {
    if (g_disableStreaming)
        return;
    float x = posn.x;
    float y = posn.y;
    if (FindPlayerPed(-1) && !arg2) {
        if (CVehicle* vehicle = FindPlayerVehicle(-1, false)) {
            const float* velocity =
                reinterpret_cast<const float*>(
                    static_cast<const uint8*>(static_cast<const void*>(vehicle)) +
                    0x68);
            x += velocity[0] * 20.0f;
            y += velocity[1] * 20.0f;
        }
    }
    SetCollisionRequired(CVector(x, y, posn.z), -1);
    if (gCheckCollisionPosn)
        SetCollisionRequired(gCollisionPosn, g_currArea);

    // Mission-cleanup entities also pull in collision around
    // themselves, with the reduced box.
    for (int32 i = 0; i < 75; ++i) {
        const MissionCleanUpEntry& entry = g_missionCleanUp[i];
        const uint8* entity = nullptr;
        if (entry.type == 2) {  // ped
            if (entry.handle >= 0) {
                int32 index = entry.handle >> 8;
                if (static_cast<uint8>(g_pPedPool->m_byteMap[index]) ==
                    static_cast<uint8>(entry.handle))
                    entity = g_pPedPool->m_pObjects + index * 0x9C8;
            }
            if (entity &&
                (*reinterpret_cast<const int32*>(entity + 0x54C) & ~1) ==
                    0x36)
                continue;
        } else if (entry.type == 1) {  // vehicle
            if (entry.handle >= 0) {
                int32 index = entry.handle >> 8;
                if (static_cast<uint8>(g_pVehiclePool->m_byteMap[index]) ==
                    static_cast<uint8>(entry.handle))
                    entity = g_pVehiclePool->m_pObjects + index * 0xC68;
            }
            if (entity && (entity[0x5A] & 0xF8) == 0x28)
                continue;
        } else {
            continue;
        }
        if (!entity || (entity[0x65] & 0x60))
            continue;
        entityAreaCode = entity[0x4B];
        const uint8* matrix = *reinterpret_cast<const uint8* const*>(
            entity + 0x18);
        const CVector2D& point = *reinterpret_cast<const CVector2D*>(
            matrix ? matrix + 0x30 : entity + 8);
        ms_pQuadTree->ForAllMatching(point,
                                     SetIfCollisionIsRequiredReducedBB);
    }

    for (int32 i = 1; i < 255; ++i) {
        ColDef* def = GetAt(i);
        if (!def)
            continue;
        if (!def->required && !def->inMemoryAlways && def->refCount < 1) {
            if (def->loaded)
                CStreaming_RemoveModel(i + 25000);
            continue;
        }
        if (!def->loaded)
            CStreaming_RequestModel(i + 25000, 0x18);
        def->required = false;
    }
    if (!arg2)
        gCheckCollisionPosn = false;
}

// 0x3A5EA4
void CColStore::EnsureCollisionIsInMemory(const CVector& posn) {
    if (g_disableStreaming)
        return;
    // FindPlayerPed is called twice in the original (TERAMATI).
    if (FindPlayerPed(-1)) {
        CPed* ped = FindPlayerPed(-1);
        if (g_currArea != EntityArea(ped))
            return;
    }
    SetCollisionRequired(posn, -1);
    for (int32 i = 1; i < 255; ++i) {
        ColDef* def = GetAt(i);
        if (!def || !def->required)
            continue;
        if (PointInShrunkBox(posn, def->bb) &&
            g_aInfoForModel[(i + 25000) * 0x14] != 1) {
            CStreaming_RequestModel(i + 25000, 0x18);
            if (CCamera_GetScreenFadeStatus(TheCamera) == 0) {
                char loadCol[] = "LOADCOL";
                CMenuManager_MessageScreen(FrontEndMenuManager, loadCol,
                                           false, false);
            }
            CTimer_Suspend();
            CStreaming_LoadAllRequestedModels(true);
            CTimer_Resume();
        }
        def->required = false;
    }
}

// 0x3A60E0
void CColStore::RequestCollision(const CVector& posn, int32 area) {
    SetCollisionRequired(posn, area);
    for (int32 i = 1; i < 255; ++i) {
        ColDef* def = GetAt(i);
        if (!def || !def->required)
            continue;
        if (PointInShrunkBox(posn, def->bb))
            CStreaming_RequestModel(i + 25000, 0x18);
        def->required = false;
    }
}

// 0x3A625C. Only slots 1..253 are scanned (TERAMATI: the loop
// bound is 0xFE, unlike the other functions). On the first required
// but unloaded slot, required is cleared for it and every later
// slot before returning false.
bool CColStore::HasCollisionLoaded(const CVector& posn, int32 area) {
    SetCollisionRequired(posn, area);
    for (int32 i = 1; i < 254; ++i) {
        ColDef* def = GetAt(i);
        if (!def || !def->required)
            continue;
        def->required = false;
        if (PointInShrunkBox(posn, def->bb) && !def->loaded) {
            for (int32 j = i + 1; j < 255; ++j) {
                if (ColDef* later = GetAt(j))
                    later->required = false;
            }
            return false;
        }
    }
    return true;
}

// 0x3A6408. The streaming-info byte tested is 10 bytes before the
// model's entry (TERAMATI offset; which field that is remains
// BELUM TERBUKTI).
void CColStore::RemoveAllCollision() {
    for (int32 i = 1; i < 255; ++i) {
        if (GetAt(i) && !(g_aInfoForModel[(i + 25000) * 0x14 - 10] & 6))
            CStreaming_RemoveModel(i + 25000);
    }
}

namespace {
void LoadAllSlots() {
    for (int32 i = 1; i < 255; ++i) {
        if (!GetAt(i))
            continue;
        CStreaming_RequestModel(i + 25000, 0x10);
        CStreaming_LoadAllRequestedModels(true);
        CStreaming_RemoveModel(i + 25000);
    }
}
}  // namespace

// 0x3A6480
void CColStore::LoadAllBoundingBoxes() {
    if (CColAccel_isCacheLoading()) {
        CColAccel_cacheLoadCol();
        return;
    }
    LoadAllSlots();
}

// 0x3A6504: identical loop to LoadAllBoundingBoxes without the
// cache check (TERAMATI); m_onlyBB is left to the caller.
void CColStore::LoadAllCollision() {
    LoadAllSlots();
}

// 0x3A6570. Without the cache, every bounding box grows by 120
// units per side before the slot joins the quad tree.
void CColStore::BoundingBoxesPostProcess() {
    for (int32 i = 1; i < 255; ++i) {
        ColDef* def = GetAt(i);
        if (!def)
            continue;
        if (CColAccel_isCacheLoading()) {
            CColAccel_getColDef(*def);
        } else {
            def->bb.left -= 120.0f;
            def->bb.top += 120.0f;
            def->bb.right += 120.0f;
            def->bb.bottom -= 120.0f;
            CColAccel_addColDef(*def);
        }
        ms_pQuadTree->AddItem(def, def->bb);
    }
}

CColModel CTempColModels::ms_colModelBBox;
CColModel CTempColModels::ms_colModelCutObj[20];
CColModel CTempColModels::ms_colModelPed1;
CColModel CTempColModels::ms_colModelPed2;
CColModel CTempColModels::ms_colModelDoor1;
CColModel CTempColModels::ms_colModelBumper1;
CColModel CTempColModels::ms_colModelPanel1;
CColModel CTempColModels::ms_colModelBonnet1;
CColModel CTempColModels::ms_colModelBoot1;
CColModel CTempColModels::ms_colModelWheel1;
CColModel CTempColModels::ms_colModelBodyPart1;
CColModel CTempColModels::ms_colModelBodyPart2;
CColModel CTempColModels::ms_colModelWeapon;

namespace {

struct TempSphere {
    float radius;
    CVector centre;
    uint8 surface;
    uint8 piece;
};

// One AllocateData model: spheres (lighting always 0xFF, TERAMATI),
// optional ped lines, bounding sphere/box, level 0. The ped models
// allocate 2 lines, fill them, then zero m_nNoOfLines (TERAMATI
// quirk, both ped models).
void InitTempModel(CColModel& model, const TempSphere* spheres,
                   int32 sphereCount, bool pedLines, float boundRadius,
                   const CVector& boundCentre, const CVector& boxMin,
                   const CVector& boxMax) {
    model.AllocateData(sphereCount, 0, pedLines ? 2 : 0, 0, 0, false);
    CCollisionData* data = model.GetCollisionData();
    for (int32 i = 0; i < sphereCount; ++i)
        data->m_pSphereArray[i].Set(spheres[i].radius, spheres[i].centre,
                                    spheres[i].surface, spheres[i].piece,
                                    0xFF);
    if (pedLines) {
        data->m_pLineArray[0].Set(CVector(0, 0, 0), CVector(0, 0, -1));
        data->m_pLineArray[1].Set(CVector(0, 0, 0), CVector(0, 0, 1));
        data->m_nNoOfLines = 0;
    }
    model.m_sphereBound.Set(boundRadius, boundCentre);
    model.m_boxBound.Set(boxMin, boxMax);
    model.m_level = 0;
}

}  // namespace

// 0x55C464 (Core/Init_overlay.cpp). All constants TERAMATI from the
// disassembly. Only CutObj[0..4] are initialised; the weapon model
// gets just its box and bounding-sphere radius via direct stores
// (centre, level and data untouched).
void CTempColModels::Initialise() {
    auto initBBox = [](CColModel& model) {
        model.m_sphereBound.Set(2.0f, CVector(0, 0, 0));
        model.m_boxBound.Set(CVector(-2, -2, -2), CVector(2, 2, 2));
        model.m_level = 0;
    };
    initBBox(ms_colModelBBox);
    for (int32 i = 0; i < 5; ++i)
        initBBox(ms_colModelCutObj[i]);

    static const TempSphere kPed1[] = {
        {0.35f, {0, 0, -0.2f}, 0x3E, 0},
        {0.35f, {0, 0, 0.2f}, 0x3E, 1},
        {0.35f, {0, 0, 0.6f}, 0x3E, 2},
    };
    InitTempModel(ms_colModelPed1, kPed1, 3, true, 1.0f, CVector(0, 0, 0),
                  CVector(-0.35f, -0.35f, -1), CVector(0.35f, 0.35f, 0.95f));

    static const TempSphere kPed2[] = {
        {0.35f, {0, 0, -0.2f}, 0x3E, 0},
        {0.35f, {0, 0, 0.2f}, 0x3E, 1},
        {0.35f, {0, 0, 0.6f}, 0x3E, 2},
        {0.13f, {0.18f, 0.35f, 0.75f}, 0x3E, 6},
        {0.13f, {0.18f, 0.5f, 0.75f}, 0x3E, 6},
        {0.13f, {-0.18f, 0.35f, 0.75f}, 0x3E, 5},
        {0.13f, {-0.18f, 0.5f, 0.75f}, 0x3E, 5},
        {0.2f, {0, 0.5f, 0.45f}, 0x3E, 8},
        {0.35f, {0, 0.55f, 0.2f}, 0x3E, 4},
    };
    InitTempModel(ms_colModelPed2, kPed2, 9, true, 1.0f, CVector(0, 0, 0),
                  CVector(-0.35f, -0.35f, -1), CVector(0.35f, 0.9f, 0.95f));

    static const TempSphere kDoor[] = {
        {0.15f, {0, -0.25f, -0.35f}, 0x40, 0},
        {0.15f, {0, -0.95f, -0.35f}, 0x40, 0},
        {0.25f, {0, -0.6f, 0.25f}, 0x40, 0},
    };
    // Box min.y (0) > max.y (-1.2) in the original (TERAMATI).
    InitTempModel(ms_colModelDoor1, kDoor, 3, false, 1.5f,
                  CVector(0, -0.6f, 0), CVector(-0.3f, 0, -0.6f),
                  CVector(0.3f, -1.2f, 0.6f));

    static const TempSphere kBumper[] = {
        {0.15f, {0.85f, -0.05f, 0}, 0x40, 0},
        {0.15f, {0.4f, 0.05f, 0}, 0x40, 0},
        {0.15f, {-0.4f, 0.05f, 0}, 0x40, 0},
        {0.15f, {-0.85f, -0.05f, 0}, 0x40, 0},
    };
    InitTempModel(ms_colModelBumper1, kBumper, 4, false, 2.2f,
                  CVector(0, 0, 0), CVector(-1.2f, -0.3f, -0.2f),
                  CVector(1.2f, 0.3f, 0.2f));

    static const TempSphere kPanel[] = {
        {0.15f, {0.15f, 0.45f, 0}, 0x40, 0},
        {0.15f, {0.15f, -0.45f, 0}, 0x40, 0},
        {0.15f, {-0.15f, -0.45f, 0}, 0x40, 0},
        {0.15f, {-0.15f, 0.45f, 0}, 0x40, 0},
    };
    InitTempModel(ms_colModelPanel1, kPanel, 4, false, 1.4f,
                  CVector(0, 0, 0), CVector(-0.3f, -0.6f, -0.15f),
                  CVector(0.3f, 0.6f, 0.15f));

    static const TempSphere kBonnet[] = {
        {0.2f, {-0.4f, 0.1f, 0}, 0x40, 0},
        {0.2f, {-0.4f, 0.9f, 0}, 0x40, 0},
        {0.2f, {0.4f, 0.1f, 0}, 0x40, 0},
        {0.2f, {0.4f, 0.9f, 0}, 0x40, 0},
    };
    InitTempModel(ms_colModelBonnet1, kBonnet, 4, false, 1.7f,
                  CVector(0, 0.5f, 0), CVector(-0.7f, -0.2f, -0.3f),
                  CVector(0.7f, 1.2f, 0.3f));

    static const TempSphere kBoot[] = {
        {0.2f, {-0.4f, -0.1f, 0}, 0x40, 0},
        {0.2f, {-0.4f, -0.6f, 0}, 0x40, 0},
        {0.2f, {0.4f, -0.1f, 0}, 0x40, 0},
        {0.2f, {0.4f, -0.6f, 0}, 0x40, 0},
    };
    InitTempModel(ms_colModelBoot1, kBoot, 4, false, 1.4f,
                  CVector(0, -0.4f, 0), CVector(-0.7f, -0.9f, -0.3f),
                  CVector(0.7f, 0.2f, 0.3f));

    static const TempSphere kWheel[] = {
        {0.35f, {-0.3f, 0, 0}, 0x3C, 0},
        {0.35f, {0.3f, 0, 0}, 0x3C, 0},
    };
    InitTempModel(ms_colModelWheel1, kWheel, 2, false, 1.4f,
                  CVector(0, 0, 0), CVector(-0.7f, -0.4f, -0.4f),
                  CVector(0.7f, 0.4f, 0.4f));

    static const TempSphere kBodyPart1[] = {
        {0.2f, {0, 0, 0}, 0x3E, 0},
        {0.2f, {0.8f, 0, 0}, 0x3E, 0},
    };
    InitTempModel(ms_colModelBodyPart1, kBodyPart1, 2, false, 0.7f,
                  CVector(0.4f, 0, 0), CVector(-0.3f, -0.3f, -0.3f),
                  CVector(1.1f, 0.3f, 0.3f));

    static const TempSphere kBodyPart2[] = {
        {0.15f, {0, 0, 0}, 0x3E, 0},
        {0.15f, {0.5f, 0, 0}, 0x3E, 0},
    };
    InitTempModel(ms_colModelBodyPart2, kBodyPart2, 2, false, 0.5f,
                  CVector(0.25f, 0, 0), CVector(-0.2f, -0.2f, -0.2f),
                  CVector(0.7f, 0.2f, 0.2f));

    ms_colModelWeapon.m_boxBound.m_vecMin = CVector(-0.25f, -0.25f, -0.25f);
    ms_colModelWeapon.m_boxBound.m_vecMax = CVector(0.25f, 0.25f, 0.25f);
    ms_colModelWeapon.m_sphereBound.m_fRadius = 0.25f;
}

// 0x3A67A4: every model including all 20 CutObj slots, in this
// order (TERAMATI).
void CTempColModels::Shutdown() {
    ms_colModelBBox.RemoveCollisionVolumes();
    ms_colModelPed1.RemoveCollisionVolumes();
    ms_colModelPed2.RemoveCollisionVolumes();
    ms_colModelDoor1.RemoveCollisionVolumes();
    ms_colModelBumper1.RemoveCollisionVolumes();
    ms_colModelPanel1.RemoveCollisionVolumes();
    ms_colModelBonnet1.RemoveCollisionVolumes();
    ms_colModelBoot1.RemoveCollisionVolumes();
    ms_colModelWheel1.RemoveCollisionVolumes();
    ms_colModelBodyPart1.RemoveCollisionVolumes();
    ms_colModelBodyPart2.RemoveCollisionVolumes();
    ms_colModelWeapon.RemoveCollisionVolumes();
    for (int32 i = 0; i < 20; ++i)
        ms_colModelCutObj[i].RemoveCollisionVolumes();
}

// 0x3A3C2C / 0x3A3C30 / 0x3A3C34: bare ret, object passes through.
void* ClumpCollisionConstructor(void* object, int32, int32) {
    return object;
}

void* ClumpCollisionCopyConstructor(void* dst, const void*, int32, int32) {
    return dst;
}

void* ClumpCollisionDestructor(void* object, int32, int32) {
    return object;
}

// 0x3A3C98. Reads the whole chunk into the scratch pad, builds a
// pool CColModel from it (COL2/COL3/COLL headers skip 0x20 bytes;
// anything else is parsed from the start), and hands it to the
// model info set by SetModelInfo, flagging bit 0x800.
static RwStream* ClumpCollisionStreamRead(RwStream* stream, int32 size, void*,
                                   int32, int32) {
    CMemoryMgr_LockScratchPad();
    RwStreamRead(stream, PC_Scratch, static_cast<uint32>(size));
    CColModel* model = new CColModel;
    uint32 magic = *reinterpret_cast<const uint32*>(PC_Scratch);
    if (magic == 0x324C4F43) {  // "COL2"
        uint32 dataSize = *reinterpret_cast<const uint32*>(PC_Scratch + 4);
        CFileLoader_LoadCollisionModelVer2(PC_Scratch + 0x20,
                                           dataSize - 0x18, *model, nullptr);
    } else if (magic == 0x334C4F43) {  // "COL3"
        uint32 dataSize = *reinterpret_cast<const uint32*>(PC_Scratch + 4);
        CFileLoader_LoadCollisionModelVer3(PC_Scratch + 0x20,
                                           dataSize - 0x18, *model, nullptr);
    } else if (magic == 0x4C4C4F43) {  // "COLL"
        CFileLoader_LoadCollisionModel(PC_Scratch + 0x20, *model, nullptr);
    } else {
        CFileLoader_LoadCollisionModel(PC_Scratch, *model, nullptr);
    }
    model->MakeMultipleAlloc();
    gpCollisionModelInfo->SetColModel(model, true);
    gpCollisionModelInfo->m_flags |= 0x800;
    CMemoryMgr_ReleaseScratchPad();
    return stream;
}

// 0x3A3DA8: bare ret, stream passes through.
static RwStream* ClumpCollisionStreamWrite(RwStream* stream, int32, const void*,
                                    int32, int32) {
    return stream;
}

// 0x3A3DAC
static int32 ClumpCollisionStreamGetSize(const void*, int32, int32) {
    return -1;
}

// 0x3A3C38: plugin id 0x253F2FA, zero-size plugin data; both
// registration results are ignored, always returns true (TERAMATI).
bool CCollisionPlugin::PluginAttach() {
    RpClumpRegisterPlugin(0, 0x253F2FA, ClumpCollisionConstructor,
                          ClumpCollisionDestructor,
                          ClumpCollisionCopyConstructor);
    RpClumpRegisterPluginStream(0x253F2FA, ClumpCollisionStreamRead,
                                ClumpCollisionStreamWrite,
                                ClumpCollisionStreamGetSize);
    return true;
}

// 0x3A3DB4
void CCollisionPlugin::SetModelInfo(CClumpModelInfo* modelInfo) {
    gpCollisionModelInfo = modelInfo;
}
