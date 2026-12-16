// CPedStuckChecker reimplementation from the arm64 disassembly
// of the locked target build (ctor 0x5B53E4, TestPedStuck
// 0x5B53EC). Status: reversed, NOT verified on device. Claims
// TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// Canonical headers reused: CVector, CWorld (ProcessVerticalLine
// / GetIsLineOfSightClear), CGeneral, CTimer, CTaskManager,
// CEventGroup, CEventStuckInAir, CEventInWater (type 66, its
// m_fBuoyancyFraction at +0x10 is the float compared against
// 1.0f). CPed/CPhysical fields beyond CEntity are reached by
// raw offset (names from Peds/Ped.h / Core/Physical.h, which
// cannot be included here: Physical.h and World.h both define
// CPtrNode/CSector stand-ins and collide). IsPlayer and
// ApplyMoveForce are asm-labelled externals for the same
// reason; both are already reversed elsewhere.
//
// Ped offsets TERAMATI: +0x28 entity flags (bit0
// bUsesCollision, bit4 bIsStuck), +0x30 RandomSeed, +0x5A
// m_info (low 3 bits type: 1 building / 3 ped, INFERENSI
// names), +0xE9 m_nNoOfCollisionRecords, +0xF0
// m_aCollisionRecordPtrs[0], +0x124 m_fDamageImpulseMagnitude,
// +0x128 m_pDamageEntity, +0x138 m_vecDamageNormal.z, +0x150
// m_pAttachToEntity, +0x538 m_pPedIntelligence (task manager
// at +8, m_pPed at +0), +0x54C m_nPedState (54/55 die/dead),
// +0x584 CPedFlags (bit0 bIsStanding, bit1 bWasStanding, bit53
// bHeadStuckInCollision), +0x6C4/+0x6C8 current/desired
// heading. Task types TERAMATI: 1304 swim, 1303 jetpack, 254
// climb (names INFERENSI from the task headers).
//
// Quirks kept: the ctor and every reset clear counter+stuck
// with one store and never touch m_vecPreviousPos except on a
// counter reset (0 or >10000); the jetpack gate asks
// intelligence->m_pPed, not the argument ped; the swim/jetpack/
// climb gates each re-fetch the simplest active task; a failed
// vertical-line probe still falls into the event check with a
// stale m_nStuck; GetEventOfType(66) is called twice when it
// hits; the 5000/5001/5002 sentinels and the NaN branch
// directions of the original fcmp/b.cond pairs are preserved
// by writing the comparisons negated where the original
// branches on b.le/b.lt (unordered counts as true there).

#include "PedStuckChecker.h"

#include "../Core/General.h"   // CGeneral
#include "../Core/Timer.h"     // CTimer
#include "../Core/World.h"     // CWorld, CEntity, CColPoint
#include "../Events/EventGroup.h"
#include "../Events/EventInWater.h"
#include "../Events/EventStuckInAir.h"
#include "../Task/TaskManager.h" // CTaskManager, CTask

#include <cmath>
#include <cstring>

#define EXT(ret, name, mangled, args) \
    extern ret name args __asm__(mangled)
EXT(bool, ext_PedIsPlayer, "_ZNK4CPed8IsPlayerEv", (const CPed*));
EXT(void, ext_ApplyMoveForce, "_ZN9CPhysical14ApplyMoveForceE7CVector",
    (CPed*, CVector));

namespace {

template <typename T>
T& fieldAt(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + offset);
}
template <typename T>
const T& fieldAt(const void* base, std::size_t offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(base) + offset);
}

// Position lives in the matrix translation when allocated,
// else in the simple transform (TERAMATI pattern).
CVector& pedPos(CPed* ped) {
    CEntity* entity = reinterpret_cast<CEntity*>(ped);
    if (entity->m_pMat)
        return *reinterpret_cast<CVector*>(&entity->m_pMat->tx);
    return entity->m_transform.m_translate;
}

// Counter+stuck are one 32-bit store in the original.
void storeCounterPair(CPedStuckChecker* self, uint32 value) {
    std::memcpy(&self->m_nStuckCounter, &value, sizeof(value));
}

// Damage from a ped pushing down (normal.z > 0.3f) suppresses
// the repositioning (TERAMATI checks, in this order).
bool damageFromPedAbove(CPed* ped) {
    if (!(fieldAt<float>(ped, 0x124) > 0.0f))
        return false;
    const void* damageEntity = fieldAt<const void*>(ped, 0x128);
    if (!damageEntity)
        return false;
    if ((fieldAt<uint8>(damageEntity, 0x5A) & 7) != 3)
        return false;
    return fieldAt<float>(ped, 0x138) > 0.3f;
}

} // namespace

CPedStuckChecker::CPedStuckChecker() {
    // One 32-bit store: counter and stuck, prev pos untouched.
    storeCounterPair(this, 0);
}

bool CPedStuckChecker::TestPedStuck(CPed* ped,
                                    CEventGroup* eventGroup) {
    CEntity* entity = reinterpret_cast<CEntity*>(ped);
    auto clearAndFalse = [this]() {
        storeCounterPair(this, 0);
        return false;
    };

    // Gates: collision on, not attached, not dying/dead
    // (state 54/55), neither standing nor was-standing.
    if (!entity->m_nFlags.bUsesCollision ||
        fieldAt<void*>(ped, 0x150) ||
        (fieldAt<int32>(ped, 0x54C) & ~1) == 54 ||
        (fieldAt<uint8>(ped, 0x584) & 3) != 0)
        return clearAndFalse();

    // Unless taking damage, only a stuck player is tested.
    const bool takingDamage = fieldAt<void*>(ped, 0x128) &&
                              fieldAt<float>(ped, 0x124) > 0.0f;
    if (!takingDamage &&
        (!ext_PedIsPlayer(ped) || !entity->m_nFlags.bIsStuck))
        return clearAndFalse();

    void* intelligence = fieldAt<void*>(ped, 0x538);
    CTaskManager* taskManager = reinterpret_cast<CTaskManager*>(
        static_cast<uint8*>(intelligence) + 8);
    auto simplestTaskType = [&]() -> int32 {
        CTask* task = taskManager->GetSimplestActiveTask();
        return task ? task->GetTaskType() : -1;
    };
    if (simplestTaskType() == 1304) // swim
        return clearAndFalse();
    // Jetpack gate asks intelligence->m_pPed (quirk).
    if (ext_PedIsPlayer(fieldAt<CPed*>(intelligence, 0)) &&
        simplestTaskType() == 1303)
        return clearAndFalse();
    if (simplestTaskType() == 254) // climb
        return clearAndFalse();

    CEntity* hitEntity = nullptr;
    CVector delta(0.0f, 0.0f, 0.0f);
    float counter;
    if ((((static_cast<uint32>(m_nStuckCounter) - 1) >> 4) &
         0xFFF) >= 625) {
        // Counter 0 or >10000: restart sampling from here.
        storeCounterPair(this, 1);
        m_vecPreviousPos = pedPos(ped);
        counter = 1.0f;
    } else {
        CVector pos = pedPos(ped);
        delta = CVector(pos.x - m_vecPreviousPos.x,
                        pos.y - m_vecPreviousPos.y,
                        pos.z - m_vecPreviousPos.z);
        m_nStuckCounter = static_cast<uint16>(m_nStuckCounter + 1);
        counter = static_cast<float>(m_nStuckCounter);
    }

    const float timeStep = std::fmax(CTimer::ms_fTimeStep, 0.01f);
    bool stuckCandidate;
    if (50.0f / (timeStep * 4.0f) >= counter) {
        stuckCandidate = false;
    } else {
        const float distSqr = delta.y * delta.y +
                              delta.x * delta.x +
                              delta.z * delta.z;
        // b.lt: unordered (NaN) also counts as stuck.
        stuckCandidate = !(distSqr >= counter * 0.01f);
    }

    if (!stuckCandidate) {
        // Slow/no vertical movement against a building also
        // counts, on a longer fuse (50 / (2 * timeStep)).
        const uint8 numRecords = fieldAt<uint8>(ped, 0xE9);
        if (numRecords < 2 &&
            !(numRecords == 1 &&
              fieldAt<void*>(ped, 0xF0) &&
              (fieldAt<uint8>(fieldAt<void*>(ped, 0xF0), 0x5A) &
               7) == 1)) {
            goto eventCheck;
        }
        if (50.0f / (timeStep + timeStep) >= counter ||
            std::fabs(delta.z) >= counter * 0.004f)
            goto eventCheck;
        if (numRecords >= 2)
            goto stuck;
        // One building collision record: probe sideways.
        {
            CVector side(-delta.y, delta.x, 1.0f);
            side.Normalise();
            CVector pos = pedPos(ped);
            CVector probe = CVector(pos.x + side.x, pos.y + side.y,
                                    pos.z + side.z);
            CColPoint colPoint{};
            float groundZ;
            if (!CWorld::ProcessVerticalLine(
                    probe, -20.0f, colPoint, hitEntity, true,
                    false, false, false, false, false, nullptr) ||
                !CWorld::GetIsLineOfSightClear(
                    pedPos(ped), probe, true, true, false, true, false,
                    false, false)) {
                groundZ = 5001.0f;
            } else {
                groundZ = colPoint.m_vecPosition.z;
            }
            pos = pedPos(ped); // reloaded in the original
            CVector backProbe = CVector(pos.x - side.x,
                                        pos.y - side.y,
                                        pos.z - side.z);
            CColPoint backColPoint{};
            float backGroundZ;
            if (!CWorld::ProcessVerticalLine(
                    backProbe, -20.0f, backColPoint, hitEntity,
                    true, false, false, false, false, false,
                    nullptr) ||
                !CWorld::GetIsLineOfSightClear(
                    pedPos(ped), backProbe, true, true, false, true,
                    false, false, false)) {
                backGroundZ = 5002.0f;
            } else {
                backGroundZ = backColPoint.m_vecPosition.z;
            }

            pos = pedPos(ped); // reloaded in the original
            int32 sideChoice; // w24: -1 none, 0/1/2 reposition
            if (!(groundZ <= 5000.0f) &&
                !(backGroundZ <= 5000.0f)) {
                sideChoice = -1;
                goto applyForce;
            } else if (groundZ >= 5000.0f ||
                       !(groundZ > pos.z - 1.0f)) {
                if (backGroundZ >= 5001.0f ||
                    !(backGroundZ > pos.z - 1.0f)) {
                    sideChoice = 0;
                    goto applyForce;
                }
                sideChoice = 2;
            } else {
                sideChoice = 1;
                if (!(backGroundZ >= 5001.0f) ||
                    groundZ < backGroundZ)
                    goto reposition;
                if (backGroundZ >= 5001.0f ||
                    !(backGroundZ > pos.z - 1.0f)) {
                    sideChoice = 0;
                    goto applyForce;
                }
                sideChoice = 2;
            }
        reposition:
            if (!(fieldAt<uint64>(ped, 0x584) & (uint64(1) << 53)) &&
                !damageFromPedAbove(ped)) {
                pedPos(ped) = (sideChoice == 2)
                                  ? backColPoint.m_vecPosition
                                  : colPoint.m_vecPosition;
                pedPos(ped).z += 1.0f;
            }
        applyForce:
            if (!(groundZ >= backGroundZ))
                side = CVector(-side.x, -side.y, -side.z);
            ext_ApplyMoveForce(
                ped, CVector(side.x * 4.0f, side.y * 4.0f, 1.0f));
            if (sideChoice < 0) {
                m_nStuck = 2;
                goto eventCheck;
            }
            {
                CVector& posRef = pedPos(ped);
                posRef.x += side.x * 0.25f;
                posRef.y += side.y * 0.25f;
                posRef.z += side.z * 0.25f;
            }
            fieldAt<float>(ped, 0x6C4) =
                CGeneral::GetRadianAngleBetweenPoints(
                    side.x, side.y, 0.0f, 0.0f);
            {
                const float heading = CGeneral::LimitRadianAngle(
                    fieldAt<float>(ped, 0x6C4));
                fieldAt<float>(ped, 0x6C4) = 0.0f;
                fieldAt<float>(ped, 0x6C8) = 0.0f;
                if (entity->m_pMat) {
                    const CVector saved = pedPos(ped);
                    entity->m_pMat->SetRotate(0.0f, 0.0f, heading);
                    CVector& posRef = pedPos(ped);
                    posRef.x = saved.x + posRef.x;
                    posRef.y = saved.y + posRef.y;
                    posRef.z = saved.z + posRef.z;
                } else {
                    entity->m_transform.m_heading = heading;
                }
            }
            m_nStuck = 2;
            goto eventCheck;
        }
    }

stuck:
    if (((entity->RandomSeed + CTimer::m_FrameCounter + 3) & 7) !=
        0) {
        m_nStuck = 1;
        goto eventCheck;
    }
    {
        // Every eighth frame or so, check the ground below and
        // snap the ped onto it instead of raising the event.
        CVector pos = pedPos(ped);
        CVector probe(pos.x, pos.y, pos.z + 1.0f);
        CColPoint colPoint{};
        if (!CWorld::ProcessVerticalLine(
                probe, pos.z - 1.0f, colPoint, hitEntity, true,
                true, false, true, false, false, nullptr))
            goto eventCheck; // stale m_nStuck still counts
        const bool headStuck =
            fieldAt<uint64>(ped, 0x584) & (uint64(1) << 53);
        if (!(headStuck &&
              colPoint.m_vecPosition.z + 1.0f >= pedPos(ped).z) &&
            !damageFromPedAbove(ped)) {
            pedPos(ped) = CVector(pos.x, pos.y,
                                  colPoint.m_vecPosition.z + 1.0f);
            if (headStuck)
                fieldAt<uint64>(ped, 0x584) &= ~(uint64(1) << 53);
        }
        fieldAt<uint64>(ped, 0x584) |= uint64(1); // bIsStanding
        storeCounterPair(this, 0);
    }

eventCheck:
    if (m_nStuck == 0)
        return false;
    if (eventGroup->GetEventOfType(66)) {
        // Called twice on a hit (quirk); in water with
        // buoyancy over 1 suppresses the stuck event.
        CEvent* water = eventGroup->GetEventOfType(66);
        if (reinterpret_cast<CEventInWater*>(water)
                ->m_fBuoyancyFraction > 1.0f) {
            fieldAt<uint64>(ped, 0x584) &= ~uint64(1);
            return false;
        }
    }
    {
        CEventStuckInAir event(ped);
        eventGroup->Add(event, false);
    }
    return true;
}
