// Host tests for the Interiors/FurnitureManager.cpp free
// functions (FurnitureManagerFree, reversed, not
// device-verified): the two compiler-generated array
// destructors for g_subGroupStore[128] and
// g_furnitureStore[256]. Externals already reversed
// elsewhere (List_c/ListItem_c ctor+dtor) get weak
// recording stubs so the real definitions win when linked
// together; no libc/libm/std::/new/delete/vtable/typeinfo
// stubs. The pools get weak definitions here (no strong
// definition exists in tree yet).
//
// Build: g++ -std=c++17 -Wall -Wextra -O2 -DNDEBUG
//   tests/test_furniture_manager_free.cpp
//   source/game/Buildings/FurnitureManagerFree.cpp
//   -o /tmp/test_furniture_manager_free

#undef NDEBUG
#include "../source/game/Buildings/FurnitureManagerFree.h"

#include <cstddef>
#include <cstdio>
#include <vector>

static int failures = 0;
#define CHECK(cond)                                             \
    do {                                                        \
        if (!(cond)) {                                          \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, \
                        #cond);                                 \
            ++failures;                                         \
        }                                                       \
    } while (0)

// ---- recording state (defined before the pools so it
// outlives their teardown at exit) -------------------------
struct Call {
    char kind; // 'L' List_c dtor, 'S' subgroup base dtor,
               // 'F' furniture base dtor
    int32 index;
    const void* self;
};
static std::vector<Call> g_log;
static bool g_recording = false;

// ---- weak stubs: already reversed (Fx/FxList.cpp,
// Fx/ListItem.cpp) -----------------------------------------
__attribute__((weak)) ListItem_c::ListItem_c()
    : m_prev(nullptr), m_next(nullptr) {}
__attribute__((weak)) ListItem_c::~ListItem_c() {
    if (!g_recording)
        return;
    const char* p = reinterpret_cast<const char*>(this);
    const char* sub = reinterpret_cast<const char*>(g_subGroupStore);
    const char* fur = reinterpret_cast<const char*>(g_furnitureStore);
    if (p >= sub && p < sub + sizeof(g_subGroupStore))
        g_log.push_back(
            {'S', int32((p - sub) / sizeof(FurnitureSubGroup_c)), this});
    else
        g_log.push_back(
            {'F', int32((p - fur) / sizeof(Furniture_c)), this});
}
__attribute__((weak)) List_c::List_c()
    : m_head(nullptr), m_tail(nullptr), m_numItems(0) {}
__attribute__((weak)) List_c::~List_c() {
    if (!g_recording)
        return;
    const char* p = reinterpret_cast<const char*>(this);
    const char* sub = reinterpret_cast<const char*>(g_subGroupStore);
    const std::size_t off = std::size_t(p - sub) - 0x18; // m_furnitureList
    g_log.push_back(
        {'L', int32(off / sizeof(FurnitureSubGroup_c)), this});
}

// ---- pool storage (weak: a future strong definition in
// the real build wins) --------------------------------------
__attribute__((weak)) FurnitureSubGroup_c g_subGroupStore[128];
__attribute__((weak)) Furniture_c g_furnitureStore[256];

static void StampPools() {
    for (int32 i = 0; i < 128; ++i) {
        FurnitureSubGroup_c& s = g_subGroupStore[i];
        s.m_prev = &g_subGroupStore[(i + 1) % 128];
        s.m_next = &g_subGroupStore[(i + 127) % 128];
        s.m_id = 1000 + i;
        s.m_furnitureList.m_head = &g_furnitureStore[i];
        s.m_furnitureList.m_tail = &g_furnitureStore[i + 128];
        s.m_furnitureList.m_numItems = i + 1;
        s.m_onWindowTile = uint8(i & 1);
        s.m_isTall = uint8((i >> 1) & 1);
        s.m_isStealable = uint8((i >> 2) & 1);
    }
    for (int32 i = 0; i < 256; ++i) {
        Furniture_c& f = g_furnitureStore[i];
        f.m_prev = &g_furnitureStore[(i + 1) % 256];
        f.m_next = &g_furnitureStore[(i + 255) % 256];
        f.m_modelIndex = uint16(2000 + i);
        f.m_refId = int16(-i);
        f.m_width = uint8(i);
        f.m_depth = uint8(255 - i);
        f.m_ratingMin = uint8(i % 7);
        f.m_ratingMax = uint8(i % 11);
        f.m_onWindowTile = uint8(i & 1);
        f.m_isTall = uint8((i >> 1) & 1);
        f.m_isStealable = uint8((i >> 2) & 1);
        f.m_maxAngle = uint8(i % 13);
    }
}

static bool SubGroupFieldsIntact() {
    for (int32 i = 0; i < 128; ++i) {
        const FurnitureSubGroup_c& s = g_subGroupStore[i];
        if (s.m_prev != &g_subGroupStore[(i + 1) % 128] ||
            s.m_next != &g_subGroupStore[(i + 127) % 128] ||
            s.m_id != 1000 + i ||
            s.m_furnitureList.m_head != &g_furnitureStore[i] ||
            s.m_furnitureList.m_tail != &g_furnitureStore[i + 128] ||
            s.m_furnitureList.m_numItems != i + 1 ||
            s.m_onWindowTile != uint8(i & 1) ||
            s.m_isTall != uint8((i >> 1) & 1) ||
            s.m_isStealable != uint8((i >> 2) & 1))
            return false;
    }
    return true;
}

static bool FurnitureFieldsIntact() {
    for (int32 i = 0; i < 256; ++i) {
        const Furniture_c& f = g_furnitureStore[i];
        if (f.m_prev != &g_furnitureStore[(i + 1) % 256] ||
            f.m_next != &g_furnitureStore[(i + 255) % 256] ||
            f.m_modelIndex != uint16(2000 + i) ||
            f.m_refId != int16(-i) || f.m_width != uint8(i) ||
            f.m_depth != uint8(255 - i) ||
            f.m_ratingMin != uint8(i % 7) ||
            f.m_ratingMax != uint8(i % 11) ||
            f.m_onWindowTile != uint8(i & 1) ||
            f.m_isTall != uint8((i >> 1) & 1) ||
            f.m_isStealable != uint8((i >> 2) & 1) ||
            f.m_maxAngle != uint8(i % 13))
            return false;
    }
    return true;
}

int main() {
    StampPools();

    // 0x236448: 127..0, per element List_c dtor on
    // m_furnitureList (+0x18) before ListItem_c dtor on
    // the base (+0x00); nothing else touched.
    g_log.clear();
    g_recording = true;
    FurnitureManagerFreeGlobalArrayDtor();
    g_recording = false;
    CHECK(g_log.size() == 256);
    bool orderOk = g_log.size() == 256;
    for (int32 i = 127; orderOk && i >= 0; --i) {
        const Call& list = g_log[std::size_t(127 - i) * 2];
        const Call& base = g_log[std::size_t(127 - i) * 2 + 1];
        orderOk = list.kind == 'L' && list.index == i &&
                  list.self == &g_subGroupStore[i].m_furnitureList &&
                  base.kind == 'S' && base.index == i &&
                  base.self == &g_subGroupStore[i];
    }
    CHECK(orderOk);
    CHECK(SubGroupFieldsIntact());
    CHECK(FurnitureFieldsIntact());

    // Quirk: no once guard -- a second call destroys the
    // whole pool again, identically.
    g_log.clear();
    g_recording = true;
    FurnitureManagerFreeGlobalArrayDtor();
    g_recording = false;
    CHECK(g_log.size() == 256);
    CHECK(!g_log.empty() && g_log.front().kind == 'L' &&
          g_log.front().index == 127);
    CHECK(!g_log.empty() && g_log.back().kind == 'S' &&
          g_log.back().index == 0);

    // 0x236490: 255..0, per element only the ListItem_c
    // base dtor; every Furniture_c field untouched.
    g_log.clear();
    g_recording = true;
    FurnitureManagerFreeGlobalArrayDtor3();
    g_recording = false;
    CHECK(g_log.size() == 256);
    orderOk = g_log.size() == 256;
    for (int32 i = 255; orderOk && i >= 0; --i) {
        const Call& base = g_log[std::size_t(255 - i)];
        orderOk = base.kind == 'F' && base.index == i &&
                  base.self == &g_furnitureStore[i];
    }
    CHECK(orderOk);
    CHECK(FurnitureFieldsIntact());
    CHECK(SubGroupFieldsIntact());

    // Quirk: no once guard here either.
    g_log.clear();
    g_recording = true;
    FurnitureManagerFreeGlobalArrayDtor3();
    g_recording = false;
    CHECK(g_log.size() == 256);
    CHECK(!g_log.empty() && g_log.front().kind == 'F' &&
          g_log.front().index == 255);
    CHECK(!g_log.empty() && g_log.back().kind == 'F' &&
          g_log.back().index == 0);

    g_recording = false; // pool teardown at exit is inert
    if (failures == 0)
        std::printf(
            "test_furniture_manager_free: all checks passed\n");
    return failures == 0 ? 0 : 1;
}
