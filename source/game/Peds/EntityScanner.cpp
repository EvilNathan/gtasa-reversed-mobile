#include "EntityScanner.h"

#include <cmath>
#include <cstddef>
#include <limits>

#include "../Core/World.h" // CWorld, CRepeatSector, CEntity

// CEntityScanner bodies; see EntityScanner.h. CPed and
// CPedIntelligence fields are reached by raw offset because
// Ped.h cannot be included here (stand-in conflicts, see
// header):
//   CPed +0x08 placement position, +0x18 matrix pointer
//   (position at matrix+0x30), +0x48 m_nScanCode (CEntity),
//   +0x538 m_pPedIntelligence, +0x54C m_nPedState (candidate
//   entities in a PED_SCAN only).
//   CPedIntelligence +0x168 m_fHearingRange, +0x16C
//   m_fSeeingRange (names from PedIntelligence.h).

// Unreversed external (original mangled name, TERAMATI via
// PLT/GOT relocation of the locked build).
CPed* FindPlayerPed(int32 player) asm("_Z13FindPlayerPedi");

namespace {

template <typename T>
T& FieldAt(const void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(
        reinterpret_cast<uintptr_t>(base) + offset);
}

// CPlaceable::GetPosition inlined (TERAMATI): matrix position
// when a matrix exists, placement position otherwise.
const float* PositionOf(const void* entity) {
    const void* matrix = FieldAt<void* const>(entity, 0x18);
    const void* pos = matrix
                          ? static_cast<const uint8*>(matrix) + 0x30
                          : static_cast<const uint8*>(entity) + 0x8;
    return static_cast<const float*>(pos);
}

// fcvtms (floor to int32, saturating; NaN -> 0) as emitted by
// the original for the sector bounds (TERAMATI).
int32 FloorToInt(float value) {
    const float floored = std::floor(value);
    if (!(floored > -2147483648.0f))
        return floored < 0.0f ? INT32_MIN : 0;
    if (floored >= 2147483648.0f)
        return INT32_MAX;
    return static_cast<int32>(floored);
}

void CleanUpSlot(CEntity** slot) {
    if (*slot) {
        (*slot)->CleanUpOldReference(slot);
        *slot = nullptr;
    }
}

} // namespace

const int32 CEntityScanner::ms_iScanPeriod = 16;

// 0x5B5D2C. memset(this + 8, 0, 0x90), then the timer period
// (CTickCounter ctor inlined, INFERENSI).
CEntityScanner::CEntityScanner()
    : m_timer{0, ms_iScanPeriod}, m_entities{},
      m_pClosestEntity(nullptr) {}

// 0x5BC800. Same body as Clear (the vptr reset to this
// class's vtable is the compiler's, as in the original).
CEntityScanner::~CEntityScanner() { Clear(); }

// 0x5B5D70.
void CEntityScanner::Clear() {
    for (CEntity*& entity : m_entities)
        CleanUpSlot(&entity);
    CleanUpSlot(&m_pClosestEntity);
}

// 0x5B5DD4.
void CEntityScanner::ScanForEntitiesInRange(const int32 scanType,
                                            const CPed& ped) {
    // CTickCounter::Tick inlined (TERAMATI): the count wraps
    // to 1 once it reaches the period (never back to 0, quirk)
    // and the scan proceeds only when the old count was 0.
    const int32 oldCount = m_timer.m_iCount;
    m_timer.m_iCount =
        oldCount >= m_timer.m_iPeriod
            ? 1
            : static_cast<int32>(static_cast<uint32>(oldCount) + 1u);
    if (oldCount != 0)
        return;

    Clear();
    const CPed* player = FindPlayerPed(-1);
    const void* intelligence = FieldAt<void* const>(&ped, 0x538);
    const float range =
        std::fmax(FieldAt<float>(intelligence, 0x168),
                  FieldAt<float>(intelligence, 0x16C));
    const float* pedPos = PositionOf(&ped);

    // Sector bounds: 50-unit sectors offset by 60 (TERAMATI).
    // Only the upper bound is clamped to 119 and only the
    // lower bound to 0 (quirk TERAMATI); a start past the end
    // simply scans nothing.
    const int32 endX = FloorToInt((range + pedPos[0]) / 50.0f + 60.0f);
    const int32 endY = FloorToInt((range + pedPos[1]) / 50.0f + 60.0f);
    const int32 startY =
        FloorToInt((pedPos[1] - range) / 50.0f + 60.0f);
    const int32 startX =
        FloorToInt((pedPos[0] - range) / 50.0f + 60.0f);
    const int32 clampedEndX = endX < 119 ? endX : 119;
    const int32 clampedEndY = endY < 119 ? endY : 119;
    const int32 clampedStartX = startX < 0 ? 0 : startX;
    const int32 clampedStartY = startY < 0 ? 0 : startY;

    // Scan-code stamp (TERAMATI): wraps through ClearScanCodes
    // only when the current code is already 0xFFFF, so 0xFFFF
    // itself is handed out for one scan (quirk). The ped is
    // stamped too, which excludes it from its own scan.
    uint16 scanCode = CWorld::ms_nCurrentScanCode;
    if (scanCode == 0xFFFF) {
        CWorld::ClearScanCodes();
        scanCode = 1;
    } else {
        scanCode = static_cast<uint16>(scanCode + 1);
    }
    CWorld::ms_nCurrentScanCode = scanCode;
    FieldAt<uint16>(&ped, 0x48) = scanCode;

    // Dead peds (state 55) are skipped in a PED_SCAN unless
    // the scanning ped is the player (TERAMATI).
    const bool checkPedState = scanType == PED_SCAN && player != &ped;
    const float rangeSqr = range * range;
    float distances[MAX_NUM_ENTITIES];
    for (float& distance : distances)
        distance = std::numeric_limits<float>::max();
    int32 count = 0;

    for (int32 y = clampedStartY; y <= clampedEndY; ++y) {
        for (int32 x = clampedStartX; x <= clampedEndX; ++x) {
            CRepeatSector& sector =
                CWorld::ms_aRepeatSectors[((y & 15) << 4) | (x & 15)];
            // List head per scan type (TERAMATI); any other
            // type dereferences a null head pointer in the
            // original (quirk TERAMATI, reproduced).
            CPtrNode* node;
            switch (scanType) {
            case VEHICLE_SCAN:
            case PED_SCAN:
            case OBJECT_SCAN:
                node = sector.m_ptrListArray[scanType].m_pHead;
                break;
            default:
                node = *static_cast<CPtrNode* volatile*>(nullptr);
                break;
            }
            for (; node; node = node->m_pNext) {
                CEntity* entity =
                    static_cast<CEntity*>(node->m_pVoid);
                if (entity->m_nScanCode == scanCode)
                    continue;
                entity->m_nScanCode = scanCode;
                if (checkPedState &&
                    FieldAt<int32>(entity, 0x54C) == 55)
                    continue;
                const float* pos = PositionOf(entity);
                const float dx = pos[0] - pedPos[0];
                const float dy = pos[1] - pedPos[1];
                const float dz = pos[2] - pedPos[2];
                const float distSqr = dx * dx + dy * dy + dz * dz;
                if (!(distSqr < rangeSqr))
                    continue;
                // Insert sorted by distance (stable for equal
                // distances, TERAMATI). A direct insert into
                // an empty slot increments count unchecked;
                // a shift/overwrite insert caps it at 16
                // (quirk TERAMATI).
                for (int32 i = 0; i < MAX_NUM_ENTITIES; ++i) {
                    if (!m_entities[i]) {
                        m_entities[i] = entity;
                        distances[i] = distSqr;
                        ++count;
                        break;
                    }
                    if (distSqr < distances[i]) {
                        const int32 last = static_cast<int32>(
                            std::fmin(static_cast<float>(count),
                                      15.0f));
                        for (int32 j = last - 1; j >= i; --j) {
                            m_entities[j + 1] = m_entities[j];
                            distances[j + 1] = distances[j];
                        }
                        m_entities[i] = entity;
                        distances[i] = distSqr;
                        if (count < MAX_NUM_ENTITIES)
                            ++count;
                        break;
                    }
                }
            }
        }
    }

    if (count >= 1) {
        for (int32 i = 0; i < count; ++i) {
            if (m_entities[i])
                m_entities[i]->RegisterReference(&m_entities[i]);
        }
    }
    if (m_entities[0]) {
        m_pClosestEntity = m_entities[0];
        m_pClosestEntity->RegisterReference(&m_pClosestEntity);
    }
}
