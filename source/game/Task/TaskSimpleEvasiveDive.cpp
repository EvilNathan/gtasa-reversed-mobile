#include "TaskSimpleEvasiveDive.h"

#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw fields reached:
// - CPed: +0x08 position fallback, +0x18 matrix ptr (position
//   at matrix+0x30), +0x20 clump (passed to BlendAnimation),
//   +0x720 ped type int (names INFERENSI).
// - CVehicle: +0x5A0 driver ptr (INFERENSI pDriver).
// - CAnimBlendAssociation: +0x34 blend delta float (name
//   INFERENSI).
// - CEvent (type 9, INFERENSI CEventDamage): vtable slot 2
//   GetEventType, +0x18 inflictor ptr, +0x24 weapon int;
//   inflictor byte +0x5A type bits (names INFERENSI).

namespace {

extern "C" {
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void ExtSetFinishCallback(void* anim, void* fn, void* data)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallbackEPFvPS_PvES1_");
void ExtDefaultAnimCB(void* anim, void* data)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21"
        "CAnimBlendAssociationPv");
int16 ExtSay(void* ped, uint16 event, uint32 arg, float volume,
             uint8 a, uint8 b, uint8 c)
    asm("_ZN4CPed3SayEtjfhhh");
void* ExtBlendAnimation(void* clump, int32 group, int32 anim,
                        float delta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId"
        "11AnimationIdf");
bool ExtIsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");
void* ExtFindPlayerWanted(int32 player)
    asm("_Z16FindPlayerWantedi");
void ExtRegisterCrimeImmediately(void* wanted, int32 type,
                                 const void* pos,
                                 unsigned long long crimeId,
                                 bool policeDontReallyCare)
    asm("_ZN7CWanted25RegisterCrime_ImmediatelyE10eCrimeTypeRK7"
        "CVectoryb");
int32 ExtGettPoolVehicleRef(void* vehicle)
    asm("_Z18GettPoolVehicleRefP8CVehicle");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern uint8 useDataFence asm("UseDataFence");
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

// Fence, malloc copy, save, free; the malloc result is not
// null-checked (quirk, TERAMATI).
template <typename T>
void SaveValue(T value) {
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(T));
    *static_cast<T*>(buf) = value;
    ExtSaveData(buf, static_cast<int32>(sizeof(T)));
    std::free(buf);
}

using Self = CTaskSimpleEvasiveDive;

} // namespace

Self::CTaskSimpleEvasiveDive(CVehicle* targetVehicle)
    : m_pTargetVehicle(targetVehicle), m_bIsFinished(false),
      m_pAnim(nullptr) {
    // m_pad19 stays untouched (quirk, TERAMATI).
    if (m_pTargetVehicle)
        ExtRegisterReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
}

Self::~CTaskSimpleEvasiveDive() {
    if (m_pTargetVehicle)
        ExtCleanUpOldReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
    if (m_pAnim)
        ExtSetFinishCallback(
            m_pAnim,
            reinterpret_cast<void*>(&ExtDefaultAnimCB), nullptr);
    // m_pAnim is not nulled here (quirk, TERAMATI).
}

__attribute__((weak)) CTask* Self::Clone() const {
    return new Self(m_pTargetVehicle);
}

__attribute__((weak)) int32 Self::GetTaskType() const {
    return 503;
}

bool Self::MakeAbortable(CPed* /*ped*/, int32 priority,
                         const CEvent* event) {
    if (priority == 2) {
        if (m_pAnim)
            At<float>(m_pAnim, 0x34) = -1000.0f;
        // Callback and m_pAnim are left as-is (quirk, TERAMATI).
        return true;
    }
    if (!event)
        return false;
    using GetEventType = int32 (*)(const void*);
    const auto getType = reinterpret_cast<GetEventType>(
        At<void*>(At<void*>(event, 0), 0x10)); // vtable slot 2
    if (getType(event) != 9)
        return false;
    const void* inflictor = At<void*>(event, 0x18);
    if (!inflictor)
        return false;
    if ((At<uint8>(inflictor, 0x5A) & 7) != 2)
        return false;
    const uint32 weapon =
        static_cast<uint32>(At<int32>(event, 0x24)) - 0x31;
    return weapon < 2; // 49 or 50
}

bool Self::ProcessPed(CPed* ped) {
    if (m_bIsFinished)
        return true;
    if (!m_pAnim)
        StartAnim(ped);
    return false;
}

void Self::StartAnim(CPed* ped) {
    ExtSay(ped, 0x4A, 0, 1.0f, 0, 0, 0);
    m_pAnim = static_cast<CAnimBlendAssociation*>(
        ExtBlendAnimation(At<void*>(ped, 0x20), 0, 0x7F, 8.0f));
    // No null check on the blend result (quirk, TERAMATI).
    ExtSetFinishCallback(
        m_pAnim,
        reinterpret_cast<void*>(&Self::FinishAnimEvasiveDiveCB),
        this);
    if (!m_pTargetVehicle)
        return;
    if (At<int32>(ped, 0x720) != 6)
        return;
    void* driver = At<void*>(m_pTargetVehicle, 0x5A0);
    if (!driver || !ExtIsPlayer(driver))
        return;
    // FindPlayerWanted(-1) is called again for the second
    // crime and neither result is null-checked (TERAMATI).
    for (int32 crime = 8; crime <= 9; ++crime) {
        void* wanted = ExtFindPlayerWanted(-1);
        void* matrix = At<void*>(ped, 0x18);
        const void* pos =
            matrix ? static_cast<uint8*>(matrix) + 0x30
                   : static_cast<uint8*>(static_cast<void*>(ped)) +
                         0x8;
        ExtRegisterCrimeImmediately(
            wanted, crime, pos,
            static_cast<unsigned long long>(
                reinterpret_cast<std::uintptr_t>(ped)),
            false);
    }
}

void Self::FinishAnimEvasiveDiveCB(
    CAnimBlendAssociation* /*anim*/, void* data) {
    Self* self = static_cast<Self*>(data);
    self->m_bIsFinished = true;
    self->m_pAnim = nullptr;
}

__attribute__((weak)) void Self::Serialize() {
    // GetTaskType is called virtually, up to three times
    // (TERAMATI: vtable slot 5 at each site).
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 503) {
        ExtClassSerializeError(503, GetTaskType());
        return;
    }
    SaveValue<int32>(m_pTargetVehicle
                         ? ExtGettPoolVehicleRef(m_pTargetVehicle)
                         : -1);
}
