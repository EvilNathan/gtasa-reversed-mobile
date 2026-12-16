// Host tests for FurnitureSubGroup_c. No device, no game
// process. List_c (already reversed, Fx/FxList.cpp) is
// stubbed weak at the front, out-of-line, with faithful
// semantics; the not-yet-reversed base ListItem_c gets a
// strong inert fake; the pool globals and the model-info
// table are defined here (fake model/col buffers).
#undef NDEBUG
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "../source/game/Buildings/FurnitureSubGroup.h"

static int failures = 0;
#define CHECK(cond)                                             \
    do {                                                        \
        if (!(cond)) {                                          \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, \
                        #cond);                                 \
            ++failures;                                         \
        }                                                       \
    } while (0)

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
__attribute__((weak)) int32 List_c::GetNumItems() {
    return m_numItems;
}
__attribute__((weak)) ListItem_c*
List_c::GetItemOffset(uint8 fromHead, int32 offset) {
    ListItem_c* item = fromHead ? m_head : m_tail;
    for (int32 i = 0; i < offset && item; ++i)
        item = fromHead ? item->m_next : item->m_prev;
    return item;
}

// ---- strong inert base: ListItem_c (not yet reversed) --------------
ListItem_c::ListItem_c() : m_prev(nullptr), m_next(nullptr) {}
ListItem_c::~ListItem_c() {}

// ---- pool globals (defined by the game in the original) ------------
uint16 g_currFurnitureId;
Furniture_c g_furnitureStore[256];

// ---- fake CModelInfo::ms_modelInfoPtrs ------------------------------
// Same mangled symbol as ModelInfo/ModelInfo.h declares
// (CBaseModelInfo *[20000]); only +0x30 (m_pColModel) and the
// col box floats at +0x00/+0x0C are touched by the bodies.
class CBaseModelInfo;
class CModelInfo {
public:
    static CBaseModelInfo* ms_modelInfoPtrs[20000];
};
CBaseModelInfo* CModelInfo::ms_modelInfoPtrs[20000];

alignas(16) static char g_modelBuf[0x38];
alignas(16) static char g_colBuf[0x38];

static void SetModelBox(uint16 modelIndex, float minX,
                        float minY, float maxX, float maxY) {
    std::memset(g_modelBuf, 0, sizeof(g_modelBuf));
    std::memset(g_colBuf, 0, sizeof(g_colBuf));
    *reinterpret_cast<void**>(g_modelBuf + 0x30) = g_colBuf;
    float* box = reinterpret_cast<float*>(g_colBuf);
    box[0] = minX; // m_vecMin.x
    box[1] = minY; // m_vecMin.y
    box[3] = maxX; // m_vecMax.x
    box[4] = maxY; // m_vecMax.y
    CModelInfo::ms_modelInfoPtrs[modelIndex] =
        reinterpret_cast<CBaseModelInfo*>(g_modelBuf);
}

// Predict the index the bodies draw for `count` after
// srand(seed), then rewind so the body draws the same rand().
static int32 PredictIndex(unsigned seed, int32 count) {
    std::srand(seed);
    int32 index = static_cast<int32>(
        static_cast<float>(std::rand() & 0xFFFF) *
        (1.0f / 65536.0f) * static_cast<float>(count));
    std::srand(seed);
    return index;
}

static Furniture_c g_items[6];

static void LinkItems(FurnitureSubGroup_c& sub, int32 count) {
    for (int32 i = 0; i < count; ++i) {
        g_items[i].m_prev = i ? &g_items[i - 1] : nullptr;
        g_items[i].m_next =
            i + 1 < count ? &g_items[i + 1] : nullptr;
    }
    sub.m_furnitureList.m_head = count ? &g_items[0] : nullptr;
    sub.m_furnitureList.m_tail =
        count ? &g_items[count - 1] : nullptr;
    sub.m_furnitureList.m_numItems = count;
}

static void ResetSub(FurnitureSubGroup_c& sub) {
    sub.m_prev = sub.m_next = nullptr;
    sub.m_id = 0;
    sub.m_onWindowTile = sub.m_isTall = sub.m_isStealable = 0;
    LinkItems(sub, 0);
    g_currFurnitureId = 0;
    for (auto& item : g_items) {
        item.m_modelIndex = 0;
        item.m_refId = 0;
        item.m_ratingMin = item.m_ratingMax = 0;
    }
}

int main() {
    FurnitureSubGroup_c sub;

    // GetFurniture id >= 0: first refId match, rating
    // ignored; no match / empty -> nullptr.
    ResetSub(sub);
    LinkItems(sub, 4);
    g_items[0].m_refId = 5;
    g_items[1].m_refId = 7;
    g_items[2].m_refId = 7;
    g_items[3].m_refId = 0;
    CHECK(sub.GetFurniture(7, 0) == &g_items[1]);
    CHECK(sub.GetFurniture(7, 200) == &g_items[1]);
    CHECK(sub.GetFurniture(0, 0) == &g_items[3]);
    CHECK(sub.GetFurniture(9, 0) == nullptr);
    ResetSub(sub);
    CHECK(sub.GetFurniture(5, 0) == nullptr);

    // Filtered random pick: only ratingMin <= rating <=
    // ratingMax items count (items 1, 3, 4 for rating 5).
    ResetSub(sub);
    LinkItems(sub, 5);
    const uint8 mins[5] = {0, 3, 6, 5, 1};
    const uint8 maxs[5] = {4, 5, 9, 5, 10};
    for (int32 i = 0; i < 5; ++i) {
        g_items[i].m_refId = static_cast<int16>(100 + i);
        g_items[i].m_ratingMin = mins[i];
        g_items[i].m_ratingMax = maxs[i];
    }
    const int32 matchIdx[3] = {1, 3, 4};
    for (unsigned seed = 1; seed <= 20; ++seed) {
        int32 pick = PredictIndex(seed, 3);
        CHECK(sub.GetFurniture(-1, 5) ==
              &g_items[matchIdx[pick]]);
        int32 pick2 = PredictIndex(seed, 3);
        CHECK(sub.GetRandomId(5) == 100 + matchIdx[pick2]);
    }
    // No matches: nullptr / -1, but rand() still consumed.
    std::srand(77);
    int32 first = std::rand();
    int32 second = std::rand();
    (void)first;
    std::srand(77);
    CHECK(sub.GetFurniture(-1, 200) == nullptr);
    CHECK(std::rand() == second);
    CHECK(sub.GetRandomId(200) == -1);
    ResetSub(sub);
    CHECK(sub.GetFurniture(-1, 5) == nullptr);
    CHECK(sub.GetRandomId(5) == -1);

    // Rating 0xFF: any item, via GetItemOffset(1, index).
    ResetSub(sub);
    LinkItems(sub, 4);
    for (int32 i = 0; i < 4; ++i)
        g_items[i].m_refId = static_cast<int16>(-10 - i);
    for (unsigned seed = 1; seed <= 20; ++seed) {
        int32 pick = PredictIndex(seed, 4);
        CHECK(sub.GetFurniture(-2, 0xFF) == &g_items[pick]);
        int32 pick2 = PredictIndex(seed, 4);
        // Sign-extended refId (ldrsh).
        CHECK(sub.GetRandomId(0xFF) == -10 - pick2);
    }
    ResetSub(sub);
    CHECK(sub.GetFurniture(-1, 0xFF) == nullptr);
    // GetRandomId(0xFF) on an empty list dereferences
    // nullptr in the original (quirk kept); not called here.

    // AddFurniture, not stealable: size = max + 0.5, min
    // ignored; width/depth = trunc + (frac >= 0.02f).
    ResetSub(sub);
    sub.m_onWindowTile = 1;
    sub.m_isTall = 0;
    sub.m_isStealable = 0;
    SetModelBox(1234, -99.0f, -99.0f, 1.51f, 2.53f);
    CHECK(sub.AddFurniture(1234, -3, 2, 6, 45) == 1);
    CHECK(g_currFurnitureId == 1);
    Furniture_c& added = g_furnitureStore[0];
    CHECK(sub.m_furnitureList.m_head == &added);
    CHECK(sub.m_furnitureList.m_numItems == 1);
    CHECK(added.m_modelIndex == 1234);
    CHECK(added.m_refId == -3);
    CHECK(added.m_ratingMin == 2); // param 3, not width
    CHECK(added.m_ratingMax == 6); // param 4, not depth
    CHECK(added.m_maxAngle == 45); // param 5, not rating
    CHECK(added.m_width == 2);     // 2.01 -> 2 + 0
    CHECK(added.m_depth == 4);     // 3.03 -> 3 + 1
    CHECK(added.m_onWindowTile == 1);
    CHECK(added.m_isTall == 0);
    CHECK(added.m_isStealable == 0);
    // Second add prepends, next pool slot.
    CHECK(sub.AddFurniture(1234, 8, 0, 10, 0) == 1);
    CHECK(sub.m_furnitureList.m_head == &g_furnitureStore[1]);
    CHECK(sub.m_furnitureList.m_tail == &g_furnitureStore[0]);
    CHECK(g_furnitureStore[1].m_next == &g_furnitureStore[0]);

    // AddFurniture, stealable: size = max - min.
    ResetSub(sub);
    sub.m_onWindowTile = 0;
    sub.m_isTall = 1;
    sub.m_isStealable = 1;
    SetModelBox(55, 0.0f, -1.0f, 2.01f, 1.03f);
    CHECK(sub.AddFurniture(55, 1, 0, 10, 90) == 1);
    CHECK(g_furnitureStore[0].m_width == 2); // 2.01 -> 2
    CHECK(g_furnitureStore[0].m_depth == 3); // 2.03 -> 2 + 1
    CHECK(g_furnitureStore[0].m_isTall == 1);
    CHECK(g_furnitureStore[0].m_isStealable == 1);

    // Cap: 256 slots, then 0 with no counter advance and
    // nothing added.
    ResetSub(sub);
    SetModelBox(55, 0.0f, 0.0f, 1.0f, 1.0f);
    g_currFurnitureId = 255;
    CHECK(sub.AddFurniture(55, 1, 0, 10, 0) == 1);
    CHECK(g_currFurnitureId == 256);
    CHECK(sub.m_furnitureList.m_numItems == 1);
    CHECK(sub.AddFurniture(55, 2, 0, 10, 0) == 0);
    CHECK(g_currFurnitureId == 256);
    CHECK(sub.m_furnitureList.m_numItems == 1);

    if (failures == 0)
        std::printf(
            "test_furniture_sub_group: all checks passed\n");
    return failures == 0 ? 0 : 1;
}
