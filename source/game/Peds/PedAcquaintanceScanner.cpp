#include "PedAcquaintanceScanner.h"

#include <cstddef>
#include <cstring>
#include <new>

#include "DecisionMakerTypes.h" // CDecisionMakerTypes layout

// CPedAcquaintanceScanner bodies; see header. External
// dependencies are declared with their original mangled names
// (TERAMATI via PLT/GOT relocations of the locked build). CPed
// and CPedIntelligence fields are reached by raw offset because
// Ped.h/PedIntelligence.h cannot be included here (stand-in
// conflicts, see header):
//   CPed +0x08 placement position, +0x18 matrix pointer
//   (position at matrix+0x30, forward vector at matrix+0x10,
//   name INFERENSI), +0x538 m_pPedIntelligence, +0x548
//   CharCreatedBy, +0x585 ped flags byte (bit0 = bInVehicle,
//   INFERENSI from Ped.h flag order), +0x63C m_acquaintances,
//   +0x720 m_nPedType.
//   CPedIntelligence +0x00 m_pPed, +0x70 event-handler history
//   (handler at +0x68, history at +0x08 inside it), +0xC8 event
//   group, +0x160 m_iDecisionMakerType, +0x170
//   m_iMaxNumFriendsToInform.

// ---- external variables (original mangled names) ----
extern uint32 timeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern uint8 cheatsActive[] asm("_ZN6CCheat15m_aCheatsActiveE");
extern CDecisionMakerTypes* pedDecisionTypes
    asm("_ZN19CDecisionMakerTypes19m_pPedDecisionTypesE");

// Weak references only: the acquaintance-event vtables are
// never defined/stubbed here (address point is +0x10, TERAMATI).
extern char vtRespect[]
    asm("_ZTV28CEventAcquaintancePedRespect")
    __attribute__((weak));
extern char vtLike[] asm("_ZTV25CEventAcquaintancePedLike")
    __attribute__((weak));
extern char vtSeenCop[] asm("_ZTV13CEventSeenCop")
    __attribute__((weak));
extern char vtDislike[]
    asm("_ZTV28CEventAcquaintancePedDislike")
    __attribute__((weak));
extern char vtHate[] asm("_ZTV25CEventAcquaintancePedHate")
    __attribute__((weak));
extern char vtHateBadlyLit[]
    asm("_ZTV33CEventAcquaintancePedHateBadlyLit")
    __attribute__((weak));

// ---- external functions (original mangled names) ----
bool PedIsAlive(const void* ped) asm("_ZNK4CPed7IsAliveEv");
bool PedIsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");
bool ScriptedTaskGetStatus(const void* ped)
    asm("_ZN22CPedScriptedTaskRecord9GetStatusEPK4CPed");
void* HistoryGetCurrentEvent(const void* history)
    asm("_ZNK20CEventHandlerHistory15GetCurrentEventEv");
bool EventComputeResponseTaskOfType(const void* event, void* ped,
                                    int32 taskType)
    asm("_ZNK22CEventEditableResponse25ComputeResponseTaskOfType"
        "EP4CPedi");
bool IntelligenceFindRespectedFriend(void* intelligence)
    asm("_ZN16CPedIntelligence32FindRespectedFriendInInformRangeEv");
float IntelligenceCanSeeEntityWithLights(const void* intelligence,
                                         const void* entity,
                                         bool lights)
    asm("_ZNK16CPedIntelligence22CanSeeEntityWithLightsEPK7CEntityb");
uint32 AcquaintanceGetAcquaintances(const void* acquaintance,
                                    int32 slot)
    asm("_ZNK13CAcquaintance16GetAcquaintancesEi");
uint32 PedTypeGetPedFlag(int32 type)
    asm("_ZN8CPedType10GetPedFlagEi");
bool GameLogicLaRiotsActiveHere()
    asm("_ZN10CGameLogic17LaRiotsActiveHereEv");
bool GeometryCanPedTargetPed(void* ped, void* targetPed,
                             bool checkVehicle)
    asm("_ZN20CPedGeometryAnalyser15CanPedTargetPedER4CPedS1_b");
void VectorNormalise(float* vec) asm("_ZN7CVector9NormaliseEv");
void DecisionMakerTypesCtor(void* self)
    asm("_ZN19CDecisionMakerTypesC2Ev");
void EventAcquaintancePedCtor(void* self, void* ped)
    asm("_ZN21CEventAcquaintancePedC2EP4CPed");
void EventAcquaintancePedDtor(void* self)
    asm("_ZN21CEventAcquaintancePedD2Ev");
void* EventGroupAdd(void* eventGroup, void* event, bool persistent)
    asm("_ZN11CEventGroup3AddER6CEventb");
void* PedGroupsGetPedsGroup(const void* ped)
    asm("_ZN10CPedGroups12GetPedsGroupEPK4CPed");
bool GroupIntelligenceAddEvent(void* intelligence, void* event)
    asm("_ZN21CPedGroupIntelligence8AddEventER6CEvent");
void* GroupMembershipGetLeader(const void* membership)
    asm("_ZNK19CPedGroupMembership9GetLeaderEv");

namespace {

template <typename T>
T At(const void* base, std::size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(base) + off);
}

const uint8* Bytes(const void* base, std::size_t off) {
    return static_cast<const uint8*>(base) + off;
}

// CPlaceable::GetPosition inlined (TERAMATI): matrix position
// when a matrix exists, placement position otherwise.
const float* PedPosition(const void* ped) {
    const void* matrix = At<void* const>(ped, 0x18);
    const void* pos = matrix ? Bytes(matrix, 0x30) : Bytes(ped, 0x8);
    return static_cast<const float*>(pos);
}

bool PedInVehicle(const void* ped) {
    return (At<uint8>(ped, 0x585) & 1) != 0;
}

int32 PedTypeOf(const void* ped) { return At<int32>(ped, 0x720); }

// CDecisionMakerTypes::HasResponse inlined at the call site
// (TERAMATI), including the lazy singleton construction. The
// original passes a count of 5 for the 4-element event array
// {36, 37, 39, 40} copied to the stack, so a fifth,
// indeterminate stack value is read as an event type when the
// first four decisions are all task 200 (quirk TERAMATI); that
// read is not reproduced here -- only the four known types are
// checked, which differs only in that all-200 case (the fifth
// value is BELUM TERBUKTI).
bool HasDecisionResponse(const CPed& ped) {
    if (!pedDecisionTypes) {
        void* mem = ::operator new(sizeof(CDecisionMakerTypes));
        DecisionMakerTypesCtor(mem);
        pedDecisionTypes = static_cast<CDecisionMakerTypes*>(mem);
    }
    const CDecisionMakerTypes& types = *pedDecisionTypes;
    const void* intelligence = At<void* const>(&ped, 0x538);
    const int32 makerType = At<int32>(intelligence, 0x160);
    const CDecisionMaker* maker;
    if (makerType == CDecisionMakerTypes::PLAYER_DECISION_MAKER) {
        maker = &types.m_defaultPlayerPedDecisionMaker;
    } else if (makerType ==
               CDecisionMakerTypes::DEFAULT_DECISION_MAKER) {
        maker = At<uint8>(&ped, 0x548) == 2
                    ? &types.m_defaultMissionPedDecisionMaker
                    : &types.m_defaultRandomPedDecisionMaker;
    } else {
        maker = &types.m_decisionMakers[makerType];
    }
    static const int32 kEventTypes[4] = {36, 37, 39, 40};
    for (int32 eventType : kEventTypes) {
        const CDecision& decision =
            maker->m_decisions[types.m_eventIndices[eventType]];
        for (int32 task : decision.m_tasks) {
            if (task != 200)
                return true;
        }
    }
    return false;
}

} // namespace

int32 CPedAcquaintanceScanner::ms_iAcquaintanceScanPeriod = 500;
int32 CPedAcquaintanceScanner::
    ms_iAcquaintanceLatencyPeriodDefinite = 3000;
int32 CPedAcquaintanceScanner::ms_iAcquaintanceLatencyPeriodMaybe =
    200;
float CPedAcquaintanceScanner::ms_fThresholdDotProduct = 0.0f;

// 0x5B7DE0
void CPedAcquaintanceScanner::ScanForPedAcquaintanceEvents(
    CPed& ped, CEntity** entities, int32 maxEntities) {
    if (!m_timer.m_bIsActive) {
        m_timer.m_bIsActive = 1;
        m_timer.m_iStartTime =
            static_cast<int32>(timeInMilliseconds);
        m_timer.m_iDuration = ms_iAcquaintanceScanPeriod;
    }
    if (m_timer.m_bIsStopped) {
        m_timer.m_bIsStopped = 0;
        m_timer.m_iStartTime =
            static_cast<int32>(timeInMilliseconds);
    }
    // Unsigned expiry comparison (TERAMATI): not yet expired
    // means no scan this call.
    if (static_cast<uint32>(m_timer.m_iStartTime +
                            m_timer.m_iDuration) >
        timeInMilliseconds)
        return;
    m_timer.m_bIsActive = 1;
    m_timer.m_iStartTime = static_cast<int32>(timeInMilliseconds);
    m_timer.m_iDuration = ms_iAcquaintanceScanPeriod;
    if (!IsScanPermitted(ped))
        return;
    CPed* closest = nullptr;
    int32 index = -1;
    FindClosestAcquaintance(ped, -1, entities, maxEntities, closest,
                            index);
}

// 0x5B7EE0
bool CPedAcquaintanceScanner::IsScanPermitted(const CPed& ped) const {
    if (!PedIsAlive(&ped))
        return false;
    if (At<uint8>(&ped, 0x548) == 2 && !m_bActivatedEverywhere) {
        const bool vehiclePermitted =
            PedInVehicle(&ped) && m_bActivatedInVehicle;
        if (ScriptedTaskGetStatus(&ped)) {
            if (!vehiclePermitted &&
                !m_bActivatedDuringScriptCommands)
                return false;
        } else if (!vehiclePermitted) {
            return false;
        }
    }
    const void* intelligence = At<void* const>(&ped, 0x538);
    void* event = HistoryGetCurrentEvent(Bytes(intelligence, 0x70));
    if (!event)
        return true;
    // Virtual slot 2 (GetEventType, INFERENSI); 36 is the hate
    // acquaintance event (TERAMATI from its GetEventType body).
    using GetEventTypeFn = int32 (*)(void*);
    auto getEventType =
        reinterpret_cast<GetEventTypeFn**>(event)[0][2];
    if (getEventType(event) != 36)
        return true;
    if (At<int32>(intelligence, 0x170) == 0)
        return false;
    if (!EventComputeResponseTaskOfType(
            event, const_cast<CPed*>(&ped), 1700))
        return false;
    return IntelligenceFindRespectedFriend(
        const_cast<void*>(intelligence));
}

// 0x5B7FD8
void CPedAcquaintanceScanner::FindClosestAcquaintance(
    CPed& ped, int32 acquaintanceType, CEntity** entities,
    int32 maxEntities, CPed*& outPed, int32& outIndex) {
    outPed = nullptr;
    if (maxEntities < 1)
        return;
    CPed* candidates[16];
    int32 candidateCount = 0;
    for (int32 i = 0; i < maxEntities; ++i) {
        CPed* other = reinterpret_cast<CPed*>(entities[i]);
        if (!other || !PedIsAlive(other))
            continue;
        const float* otherPos = PedPosition(other);
        const float* pedPos = PedPosition(&ped);
        float diff[3] = {otherPos[0] - pedPos[0],
                         otherPos[1] - pedPos[1],
                         otherPos[2] - pedPos[2]};
        VectorNormalise(diff);
        // The ped matrix is dereferenced unchecked (quirk
        // TERAMATI); its +0x10 vector is dotted with the
        // normalised direction.
        const void* matrix = At<void* const>(&ped, 0x18);
        const float* forward =
            reinterpret_cast<const float*>(Bytes(matrix, 0x10));
        const float dot = forward[0] * diff[0] +
                          forward[1] * diff[1] +
                          forward[2] * diff[2];
        if (!(dot > ms_fThresholdDotProduct) &&
            !PedInVehicle(&ped) && !PedInVehicle(other))
            continue;
        const int32 otherType = PedTypeOf(other);
        if (!(acquaintanceType == -1 && otherType == 6)) {
            bool found = false;
            for (int32 slot = 4;; --slot) {
                if (acquaintanceType == -1 ||
                    acquaintanceType == slot) {
                    const uint32 acquaintances =
                        AcquaintanceGetAcquaintances(
                            Bytes(&ped, 0x63C), slot);
                    if (acquaintances &
                        PedTypeGetPedFlag(otherType))
                        found = true;
                }
                if (found || slot == 0)
                    break;
            }
            if (!found &&
                !(GameLogicLaRiotsActiveHere() &&
                  CanJoinLARiot(ped, *other)))
                continue;
        }
        // Cops (type 6) skip the riot/decision filter entirely
        // (TERAMATI).
        if (otherType != 6 &&
            !(GameLogicLaRiotsActiveHere() &&
              CanJoinLARiot(ped, *other)) &&
            !HasDecisionResponse(ped))
            continue;
        candidates[candidateCount++] = other;
    }
    if (candidateCount < 1)
        return;
    int32 resultType = -1;
    for (int32 i = 0; i < candidateCount; ++i) {
        if (resultType == 4)
            continue;
        CPed* candidate = candidates[i];
        const bool checkVehicle =
            !(PedInVehicle(&ped) || PedInVehicle(candidate));
        if (GeometryCanPedTargetPed(&ped, candidate, checkVehicle))
            resultType = ScanAcquaintanceTypes(
                ped, acquaintanceType, resultType, candidate, outPed,
                outIndex);
    }
}

// 0x5B840C
bool CPedAcquaintanceScanner::CanJoinLARiot(const CPed& ped,
                                            const CPed& otherPed) {
    const int32 pedType = PedTypeOf(&ped);
    // Cop (6), medic (18) and fire (19) never join (bit mask
    // 0xC0040, TERAMATI; names from the ePedType enum).
    if (static_cast<uint32>(pedType) <= 0x13 &&
        ((1u << pedType) & 0xC0040u) != 0)
        return false;
    if (PedIsPlayer(&ped))
        return false;
    if (At<uint8>(&ped, 0x548) == 2)
        return false;
    const CPed* target = &otherPed;
    if (!PedIsPlayer(&otherPed)) {
        void* group = PedGroupsGetPedsGroup(&otherPed);
        bool checkAcquaintance = false;
        if (group) {
            const void* membership = Bytes(group, 0x10);
            // GetLeader is called up to three times (quirk
            // TERAMATI).
            if (GroupMembershipGetLeader(membership)) {
                void* leader = GroupMembershipGetLeader(membership);
                if (PedIsPlayer(leader)) {
                    target = static_cast<const CPed*>(
                        GroupMembershipGetLeader(membership));
                    checkAcquaintance = true;
                }
            }
        }
        if (!checkAcquaintance) {
            const int32 otherType = PedTypeOf(&otherPed);
            // False only for two peds of the same gang type
            // 7..16 (TERAMATI).
            return pedType != otherType ||
                   static_cast<uint32>(pedType - 7) > 9 ||
                   static_cast<uint32>(otherType - 7) > 9;
        }
    }
    // The acquaintances read are the intelligence owner's, not
    // necessarily this ped's (TERAMATI).
    const void* intelligence = At<void* const>(&ped, 0x538);
    const void* owner = At<void* const>(intelligence, 0x0);
    const uint32 acquaintances =
        AcquaintanceGetAcquaintances(Bytes(owner, 0x63C), 0);
    return (PedTypeGetPedFlag(PedTypeOf(target)) & acquaintances) ==
           0;
}

// 0x5B8630
int32 CPedAcquaintanceScanner::ScanAcquaintanceTypes(
    const CPed& ped, int32 acquaintanceType, int32 currentType,
    CPed* otherPed, CPed*& outPed, int32& outIndex) {
    const void* intelligence = At<void* const>(&ped, 0x538);
    const float canSee = IntelligenceCanSeeEntityWithLights(
        intelligence, otherPed, false);
    if (currentType == 4)
        return -1;
    for (int32 slot = 4;;) {
        if (acquaintanceType == -1 || acquaintanceType == slot) {
            bool matched;
            if (acquaintanceType == -1 && slot == 2 &&
                PedTypeOf(otherPed) == 6) {
                matched = true;
            } else if (AcquaintanceGetAcquaintances(
                           Bytes(&ped, 0x63C), slot) &
                       PedTypeGetPedFlag(PedTypeOf(otherPed))) {
                matched = true;
            } else {
                matched = GameLogicLaRiotsActiveHere() &&
                          CanJoinLARiot(ped, *otherPed);
            }
            // Only a slot-4 match the ped can see is recorded;
            // lower slots fall through to the next iteration
            // (quirk TERAMATI).
            if (matched &&
                (slot > 4 || (slot == 4 && canSee != 0.0f))) {
                outPed = otherPed;
                outIndex = slot;
                if (acquaintanceType != -1)
                    return acquaintanceType;
                if (outPed) {
                    const bool added = AddAcquaintanceEvent(
                        ped, slot, outPed);
                    m_timer.m_iStartTime =
                        static_cast<int32>(timeInMilliseconds);
                    m_timer.m_iDuration =
                        (outIndex == 4 && !(canSee >= 0.0f))
                            ? ms_iAcquaintanceLatencyPeriodMaybe
                            : ms_iAcquaintanceLatencyPeriodDefinite;
                    m_timer.m_bIsActive = 1;
                    if (added)
                        return outIndex;
                }
            }
        }
        if (slot - 1 < 0)
            return -1;
        if (slot - currentType == 1)
            return -1;
        --slot;
    }
}

// 0x5B88F8
bool CPedAcquaintanceScanner::AddAcquaintanceEvent(
    const CPed& ped, int32 acquaintanceType, CPed* otherPed) {
    if (static_cast<uint32>(acquaintanceType) > 4)
        return false;
    // Stack event, 0x30 bytes (the HateBadlyLit tail reaches
    // +0x2C, TERAMATI). The base ctor runs first, then the
    // derived vtable pointer is written over it.
    alignas(8) uint8 event[0x30];
    const void* intelligence = At<void* const>(&ped, 0x538);
    auto construct = [&](char* vtable) {
        EventAcquaintancePedCtor(event, otherPed);
        *reinterpret_cast<void**>(event) = vtable + 0x10;
    };
    auto addToEventGroup = [&]() {
        void* added = EventGroupAdd(
            const_cast<uint8*>(Bytes(intelligence, 0xC8)), event,
            false);
        const bool result = added != nullptr;
        EventAcquaintancePedDtor(event);
        return result;
    };
    switch (acquaintanceType) {
    case 0:
        construct(vtRespect);
        return addToEventGroup();
    case 1:
        construct(vtLike);
        return addToEventGroup();
    case 2:
        if (PedTypeOf(otherPed) != 6)
            return false;
        construct(vtSeenCop);
        return addToEventGroup();
    case 3:
        construct(vtDislike);
        return addToEventGroup();
    default: { // 4, hate
        const float canSee = IntelligenceCanSeeEntityWithLights(
            intelligence, otherPed, false);
        if (canSee > 0.0f) {
            if (cheatsActive[0x16] == 0 &&
                !(GameLogicLaRiotsActiveHere() &&
                  CanJoinLARiot(ped, *otherPed))) {
                construct(vtHate);
                return addToEventGroup();
            }
            construct(vtHate);
            void* group = PedGroupsGetPedsGroup(&ped);
            if (group) {
                *reinterpret_cast<int16*>(event + 0xE) = 1502;
                const bool result = GroupIntelligenceAddEvent(
                    const_cast<uint8*>(Bytes(group, 0x60)), event);
                EventAcquaintancePedDtor(event);
                return result;
            }
            *reinterpret_cast<int16*>(event + 0xE) = 1000;
            return addToEventGroup();
        }
        if (canSee >= 0.0f)
            return false;
        // Badly lit (also the NaN path, TERAMATI): stamp the
        // event with the time and the other ped's position.
        construct(vtHateBadlyLit);
        *reinterpret_cast<int32*>(event + 0x20) =
            static_cast<int32>(timeInMilliseconds);
        const float* pos = PedPosition(otherPed);
        std::memcpy(event + 0x24, pos, 3 * sizeof(float));
        return addToEventGroup();
    }
    }
}

// 0x5B8C30
void CPedAcquaintanceScanner::SetTimer(int32 duration) {
    m_timer.m_bIsActive = 1;
    m_timer.m_iStartTime = static_cast<int32>(timeInMilliseconds);
    m_timer.m_iDuration = duration;
}
