// CTaskSimpleCarDrive — see TaskSimpleCarDrive.h. Bodies
// reimplemented from the arm64 disassembly at 0x6049F4..0x6065CC,
// 0x608750 (dtor) and 0x60BA00..0x60BB98 (Clone/GetTaskType/
// Serialize) of the locked target build. Reversed, NOT verified
// on device.
//
// Raw-offset field map for the forward-declared classes
// (TERAMATI from the accesses below; names INFERENSI where the
// owning class is not reversed yet):
//   CPed: +0x08 simple-transform position, +0x18 matrix*
//     (pos +0x30), +0x20 clump, +0x30 scan code (uint16),
//     +0x538 ped intelligence* (task manager +0x08, event
//     group +0xC8), +0x548 byte (1/2 tested), +0x584/+0x58C
//     flag words (uint64; bit 8 of +0x584 = in vehicle,
//     bit 54 of +0x58C and bit 46 of +0x584 set here),
//     +0x585 byte (bit 0 = in vehicle), +0x5A8 head node*
//     (-> +0x10 quat), +0x5C0/+0x5C8 arm nodes* (-> +0x10
//     quat), +0x708 vehicle*, +0x720 int32 (6 tested),
//     +0x7B0/+0x7BC int32s (drive-by gate).
//   CVehicle: +0x32 model index, +0x68 velocity x/y,
//     +0x4A8 handling* (anim group byte +0xDE), +0x4EA byte
//     (vehicle kind ranges in TriggerIK), +0x550 entity*,
//     +0x569 byte (bit 3), +0x5A0 driver, +0x5A8/+0x5B0/
//     +0x5B8 passengers, +0x5EA/+0x5EB bytes (bit 0),
//     +0x734/+0x738 int32s (base/sub type), +0x758 damage
//     manager, +0x7D0 door. Vtable slots: 29 door-anim
//     (ped, 10, group, anim, time), 34 door query (door),
//     47 (ped, radioRetune), 48 ride anim data* (group at
//     +0x00) — names BELUM TERBUKTI.
//   CAnimBlendAssociation: +0x34 blend delta, +0x38 current
//     time, +0x44 anim id (int16).
//   CTaskUtilityLineUpPedWithCar: +0x14/+0x18 ints copied by
//     the ctor. Other tasks' +0x20 utility / +0x34 bop start /
//     +0x3C bop phase are read raw (same class layout).

#include "TaskSimpleCarDrive.h"

#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <new>

namespace {

// --- raw-offset accessors --------------------------------------
template <typename T>
T& At(void* p, int32 offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(p) + offset);
}
template <typename T>
const T& At(const void* p, int32 offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(p) + offset);
}

const CVector& EntityPos(const void* entity) {
    const void* matrix = At<void* const>(entity, 0x18);
    return matrix ? At<CVector>(matrix, 0x30)
                  : At<CVector>(entity, 0x8);
}

using AnimCallback = void (*)(CAnimBlendAssociation*, void*);

// --- externals (asm labels, original mangled names) ------------
extern "C" {
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void ExtUtilityCtor(void* self, const CVector& pos, int32 a,
                    int32 b, int32 c)
    asm("_ZN28CTaskUtilityLineUpPedWithCarC1ERK7CVectoriii");
void ExtUtilityDtor(void* self)
    asm("_ZN28CTaskUtilityLineUpPedWithCarD1Ev");
void ExtUtilityProcessPed(void* self, void* ped, void* vehicle,
                          void* anim)
    asm("_ZN28CTaskUtilityLineUpPedWithCar10ProcessPedEP4CPedP8CVehicleP21CAnimBlendAssociation");
void* ExtFindPlayerPed(int32 id) asm("_Z13FindPlayerPedi");
bool ExtIsLooking(void* man, void* ped)
    asm("_ZN16IKChainManager_c9IsLookingEP4CPed");
void ExtLookAt(void* man, const char* name, void* ped,
               void* entity, int32 a, int32 b, void* pos,
               uint8 c, float d, int32 e, int32 f, uint8 g)
    asm("_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3dhfiih");
void ExtAbortLookAt(void* man, void* ped, int32 time)
    asm("_ZN16IKChainManager_c11AbortLookAtEP4CPedi");
int32 ExtComputeTargetDoorToExit(const void* vehicle,
                                 const void* ped)
    asm("_ZN13CCarEnterExit23ComputeTargetDoorToExitERK8CVehicleRK4CPed");
bool ExtCarHasDoorToClose(const void* vehicle, int32 door)
    asm("_ZN13CCarEnterExit17CarHasDoorToCloseERK8CVehiclei");
void ExtSetPedOutCtor(void* self, void* vehicle, int32 door,
                      bool a)
    asm("_ZN23CTaskSimpleCarSetPedOutC1EP8CVehicleib");
void ExtSetPedOutProcessPed(void* self, void* ped)
    asm("_ZN23CTaskSimpleCarSetPedOut10ProcessPedEP4CPed");
void ExtSetPedOutDtor(void* self)
    asm("_ZN23CTaskSimpleCarSetPedOutD1Ev");
int32 ExtHasRadioRetuneJustStarted(void* engine)
    asm("_ZN12CAudioEngine25HasRadioRetuneJustStartedEv");
void* ExtGetPedsGroup(const void* ped)
    asm("_ZN10CPedGroups12GetPedsGroupEPK4CPed");
bool ExtIsLeader(const void* membership, const void* ped)
    asm("_ZNK19CPedGroupMembership8IsLeaderEPK4CPed");
bool ExtIsCarUpsideDown(void* check, const void* vehicle)
    asm("_ZN19CUpsideDownCarCheck15IsCarUpsideDownEPK8CVehicle");
void ExtSay(void* ped, uint16 id, uint32 a, float b, uint8 c,
            uint8 d, uint8 e)
    asm("_ZN4CPed3SayEtjfhhh");
bool ExtIsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");
void* ExtGetHeldEntity(void* ped)
    asm("_ZN4CPed29GetEntityThatThisPedIsHoldingEv");
void ExtSetPedPositionInCar(void* ped)
    asm("_ZN4CPed19SetPedPositionInCarEv");
bool ExtIsLawEnforcementVehicle(const void* vehicle)
    asm("_ZNK8CVehicle23IsLawEnforcementVehicleEv");
bool ExtCanPedLeanOut(const void* vehicle, void* ped)
    asm("_ZNK8CVehicle13CanPedLeanOutEP4CPed");
bool ExtIsPassenger(const void* vehicle, const void* ped)
    asm("_ZNK8CVehicle11IsPassengerEPK4CPed");
void ExtSetGettingOutFlags(void* vehicle, uint8 flags)
    asm("_ZN8CVehicle18SetGettingOutFlagsEh");
void ExtClearGettingOutFlags(void* vehicle, uint8 flags)
    asm("_ZN8CVehicle20ClearGettingOutFlagsEh");
void ExtSetWindowOpenFlag(void* vehicle, uint8 door)
    asm("_ZN8CVehicle17SetWindowOpenFlagEh");
void ExtClearWindowOpenFlag(void* vehicle, uint8 door)
    asm("_ZN8CVehicle19ClearWindowOpenFlagEh");
void* ExtGetPadFromPlayer(void* ped)
    asm("_ZN10CPlayerPed16GetPadFromPlayerEv");
int32 ExtPadGetAccelerate(void* pad)
    asm("_ZN4CPad13GetAccelerateEv");
int32 ExtPadGetSteeringLeftRight(void* pad)
    asm("_ZN4CPad20GetSteeringLeftRightEv");
int32 ExtPadGetBrake(void* pad) asm("_ZN4CPad8GetBrakeEv");
void ExtGangDriveByCtor(void* self, void* entity,
                        const CVector* pos, float range,
                        int8 a, int8 b, bool c)
    asm("_ZN22CTaskSimpleGangDriveByC1EP7CEntityPK7CVectorfaab");
bool ExtDoorIsClosed(const void* door)
    asm("_ZNK5CDoor8IsClosedEv");
int32 ExtGetDoorStatusEnum(const void* damage, int32 door)
    asm("_ZNK14CDamageManager13GetDoorStatusE6eDoors");
int32 ExtGetDoorStatusInt(const void* damage, int32 door)
    asm("_ZNK14CDamageManager13GetDoorStatusEi");
void* ExtGetAssociation(void* clump, uint32 animId)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
int32 ExtAnimGroupGetGroup(void* group, int32 animId)
    asm("_ZN17CVehicleAnimGroup8GetGroupEi");
void* ExtBlendAnimation(void* clump, int32 group, int32 anim,
                        float delta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf");
void* ExtAddAnimation(void* clump, int32 group, int32 anim)
    asm("_ZN12CAnimManager12AddAnimationEP7RpClump12AssocGroupId11AnimationId");
void ExtSetFinishCallback(void* anim, AnimCallback cb, void* data)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallbackEPFvPS_PvES1_");
void ExtDefaultAnimCB(CAnimBlendAssociation* anim, void* data)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv");
bool ExtIsCoopGameGoingOn()
    asm("_ZN10CGameLogic17IsCoopGameGoingOnEv");
void* ExtFindActiveTaskByType(const void* taskManager, int32 type)
    asm("_ZNK12CTaskManager20FindActiveTaskByTypeEi");
void* ExtFindTaskByType(const void* taskManager, int32 a,
                        int32 type)
    asm("_ZNK12CTaskManager14FindTaskByTypeEii");
void ExtHoldEntityPlayAnim(void* task, int32 anim, int32 group)
    asm("_ZN21CTaskSimpleHoldEntity8PlayAnimE11AnimationId12AssocGroupId");
void ExtEventCarUpsideDownCtor(void* self, void* vehicle)
    asm("_ZN19CEventCarUpsideDownC1EP8CVehicle");
void ExtEventCarUpsideDownDtor(void* self)
    asm("_ZN19CEventCarUpsideDownD1Ev");
void ExtEventCopCarBeingStolenCtor(void* self, void* ped,
                                   void* vehicle)
    asm("_ZN23CEventCopCarBeingStolenC1EP4CPedP8CVehicle");
void ExtEventCopCarBeingStolenDtor(void* self)
    asm("_ZN23CEventCopCarBeingStolenD1Ev");
void ExtEventScriptCommandCtor(void* self, int32 a, void* task,
                               bool b)
    asm("_ZN19CEventScriptCommandC1EiP5CTaskb");
void ExtEventScriptCommandDtor(void* self)
    asm("_ZN19CEventScriptCommandD1Ev");
void ExtEventGroupAdd(void* group, void* event, bool a)
    asm("_ZN11CEventGroup3AddER6CEventb");
void* ExtGetEventGlobalGroup() asm("_Z19GetEventGlobalGroupv");
void ExtSequenceCtor(void* self)
    asm("_ZN20CTaskComplexSequenceC1Ev");
void ExtSequenceAddTask(void* self, void* task)
    asm("_ZN20CTaskComplexSequence7AddTaskEP5CTask");
void ExtTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void ExtRtQuatRotate(void* quat, const float* axis, float angle,
                     int32 combine)
    asm("_Z12RtQuatRotateP6RtQuatPK5RwV3df15RwOpCombineType");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
int32 ExtGetPoolVehicleRef(void* vehicle)
    asm("_Z18GettPoolVehicleRefP8CVehicle");

extern char ikChainMan[] asm("g_ikChainMan");
extern char audioEngine[] asm("AudioEngine");
extern char upsideDownCars[]
    asm("_ZN11CTheScripts14UpsideDownCarsE");
extern char theCamera[] asm("TheCamera");
extern uint8 cheatActive[] asm("_ZN6CCheat15m_aCheatsActiveE");
extern char vehicleAnimGroups[]
    asm("_ZN21CVehicleAnimGroupData19m_vehicleAnimGroupsE");
extern int32 testAnimList[] asm("aTestAnimList");
extern uint16 modelGangSmoke asm("MI_GANG_SMOKE");
extern float weatherRain asm("_ZN8CWeather4RainE");
extern void** modelInfoPtrs
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
extern uint8 useDataFence asm("UseDataFence");
extern int32 timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern float timerTimeStep asm("_ZN6CTimer12ms_fTimeStepE");
extern int32 timerFrameCounter asm("_ZN6CTimer14m_FrameCounterE");
// Weak: resolved from the original binary at integration; host
// tests link with these null instead of stubbing vtables.
extern char vtLeaveCar[] asm("_ZTV20CTaskComplexLeaveCar")
    __attribute__((weak));
extern char vtCarDriveWander[]
    asm("_ZTV26CTaskComplexCarDriveWander")
    __attribute__((weak));
} // extern "C"

// --- small helpers ---------------------------------------------
// (rand() & 0xFFFF) / 65536 * scale, truncated (TERAMATI at
// every call site; scale is 100, 60 or 1000).
int32 RandScaled(float scale) {
    return static_cast<int32>(
        (std::rand() & 0xFFFF) * 1.52587890625e-05f * scale);
}

void TimerStart(CTaskTimer& timer, int32 duration) {
    timer.m_iStartTime = timerMs;
    timer.m_iDuration = duration;
    timer.m_bIsActive = 1;
}
bool TimerOutOfTime(CTaskTimer& timer) {
    if (!timer.m_bIsActive)
        return true;
    if (timer.m_bIsStopped) {
        timer.m_bIsStopped = 0;
        timer.m_iStartTime = timerMs;
    }
    return static_cast<uint32>(timer.m_iStartTime +
                               timer.m_iDuration) <=
           static_cast<uint32>(timerMs);
}

void Say(void* ped, uint16 id) {
    ExtSay(ped, id, 0, 1.0f, 0, 0, 0);
}

void* PedEventGroup(void* ped) {
    return static_cast<char*>(At<void*>(ped, 0x538)) + 0xC8;
}
void* PedTaskManager(void* ped) {
    return static_cast<char*>(At<void*>(ped, 0x538)) + 0x8;
}

// CEventScriptCommand(3, task, false) into the ped's event
// group (TERAMATI at all three call sites).
void AddScriptCommandTask(void* ped, void* task) {
    alignas(8) char event[0x40];
    ExtEventScriptCommandCtor(event, 3, task, false);
    ExtEventGroupAdd(PedEventGroup(ped), event, false);
    ExtEventScriptCommandDtor(event);
}

void AddGangDriveBy(void* ped, bool flag) {
    void* task = CTask::operator new(0x60);
    ExtGangDriveByCtor(task, nullptr, nullptr, 100.0f, 100, 8,
                       flag);
    AddScriptCommandTask(ped, task);
}

// Anim group id for an anim on a vehicle: entry stride 0x94
// indexed by the handling byte at +0xDE (TERAMATI).
int32 VehicleAnimGroup(const void* vehicle, int32 animId) {
    const void* handling = At<void* const>(vehicle, 0x4A8);
    const uint8 index = At<uint8>(handling, 0xDE);
    return ExtAnimGroupGetGroup(vehicleAnimGroups + index * 0x94,
                                animId);
}

template <typename Ret, typename... Args>
Ret VCall(const void* obj, std::size_t slot, Args... args) {
    using Fn = Ret (*)(const void*, Args...);
    void* const* vtable = At<void* const*>(obj, 0);
    return reinterpret_cast<Fn>(vtable[slot])(obj, args...);
}
// Vehicle vtable slot 29: door anim (name BELUM TERBUKTI).
void VehicleSlot29(void* vehicle, void* ped, int32 group,
                   float time) {
    VCall<void>(vehicle, 29, ped, 10, group, 0x182, time);
}

template <typename T>
void SaveValue(T value) {
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(T));
    *static_cast<T*>(buf) = value;
    ExtSaveData(buf, static_cast<int32>(sizeof(T)));
    std::free(buf);
}

} // namespace

CTaskSimpleCarDrive::CTaskSimpleCarDrive(
    CVehicle* vehicle, CTaskUtilityLineUpPedWithCar* utility,
    bool driveAnyCar)
    : m_pTargetVehicle(vehicle),
      m_pAnimCloseDoor(nullptr),
      m_pUtility(nullptr) {
    m_passengerTimer.m_iStartTime = 0;
    m_passengerTimer.m_iDuration = 0;
    m_passengerTimer.m_bIsActive = 0;
    m_passengerTimer.m_bIsStopped = 0;
    m_nUpsideDownCounter = 0;
    m_broadcastStolenCarTimer.m_iStartTime = 0;
    m_broadcastStolenCarTimer.m_iDuration = 0;
    m_broadcastStolenCarTimer.m_bIsActive = 0;
    m_broadcastStolenCarTimer.m_bIsStopped = 0;
    // Bits 6-7 keep whatever the allocation held (quirk).
    m_bDriveAnyCar = driveAnyCar;
    m_bFirstTime = 1;
    m_bAddedPassengerAnim = 0;
    m_bSetGettingInFlag = 0;
    if (m_pTargetVehicle)
        ExtRegisterReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
    if (utility) {
        void* mem = ::operator new(0x1C);
        const CVector zero(0.0f, 0.0f, 0.0f);
        ExtUtilityCtor(mem, zero, 0, At<int32>(utility, 0x14),
                       At<int32>(utility, 0x18));
        m_pUtility =
            static_cast<CTaskUtilityLineUpPedWithCar*>(mem);
    }
    m_isHeadBopActive = 0;
    m_isArmBopActive = 0;
    m_headBopBlend = 0.0f;
    m_bopStartTime = -1;
    m_currHeadBop = 0.0f;
    m_headBopDepth = 0.0f;
}

CTaskSimpleCarDrive::~CTaskSimpleCarDrive() {
    if (m_pTargetVehicle)
        ExtCleanUpOldReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
    if (m_pUtility) {
        ExtUtilityDtor(m_pUtility);
        ::operator delete(m_pUtility);
        m_pUtility = nullptr;
    }
    if (m_bSetGettingInFlag) {
        // No null check on the anim (quirk, TERAMATI).
        ExtSetFinishCallback(m_pAnimCloseDoor, ExtDefaultAnimCB,
                             nullptr);
        if (m_pTargetVehicle)
            ExtClearGettingOutFlags(m_pTargetVehicle, 1);
    }
}

CTask* CTaskSimpleCarDrive::Clone() const {
    void* mem = CTask::operator new(0x78);
    const uint8 preFlags = At<uint8>(mem, 0x70);
    CTaskSimpleCarDrive* clone = ::new (mem) CTaskSimpleCarDrive(
        m_pTargetVehicle, nullptr, false);
    if (m_pTargetVehicle) {
        clone->m_bDriveAnyCar = m_bDriveAnyCar;
    } else {
        // The original never reloads the flags byte on this
        // path, so it ends as garbage & 0xF8 | drive bit and
        // even m_bFirstTime is lost (quirk, TERAMATI).
        At<uint8>(clone, 0x70) =
            static_cast<uint8>((preFlags & 0xF8) |
                               (At<uint8>(this, 0x70) & 0x4));
    }
    return clone;
}

int32 CTaskSimpleCarDrive::GetTaskType() const {
    return 0x2C5;
}

void CTaskSimpleCarDrive::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 0x2C5) {
        ExtClassSerializeError(0x2C5, GetTaskType());
        return;
    }
    SaveValue<int32>(ExtGetPoolVehicleRef(m_pTargetVehicle));
}

void CTaskSimpleCarDrive::TriggerIK(CPed* ped) {
    if (!m_pTargetVehicle)
        return;
    const uint8 kind = At<uint8>(m_pTargetVehicle, 0x4EA);
    void* entity;
    int32 bone;
    if (static_cast<uint32>(kind - 2) <= 5) {
        if (ExtIsLooking(ikChainMan, ped))
            return;
        if (RandScaled(100.0f) > 4)
            return;
        entity = ExtFindPlayerPed(0);
        bone = 5;
    } else if (static_cast<uint32>(kind - 15) <= 2) {
        if (ExtIsLooking(ikChainMan, ped))
            return;
        if (RandScaled(100.0f) > 4)
            return;
        entity = At<void*>(m_pTargetVehicle, 0x550);
        if (!entity)
            return;
        if ((At<uint8>(entity, 0x5A) & 7) != 2)
            return;
        void* occupant = At<void*>(entity, 0x5A0);
        if (occupant) {
            entity = occupant;
            bone = 5;
        } else {
            bone = -1;
        }
    } else {
        return;
    }
    ExtLookAt(ikChainMan, "DriveCar", ped, entity, 3000, bone,
              nullptr, 0, 0.25f, 500, 3, 0);
}

void CTaskSimpleCarDrive::AbortIK(CPed* ped) {
    if (ExtIsLooking(ikChainMan, ped))
        ExtAbortLookAt(ikChainMan, ped, 250);
}

bool CTaskSimpleCarDrive::MakeAbortable(CPed* ped, int32 priority,
                                        const CEvent* event) {
    if (priority != 2) {
        const bool abortable = !m_bSetGettingInFlag;
        m_bFirstTime = 1;
        return abortable;
    }
    if ((At<uint8>(ped, 0x585) & 1) && At<void*>(ped, 0x708)) {
        void* pedVehicle = At<void*>(ped, 0x708);
        alignas(8) char task[0x28];
        ExtSetPedOutCtor(
            task, m_pTargetVehicle,
            ExtComputeTargetDoorToExit(pedVehicle, ped), false);
        if (event && At<int32>(pedVehicle, 0x734) == 9)
            At<uint8>(task, 0x1E) = 1;
        ExtSetPedOutProcessPed(task, ped);
        ExtSetPedOutDtor(task);
    }
    AbortIK(ped);
    return true;
}

bool CTaskSimpleCarDrive::ProcessPed(CPed* ped) {
    int32 retune = ExtHasRadioRetuneJustStarted(audioEngine);
    if (m_bDriveAnyCar && (At<uint8>(ped, 0x585) & 1) &&
        At<void*>(ped, 0x708) &&
        At<void*>(ped, 0x708) != m_pTargetVehicle) {
        if (m_pTargetVehicle)
            ExtCleanUpOldReference(
                m_pTargetVehicle,
                reinterpret_cast<void**>(&m_pTargetVehicle));
        m_pTargetVehicle =
            static_cast<CVehicle*>(At<void*>(ped, 0x708));
        if (m_pTargetVehicle)
            ExtRegisterReference(
                m_pTargetVehicle,
                reinterpret_cast<void**>(&m_pTargetVehicle));
    }
    if (!m_pTargetVehicle ||
        !(At<uint64>(ped, 0x584) & 0x100)) {
        At<uint64>(ped, 0x584) &= ~uint64(0x100);
        AbortIK(ped);
        return true;
    }
    void* group = ExtGetPedsGroup(ped);
    if (ExtIsCarUpsideDown(upsideDownCars, m_pTargetVehicle)) {
        void* player = ExtFindPlayerPed(-1);
        if (player != ped && (At<uint8>(player, 0x585) & 1) &&
            At<void*>(player, 0x708) == m_pTargetVehicle)
            Say(ped, 0x22);
        if (!group ||
            ExtIsLeader(static_cast<char*>(group) + 0x10, ped)) {
            m_nUpsideDownCounter += static_cast<uint32>(
                timerTimeStep / 50.0f * 1000.0f);
            if (m_nUpsideDownCounter >= 0x7D1) {
                alignas(8) char event[0x40];
                ExtEventCarUpsideDownCtor(event, m_pTargetVehicle);
                ExtEventGroupAdd(PedEventGroup(ped), event, false);
                ExtEventCarUpsideDownDtor(event);
            }
        }
    } else {
        m_nUpsideDownCounter = 0;
    }
    if (ExtIsPlayer(ped) &&
        ExtIsLawEnforcementVehicle(m_pTargetVehicle) &&
        TimerOutOfTime(m_broadcastStolenCarTimer)) {
        TimerStart(m_broadcastStolenCarTimer, 2000);
        alignas(8) char event[0x40];
        ExtEventCopCarBeingStolenCtor(event, ped,
                                      m_pTargetVehicle);
        ExtEventGroupAdd(ExtGetEventGlobalGroup(), event, false);
        ExtEventCopCarBeingStolenDtor(event);
    }
    if (At<int32>(m_pTargetVehicle, 0x734) == 9 ||
        At<int32>(m_pTargetVehicle, 0x738) == 2 ||
        At<uint16>(m_pTargetVehicle, 0x32) == 0x213)
        At<uint64>(ped, 0x58C) |= uint64(1) << 54;

    void* driver = At<void*>(m_pTargetVehicle, 0x5A0);
    if (ExtIsPlayer(ped) && driver == ped) {
        void* pad = ExtGetPadFromPlayer(ped);
        if (cheatActive[0x51] && At<int32>(ped, 0x7B0) &&
            At<int32>(ped, 0x7BC) >= 1 &&
            ExtCanPedLeanOut(m_pTargetVehicle, ped))
            AddGangDriveBy(ped, false);
        void* pedVehicle = At<void*>(ped, 0x708);
        const bool doorOpenKind =
            At<uint16>(pedVehicle, 0x32) == 0x23A ||
            (At<int32>(pedVehicle, 0x734) == 6 &&
             !ExtDoorIsClosed(static_cast<char*>(pedVehicle) +
                              0x7D0));
        if (!doorOpenKind) {
            if (At<int32>(pedVehicle, 0x734) == 0 &&
                ExtGetDoorStatusEnum(
                    static_cast<char*>(pedVehicle) + 0x758, 2) ==
                    1) {
                if (!VCall<bool>(pedVehicle, 34, 2)) {
                    void* anim = ExtGetAssociation(
                        At<void*>(ped, 0x20), 0x182);
                    const bool input =
                        (At<uint8>(pedVehicle, 0x5EB) & 1) ||
                        anim ||
                        (At<uint8>(pedVehicle, 0x5EA) & 1) ||
                        (pad &&
                         ((ExtPadGetAccelerate(pad) & 0xFFFF) ||
                          (ExtPadGetSteeringLeftRight(pad) &
                           0xFFFF) ||
                          (ExtPadGetBrake(pad) & 0xFFFF)));
                    if (input) {
                        if (anim)
                            VehicleSlot29(
                                pedVehicle, ped,
                                VehicleAnimGroup(
                                    m_pTargetVehicle,
                                    At<int16>(anim, 0x44)),
                                At<float>(anim, 0x38));
                        ProcessBopping(ped, 0);
                    } else {
                        ExtSetGettingOutFlags(pedVehicle, 1);
                        m_bSetGettingInFlag = 1;
                        m_pAnimCloseDoor =
                            static_cast<CAnimBlendAssociation*>(
                                ExtAddAnimation(
                                    At<void*>(ped, 0x20),
                                    VehicleAnimGroup(pedVehicle,
                                                     0x182),
                                    0x182));
                        ExtSetFinishCallback(
                            m_pAnimCloseDoor,
                            FinishAnimCloseDoorRollingCB, this);
                        return false;
                    }
                }
            } else {
                VCall<void>(m_pTargetVehicle, 47, ped, retune);
                ProcessBopping(ped, 1);
            }
        } else {
            const bool noInput =
                !pad ||
                (!(ExtPadGetAccelerate(pad) & 0xFFFF) &&
                 !(ExtPadGetSteeringLeftRight(pad) & 0xFFFF) &&
                 !(ExtPadGetBrake(pad) & 0xFFFF));
            if (noInput)
                VehicleSlot29(
                    pedVehicle, ped,
                    VehicleAnimGroup(m_pTargetVehicle, 0x182),
                    1.0f);
        }
    } else if (driver == ped) {
        VCall<void>(m_pTargetVehicle, 47, ped, retune);
        ProcessBopping(ped, 1);
    } else if (ExtIsPassenger(m_pTargetVehicle, ped)) {
        if (!m_bFirstTime && !m_bAddedPassengerAnim) {
            if (void* data = VCall<void*>(m_pTargetVehicle, 48)) {
                void* clump = At<void*>(ped, 0x20);
                data = VCall<void*>(m_pTargetVehicle, 48);
                ExtBlendAnimation(clump, At<int32>(data, 0), 0xCD,
                                  8.0f);
            }
            m_bAddedPassengerAnim = 1;
        }
        ProcessBopping(ped, 1);
        if (ExtIsPlayer(ped) && ExtIsCoopGameGoingOn() &&
            At<int32>(ped, 0x7B0) && At<int32>(ped, 0x7BC) >= 1 &&
            ExtCanPedLeanOut(m_pTargetVehicle, ped)) {
            const uint8 camIndex = At<uint8>(theCamera, 0x5F);
            const void* camEntry = theCamera + camIndex * 0x228;
            if (At<uint16>(camEntry, 0x186) == 0x31) {
                retune = At<void*>(m_pTargetVehicle, 0x5B0) != ped;
                AddGangDriveBy(ped, retune != 0);
            }
        }
    }

    if (void* held = ExtGetHeldEntity(ped)) {
        if (At<int16>(held, 0x32) ==
                static_cast<int16>(modelGangSmoke) &&
            !ExtIsLooking(ikChainMan, ped) &&
            RandScaled(60.0f) == 15) {
            if (void* task = ExtFindActiveTaskByType(
                    PedTaskManager(ped), 0x133)) {
                const int32 animId =
                    ExtIsPassenger(m_pTargetVehicle, ped) ? 0xAA
                                                          : 0xA9;
                ExtHoldEntityPlayAnim(task, animId, 0);
            }
        }
    }
    if (ExtGetAssociation(At<void*>(ped, 0x20), 0xA9)) {
        AbortIK(ped);
        StopBopping();
    } else {
        TriggerIK(ped);
    }

    if (At<uint8>(ped, 0x548) == 1 && !ExtGetPedsGroup(ped)) {
        if (!At<void*>(m_pTargetVehicle, 0x5A0) &&
            At<void*>(m_pTargetVehicle, 0x5A8) == ped) {
            if (!m_passengerTimer.m_bIsActive)
                TimerStart(m_passengerTimer, 4000);
            if (TimerOutOfTime(m_passengerTimer)) {
                void* sequence = CTask::operator new(0x70);
                ExtSequenceCtor(sequence);
                // CTaskComplexLeaveCar, inline-constructed
                // (TERAMATI field writes).
                void* leave = CTask::operator new(0x50);
                ExtTaskComplexCtor(leave);
                At<void*>(leave, 0) = vtLeaveCar + 0x10;
                At<void*>(leave, 0x18) = m_pTargetVehicle;
                At<void*>(leave, 0x20) = nullptr;
                At<uint16>(leave, 0x28) = 1;
                At<uint8>(leave, 0x2A) = 0;
                At<void*>(leave, 0x30) = nullptr;
                At<uint16>(leave, 0x38) = 0;
                At<int32>(leave, 0x3C) = 15;
                At<float>(leave, 0x40) = 4.0f;
                At<float>(leave, 0x44) = 1.0f;
                At<uint8>(leave, 0x48) = 0;
                if (m_pTargetVehicle)
                    ExtRegisterReference(
                        m_pTargetVehicle,
                        reinterpret_cast<void**>(
                            static_cast<char*>(leave) + 0x18));
                ExtSequenceAddTask(sequence, leave);
                // CTaskComplexCarDriveWander, inline-constructed
                // (TERAMATI field writes).
                void* wander = CTask::operator new(0x38);
                ExtTaskComplexCtor(wander);
                At<void*>(wander, 0) = vtCarDriveWander + 0x10;
                At<void*>(wander, 0x18) = m_pTargetVehicle;
                At<float>(wander, 0x20) = 10.0f;
                At<int32>(wander, 0x24) = -1;
                At<int32>(wander, 0x28) = 0;
                At<uint8>(wander, 0x2C) = 1;
                At<uint8>(wander, 0x30) = 0;
                if (m_pTargetVehicle)
                    ExtRegisterReference(
                        m_pTargetVehicle,
                        reinterpret_cast<void**>(
                            static_cast<char*>(wander) + 0x18));
                ExtSequenceAddTask(sequence, wander);
                AddScriptCommandTask(ped, sequence);
            }
        } else {
            m_passengerTimer.m_bIsActive = 0;
        }
    }

    if (((timerFrameCounter + At<uint16>(ped, 0x30)) & 0x3FFF) !=
        0)
        return false;
    driver = At<void*>(m_pTargetVehicle, 0x5A0);
    if (!driver || driver == ped || !ExtIsPlayer(driver))
        return false;
    float vx = At<float>(m_pTargetVehicle, 0x68);
    float vy = At<float>(m_pTargetVehicle, 0x6C);
    if (std::sqrt(vx * vx + vy * vy) > 0.7f) {
        Say(ped, 0x20);
        vx = At<float>(m_pTargetVehicle, 0x68);
        vy = At<float>(m_pTargetVehicle, 0x6C);
    }
    if (std::sqrt(vx * vx + vy * vy) < 0.1f)
        Say(ped, 0x27);
    Say(ped, 0x29);
    return false;
}

bool CTaskSimpleCarDrive::SetPedPosition(CPed* ped) {
    if (m_bFirstTime) {
        void* other =
            ExtFindTaskByType(PedTaskManager(ped), 4, 0x2C5);
        if (other && other != this && At<void*>(other, 0x20)) {
            m_pUtility = static_cast<CTaskUtilityLineUpPedWithCar*>(
                At<void*>(other, 0x20));
            At<void*>(other, 0x20) = nullptr;
        }
        m_bFirstTime = 0;
    }
    if (m_pUtility) {
        void* anim = nullptr;
        for (int32 i = 0; i < 12; i++) {
            anim = ExtGetAssociation(
                At<void*>(ped, 0x20),
                static_cast<uint32>(testAnimList[i]));
            if (anim)
                break;
        }
        ExtUtilityProcessPed(m_pUtility, ped, m_pTargetVehicle,
                             anim);
        ExtUtilityDtor(m_pUtility);
        ::operator delete(m_pUtility);
        m_pUtility = nullptr;
        return true;
    }
    if (m_pTargetVehicle && At<void*>(ped, 0x708) ==
                                m_pTargetVehicle &&
        (At<uint8>(ped, 0x585) & 1))
        ExtSetPedPositionInCar(ped);
    return true;
}

void CTaskSimpleCarDrive::StartAnimDoorCloseRolling(
    const CPed* ped) {
    void* pedVehicle = At<void*>(ped, 0x708);
    m_pAnimCloseDoor = static_cast<CAnimBlendAssociation*>(
        ExtAddAnimation(At<void*>(ped, 0x20),
                        VehicleAnimGroup(pedVehicle, 0x182),
                        0x182));
    ExtSetFinishCallback(m_pAnimCloseDoor,
                         FinishAnimCloseDoorRollingCB, this);
}

void CTaskSimpleCarDrive::FinishAnimCloseDoorRollingCB(
    CAnimBlendAssociation* /*anim*/, void* data) {
    CTaskSimpleCarDrive* self =
        static_cast<CTaskSimpleCarDrive*>(data);
    self->m_pAnimCloseDoor = nullptr;
    self->m_bSetGettingInFlag = 0;
    if (!self->m_pTargetVehicle)
        return;
    ExtClearGettingOutFlags(self->m_pTargetVehicle, 1);
    void* driver = At<void*>(self->m_pTargetVehicle, 0x5A0);
    if (!driver)
        return;
    VehicleSlot29(self->m_pTargetVehicle, driver,
                  VehicleAnimGroup(self->m_pTargetVehicle, 0x182),
                  1.0f);
}

bool CTaskSimpleCarDrive::IsBopping() {
    return m_bopStartTime != -1;
}

void CTaskSimpleCarDrive::StopBopping() {
    m_bopStartTime = -1;
}

void CTaskSimpleCarDrive::UpdateBopping() {
    const int32 elapsed = timerMs - m_bopStartTime;
    const int32 beats = elapsed / m_bopPhase;
    const int32 rem = elapsed - beats * m_bopPhase;
    m_currBop = static_cast<float>(rem) /
                static_cast<float>(m_bopPhase);
    // Parity via the original cinc/and/sub sequence: negative
    // odd beat counts give -1, not 1 (quirk, TERAMATI).
    m_currBopSide =
        beats - (((beats < 0 ? beats + 1 : beats)) & ~1);
}

void CTaskSimpleCarDrive::GetPedsBopInfo(CPed* ped,
                                         int32* startTime,
                                         int32* phase) {
    void* task =
        ExtFindActiveTaskByType(PedTaskManager(ped), 0x2C5);
    if (task) {
        *phase = At<int32>(task, 0x3C);
        *startTime = At<int32>(task, 0x34);
    }
}

void CTaskSimpleCarDrive::StartBopping(CPed* ped) {
    void* vehicle = At<void*>(ped, 0x708);
    const int32 occupantOffsets[4] = {0x5A0, 0x5A8, 0x5B0,
                                      0x5B8};
    for (int32 i = 0; i < 4; i++) {
        void* occupant = At<void*>(vehicle, occupantOffsets[i]);
        if (!occupant || occupant == ped)
            continue;
        void* task = ExtFindActiveTaskByType(
            PedTaskManager(occupant), 0x2C5);
        if (task && At<int32>(task, 0x34) != -1) {
            m_bopStartTime = At<int32>(task, 0x34);
            m_bopPhase = At<int32>(task, 0x3C);
            UpdateBopping();
            return;
        }
    }
    m_bopStartTime = timerMs;
    const int32 bpm = RandScaled(60.0f) + 60;
    m_bopPhase = static_cast<int32>(
        1.0f / (static_cast<float>(bpm) / 60.0f) * 1000.0f);
    m_currBop = 0.0f;
}

void CTaskSimpleCarDrive::ProcessBopping(CPed* ped, uint8 arg) {
    void* vehicle = At<void*>(ped, 0x708);
    if (At<void*>(vehicle, 0x5A0) == ExtFindPlayerPed(0))
        return;
    if (At<int32>(ped, 0x720) == 6)
        return;
    if (ExtFindActiveTaskByType(PedTaskManager(ped), 0x338))
        return;
    if (At<int32>(vehicle, 0x734) != 0)
        return;
    if (At<int32>(vehicle, 0x738) == 2)
        return;
    if (At<uint8>(ped, 0x548) == 2)
        return;
    if (IsBopping())
        UpdateBopping();
    const CVector& pedPos = EntityPos(ped);
    const CVector& camPos = EntityPos(theCamera);
    const float dx = pedPos.x - camPos.x;
    const float dy = pedPos.y - camPos.y;
    const float dz = pedPos.z - camPos.z;
    const float distSq = dx * dx + dy * dy + dz * dz;
    ProcessHeadBopping(ped, arg, distSq);
    ProcessArmBopping(ped, arg, distSq);
    if (IsBopping() && !m_isHeadBopActive && !m_isArmBopActive)
        StopBopping();
}

void CTaskSimpleCarDrive::ProcessHeadBopping(CPed* ped,
                                             uint8 arg,
                                             float distSq) {
    static const float xAxis[3] = {1.0f, 0.0f, 0.0f};
    static const float zAxis[3] = {0.0f, 0.0f, 1.0f};
    float sinVal = 0.0f;
    bool active = (arg & 0xFF) != 0;
    if (active && m_isHeadBopActive) {
        sinVal = std::sin(m_currBop * 3.1415927410125732f);
        if (static_cast<uint32>(timerMs - m_headBopStartTime) >=
                0x1389 &&
            RandScaled(1000.0f) > 0x3E3)
            active = false;
    } else if (active && m_headBopBlend == 0.0f &&
               RandScaled(1000.0f) >= 0x3E4) {
        if (!IsBopping())
            StartBopping(ped);
        m_headBopStartTime = timerMs;
        m_headBopType = static_cast<int32>(
                            (std::rand() & 0xFFFF) *
                            1.52587890625e-05f * 2.0f) +
                        1;
        m_headBopDepth =
            3.0f + 5.0f * (static_cast<float>(std::rand()) *
                           4.656612873077393e-10f);
        m_headBopBlend = 0.0f;
        m_currHeadBop = 0.0f;
    } else {
        active = false;
    }
    m_isHeadBopActive = active;
    float blend = m_headBopBlend;
    float factor;
    if (!active) {
        if (blend > 0.0f) {
            blend -= 0.05f;
            m_headBopBlend = blend;
        }
        if (blend < 0.0f) {
            blend = 0.0f;
            m_headBopBlend = 0.0f;
        }
        factor = 1.0f - blend;
    } else {
        if (blend < 1.0f) {
            blend += 0.05f;
            m_headBopBlend = blend;
        }
        if (blend > 1.0f) {
            blend = 1.0f;
            m_headBopBlend = 1.0f;
        }
        factor = blend;
    }
    m_currHeadBop =
        m_currHeadBop + (sinVal - m_currHeadBop) * factor;
    if (distSq >= 64.0f || m_currHeadBop <= 0.0f)
        return;
    void* quat = At<void*>(At<void*>(ped, 0x5A8), 0x10);
    const float angle = m_currHeadBop * m_headBopDepth;
    if (m_headBopType > 0) {
        ExtRtQuatRotate(quat, xAxis,
                        m_currBopSide ? -angle : angle, 1);
        ExtRtQuatRotate(quat, zAxis,
                        m_headBopType == 2 ? angle : -angle, 1);
    } else {
        ExtRtQuatRotate(quat, zAxis, -angle, 1);
    }
    At<uint64>(ped, 0x584) |= uint64(1) << 46;
}

void CTaskSimpleCarDrive::ProcessArmBopping(CPed* ped, uint8 arg,
                                            float distSq) {
    static const float zAxis[3] = {0.0f, 0.0f, 1.0f};
    if (ExtIsPlayer(ped))
        return;
    void* vehicle = At<void*>(ped, 0x708);
    if (weatherRain > 0.0f) {
        ExtClearWindowOpenFlag(vehicle, 10);
        ExtClearWindowOpenFlag(vehicle, 8);
        ExtClearWindowOpenFlag(vehicle, 11);
        ExtClearWindowOpenFlag(vehicle, 9);
        arg = 0;
    } else {
        const int32 occupantOffsets[4] = {0x5A0, 0x5A8, 0x5B0,
                                          0x5B8};
        const uint8 doors[4] = {10, 8, 11, 9};
        for (int32 i = 0; i < 4; i++) {
            if (At<void*>(vehicle, occupantOffsets[i]) == ped) {
                ExtSetWindowOpenFlag(vehicle, doors[i]);
                break;
            }
        }
    }
    const int32 animId =
        (At<void*>(vehicle, 0x5A8) == ped ||
         At<void*>(vehicle, 0x5B8) == ped)
            ? 0xA3
            : 0xA2;
    void* anim =
        ExtGetAssociation(At<void*>(ped, 0x20), animId);
    if (!(arg & 0xFF)) {
        if (anim)
            At<float>(anim, 0x34) = -1.0f;
        m_isArmBopActive = 0;
        return;
    }
    if (m_isArmBopActive) {
        if (!anim) {
            m_isArmBopActive = 0;
            return;
        }
        if (distSq < 64.0f) {
            void* node = At<void*>(
                ped, animId == 0xA2 ? 0x5C0 : 0x5C8);
            void* quat = At<void*>(node, 0x10);
            const float angle =
                m_currBop < 0.75f
                    ? -0.0f
                    : (m_currBop - 0.75f) * -45.0f;
            ExtRtQuatRotate(quat, zAxis, angle, 1);
            At<uint64>(ped, 0x584) |= uint64(1) << 46;
        }
        if (static_cast<uint32>(timerMs - m_armBopStartTime) >=
                0x1389 &&
            RandScaled(1000.0f) >= 0x3E4) {
            At<float>(anim, 0x34) = -1.0f;
            m_isArmBopActive = 0;
        }
        return;
    }
    if (RandScaled(1000.0f) < 0x3E4)
        return;
    if (At<int32>(m_pTargetVehicle, 0x738) == 0) {
        const int32 door =
            ExtComputeTargetDoorToExit(m_pTargetVehicle, ped);
        bool canLean = false;
        if (ExtGetDoorStatusInt(
                static_cast<char*>(static_cast<void*>(m_pTargetVehicle)) +
                    0x758,
                door) == 0 &&
            !ExtCarHasDoorToClose(m_pTargetVehicle, door))
            canLean = ExtCanPedLeanOut(m_pTargetVehicle, ped);
        const void* modelInfo = modelInfoPtrs[At<int16>(
            m_pTargetVehicle, 0x32)];
        const void* data = At<void* const>(modelInfo, 0x90);
        const float a = At<float>(data, 0x78);
        float width = At<float>(data, 0x80);
        if (a == 0.0f && At<float>(data, 0x7C) == 0.0f &&
            width == 0.0f)
            return;
        if (At<uint8>(m_pTargetVehicle, 0x569) & 8)
            return;
        width -= At<float>(data, 0x38);
        const void* handling =
            At<void* const>(m_pTargetVehicle, 0x4A8);
        const uint8 index = At<uint8>(handling, 0xDE);
        const uint8 groupByte =
            At<uint8>(vehicleAnimGroups + index * 0x94, 8);
        if (!canLean)
            return;
        if (groupByte & 8) {
            if (width < 0.4f || width > 0.44f)
                return;
        } else {
            if (width < 0.39f || width > 0.46f)
                return;
        }
    }
    ExtBlendAnimation(At<void*>(ped, 0x20), 0, animId, 4.0f);
    if (!IsBopping())
        StartBopping(ped);
    m_armBopStartTime = timerMs;
    m_isArmBopActive = 1;
}
