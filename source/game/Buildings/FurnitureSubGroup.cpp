// FurnitureSubGroup_c — see FurnitureSubGroup.h. Bodies from
// the arm64 disassembly of the locked target build,
// 0x52A7A8..0x52A9EC + 0x5627E4 (AddFurniture lives in the
// InteriorInit overlay). Status: reversed, NOT yet verified
// on device. Claims TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Quirks kept as-is (TERAMATI):
// - GetFurniture with id >= 0 ignores rating and returns the
//   first item whose m_refId equals id (compared as uint16);
//   only a negative id means "pick at random".
// - Rating 0xFF is the any-rating sentinel (INFERENSI name):
//   the pick is GetItemOffset(1, trunc((rand() & 0xFFFF) *
//   (1/65536) * GetNumItems())). Any other rating first
//   counts items with m_ratingMin <= rating <= m_ratingMax,
//   draws the same scaled index into that filtered count,
//   then rescans. rand() is called even when the list is
//   empty / nothing matches (filtered path).
// - GetRandomId on the 0xFF path dereferences the picked
//   item unchecked, so an empty list crashes there (unlike
//   GetFurniture, which returns nullptr, and unlike the
//   filtered path, which returns -1).
// - AddFurniture takes the next slot from the global
//   g_furnitureStore pool (cap: g_currFurnitureId > 0xFF
//   fails with 0, so exactly 256 items ever), increments the
//   counter and writes model/ref before dereferencing the
//   model's col model unchecked, and does not construct or
//   reset the slot (padding keeps stale bytes).
// - m_width/m_depth are computed, not parameters: stealable
//   subgroups use the full bounding-box extent
//   (max - min), others use max + 0.5 (min ignored), then
//   trunc(size) plus 1 iff the fractional part is >= 0.02f,
//   stored truncated to uint8. The three subgroup flags are
//   copied into the item.

#include "FurnitureSubGroup.h"

#include <cstdlib> // rand (PLT rand@LIBC, TERAMATI)

#include "../ModelInfo/ModelInfo.h" // CModelInfo::ms_modelInfoPtrs,
                                    // CBaseModelInfo::m_pColModel

namespace {

// Shared random pick behind GetFurniture(id < 0) and
// GetRandomId; nullptr when nothing can be picked.
Furniture_c* PickRandom(FurnitureSubGroup_c& sub,
                        uint8 rating) {
    if (rating == 0xFF) {
        int32 count = sub.m_furnitureList.GetNumItems();
        int32 index = static_cast<int32>(
            static_cast<float>(rand() & 0xFFFF) *
            (1.0f / 65536.0f) * static_cast<float>(count));
        return static_cast<Furniture_c*>(
            sub.m_furnitureList.GetItemOffset(1, index));
    }
    int32 matches = 0;
    for (auto* item = sub.m_furnitureList.m_head; item;
         item = item->m_next) {
        auto* furniture = static_cast<Furniture_c*>(item);
        if (furniture->m_ratingMin <= rating &&
            rating <= furniture->m_ratingMax)
            ++matches;
    }
    int32 target = static_cast<int32>(
        static_cast<float>(rand() & 0xFFFF) *
        (1.0f / 65536.0f) * static_cast<float>(matches));
    int32 seen = 0;
    for (auto* item = sub.m_furnitureList.m_head; item;
         item = item->m_next) {
        auto* furniture = static_cast<Furniture_c*>(item);
        if (furniture->m_ratingMin <= rating &&
            rating <= furniture->m_ratingMax) {
            if (seen == target)
                return furniture;
            ++seen;
        }
    }
    return nullptr;
}

uint8 TileSize(float size) {
    int32 tiles = static_cast<int32>(size);
    if (size - static_cast<float>(tiles) >= 0.02f)
        ++tiles;
    return static_cast<uint8>(tiles);
}

} // namespace

Furniture_c* FurnitureSubGroup_c::GetFurniture( // 0x52A7A8
    int16 id, uint8 rating) {
    if (id >= 0) {
        for (auto* item = m_furnitureList.m_head; item;
             item = item->m_next) {
            auto* furniture =
                static_cast<Furniture_c*>(item);
            if (static_cast<uint16>(furniture->m_refId) ==
                static_cast<uint16>(id))
                return furniture;
        }
        return nullptr;
    }
    return PickRandom(*this, rating);
}

int32 FurnitureSubGroup_c::GetRandomId( // 0x52A8DC
    uint8 rating) {
    Furniture_c* furniture = PickRandom(*this, rating);
    if (rating == 0xFF)
        return furniture->m_refId; // unchecked (quirk)
    return furniture ? furniture->m_refId : -1;
}

uint8 FurnitureSubGroup_c::AddFurniture( // 0x5627E4
    uint16 modelIndex, int16 refId, uint8 ratingMin,
    uint8 ratingMax, uint8 maxAngle) {
    if (g_currFurnitureId > 0xFF)
        return 0;
    Furniture_c& furniture =
        g_furnitureStore[g_currFurnitureId++];
    furniture.m_modelIndex = modelIndex;
    furniture.m_refId = refId;
    const CBox& box = CModelInfo::ms_modelInfoPtrs[modelIndex]
                          ->m_pColModel->m_boxBound;
    float sizeX, sizeY;
    if (m_isStealable) {
        sizeX = box.m_vecMax.x - box.m_vecMin.x;
        sizeY = box.m_vecMax.y - box.m_vecMin.y;
    } else {
        sizeX = box.m_vecMax.x + 0.5f;
        sizeY = box.m_vecMax.y + 0.5f;
    }
    furniture.m_ratingMin = ratingMin;
    furniture.m_ratingMax = ratingMax;
    furniture.m_maxAngle = maxAngle;
    furniture.m_width = TileSize(sizeX);
    furniture.m_depth = TileSize(sizeY);
    furniture.m_onWindowTile = m_onWindowTile;
    furniture.m_isTall = m_isTall;
    furniture.m_isStealable = m_isStealable;
    m_furnitureList.AddItem(&furniture);
    return 1;
}
