// FurnitureGroup_c — see FurnitureGroup.h. Bodies from the
// arm64 disassembly of the locked target build, 0x52A9EC..
// 0x52AAEC + 0x562760 (AddFurniture lives in the InteriorInit
// overlay). Status: reversed, NOT yet verified on device.
// Claims TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
// The four middle int32 params of AddSubGroup are never read
// (TERAMATI); their meaning is BELUM TERBUKTI, so they keep
// the neutral names from FurnitureManager.h. The three bool8
// param names are INFERENSI from the subgroup fields they fill
// (0x30/0x31/0x32, TERAMATI stores).
//
// Quirks kept as-is (TERAMATI):
// - Init touches nothing, not even `this`: it just returns 1
//   and does not clear a stale subgroup list.
// - AddSubGroup takes the next slot from the global
//   g_subGroupStore pool (cap: g_currSubGroupId > 0x7F fails
//   with 0, so exactly 128 subgroups ever) and does NOT
//   construct or reset the slot: only m_id and the three
//   bool8 flags are written before AddItem prepends it, so a
//   reused slot keeps its stale m_furnitureList head/tail/
//   count (the pool is BSS, so first use sees zeroes).
// - Exit only RemoveAll()s each subgroup's furniture list
//   and then the subgroup list; nothing is deleted and the
//   pool counter is not rewound here.
// - GetFurniture/GetRandomId stop at the FIRST subgroup with
//   a matching id; AddFurniture instead calls EVERY matching
//   subgroup (no break), ignores their return values, and
//   always returns 1, even when nothing matched.

#include "FurnitureGroup.h"

int32 FurnitureGroup_c::Init() { // 0x52A9EC
    return 1;
}

void FurnitureGroup_c::Exit() { // 0x52A9F4
    for (auto* item = m_subGroupList.m_head; item;
         item = item->m_next)
        static_cast<FurnitureSubGroup_c*>(item)
            ->m_furnitureList.RemoveAll();
    m_subGroupList.RemoveAll();
}

uint8 FurnitureGroup_c::AddSubGroup( // 0x52AA2C
    int32 id, int32 /*a*/, int32 /*b*/, int32 /*c*/,
    int32 /*d*/, uint8 onWindowTile, uint8 isTall,
    uint8 isStealable) {
    if (g_currSubGroupId > 0x7F)
        return 0;
    FurnitureSubGroup_c& sub =
        g_subGroupStore[g_currSubGroupId++];
    sub.m_id = id;
    sub.m_onWindowTile = onWindowTile;
    sub.m_isTall = isTall;
    sub.m_isStealable = isStealable;
    m_subGroupList.AddItem(&sub);
    return 1;
}

Furniture_c* FurnitureGroup_c::GetFurniture( // 0x52AA94
    int32 subGroupId, int16 id, uint8 rating) {
    for (auto* item = m_subGroupList.m_head; item;
         item = item->m_next) {
        auto* sub = static_cast<FurnitureSubGroup_c*>(item);
        if (sub->m_id == subGroupId)
            return sub->GetFurniture(id, rating);
    }
    return nullptr;
}

int32 FurnitureGroup_c::GetRandomId( // 0x52AAC4
    int32 subGroupId, uint8 rating) {
    for (auto* item = m_subGroupList.m_head; item;
         item = item->m_next) {
        auto* sub = static_cast<FurnitureSubGroup_c*>(item);
        if (sub->m_id == subGroupId)
            return sub->GetRandomId(rating);
    }
    return -1;
}

uint8 FurnitureGroup_c::AddFurniture( // 0x562760
    int32 subGroupId, uint16 modelIndex, int16 refId,
    uint8 width, uint8 depth, uint8 rating) {
    for (auto* item = m_subGroupList.m_head; item;
         item = item->m_next) {
        auto* sub = static_cast<FurnitureSubGroup_c*>(item);
        if (sub->m_id == subGroupId)
            sub->AddFurniture(modelIndex, refId, width, depth,
                              rating);
        // no break, return value ignored (quirk)
    }
    return 1;
}
