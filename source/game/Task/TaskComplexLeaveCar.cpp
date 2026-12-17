#include "TaskComplexLeaveCar.h"

#include <cstdlib>
#include <cstring>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw field offsets:
// ped +0x18 matrix ptr (position at matrix+0x30, else ped
// +0x08), +0x20 clump, +0x54C state int, +0x584/+0x58C flag
// qwords (bits 8 / 6; byte +0x585 bit 0 = in vehicle,
// INFERENSI), +0x58A byte (bit 3), +0x70 float, +0x708
// vehicle ptr, +0x8DC signed byte index into 0x20-stride
// records at ped+0x730; vehicle +0x5A byte, +0x4A8 handling
// ptr (byte +0xCD bits 1/7), +0x4EA/+0x500 bytes, +0x5A0
// driver, +0x5A8/+0x5B0/+0x5B8 passengers, +0x5E9
// num-getting-in byte, +0x5EA getting-out flags byte, +0x684
// int, +0x734/+0x738 ints, +0x758 damage manager, +0x800
// per-door ptr array (index = door), +0x68.. move speed
// vector; event +0x0D/+0x48 bytes; line-up utility +0x14
// int; group +0x10 membership, +0x60 intelligence.
// Virtual slots called raw: event type slot 2, vehicle slots
// 56 (0x1C0) and 58 (0x1D0) — names BELUM TERBUKTI.

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void ExtTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
bool ExtIsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");
void ExtSetPedState(void* ped, int32 state)
    asm("_ZN4CPed11SetPedStateE9ePedState");
void ExtSetRadioStation(void* ped)
    asm("_ZN4CPed15SetRadioStationEv");
void* ExtGetPedsGroup(const void* ped)
    asm("_ZN10CPedGroups12GetPedsGroupEPK4CPed");
bool ExtIsLeader(const void* membership, const void* ped)
    asm("_ZNK19CPedGroupMembership8IsLeaderEPK4CPed");
void ExtAddEvent(void* intelligence, void* event)
    asm("_ZN21CPedGroupIntelligence8AddEventER6CEvent");
void* ExtEventNew(std::size_t size) asm("_ZN6CEventnwEm");
void ExtEventEditableResponseCtor(void* self)
    asm("_ZN22CEventEditableResponseC2Ev");
void ExtEventGroupEventCtor(void* self, void* ped, void* event)
    asm("_ZN16CEventGroupEventC1EP4CPedP6CEvent");
void ExtEventGroupEventDtor(void* self)
    asm("_ZN16CEventGroupEventD1Ev");
void ExtPlayerAboutToExit(void* audio)
    asm("_ZN21CAEVehicleAudioEntity32PlayerAboutToExitVehicleAsDriver"
        "Ev");
int32 ExtComputeTargetDoorToExit(const void* vehicle,
                                 const void* ped)
    asm("_ZN13CCarEnterExit23ComputeTargetDoorToExitERK8CVehicleRK4CPed");
int32 ExtComputeDoorFlag(const void* vehicle, int32 door, bool b)
    asm("_ZN13CCarEnterExit15ComputeDoorFlagERK8CVehicleib");
bool ExtIsRoomForPedToLeaveCar(const void* vehicle, int32 door,
                               void* vec)
    asm("_ZN13CCarEnterExit22IsRoomForPedToLeaveCarERK8CVehicleiP7CVector");
bool ExtCarHasDoorToClose(const void* vehicle, int32 door)
    asm("_ZN13CCarEnterExit17CarHasDoorToCloseERK8CVehiclei");
void ExtCheckDoorsFreeOfPeds(const void* vehicle, int32 door,
                             bool& a, bool& b)
    asm("_ZN37CTaskSimpleCarWaitForDoorNotToBeInUse20CheckDoorsFreeOfPeds"
        "ERK8CVehicleiRbS3_");
void ExtClearGettingOutFlags(void* vehicle, uint8 flags)
    asm("_ZN8CVehicle20ClearGettingOutFlagsEh");
void ExtSetGettingOutFlags(void* vehicle, uint8 flags)
    asm("_ZN8CVehicle18SetGettingOutFlagsEh");
bool ExtIsDriver(const void* vehicle, const void* ped)
    asm("_ZNK8CVehicle8IsDriverEPK4CPed");
bool ExtIsPassenger(const void* vehicle, const void* ped)
    asm("_ZNK8CVehicle11IsPassengerEPK4CPed");
int32 ExtGetDoorStatus(const void* damage, int32 door)
    asm("_ZNK14CDamageManager13GetDoorStatusEi");
void ExtSetDoorStatus(void* damage, int32 door, uint32 status)
    asm("_ZN14CDamageManager13SetDoorStatusEij");
void* ExtBlendAnimation(void* clump, int32 group, int32 anim,
                        float delta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId"
        "11AnimationIdf");
bool ExtProcessVerticalLine(const void* pos, float dist,
                            void* colPoint, void** entity, bool a,
                            bool b, bool c, bool d, bool e,
                            bool f, void* poly)
    asm("_ZN6CWorld19ProcessVerticalLineERK7CVectorfR9CColPointRP7CEntity"
        "bbbbbbP15CStoredCollPoly");
void* ExtGetVehicle(int32 ref) asm("_ZN6CPools10GetVehicleEi");
int32 ExtGetVehicleRef(void* vehicle)
    asm("_Z18GettPoolVehicleRefP8CVehicle");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
extern uint8 useDataFence asm("UseDataFence");

// Subtask constructors (all unmapped in the ledger).
void ExtCloseDoorCtor(void* self, void* vehicle, int32 door,
                      void* lineUp)
    asm("_ZN34CTaskSimpleCarCloseDoorFromOutsideC1EP8CVehiclei"
        "P28CTaskUtilityLineUpPedWithCar");
void ExtCloseDoorDtor(void* self)
    asm("_ZN34CTaskSimpleCarCloseDoorFromOutsideD1Ev");
bool ExtCloseDoorMakeAbortable(void* self, void* ped,
                               int32 priority, const void* event)
    asm("_ZN34CTaskSimpleCarCloseDoorFromOutside13MakeAbortableEP4CPedi"
        "PK6CEvent");
void ExtGetOutCtor(void* self, void* vehicle, int32 door,
                   void* lineUp)
    asm("_ZN20CTaskSimpleCarGetOutC1EP8CVehiclei"
        "P28CTaskUtilityLineUpPedWithCar");
void ExtJumpOutCtor(void* self, void* vehicle, int32 door,
                    void* lineUp)
    asm("_ZN21CTaskSimpleCarJumpOutC1EP8CVehiclei"
        "P28CTaskUtilityLineUpPedWithCar");
void ExtSetPedOutCtor(void* self, void* vehicle, int32 door,
                      bool sensible)
    asm("_ZN23CTaskSimpleCarSetPedOutC1EP8CVehicleib");
void ExtSetPedOutDtor(void* self)
    asm("_ZN23CTaskSimpleCarSetPedOutD1Ev");
bool ExtSetPedOutProcessPed(void* self, void* ped)
    asm("_ZN23CTaskSimpleCarSetPedOut10ProcessPedEP4CPed");
void ExtForcePedOutCtor(void* self, void* vehicle, int32 door)
    asm("_ZN25CTaskSimpleCarForcePedOutC1EP8CVehiclei");
void ExtWaitForDoorCtor(void* self, void* vehicle, int32 door,
                        int32 a)
    asm("_ZN37CTaskSimpleCarWaitForDoorNotToBeInUseC1EP8CVehicleii");
void ExtWaitToSlowDownCtor(void* self, void* vehicle, int32 a)
    asm("_ZN28CTaskSimpleCarWaitToSlowDownC1EP8CVehiclei");
void ExtSlowBeDraggedOutCtor(void* self, void* vehicle,
                             int32 door, bool b)
    asm("_ZN31CTaskComplexCarSlowBeDraggedOutC1EP8CVehicleib");
void ExtSimpleDieCtor(void* self, int32 group, int32 anim,
                      float blendDelta, float speed)
    asm("_ZN14CTaskSimpleDieC1E12AssocGroupId11AnimationIdff");
void ExtGetUpCtor(void* self)
    asm("_ZN30CTaskComplexGetUpAndStandStillC1Ev");
void ExtLineUpCtor(void* self, const void* vec, int32 a, int32 b,
                   int32 door)
    asm("_ZN28CTaskUtilityLineUpPedWithCarC1ERK7CVectoriii");
void ExtLineUpDtor(void* self)
    asm("_ZN28CTaskUtilityLineUpPedWithCarD1Ev");

// Weak vtable references for the inline-constructed objects,
// so host tests link with these null instead of stubbing
// vtables (pattern from TaskComplexFollowNodeRoute.cpp).
extern char vtPause[] asm("_ZTV16CTaskSimplePause")
    __attribute__((weak));
extern char vtLeaveBoat[] asm("_ZTV21CTaskComplexLeaveBoat")
    __attribute__((weak));
extern char vtCarDrive[] asm("_ZTV19CTaskSimpleCarDrive")
    __attribute__((weak));
extern char vtCarDriveTimed[] asm("_ZTV24CTaskSimpleCarDriveTimed")
    __attribute__((weak));
extern char vtLeaderExited[]
    asm("_ZTV29CEventLeaderExitedCarAsDriver")
    __attribute__((weak));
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

void SetVTable(void* obj, char* vtable) {
    At<void*>(obj, 0) =
        vtable ? static_cast<void*>(vtable + 0x10) : nullptr;
}

// Raw virtual call by vtable slot (event type, vehicle
// slots 56/58).
template <typename R, typename... Args>
R CallSlot(const void* obj, int slot, Args... args) {
    using Fn = R (*)(const void*, Args...);
    void* const* vtable = At<void* const*>(obj, 0);
    return reinterpret_cast<Fn>(vtable[slot])(obj, args...);
}

using Self = CTaskComplexLeaveCar;

template <typename T>
void SaveValue(T value) {
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(T));
    *static_cast<T*>(buf) = value;
    ExtSaveData(buf, static_cast<int32>(sizeof(T)));
    std::free(buf);
}
// The bool fields are saved straight from the object, no
// malloc copy (TERAMATI).
void SaveByte(const void* ptr) {
    if (useDataFence)
        ExtAddDataFence();
    ExtSaveData(const_cast<void*>(ptr), 1);
}
template <typename T>
T LoadValue() {
    if (useDataFence) {
        const uint8 use = useDataFence;
        uint16 fence;
        useDataFence = 0;
        ExtLoadData(&fence, 2);
        useDataFence = use;
    }
    T value;
    ExtLoadData(&value, static_cast<int32>(sizeof(T)));
    return value;
}

CTask* MakeSetPedOut(const Self* self) {
    void* task = ExtTaskNew(0x28);
    ExtSetPedOutCtor(task, self->m_pTargetVehicle,
                     self->m_iTargetDoor, self->m_bSensibleLeaveCar);
    return static_cast<CTask*>(task);
}
CTask* MakeDie(const Self* self) {
    void* task = ExtTaskNew(0x38);
    ExtSimpleDieCtor(task, 0, self->m_dieAnim,
                     self->m_fDieAnimBlendDelta,
                     self->m_fDieAnimSpeed);
    return static_cast<CTask*>(task);
}
CTask* MakeGetUp() {
    void* task = ExtTaskNew(0x18);
    ExtGetUpCtor(task);
    return static_cast<CTask*>(task);
}
CTask* MakeCloseDoor(const Self* self) {
    void* task = ExtTaskNew(0x38);
    ExtCloseDoorCtor(task, self->m_pTargetVehicle,
                     self->m_iTargetDoor,
                     self->m_pTaskUtilityLineUpPedWithCar);
    return static_cast<CTask*>(task);
}

// ClearGettingOutFlags + num-getting-in bookkeeping shared by
// MakeAbortable and CreateNextSubTask (inlined in the
// original; the dtor does the same without zeroing).
void ClearExitFlags(Self* self) {
    ExtClearGettingOutFlags(self->m_pTargetVehicle,
                            self->m_nDoorFlagsSet);
    self->m_nDoorFlagsSet = 0;
    uint8& num = At<uint8>(self->m_pTargetVehicle, 0x5E9);
    num = static_cast<uint8>(num - self->m_nNumGettingInSet);
    self->m_nNumGettingInSet = 0;
}

} // namespace

Self::CTaskComplexLeaveCar(CVehicle* vehicle, int32 targetDoor,
                           int32 delayTime, bool sensibleLeaveCar,
                           bool forceGetOut)
    : m_pTargetVehicle(vehicle),
      m_iTargetDoor(targetDoor),
      m_iDelayTime(delayTime),
      m_bSensibleLeaveCar(sensibleLeaveCar),
      m_bForceGetOut(forceGetOut),
      m_bDie(false),
      m_pTaskUtilityLineUpPedWithCar(nullptr),
      m_nDoorFlagsSet(0),
      m_nNumGettingInSet(0),
      m_dieAnim(15),
      // 4.0f: r8 device A/B ctor diff @0x43 (orig byte
      // 0x40, rev 0x3F for 1.0f; bits 0x40800000).
      m_fDieAnimBlendDelta(4.0f),
      m_fDieAnimSpeed(1.0f),
      m_bIsInAir(0) {
    if (m_pTargetVehicle)
        ExtRegisterReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
}

Self::~CTaskComplexLeaveCar() {
    if (m_pTargetVehicle) {
        ExtClearGettingOutFlags(m_pTargetVehicle, m_nDoorFlagsSet);
        uint8& num = At<uint8>(m_pTargetVehicle, 0x5E9);
        num = static_cast<uint8>(num - m_nNumGettingInSet);
        ExtCleanUpOldReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
    }
    if (m_pTaskUtilityLineUpPedWithCar) {
        ExtLineUpDtor(m_pTaskUtilityLineUpPedWithCar);
        ::operator delete(m_pTaskUtilityLineUpPedWithCar);
    }
}

CTask* Self::Clone() const {
    Self* task = new Self(m_pTargetVehicle, m_iTargetDoor,
                          m_iDelayTime, m_bSensibleLeaveCar,
                          m_bForceGetOut);
    // Halfword copy in the original: bool bytes > 1 survive.
    At<uint16>(task, 0x28) = At<uint16>(this, 0x28);
    return task;
}

int32 Self::GetTaskType() const { return 704; }

void Self::ComputeTargetDoor(CPed* ped) {
    if (m_iTargetDoor == 0)
        m_iTargetDoor =
            ExtComputeTargetDoorToExit(m_pTargetVehicle, ped);
}

void Self::CreateTaskUtilityLineUpPedWithCar(CPed*) {
    void* utility = ::operator new(0x1C);
    const float zero[3] = {0.0f, 0.0f, 0.0f};
    ExtLineUpCtor(utility, zero, 0, 0, m_iTargetDoor);
    m_pTaskUtilityLineUpPedWithCar =
        static_cast<CTaskUtilityLineUpPedWithCar*>(utility);
}

void Self::PreparePedForVehicleExit(CPed* ped) {
    ExtSetPedState(ped, 0);
}

void Self::PrepareVehicleForPedExit(CPed* ped) {
    const int32 flag =
        ExtComputeDoorFlag(m_pTargetVehicle, m_iTargetDoor, true);
    m_nDoorFlagsSet = static_cast<uint8>(flag);
    ExtSetGettingOutFlags(m_pTargetVehicle, m_nDoorFlagsSet);
    m_nNumGettingInSet = 1;
    uint8& num = At<uint8>(m_pTargetVehicle, 0x5E9);
    num = static_cast<uint8>(num + 1);
    void* driver = At<void*>(m_pTargetVehicle, 0x5A0);
    if (driver && !ExtIsPlayer(driver) && driver == ped &&
        m_bSensibleLeaveCar) {
        At<uint8>(m_pTargetVehicle, 0x500) = 0;
        At<uint8>(m_pTargetVehicle, 0x4EA) = 0;
    }
    if (ExtIsPlayer(ped) &&
        At<void*>(m_pTargetVehicle, 0x5A0) == ped) {
        uint8& byte = At<uint8>(m_pTargetVehicle, 0x5A);
        byte = static_cast<uint8>((byte & 0x7) | 0x48);
    }
}

CTask* Self::CreateSubTask(int32 type, CPed* ped) {
    void* task = nullptr;
    switch (type) {
    case 202: { // CTaskSimplePause, inline ctor (TERAMATI)
        task = ExtTaskNew(0x20);
        ExtTaskSimpleCtor(task);
        SetVTable(task, vtPause);
        At<void*>(task, 0x10) = nullptr;
        At<uint16>(task, 0x18) = 0;
        At<int32>(task, 0x1C) = -1;
        break;
    }
    case 206:
        return MakeGetUp();
    case 212:
        return MakeDie(this);
    case 716: { // CTaskComplexLeaveBoat, inline ctor
        task = ExtTaskNew(0x28);
        ExtTaskComplexCtor(task);
        SetVTable(task, vtLeaveBoat);
        At<void*>(task, 0x18) = m_pTargetVehicle;
        At<int32>(task, 0x20) = 0;
        if (m_pTargetVehicle)
            ExtRegisterReference(
                m_pTargetVehicle,
                reinterpret_cast<void**>(
                    static_cast<uint8*>(task) + 0x18));
        break;
    }
    case 719: { // CTaskSimpleCarDriveTimed, inline ctor chain:
                // CarDrive fields first, then the Timed
                // vtable/delay. Several fields stay
                // uninitialised (quirk, TERAMATI).
        task = ExtTaskNew(0x88);
        ExtTaskSimpleCtor(task);
        SetVTable(task, vtCarDrive);
        At<void*>(task, 0x10) = m_pTargetVehicle;
        At<uint64>(task, 0x20) = 0;
        At<uint64>(task, 0x28) = 0;
        At<uint16>(task, 0x30) = 0;
        At<void*>(task, 0x18) = nullptr;
        uint8& flags = At<uint8>(task, 0x70);
        flags = static_cast<uint8>((flags & ~0x3C) | 0x8);
        std::memset(static_cast<uint8*>(task) + 0x66, 0, 8);
        At<uint64>(task, 0x60) = 0;
        if (m_pTargetVehicle)
            ExtRegisterReference(
                m_pTargetVehicle,
                reinterpret_cast<void**>(
                    static_cast<uint8*>(task) + 0x10));
        At<int32>(task, 0x58) = 0;
        At<uint64>(task, 0x50) = 0;
        flags = static_cast<uint8>(flags & ~0x3);
        At<int32>(task, 0x74) = m_iDelayTime;
        At<uint16>(task, 0x80) = 0;
        At<int32>(task, 0x34) = -1;
        SetVTable(task, vtCarDriveTimed);
        At<uint64>(task, 0x78) = 0;
        break;
    }
    case 806:
        return MakeCloseDoor(this);
    case 809: {
        int32 arg;
        if (m_bDie)
            arg = 2;
        else if (!m_bSensibleLeaveCar)
            arg = 2;
        else
            arg = ExtIsPlayer(ped) ? 0 : 1;
        task = ExtTaskNew(0x20);
        ExtWaitToSlowDownCtor(task, m_pTargetVehicle, arg);
        break;
    }
    case 810:
        task = ExtTaskNew(0x20);
        ExtWaitForDoorCtor(task, m_pTargetVehicle, m_iTargetDoor,
                           0);
        break;
    case 813:
        task = ExtTaskNew(0x40);
        ExtGetOutCtor(task, m_pTargetVehicle, m_iTargetDoor,
                      m_pTaskUtilityLineUpPedWithCar);
        break;
    case 814:
        task = ExtTaskNew(0x40);
        ExtJumpOutCtor(task, m_pTargetVehicle, m_iTargetDoor,
                       m_pTaskUtilityLineUpPedWithCar);
        break;
    case 815:
        task = ExtTaskNew(0x20);
        ExtForcePedOutCtor(task, m_pTargetVehicle, m_iTargetDoor);
        break;
    case 816:
        return MakeSetPedOut(this);
    case 823:
        task = ExtTaskNew(0x30);
        ExtSlowBeDraggedOutCtor(task, m_pTargetVehicle,
                                m_iTargetDoor, true);
        break;
    default:
        return nullptr;
    }
    return static_cast<CTask*>(task);
}

bool Self::MakeAbortable(CPed* ped, int32 priority,
                         const CEvent* event) {
    if (!m_pTargetVehicle)
        return true;
    if (priority == 2) {
        // Result ignored (TERAMATI).
        m_pSubTask->MakeAbortable(ped, 2, event);
        if (At<uint8>(ped, 0x585) & 0x1) {
            ComputeTargetDoor(ped);
            alignas(8) char closeDoor[0x38];
            ExtCloseDoorCtor(closeDoor, m_pTargetVehicle,
                             m_iTargetDoor,
                             m_pTaskUtilityLineUpPedWithCar);
            ExtCloseDoorMakeAbortable(closeDoor, ped, 2, event);
            alignas(8) char setPedOut[0x28];
            ExtSetPedOutCtor(setPedOut, m_pTargetVehicle,
                             m_iTargetDoor, m_bSensibleLeaveCar);
            ExtSetPedOutProcessPed(setPedOut, ped);
            ExtSetPedOutDtor(setPedOut);
            ExtCloseDoorDtor(closeDoor);
        }
        ClearExitFlags(this);
        return true;
    }
    if (priority != 1)
        return false;
    // Priority 1: the subtask type is re-read at every stage
    // (TERAMATI); several stages abort the subtask and clear
    // the exit flags.
    const int32 type1 = m_pSubTask->GetTaskType();
    const int32 type2 = m_pSubTask->GetTaskType();
    bool abortSub = false;
    if (type1 == 212) {
        if (type2 == 719)
            return false;
        abortSub = true;
    } else if (event && type2 == 809 &&
               CallSlot<int32>(event, 2) == 9 &&
               At<uint8>(event, 0x48) != 0 &&
               At<uint8>(event, 0xD) != 0) {
        abortSub = true;
    } else {
        const int32 type3 = m_pSubTask->GetTaskType();
        if (event && type3 == 206 &&
            CallSlot<int32>(event, 2) == 9 &&
            At<uint8>(event, 0x48) != 0 &&
            At<uint8>(event, 0xD) != 0) {
            abortSub = true;
        } else {
            const int32 type4 = m_pSubTask->GetTaskType();
            if (event && type4 == 814) {
                if (CallSlot<int32>(event, 2) != 33 &&
                    CallSlot<int32>(event, 2) != 66)
                    return false;
                if (CallSlot<int32>(event, 2) == 33)
                    m_bIsInAir = 1;
                if (!m_pSubTask->MakeAbortable(ped, 1, event))
                    return false;
                const int8 index = At<int8>(ped, 0x8DC);
                int32 record;
                std::memcpy(&record,
                            reinterpret_cast<uint8*>(ped) + 0x730 +
                                index * 0x20,
                            sizeof(record));
                bool blend8 = false;
                if (record == 46 &&
                    CallSlot<int32>(event, 2) == 33 &&
                    !CallSlot<bool>(m_pTargetVehicle, 56)) {
                    // 0x602ED4 path
                    if (At<int32>(m_pTargetVehicle, 0x738) == 4) {
                        const float x =
                            At<float>(m_pTargetVehicle, 0x68);
                        const float y =
                            At<float>(m_pTargetVehicle, 0x6C);
                        const float z =
                            At<float>(m_pTargetVehicle, 0x70);
                        const float speed = __builtin_sqrtf(
                            y * y + x * x + z * z);
                        if (speed > 0.2f)
                            blend8 = true;
                    }
                    if (!blend8) {
                        if (!ExtIsPlayer(ped))
                            return false;
                        void* matrix = At<void*>(ped, 0x18);
                        const void* pos =
                            matrix
                                ? static_cast<uint8*>(matrix) + 0x30
                                : reinterpret_cast<uint8*>(ped) + 0x8;
                        alignas(8) char colPoint[0x40];
                        void* entity = nullptr;
                        const bool hit = ExtProcessVerticalLine(
                            pos, -10.0f, colPoint, &entity, true,
                            false, false, false, true, false,
                            nullptr);
                        if (hit)
                            return false;
                        blend8 = true;
                    }
                } else {
                    if (CallSlot<int32>(event, 2) != 66)
                        return false;
                    if (At<float>(ped, 0x70) >= -0.3f)
                        return false;
                    ExtBlendAnimation(At<void*>(ped, 0x20), 0, 125,
                                      16.0f);
                    return false;
                }
                if (blend8)
                    ExtBlendAnimation(At<void*>(ped, 0x20), 0, 125,
                                      8.0f);
                return false;
            }
            if (!event)
                return false;
            if (m_pSubTask->GetTaskType() != 719)
                return false;
            return m_pSubTask->MakeAbortable(ped, 1, event);
        }
    }
    if (abortSub) {
        if (!m_pSubTask->MakeAbortable(ped, 1, event))
            return false;
        ClearExitFlags(this);
        return true;
    }
    return false;
}

CTask* Self::CreateNextSubTask(CPed* ped) {
    const int32 type = m_pSubTask->GetTaskType();
    switch (type) {
    case 206:
        if (!(At<uint8>(ped, 0x585) & 0x1))
            return nullptr;
        return MakeSetPedOut(this);
    case 716:
    case 816:
        if (!m_bDie)
            return nullptr;
        return MakeDie(this);
    case 719: {
        if (!(At<uint8>(ped, 0x585) & 0x1))
            return nullptr;
        void* pedVehicle = At<void*>(ped, 0x708);
        if (!ExtIsPassenger(pedVehicle, ped) &&
            !ExtIsDriver(pedVehicle, ped)) {
            uint64& flags = At<uint64>(ped, 0x584);
            flags &= ~uint64(0x100);
            return nullptr;
        }
        ComputeTargetDoor(ped);
        bool doorsFreeA = false, doorsFreeB = false;
        ExtCheckDoorsFreeOfPeds(m_pTargetVehicle, m_iTargetDoor,
                                doorsFreeA, doorsFreeB);
        if (!m_bForceGetOut && doorsFreeB)
            return CreateSubTask(810, ped);
        return CreateSubTask(
            (doorsFreeA && m_bForceGetOut) ? 809 : 1302, ped);
    }
    case 806:
        m_dieAnim = 15;
        return MakeSetPedOut(this);
    case 809: {
        if (!CallSlot<bool>(m_pTargetVehicle, 58, 0)) {
            PrepareVehicleForPedExit(ped);
            ExtSetPedState(ped, 0);
            void* task = ExtTaskNew(0x40);
            ExtJumpOutCtor(task, m_pTargetVehicle, m_iTargetDoor,
                           m_pTaskUtilityLineUpPedWithCar);
            return static_cast<CTask*>(task);
        }
        if (ExtIsRoomForPedToLeaveCar(m_pTargetVehicle,
                                      m_iTargetDoor, nullptr)) {
            PrepareVehicleForPedExit(ped);
            ExtSetPedState(ped, 0);
            if (m_bDie) {
                void* task = ExtTaskNew(0x30);
                ExtSlowBeDraggedOutCtor(task, m_pTargetVehicle,
                                        m_iTargetDoor, true);
                return static_cast<CTask*>(task);
            }
            CreateTaskUtilityLineUpPedWithCar(ped);
            void* task = ExtTaskNew(0x40);
            ExtGetOutCtor(task, m_pTargetVehicle, m_iTargetDoor,
                          m_pTaskUtilityLineUpPedWithCar);
            return static_cast<CTask*>(task);
        }
        // No room at the target door: try the opposite side.
        // Door switch and fallbacks TERAMATI; the chosen door
        // is only stored after the room check passes.
        int32 door;
        bool blocked;
        switch (m_iTargetDoor) {
        case 8:
            blocked = At<void*>(m_pTargetVehicle, 0x5A0) != nullptr ||
                      (At<uint8>(m_pTargetVehicle, 0x5EA) & 0x1);
            door = 10;
            break;
        case 9:
            blocked = At<void*>(m_pTargetVehicle, 0x5B0) != nullptr ||
                      (At<uint8>(m_pTargetVehicle, 0x5EA) & 0x2);
            door = 11;
            break;
        case 10:
            blocked = false;
            if (At<int32>(m_pTargetVehicle, 0x734) != 9 &&
                !(At<uint8>(At<void*>(m_pTargetVehicle, 0x4A8),
                            0xCD) &
                  0x2))
                blocked =
                    At<void*>(m_pTargetVehicle, 0x5A8) != nullptr ||
                    (At<uint8>(m_pTargetVehicle, 0x5EA) & 0x4);
            door = 8;
            break;
        case 11:
            blocked = false;
            if (At<int32>(m_pTargetVehicle, 0x734) != 9 &&
                !(At<uint8>(At<void*>(m_pTargetVehicle, 0x4A8),
                            0xCD) &
                  0x2))
                blocked =
                    At<void*>(m_pTargetVehicle, 0x5B8) != nullptr ||
                    (At<uint8>(m_pTargetVehicle, 0x5EA) & 0x8);
            door = 9;
            break;
        default:
            door = 0;
            blocked = false;
            break;
        }
        if (!blocked &&
            ExtIsRoomForPedToLeaveCar(m_pTargetVehicle, door,
                                      nullptr)) {
            void* handling = At<void*>(m_pTargetVehicle, 0x4A8);
            const bool doorPtrMissing =
                (At<uint8>(handling, 0xCD) & 0x80) &&
                At<int32>(m_pTargetVehicle, 0x734) == 0 &&
                At<void*>(m_pTargetVehicle,
                          0x800 + static_cast<std::size_t>(door) *
                                      8) == nullptr;
            if (!doorPtrMissing) {
                m_iTargetDoor = door;
                PrepareVehicleForPedExit(ped);
                ExtSetPedState(ped, 0);
                if (m_bDie)
                    return CreateSubTask(823, ped);
                CreateTaskUtilityLineUpPedWithCar(ped);
                return CreateSubTask(813, ped);
            }
        }
        PrepareVehicleForPedExit(ped);
        ExtSetPedState(ped, 0);
        CreateTaskUtilityLineUpPedWithCar(ped);
        return CreateSubTask(815, ped);
    }
    case 810:
        return CreateSubTask(809, ped);
    case 813: {
        At<int32>(m_pTaskUtilityLineUpPedWithCar, 0x14) = 2;
        const bool closeStatusPath =
            (m_bForceGetOut &&
             At<int32>(m_pTargetVehicle, 0x684) == 1) ||
            !ExtCarHasDoorToClose(m_pTargetVehicle, m_iTargetDoor);
        if (!closeStatusPath)
            return MakeCloseDoor(this);
        if (At<int32>(m_pTargetVehicle, 0x734) == 0 &&
            ExtCarHasDoorToClose(m_pTargetVehicle, m_iTargetDoor)) {
            void* damage =
                reinterpret_cast<uint8*>(m_pTargetVehicle) + 0x758;
            const int32 status =
                ExtGetDoorStatus(damage, m_iTargetDoor);
            if (status == 0 ||
                ExtGetDoorStatus(damage, m_iTargetDoor) == 2)
                ExtSetDoorStatus(
                    damage, m_iTargetDoor,
                    static_cast<uint32>(
                        ExtGetDoorStatus(damage, m_iTargetDoor) +
                        1));
        }
        return MakeSetPedOut(this);
    }
    case 814:
        if (m_bDie) {
            m_dieAnim = 15;
            m_fDieAnimBlendDelta = 1000.0f;
            m_fDieAnimSpeed = 0.5f;
            return MakeDie(this);
        }
        if (!m_pTargetVehicle)
            return nullptr;
        if (At<int32>(m_pTargetVehicle, 0x734) == 9)
            return nullptr;
        if (At<int32>(m_pTargetVehicle, 0x738) == 2)
            return nullptr;
        if (m_bIsInAir || (At<uint8>(ped, 0x58A) & 0x8))
            return MakeSetPedOut(this);
        ClearExitFlags(this);
        return MakeGetUp();
    case 815:
        return MakeSetPedOut(this);
    case 823:
        m_dieAnim = 36;
        m_fDieAnimBlendDelta = 1000.0f;
        m_fDieAnimSpeed = 0.5f;
        if (m_pTargetVehicle &&
            At<int32>(m_pTargetVehicle, 0x684) == 5)
            At<int32>(m_pTargetVehicle, 0x684) = 1;
        return MakeDie(this);
    default:
        return nullptr;
    }
}

CTask* Self::CreateFirstSubTask(CPed* ped) {
    const bool stateFlag =
        At<int32>(ped, 0x54C) == 63 ||
        (At<uint64>(ped, 0x58C) & (uint64(1) << 6)) != 0;
    if ((stateFlag && ExtIsPlayer(ped)) ||
        !(At<uint64>(ped, 0x584) & (uint64(1) << 8)))
        return CreateSubTask(202, ped);
    if (At<void*>(m_pTargetVehicle, 0x5A0) == ped) {
        void* group = ExtGetPedsGroup(ped);
        if (group &&
            ExtIsLeader(static_cast<uint8*>(group) + 0x10, ped)) {
            void* event = ExtEventNew(0x18);
            ExtEventEditableResponseCtor(event);
            SetVTable(event, vtLeaderExited);
            // Stack CEventGroupEvent; exact size BELUM
            // TERBUKTI, 0x20 covers vtable + two pointers.
            alignas(8) char groupEvent[0x20];
            ExtEventGroupEventCtor(groupEvent, ped, event);
            ExtAddEvent(static_cast<uint8*>(group) + 0x60,
                        groupEvent);
            ExtEventGroupEventDtor(groupEvent);
        }
    }
    if (ExtIsPlayer(ped)) {
        void* vehicle = At<void*>(ped, 0x708);
        if (vehicle)
            ExtPlayerAboutToExit(static_cast<uint8*>(vehicle) +
                                 0x198);
    } else {
        ExtSetRadioStation(ped);
    }
    const int32 type =
        At<int32>(m_pTargetVehicle, 0x734) == 5 ? 716 : 719;
    return CreateSubTask(type, ped);
}

CTask* Self::ControlSubTask(CPed* ped) {
    if (!m_pTargetVehicle)
        return nullptr;
    if (!(At<uint8>(ped, 0x585) & 0x1) &&
        m_pSubTask->GetTaskType() != 816 &&
        m_pSubTask->GetTaskType() != 814 &&
        m_pSubTask->GetTaskType() != 206 &&
        m_pSubTask->GetTaskType() != 212)
        return MakeSetPedOut(this);
    if (!m_bSensibleLeaveCar && m_pSubTask->GetTaskType() == 809)
        m_pSubTask->MakeAbortable(ped, 0, nullptr);
    return m_pSubTask;
}

void Self::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 704) {
        ExtClassSerializeError(704, GetTaskType());
        return;
    }
    // Called even when the vehicle is null (quirk).
    SaveValue<int32>(ExtGetVehicleRef(m_pTargetVehicle));
    SaveValue<int32>(m_iTargetDoor);
    SaveValue<int32>(m_iDelayTime);
    SaveByte(&m_bSensibleLeaveCar);
    SaveByte(&m_bForceGetOut);
}

CTask* Self::CreateTask() {
    const int32 vehicleRef = LoadValue<int32>();
    void* vehicle =
        vehicleRef == -1 ? nullptr : ExtGetVehicle(vehicleRef);
    // Swapped vs Serialize (quirk, TERAMATI): delay is loaded
    // before door, force before sensible.
    const int32 delayTime = LoadValue<int32>();
    const int32 targetDoor = LoadValue<int32>();
    const uint8 forceGetOut = LoadValue<uint8>();
    const uint8 sensibleLeaveCar = LoadValue<uint8>();
    return new Self(static_cast<CVehicle*>(vehicle), targetDoor,
                    delayTime, sensibleLeaveCar != 0,
                    forceGetOut != 0);
}
