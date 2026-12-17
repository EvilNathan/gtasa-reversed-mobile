#include "TaskComplexKillPedOnFoot.h"

#include <cmath>
#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw field offsets:
// ped+0x18 matrix ptr (position at matrix+0x30, or ped+0x08
// when null), ped+0x538 event-handler holder (event group at
// +0xC8 from it), ped+0x540 wanted holder (wanted struct at
// *holder, byte +0x1E bit2 / byte +0x48 bit0 read here; names
// BELUM TERBUKTI), ped+0x584 flags qword (bit8/bit29 target,
// byte +0x02 bit5 and byte +0x0D bit4 on the ped; names BELUM
// TERBUKTI), ped+0x585 byte bit0 (in car, INFERENSI), ped+0x587
// byte bit5, ped+0x58C IK qword bit22, ped+0x6AC health float
// (INFERENSI), ped+0x6D8 vehicle ptr, ped+0x6F8 area ptr (byte
// +0x4B area code, INFERENSI), ped+0x708 vehicle ptr, ped+0x720
// ped type int (6 = cop, INFERENSI), ped+0x730 weapon slots
// (0x20 stride, ammo int at +0x0C), ped+0x8DC current weapon
// slot int8, ped+0x984 byte, ped+0x548 byte; vehicle+0x68/+0x6C
// speed floats, vehicle+0x734/+0x738 ints (lock/door state,
// names BELUM TERBUKTI). FindPlayerWanted's struct: u16 at
// +0x1C, byte +0x1E bit2 (names BELUM TERBUKTI).

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void ExtTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void ExtLeaveCarCtor(void* self, void* vehicle, int32 a, int32 b,
                     bool c, bool d)
    asm("_ZN20CTaskComplexLeaveCarC1EP8CVehicleiibb");
void ExtStandStillCtor(void* self, int32 time, bool a, bool b,
                       float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void ExtStandStillDtor(void* self)
    asm("_ZN21CTaskSimpleStandStillD1Ev");
bool ExtStandStillProcess(void* self, void* ped)
    asm("_ZN21CTaskSimpleStandStill10ProcessPedEP4CPed");
void ExtCarDriveCtor(void* self, void* vehicle, void* lineUp,
                     bool flag)
    asm("_ZN19CTaskSimpleCarDriveC1EP8CVehicle"
        "P28CTaskUtilityLineUpPedWithCarb");
void ExtDragPedFromCarCtor(void* self, void* target, int32 a)
    asm("_ZN26CTaskComplexDragPedFromCarC1EP4CPedi");
void ExtSignalAtPedCtor(void* self, void* target, int32 time,
                        uint8 flag)
    asm("_ZN23CTaskComplexSignalAtPedC1EP4CPedih");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
bool ExtIsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");
void ExtSay(void* ped, uint16 id, uint32 a, float volume,
            uint8 b, uint8 c, uint8 d)
    asm("_ZN4CPed3SayEtjfhhh");
void ExtGiveWeapon(void* ped, int32 type, uint32 ammo, bool flag)
    asm("_ZN4CPed10GiveWeaponE11eWeaponTypejb");
void ExtSetCurrentWeaponType(void* ped, int32 type)
    asm("_ZN4CPed16SetCurrentWeaponE11eWeaponType");
void ExtSetCurrentWeaponSlot(void* ped, int32 slot)
    asm("_ZN4CPed16SetCurrentWeaponEi");
void ExtSetMoveState(void* ped, int32 state)
    asm("_ZN4CPed12SetMoveStateE10eMoveState");
void ExtDropEntity(void* ped, uint8 flag)
    asm("_ZN4CPed30DropEntityThatThisPedIsHoldingEh");
bool ExtIsTypeMelee(const void* weapon)
    asm("_ZNK7CWeapon11IsTypeMeleeEv");
bool ExtNoPolice() asm("_ZN10CCullZones8NoPoliceEv");
bool ExtIsDriver(const void* vehicle, const void* ped)
    asm("_ZNK8CVehicle8IsDriverEPK4CPed");
bool ExtIsPassenger(const void* vehicle, const void* ped)
    asm("_ZNK8CVehicle11IsPassengerEPK4CPed");
bool ExtCanPedOpenLocks(const void* vehicle, const void* ped)
    asm("_ZNK8CVehicle15CanPedOpenLocksEPK4CPed");
int32 ExtComputeTargetDoorToExit(const void* vehicle,
                                 const void* ped)
    asm("_ZN13CCarEnterExit23ComputeTargetDoorToExit"
        "ERK8CVehicleRK4CPed");
bool ExtIsRoomForPedToLeaveCar(const void* vehicle, int32 door,
                               void* pos)
    asm("_ZN13CCarEnterExit22IsRoomForPedToLeaveCar"
        "ERK8CVehicleiP7CVector");
bool ExtIsVehicleHealthy(const void* vehicle)
    asm("_ZN13CCarEnterExit16IsVehicleHealthyERK8CVehicle");
void* ExtFindPlayerPed(int32 index) asm("_Z13FindPlayerPedi");
void* ExtFindPlayerWanted(int32 index)
    asm("_Z16FindPlayerWantedi");
void* ExtGetPedsGroup(const void* ped)
    asm("_ZN10CPedGroups12GetPedsGroupEPK4CPed");
void* ExtGetLeader(const void* membership)
    asm("_ZNK19CPedGroupMembership9GetLeaderEv");
void ExtEventAreaCodesCtor(void* self, void* ped)
    asm("_ZN15CEventAreaCodesC1EP4CPed");
void ExtEventAreaCodesDtor(void* self)
    asm("_ZN15CEventAreaCodesD1Ev");
void ExtEventGroupAdd(void* group, void* event, bool flag)
    asm("_ZN11CEventGroup3AddER6CEventb");
void ExtDoGangAttackSpeech(void* ped, void* target)
    asm("_ZN22CTaskComplexGangLeader18DoGangAttackSpeech"
        "EP4CPedS1_");
void* ExtGetPed(int32 ref) asm("_ZN6CPools6GetPedEi");
int32 ExtGetPedRef(void* ped) asm("_Z14GettPoolPedRefP4CPed");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern uint8 useDataFence asm("UseDataFence");
extern uint32 timeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
// Weak: resolved from the original binary at integration; host
// tests link with these null instead of stubbing vtables, so
// the inline subtasks' vtable pointers read as 0x10 there.
extern char vtNone[] asm("_ZTV15CTaskSimpleNone")
    __attribute__((weak));
extern char vtPause[] asm("_ZTV16CTaskSimplePause")
    __attribute__((weak));
extern char vtMelee[]
    asm("_ZTV30CTaskComplexKillPedOnFootMelee")
    __attribute__((weak));
extern char vtArmed[]
    asm("_ZTV30CTaskComplexKillPedOnFootArmed")
    __attribute__((weak));
extern char vtDestroyCar[] asm("_ZTV22CTaskComplexDestroyCar")
    __attribute__((weak));
extern char vtCarDriveTimed[]
    asm("_ZTV24CTaskSimpleCarDriveTimed")
    __attribute__((weak));
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}
template <typename T>
T At(const void* base, std::size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(base) + off);
}

uint8& Flags(CTaskComplexKillPedOnFoot* self) {
    return At<uint8>(self, 0x18);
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

void AbortIKRaw(CPed* ped) {
    At<uint64>(ped, 0x58C) &= ~uint64(0x400000);
}

// Position via matrix ptr at +0x18 (matrix+0x30), else the
// inline vector at +0x08 (TERAMATI at every call site).
void GetPos(const void* ped, float out[3]) {
    const void* matrix = At<void*>(ped, 0x18);
    const uint8* base = static_cast<const uint8*>(
        matrix ? static_cast<const uint8*>(matrix) + 0x30
               : static_cast<const uint8*>(ped) + 0x08);
    out[0] = *reinterpret_cast<const float*>(base);
    out[1] = *reinterpret_cast<const float*>(base + 4);
    out[2] = *reinterpret_cast<const float*>(base + 8);
}

bool CurrentWeaponIsMelee(CPed* ped) {
    const int32 slot = At<int8>(ped, 0x8DC);
    return ExtIsTypeMelee(static_cast<uint8*>(
                              static_cast<void*>(ped)) +
                          slot * 32 + 0x730);
}

bool TargetInCarAsDriverOrPassenger(CPed* target) {
    if (!(At<uint8>(target, 0x585) & 1))
        return false;
    void* vehicle = At<void*>(target, 0x708);
    if (!vehicle)
        return false;
    return ExtIsDriver(vehicle, target) ||
           ExtIsPassenger(vehicle, target);
}

float VehicleSpeed(const void* vehicle) {
    const float x = At<float>(vehicle, 0x68);
    const float y = At<float>(vehicle, 0x6C);
    return std::sqrt(std::fma(x, x, y * y));
}

// Door/room check shared by the drag-out paths: writes the
// room bit (bit2) and returns the room flag.
bool ComputeRoomToLeaveCar(CTaskComplexKillPedOnFoot* self,
                           void* vehicle, CPed* target) {
    const int32 door = ExtComputeTargetDoorToExit(vehicle, target);
    const bool room =
        ExtIsRoomForPedToLeaveCar(vehicle, door, nullptr);
    Flags(self) = static_cast<uint8>(
        (Flags(self) & ~0x04) | ((room & 1) << 2));
    return room & 1;
}

void StartRoomTimer(CTaskComplexKillPedOnFoot* self) {
    // m_bIsStopped is left untouched (quirk, TERAMATI).
    self->m_RoomToLeaveCarTimer.m_iStartTime =
        static_cast<int32>(timeInMilliseconds);
    self->m_RoomToLeaveCarTimer.m_iDuration = 2000;
    self->m_RoomToLeaveCarTimer.m_bIsActive = 1;
}

// Inlined CTaskTimer check (TERAMATI): inactive never expires;
// a stopped timer restarts its start time first (and clears
// m_bIsStopped), then the unsigned start+duration <= now test.
bool RoomTimerExpired(CTaskComplexKillPedOnFoot* self) {
    CTaskTimer& timer = self->m_RoomToLeaveCarTimer;
    if (!timer.m_bIsActive)
        return false;
    if (timer.m_bIsStopped) {
        timer.m_bIsStopped = 0;
        timer.m_iStartTime =
            static_cast<int32>(timeInMilliseconds);
    }
    return static_cast<uint32>(timer.m_iStartTime) +
               static_cast<uint32>(timer.m_iDuration) <=
           timeInMilliseconds;
}

// Cop weapon hand-out shared by CreateFirst/CreateNext: only
// for a player target, close by (or in a no-police zone), when
// the wanted holder byte allows it and the ped is a cop type
// (720 in 6..16, byte 0x548 != 2). Positions are precomputed
// by the callers exactly as the original does.
void MaybeGiveCopWeapon(CPed* ped, CPed* target, bool isPlayer,
                        const float pedPos[3],
                        const float targetPos[3]) {
    if (!isPlayer)
        return;
    if (!ExtNoPolice()) {
        void* targetVehicle = At<void*>(target, 0x6D8);
        if (!targetVehicle)
            return;
        const float dx = targetPos[0] - pedPos[0];
        const float dy = targetPos[1] - pedPos[1];
        const float dz = targetPos[2] - pedPos[2];
        const float dist = std::sqrt(
            std::fma(dz, dz, std::fma(dx, dx, dy * dy)));
        if (dist >= 5.0f)
            return;
        if (targetVehicle == At<void*>(ped, 0x6D8))
            return;
    }
    void* wantedHolder = At<void*>(target, 0x540);
    if (!(At<uint8>(wantedHolder, 0x48) & 1))
        return;
    const int32 pedType = At<int32>(ped, 0x720);
    if (pedType != 6 &&
        static_cast<uint32>(pedType - 7) > 9)
        return;
    if (At<uint8>(ped, 0x548) == 2)
        return;
    ExtGiveWeapon(ped, 22, 1000, true);
    ExtSetCurrentWeaponType(ped, 22);
    ExtSetMoveState(ped, 1);
}

// Inline subtask builders (field-by-field, TERAMATI).
CTask* MakeNone() {
    void* task = ExtTaskNew(0x10);
    ExtTaskSimpleCtor(task);
    At<void*>(task, 0) = vtNone + 0x10;
    return static_cast<CTask*>(task);
}

// 202: a stack stand-still is processed first, then the pause
// task; duration 10000 when both wait bits are set, else 2000.
CTask* MakePause(CPed* ped, CTaskComplexKillPedOnFoot* self) {
    alignas(8) char standStill[0x28];
    ExtStandStillCtor(standStill, 0, false, false, 8.0f);
    ExtStandStillProcess(standStill, ped);
    const uint8 flags = Flags(self);
    void* task = ExtTaskNew(0x20);
    ExtTaskSimpleCtor(task);
    At<void*>(task, 0) = vtPause + 0x10;
    At<void*>(task, 0x10) = nullptr;
    At<uint16>(task, 0x18) = 0;
    At<int32>(task, 0x1C) =
        (flags & 0x60) == 0x60 ? 10000 : 2000;
    ExtStandStillDtor(standStill);
    return static_cast<CTask*>(task);
}

CTask* MakeLeaveCar(CPed* ped) {
    void* task = ExtTaskNew(0x50);
    ExtLeaveCarCtor(task, At<void*>(ped, 0x708), 0, 0, true,
                    true);
    return static_cast<CTask*>(task);
}

CTask* MakeStandStill() {
    void* task = ExtTaskNew(0x28);
    ExtStandStillCtor(task, 0, false, false, 8.0f);
    return static_cast<CTask*>(task);
}

} // namespace

const uint32
    CTaskComplexKillPedOnFoot::ms_iCheckRoomToLeaveCarFreq = 2000;

CTaskComplexKillPedOnFoot::CTaskComplexKillPedOnFoot(
    CPed* target, int32 duration, uint32 duckingConditions,
    uint32 timeToDuck, uint32 percentageDuckChance,
    int32 competence)
    : m_pTargetPed(target),
      m_nDuckingConditions(duckingConditions),
      m_nTimeToDuck(timeToDuck),
      m_nPercentageDuckChance(percentageDuckChance),
      m_nCompetence(static_cast<int8>(competence)),
      m_nDuration(duration) {
    // Raw byte ops: bits 0/1/7 keep the allocation contents
    // (quirk, TERAMATI); bit2 set, bits 3/4/5/6 cleared.
    Flags(this) =
        static_cast<uint8>((Flags(this) & 0x8B) | 0x04);
    m_RoomToLeaveCarTimer.m_iStartTime = 0;
    m_RoomToLeaveCarTimer.m_iDuration = 0;
    m_RoomToLeaveCarTimer.m_bIsActive = 0;
    m_RoomToLeaveCarTimer.m_bIsStopped = 0;
    if (m_pTargetPed)
        ExtRegisterReference(
            m_pTargetPed,
            reinterpret_cast<void**>(&m_pTargetPed));
    Flags(this) = static_cast<uint8>(Flags(this) & 0xF7);
    m_nStartTime = timeInMilliseconds;
}

CTaskComplexKillPedOnFoot::~CTaskComplexKillPedOnFoot() {
    if (m_pTargetPed)
        ExtCleanUpOldReference(
            m_pTargetPed,
            reinterpret_cast<void**>(&m_pTargetPed));
}

CTask* CTaskComplexKillPedOnFoot::Clone() const {
    auto* task = new CTaskComplexKillPedOnFoot(
        m_pTargetPed, m_nDuration, m_nDuckingConditions,
        m_nTimeToDuck, m_nPercentageDuckChance, m_nCompetence);
    // Only these two flags survive the clone (TERAMATI).
    task->m_bAimImmediate = m_bAimImmediate;
    task->m_bWaitForPlayerToBeSafe = m_bWaitForPlayerToBeSafe;
    return task;
}

int32 CTaskComplexKillPedOnFoot::GetTaskType() const {
    return 1000;
}

void CTaskComplexKillPedOnFoot::AbortIK(CPed* ped) {
    AbortIKRaw(ped);
}

bool CTaskComplexKillPedOnFoot::MakeAbortable(
    CPed* ped, int32 priority, const CEvent* event) {
    AbortIKRaw(ped);
    if (!m_pSubTask)
        return true;
    return m_pSubTask->MakeAbortable(ped, priority, event);
}

void CTaskComplexKillPedOnFoot::Serialize() {
    SaveValue(GetTaskType());
    if (GetTaskType() == 1000)
        SaveValue(ExtGetPedRef(m_pTargetPed));
    else
        ExtClassSerializeError(1000, GetTaskType());
}

CTask* CTaskComplexKillPedOnFoot::CreateTask() {
    const int32 ref = LoadValue<int32>();
    CPed* target =
        ref == -1 ? nullptr
                  : static_cast<CPed*>(ExtGetPed(ref));
    return new CTaskComplexKillPedOnFoot(target, -1, 0, 0, 0, 1);
}

CTask* CTaskComplexKillPedOnFoot::CreateSubTask(int32 type,
                                                CPed* ped) {
    switch (type) {
    case 200:
        return MakeNone();
    case 202:
        return MakePause(ped, this);
    case 203:
        return MakeStandStill();
    case 703: {
        void* task = ExtTaskNew(0x78);
        ExtDragPedFromCarCtor(task, m_pTargetPed, 0);
        StartRoomTimer(this);
        return static_cast<CTask*>(task);
    }
    case 704:
        return MakeLeaveCar(ped);
    case 719: {
        void* task = ExtTaskNew(0x88);
        ExtCarDriveCtor(task, At<void*>(ped, 0x708), nullptr,
                        false);
        At<void*>(task, 0) = vtCarDriveTimed + 0x10;
        At<int32>(task, 0x74) = 2000;
        At<void*>(task, 0x78) = nullptr;
        At<uint16>(task, 0x80) = 0;
        return static_cast<CTask*>(task);
    }
    case 1001: {
        void* task = ExtTaskNew(0x48);
        ExtTaskComplexCtor(task);
        At<void*>(task, 0) = vtMelee + 0x10;
        At<void*>(task, 0x18) = m_pTargetPed;
        At<void*>(task, 0x20) = nullptr;
        At<void*>(task, 0x28) = nullptr;
        At<void*>(task, 0x30) = nullptr;
        // m_nAttackPointIndex (0x38) = -1, m_nLastAttackTime
        // (0x3C) = 0, as in the melee ctor; a qword -1 here
        // was caught by device A/B (r12 taskpool diff @+0x3C:
        // orig=00 rev=ff).
        At<int32>(task, 0x38) = -1;
        At<uint32>(task, 0x3C) = 0;
        At<uint16>(task, 0x40) = 0;
        At<int32>(task, 0x44) = -1;
        if (m_pTargetPed)
            ExtRegisterReference(
                m_pTargetPed,
                reinterpret_cast<void**>(
                    static_cast<uint8*>(task) + 0x18));
        StartRoomTimer(this);
        return static_cast<CTask*>(task);
    }
    case 1002: {
        void* task = ExtTaskNew(0x70);
        ExtTaskComplexCtor(task);
        At<void*>(task, 0) = vtArmed + 0x10;
        At<void*>(task, 0x18) = m_pTargetPed;
        At<void*>(task, 0x20) = nullptr;
        At<uint32>(task, 0x28) = 0;
        At<uint32>(task, 0x2C) = m_nDuckingConditions;
        At<uint32>(task, 0x30) = m_nTimeToDuck;
        At<uint32>(task, 0x34) = m_nPercentageDuckChance;
        At<void*>(task, 0x38) = nullptr;
        At<int8>(task, 0x40) = m_nCompetence;
        At<uint32>(task, 0x42) = 0;
        At<uint8>(task, 0x45) =
            static_cast<uint8>(m_bAimImmediate);
        // Vector at +0x48: {0, 0, -9999, 0, 0, -9999, 0}
        // (rodata 0x75EEF0 + immediate, TERAMATI).
        At<float>(task, 0x48) = 0.0f;
        At<float>(task, 0x4C) = 0.0f;
        At<float>(task, 0x50) = -9999.0f;
        At<float>(task, 0x54) = 0.0f;
        At<float>(task, 0x58) = 0.0f;
        At<float>(task, 0x5C) = -9999.0f;
        At<void*>(task, 0x60) = nullptr;
        At<uint32>(task, 0x68) = 0;
        if (m_pTargetPed)
            ExtRegisterReference(
                m_pTargetPed,
                reinterpret_cast<void**>(
                    static_cast<uint8*>(task) + 0x18));
        m_bAimImmediate = 0;
        StartRoomTimer(this);
        return static_cast<CTask*>(task);
    }
    case 1003: {
        void* task = ExtTaskNew(0x38);
        ExtTaskComplexCtor(task);
        At<void*>(task, 0) = vtDestroyCar + 0x10;
        // No null check on the target (TERAMATI).
        void* vehicle = At<void*>(m_pTargetPed, 0x708);
        At<void*>(task, 0x20) = vehicle;
        At<void*>(task, 0x28) = nullptr;
        At<uint32>(task, 0x30) = 0;
        if (vehicle)
            ExtRegisterReference(
                vehicle, reinterpret_cast<void**>(
                             static_cast<uint8*>(task) + 0x20));
        return static_cast<CTask*>(task);
    }
    case 1210: {
        if (m_pTargetPed == ExtFindPlayerPed(0)) {
            ExtSay(ped, 0x103, 0, 1.0f, 0, 0, 0);
        } else {
            // GetPedsGroup is called twice in the original.
            void* group = ExtGetPedsGroup(m_pTargetPed);
            const bool leaderIsPlayer =
                group &&
                ExtGetLeader(static_cast<uint8*>(
                                 ExtGetPedsGroup(m_pTargetPed)) +
                             0x10) == ExtFindPlayerPed(0);
            if (!leaderIsPlayer)
                ExtSay(ped, 0x102, 0, 1.0f, 0, 0, 0);
        }
        // (rand() & 0xFFFF) * 2^-16 * 1500, truncated
        // (constants 0x71354C/0x75D6D0, TERAMATI).
        const float scaled =
            static_cast<float>(std::rand() & 0xFFFF) *
            1.52587890625e-05f * 1500.0f;
        void* task = ExtTaskNew(0x28);
        ExtSignalAtPedCtor(task, m_pTargetPed,
                           static_cast<int32>(scaled), 1);
        return static_cast<CTask*>(task);
    }
    case 1302:
        AbortIKRaw(ped);
        return nullptr;
    default:
        return nullptr;
    }
}

CTask* CTaskComplexKillPedOnFoot::CreateNextSubTask(CPed* ped) {
    if (!m_pTargetPed) {
        AbortIKRaw(ped);
        return nullptr;
    }
    // No null check on m_pSubTask (TERAMATI).
    const int32 type = m_pSubTask->GetTaskType();
    switch (type) {
    case 200:
    case 203:
    case 1001:
    case 1002:
    case 1003:
        AbortIKRaw(ped);
        return nullptr;
    case 719:
        return MakeLeaveCar(ped);
    case 703:
        if (At<uint8>(m_pSubTask, 0x20) & 0x04)
            return CreateSubTask(1003, ped);
        return CreateSubTask(
            CurrentWeaponIsMelee(ped) ? 1001 : 1002, ped);
    case 704: {
        const bool isPlayer = ExtIsPlayer(m_pTargetPed);
        if (At<uint8>(ped, 0x585) & 1)
            return CreateSubTask(719, ped);
        float pedPos[3], targetPos[3];
        GetPos(m_pTargetPed, targetPos);
        GetPos(ped, pedPos);
        MaybeGiveCopWeapon(ped, m_pTargetPed, isPlayer, pedPos,
                           targetPos);
        return CreateSubTask(
            CurrentWeaponIsMelee(ped) ? 1001 : 1002, ped);
    }
    case 202: {
        if (At<int32>(ped, 0x720) == 6 &&
            At<uint8>(ped, 0x984) != 0) {
            void* wanted = ExtFindPlayerWanted(-1);
            if (At<uint16>(wanted, 0x1C) != 0)
                return CreateSubTask(1002, ped);
            return MakePause(ped, this);
        }
        if ((Flags(this) & 0x60) != 0x60) {
            AbortIKRaw(ped);
            return nullptr;
        }
        void* wanted = ExtFindPlayerWanted(-1);
        if (At<uint8>(wanted, 0x1E) & 0x04) {
            AbortIKRaw(ped);
            return nullptr;
        }
        m_bWaitingForPlayerToBeSafe = 0;
        return CreateFirstSubTask(ped);
    }
    default:
        return nullptr;
    }
}

CTask* CTaskComplexKillPedOnFoot::CreateFirstSubTask(CPed* ped) {
    // m_bNewTarget cleared, m_bRoomToDragPedOutOfCar set; a
    // dead target also sets m_bTargetKilled (TERAMATI).
    Flags(this) = static_cast<uint8>((Flags(this) & ~0x06) | 0x04);
    if (!m_pTargetPed) {
        AbortIKRaw(ped);
        return nullptr;
    }
    if (!(At<float>(m_pTargetPed, 0x6AC) > 0.0f))
        Flags(this) = static_cast<uint8>(
            (Flags(this) & ~0x06) | 0x0C);
    float pedPos[3], targetPos[3];
    GetPos(m_pTargetPed, targetPos);
    GetPos(ped, pedPos);
    const bool isPlayer = ExtIsPlayer(m_pTargetPed);
    CTask* result;
    if (At<void*>(ped, 0x708) && (At<uint8>(ped, 0x585) & 1)) {
        result = MakeLeaveCar(ped);
    } else {
        MaybeGiveCopWeapon(ped, m_pTargetPed, isPlayer, pedPos,
                           targetPos);
        if (TargetInCarAsDriverOrPassenger(m_pTargetPed)) {
            m_bRoomToDragPedOutOfCar = 1;
            void* vehicle = At<void*>(m_pTargetPed, 0x708);
            const int32 state = At<int32>(vehicle, 0x738);
            if (static_cast<uint32>(state - 3) < 2 ||
                (At<uint8>(ped, 0x586) & 0x20) ||
                VehicleSpeed(vehicle) > 0.1f ||
                !(ExtCanPedOpenLocks(vehicle, ped) & 0xFF)) {
                result = CreateSubTask(1003, ped);
            } else if (At<int32>(vehicle, 0x734) == 9 &&
                       !CurrentWeaponIsMelee(ped)) {
                result = CreateSubTask(1003, ped);
            } else if (At<int32>(vehicle, 0x734) == 5) {
                result = CreateSubTask(1003, ped);
            } else {
                const bool room = ComputeRoomToLeaveCar(
                    this, vehicle, m_pTargetPed);
                if (!room) {
                    result = CreateSubTask(1003, ped);
                } else if (At<uint8>(m_pTargetPed, 0x587) &
                           0x20) {
                    result = CreateSubTask(1003, ped);
                } else {
                    result = CreateSubTask(703, ped);
                }
            }
        } else if (CurrentWeaponIsMelee(ped)) {
            result = CreateSubTask(1001, ped);
        } else {
            result = CreateSubTask(1002, ped);
        }
    }
    ExtDropEntity(ped, 1);
    return result;
}

namespace {

// ControlSubTask tail (0x5E4474): type 200 keeps the current
// subtask (with gang speech); any other type replaces it when
// the current subtask is abortable, else also keeps it.
CTask* FinishControl(CTaskComplexKillPedOnFoot* self, CPed* ped,
                     int32 type) {
    if (type != 200 &&
        self->m_pSubTask->MakeAbortable(ped, 1, nullptr))
        return self->CreateSubTask(type, ped);
    if (self->m_pTargetPed)
        ExtDoGangAttackSpeech(ped, self->m_pTargetPed);
    return self->m_pSubTask;
}

// ControlSubTask decide tail (0x5E4460): clears the shot flag,
// posts an area-codes event when ped/target area codes differ,
// then FinishControl.
CTask* DecideControl(CTaskComplexKillPedOnFoot* self, CPed* ped,
                     int32 type) {
    self->m_bShotFiredByPlayerFlag = 0;
    CPed* target = self->m_pTargetPed;
    if (target) {
        void* targetArea = At<void*>(target, 0x6F8);
        void* pedArea = At<void*>(ped, 0x6F8);
        if (targetArea && pedArea &&
            At<uint8>(targetArea, 0x4B) !=
                At<uint8>(pedArea, 0x4B)) {
            alignas(8) char event[0x18];
            ExtEventAreaCodesCtor(event, target);
            void* holder = At<void*>(ped, 0x538);
            ExtEventGroupAdd(static_cast<uint8*>(holder) + 0xC8,
                             event, false);
            ExtEventAreaCodesDtor(event);
        }
    }
    return FinishControl(self, ped, type);
}

} // namespace

CTask* CTaskComplexKillPedOnFoot::ControlSubTask(CPed* ped) {
    At<uint64>(ped, 0x58C) |= uint64(0x400000);
    if (!m_pTargetPed)
        return FinishControl(this, ped, 1302);
    const int32 firstType = m_pSubTask->GetTaskType();
    if (firstType == 202) {
        if ((Flags(this) & 0x60) == 0x60) {
            void* wanted = ExtFindPlayerWanted(-1);
            if (!(At<uint8>(wanted, 0x1E) & 0x04))
                m_pSubTask->MakeAbortable(ped, 1, nullptr);
        }
        return m_pSubTask;
    }
    if (m_nDuration >= 1 &&
        timeInMilliseconds >
            m_nStartTime + static_cast<uint32>(m_nDuration)) {
        if (m_pSubTask->MakeAbortable(ped, 1, nullptr))
            return MakeStandStill();
        return DecideControl(this, ped, 200);
    }
    if (m_bNewTarget) {
        if (m_pSubTask->MakeAbortable(ped, 1, nullptr))
            return CreateFirstSubTask(ped);
        return DecideControl(this, ped, 200);
    }
    if (!m_bTargetKilled) {
        if (At<float>(m_pTargetPed, 0x6AC) <= 0.0f) {
            if (m_pSubTask->MakeAbortable(ped, 1, nullptr)) {
                m_bTargetKilled = 1;
                if (m_pSubTask->GetTaskType() == 1210)
                    return m_pSubTask;
                if (At<int32>(ped, 0x720) == 6 &&
                    !ExtIsPlayer(m_pTargetPed))
                    ExtSay(ped, 14, 0, 1.0f, 0, 0, 0);
                if (At<uint8>(ped, 0x591) & 0x10)
                    return CreateSubTask(1210, ped);
                return MakeNone();
            }
        } else if (ExtIsPlayer(m_pTargetPed)) {
            void* holder = At<void*>(m_pTargetPed, 0x540);
            void* wantedStruct = At<void*>(holder, 0);
            const bool wantedFlag =
                At<uint8>(wantedStruct, 0x1E) & 0x04;
            bool copWait = wantedFlag;
            if (!copWait && At<int32>(ped, 0x720) == 6 &&
                At<uint8>(ped, 0x984) != 0) {
                void* wanted = ExtFindPlayerWanted(-1);
                copWait = At<uint16>(wanted, 0x1C) == 0;
            }
            if (copWait &&
                m_pSubTask->GetTaskType() != 202) {
                if (m_bWaitForPlayerToBeSafe) {
                    void* holder2 =
                        At<void*>(m_pTargetPed, 0x540);
                    void* wanted2 = At<void*>(holder2, 0);
                    if (At<uint8>(wanted2, 0x1E) & 0x04)
                        m_bWaitingForPlayerToBeSafe = 1;
                }
                return DecideControl(this, ped, 202);
            }
        }
    }
    const int32 type = m_pSubTask->GetTaskType();
    int32 next = 200;
    if (type == 1002) {
        At<uint8>(m_pSubTask, 0x43) =
            static_cast<uint8>(Flags(this) & 1);
        bool overrideWithCarCheck = false;
        if (CurrentWeaponIsMelee(ped) && ExtIsPlayer(ped)) {
            next = 1001;
            overrideWithCarCheck = true;
        } else {
            const int32 slot = At<int8>(ped, 0x8DC);
            const int32 ammo =
                At<int32>(ped, 0x73C + slot * 32);
            if (ammo != 0 || ExtIsPlayer(ped)) {
                next = 200;
                overrideWithCarCheck = true;
            } else {
                bool found = false;
                for (int32 i = 0; i <= 12; ++i) {
                    if (At<int32>(ped, 0x73C + i * 32) > 0) {
                        ExtSetCurrentWeaponSlot(ped, i);
                        next = 200;
                        found = true;
                        break;
                    }
                }
                if (!found) {
                    ExtSetCurrentWeaponType(ped, 0);
                    next = 1001;
                }
                overrideWithCarCheck = true;
            }
        }
        if (overrideWithCarCheck &&
            TargetInCarAsDriverOrPassenger(m_pTargetPed)) {
            void* vehicle = At<void*>(m_pTargetPed, 0x708);
            if (static_cast<uint32>(
                    At<int32>(vehicle, 0x738) - 3) < 2)
                return DecideControl(this, ped, 1003);
            const int32 lock = At<int32>(vehicle, 0x734);
            if (lock == 5 || lock == 9 ||
                (At<uint8>(ped, 0x586) & 0x20) ||
                VehicleSpeed(vehicle) > 0.1f ||
                !(ExtCanPedOpenLocks(vehicle, ped) & 0xFF))
                return DecideControl(this, ped, next);
            const bool room =
                ComputeRoomToLeaveCar(this, vehicle,
                                      m_pTargetPed);
            return DecideControl(this, ped, room ? 703 : 1003);
        }
        return DecideControl(this, ped, next);
    }
    if (type == 1003) {
        if (!(At<uint64>(m_pTargetPed, 0x584) & 0x100))
            return DecideControl(
                this, ped,
                CurrentWeaponIsMelee(ped) ? 1001 : 1002);
        void* vehicle = At<void*>(m_pTargetPed, 0x708);
        if (vehicle && !ExtIsVehicleHealthy(vehicle))
            return DecideControl(this, ped, 1210);
        if (At<uint64>(m_pTargetPed, 0x584) & 0x20000000)
            return DecideControl(this, ped, 200);
        vehicle = At<void*>(m_pTargetPed, 0x708);
        if (static_cast<uint32>(At<int32>(vehicle, 0x738) - 3) <
                2 ||
            At<int32>(vehicle, 0x734) == 5 ||
            At<int32>(vehicle, 0x734) == 9 ||
            (At<uint8>(ped, 0x586) & 0x20) ||
            VehicleSpeed(vehicle) > 0.1f ||
            !(ExtCanPedOpenLocks(vehicle, ped) & 0xFF))
            return DecideControl(this, ped, 200);
        if (m_bRoomToDragPedOutOfCar)
            return DecideControl(this, ped, 703);
        if (!RoomTimerExpired(this))
            return DecideControl(this, ped, 200);
        vehicle = At<void*>(m_pTargetPed, 0x708);
        const bool room =
            ComputeRoomToLeaveCar(this, vehicle, m_pTargetPed);
        StartRoomTimer(this);
        return DecideControl(this, ped, room ? 703 : 200);
    }
    if (type == 703) {
        if (!TargetInCarAsDriverOrPassenger(m_pTargetPed))
            return DecideControl(this, ped, 200);
        void* vehicle = At<void*>(m_pTargetPed, 0x708);
        if (VehicleSpeed(vehicle) > 0.1f)
            return DecideControl(this, ped, 1003);
        if (!RoomTimerExpired(this))
            return DecideControl(this, ped, 200);
        vehicle = At<void*>(m_pTargetPed, 0x708);
        if (!vehicle ||
            (!ExtIsPassenger(vehicle, m_pTargetPed) &&
             !ExtIsDriver(vehicle, m_pTargetPed)))
            return DecideControl(this, ped, 200);
        const bool room =
            ComputeRoomToLeaveCar(this, vehicle, m_pTargetPed);
        StartRoomTimer(this);
        return DecideControl(this, ped, room ? 200 : 1003);
    }
    if (type == 1001) {
        At<uint8>(m_pSubTask, 0x40) =
            static_cast<uint8>(Flags(this) & 1);
        if (!CurrentWeaponIsMelee(ped))
            return DecideControl(this, ped, 1002);
        if (!(At<uint8>(m_pTargetPed, 0x585) & 1))
            return DecideControl(this, ped, 200);
        void* vehicle = At<void*>(m_pTargetPed, 0x708);
        if (static_cast<uint32>(At<int32>(vehicle, 0x738) - 3) <
            2)
            return DecideControl(this, ped, 1003);
        vehicle = At<void*>(m_pTargetPed, 0x708);
        if (!vehicle || At<int32>(vehicle, 0x734) == 5 ||
            (At<uint8>(ped, 0x586) & 0x20) ||
            !(ExtCanPedOpenLocks(vehicle, ped) & 0xFF))
            return DecideControl(this, ped, 200);
        const bool room =
            ComputeRoomToLeaveCar(this, vehicle, m_pTargetPed);
        return DecideControl(this, ped, room ? 703 : 1003);
    }
    return DecideControl(this, ped, next);
}
