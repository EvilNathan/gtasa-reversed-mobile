#include "TaskSimpleBikeJacked.h"

#include <cstddef>
#include <cstdlib>

#include "TaskComplexFollowNodeRoute.h" // CVector (via Vector.h)

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw fields reached:
// ped+0x20 clump (INFERENSI), ped+0x198 ped audio entity
// (INFERENSI), ped+0x340 ped speech audio entity (INFERENSI),
// ped+0x538 intelligence pointer (event group at +0xC8,
// INFERENSI), ped+0x585 flag byte (bit 0 in vehicle,
// INFERENSI), ped+0x708 vehicle pointer (INFERENSI),
// vehicle+0x68/+0x130 vectors (INFERENSI move speed / damage
// normal), vehicle+0x198 vehicle audio entity (INFERENSI),
// vehicle vtable +0x180 (INFERENSI GetRideAnimData, result
// +0x00 assoc group), anim+0x34 float (INFERENSI
// m_fBlendDelta), assoc+0x38 float time (INFERENSI), stack
// event byte +0x41 (INFERENSI m_bWasDriver/m_bForce bits).

namespace {

extern "C" {
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void ExtSetFinishCallback(void* anim, void* callback, void* data)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallbackEPFvPS_PvES1_");
void ExtDefaultAnimCB(void* anim, void* data)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21"
        "CAnimBlendAssociationPv");
void* ExtBlendAnimation(void* clump, int32 assocGroup,
                        int32 animId, float blendDelta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId"
        "11AnimationIdf");
void ExtUtilityCtor(void* utility, const CVector& pos, int32 a,
                    int32 b, int32 door)
    asm("_ZN28CTaskUtilityLineUpPedWithCarC1ERK7CVectoriii");
void ExtUtilityDtor(void* utility)
    asm("_ZN28CTaskUtilityLineUpPedWithCarD1Ev");
void ExtEventKnockOffBikeCtor(void* event, void* vehicle,
                              const CVector& colSpeed,
                              const CVector& colNormal,
                              float collisionImpulse,
                              float pedDamage, int32 weaponUsed,
                              int8 dirn, int32 downTime,
                              void* draggingPed, bool wasDriver,
                              bool force)
    asm("_ZN18CEventKnockOffBikeC1EP8CVehicleRK7CVectorS4_ff"
        "11eWeaponTypeaiP4CPedbb");
void ExtEventKnockOffBikeDtor(void* event)
    asm("_ZN18CEventKnockOffBikeD1Ev");
void ExtEventGroupAdd(void* group, void* event, bool flag)
    asm("_ZN11CEventGroup3AddER6CEventb");
uint32 ExtIsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");
uint32 ExtIsDriver(const void* vehicle, const void* ped)
    asm("_ZNK8CVehicle8IsDriverEPK4CPed");
void ExtSetRadioStation(void* ped)
    asm("_ZN4CPed15SetRadioStationEv");
void ExtPlayerAboutToExitVehicleAsDriver(void* audioEntity)
    asm("_ZN21CAEVehicleAudioEntity32"
        "PlayerAboutToExitVehicleAsDriverEv");
void* ExtGetAssociation(void* clump, uint32 animId)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
int16 ExtGetVehicleTypeForAudio(void* audioEntity)
    asm("_ZN21CAEVehicleAudioEntity22GetVehicleTypeForAudioEv");
uint8 ExtIsPedFemaleForAudio(void* audioEntity)
    asm("_ZN23CAEPedSpeechAudioEntity19IsPedFemaleForAudioEv");
int16 ExtSay(void* ped, uint16 id, uint32 arg, float volume,
             uint8 a, uint8 b, uint8 c)
    asm("_ZN4CPed3SayEtjfhhh");
void ExtAddAudioEvent(void* audioEntity, int32 event, float a,
                      float b, void* physical, uint8 c, int32 d,
                      uint32 e)
    asm("_ZN17CAEPedAudioEntity13AddAudioEventEiffP9CPhysicalhij");
void ExtSetPedPositionInCar(void* ped)
    asm("_ZN4CPed19SetPedPositionInCarEv");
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

using Self = CTaskSimpleBikeJacked;

// Inlined SayJacked body (INFERENSI, cf. 0x613110): the jacked
// ped speaks. Returns false when Say's low 16 bits are all set
// (INFERENSI -1 failure), which is what lets the other speaker
// talk in ProcessPed.
inline bool SayJacked(CPed* ped, CVehicle* vehicle) {
    const int16 vehicleType = ExtGetVehicleTypeForAudio(
        static_cast<uint8*>(static_cast<void*>(vehicle)) + 0x198);
    const uint16 id =
        (static_cast<uint16>(vehicleType) != 0) ? 119 : 118;
    const int16 result = ExtSay(ped, id, 0, 1.0f, 0, 0, 0);
    return (static_cast<uint16>(~result) != 0);
}

// Inlined SayJacking body (INFERENSI, cf. 0x613070): the
// dragging ped speaks; the female check reads the jacked ped.
// The audio type is queried again for the second check even
// though the first was just read (TERAMATI call order).
inline bool SayJacking(CPed* draggingPed, CPed* ped,
                       CVehicle* vehicle) {
    uint8* const audioEntity =
        static_cast<uint8*>(static_cast<void*>(vehicle)) + 0x198;
    uint16 id;
    if (static_cast<uint16>(
            ExtGetVehicleTypeForAudio(audioEntity)) == 1) {
        id = 121;
    } else if (static_cast<uint16>(
                   ExtGetVehicleTypeForAudio(audioEntity)) != 0) {
        id = 124;
    } else {
        const uint8 female = ExtIsPedFemaleForAudio(
            static_cast<uint8*>(static_cast<void*>(ped)) + 0x340);
        id = (female & 0xFF) ? 122 : 123;
    }
    const int16 result = ExtSay(draggingPed, id, 0, 1.0f, 0, 0, 0);
    return (static_cast<uint16>(~result) != 0);
}

} // namespace

Self::CTaskSimpleBikeJacked(CVehicle* vehicle, int32 door,
                            int32 downTime, CPed* draggingPed,
                            bool wasDriver)
    : m_bIsFinished(false), m_pAnim(nullptr),
      m_nFinishAnim(static_cast<AnimationId>(191)),
      m_pTargetVehicle(vehicle), m_iTargetDoor(door),
      m_iDownTime(downTime), m_pDraggingPed(draggingPed),
      m_bWasDriver(wasDriver), m_pUtility(nullptr) {
    // m_pad11/m_pad24/m_pad41 stay untouched (quirk, TERAMATI).
    if (m_pTargetVehicle)
        ExtRegisterReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
    // Reloaded from the member, as in the original (TERAMATI).
    if (m_pDraggingPed)
        ExtRegisterReference(
            m_pDraggingPed,
            reinterpret_cast<void**>(&m_pDraggingPed));
}

Self::~CTaskSimpleBikeJacked() {
    if (m_pTargetVehicle)
        ExtCleanUpOldReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
    if (m_pDraggingPed)
        ExtCleanUpOldReference(
            m_pDraggingPed,
            reinterpret_cast<void**>(&m_pDraggingPed));
    if (m_pUtility) {
        ExtUtilityDtor(m_pUtility);
        ::operator delete(m_pUtility);
    }
    if (m_pAnim)
        ExtSetFinishCallback(
            m_pAnim,
            reinterpret_cast<void*>(&ExtDefaultAnimCB), nullptr);
    // m_pAnim/m_pUtility are not nulled here (quirk, TERAMATI).
}

CTask* Self::Clone() const {
    Self* clone = new Self(m_pTargetVehicle, m_iTargetDoor,
                           m_iDownTime, m_pDraggingPed,
                           m_bWasDriver);
    // The inlined ctor copies the wasDriver byte raw, without
    // the ctor argument's & 1 mask, so a poked value > 1
    // survives cloning (quirk, TERAMATI ldrb/strb).
    reinterpret_cast<uint8&>(clone->m_bWasDriver) =
        reinterpret_cast<const uint8&>(m_bWasDriver);
    return clone;
}

int32 Self::GetTaskType() const { return 826; }

bool Self::MakeAbortable(CPed* /*ped*/, int32 priority,
                         const CEvent* /*event*/) {
    if (priority != 2)
        return false;
    if (m_pAnim)
        At<float>(m_pAnim, 0x34) = -1000.0f;
    return true;
}

bool Self::ProcessPed(CPed* ped) {
    if (!m_pTargetVehicle)
        return true;
    // Ped dereferenced unchecked (quirk, TERAMATI).
    if (!(At<uint8>(ped, 0x585) & 0x01) && !m_pAnim)
        return true;
    if (m_bIsFinished) {
        if (static_cast<int32>(m_nFinishAnim) == 191)
            return true;
        // Result discarded; m_pAnim is not set (TERAMATI).
        ExtBlendAnimation(At<void*>(ped, 0x20), 0,
                          static_cast<int32>(m_nFinishAnim),
                          100.0f);
        // Stack CEventKnockOffBike, size 0x50 (DWARF, cf.
        // Events/EventKnockOffBike.h; not included to avoid its
        // include web). Vehicle vectors passed by reference
        // straight out of the vehicle (TERAMATI).
        alignas(8) char event[0x50];
        ExtEventKnockOffBikeCtor(
            event, m_pTargetVehicle,
            At<const CVector>(m_pTargetVehicle, 0x68),
            At<const CVector>(m_pTargetVehicle, 0x130), 0.0f,
            0.0f, 55, 0, m_iDownTime, m_pDraggingPed, m_bWasDriver,
            true);
        // Force bit OR-ed in again after construction
        // (TERAMATI; byte +0x41 bit 1).
        At<uint8>(event, 0x41) |= 0x02;
        ExtEventGroupAdd(
            static_cast<uint8*>(At<void*>(ped, 0x538)) + 0xC8,
            event, true);
        m_nFinishAnim = static_cast<AnimationId>(191);
        ExtEventKnockOffBikeDtor(event);
        return false;
    }
    // IsPlayer is called twice, once per branch (TERAMATI);
    // only bit 0 of each result is tested.
    if (!(ExtIsPlayer(ped) & 0x01)) {
        if (ExtIsDriver(m_pTargetVehicle, ped) & 0x01)
            ExtSetRadioStation(ped);
    }
    if (ExtIsPlayer(ped) & 0x01) {
        void* pedVehicle = At<void*>(ped, 0x708);
        if (pedVehicle)
            ExtPlayerAboutToExitVehicleAsDriver(
                static_cast<uint8*>(pedVehicle) + 0x198);
    }
    if (!m_pAnim) {
        bool startAnim = true;
        if (m_pDraggingPed) {
            // Each lookup reloads the dragging ped (TERAMATI).
            void* assoc = ExtGetAssociation(
                At<void*>(m_pDraggingPed, 0x20), 365);
            if (!assoc)
                assoc = ExtGetAssociation(
                    At<void*>(m_pDraggingPed, 0x20), 364);
            if (!assoc)
                assoc = ExtGetAssociation(
                    At<void*>(m_pDraggingPed, 0x20), 363);
            CPed* draggingPed = m_pDraggingPed; // reloaded
            if (assoc && draggingPed &&
                !(At<float>(assoc, 0x38) > 0.3f)) {
                // Dragging anim still early (NaN included):
                // no speech, no hit anim this call (TERAMATI).
                startAnim = false;
            } else if (draggingPed) {
                if ((std::rand() & 0x3FF) < 513) {
                    if (!SayJacked(ped, m_pTargetVehicle))
                        SayJacking(draggingPed, ped,
                                   m_pTargetVehicle);
                } else {
                    if (!SayJacking(draggingPed, ped,
                                    m_pTargetVehicle))
                        SayJacked(ped, m_pTargetVehicle);
                }
            }
            // A dragging ped that vanished during the lookups
            // skips speech and goes straight to the hit anim.
        }
        if (startAnim) {
            // Vehicle vtable +0x180 (INFERENSI GetRideAnimData);
            // the result is dereferenced unchecked (TERAMATI).
            using RideFn = void* (*)(CVehicle*);
            void* vtable = At<void*>(m_pTargetVehicle, 0);
            void* rideData = At<RideFn>(vtable, 0x180)(
                m_pTargetVehicle);
            m_pAnim = static_cast<CAnimBlendAssociation*>(
                ExtBlendAnimation(At<void*>(ped, 0x20),
                                  At<int32>(rideData, 0), 201,
                                  8.0f));
            // No null check on the blend result (TERAMATI).
            ExtSetFinishCallback(
                m_pAnim,
                reinterpret_cast<void*>(
                    &Self::FinishAnimBikeHitCB),
                this);
            ExtAddAudioEvent(
                static_cast<uint8*>(static_cast<void*>(ped)) +
                    0x198,
                72, 0.0f, 1.0f, nullptr, 0, 0, 0);
        }
    }
    if (!m_pUtility) {
        void* utility = ::operator new(0x1C);
        const CVector zero(0.0f, 0.0f, 0.0f);
        ExtUtilityCtor(utility, zero, 0, 0, m_iTargetDoor);
        m_pUtility =
            static_cast<CTaskUtilityLineUpPedWithCar*>(utility);
    }
    return false;
}

bool Self::SetPedPosition(CPed* ped) {
    // Own fields ignored; ped dereferenced unchecked
    // (TERAMATI).
    if (At<void*>(ped, 0x708) && (At<uint8>(ped, 0x585) & 0x01))
        ExtSetPedPositionInCar(ped);
    return true;
}

void Self::FinishAnimBikeHitCB(CAnimBlendAssociation* /*anim*/,
                               void* data) {
    Self* self = static_cast<Self*>(data);
    self->m_pAnim = nullptr;
    self->m_bIsFinished = true;
    // Doors 8 and 10 (door | 2 == 10) get 105, the rest 106
    // (TERAMATI).
    self->m_nFinishAnim = static_cast<AnimationId>(
        (self->m_iTargetDoor | 2) == 10 ? 105 : 106);
}
