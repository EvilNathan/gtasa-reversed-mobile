// CIplStore reimplemented from the arm64 disassembly of the
// locked target build (see IplStore.h). Addresses in comments are
// the original function starts.
#include "IplStore.h"

#include <cmath>
#include <cstdlib>
#include <cstring>
#include <new>
#include <strings.h>

#include "../Core/FileLoader.h" // CFileLoader, CFileObjectInstance,
                                // CFileCarGenerator

// External dependencies; declared here only so this class links,
// with the original mangled name and address. Move to their own
// headers when those classes are reversed / deduped.
class CPed;
class CVehicle;
CPed* FindPlayerPed(int32 player);                    // 0x4EFAE0
CVehicle* FindPlayerVehicle(int32 player, bool arg2);  // 0x4EFDEC

extern bool g_disableStreaming
    asm("_ZN10CStreaming19ms_disableStreamingE");  // 0x8F2180
// CStreamingInfo array, stride 0x14: flags byte at +0x06, status
// byte at +0x10 (TERAMATI offsets; see Streaming.h).
extern uint8 g_aInfoForModel[]
    asm("_ZN10CStreaming16ms_aInfoForModelE");  // 0x8F2184
extern int32 g_currArea asm("_ZN5CGame8currAreaE");  // 0xBC2418
extern void* g_modelInfoPtrs[]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");  // 0xB666E0

void CStreaming_RequestModel(int32 model, int32 flags)
    asm("_ZN10CStreaming12RequestModelEii");  // 0x3949E0
void CStreaming_RemoveModel(int32 model)
    asm("_ZN10CStreaming11RemoveModelEi");  // 0x391FF0
void CStreaming_LoadAllRequestedModels(bool arg)
    asm("_ZN10CStreaming22LoadAllRequestedModelsEb");  // 0x396B28

bool CColAccel_isCacheLoading()
    asm("_ZN9CColAccel14isCacheLoadingEv");  // 0x55151C
void CColAccel_setIplDef(int32 index, IplDef def)
    asm("_ZN9CColAccel9setIplDefEi6IplDef");  // 0x551910
IplDef CColAccel_getIplDef(int32 index)
    asm("_ZN9CColAccel9getIplDefEi");  // 0x55194C

void CWorld_Add(CEntity* entity)
    asm("_ZN6CWorld3AddEP7CEntity");  // 0x507518
void CWorld_Remove(CEntity* entity)
    asm("_ZN6CWorld6RemoveEP7CEntity");  // 0x50A374
void CTheCarGenerators_RemoveCarGenerators(uint8 ipl)
    asm("_ZN17CTheCarGenerators19RemoveCarGeneratorsEh");  // 0x690764

extern uint8 TheCamera[] asm("TheCamera");  // 0xBBA8D0
int32 CCamera_GetScreenFadeStatus(void* camera)
    asm("_ZN7CCamera19GetScreenFadeStatusEv");  // 0x4B9D58
extern uint8 FrontEndMenuManager[]
    asm("FrontEndMenuManager");  // 0xC1DE40
void CMenuManager_MessageScreen(void* manager, char* text, bool arg2,
                                bool arg3)
    asm("_ZN12CMenuManager13MessageScreenEPcbb");  // 0x5163D8
void CTimer_Suspend() asm("_ZN6CTimer7SuspendEv");  // 0x5047A4
void CTimer_Resume() asm("_ZN6CTimer6ResumeEv");    // 0x5047F4

void CGenericGameStorage_SaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");  // 0x5749C4
void CGenericGameStorage_LoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");  // 0x575588

// CTheScripts::MissionCleanUp entries (stride 8, 75 of them in
// LoadIpls; type 1 = vehicle, 2 = ped, INFERENSI from the pool
// each branch resolves the handle against).
struct MissionCleanUpEntry {
    uint8 type;  // 0x00
    uint8 pad[3];
    int32 handle;  // 0x04
};
extern MissionCleanUpEntry g_missionCleanUp[]
    asm("_ZN11CTheScripts14MissionCleanUpE");  // 0x9F5C70

// CPool<T> heads; only objects/byteMap/size are read by the
// inlined pool operations (TERAMATI).
struct CEntityPool {
    uint8* m_pObjects;  // 0x00
    int8* m_byteMap;    // 0x08
    int32 m_nSize;      // 0x10
};
extern CEntityPool* g_pBuildingPool
    asm("_ZN6CPools16ms_pBuildingPoolE");  // 0xBC3BC8
extern CEntityPool* g_pDummyPool
    asm("_ZN6CPools13ms_pDummyPoolE");  // 0xBC3BD8
extern CEntityPool* g_pObjectPool
    asm("_ZN6CPools14ms_pObjectPoolE");  // 0xBC3BD0
extern CEntityPool* g_pPedPool
    asm("_ZN6CPools11ms_pPedPoolE");  // 0xBC3BB8
extern CEntityPool* g_pVehiclePool
    asm("_ZN6CPools15ms_pVehiclePoolE");  // 0xBC3BC0

namespace {

constexpr int32 kIplModelBase = 25255;
constexpr int32 kNumIplSlots = 256;

// File-local statics from IplStore.cpp (local symbols in the
// original: gIplPosn 0x8BE3C0, gCheckIplPosn 0x8BE3CC,
// numEntityIndexArrays 0x8BE3D0, ppEntityArrayToUpdate
// 0x8BE3D8, ppEntityIndexArray 0x8BE3E0 size 0x140 = 40
// pointers, entityAreaCode 0x8BE520).
CVector gIplPosn;
bool gCheckIplPosn = false;
int32 numEntityIndexArrays = 0;
CEntity** ppEntityArrayToUpdate = nullptr;
CEntity** ppEntityIndexArray[40];
// Asm label unik: ColStore.cpp punya entityAreaCode
// anon-namespace bermangled sama (_ZN12_GLOBAL__N_114...),
// sehingga aturan globalize device-test (hanya nama
// berdefinisi tepat 1x) tidak mengekspor keduanya. Label
// Ipl ini membuatnya terdefinisi tepat 1x dan ter-globalize
// sebagai rev__ZN12_GLOBAL__N_117entityAreaCodeIplE untuk
// adapter batch4 gd2; salinan ColStore ikut jadi unik
// dengan nama lamanya (cluster B fail-massal batch34).
int32 entityAreaCode asm("_ZN12_GLOBAL__N_117entityAreaCodeIplE") = 0;

// CEntity fields this TU touches, by DWARF offset (Entity.h).
// m_pLod holds the LOD index (as an integer) until LoadIpl /
// LoadIplBoundingBox resolves it to a pointer.
struct EntityView {
    void** vtable;        // 0x00
    uint8 pad08[0x10];
    const uint8* matrix;  // 0x18 m_pMatrix (INFERENSI name)
    uint8 pad20[0x12];
    int16 modelIndex;     // 0x32 m_nModelIndex
    uint8 pad34[0x16];
    uint8 iplIndex;       // 0x4A m_iplIndex
    uint8 areaCode;       // 0x4B m_areaCode
    uint8 pad4C[4];
    int64 lod;            // 0x50 m_pLod / unresolved index
    uint8 numLodChildren; // 0x58
    uint8 pad59;
    uint8 info;           // 0x5A m_info (type low 3, status high 5)
};

EntityView* View(CEntity* entity) {
    return reinterpret_cast<EntityView*>(entity);
}
const EntityView* View(const void* entity) {
    return static_cast<const EntityView*>(entity);
}

// Virtual calls by vtable slot (TERAMATI offsets; slot order
// from Entity.h): 1 = deleting destructor, 2 = Add(),
// 10 = GetBoundRect() const returning CRect in s0-s3.
void EntityDelete(CEntity* entity) {
    using Fn = void (*)(CEntity*);
    reinterpret_cast<Fn>(View(entity)->vtable[1])(entity);
}
void EntityAdd(CEntity* entity) {
    using Fn = void (*)(CEntity*);
    reinterpret_cast<Fn>(View(entity)->vtable[2])(entity);
}
CRect EntityGetBoundRect(CEntity* entity) {
    using Fn = CRect (*)(CEntity*);
    return reinterpret_cast<Fn>(View(entity)->vtable[10])(entity);
}

// Inlined CPool<IplDef> operations (TERAMATI at every call site).
IplDef* GetAt(int32 slot) {
    return CIplStore::ms_pPool->m_byteMap[slot] < 0
               ? nullptr
               : &CIplStore::ms_pPool->m_pObjects[slot];
}

int32 GetIndex(const IplDef* def) {
    return static_cast<int32>(
        (reinterpret_cast<std::uintptr_t>(def) -
         reinterpret_cast<std::uintptr_t>(
             CIplStore::ms_pPool->m_pObjects)) /
        sizeof(IplDef));
}

// CPool::New: scan from m_nFirstFree, wrapping once; the
// generation counter in the low 7 bits is incremented on
// allocation.
IplDef* PoolNew() {
    CIplPool* pool = CIplStore::ms_pPool;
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
    uint8 generation =
        static_cast<uint8>(pool->m_byteMap[pool->m_nFirstFree]);
    pool->m_byteMap[pool->m_nFirstFree] = static_cast<int8>(
        (generation & 0x80) | ((generation + 1) & 0x7F));
    return &pool->m_pObjects[pool->m_nFirstFree];
}

// CPool::Delete. A null def (free slot) produces a negative index
// and writes before the byte map, as in the original; callers do
// not guard against it.
void PoolDelete(IplDef* def) {
    CIplPool* pool = CIplStore::ms_pPool;
    int32 index = GetIndex(def);
    pool->m_byteMap[index] |= static_cast<int8>(0x80);
    if (pool->m_nFirstFree > index)
        pool->m_nFirstFree = index;
}

bool PointInBox(const CVector2D& point, const CRect& bb) {
    // Negated comparisons so NaN passes, like the original's
    // b.lt/b.gt branches (TERAMATI).
    return !(point.x < bb.left) && !(point.x > bb.right) &&
           !(point.y < bb.bottom) && !(point.y > bb.top);
}

CRect ShrunkBox(const CRect& bb, float margin) {
    return CRect{bb.left + margin, bb.top - margin,
                 bb.right - margin, bb.bottom + margin};
}

bool PointInShrunkBox(const CVector& posn, const CRect& bb,
                      float margin) {
    return PointInBox(CVector2D(posn.x, posn.y),
                      ShrunkBox(bb, margin));
}

// Shared tail of the two entity loaders. boundingBox selects the
// LoadIplBoundingBox extras, in the original order: append to
// ppEntityArrayToUpdate when a LOD was resolved, flag largeIpl
// from the model info, and grow the def bounding box from the
// entity's bound rect after Add()/range update.
void ProcessLoadedEntity(CEntity* entity, int32 slot,
                         CEntity** entityArray, bool boundingBox) {
    EntityView* view = View(entity);
    view->iplIndex = static_cast<uint8>(slot);
    if (view->lod == -1) {
        view->lod = 0;
    } else {
        CEntity* lod = entityArray[view->lod];
        view->lod = reinterpret_cast<int64>(lod);
        ++View(lod)->numLodChildren;
        if (boundingBox && ppEntityArrayToUpdate)
            *ppEntityArrayToUpdate++ = entity;
    }
    if (boundingBox) {
        // Model-info float at +0x38 (m_lodDistance, INFERENSI
        // name); > 150 makes the whole IPL "large".
        const float* modelInfo = static_cast<const float*>(
            g_modelInfoPtrs[view->modelIndex]);
        if (modelInfo[0x38 / 4] > 150.0f)
            GetAt(slot)->largeIpl = true;
    }
    EntityAdd(entity);
    CIplStore::IncludeEntity(slot, entity);
    if (boundingBox) {
        CRect rect = EntityGetBoundRect(entity);
        IplDef* def = GetAt(slot);
        // !(a >= b) form so a NaN rect component is stored,
        // like the original's b.ge/b.le skips (TERAMATI).
        if (!(rect.left >= def->bb.left))
            def->bb.left = rect.left;
        if (!(rect.right <= def->bb.right))
            def->bb.right = rect.right;
        if (!(rect.bottom >= def->bb.bottom))
            def->bb.bottom = rect.bottom;
        if (!(rect.top <= def->bb.top))
            def->bb.top = rect.top;
    }
}

CEntity** EntityArrayFor(IplDef* def) {
    return def->staticIplIndex == -1
               ? nullptr
               : ppEntityIndexArray[def->staticIplIndex];
}

// Text IPL ("inst" section only; every other section is skipped
// by the state machine, TERAMATI).
void LoadTextIpl(int32 slot, uint8* buffer, int32 size,
                 CEntity** entityArray, bool boundingBox) {
    int32 state = 0;
    char* line = CFileLoader::LoadLine(&buffer, size);
    while (line) {
        if (line[0] != '\0' && line[0] != '#') {
            if (state == 0) {
                state = std::strncmp(line, "inst", 4) == 0 ? 1 : 0;
            } else if (std::strncmp(line, "end", 3) == 0) {
                state = 0;
            } else if (state == 1) {
                CEntity* entity =
                    CFileLoader::LoadObjectInstance(line);
                ProcessLoadedEntity(entity, slot, entityArray,
                                    boundingBox);
            }
        }
        line = CFileLoader::LoadLine(&buffer, size);
    }
}

// Binary IPL instance loop, shared by both loaders. Count is the
// int16 at buffer+4 and the instance offset the unaligned int64
// at buffer+0x1C, which is rewritten in place to the absolute
// pointer (TERAMATI quirk: the input buffer is mutated).
void LoadBinaryInstances(int32 slot, uint8* buffer,
                         CEntity** entityArray, bool boundingBox) {
    int16 firstCount;
    std::memcpy(&firstCount, buffer + 4, sizeof(firstCount));
    if (firstCount < 1)
        return;
    int64 offset;
    std::memcpy(&offset, buffer + 0x1C, sizeof(offset));
    uint8* instances = buffer + offset;
    std::memcpy(buffer + 0x1C, &instances, sizeof(instances));
    for (uint32 i = 0;; ++i) {
        int16 count;
        std::memcpy(&count, buffer + 4, sizeof(count));
        if (count < 1 || i >= static_cast<uint32>(count))
            break;
        uint8* ptr;
        std::memcpy(&ptr, buffer + 0x1C, sizeof(ptr));
        CEntity* entity = CFileLoader::LoadObjectInstance(
            reinterpret_cast<CFileObjectInstance*>(ptr + i * 0x28),
            nullptr);
        ProcessLoadedEntity(entity, slot, entityArray,
                            boundingBox);
    }
}

}  // namespace

CIplPool* CIplStore::ms_pPool = nullptr;
bool CIplStore::m_onlyBB = false;
CQuadTreeNode* CIplStore::ms_pQuadTree = nullptr;

// 0x33ADC8. m_onlyBB is not reset here (TERAMATI).
void CIplStore::Initialise() {
    CRect rect{-3000.0f, 3000.0f, 3000.0f, -3000.0f};
    gCheckIplPosn = false;
    if (!ms_pPool) {
        // Inlined CPool<IplDef>(256): raw allocations, every slot
        // free with generation 0, ownsAllocations set,
        // firstFree starts at -1 so "generic" lands in slot 0.
        CIplPool* pool =
            static_cast<CIplPool*>(::operator new(0x20));
        pool->m_pObjects = static_cast<IplDef*>(
            ::operator new[](kNumIplSlots * sizeof(IplDef)));
        pool->m_byteMap = static_cast<int8*>(
            ::operator new[](kNumIplSlots));
        pool->m_nSize = kNumIplSlots;
        pool->m_nFirstFree = -1;
        pool->m_bOwnsAllocations = true;
        std::memset(pool->m_byteMap, 0x80, kNumIplSlots);
        ms_pPool = pool;
    }
    AddIplSlot("generic");
    ms_pQuadTree = new CQuadTreeNode(rect, 3);
    numEntityIndexArrays = 0;
    ppEntityArrayToUpdate = nullptr;
}

// 0x33AED8
int32 CIplStore::AddIplSlot(const char* name) {
    IplDef* def = PoolNew();
    def->bb = CRect{1000000.0f, -1000000.0f, -1000000.0f,
                    1000000.0f};
    def->firstBuilding = 32767;
    def->lastBuilding = -32768;
    def->firstDummy = 32767;
    def->lastDummy = -32768;
    def->staticIplIndex = -1;
    def->interior = false;
    def->loaded = false;
    def->required = false;
    def->largeIpl = false;
    std::strcpy(def->name, name);
    def->ignore = true;
    def->ignoreWhenDeleted = false;
    return GetIndex(def);
}

// Shared first loop of Shutdown/RemoveAllIpls: remove every
// slot 1..255 whose streaming info has neither the
// game-required (2) nor mission-required (4) flag.
namespace {
void RemoveUnrequiredModels() {
    for (int32 i = 1; i < kNumIplSlots; ++i) {
        if (GetAt(i) &&
            !(g_aInfoForModel[(i + kIplModelBase) * 0x14 + 6] & 6))
            CStreaming_RemoveModel(i + kIplModelBase);
    }
}
}  // namespace

// 0x33AFC8
void CIplStore::Shutdown() {
    RemoveUnrequiredModels();
    for (int32 i = 0; i < kNumIplSlots; ++i) {
        IplDef* def = GetAt(i);
        if (!def)
            continue;
        if (def->loaded)
            RemoveIpl(i);
        ms_pQuadTree->DeleteItem(GetAt(i));
        PoolDelete(GetAt(i));
    }
    if (CIplPool* pool = ms_pPool) {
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
    ms_pPool = nullptr;
    for (int32 i = 0; i < numEntityIndexArrays; ++i) {
        if (ppEntityIndexArray[i])
            ::operator delete[](ppEntityIndexArray[i]);
    }
    numEntityIndexArrays = 0;
    if (ms_pQuadTree) {
        ms_pQuadTree->~CQuadTreeNode();
        CQuadTreeNode::operator delete(ms_pQuadTree);
    }
    ms_pQuadTree = nullptr;
}

// 0x33B1CC
void CIplStore::RemoveAllIpls() {
    RemoveUnrequiredModels();
}

// 0x33B244. loaded is read directly, without a validity check.
void CIplStore::RemoveIplSlot(int32 slot) {
    if (ms_pPool->m_pObjects[slot].loaded)
        RemoveIpl(slot);
    ms_pQuadTree->DeleteItem(GetAt(slot));
    PoolDelete(GetAt(slot));
}

// 0x33B320
void CIplStore::RemoveIpl(int32 slot) {
    IplDef* def = GetAt(slot);
    def->loaded = false;

    // Buildings/dummies in the recorded index ranges, objects by
    // scanning the whole object pool (TERAMATI). Only entities
    // whose m_iplIndex matches are removed and deleted (virtual
    // deleting destructor).
    auto removeRange = [slot](CEntityPool* pool, int16 first,
                              int16 last, std::size_t stride) {
        if (first > last)
            return;
        for (int32 i = first;; ++i) {
            if (pool->m_byteMap[i] >= 0) {
                CEntity* entity = reinterpret_cast<CEntity*>(
                    pool->m_pObjects + i * stride);
                if (entity && View(entity)->iplIndex == slot) {
                    CWorld_Remove(entity);
                    EntityDelete(entity);
                }
            }
            if (i >= static_cast<uint16>(last))
                break;
        }
    };
    removeRange(g_pBuildingPool, def->firstBuilding,
                def->lastBuilding, 0x60);

    for (int32 i = 0; i < g_pObjectPool->m_nSize; ++i) {
        if (g_pObjectPool->m_byteMap[i] < 0)
            continue;
        uint8* object = g_pObjectPool->m_pObjects + i * 0x220;
        if (View(object)->iplIndex != slot)
            continue;
        // Pointer field at +0x1E8 (the object's dummy,
        // INFERENSI) goes back into the world first.
        CEntity* dummy =
            *reinterpret_cast<CEntity**>(object + 0x1E8);
        if (dummy)
            CWorld_Add(dummy);
        CEntity* entity = reinterpret_cast<CEntity*>(object);
        CWorld_Remove(entity);
        EntityDelete(entity);
    }

    removeRange(g_pDummyPool, def->firstDummy, def->lastDummy,
                0x60);
    CTheCarGenerators_RemoveCarGenerators(
        static_cast<uint8>(slot));
}

// 0x33B504
const char* CIplStore::GetIplName(int32 slot) {
    return GetAt(slot)->name;
}

// 0x33B540: direct slot access, no validity check.
void CIplStore::SetIsInterior(int32 slot, bool interior) {
    ms_pPool->m_pObjects[slot].interior = interior;
}

// 0x33B568
int32 CIplStore::FindIplSlot(const char* name) {
    for (int32 i = 0; i < ms_pPool->m_nSize; ++i) {
        IplDef* def = GetAt(i);
        if (def && strcasecmp(name, def->name) == 0)
            return i;
    }
    return -1;
}

// 0x33B5F4. An empty bounding box (left > right or
// bottom > top) takes the bounding-box path instead: entities
// are created by LoadIplBoundingBox, the box grows by 350
// (large IPL) or 200 per side, the def is cached and added to
// the quad tree, and no car generators are loaded (TERAMATI).
bool CIplStore::LoadIpl(int32 slot, uint8* buffer, int32 size) {
    IplDef* def = GetAt(slot);
    if (def->bb.left > def->bb.right ||
        def->bb.bottom > def->bb.top) {
        LoadIplBoundingBox(slot, buffer, size);
        float margin = def->largeIpl ? 350.0f : 200.0f;
        def->bb.left -= margin;
        def->bb.top += margin;
        def->bb.right += margin;
        def->bb.bottom -= margin;
        CColAccel_setIplDef(slot, *def);
        ms_pQuadTree->AddItem(def, def->bb);
        def->loaded = true;
        return true;
    }

    CEntity** entityArray = EntityArrayFor(def);
    if (std::strncmp(reinterpret_cast<const char*>(buffer),
                     "bnry", 4) != 0) {
        LoadTextIpl(slot, buffer, size, entityArray, false);
    } else {
        // Binary header converted into a 0x78-byte heap struct:
        // the first 0x18 bytes verbatim from buffer+4, then
        // uint32 fields widened to uint64 (TERAMATI). Only the
        // instance count/offset and car-generator count/offset
        // are read back.
        uint8* header =
            static_cast<uint8*>(std::malloc(0x78));
        std::memcpy(header, buffer + 4, 0x18);
        for (int32 i = 0; i < 12; ++i) {
            uint32 value;
            std::memcpy(&value, buffer + 0x1C + i * 4, 4);
            uint64 widened = value;
            std::memcpy(header + 0x18 + i * 8, &widened, 8);
        }
        LoadBinaryInstances(slot, buffer, entityArray, false);
        int16 numCarGenerators;
        std::memcpy(&numCarGenerators, header + 0x10, 2);
        uint64 carGenOffset;
        std::memcpy(&carGenOffset, header + 0x58, 8);
        for (uint32 i = 0;
             numCarGenerators >= 1 &&
             i < static_cast<uint32>(numCarGenerators);
             ++i) {
            CFileLoader::LoadCarGenerator(
                reinterpret_cast<CFileCarGenerator*>(
                    buffer + carGenOffset + i * 0x30),
                slot);
        }
        std::free(header);
    }
    def->loaded = true;
    return true;
}

// 0x33BB34. Same entity creation as LoadIpl plus the bounding
// box growth; car generators are not loaded here.
bool CIplStore::LoadIplBoundingBox(int32 slot, uint8* buffer,
                                   int32 size) {
    IplDef* def = GetAt(slot);
    CEntity** entityArray = EntityArrayFor(def);
    if (std::strncmp(reinterpret_cast<const char*>(buffer),
                     "bnry", 4) != 0)
        LoadTextIpl(slot, buffer, size, entityArray, true);
    else
        LoadBinaryInstances(slot, buffer, entityArray, true);
    return true;
}

// 0x33C024: no bounds check.
CEntity** CIplStore::GetIplEntityIndexArray(int32 index) {
    return ppEntityIndexArray[index];
}

// 0x33C034: widen the building/dummy index range to include
// this entity; other types are ignored.
void CIplStore::IncludeEntity(int32 slot, CEntity* entity) {
    IplDef* def = GetAt(slot);
    int32 type = View(entity)->info & 7;
    CEntityPool* pool;
    int16* first;
    int16* last;
    if (type == 5) {
        pool = g_pDummyPool;
        first = &def->firstDummy;
        last = &def->lastDummy;
    } else if (type == 1) {
        pool = g_pBuildingPool;
        first = &def->firstBuilding;
        last = &def->lastBuilding;
    } else {
        return;
    }
    int32 index = static_cast<int32>(
        (reinterpret_cast<const uint8*>(entity) -
         pool->m_pObjects) /
        0x60);
    if (index < *first)
        *first = static_cast<int16>(index);
    if (index > *last)
        *last = static_cast<int16>(index);
}

// 0x33C10C
CRect& CIplStore::GetBoundingBox(int32 slot) {
    return GetAt(slot)->bb;
}

// 0x33C140 / 0x33C168
void CIplStore::AddIplsNeededAtPosn(const CVector& posn) {
    gCheckIplPosn = true;
    gIplPosn = posn;
}

void CIplStore::ClearIplsNeededAtPosn() {
    gCheckIplPosn = false;
}

// 0x33C174: direct slot access; ignore is the inverse.
void CIplStore::EnableDynamicStreaming(int32 slot, bool enable) {
    ms_pPool->m_pObjects[slot].ignore = !enable;
}

namespace {
// Basename of a path like "DATA\MAPS\LA\LAE2.IPL" into a
// 32-byte stack buffer, unbounded (TERAMATI quirk). Returns
// false when there is no backslash or no dot after it.
bool ExtractBaseName(const char* name, char* out, int32& length) {
    const char* slash = std::strrchr(name, '\\');
    if (!slash)
        return false;
    const char* dot = std::strchr(slash, '.');
    if (!dot)
        return false;
    length = static_cast<int32>(dot - (slash + 1));
    std::memcpy(out, slash + 1, length);
    out[length] = '\0';
    return true;
}
}  // namespace

// 0x33C1A0: find the "<basename>_stream" slot.
int32 CIplStore::FindRelatedIplSlot(const char* name) {
    char buffer[32];
    int32 length;
    if (!ExtractBaseName(name, buffer, length))
        return -1;
    std::memcpy(buffer + length, "_stream", 8);
    return FindIplSlot(buffer);
}

// 0x33C328
int32 CIplStore::SetupRelatedIpls(const char* name, int32 index,
                                  CEntity** entities) {
    char buffer[32];
    int32 length;
    if (!ExtractBaseName(name, buffer, length))
        return 0;

    static const char* const kInteriorNames[] = {
        "gen_int1", "gen_int2", "gen_int3", "gen_int4",
        "gen_int5", "gen_intb", "savehous", "stadint",
        "int_la",   "int_sf",   "int_veg",  "int_cont",
        "levelmap",
    };
    bool interior = false;
    for (const char* entry : kInteriorNames) {
        if (strcasecmp(buffer, entry) == 0) {
            interior = true;
            break;
        }
    }
    std::memcpy(buffer + length, "_stream", 8);
    ppEntityArrayToUpdate = entities;

    // Prefix match on the whole "<basename>_stream" string
    // (TERAMATI: strncasecmp with strlen(buffer)).
    std::size_t prefixLength = std::strlen(buffer);
    if (CColAccel_isCacheLoading()) {
        for (int32 i = 0; i < ms_pPool->m_nSize; ++i) {
            IplDef* def = GetAt(i);
            if (!def ||
                strncasecmp(buffer, def->name, prefixLength) != 0)
                continue;
            *def = CColAccel_getIplDef(i);
            def->staticIplIndex = static_cast<int16>(index);
            def->interior = interior;
            def->loaded = false;
            ms_pQuadTree->AddItem(def, def->bb);
        }
    } else {
        for (int32 i = 0; i < ms_pPool->m_nSize; ++i) {
            IplDef* def = GetAt(i);
            if (!def ||
                strncasecmp(buffer, def->name, prefixLength) != 0)
                continue;
            def->staticIplIndex = static_cast<int16>(index);
            def->interior = interior;
            def->ignore = false;
            CStreaming_RequestModel(i + kIplModelBase, 8);
        }
        CStreaming_LoadAllRequestedModels(false);
    }

    int32 count =
        static_cast<int32>(ppEntityArrayToUpdate - entities);
    ppEntityArrayToUpdate = nullptr;
    return count;
}

// 0x33C700
void CIplStore::RemoveRelatedIpls(int32 index) {
    for (int32 i = 0; i < ms_pPool->m_nSize; ++i) {
        IplDef* def = GetAt(i);
        if (def && def->staticIplIndex == index)
            CStreaming_RemoveModel(i + kIplModelBase);
    }
}

// 0x33C798. Interior slots use the box shrunk by 140 and are
// skipped entirely outside an interior.
void SetIfIplIsRequired(const CVector2D& point, void* data) {
    IplDef* def = static_cast<IplDef*>(data);
    if (def->interior) {
        if (entityAreaCode == 0)
            return;
        if (PointInBox(point, ShrunkBox(def->bb, 140.0f)))
            def->required = true;
    } else if (PointInBox(point, def->bb)) {
        def->required = true;
    }
}

// 0x33C84C
void SetIfInteriorIplIsRequired(const CVector2D& point,
                                void* data) {
    IplDef* def = static_cast<IplDef*>(data);
    if (!def->interior)
        return;
    if (PointInBox(point, ShrunkBox(def->bb, 140.0f)))
        def->required = true;
}

// 0x33C8B8: box shrunk by 160; the interior flag must match
// being inside an interior.
void SetIfIplIsRequiredReducedBB(const CVector2D& point,
                                 void* data) {
    IplDef* def = static_cast<IplDef*>(data);
    if (!PointInBox(point, ShrunkBox(def->bb, 160.0f)))
        return;
    if ((entityAreaCode != 0) == def->interior)
        def->required = true;
}

// 0x33C938. area -1 resolves to the player ped's area (or
// currArea without a ped). High inside an interior (z >= 900)
// only interior IPLs are considered; same-area queries use
// SetIfIplIsRequired, cross-area the reduced box.
void CIplStore::SetIplsRequired(const CVector& posn, int32 area) {
    if (area == -1) {
        CPed* ped = FindPlayerPed(-1);
        area = ped ? View(ped)->areaCode : g_currArea;
    }
    entityAreaCode = area;
    CVector2D point(posn.x, posn.y);
    if (area != 0 && posn.z >= 900.0f) {
        ms_pQuadTree->ForAllMatching(
            point, SetIfInteriorIplIsRequired);
    } else if (area == g_currArea) {
        ms_pQuadTree->ForAllMatching(point, SetIfIplIsRequired);
    } else {
        ms_pQuadTree->ForAllMatching(
            point, SetIfIplIsRequiredReducedBB);
    }
}

// 0x33CA20. arg2 suppresses both the vehicle look-ahead and
// the clearing of gCheckIplPosn at the end (TERAMATI).
void CIplStore::LoadIpls(CVector posn, bool arg2) {
    if (g_disableStreaming)
        return;
    if (FindPlayerPed(-1) && !arg2) {
        if (CVehicle* vehicle = FindPlayerVehicle(-1, false)) {
            const float* velocity =
                reinterpret_cast<const float*>(
                    reinterpret_cast<const uint8*>(vehicle) +
                    0x68);
            // Look-ahead capped at +40 per axis, no lower cap
            // (TERAMATI fminnm; fminf matches its NaN rule).
            posn.x += std::fmin(velocity[0] * 80.0f, 40.0f);
            posn.y += std::fmin(velocity[1] * 80.0f, 40.0f);
        }
    }
    SetIplsRequired(posn, -1);
    if (gCheckIplPosn)
        SetIplsRequired(gIplPosn, g_currArea);

    // Mission-cleanup entities also pull in IPLs around
    // themselves, with the reduced box.
    for (int32 i = 0; i < 75; ++i) {
        const MissionCleanUpEntry& entry = g_missionCleanUp[i];
        const uint8* entity = nullptr;
        if (entry.type == 2) {  // ped
            if (entry.handle >= 0) {
                int32 index = entry.handle >> 8;
                if (static_cast<uint8>(
                        g_pPedPool->m_byteMap[index]) ==
                    static_cast<uint8>(entry.handle))
                    entity =
                        g_pPedPool->m_pObjects + index * 0x9C8;
            }
            if (entity &&
                (*reinterpret_cast<const void* const*>(entity +
                                                       0x150) ||
                 (*reinterpret_cast<const int32*>(entity + 0x54C) &
                  ~1) == 0x36))
                continue;
        } else if (entry.type == 1) {  // vehicle
            if (entry.handle >= 0) {
                int32 index = entry.handle >> 8;
                if (static_cast<uint8>(
                        g_pVehiclePool->m_byteMap[index]) ==
                    static_cast<uint8>(entry.handle))
                    entity = g_pVehiclePool->m_pObjects +
                             index * 0xC68;
            }
            // Only entity statuses 2..4 pull IPLs in, and not
            // while the pointer at +0x150 is set (TERAMATI;
            // field names BELUM TERBUKTI).
            if (entity &&
                (*reinterpret_cast<const void* const*>(entity +
                                                       0x150) ||
                 (View(entity)->info >> 3) < 2 ||
                 (View(entity)->info >> 3) > 4))
                continue;
        } else {
            continue;
        }
        if (!entity || (entity[0x65] & 0x60))
            continue;
        entityAreaCode = View(entity)->areaCode;
        const uint8* matrix = View(entity)->matrix;
        const CVector2D& point =
            *reinterpret_cast<const CVector2D*>(
                matrix ? matrix + 0x30 : entity + 8);
        ms_pQuadTree->ForAllMatching(
            point, SetIfIplIsRequiredReducedBB);
    }

    for (int32 i = 1; i < kNumIplSlots; ++i) {
        IplDef* def = GetAt(i);
        if (!def || def->ignore)
            continue;
        if (def->required) {
            if (!def->loaded)
                CStreaming_RequestModel(i + kIplModelBase, 0x18);
            def->required = false;
        } else if (def->loaded) {
            CStreaming_RemoveModel(i + kIplModelBase);
            if (def->ignoreWhenDeleted)
                def->ignore = true;
        }
    }
    if (!arg2)
        gCheckIplPosn = false;
}

// 0x33CD08
void CIplStore::EnsureIplsAreInMemory(const CVector& posn) {
    if (g_disableStreaming)
        return;
    // FindPlayerPed is called twice in the original (TERAMATI).
    if (FindPlayerPed(-1)) {
        CPed* ped = FindPlayerPed(-1);
        if (g_currArea != View(ped)->areaCode)
            return;
    }
    SetIplsRequired(posn, -1);
    for (int32 i = 1; i < kNumIplSlots; ++i) {
        IplDef* def = GetAt(i);
        if (!def || def->ignore || !def->required)
            continue;
        if (PointInShrunkBox(posn, def->bb, 190.0f) &&
            g_aInfoForModel[(i + kIplModelBase) * 0x14 + 0x10] !=
                1) {
            CStreaming_RequestModel(i + kIplModelBase, 0x18);
            if (CCamera_GetScreenFadeStatus(TheCamera) == 0) {
                char loadCol[] = "LOADCOL";
                CMenuManager_MessageScreen(FrontEndMenuManager,
                                           loadCol, false, false);
            }
            CTimer_Suspend();
            CStreaming_LoadAllRequestedModels(true);
            CTimer_Resume();
        }
        def->required = false;
    }
}

// 0x33CEBC
void CIplStore::RequestIpls(const CVector& posn, int32 area) {
    SetIplsRequired(posn, area);
    for (int32 i = 1; i < kNumIplSlots; ++i) {
        IplDef* def = GetAt(i);
        if (!def || !def->required)
            continue;
        if (PointInShrunkBox(posn, def->bb, 190.0f))
            CStreaming_RequestModel(i + kIplModelBase, 0x18);
        def->required = false;
    }
}

// 0x33CFA8. On the first required, unloaded, non-ignored slot
// inside the shrunk box, required is cleared for it and every
// later slot before returning false.
bool CIplStore::HaveIplsLoaded(const CVector& posn, int32 area) {
    SetIplsRequired(posn, area);
    for (int32 i = 1; i < kNumIplSlots; ++i) {
        IplDef* def = GetAt(i);
        if (!def || !def->required)
            continue;
        if (PointInShrunkBox(posn, def->bb, 190.0f) &&
            !def->loaded && !def->ignore) {
            for (int32 j = i; j < kNumIplSlots; ++j) {
                if (IplDef* later = GetAt(j))
                    later->required = false;
            }
            return false;
        }
        def->required = false;
    }
    return true;
}

// 0x33D0DC: force every slot whose bounding box is still empty
// through a load (or restore it from the collision cache).
void CIplStore::LoadAllRemainingIpls() {
    for (int32 i = 1; i < kNumIplSlots; ++i) {
        IplDef* def = GetAt(i);
        if (!def)
            continue;
        if (!(def->bb.left > def->bb.right ||
              def->bb.bottom > def->bb.top))
            continue;
        if (CColAccel_isCacheLoading()) {
            *def = CColAccel_getIplDef(i);
            def->loaded = false;
            ms_pQuadTree->AddItem(def, def->bb);
        } else {
            CStreaming_RequestModel(i + kIplModelBase, 0x18);
            CStreaming_LoadAllRequestedModels(true);
            CStreaming_RemoveModel(i + kIplModelBase);
        }
    }
}

// 0x33D20C / 0x33D26C: both also clear ignoreWhenDeleted
// (TERAMATI halfword store at +0x2F).
void CIplStore::RequestIplAndIgnore(int32 slot) {
    IplDef* def = GetAt(slot);
    CStreaming_RequestModel(slot + kIplModelBase, 8);
    def->ignore = true;
    def->ignoreWhenDeleted = false;
}

void CIplStore::RemoveIplAndIgnore(int32 slot) {
    IplDef* def = GetAt(slot);
    CStreaming_RemoveModel(slot + kIplModelBase);
    def->ignore = true;
    def->ignoreWhenDeleted = false;
}

// 0x33D2C8
void CIplStore::RemoveIplWhenFarAway(int32 slot) {
    IplDef* def = GetAt(slot);
    def->ignore = false;
    def->ignoreWhenDeleted = true;
}

// 0x33D304: no bounds check on the 40-entry array.
int32 CIplStore::GetNewIplEntityIndexArray(int32 count) {
    CEntity** array = new CEntity*[count];
    ppEntityIndexArray[numEntityIndexArrays] = array;
    return numEntityIndexArrays++;
}

// 0x580CEC. Writes the slot count (256) then one byte per slot
// 1..255: loaded && ignore.
bool CIplStore::Save() {
    int32* count = static_cast<int32*>(std::malloc(4));
    *count = kNumIplSlots;
    CGenericGameStorage_SaveData(count, 4);
    std::free(count);
    for (int32 i = 1; i < kNumIplSlots; ++i) {
        IplDef* def = GetAt(i);
        uint8 byte =
            def && def->loaded && def->ignore ? 1 : 0;
        CGenericGameStorage_SaveData(&byte, 1);
    }
    return true;
}

// 0x580D98. The saved count is read and ignored; each slot byte
// requests+ignores the IPL, or removes+ignores it when it is
// loaded and ignored but the save says it should not be.
bool CIplStore::Load() {
    int32 count;
    CGenericGameStorage_LoadData(&count, 4);
    for (int32 i = 1; i < kNumIplSlots; ++i) {
        IplDef* def = GetAt(i);
        uint8 byte;
        CGenericGameStorage_LoadData(&byte, 1);
        if (!def)
            continue;
        if (byte) {
            RequestIplAndIgnore(i);
        } else if (def->loaded && def->ignore) {
            RemoveIplAndIgnore(i);
        }
    }
    return true;
}
