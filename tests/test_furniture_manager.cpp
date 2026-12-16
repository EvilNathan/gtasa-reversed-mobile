// Host tests for FurnitureManager_c. No device, no game
// process. List_c (already reversed, Fx/FxList.cpp) is stubbed
// weak at the front, out-of-line, with faithful semantics; the
// unreversed base ListItem_c gets a strong inert recording
// fake, and the unreversed externals (FurnitureGroup_c,
// FurnitureSubGroup_c, CFileMgr, CFileLoader, CModelInfo,
// globals) get strong recording fakes with the original
// mangled names.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "../source/game/Buildings/FurnitureManager.h"

static int failures = 0;
#define CHECK(cond)                                             \
    do {                                                        \
        if (!(cond)) {                                          \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, \
                        #cond);                                 \
            ++failures;                                         \
        }                                                       \
    } while (0)

// ---- fake state ----------------------------------------------------
static int g_listCtor, g_listDtor, g_listItemCtor, g_listItemDtor;
static int g_groupInit;
static std::vector<std::vector<int32>> g_addSubGroup;
static std::vector<FurnitureGroup_c*> g_addSubGroupSelf;
struct AddFurnCall {
    FurnitureSubGroup_c* self;
    int32 model, ref, a, b, c;
};
static std::vector<AddFurnCall> g_addFurniture;
alignas(16) static char g_furnitureSentinelBuf[sizeof(Furniture_c)];
static Furniture_c* const g_furnitureSentinel =
    reinterpret_cast<Furniture_c*>(g_furnitureSentinelBuf);
static int32 g_subGetFurnitureId, g_subGetRandomRating;
static std::vector<std::string> g_lines;
static std::size_t g_linePos;
static std::string g_openName, g_openMode;
static int g_closeFile;
static bool g_modelFound = true;

// ---- weak stubs: already reversed (List_c) -------------------------
__attribute__((weak)) List_c::List_c()
    : m_head(nullptr), m_tail(nullptr), m_numItems(0) {
    ++g_listCtor;
}
__attribute__((weak)) List_c::~List_c() { ++g_listDtor; }
__attribute__((weak)) int32 List_c::AddItem(ListItem_c* item) {
    ListItem_c* oldHead = m_head;
    m_head = item;
    item->m_prev = nullptr;
    item->m_next = oldHead;
    if (oldHead)
        oldHead->m_prev = item;
    else
        m_tail = item;
    return m_numItems++;
}
__attribute__((weak)) int32 List_c::RemoveAll() {
    m_numItems = 0;
    m_head = nullptr;
    m_tail = nullptr;
    return 0;
}

// ---- strong inert base: ListItem_c (not yet reversed) --------------
ListItem_c::ListItem_c() : m_prev(nullptr), m_next(nullptr) {
    ++g_listItemCtor;
}
ListItem_c::~ListItem_c() { ++g_listItemDtor; }

// ---- strong recording fakes: unreversed externals ------------------
int32 FurnitureGroup_c::Init() {
    ++g_groupInit;
    return 1;
}
uint8 FurnitureGroup_c::AddSubGroup(int32 id, int32 a, int32 b,
                                    int32 c, int32 d, uint8 e,
                                    uint8 f, uint8 g) {
    g_addSubGroupSelf.push_back(this);
    g_addSubGroup.push_back({id, a, b, c, d, e, f, g});
    // Materialise the subgroup so later ITEM lines find it.
    auto* sub = new FurnitureSubGroup_c();
    sub->m_id = id;
    m_subGroupList.AddItem(sub);
    return 1;
}
uint8 FurnitureSubGroup_c::AddFurniture(uint16 modelIndex,
                                        int16 refId, uint8 a,
                                        uint8 b, uint8 c) {
    g_addFurniture.push_back({this, modelIndex, refId, a, b, c});
    return 1;
}
Furniture_c* FurnitureSubGroup_c::GetFurniture(int16 id,
                                               uint8 rating) {
    g_subGetFurnitureId = id;
    CHECK(rating == 7);
    return g_furnitureSentinel;
}
int32 FurnitureSubGroup_c::GetRandomId(uint8 rating) {
    g_subGetRandomRating = rating;
    return 42;
}

uint64 CFileMgr_OpenFile(const char* name, const char* mode)
    asm("_ZN8CFileMgr8OpenFileEPKcS1_");
uint64 CFileMgr_OpenFile(const char* name, const char* mode) {
    g_openName = name;
    g_openMode = mode;
    g_linePos = 0;
    return 0xF11E;
}
void CFileMgr_CloseFile(uint64 file)
    asm("_ZN8CFileMgr9CloseFileEy");
void CFileMgr_CloseFile(uint64 file) {
    CHECK(file == 0xF11E);
    ++g_closeFile;
}
char* CFileLoader_LoadLine(uint64 file)
    asm("_ZN11CFileLoader8LoadLineEy");
char* CFileLoader_LoadLine(uint64) {
    if (g_linePos >= g_lines.size())
        return nullptr;
    return g_lines[g_linePos++].data();
}
void* CModelInfo_GetModelInfo(const char* name, int32* index)
    asm("_ZN10CModelInfo12GetModelInfoEPKcPi");
void* CModelInfo_GetModelInfo(const char* name, int32* index) {
    if (!g_modelFound || std::strcmp(name, "nomodel") == 0)
        return nullptr;
    *index = 1234;
    return reinterpret_cast<void*>(0x1);
}

// Globals the manager TU references (buffer, not constructed
// through a C++ ctor — the original has no C1 to call).
alignas(16) char g_furnitureManBuf[sizeof(FurnitureManager_c)]
    asm("g_furnitureMan");
uint16 g_currSubGroupId = 0xBEEF;
uint16 g_currFurnitureId = 0xCAFE;

void ConstructManager(FurnitureManager_c* mgr)
    asm("_ZN18FurnitureManager_cC2Ev");
void DestructManager(FurnitureManager_c* mgr)
    asm("_ZN18FurnitureManager_cD2Ev");

static FurnitureManager_c* MakeManager() {
    void* mem = new unsigned char[sizeof(FurnitureManager_c)];
    std::memset(mem, 0xAA, sizeof(FurnitureManager_c));
    auto* mgr = static_cast<FurnitureManager_c*>(mem);
    ConstructManager(mgr);
    return mgr;
}

int main() {
    // Ctor: 9 group lists + pool list, 512 entity bases; the
    // rest of each entity stays untouched (0xAA fill).
    FurnitureManager_c* mgr = MakeManager();
    CHECK(g_listCtor == 10);
    CHECK(g_listItemCtor == 512);
    CHECK(mgr->m_furnitureEntityPool.m_head == nullptr);
    CHECK(mgr->m_groups[8].m_subGroupList.m_numItems == 0);
    CHECK(mgr->m_furnitureEntities[0].m_prev == nullptr);
    CHECK(reinterpret_cast<unsigned char*>(
              &mgr->m_furnitureEntities[0].m_pData)[0] == 0xAA);

    // GetGroupId / GetSubGroupId mappings, incl. quirks.
    char buf[64];
    auto groupId = [&](const char* s) {
        std::strcpy(buf, s);
        return mgr->GetGroupId(buf);
    };
    auto subId = [&](const char* s) {
        std::strcpy(buf, s);
        return mgr->GetSubGroupId(buf);
    };
    CHECK(groupId("IT_SHOP") == 0);
    CHECK(groupId("IT_OFFICE") == 1);
    CHECK(groupId("IT_LOUNGE") == 2);
    CHECK(groupId("IT_BEDROOM") == 3);
    CHECK(groupId("IT_KITCHEN") == 4);
    CHECK(groupId("IT_MISC") == 8); // quirk: 5..7 unnamed
    CHECK(groupId("IT_NOPE") == -1);
    CHECK(subId("SHOP_UNIT1_L") == 0);
    CHECK(subId("SHOP_LIGHTS") == 14);
    CHECK(subId("OFFICE_DESKS") == 0);
    CHECK(subId("OFFICE_FILINGCABS") == 3);
    CHECK(subId("LOUNGE_SOFAS") == 0);
    CHECK(subId("LOUNGE_CONSOLES") == 9);
    CHECK(subId("BEDROOM_BEDS") == 0);
    CHECK(subId("BEDROOM_WARDROBES") == 3);
    CHECK(subId("KITCHEN_UNIT_L") == 0);
    CHECK(subId("KITCHEN_TVS") == 10);
    CHECK(subId("MISC_PLANTS") == 0);
    CHECK(subId("MISC_CLOTHES") == 6);
    CHECK(subId("MISC_NOPE") == -1);

    // Lookup: empty group, then two subgroups (ids 3, 5).
    CHECK(mgr->GetFurniture(2, 3, 1, 7) == nullptr);
    CHECK(mgr->GetRandomId(2, 3, 7) == -1);
    auto* subA = new FurnitureSubGroup_c();
    subA->m_id = 3;
    auto* subB = new FurnitureSubGroup_c();
    subB->m_id = 5;
    mgr->m_groups[2].m_subGroupList.AddItem(subA);
    mgr->m_groups[2].m_subGroupList.AddItem(subB);
    CHECK(mgr->GetFurniture(2, 3, 99, 7) ==
          g_furnitureSentinel);
    CHECK(g_subGetFurnitureId == 99);
    CHECK(mgr->GetFurniture(2, 4, 1, 7) == nullptr);
    CHECK(mgr->GetRandomId(2, 5, 9) == 42);
    CHECK(g_subGetRandomRating == 9);
    CHECK(mgr->GetRandomId(2, 4, 9) == -1);

    // Exit: every list cleared, nothing deleted.
    auto* furn = new Furniture_c();
    subA->m_furnitureList.AddItem(furn);
    mgr->m_furnitureEntityPool.AddItem(
        &mgr->m_furnitureEntities[0]);
    mgr->Exit();
    CHECK(mgr->m_furnitureEntityPool.m_numItems == 0);
    CHECK(mgr->m_groups[2].m_subGroupList.m_head == nullptr);
    CHECK(subA->m_furnitureList.m_numItems == 0);
    CHECK(furn->m_next == nullptr); // item itself untouched

    // Init with an empty data file: globals zeroed, 512
    // entities prepended (head = entity 511), 9 group inits.
    g_lines.clear();
    CHECK(mgr->Init() == 1);
    CHECK(g_currSubGroupId == 0 && g_currFurnitureId == 0);
    CHECK(g_groupInit == 9);
    CHECK(mgr->m_furnitureEntityPool.m_numItems == 512);
    CHECK(mgr->m_furnitureEntityPool.m_head ==
          static_cast<ListItem_c*>(
              &mgr->m_furnitureEntities[511]));
    CHECK(mgr->m_furnitureEntityPool.m_tail ==
          static_cast<ListItem_c*>(&mgr->m_furnitureEntities[0]));
    CHECK(g_openName == "data\\furnitur.dat");
    CHECK(g_openMode == "rb");
    CHECK(g_closeFile == 1); // closed even with no lines

    // LoadFurniture: comment/blank/unknown lines skipped,
    // GROUP/SUBGROUP/ITEM parsed, arg shuffle preserved,
    // unknown model skipped.
    g_lines = {
        "# comment",
        "",
        "WAT: something",
        "GROUP: IT_LOUNGE",
        "SUBGROUP: LOUNGE_SOFAS 10 11 12 13 14 15 16",
        "ITEM: sofa1 20 21 22 23",
        "ITEM: nomodel 1 2 3 4",
        "GROUP: IT_MISC",
        "SUBGROUP: MISC_RUGS 1 2 3 4 5 6 7",
    };
    mgr->LoadFurniture();
    CHECK(g_closeFile == 2);
    CHECK(g_addSubGroup.size() == 2);
    CHECK(g_addSubGroupSelf[0] == &mgr->m_groups[2]);
    // id 0 (LOUNGE_SOFAS), ints 10..13, bool8s = 15,16,14
    CHECK(g_addSubGroup[0] ==
          (std::vector<int32>{0, 10, 11, 12, 13, 15, 16, 14}));
    CHECK(g_addSubGroupSelf[1] == &mgr->m_groups[8]);
    CHECK(g_addSubGroup[1] ==
          (std::vector<int32>{2, 1, 2, 3, 4, 6, 7, 5}));
    CHECK(g_addFurniture.size() == 1); // nomodel skipped
    CHECK(g_addFurniture[0].model == 1234);
    CHECK(g_addFurniture[0].ref == 20);
    CHECK(g_addFurniture[0].a == 21);
    CHECK(g_addFurniture[0].b == 22);
    CHECK(g_addFurniture[0].c == 23);

    // ITEM with no SUBGROUP yet: subGroupId stays -1 and every
    // subgroup with id -1 gets the item (no break, quirk).
    FurnitureManager_c* mgr2 = MakeManager();
    auto* dupA = new FurnitureSubGroup_c();
    dupA->m_id = -1;
    auto* dupB = new FurnitureSubGroup_c();
    dupB->m_id = -1;
    mgr2->m_groups[0].m_subGroupList.AddItem(dupA);
    mgr2->m_groups[0].m_subGroupList.AddItem(dupB);
    g_addFurniture.clear();
    g_lines = {"GROUP: IT_SHOP", "ITEM: thing 5 6 7 8"};
    mgr2->LoadFurniture();
    CHECK(g_addFurniture.size() == 2);

    // Dtor: pool + 9 group lists, 512 entity bases.
    int ld = g_listDtor, lid = g_listItemDtor;
    DestructManager(mgr2);
    CHECK(g_listDtor == ld + 10);
    CHECK(g_listItemDtor == lid + 512);
    delete[] reinterpret_cast<unsigned char*>(mgr2);
    DestructManager(mgr);
    delete[] reinterpret_cast<unsigned char*>(mgr);

    if (failures == 0)
        std::printf("test_furniture_manager: all checks "
                    "passed\n");
    return failures ? 1 : 0;
}
