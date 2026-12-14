#include "TaskSimpleCarSlowDragPedOut.h"

#include <cstddef>
#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw fields reached:
// vehicle+0x198 vehicle audio entity (INFERENSI), vehicle+
// 0x4A8 handling pointer (anim-group byte at +0xDE, names
// INFERENSI), vehicle+0x5A0 driver / vehicle+0x5A8 passenger
// array (INFERENSI), vehicle+0x734 int32 (INFERENSI
// m_baseVehicleType), vehicle+0x758 damage manager
// (INFERENSI), ped+0x20 clump (INFERENSI), occupant+0x340
// ped speech audio entity (INFERENSI), anim+0x34 float
// (INFERENSI m_fBlendDelta), anim+0x38 float time (INFERENSI),
// vehicle anim group stride 0x94. Vehicle virtuals by vtable
// slot: 29 (INFERENSI ProcessOpenDoor, cf. Vehicles/
// Vehicle.h).

namespace {

extern "C" {
void ExtRegisterReference(void* vehicle, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* vehicle, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void ExtSetFinishCallback(void* anim, void* callback, void* data)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallbackEPFvPS_PvES1_");
void ExtDefaultAnimCB(void* anim, void* data)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv");
int32 ExtGetGroup(const void* group, int32 animId)
    asm("_ZN17CVehicleAnimGroup8GetGroupEi");
void* ExtBlendAnimation(void* clump, int32 assocGroup,
                        int32 animId, float blendDelta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId"
        "11AnimationIdf");
void ExtUtilityProcessPed(void* utility, CPed* ped,
                          CVehicle* vehicle, void* anim)
    asm("_ZN28CTaskUtilityLineUpPedWithCar10ProcessPedEP4CPed"
        "P8CVehicleP21CAnimBlendAssociation");
int32 ExtComputePassengerIndex(const CVehicle* vehicle, int32 door)
    asm("_ZN13CCarEnterExit32ComputePassengerIndexFromCarDoorERK8CVehiclei");
int16 ExtGetVehicleTypeForAudio(void* audioEntity)
    asm("_ZN21CAEVehicleAudioEntity22GetVehicleTypeForAudioEv");
uint8 ExtIsPedFemaleForAudio(void* audioEntity)
    asm("_ZN23CAEPedSpeechAudioEntity19IsPedFemaleForAudioEv");
int16 ExtSay(void* ped, uint16 id, uint32 arg, float volume,
             uint8 a, uint8 b, uint8 c)
    asm("_ZN4CPed3SayEtjfhhh");
uint32 ExtGetDoorStatus(const void* damageManager, int32 door)
    asm("_ZNK14CDamageManager13GetDoorStatusEi");
void ExtSetDoorStatus(void* damageManager, int32 door,
                      uint32 status)
    asm("_ZN14CDamageManager13SetDoorStatusEij");
extern char vehicleAnimGroups[]
    asm("_ZN21CVehicleAnimGroupData19m_vehicleAnimGroupsE");
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}
template <typename T>
const T& At(const void* base, std::size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(base) + off);
}

using Self = CTaskSimpleCarSlowDragPedOut;

// Doors 10/11 -> 364, door 18 -> 366, else 365 (TERAMATI in
// MakeAbortable/ProcessPed/StartAnim/FinishCB).
inline int32 AnimIdForDoor(int32 door) {
    if (static_cast<uint32>(door - 10) < 2)
        return 364;
    return door == 18 ? 366 : 365;
}

// Vehicle anim group for the vehicle's handling byte; the
// vehicle and handling pointers are dereferenced unchecked
// (TERAMATI).
inline int32 AssocGroup(const CVehicle* vehicle, int32 animId) {
    const void* handling = At<const void*>(vehicle, 0x4A8);
    return ExtGetGroup(
        vehicleAnimGroups + At<uint8>(handling, 0xDE) * 0x94,
        animId);
}

// Vehicle vtable slot 29 (INFERENSI ProcessOpenDoor) with the
// door anim; time is read from the anim after GetGroup when
// anim is set (TERAMATI load order), else 1.0f.
inline void ProcessOpenDoor(Self* self, CPed* ped,
                            const void* anim) {
    const int32 animId = AnimIdForDoor(self->m_iTargetDoor);
    const int32 assocGroup =
        AssocGroup(self->m_pTargetVehicle, animId);
    const float time = anim ? At<float>(anim, 0x38) : 1.0f;
    using Fn = void (*)(CVehicle*, CPed*, int32, int32, int32,
                        float);
    void* const* vtable = At<void* const*>(self->m_pTargetVehicle, 0);
    reinterpret_cast<Fn>(vtable[29])(
        self->m_pTargetVehicle, ped, self->m_iTargetDoor,
        assocGroup, animId, time);
}

// Inlined SayJacked body (INFERENSI, cf. 0x613110): the
// occupant speaks; vehicleType is the already-queried audio
// type when haveType, else queried here. Returns false when
// Say's low 16 bits are all set (INFERENSI -1 failure).
inline bool SayJacked(void* occupant, CVehicle* vehicle,
                      int16 vehicleType, bool haveType) {
    if (!haveType)
        vehicleType = ExtGetVehicleTypeForAudio(
            static_cast<uint8*>(static_cast<void*>(vehicle)) +
            0x198);
    const uint16 id =
        (static_cast<uint16>(vehicleType) != 0) ? 0x77 : 0x76;
    const int16 result = ExtSay(occupant, id, 0, 1.0f, 0, 0, 0);
    return (static_cast<uint16>(~result) != 0);
}

// Inlined SayJacking body (INFERENSI, cf. 0x613070): the
// dragging ped speaks. The audio type is queried again for
// the second check even when the first was supplied
// (TERAMATI call order).
inline bool SayJacking(CPed* ped, void* occupant,
                       CVehicle* vehicle, int16 vehicleType,
                       bool haveType) {
    uint8* const audioEntity =
        static_cast<uint8*>(static_cast<void*>(vehicle)) + 0x198;
    if (!haveType)
        vehicleType = ExtGetVehicleTypeForAudio(audioEntity);
    uint16 id;
    if (static_cast<uint16>(vehicleType) == 1) {
        id = 0x79;
    } else if (static_cast<uint16>(
                   ExtGetVehicleTypeForAudio(audioEntity)) != 0) {
        id = 0x7C;
    } else {
        const uint8 female = ExtIsPedFemaleForAudio(
            static_cast<uint8*>(occupant) + 0x340);
        id = (female & 0xFF) ? 0x7A : 0x7B;
    }
    const int16 result = ExtSay(ped, id, 0, 1.0f, 0, 0, 0);
    return (static_cast<uint16>(~result) != 0);
}

} // namespace

Self::CTaskSimpleCarSlowDragPedOut(
    CVehicle* vehicle, int32 door,
    CTaskUtilityLineUpPedWithCar* utility,
    bool quitAfterDraggingPedOut)
    : m_bIsFinished(false), m_pAnim(nullptr),
      m_pTargetVehicle(vehicle), m_iTargetDoor(door),
      m_pUtility(utility),
      m_bQuitAfterDraggingPedOut(quitAfterDraggingPedOut) {
    if (m_pTargetVehicle)
        ExtRegisterReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
}

Self::~CTaskSimpleCarSlowDragPedOut() {
    if (m_pTargetVehicle)
        ExtCleanUpOldReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
    if (m_pAnim)
        ExtSetFinishCallback(
            m_pAnim,
            reinterpret_cast<void*>(&ExtDefaultAnimCB), nullptr);
}

CTask* Self::Clone() const {
    // m_bIsFinished/m_pAnim are not copied (TERAMATI); the
    // quit byte is copied raw, so a poked value > 1 survives
    // (quirk, TERAMATI ldrb/strb without masking).
    Self* clone = new Self(m_pTargetVehicle, m_iTargetDoor,
                           m_pUtility,
                           m_bQuitAfterDraggingPedOut);
    reinterpret_cast<uint8&>(clone->m_bQuitAfterDraggingPedOut) =
        reinterpret_cast<const uint8&>(
            m_bQuitAfterDraggingPedOut);
    return clone;
}

int32 Self::GetTaskType() const { return 820; }

bool Self::MakeAbortable(CPed* ped, int32 priority,
                         const CEvent*) {
    if (priority != 2)
        return false;
    if (m_pAnim)
        At<float>(m_pAnim, 0x34) = -1000.0f; // TERAMATI bits
    if (m_pTargetVehicle)
        ProcessOpenDoor(this, ped, nullptr);
    return true;
}

void Self::ComputeAnimID(int32& assocGroup, int32& animId) const {
    // .rodata table at 0x75FC80 (TERAMATI): only doors
    // 8/9/10/11/18 (mask 0x40F over door-8) write animId;
    // any other door leaves it untouched and feeds its
    // incoming value to GetGroup (quirk).
    static const int32 table[11] = {365, 365, 364, 364, 0, 0,
                                    0,   0,   0,   0,   366};
    const uint32 index = static_cast<uint32>(m_iTargetDoor - 8);
    if (index < 11 && ((0x40Fu >> index) & 1u))
        animId = table[index];
    assocGroup = AssocGroup(m_pTargetVehicle, animId);
}

bool Self::ProcessPed(CPed* ped) {
    if (m_bIsFinished)
        return true;
    if (!m_pTargetVehicle)
        return true;
    const void* handling = At<const void*>(m_pTargetVehicle, 0x4A8);
    const uint8 animGroup = At<uint8>(handling, 0xDE);
    if (animGroup == 0x0F || animGroup == 0x18)
        return true;
    if (animGroup == 0x10 && m_iTargetDoor == 8)
        return true;
    if (!m_pAnim) {
        // StartAnim body inlined, not called (TERAMATI).
        const int32 animId = AnimIdForDoor(m_iTargetDoor);
        const int32 assocGroup =
            AssocGroup(m_pTargetVehicle, animId);
        m_pAnim = static_cast<CAnimBlendAssociation*>(
            ExtBlendAnimation(At<void*>(ped, 0x20), assocGroup,
                              animId, 1000.0f));
        // No null check on m_pAnim (TERAMATI quirk).
        ExtSetFinishCallback(
            m_pAnim,
            reinterpret_cast<void*>(
                &Self::FinishAnimCarSlowDragPedOutCB),
            this);
        // Speech: occupant of the target door, if any.
        void* occupant = nullptr;
        if (m_pTargetVehicle) {
            if (m_iTargetDoor == 10) {
                occupant = At<void*>(m_pTargetVehicle, 0x5A0);
            } else {
                const int32 index = ExtComputePassengerIndex(
                    m_pTargetVehicle, m_iTargetDoor);
                occupant = At<void*>(
                    m_pTargetVehicle,
                    0x5A8 + static_cast<std::size_t>(
                                static_cast<int64>(index) * 8));
            }
        }
        if (occupant) {
            const int random = std::rand();
            const int16 vehicleType = ExtGetVehicleTypeForAudio(
                static_cast<uint8*>(
                    static_cast<void*>(m_pTargetVehicle)) +
                0x198);
            if ((random & 0x3FF) < 0x201) {
                if (!SayJacked(occupant, m_pTargetVehicle,
                               vehicleType, true))
                    SayJacking(ped, occupant, m_pTargetVehicle,
                               0, false);
            } else {
                if (!SayJacking(ped, occupant, m_pTargetVehicle,
                                vehicleType, true))
                    SayJacked(occupant, m_pTargetVehicle, 0,
                              false);
            }
        }
    }
    ProcessOpenDoor(this, ped, m_pAnim);
    return false;
}

void Self::StartAnim(const CPed* ped) {
    const int32 animId = AnimIdForDoor(m_iTargetDoor);
    const int32 assocGroup = AssocGroup(m_pTargetVehicle, animId);
    m_pAnim = static_cast<CAnimBlendAssociation*>(ExtBlendAnimation(
        At<void*>(const_cast<CPed*>(ped), 0x20), assocGroup,
        animId, 1000.0f)); // TERAMATI immediate
    // No null check on m_pAnim (TERAMATI quirk).
    ExtSetFinishCallback(
        m_pAnim,
        reinterpret_cast<void*>(
            &Self::FinishAnimCarSlowDragPedOutCB),
        this);
}

bool Self::SetPedPosition(CPed* ped) {
    // Utility pointer unchecked (TERAMATI quirk).
    ExtUtilityProcessPed(m_pUtility, ped, m_pTargetVehicle,
                         m_pAnim);
    return true;
}

void Self::FinishAnimCarSlowDragPedOutCB(CAnimBlendAssociation*,
                                         void* data) {
    Self* self = static_cast<Self*>(data);
    // No blend kill (TERAMATI).
    self->m_bIsFinished = true;
    self->m_pAnim = nullptr;
    if (!self->m_pTargetVehicle)
        return;
    ProcessOpenDoor(self, nullptr, nullptr);
    if (!self->m_pTargetVehicle) // reloaded in the original
        return;
    if (At<int32>(self->m_pTargetVehicle, 0x734) != 0)
        return;
    // GetDoorStatus called up to three times (quirk,
    // TERAMATI): proceed on first == 0 or second == 2, then
    // set to third + 1.
    uint8* const damageManager =
        static_cast<uint8*>(
            static_cast<void*>(self->m_pTargetVehicle)) +
        0x758;
    if (ExtGetDoorStatus(damageManager, self->m_iTargetDoor) != 0 &&
        ExtGetDoorStatus(damageManager, self->m_iTargetDoor) != 2)
        return;
    ExtSetDoorStatus(
        damageManager, self->m_iTargetDoor,
        ExtGetDoorStatus(damageManager, self->m_iTargetDoor) + 1);
}
