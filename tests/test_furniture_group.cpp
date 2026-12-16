// Host tests for FurnitureGroup_c. No device, no game
// process. List_c (already reversed, Fx/FxList.cpp) is
// stubbed weak at the front, out-of-line, with faithful
// semantics; the not-yet-reversed base ListItem_c and the
// not-yet-reversed FurnitureSubGroup_c methods get strong
// inert/recording fakes; the pool globals are defined here.
#undef NDEBUG
#include <cstdio>
#include <vector>

#include "../source/game/Buildings/FurnitureGroup.h"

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
struct SubCall {
    FurnitureSubGroup_c* self;
    int32 a, b, c, d, e;
};
static std::vector<SubCall> g_subAddFurniture;
static std::vector<SubCall> g_subGetFurniture;
static std::vector<SubCall> g_subGetRandomId;
static uint8 g_subAddReturn = 1;
alignas(16) static char g_furnitureBuf[sizeof(Furniture_c)];
static Furniture_c* const g_furnitureSentinel =
    reinterpret_cast<Furniture_c*>(g_furnitureBuf);

// ---- weak stubs: already reversed (List_c) -------------------------
__attribute__((weak)) List_c::List_c()
    : m_head(nullptr), m_tail(nullptr), m_numItems(0) {}
__attribute__((weak)) List_c::~List_c() {}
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
ListItem_c::ListItem_c() : m_prev(nullptr), m_next(nullptr) {}
ListItem_c::~ListItem_c() {}

// ---- strong recording fakes: FurnitureSubGroup_c (unreversed) ------
uint8 FurnitureSubGroup_c::AddFurniture(uint16 modelIndex,
                                        int16 refId, uint8 width,
                                        uint8 depth,
                                        uint8 rating) {
    g_subAddFurniture.push_back(
        {this, modelIndex, refId, width, depth, rating});
    return g_subAddReturn;
}
Furniture_c* FurnitureSubGroup_c::GetFurniture(int16 id,
                                               uint8 rating) {
    g_subGetFurniture.push_back({this, id, rating, 0, 0, 0});
    return g_furnitureSentinel;
}
int32 FurnitureSubGroup_c::GetRandomId(uint8 rating) {
    g_subGetRandomId.push_back({this, rating, 0, 0, 0, 0});
    return 42;
}

// ---- pool globals (defined by the game in the original) ------------
uint16 g_currSubGroupId;
FurnitureSubGroup_c g_subGroupStore[128];

static void ResetPool(FurnitureGroup_c& group) {
    group.m_subGroupList.m_head = nullptr;
    group.m_subGroupList.m_tail = nullptr;
    group.m_subGroupList.m_numItems = 0;
    g_currSubGroupId = 0;
    for (auto& sub : g_subGroupStore) {
        sub.m_prev = nullptr;
        sub.m_next = nullptr;
        sub.m_id = -999;
        sub.m_furnitureList.m_head = nullptr;
        sub.m_furnitureList.m_tail = nullptr;
        sub.m_furnitureList.m_numItems = 0;
        sub.m_onWindowTile = sub.m_isTall = sub.m_isStealable = 0;
    }
    g_subAddFurniture.clear();
    g_subGetFurniture.clear();
    g_subGetRandomId.clear();
    g_subAddReturn = 1;
}

int main() {
    FurnitureGroup_c group;

    // Init: returns 1, clears nothing (quirk).
    ResetPool(group);
    CHECK(group.AddSubGroup(5, 1, 2, 3, 4, 1, 0, 1) == 1);
    CHECK(group.Init() == 1);
    CHECK(group.m_subGroupList.m_numItems == 1);
    CHECK(group.m_subGroupList.m_head == &g_subGroupStore[0]);

    // AddSubGroup: pool slot, fields, prepend order.
    ResetPool(group);
    CHECK(group.AddSubGroup(7, 10, 20, 30, 40, 1, 0, 1) == 1);
    CHECK(g_currSubGroupId == 1);
    CHECK(g_subGroupStore[0].m_id == 7);
    CHECK(g_subGroupStore[0].m_onWindowTile == 1);
    CHECK(g_subGroupStore[0].m_isTall == 0);
    CHECK(g_subGroupStore[0].m_isStealable == 1);
    CHECK(group.AddSubGroup(7, 0, 0, 0, 0, 0, 1, 0) == 1);
    CHECK(group.m_subGroupList.m_head == &g_subGroupStore[1]);
    CHECK(group.m_subGroupList.m_tail == &g_subGroupStore[0]);
    CHECK(group.m_subGroupList.m_numItems == 2);

    // AddSubGroup quirk: slot not reset, stale furniture
    // list survives reuse.
    ResetPool(group);
    g_subGroupStore[0].m_furnitureList.m_head =
        reinterpret_cast<ListItem_c*>(g_furnitureSentinel);
    g_subGroupStore[0].m_furnitureList.m_numItems = 9;
    CHECK(group.AddSubGroup(3, 0, 0, 0, 0, 0, 0, 0) == 1);
    CHECK(g_subGroupStore[0].m_furnitureList.m_numItems == 9);
    CHECK(g_subGroupStore[0].m_furnitureList.m_head ==
          reinterpret_cast<ListItem_c*>(g_furnitureSentinel));

    // AddSubGroup cap: 128 slots, then 0 and no advance.
    ResetPool(group);
    for (int32 i = 0; i < 128; ++i)
        CHECK(group.AddSubGroup(i, 0, 0, 0, 0, 0, 0, 0) == 1);
    CHECK(g_currSubGroupId == 128);
    CHECK(group.AddSubGroup(200, 0, 0, 0, 0, 1, 1, 1) == 0);
    CHECK(g_currSubGroupId == 128);
    CHECK(group.m_subGroupList.m_numItems == 128);

    // GetFurniture/GetRandomId: first match only, args
    // forwarded; no match -> nullptr / -1.
    ResetPool(group);
    group.AddSubGroup(7, 0, 0, 0, 0, 0, 0, 0); // slot 0
    group.AddSubGroup(8, 0, 0, 0, 0, 0, 0, 0); // slot 1
    group.AddSubGroup(7, 0, 0, 0, 0, 0, 0, 0); // slot 2, head
    CHECK(group.GetFurniture(7, -3, 4) == g_furnitureSentinel);
    CHECK(g_subGetFurniture.size() == 1);
    CHECK(g_subGetFurniture[0].self == &g_subGroupStore[2]);
    CHECK(g_subGetFurniture[0].a == -3);
    CHECK(g_subGetFurniture[0].b == 4);
    CHECK(group.GetFurniture(99, 0, 0) == nullptr);
    CHECK(g_subGetFurniture.size() == 1);
    CHECK(group.GetRandomId(8, 6) == 42);
    CHECK(g_subGetRandomId.size() == 1);
    CHECK(g_subGetRandomId[0].self == &g_subGroupStore[1]);
    CHECK(g_subGetRandomId[0].a == 6);
    CHECK(group.GetRandomId(99, 0) == -1);
    CHECK(g_subGetRandomId.size() == 1);

    // AddFurniture: every match called, returns 1 even when
    // subgroups return 0 or nothing matches (quirk).
    g_subAddReturn = 0;
    CHECK(group.AddFurniture(7, 123, -1, 2, 3, 4) == 1);
    CHECK(g_subAddFurniture.size() == 2);
    CHECK(g_subAddFurniture[0].self == &g_subGroupStore[2]);
    CHECK(g_subAddFurniture[1].self == &g_subGroupStore[0]);
    CHECK(g_subAddFurniture[0].a == 123);
    CHECK(g_subAddFurniture[0].b == -1);
    CHECK(g_subAddFurniture[0].c == 2);
    CHECK(g_subAddFurniture[0].d == 3);
    CHECK(g_subAddFurniture[0].e == 4);
    CHECK(group.AddFurniture(99, 1, 1, 1, 1, 1) == 1);
    CHECK(g_subAddFurniture.size() == 2);

    // Exit: clears each furniture list and the subgroup
    // list, deletes nothing, counter not rewound.
    g_subGroupStore[2].m_furnitureList.m_numItems = 5;
    g_subGroupStore[0].m_furnitureList.m_numItems = 6;
    group.Exit();
    CHECK(g_subGroupStore[2].m_furnitureList.m_numItems == 0);
    CHECK(g_subGroupStore[0].m_furnitureList.m_numItems == 0);
    CHECK(group.m_subGroupList.m_head == nullptr);
    CHECK(group.m_subGroupList.m_tail == nullptr);
    CHECK(group.m_subGroupList.m_numItems == 0);
    CHECK(g_currSubGroupId == 3);
    // Item links untouched by RemoveAll (leaked, not unlinked).
    CHECK(g_subGroupStore[2].m_next == &g_subGroupStore[1]);
    group.Exit(); // empty list: safe no-op
    CHECK(group.m_subGroupList.m_numItems == 0);

    if (failures == 0)
        std::printf("test_furniture_group: all checks passed\n");
    return failures == 0 ? 0 : 1;
}
