// Host tests for CIplStore. No device, no game process.
// Externals are stubbed here with the original mangled names
// (asm labels) so IplStore.cpp links as-is: streaming/world/
// file-loader calls are recorded, the quad tree keeps its items
// in a list and ForAllMatching visits all of them (the SetIf*
// callbacks do the real box tests), and entities are fake
// buffers inside fake pools with a fake vtable (slot 1 deleting
// destructor, slot 2 Add, slot 10 GetBoundRect).
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <new>
#include <utility>
#include <vector>

#include "../source/game/Buildings/IplStore.h"
#include "../source/game/Core/FileLoader.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

static bool Near(float a, float b) { return std::fabs(a - b) < 1e-5f; }

static IplDef* Def(int32 slot) {
    return reinterpret_cast<IplDef*>(
        &CIplStore::GetBoundingBox(slot));
}

// ---- fake entity pools ---------------------------------------------
struct FakePool {
    uint8* objects;
    int8* byteMap;
    int32 size;
    int32 firstFree;
    bool owns;
};
alignas(16) static uint8 g_buildingObjs[64 * 0x60];
alignas(16) static uint8 g_dummyObjs[64 * 0x60];
alignas(16) static uint8 g_objectObjs[16 * 0x220];
alignas(16) static uint8 g_pedObjs[8 * 0x9C8];
alignas(16) static uint8 g_vehicleObjs[8 * 0xC68];
static int8 g_buildingBytes[64], g_dummyBytes[64], g_objectBytes[16],
    g_pedBytes[8], g_vehicleBytes[8];
static FakePool g_buildingPool{g_buildingObjs, g_buildingBytes, 64, 0, false};
static FakePool g_dummyPool{g_dummyObjs, g_dummyBytes, 64, 0, false};
static FakePool g_objectPool{g_objectObjs, g_objectBytes, 16, 0, false};
static FakePool g_pedPool{g_pedObjs, g_pedBytes, 8, 0, false};
static FakePool g_vehiclePool{g_vehicleObjs, g_vehicleBytes, 8, 0, false};
FakePool* g_pBuildingPool asm("_ZN6CPools16ms_pBuildingPoolE") =
    &g_buildingPool;
FakePool* g_pDummyPool asm("_ZN6CPools13ms_pDummyPoolE") = &g_dummyPool;
FakePool* g_pObjectPool asm("_ZN6CPools14ms_pObjectPoolE") = &g_objectPool;
FakePool* g_pPedPool asm("_ZN6CPools11ms_pPedPoolE") = &g_pedPool;
FakePool* g_pVehiclePool asm("_ZN6CPools15ms_pVehiclePoolE") =
    &g_vehiclePool;

static std::vector<void*> g_entityAdded, g_entityDeleted;
static std::map<void*, CRect> g_boundRects;
static void FakeDelete(void* e) { g_entityDeleted.push_back(e); }
static void FakeAdd(void* e) { g_entityAdded.push_back(e); }
static CRect FakeBoundRect(void* e) { return g_boundRects[e]; }
static void* g_vtable[16] = {nullptr, reinterpret_cast<void*>(FakeDelete),
                             reinterpret_cast<void*>(FakeAdd)};
static int g_nextBuilding = 0, g_nextDummy = 0, g_nextObject = 0;

static CEntity* MakeEntity(int32 model, int32 type, int64 lod,
                           CRect rect) {
    uint8* base;
    int32 index;
    if (type == 5) {
        index = g_nextDummy++;
        base = g_dummyObjs + index * 0x60;
        g_dummyBytes[index] = 0;
    } else if (type == 4) {
        index = g_nextObject++;
        base = g_objectObjs + index * 0x220;
        g_objectBytes[index] = 0;
    } else {
        index = g_nextBuilding++;
        base = g_buildingObjs + index * 0x60;
        g_buildingBytes[index] = 0;
    }
    std::memset(base, 0, type == 4 ? 0x220 : 0x60);
    *reinterpret_cast<void***>(base) = g_vtable;
    *reinterpret_cast<int16*>(base + 0x32) = static_cast<int16>(model);
    *reinterpret_cast<int64*>(base + 0x50) = lod;
    base[0x5A] = static_cast<uint8>(type);
    g_boundRects[base] = rect;
    return reinterpret_cast<CEntity*>(base);
}

// ---- quad tree stub --------------------------------------------------
static std::map<CQuadTreeNode*, std::vector<void*>> g_quadItems;
static int g_quadAdds = 0, g_quadDeletes = 0;
CQuadTreeNode::CQuadTreeNode(const CRect& rect, int32 depth)
    : m_rect(rect), m_DataItems(nullptr), mp_Children{},
      m_Depth(depth), m_pad(0) {}
CQuadTreeNode::~CQuadTreeNode() { g_quadItems.erase(this); }
void* CQuadTreeNode::operator new(std::size_t size) {
    return ::operator new(size);
}
void CQuadTreeNode::operator delete(void* ptr) {
    ::operator delete(ptr);
}
void CQuadTreeNode::AddItem(void* item, const CRect&) {
    ++g_quadAdds;
    g_quadItems[this].push_back(item);
}
void CQuadTreeNode::DeleteItem(void* item) {
    ++g_quadDeletes;
    auto& items = g_quadItems[this];
    for (auto it = items.begin(); it != items.end(); ++it) {
        if (*it == item) {
            items.erase(it);
            break;
        }
    }
}
void CQuadTreeNode::ForAllMatching(
    const CVector2D& point,
    void (*callback)(const CVector2D&, void*)) {
    std::vector<void*> items = g_quadItems[this];
    for (void* item : items)
        callback(point, item);
}

// ---- streaming / game state ------------------------------------------
__attribute__((weak)) bool g_disableStreaming
    asm("_ZN10CStreaming19ms_disableStreamingE");
__attribute__((weak)) uint8 g_aInfoForModel[(25255 + 256) * 0x14]
    asm("_ZN10CStreaming16ms_aInfoForModelE");
int32 g_currArea asm("_ZN5CGame8currAreaE");
static float g_modelInfoStorage[10000][0x40 / 4];
__attribute__((weak)) void* g_modelInfoPtrs[10000]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");

static std::vector<std::pair<int32, int32>> g_requested;
static std::vector<int32> g_removed;
static std::vector<bool> g_loadAll;
__attribute__((weak)) void reqModel(int32 model, int32 flags)
    asm("_ZN10CStreaming12RequestModelEii");
__attribute__((weak)) void reqModel(int32 model, int32 flags) {
    g_requested.emplace_back(model, flags);
}
__attribute__((weak)) void remModel(int32 model)
    asm("_ZN10CStreaming11RemoveModelEi");
__attribute__((weak)) void remModel(int32 model) {
    g_removed.push_back(model);
}
__attribute__((weak)) void loadAllReq(bool arg)
    asm("_ZN10CStreaming22LoadAllRequestedModelsEb");
__attribute__((weak)) void loadAllReq(bool arg) {
    g_loadAll.push_back(arg);
}
static void ClearStreaming() {
    g_requested.clear();
    g_removed.clear();
    g_loadAll.clear();
}

// ---- file loader -----------------------------------------------------
__attribute__((weak)) char* CFileLoader::LoadLine(uint8** buffer,
                                                  int32& size) {
    static char line[512];
    if (size <= 0)
        return nullptr;
    int32 length = 0;
    while (length < size && (*buffer)[length] != '\n')
        ++length;
    std::memcpy(line, *buffer, length);
    line[length] = '\0';
    int32 advance = length < size ? length + 1 : length;
    *buffer += advance;
    size -= advance;
    return line;
}
__attribute__((weak)) CEntity* CFileLoader::LoadObjectInstance(
    const char* line) {
    int model, type, lod;
    float l, t, r, b;
    std::sscanf(line, "%d %d %d %f %f %f %f", &model, &type, &lod,
                &l, &t, &r, &b);
    return MakeEntity(model, type, lod, CRect{l, t, r, b});
}
__attribute__((weak)) CEntity* CFileLoader::LoadObjectInstance(
    CFileObjectInstance* instance, const char*) {
    return MakeEntity(instance->instanceIndex,
                      instance->areaCodeAndFlags,
                      instance->lodIndex,
                      CRect{instance->posx, instance->posy,
                            instance->posz, instance->quatx});
}
static std::vector<std::pair<int32, int32>> g_carGenerators;
__attribute__((weak)) void CFileLoader::LoadCarGenerator(
    CFileCarGenerator* generator, int32 area) {
    g_carGenerators.emplace_back(generator->m_modelID, area);
}

// ---- col accel -------------------------------------------------------
static bool g_cacheLoading = false;
static IplDef g_cachedDefs[256];
static std::vector<int32> g_setIplDefCalls;
__attribute__((weak)) bool isCache()
    asm("_ZN9CColAccel14isCacheLoadingEv");
__attribute__((weak)) bool isCache() { return g_cacheLoading; }
__attribute__((weak)) void setIplDef(int32 index, IplDef def)
    asm("_ZN9CColAccel9setIplDefEi6IplDef");
__attribute__((weak)) void setIplDef(int32 index, IplDef def) {
    g_setIplDefCalls.push_back(index);
    g_cachedDefs[index] = def;
}
__attribute__((weak)) IplDef getIplDef(int32 index)
    asm("_ZN9CColAccel9getIplDefEi");
__attribute__((weak)) IplDef getIplDef(int32 index) {
    return g_cachedDefs[index];
}

// ---- world / car generators / player ---------------------------------
static std::vector<void*> g_worldAdded, g_worldRemoved;
__attribute__((weak)) void worldAdd(CEntity* e)
    asm("_ZN6CWorld3AddEP7CEntity");
__attribute__((weak)) void worldAdd(CEntity* e) {
    g_worldAdded.push_back(e);
}
__attribute__((weak)) void worldRemove(CEntity* e)
    asm("_ZN6CWorld6RemoveEP7CEntity");
__attribute__((weak)) void worldRemove(CEntity* e) {
    g_worldRemoved.push_back(e);
}
static std::vector<int32> g_carGenRemoved;
void carGenRemove(uint8 ipl)
    asm("_ZN17CTheCarGenerators19RemoveCarGeneratorsEh");
void carGenRemove(uint8 ipl) { g_carGenRemoved.push_back(ipl); }

alignas(16) static uint8 g_ped[0x100];
alignas(16) static uint8 g_vehicle[0x100];
class CPed;
class CVehicle;
static bool g_hasPed = false, g_hasVehicle = false;
static int g_findPedCalls = 0;
CPed* FindPlayerPed(int32) {
    ++g_findPedCalls;
    return g_hasPed ? reinterpret_cast<CPed*>(g_ped) : nullptr;
}
CVehicle* FindPlayerVehicle(int32, bool) {
    return g_hasVehicle ? reinterpret_cast<CVehicle*>(g_vehicle)
                         : nullptr;
}

// ---- camera / menu / timer -------------------------------------------
uint8 TheCamera[16] asm("TheCamera");
uint8 FrontEndMenuManager[16] asm("FrontEndMenuManager");
static int32 g_fadeStatus = 1;
static int g_messageScreens = 0, g_timerSuspends = 0,
           g_timerResumes = 0;
__attribute__((weak)) int32 getFade(void*)
    asm("_ZN7CCamera19GetScreenFadeStatusEv");
__attribute__((weak)) int32 getFade(void*) { return g_fadeStatus; }
__attribute__((weak)) void messageScreen(void*, char* text, bool,
                                         bool)
    asm("_ZN12CMenuManager13MessageScreenEPcbb");
__attribute__((weak)) void messageScreen(void*, char* text, bool,
                                         bool) {
    CHECK(std::strcmp(text, "LOADCOL") == 0);
    ++g_messageScreens;
}
__attribute__((weak)) void timerSuspend()
    asm("_ZN6CTimer7SuspendEv");
__attribute__((weak)) void timerSuspend() { ++g_timerSuspends; }
__attribute__((weak)) void timerResume() asm("_ZN6CTimer6ResumeEv");
__attribute__((weak)) void timerResume() { ++g_timerResumes; }

// ---- mission cleanup / save-load -------------------------------------
struct MissionEntry {
    uint8 type;
    uint8 pad[3];
    int32 handle;
};
__attribute__((weak)) MissionEntry g_missionCleanUp[75]
    asm("_ZN11CTheScripts14MissionCleanUpE");

static std::vector<uint8> g_saved;
static std::vector<uint8> g_loadData;
static std::size_t g_loadPos = 0;
void saveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void saveData(void* data, int32 size) {
    const uint8* bytes = static_cast<const uint8*>(data);
    g_saved.insert(g_saved.end(), bytes, bytes + size);
}
void loadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void loadData(void* data, int32 size) {
    std::memcpy(data, g_loadData.data() + g_loadPos, size);
    g_loadPos += size;
}

int main() {
    g_vtable[10] = reinterpret_cast<void*>(FakeBoundRect);
    std::memset(g_buildingBytes, 0x80, sizeof(g_buildingBytes));
    std::memset(g_dummyBytes, 0x80, sizeof(g_dummyBytes));
    std::memset(g_objectBytes, 0x80, sizeof(g_objectBytes));
    std::memset(g_pedBytes, 0x80, sizeof(g_pedBytes));
    std::memset(g_vehicleBytes, 0x80, sizeof(g_vehicleBytes));
    for (int i = 0; i < 10000; ++i)
        g_modelInfoPtrs[i] = g_modelInfoStorage[i];

    // Initialise / AddIplSlot / FindIplSlot
    CIplStore::Initialise();
    CHECK(CIplStore::ms_pPool != nullptr);
    CHECK(CIplStore::ms_pPool->m_nSize == 256);
    CHECK(CIplStore::ms_pQuadTree != nullptr);
    CHECK(CIplStore::ms_pQuadTree->m_Depth == 3);
    CHECK(Near(CIplStore::ms_pQuadTree->m_rect.left, -3000.0f));
    CHECK(std::strcmp(CIplStore::GetIplName(0), "generic") == 0);
    CHECK(Def(0)->ignore);  // new slots start ignored
    CHECK(Def(0)->firstBuilding == 32767);
    CHECK(Def(0)->lastBuilding == -32768);
    CHECK(Def(0)->staticIplIndex == -1);
    CHECK(!Def(0)->loaded && !Def(0)->interior);
    int32 lae2 = CIplStore::AddIplSlot("lae2_stream");
    int32 lae2b = CIplStore::AddIplSlot("lae2_stream2");
    int32 genInt = CIplStore::AddIplSlot("gen_int1_stream");
    CHECK(lae2 == 1 && lae2b == 2 && genInt == 3);
    CHECK(CIplStore::FindIplSlot("LAE2_STREAM") == lae2);
    CHECK(CIplStore::FindIplSlot("nope") == -1);
    CIplStore::SetIsInterior(lae2, true);
    CHECK(Def(lae2)->interior);
    CIplStore::SetIsInterior(lae2, false);
    CHECK(CIplStore::FindRelatedIplSlot("DATA\\MAPS\\LA\\LAE2.IPL") ==
          lae2);
    CHECK(CIplStore::FindRelatedIplSlot("lae2.ipl") == -1);
    CHECK(CIplStore::FindRelatedIplSlot("DATA\\lae2") == -1);

    // SetupRelatedIpls, non-cache: prefix match hits both lae2*
    ClearStreaming();
    CEntity* entityArray[4] = {};
    int32 updated = CIplStore::SetupRelatedIpls(
        "DATA\\MAPS\\LA\\LAE2.IPL", 7, entityArray);
    CHECK(updated == 0);
    CHECK(Def(lae2)->staticIplIndex == 7);
    CHECK(Def(lae2b)->staticIplIndex == 7);  // prefix quirk
    CHECK(!Def(lae2)->ignore && !Def(lae2)->interior);
    CHECK(g_requested.size() == 2);
    CHECK(g_requested[0] == std::make_pair(lae2 + 25255, 8));
    CHECK(g_loadAll.size() == 1 && !g_loadAll[0]);
    ClearStreaming();
    updated = CIplStore::SetupRelatedIpls(
        "DATA\\MAPS\\GEN_INT1.IPL", 9, entityArray);
    CHECK(Def(genInt)->interior);  // interior name list
    CHECK(Def(genInt)->staticIplIndex == 9);
    CHECK(CIplStore::SetupRelatedIpls("nope", 0, entityArray) == 0);
    ClearStreaming();
    CIplStore::RemoveRelatedIpls(7);
    CHECK(g_removed.size() == 2);
    CHECK(g_removed[0] == lae2 + 25255);

    // Entity index arrays
    int32 arrayIndex = CIplStore::GetNewIplEntityIndexArray(4);
    CHECK(arrayIndex == 0);
    CHECK(CIplStore::GetIplEntityIndexArray(0) != nullptr);
    CEntity* lodEntity =
        MakeEntity(100, 1, -1, CRect{0, 0, 0, 0});
    CIplStore::GetIplEntityIndexArray(0)[0] = lodEntity;
    Def(lae2)->staticIplIndex = 0;

    // LoadIpl text, bounding box already set
    Def(lae2)->bb = CRect{-1000, 1000, 1000, -1000};
    const char* text =
        "# comment\n"
        "cars\n"
        "999 1 -1 0 0 0 0\n"
        "end\n"
        "inst\n"
        "101 1 0 -10 10 10 -10\n"
        "102 5 -1 -5 5 5 -5\n"
        "103 4 -1 0 0 0 0\n"
        "end\n";
    std::vector<uint8> textBuf(text, text + std::strlen(text));
    CHECK(CIplStore::LoadIpl(lae2, textBuf.data(),
                             static_cast<int32>(textBuf.size())));
    CHECK(Def(lae2)->loaded);
    CHECK(g_entityAdded.size() == 3);
    uint8* building = static_cast<uint8*>(
        static_cast<void*>(g_entityAdded[0]));
    CHECK(building[0x4A] == lae2);
    CHECK(*reinterpret_cast<CEntity**>(building + 0x50) ==
          lodEntity);
    CHECK(reinterpret_cast<uint8*>(lodEntity)[0x58] == 1);
    CHECK(Def(lae2)->firstBuilding ==
          static_cast<int16>(g_nextBuilding - 1));
    CHECK(Def(lae2)->lastBuilding ==
          static_cast<int16>(g_nextBuilding - 1));
    CHECK(Def(lae2)->firstDummy == 0 && Def(lae2)->lastDummy == 0);
    uint8* dummy =
        static_cast<uint8*>(static_cast<void*>(g_entityAdded[1]));
    CHECK(*reinterpret_cast<int64*>(dummy + 0x50) == 0);

    // IncludeEntity direct
    CEntity* extra = MakeEntity(104, 1, -1, CRect{0, 0, 0, 0});
    CIplStore::IncludeEntity(lae2, extra);
    CHECK(Def(lae2)->lastBuilding ==
          static_cast<int16>(g_nextBuilding - 1));

    // LoadIpl with empty bb: bounding-box path, large IPL
    int32 large = CIplStore::AddIplSlot("large_stream");
    g_modelInfoStorage[200][0x38 / 4] = 200.0f;  // > 150
    const char* bbText =
        "inst\n"
        "200 1 -1 -10 20 30 -40\n"
        "end\n";
    std::vector<uint8> bbBuf(bbText, bbText + std::strlen(bbText));
    int quadAddsBefore = g_quadAdds;
    CHECK(CIplStore::LoadIpl(large, bbBuf.data(),
                             static_cast<int32>(bbBuf.size())));
    CHECK(Def(large)->largeIpl);
    CHECK(Def(large)->loaded);
    CHECK(Near(Def(large)->bb.left, -10 - 350));
    CHECK(Near(Def(large)->bb.top, 20 + 350));
    CHECK(Near(Def(large)->bb.right, 30 + 350));
    CHECK(Near(Def(large)->bb.bottom, -40 - 350));
    CHECK(g_setIplDefCalls.back() == large);
    CHECK(g_quadAdds == quadAddsBefore + 1);

    // Small IPL margin 200
    int32 small = CIplStore::AddIplSlot("small_stream");
    const char* smallText = "inst\n201 1 -1 0 0 0 0\nend\n";
    std::vector<uint8> smallBuf(smallText,
                                smallText + std::strlen(smallText));
    CHECK(CIplStore::LoadIpl(small, smallBuf.data(),
                             static_cast<int32>(smallBuf.size())));
    CHECK(!Def(small)->largeIpl);
    CHECK(Near(Def(small)->bb.left, -200));
    CHECK(Near(Def(small)->bb.right, 200));

    // Binary LoadIpl with car generators
    int32 bin = CIplStore::AddIplSlot("bin_stream");
    Def(bin)->bb = CRect{-1000, 1000, 1000, -1000};
    std::vector<uint8> binBuf(0x200, 0);
    std::memcpy(binBuf.data(), "bnry", 4);
    auto put16 = [&](int off, int16 v) {
        std::memcpy(binBuf.data() + off, &v, 2);
    };
    auto put32 = [&](int off, uint32 v) {
        std::memcpy(binBuf.data() + off, &v, 4);
    };
    put16(4, 2);        // instance count
    put16(0x14, 1);     // car generator count
    put32(0x1C, 0x80);  // instance offset (low half of int64)
    put32(0x3C, 0x100); // car generator offset
    CFileObjectInstance inst{};
    inst.posx = -1; inst.posy = 2; inst.posz = 3; inst.quatx = -4;
    inst.instanceIndex = 300; inst.areaCodeAndFlags = 1;
    inst.lodIndex = -1;
    std::memcpy(binBuf.data() + 0x80, &inst, sizeof(inst));
    inst.instanceIndex = 301;
    inst.areaCodeAndFlags = 5;
    std::memcpy(binBuf.data() + 0x80 + 0x28, &inst, sizeof(inst));
    CFileCarGenerator carGen{};
    carGen.m_modelID = 411;
    std::memcpy(binBuf.data() + 0x100, &carGen, sizeof(carGen));
    std::size_t addedBefore = g_entityAdded.size();
    CHECK(CIplStore::LoadIpl(bin, binBuf.data(),
                             static_cast<int32>(binBuf.size())));
    CHECK(g_entityAdded.size() == addedBefore + 2);
    CHECK(g_carGenerators.size() == 1);
    CHECK(g_carGenerators[0] == std::make_pair(411, bin));
    // Input buffer offset was rewritten to an absolute pointer.
    uint64 rewritten;
    std::memcpy(&rewritten, binBuf.data() + 0x1C, 8);
    CHECK(rewritten ==
          reinterpret_cast<uint64>(binBuf.data() + 0x80));

    // RemoveIpl: buildings, dummies, object with dummy
    uint8* object = g_objectObjs;  // created by text load above
    CEntity* objectDummy =
        MakeEntity(105, 5, -1, CRect{0, 0, 0, 0});
    *reinterpret_cast<CEntity**>(object + 0x1E8) = objectDummy;
    g_worldAdded.clear();
    g_worldRemoved.clear();
    g_entityDeleted.clear();
    CIplStore::RemoveIpl(lae2);
    CHECK(!Def(lae2)->loaded);
    CHECK(g_worldAdded.size() == 1 &&
          g_worldAdded[0] == objectDummy);
    // building in range (1; extra has iplIndex 0) + object (1)
    // + dummy in range (1)
    CHECK(g_worldRemoved.size() == 3);
    CHECK(g_entityDeleted.size() == 3);
    CHECK(g_carGenRemoved.back() == lae2);

    // RemoveIplSlot / RemoveAllIpls / Shutdown
    ClearStreaming();
    g_aInfoForModel[(small + 25255) * 0x14 + 6] = 2;  // game req.
    CIplStore::RemoveAllIpls();
    for (int32 model : g_removed)
        CHECK(model != small + 25255);
    CHECK(!g_removed.empty());
    CIplStore::RemoveIplSlot(bin);
    CHECK(CIplStore::FindIplSlot("bin_stream") == -1);
    CIplStore::Shutdown();
    CHECK(CIplStore::ms_pPool == nullptr);
    CHECK(CIplStore::ms_pQuadTree == nullptr);

    // Fresh state for required/streaming logic
    CIplStore::Initialise();
    g_currArea = 0;
    g_hasPed = false;
    int32 ext = CIplStore::AddIplSlot("ext_stream");
    int32 interior = CIplStore::AddIplSlot("int_stream");
    Def(ext)->bb = CRect{-500, 500, 500, -500};
    Def(interior)->bb = CRect{-500, 500, 500, -500};
    Def(interior)->interior = true;
    CIplStore::ms_pQuadTree->AddItem(Def(ext), Def(ext)->bb);
    CIplStore::ms_pQuadTree->AddItem(Def(interior),
                                     Def(interior)->bb);

    // Outside interior: exterior full box, interior skipped
    CIplStore::SetIplsRequired(CVector(0, 0, 0), 0);
    CHECK(Def(ext)->required);
    CHECK(!Def(interior)->required);
    Def(ext)->required = false;
    // Inside interior, low z, same area: interior shrunk 140
    g_currArea = 1;
    CIplStore::SetIplsRequired(CVector(400, 0, 0), 1);
    CHECK(!Def(interior)->required);  // 400 > 500-140
    CIplStore::SetIplsRequired(CVector(300, 0, 0), 1);
    CHECK(Def(interior)->required);
    CHECK(Def(ext)->required);
    Def(ext)->required = Def(interior)->required = false;
    // High z inside interior: only interior callback
    CIplStore::SetIplsRequired(CVector(300, 0, 950), 1);
    CHECK(Def(interior)->required);
    CHECK(!Def(ext)->required);
    Def(interior)->required = false;
    // Cross-area: reduced box shrunk 160, interior must match
    CIplStore::SetIplsRequired(CVector(0, 0, 0), 2);
    CHECK(!Def(ext)->required);
    CHECK(Def(interior)->required);
    Def(interior)->required = false;
    g_currArea = 0;

    // Direct callbacks, NaN passes
    float nan = std::nanf("");
    SetIfIplIsRequired(CVector2D(nan, nan), Def(ext));
    CHECK(Def(ext)->required);
    Def(ext)->required = false;

    // LoadIpls: required request, unrequired removal, ignore
    Def(ext)->ignore = false;
    Def(interior)->ignore = false;
    Def(ext)->required = true;
    Def(ext)->loaded = false;
    Def(interior)->required = false;
    Def(interior)->loaded = true;
    Def(interior)->ignoreWhenDeleted = true;
    ClearStreaming();
    CIplStore::LoadIpls(CVector(10000, 10000, 0), false);
    // SetIplsRequired at far posn sets nothing new; ext was
    // already required, interior loaded+unrequired.
    CHECK(g_requested.size() == 1);
    CHECK(g_requested[0] == std::make_pair(ext + 25255, 0x18));
    CHECK(!Def(ext)->required);
    CHECK(g_removed.size() == 1 &&
          g_removed[0] == interior + 25255);
    CHECK(Def(interior)->ignore);  // ignoreWhenDeleted kicked in
    // Disabled streaming: no-op
    g_disableStreaming = true;
    ClearStreaming();
    Def(ext)->required = true;
    CIplStore::LoadIpls(CVector(0, 0, 0), false);
    CHECK(g_requested.empty() && Def(ext)->required);
    g_disableStreaming = false;
    Def(ext)->required = false;

    // Vehicle look-ahead + needed posn
    g_hasPed = true;
    g_ped[0x4B] = 0;
    g_hasVehicle = true;
    *reinterpret_cast<float*>(g_vehicle + 0x68) = 10.0f;  // x vel
    *reinterpret_cast<float*>(g_vehicle + 0x6C) = -1.0f;  // y vel
    Def(ext)->loaded = false;
    Def(ext)->ignore = false;
    ClearStreaming();
    // posn x=480 + min(10*80,40)=520 outside ext box; needed
    // posn at origin pulls it in.
    CIplStore::AddIplsNeededAtPosn(CVector(0, 0, 0));
    CIplStore::LoadIpls(CVector(480, 0, 0), false);
    CHECK(g_requested.size() == 1);
    // gCheckIplPosn cleared because arg2=false: second call at
    // far posn requests nothing.
    ClearStreaming();
    CIplStore::LoadIpls(CVector(10000, 10000, 0), false);
    CHECK(g_requested.empty());
    g_hasPed = g_hasVehicle = false;

    // Mission cleanup ped pulls reduced-box IPLs
    std::memset(g_missionCleanUp, 0, sizeof(g_missionCleanUp));
    uint8* missionPed = g_pedObjs;
    std::memset(missionPed, 0, 0x9C8);
    missionPed[0x4B] = 0;
    *reinterpret_cast<float*>(missionPed + 8) = 0.0f;
    *reinterpret_cast<float*>(missionPed + 12) = 0.0f;
    g_pedBytes[0] = 3;
    g_missionCleanUp[0].type = 2;
    g_missionCleanUp[0].handle = 3;  // index 0, generation 3
    Def(ext)->loaded = false;
    ClearStreaming();
    CIplStore::LoadIpls(CVector(10000, 10000, 0), true);
    CHECK(g_requested.size() == 1);
    std::memset(g_missionCleanUp, 0, sizeof(g_missionCleanUp));

    // EnsureIplsAreInMemory
    Def(ext)->bb = CRect{-500, 500, 500, -500};
    Def(ext)->ignore = false;
    g_aInfoForModel[(ext + 25255) * 0x14 + 0x10] = 0;
    g_fadeStatus = 0;
    ClearStreaming();
    int messagesBefore = g_messageScreens;
    CIplStore::EnsureIplsAreInMemory(CVector(0, 0, 0));
    CHECK(g_requested.size() == 1);
    CHECK(g_messageScreens == messagesBefore + 1);
    CHECK(g_loadAll.size() == 1 && g_loadAll[0]);
    CHECK(g_timerSuspends == g_timerResumes &&
          g_timerSuspends > 0);
    CHECK(!Def(ext)->required);
    // Status already loaded (1): no request
    g_aInfoForModel[(ext + 25255) * 0x14 + 0x10] = 1;
    ClearStreaming();
    CIplStore::EnsureIplsAreInMemory(CVector(0, 0, 0));
    CHECK(g_requested.empty());
    g_aInfoForModel[(ext + 25255) * 0x14 + 0x10] = 0;
    // Outside shrunk-190 box: required cleared, no request
    ClearStreaming();
    CIplStore::EnsureIplsAreInMemory(CVector(400, 0, 0));
    CHECK(g_requested.empty());
    CHECK(!Def(ext)->required);

    // RequestIpls / HaveIplsLoaded
    ClearStreaming();
    CIplStore::RequestIpls(CVector(0, 0, 0), 0);
    CHECK(g_requested.size() == 1);
    Def(ext)->loaded = false;
    Def(ext)->ignore = false;
    CHECK(!CIplStore::HaveIplsLoaded(CVector(0, 0, 0), 0));
    CHECK(!Def(ext)->required);  // cleared on the way out
    Def(ext)->ignore = true;
    CHECK(CIplStore::HaveIplsLoaded(CVector(0, 0, 0), 0));
    Def(ext)->ignore = false;
    Def(ext)->loaded = true;
    CHECK(CIplStore::HaveIplsLoaded(CVector(0, 0, 0), 0));

    // LoadAllRemainingIpls, non-cache then cache
    int32 remaining = CIplStore::AddIplSlot("remaining_stream");
    ClearStreaming();
    CIplStore::LoadAllRemainingIpls();
    CHECK(g_requested.size() == 1);
    CHECK(g_requested[0] ==
          std::make_pair(remaining + 25255, 0x18));
    CHECK(g_loadAll.size() == 1 && g_loadAll[0]);
    CHECK(g_removed.size() == 1);
    int32 cached = CIplStore::AddIplSlot("cached_stream");
    g_cachedDefs[cached] = *Def(cached);
    g_cachedDefs[cached].bb = CRect{-10, 10, 10, -10};
    g_cachedDefs[cached].loaded = true;
    g_cacheLoading = true;
    quadAddsBefore = g_quadAdds;
    ClearStreaming();
    CIplStore::LoadAllRemainingIpls();
    CHECK(g_requested.empty());
    CHECK(Near(Def(cached)->bb.left, -10));
    CHECK(!Def(cached)->loaded);  // forced false after restore
    CHECK(g_quadAdds == quadAddsBefore + 2);  // remaining + cached
    g_cacheLoading = false;

    // SetupRelatedIpls cache path + ppEntityArrayToUpdate count
    // is exercised through LoadIplBoundingBox below; here the
    // def restore + interior/static overwrite.
    int32 relCached = CIplStore::AddIplSlot("rel_stream");
    g_cachedDefs[relCached] = *Def(relCached);
    g_cachedDefs[relCached].bb = CRect{-20, 20, 20, -20};
    g_cacheLoading = true;
    ClearStreaming();
    CIplStore::SetupRelatedIpls("DATA\\REL.IPL", 5, entityArray);
    CHECK(Def(relCached)->staticIplIndex == 5);
    CHECK(Near(Def(relCached)->bb.left, -20));
    CHECK(g_requested.empty() && g_loadAll.empty());
    g_cacheLoading = false;

    // Ignore flag helpers
    ClearStreaming();
    CIplStore::RequestIplAndIgnore(ext);
    CHECK(g_requested[0] == std::make_pair(ext + 25255, 8));
    CHECK(Def(ext)->ignore && !Def(ext)->ignoreWhenDeleted);
    CIplStore::RemoveIplWhenFarAway(ext);
    CHECK(!Def(ext)->ignore && Def(ext)->ignoreWhenDeleted);
    CIplStore::RemoveIplAndIgnore(ext);
    CHECK(g_removed.back() == ext + 25255);
    CHECK(Def(ext)->ignore && !Def(ext)->ignoreWhenDeleted);
    CIplStore::EnableDynamicStreaming(ext, true);
    CHECK(!Def(ext)->ignore);
    CIplStore::EnableDynamicStreaming(ext, false);
    CHECK(Def(ext)->ignore);

    // Save / Load
    Def(ext)->loaded = true;
    Def(ext)->ignore = true;
    Def(interior)->loaded = true;
    Def(interior)->ignore = false;
    g_saved.clear();
    CHECK(CIplStore::Save());
    CHECK(g_saved.size() == 4 + 255);
    int32 savedCount;
    std::memcpy(&savedCount, g_saved.data(), 4);
    CHECK(savedCount == 256);
    CHECK(g_saved[4 + ext - 1] == 1);
    CHECK(g_saved[4 + interior - 1] == 0);
    // Load: ext byte 0 but loaded+ignored -> remove+ignore;
    // interior byte 1 -> request+ignore.
    g_loadData.assign(4 + 255, 0);
    g_loadData[4 + interior - 1] = 1;
    g_loadPos = 0;
    ClearStreaming();
    CHECK(CIplStore::Load());
    CHECK(g_removed.size() == 1 &&
          g_removed[0] == ext + 25255);
    CHECK(g_requested.size() == 1 &&
          g_requested[0] == std::make_pair(interior + 25255, 8));
    CHECK(Def(interior)->ignore);

    CIplStore::Shutdown();
    if (failures == 0)
        std::printf("test_ipl_store: all checks passed\n");
    return failures ? 1 : 0;
}
