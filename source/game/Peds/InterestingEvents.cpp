#include "InterestingEvents.h"

#include <cmath>
#include <cstdlib> // rand (libc, not stubbed)
#include <cstring>

#include "../Core/Camera.h" // TheCamera, CEntity, CMatrix
#include "../Core/Timer.h"  // CTimer
#include "../Core/World.h"  // CWorld sectors/scan code/LOS

// CInterestingEvents bodies; see InterestingEvents.h. CPed and
// CVehicle fields are reached by raw offset (Ped.h carries a
// stand-in CPedIntelligence and cannot be included here):
//   ped +0x54C state int32 (55 skipped; name BELUM TERBUKTI),
//   +0x585 flags byte (bit0 = in vehicle, INFERENSI),
//   +0x708 vehicle pointer (INFERENSI), +0x720 ped type int32;
//   vehicle +0x67 flags byte (bit5 skipped, name BELUM
//   TERBUKTI), +0x4E9 subtype byte (0/6 skipped, name BELUM
//   TERBUKTI), +0x5A0 driver pointer (INFERENSI).

class CPed;
// 0x4EFAE0, not yet reversed; declared in Core/Physical.h,
// which cannot be included here (heavy/conflicting headers).
// Only the CPlaceable/CEntity prefix of the player is touched.
CPed* FindPlayerPed(int32 player);

const uint32 CInterestingEvents::ms_iScanFrequency = 500;

CInterestingEvents g_InterestingEvents;

namespace {

// Position storage: matrix translation when allocated, else
// the simple transform (TERAMATI pattern in every body here).
const CVector& EntityPos(const CEntity& entity) {
    return entity.m_pMat
               ? reinterpret_cast<const CVector&>(entity.m_pMat->tx)
               : entity.m_transform.m_translate;
}

template <typename T>
T Field(const void* base, uintptr_t offset) {
    return *reinterpret_cast<const T*>(
        reinterpret_cast<const uint8*>(base) + offset);
}

// Once-per-frame view/scan-origin refresh shared by Add and
// ScanForNearbyEntities (inlined in both originals). The view
// is the camera->player XY direction; a zero magnitude would
// fall back to the player matrix up row (+0x10, dereferenced
// without a null check, quirk TERAMATI), but that branch is
// dead in practice: NormaliseAndMag returns 1.0f (and sets
// x=1) on the zero path, never 0 (INFERENSI from the reversed
// CVector::NormaliseAndMag).
void RefreshScanOrigin(CInterestingEvents& self,
                       const CEntity& player,
                       const CVector& camSource) {
    const CVector& playerPos = EntityPos(player);
    self.m_ViewVec = CVector(playerPos.x - camSource.x,
                             playerPos.y - camSource.y, 0.0f);
    if (self.m_ViewVec.NormaliseAndMag() == 0.0f) {
        const CMatrix* mat = player.m_pMat;
        self.m_ViewVec = CVector(mat->xy, mat->yy, mat->zy);
    }
    self.m_ScanOrigin = CVector(
        playerPos.x + self.m_fEventRadius * self.m_ViewVec.x,
        playerPos.y + self.m_fEventRadius * self.m_ViewVec.y,
        playerPos.z + self.m_fEventRadius * self.m_ViewVec.z);
}

// Clears start time and entity (not m_eType, quirk TERAMATI)
// and resets the looked-at index when it pointed here.
void InvalidateSlot(CInterestingEvents& self, int32 index) {
    TInterestingEvent& event = self.m_Events[index];
    event.m_iStartTime = 0;
    if (event.m_pEntity)
        event.m_pEntity->CleanUpOldReference(&event.m_pEntity);
    event.m_pEntity = nullptr;
    if (self.m_iLookingAtEvent == index)
        self.m_iLookingAtEvent = -1;
}

} // namespace

// 0x5BE93C. m_ScanOrigin/m_ViewVec and the flag byte's upper
// nibble are left untouched (quirk TERAMATI); the tables are
// the final state of the original default loop + overrides
// (priority[ENone] stays 5, duration[ENone] stays 2000).
CInterestingEvents::CInterestingEvents() {
    static const uint8 kPriorities[29] = {
        5, 1, 1, 1, 2, 2, 2, 2, 4, 4, 5, 6, 6, 6, 5,
        9, 9, 8, 7, 6, 7, 8, 9, 9, 9, 9, 9, 10, 10,
    };
    static const uint16 kDurations[29] = {
        2000, 5000, 5000, 5000, 3000, 3000, 3000, 3000, 3000,
        3000, 6000, 6000, 8000, 5000, 6000, 6000, 6000, 6000,
        6000, 5000, 6000, 8000, 5000, 6000, 6000, 6000, 8000,
        4000, 4000,
    };
    uint8& flags = reinterpret_cast<uint8*>(this)[0x14C];
    flags = (flags & 0xF0) | 0x0E; // inactive, ignore-behind,
                                   // wait, use-time-delay
    m_iLookingAtEvent = -1;
    m_iLastScanTime = 0;
    m_fEventRadius = 30.0f;
    std::memset(m_Events, 0, sizeof(m_Events));
    m_iCurrentFrameCounter = CTimer::m_FrameCounter - 1;
    std::memcpy(m_EventPriorities, kPriorities,
                sizeof(m_EventPriorities));
    std::memcpy(m_EventDurations, kDurations,
                sizeof(m_EventDurations));
    std::memset(m_NextTimeToAcceptEvents, 0,
                sizeof(m_NextTimeToAcceptEvents));
}

// 0x5BEA5C.
CInterestingEvents::~CInterestingEvents() {
    for (auto& event : m_Events) {
        if (event.m_pEntity) {
            event.m_pEntity->CleanUpOldReference(
                &event.m_pEntity);
            event.m_pEntity = nullptr;
        }
    }
}

// 0x5B8EF4.
void CInterestingEvents::Add(EType type, CEntity* entity) {
    if (!entity || !m_bIsActive)
        return;
    const CVector camSource =
        TheCamera.Cams[TheCamera.ActiveCam].Source;
    if (m_iCurrentFrameCounter != CTimer::m_FrameCounter) {
        m_iCurrentFrameCounter = CTimer::m_FrameCounter;
        RefreshScanOrigin(
            *this,
            *reinterpret_cast<CEntity*>(FindPlayerPed(-1)),
            camSource);
    }
    const CVector& entityPos = EntityPos(*entity);
    const float dx = m_ScanOrigin.x - entityPos.x;
    const float dy = m_ScanOrigin.y - entityPos.y;
    if (dx * dx + dy * dy > m_fEventRadius * m_fEventRadius)
        return; // XY distance only (quirk TERAMATI)
    if (m_bIgnoreEventsBehindPlayer) {
        const float dot =
            m_ViewVec.x * entityPos.x +
            m_ViewVec.y * entityPos.y +
            m_ViewVec.z * entityPos.z -
            (m_ViewVec.x * camSource.x +
             m_ViewVec.y * camSource.y +
             m_ViewVec.z * camSource.z);
        if (dot < 0.0f)
            return;
    }
    if (!CWorld::GetIsLineOfSightClear(
            camSource, entityPos, true, false, false, false,
            false, true, false))
        return;

    const uint32 now = CTimer::m_snTimeInMilliseconds;
    const uint8 newPriority = m_EventPriorities[type];
    const uint32 nextAccept = m_NextTimeToAcceptEvents[type];
    for (int32 i = 0; i < 8; i++) {
        TInterestingEvent& event = m_Events[i];
        if (!event.m_pEntity) {
            event.m_eType = ENone;
            event.m_pEntity = nullptr;
        } else if (event.m_eType == ENone) {
            event.m_pEntity->CleanUpOldReference(
                &event.m_pEntity);
        } else {
            const bool stillActive =
                now <= event.m_iStartTime +
                           m_EventDurations[event.m_eType];
            const bool lowerPriority =
                newPriority < m_EventPriorities[event.m_eType];
            if (i == m_iLookingAtEvent || now <= nextAccept ||
                (stillActive && lowerPriority))
                continue;
            event.m_pEntity->CleanUpOldReference(
                &event.m_pEntity);
        }
        event.m_pEntity = entity;
        event.m_eType = type;
        event.m_iStartTime = now;
        entity->RegisterReference(&event.m_pEntity);
        m_NextTimeToAcceptEvents[type] =
            now + (m_bUseTimeDelayBeforeAddingSimilarEvent
                       ? (m_EventDurations[type] >> 1)
                       : 0);
        return;
    }
}

// 0x5BEB34. Checks/Adds the global, not `this` (quirk
// TERAMATI); only this scan timing/origin is updated.
void CInterestingEvents::ScanForNearbyEntities() {
    if (!g_InterestingEvents.m_bIsActive)
        return;
    const uint32 now = CTimer::m_snTimeInMilliseconds;
    if (now - m_iLastScanTime < 500)
        return;
    m_iLastScanTime = now;
    CEntity* player =
        reinterpret_cast<CEntity*>(FindPlayerPed(-1));
    if (m_iCurrentFrameCounter != CTimer::m_FrameCounter) {
        m_iCurrentFrameCounter = CTimer::m_FrameCounter;
        RefreshScanOrigin(
            *this, *player,
            TheCamera.Cams[TheCamera.ActiveCam].Source);
    }
    // Sector bounds: floor(v/50)+60, starts clamped below at
    // 0, ends clamped above at 119 (TERAMATI, fcvtms).
    auto sectorOf = [](float v) {
        return static_cast<int32>(std::floor(v / 50.0f + 60.0f));
    };
    int32 xEnd = sectorOf(m_ScanOrigin.x + m_fEventRadius);
    if (xEnd >= 119)
        xEnd = 119;
    int32 yEnd = sectorOf(m_ScanOrigin.y + m_fEventRadius);
    if (yEnd >= 119)
        yEnd = 119;
    int32 yStart = sectorOf(m_ScanOrigin.y - m_fEventRadius);
    if (yStart < 0)
        yStart = 0;
    uint16 scanCode = CWorld::ms_nCurrentScanCode;
    if (scanCode == 0xFFFF) {
        CWorld::ClearScanCodes();
        scanCode = 1;
    } else {
        scanCode++;
    }
    CWorld::ms_nCurrentScanCode = scanCode;
    player->m_nScanCode = scanCode;
    if (yStart > yEnd)
        return;
    int32 xStart = sectorOf(m_ScanOrigin.x - m_fEventRadius);
    if (xStart < 0)
        xStart = 0;

    for (int32 y = yStart; y <= yEnd; y++) {
        for (int32 x = xStart; x <= xEnd; x++) {
            CRepeatSector& sector = CWorld::ms_aRepeatSectors[
                (x & 15) | ((y & 15) << 4)];
            // Ped list (index 1, INFERENSI from usage).
            for (CPtrNode* node =
                     sector.m_ptrListArray[1].m_pHead;
                 node; node = node->m_pNext) {
                CEntity* ped =
                    static_cast<CEntity*>(node->m_pVoid);
                if (ped->m_nScanCode == scanCode)
                    continue;
                const int32 state =
                    Field<int32>(ped, 0x54C);
                ped->m_nScanCode = scanCode;
                if (state == 55)
                    continue;
                CEntity* target = ped;
                if (Field<uint8>(ped, 0x585) & 1) {
                    CEntity* vehicle =
                        Field<CEntity*>(ped, 0x708);
                    if (vehicle)
                        target = vehicle;
                }
                const int32 pedType =
                    Field<int32>(ped, 0x720);
                EType type;
                if (pedType == 6)
                    type = ECopNearby;
                else if (pedType == 22)
                    type = EProzzyNearby;
                else if (pedType == 20)
                    type = ECriminalNearby;
                else if (pedType >= 7 && pedType <= 16)
                    type = EGangMemberNearby;
                else
                    continue;
                g_InterestingEvents.Add(type, target);
            }
            // Vehicle list (index 0, INFERENSI from usage).
            for (CPtrNode* node =
                     sector.m_ptrListArray[0].m_pHead;
                 node; node = node->m_pNext) {
                CEntity* vehicle =
                    static_cast<CEntity*>(node->m_pVoid);
                if (vehicle->m_nScanCode == scanCode)
                    continue;
                const uint8 flags = Field<uint8>(vehicle, 0x67);
                vehicle->m_nScanCode = scanCode;
                if (flags & 0x20)
                    continue;
                if (!Field<void*>(vehicle, 0x5A0))
                    continue;
                const uint8 subtype =
                    Field<uint8>(vehicle, 0x4E9);
                if (subtype == 0 || subtype == 6)
                    continue;
                g_InterestingEvents.Add(EMadDriver, vehicle);
            }
        }
    }
}

// 0x5BEE88.
const TInterestingEvent*
CInterestingEvents::GetInterestingEvent() {
    const uint32 now = CTimer::m_snTimeInMilliseconds;
    if (m_bWaitForEventDurationToComplete &&
        m_iLookingAtEvent != -1) {
        const TInterestingEvent& current =
            m_Events[m_iLookingAtEvent];
        if (current.m_pEntity &&
            now < current.m_iStartTime +
                      m_EventDurations[current.m_eType])
            return &current;
    }
    int32 best = -1;
    int32 bestPriority = 0;
    for (int32 i = 0; i < 8; i++) {
        const TInterestingEvent& event = m_Events[i];
        if (!event.m_pEntity)
            continue;
        if (now >= event.m_iStartTime +
                       m_EventDurations[event.m_eType])
            continue;
        const int32 priority =
            m_EventPriorities[event.m_eType];
        // Higher priority always replaces; otherwise a rand()
        // roll replaces when (rand & 0xFF80) <= 0x7F, i.e.
        // bits 7..15 are all zero (literal TERAMATI).
        if (bestPriority < priority ||
            (std::rand() & 0xFF80) <= 0x7F) {
            bestPriority = priority;
            best = i;
        }
    }
    m_iLookingAtEvent = static_cast<int8>(best);
    return best == -1 ? nullptr : &m_Events[best];
}

// 0x5BEF7C.
void CInterestingEvents::InvalidateEvent(
    const TInterestingEvent* event) {
    for (int32 i = 0; i < 8; i++) {
        if (&m_Events[i] == event) {
            InvalidateSlot(*this, i);
            return;
        }
    }
}

// 0x5BF088.
void CInterestingEvents::InvalidateNonVisibleEvents() {
    const CVector camSource =
        TheCamera.Cams[TheCamera.ActiveCam].Source;
    for (int32 i = 0; i < 8; i++) {
        CEntity* entity = m_Events[i].m_pEntity;
        if (!entity)
            continue;
        if (!CWorld::GetIsLineOfSightClear(
                camSource, EntityPos(*entity), true, false,
                false, false, false, true, false))
            InvalidateSlot(*this, i);
    }
}
