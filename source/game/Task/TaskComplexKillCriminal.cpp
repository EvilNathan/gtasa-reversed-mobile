#include "TaskComplexKillCriminal.h"

#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <new>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw field offsets:
// entity +0x08 position (when no matrix), +0x18 matrix ptr
// (position at matrix+0x30), +0x5A entity info byte (vehicle
// mission state in low 3 bits, INFERENSI name);
// ped +0x538 intelligence ptr (task manager at +0x8, event
// handler at +0x68, event group at +0xC8 inside it), +0x548
// char created by, +0x584 ped flags qword (bit8 in-vehicle,
// bit29, bit38, bit43; names INFERENSI), +0x6AC health,
// +0x6B8 int32 timestamp, +0x708 my vehicle, +0x720 ped
// type, +0x978 float, cop ped +0x990 partner, +0x998..0x9B8
// criminals-to-kill list (5 slots), +0x9C0 byte flag;
// vehicle +0x4E9 driving mode, +0x4EA mission, +0x4F8 cruise
// speed float, +0x500 cruise speed byte, +0x550 target
// entity, +0x568 vehicle flags qword (bit38, bit47),
// +0x5A0 driver, +0x5A8 passengers, +0x5E8 byte, +0x5EC
// passenger count, +0x618 int16, +0x634 float, +0x68 move
// speed, +0x734 int32, byte +0x56E bit3;
// player ped +0x540 ptr to struct with int32 at +0x2C
// (wanted level, INFERENSI); event +0x8 int32 (incremented
// on refused MakeAbortable), hate event +0xE int16 task
// type; g_LoadMonitor byte +0x1C.

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
bool ExtIsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void ExtSetCurrentWeapon(void* ped, int32 type)
    asm("_ZN4CPed16SetCurrentWeaponE11eWeaponType");
void ExtGiveWeapon(void* ped, int32 type, uint32 ammo, bool flag)
    asm("_ZN4CPed10GiveWeaponE11eWeaponTypejb");
void ExtSetPedDefaultDecisionMaker(void* ped)
    asm("_ZN4CPed26SetPedDefaultDecisionMakerEv");
void* ExtFindTaskByType(const void* intelligence, int32 type)
    asm("_ZNK16CPedIntelligence14FindTaskByTypeEi");
void ExtSetPedDecisionMakerType(void* intelligence, int32 type)
    asm("_ZN16CPedIntelligence23SetPedDecisionMakerTypeEi");
void ExtSetPartner(void* cop, void* partner)
    asm("_ZN7CCopPed10SetPartnerEPS_");
bool ExtCopAddCriminalToKill(void* cop, void* criminal)
    asm("_ZN7CCopPed17AddCriminalToKillEP4CPed");
void ExtEventAcquaintancePedCtor(void* self, void* ped)
    asm("_ZN21CEventAcquaintancePedC2EP4CPed");
void ExtEventAcquaintancePedDtor(void* self)
    asm("_ZN21CEventAcquaintancePedD2Ev");
void ExtEventGroupAdd(void* group, void* event, bool persistent)
    asm("_ZN11CEventGroup3AddER6CEventb");
void* ExtFindPlayerPed(int32 id) asm("_Z13FindPlayerPedi");
void* ExtFindPlayerWanted(int32 id) asm("_Z16FindPlayerWantedi");
bool ExtCanCopJoinPursuit(const void* wanted, void* cop)
    asm("_ZNK7CWanted17CanCopJoinPursuitEP7CCopPed");
int32 ExtGetCurrentEventType(const void* handler)
    asm("_ZNK13CEventHandler19GetCurrentEventTypeEv");
void ExtTaskManagerSetTask(void* manager, void* task, int32 slot,
                           bool flag)
    asm("_ZN12CTaskManager7SetTaskEP5CTaskib");
void ExtInterestingEventsAdd(void* self, int32 type, void* entity)
    asm("_ZN18CInterestingEvents3AddENS_5ETypeEP7CEntity");
void ExtJoinCarWithRoadSystem(void* vehicle)
    asm("_ZN8CCarCtrl21JoinCarWithRoadSystemEP8CVehicle");
void ExtEnterCarAsPassengerCtor(void* self, void* vehicle,
                                int32 a, bool b)
    asm("_ZN31CTaskComplexEnterCarAsPassengerC1EP8CVehicleib");
void ExtEnterCarAsDriverCtor(void* self, void* vehicle)
    asm("_ZN28CTaskComplexEnterCarAsDriverC1EP8CVehicle");
void ExtLeaveCarCtor(void* self, void* vehicle, int32 a, int32 b,
                     bool c, bool d)
    asm("_ZN20CTaskComplexLeaveCarC1EP8CVehicleiibb");
void ExtSimpleCarDriveCtor(void* self, void* vehicle, void* utility,
                           bool flag)
    asm("_ZN19CTaskSimpleCarDriveC1EP8CVehicle"
        "P28CTaskUtilityLineUpPedWithCarb");
void ExtCarDriveMissionCtor(void* self, void* vehicle, void* entity,
                            int32 mission, int32 mode, float speed)
    asm("_ZN27CTaskComplexCarDriveMissionC1EP8CVehicleP7CEntityiif");
void ExtKillPedOnFootCtor(void* self, void* target, int32 duration,
                          uint32 ducking, uint32 timeToDuck,
                          uint32 percentage, int32 competence)
    asm("_ZN25CTaskComplexKillPedOnFootC1EP4CPedijjji");
void ExtGangDriveByCtor(void* self, void* entity, const void* pos,
                        float range, int8 a, int8 b, bool flag)
    asm("_ZN22CTaskSimpleGangDriveByC1EP7CEntityPK7CVectorfaab");
extern char loadMonitor[] asm("g_LoadMonitor");
extern char interestingEvents[] asm("g_InterestingEvents");
extern uint32 timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern float timerStep asm("_ZN6CTimer12ms_fTimeStepE");
// Weak: resolved from the original binary at integration; host
// tests link with this null instead of stubbing the vtable.
extern char vtEventHate[] asm("_ZTV25CEventAcquaintancePedHate")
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

const float* EntityPos(const void* entity) {
    const void* matrix = At<void*>(entity, 0x18);
    const uint8* base = matrix
        ? static_cast<const uint8*>(matrix) + 0x30
        : reinterpret_cast<const uint8*>(entity) + 0x8;
    return reinterpret_cast<const float*>(base);
}

float DistSq(const void* a, const void* b) {
    const float* pa = EntityPos(a);
    const float* pb = EntityPos(b);
    const float dx = pa[0] - pb[0];
    const float dy = pa[1] - pb[1];
    const float dz = pa[2] - pb[2];
    return dx * dx + dy * dy + dz * dz;
}

float Speed(const void* vehicle) {
    const float* v = &At<float>(vehicle, 0x68);
    return std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
}

bool InVehicle(const void* ped) {
    return At<uint8>(ped, 0x585) & 0x01;
}
void* MyVehicle(const void* ped) { return At<void*>(ped, 0x708); }
bool Alive(const void* ped) { return At<float>(ped, 0x6AC) > 0.0f; }

int32 SubTaskType(const CTask* task) { return task->GetTaskType(); }

// Inline list scan used by CreateNextSubTask/ControlSubTask
// (TERAMATI): last living list entry that is not the current
// criminal; no distance comparison here.
void* PickNextFromList(void* cop, const void* criminal) {
    void* candidate = nullptr;
    for (int32 i = 0; i < 5; ++i) {
        void* entry = At<void*>(cop, 0x998 + i * 8);
        if (entry && Alive(entry) && entry != criminal)
            candidate = entry;
    }
    return candidate;
}

// CEventAcquaintancePedHate built inline: base ctor, vtable
// overwritten, task type int16 at +0xE (TERAMATI).
struct HateEvent {
    alignas(8) char bytes[0x18];
    HateEvent(void* ped, int16 taskType) {
        ExtEventAcquaintancePedCtor(bytes, ped);
        At<void*>(bytes, 0) = vtEventHate + 0x10;
        At<int16>(bytes, 0xE) = taskType;
    }
    ~HateEvent() { ExtEventAcquaintancePedDtor(bytes); }
    void AddTo(void* ped) {
        ExtEventGroupAdd(At<uint8*>(ped, 0x538) + 0xC8, bytes,
                         false);
    }
};

CTask* MakeKillPedOnFoot(void* criminal) {
    void* mem = ExtTaskNew(0x50);
    ExtKillPedOnFootCtor(mem, criminal, -1, 0, 0, 0, 1);
    return static_cast<CTask*>(mem);
}
CTask* MakeSimpleCarDrive(void* vehicle) {
    void* mem = ExtTaskNew(0x78);
    ExtSimpleCarDriveCtor(mem, vehicle, nullptr, false);
    return static_cast<CTask*>(mem);
}
CTask* MakeGangDriveBy(void* entity) {
    void* mem = ExtTaskNew(0x60);
    ExtGangDriveByCtor(mem, entity, nullptr, 70.0f, 0x46, 8,
                       false);
    return static_cast<CTask*>(mem);
}

} // namespace

CTaskComplexKillCriminal::CTaskComplexKillCriminal(CPed* criminal,
                                                   bool randomise)
    : m_pCriminal(criminal),
      m_pCopPed(nullptr),
      m_timeToGetOutOfCar(3.0f),
      m_bRandomise(randomise),
      m_bIAmFinished(false),
      m_bCantGetInCar(false),
      m_bSetUp(false) {
    // m_origDrivingMode/m_origMission/m_origCruiseSpeed are
    // deliberately not initialised (quirk, TERAMATI).
    if (!criminal)
        return;
    if (ExtIsPlayer(criminal)) {
        m_pCriminal = nullptr;
        return;
    }
    const int32 pedType = At<int32>(criminal, 0x720);
    if (pedType <= 0x13 && ((1u << pedType) & 0x000C0040u)) {
        m_pCriminal = nullptr;
        return;
    }
    if (pedType > 0x17 || At<uint8>(criminal, 0x548) == 2) {
        m_pCriminal = nullptr;
        return;
    }
    ExtRegisterReference(criminal,
                         reinterpret_cast<void**>(&m_pCriminal));
}

CTaskComplexKillCriminal::~CTaskComplexKillCriminal() {
    if (m_pCriminal)
        ExtCleanUpOldReference(
            m_pCriminal, reinterpret_cast<void**>(&m_pCriminal));
    void* cop = m_pCopPed;
    if (!cop)
        return;
    At<uint32>(cop, 0x6B8) = timerMs;
    At<uint64>(cop, 0x584) &= ~0x4000000000ull;
    At<float>(cop, 0x978) = 1.0f;
    void* vehicle = MyVehicle(cop);
    if (vehicle) {
        At<int16>(vehicle, 0x618) = 0;
        At<uint64>(vehicle, 0x568) &= ~0x4000000000ull;
        if (At<void*>(vehicle, 0x5A0) == cop) {
            At<uint8>(vehicle, 0x4E9) = 2;
            At<uint8>(vehicle, 0x4EA) = 1;
            At<uint8>(vehicle, 0x500) = 10;
            if ((At<uint8>(vehicle, 0x5A) & 0xF8) != 0x10)
                ExtJoinCarWithRoadSystem(MyVehicle(cop));
            vehicle = MyVehicle(cop);
            At<uint64>(vehicle, 0x568) &= ~0x800000000000ull;
        }
    }
    ExtCleanUpOldReference(cop,
                           reinterpret_cast<void**>(&m_pCopPed));
}

CTask* CTaskComplexKillCriminal::Clone() const {
    void* mem = ExtTaskNew(0x38);
    return ::new (mem) CTaskComplexKillCriminal(m_pCriminal, false);
}

int32 CTaskComplexKillCriminal::GetTaskType() const { return 1105; }

bool CTaskComplexKillCriminal::MakeAbortable(CPed* ped,
                                             int32 priority,
                                             const CEvent* event) {
    if (event) {
        // Event vtable slots 2 (type) and 11 (source entity),
        // called through the vtable in the original (TERAMATI).
        using TypeFn = int32 (*)(const void*);
        using SourceFn = void* (*)(const void*);
        void** vtable = At<void**>(event, 0);
        const int32 type =
            reinterpret_cast<TypeFn>(vtable[2])(event);
        void* source =
            reinterpret_cast<SourceFn>(vtable[11])(event);
        if (m_pCriminal && source == m_pCriminal) {
            if (type == 9 || type == 15 || type == 31 ||
                type == 36 || type == 41 || type == 73)
                goto refuse;
        } else {
            if (type == 73 || type == 36)
                goto refuse;
            if (type == 9 || type == 15 || type == 31 ||
                type == 41) {
                source =
                    reinterpret_cast<SourceFn>(vtable[11])(event);
                if (!source)
                    goto refuse;
                source =
                    reinterpret_cast<SourceFn>(vtable[11])(event);
                if ((At<uint8>(source, 0x5A) & 0x07) != 3)
                    goto refuse;
                source =
                    reinterpret_cast<SourceFn>(vtable[11])(event);
                if (ExtIsPlayer(source))
                    goto refuse;
                if (!m_pCopPed)
                    goto refuse;
                source =
                    reinterpret_cast<SourceFn>(vtable[11])(event);
                const bool added =
                    ExtCopAddCriminalToKill(m_pCopPed, source);
                // Original ORs the type with 0x20 before this
                // compare, so only types 9 and 41 pass (quirk).
                if ((type | 0x20) != 41 || !added)
                    goto refuse;
                if (m_pCriminal &&
                    DistSq(m_pCriminal, ped) >= 625.0f)
                    goto refuse;
                source =
                    reinterpret_cast<SourceFn>(vtable[11])(event);
                ChangeTarget(static_cast<CPed*>(source));
                goto refuse;
            }
        }
    }
    return m_pSubTask->MakeAbortable(ped, priority, event);
refuse:
    At<int32>(const_cast<CEvent*>(event), 0x8) += 1;
    return false;
}

bool CTaskComplexKillCriminal::ChangeTarget(CPed* criminal) {
    if (m_pCriminal == criminal)
        return true;
    if (!criminal || !Alive(criminal))
        return false;
    if (m_pCriminal && InVehicle(m_pCriminal))
        return false;
    if (m_pSubTask && SubTaskType(m_pSubTask) == 1000 &&
        !m_pSubTask->MakeAbortable(criminal, 1, nullptr))
        return false;
    void* cop = m_pCopPed; // dereferenced unchecked (TERAMATI)
    bool listed = false;
    for (int32 i = 0; i < 5; ++i) {
        void* entry = At<void*>(cop, 0x998 + i * 8);
        if (entry == criminal && Alive(criminal)) {
            listed = true;
            break;
        }
    }
    if (!listed)
        return false;
    if (m_pCriminal)
        ExtCleanUpOldReference(
            m_pCriminal, reinterpret_cast<void**>(&m_pCriminal));
    m_pCriminal = criminal;
    ExtRegisterReference(criminal,
                         reinterpret_cast<void**>(&m_pCriminal));
    void* partner = At<void*>(cop, 0x990);
    if (partner && InVehicle(partner)) {
        void* task = ExtFindTaskByType(At<void*>(partner, 0x538),
                                       1105);
        if (task)
            static_cast<CTaskComplexKillCriminal*>(task)
                ->ChangeTarget(criminal);
    }
    m_bIAmFinished = false;
    return true;
}

CTask* CTaskComplexKillCriminal::CreateSubTask(int32 type,
                                               CPed* ped,
                                               bool force) const {
    if (!force && m_pSubTask && SubTaskType(m_pSubTask) == type)
        return m_pSubTask;
    switch (type) {
    case 700: {
        void* mem = ExtTaskNew(0x70);
        ExtEnterCarAsPassengerCtor(mem, MyVehicle(ped), 0, false);
        return static_cast<CTask*>(mem);
    }
    case 701: {
        void* mem = ExtTaskNew(0x70);
        ExtEnterCarAsDriverCtor(mem, MyVehicle(ped));
        return static_cast<CTask*>(mem);
    }
    case 704: {
        void* mem = ExtTaskNew(0x50);
        ExtLeaveCarCtor(mem, MyVehicle(ped), 0, 0, true, false);
        return static_cast<CTask*>(mem);
    }
    case 709:
        return MakeSimpleCarDrive(MyVehicle(ped));
    case 724: {
        void* vehicle = MyVehicle(ped);
        if (!vehicle)
            return nullptr;
        void* mem = ExtTaskNew(0x48);
        if (InVehicle(m_pCriminal) && MyVehicle(m_pCriminal)) {
            void* criminalVehicle = MyVehicle(m_pCriminal);
            const int32 mission =
                At<int32>(vehicle, 0x734) == 9 ? 0x35 : 0x12;
            ExtCarDriveMissionCtor(
                mem, vehicle, criminalVehicle, mission, 2,
                static_cast<float>(
                    At<uint8>(criminalVehicle, 0x500)) +
                    10.0f);
        } else {
            ExtCarDriveMissionCtor(mem, vehicle, m_pCriminal,
                                   0x37, 2, 20.0f);
        }
        return static_cast<CTask*>(mem);
    }
    case 1000: {
        CTask* task = MakeKillPedOnFoot(m_pCriminal);
        ExtSetCurrentWeapon(ped, 22);
        return task;
    }
    case 1022: {
        CTask* task = MakeGangDriveBy(m_pCriminal);
        ExtSetCurrentWeapon(ped, 22);
        return task;
    }
    case 1302:
        if (m_pCriminal)
            ExtSetPedDefaultDecisionMaker(m_pCriminal);
        return nullptr;
    default:
        return nullptr;
    }
}

CPed* CTaskComplexKillCriminal::FindNextCriminalToKill(
    CPed* ped, bool ignoreCurrent) {
    float bestDistSq = 0.0f;
    if (!ignoreCurrent && m_pCriminal && Alive(m_pCriminal))
        bestDistSq = DistSq(m_pCriminal, ped);
    void* cop = m_pCopPed; // dereferenced unchecked (TERAMATI)
    void* candidate = nullptr;
    for (int32 i = 0; i < 5; ++i) {
        void* entry = At<void*>(cop, 0x998 + i * 8);
        if (!entry || !Alive(entry) || entry == m_pCriminal)
            continue;
        const float distSq = DistSq(entry, ped);
        // bestDistSq is never updated in the original (quirk):
        // every candidate closer than the current criminal
        // (or any candidate when bestDistSq is 0) replaces
        // the previous pick.
        if (distSq < bestDistSq || bestDistSq == 0.0f)
            candidate = entry;
    }
    return static_cast<CPed*>(candidate);
}

CTask* CTaskComplexKillCriminal::CreateFirstSubTask(CPed* ped) {
    CTask* result = nullptr;
    if (!m_pCriminal || ExtIsPlayer(m_pCriminal))
        return nullptr;
    void* player = ExtFindPlayerPed(-1);
    if (At<int32>(At<void*>(player, 0x540), 0x2C) != 0)
        return nullptr;
    if (At<uint8>(loadMonitor, 0x1C) == 0)
        return nullptr;
    if (At<int32>(ped, 0x720) != 6)
        return nullptr;
    if (void* vehicle = MyVehicle(m_pCriminal)) {
        void* driver = At<void*>(vehicle, 0x5A0);
        if (driver && ExtIsPlayer(driver))
            return nullptr;
        vehicle = MyVehicle(m_pCriminal);
        for (int32 i = 0; i < At<uint8>(vehicle, 0x5EC); ++i) {
            void* passenger = At<void*>(vehicle, 0x5A8 + i * 8);
            if (passenger && ExtIsPlayer(passenger))
                return nullptr;
            vehicle = MyVehicle(m_pCriminal);
        }
    }
    m_pCopPed = reinterpret_cast<CCopPed*>(ped);
    ExtRegisterReference(ped,
                         reinterpret_cast<void**>(&m_pCopPed));
    if (m_bRandomise &&
        !(At<uint64>(m_pCriminal, 0x58C) & (1ull << 43))) {
        if (!InVehicle(m_pCriminal))
            return nullptr;
        void* vehicle = MyVehicle(m_pCriminal);
        if (!vehicle || !(At<uint8>(vehicle, 0x56E) & 0x08))
            return nullptr;
        const int32 roll = static_cast<int32>(
            static_cast<float>(std::rand() & 0xFFFF) *
            1.52587890625e-05f * 3.0f);
        if (roll != 0)
            return nullptr;
    }
    ExtCopAddCriminalToKill(ped, m_pCriminal);
    if (InVehicle(m_pCriminal))
        ExtSetPedDecisionMakerType(At<void*>(m_pCriminal, 0x538),
                                   6);
    void* cop = m_pCopPed;
    if (InVehicle(cop) && MyVehicle(cop)) {
        void* vehicle = MyVehicle(cop);
        void* driver = At<void*>(vehicle, 0x5A0);
        if (driver == ped) {
            At<uint8>(ped, 0x9C0) = 1;
            void* partner = At<void*>(cop, 0x990);
            if (!partner)
                goto partnerSearch;
            {
                HateEvent event(m_pCriminal, 1105);
                event.AddTo(partner);
            }
            goto chooseType;
        }
        if (driver && At<int32>(driver, 0x720) == 6) {
            ExtSetPartner(ped, driver);
            At<uint8>(At<void*>(MyVehicle(cop), 0x5A0), 0x9C0) = 1;
            cop = m_pCopPed;
        }
        {
            void* partner = At<void*>(cop, 0x990);
            if (!partner) {
                At<uint8>(ped, 0x9C0) = 1;
                if (m_pSubTask && SubTaskType(m_pSubTask) == 704) {
                    result = m_pSubTask;
                } else {
                    void* mem = ExtTaskNew(0x50);
                    ExtLeaveCarCtor(mem, MyVehicle(ped), 0, 0,
                                    true, false);
                    result = static_cast<CTask*>(mem);
                }
                if (result)
                    goto postCreate;
                goto chooseType;
            }
            if (!At<uint8>(partner, 0x9C0))
                goto chooseType;
            void* task =
                ExtFindTaskByType(At<void*>(partner, 0x538), 1105);
            if (!task ||
                At<void*>(task, 0x18) != m_pCriminal) {
                HateEvent event(m_pCriminal, 1105);
                event.AddTo(At<void*>(m_pCopPed, 0x990));
                return nullptr;
            }
            At<uint8>(ped, 0x9C0) = 0;
            At<uint64>(ped, 0x584) |= 0x20000000ull;
            goto chooseType;
        }
    partnerSearch : {
        void* vehicle = MyVehicle(cop);
        for (int32 i = 0; i < At<uint8>(vehicle, 0x5EC); ++i) {
            void* passenger = At<void*>(vehicle, 0x5A8 + i * 8);
            if (passenger && At<int32>(passenger, 0x720) == 6) {
                ExtSetPartner(ped, passenger);
                void* partner = At<void*>(m_pCopPed, 0x990);
                if (partner) {
                    HateEvent event(m_pCriminal, 1105);
                    event.AddTo(partner);
                }
                break;
            }
            vehicle = MyVehicle(cop);
        }
    }
        goto chooseType;
    }
    {
        void* partner = At<void*>(cop, 0x990);
        if (!partner || !Alive(partner))
            At<uint8>(ped, 0x9C0) = 1;
    }
    result = CreateSubTask(1000, ped, false);
    goto postCreate;
chooseType:
    if (InVehicle(m_pCriminal) && MyVehicle(m_pCriminal))
        result = CreateSubTask(
            At<uint8>(ped, 0x9C0) ? 724 : 709, ped, false);
    else
        result = CreateSubTask(1000, ped, false);
postCreate:
    if (MyVehicle(ped) && At<uint8>(ped, 0x9C0)) {
        void* vehicle = MyVehicle(ped);
        m_origDrivingMode = At<int8>(vehicle, 0x4E9);
        m_origMission = At<int8>(MyVehicle(ped), 0x4EA);
        m_bSetUp = true;
        m_origCruiseSpeed = At<uint8>(MyVehicle(ped), 0x500);
    }
    if (void* vehicle = MyVehicle(m_pCriminal)) {
        if (!(At<uint8>(vehicle, 0x56E) & 0x08))
            goto finish;
        if (At<uint8>(vehicle, 0x5E8) == 0) {
            if (std::rand() & 1) {
                ExtGiveWeapon(m_pCriminal, 22, 1000, true);
                ExtSetCurrentWeapon(m_pCriminal, 22);
            }
            goto finish;
        }
        ExtGiveWeapon(m_pCriminal, 22, 1000, true);
        ExtSetCurrentWeapon(m_pCriminal, 22);
        vehicle = MyVehicle(m_pCriminal);
        {
            for (int32 i = 0; i < At<uint8>(vehicle, 0x5EC);
                 ++i) {
                void* passenger =
                    At<void*>(vehicle, 0x5A8 + i * 8);
                if (passenger) {
                    ExtGiveWeapon(passenger, 22, 1000, true);
                    ExtSetCurrentWeapon(passenger, 22);
                    ExtCopAddCriminalToKill(m_pCopPed, passenger);
                }
                vehicle = MyVehicle(m_pCriminal);
            }
        }
    } else if (std::rand() & 1) {
        ExtGiveWeapon(m_pCriminal, 22, 1000, true);
        ExtSetCurrentWeapon(m_pCriminal, 22);
        HateEvent event(ped, 1000);
        event.AddTo(m_pCriminal);
    }
finish:
    At<uint32>(ped, 0x6B8) = timerMs + 300000;
    At<uint64>(ped, 0x584) |= 0x4000000000ull;
    At<float>(ped, 0x978) = 0.3f;
    if (void* vehicle = MyVehicle(ped)) {
        At<int16>(vehicle, 0x618) = static_cast<int16>(0xFF);
        At<uint64>(MyVehicle(ped), 0x568) |= 0x4000000000ull;
        if (MyVehicle(ped) && InVehicle(ped))
            At<uint64>(MyVehicle(ped), 0x568) |=
                0x800000000000ull;
    }
    ExtInterestingEventsAdd(interestingEvents, 25, ped);
    return result;
}

CTask* CTaskComplexKillCriminal::CreateNextSubTask(CPed* ped) {
    void* partner = At<void*>(m_pCopPed, 0x990);
    CTask* result = nullptr;
    int32 flag = 0; // w21 in the original
    const int32 subType = SubTaskType(m_pSubTask);
    if (subType > 703) {
        if (subType == 704)
            goto leaveCarDone;
        if (subType == 1000)
            goto killDone;
        if (subType != 1022)
            return nullptr;
        if (At<uint8>(m_pCopPed, 0x9C0))
            return CreateSubTask(724, ped, false);
        goto carDriveCheck;
    }
    if (subType == 700)
        goto enterPassengerDone;
    if (subType != 701)
        return nullptr;
    // 701: enter car as driver finished.
    if (!InVehicle(ped))
        goto cantGetInCar;
    if (!partner || !Alive(partner)) {
        flag = 1;
    } else {
        flag = InVehicle(partner) ? 1 : 0;
    }
    if (m_bIAmFinished)
        goto pickNext;
    if (!m_pCriminal || !Alive(m_pCriminal))
        goto pickNext;
    if (InVehicle(m_pCriminal) && MyVehicle(m_pCriminal))
        goto flagCheck;
    if (!MyVehicle(ped))
        goto killCheck;
    if (DistSq(MyVehicle(ped), m_pCriminal) <= 625.0f)
        goto killCheck;
flagCheck:
    if (flag)
        return CreateSubTask(724, ped, false);
    goto carDriveCheck;
enterPassengerDone:
    if (InVehicle(ped))
        goto carDriveCheck;
cantGetInCar:
    m_bCantGetInCar = true;
    if (m_bIAmFinished)
        goto finishedCheck;
    if (m_pCriminal && Alive(m_pCriminal))
        goto killCheck;
    goto finishedCheck;
leaveCarDone:
    if (!MyVehicle(ped) || m_bCantGetInCar)
        goto killCheck;
    if (!m_bIAmFinished) {
        if (m_pCriminal && Alive(m_pCriminal) &&
            !(InVehicle(m_pCriminal) && MyVehicle(m_pCriminal)) &&
            DistSq(ped, m_pCriminal) <= 625.0f)
            goto killCheck;
    }
    if (m_pSubTask && SubTaskType(m_pSubTask) == 701)
        return m_pSubTask;
    {
        void* mem = ExtTaskNew(0x70);
        ExtEnterCarAsDriverCtor(mem, MyVehicle(ped));
        return static_cast<CTask*>(mem);
    }
killDone:
    if (m_pCriminal && Alive(m_pCriminal)) {
        if (ChangeTarget(m_pCriminal))
            goto makeKill;
    } else {
        void* candidate = PickNextFromList(m_pCopPed, m_pCriminal);
        if (candidate && ChangeTarget(
                             static_cast<CPed*>(candidate)))
            goto makeKill;
    }
    {
        int32 type;
        if (m_bCantGetInCar || !MyVehicle(ped)) {
            type = 1302;
        } else if (At<uint8>(m_pCopPed, 0x9C0)) {
            type = 701;
        } else if (!partner || !Alive(partner)) {
            At<uint8>(m_pCopPed, 0x9C0) = 1;
            ExtSetPartner(m_pCopPed, nullptr);
            type = 701;
        } else {
            type = 700;
        }
        result = CreateSubTask(type, ped, false);
        m_bIAmFinished = true;
        return result;
    }
pickNext: {
    void* candidate = PickNextFromList(m_pCopPed, m_pCriminal);
    if (candidate) {
        if (ChangeTarget(static_cast<CPed*>(candidate)))
            goto makeKill;
        if (InVehicle(ped) && MyVehicle(ped))
            At<uint64>(MyVehicle(ped), 0x568) &=
                ~0x800000000000ull;
    } else if (InVehicle(ped) && MyVehicle(ped)) {
        At<uint64>(MyVehicle(ped), 0x568) &= ~0x800000000000ull;
    }
}
    if (flag)
        goto finishedCheck;
    goto carDriveCheck;
killCheck:
    if (m_pSubTask && SubTaskType(m_pSubTask) == 1000)
        return m_pSubTask;
makeKill:
    result = MakeKillPedOnFoot(m_pCriminal);
    ExtSetCurrentWeapon(ped, 22);
    return result;
finishedCheck:
    if (m_pSubTask && SubTaskType(m_pSubTask) == 1302)
        return m_pSubTask;
    if (m_pCriminal)
        ExtSetPedDefaultDecisionMaker(m_pCriminal);
    return nullptr;
carDriveCheck:
    if (m_pSubTask && SubTaskType(m_pSubTask) == 709)
        return m_pSubTask;
    return MakeSimpleCarDrive(MyVehicle(ped));
}

CTask* CTaskComplexKillCriminal::ControlSubTask(CPed* ped) {
    CTask* subTask = m_pSubTask;
    int32 type = 200;
    float criminalVehicleFloat = 0.0f; // s8 in the original
    void* partner = nullptr;
    if (m_pCriminal) {
        if (ExtIsPlayer(m_pCriminal))
            return nullptr;
        const int32 pedType = At<int32>(m_pCriminal, 0x720);
        if (pedType <= 0x13 && ((1u << pedType) & 0x000C0040u))
            return nullptr;
        if (pedType > 0x17 ||
            At<uint8>(m_pCriminal, 0x548) == 2)
            return nullptr;
    }
    {
        void* player = ExtFindPlayerPed(-1);
        if (At<int32>(At<void*>(player, 0x540), 0x2C) != 0 &&
            ExtCanCopJoinPursuit(ExtFindPlayerWanted(-1), ped)) {
            const bool abortable =
                m_pSubTask->MakeAbortable(ped, 1, nullptr);
            if (At<uint8>(loadMonitor, 0x1C) == 0 || abortable)
                return nullptr;
        } else if (At<uint8>(loadMonitor, 0x1C) == 0) {
            return nullptr;
        }
    }
    partner = At<void*>(m_pCopPed, 0x990);
    if (!At<uint8>(m_pCopPed, 0x9C0)) {
        if (!(partner && Alive(partner))) {
            At<uint8>(m_pCopPed, 0x9C0) = 1;
            ExtSetPartner(m_pCopPed, nullptr);
            type = 200;
            if (InVehicle(ped) && !MyVehicle(ped))
                type = 704;
        }
    }
    if (!Alive(ped))
        goto finished;
    if (!m_pCriminal || !Alive(m_pCriminal))
        goto criminalDead;
    if (!At<uint8>(m_pCopPed, 0x9C0)) {
        if (!InVehicle(partner) &&
            !ExtFindTaskByType(At<void*>(partner, 0x538), 701)) {
            type = 1000;
            goto vehicleCheck;
        }
        if (!MyVehicle(ped)) {
            type = 1000;
            goto criminalVehicleCheck;
        }
        if (m_bCantGetInCar) {
            type = 1000;
            goto vehicleCheck;
        }
        if (InVehicle(ped)) {
            type = 709;
            if (InVehicle(partner) &&
                std::sqrt(DistSq(m_pCriminal, MyVehicle(ped))) <
                    60.0f)
                type = 1022;
            goto vehicleCheck;
        }
        type = 700;
        goto vehicleCheck;
    }
    if (MyVehicle(ped) && InVehicle(ped))
        At<uint64>(MyVehicle(ped), 0x568) |= 0x800000000000ull;
    if (!InVehicle(m_pCriminal) || !MyVehicle(m_pCriminal)) {
        if (InVehicle(ped) && MyVehicle(ped)) {
            const float distSq =
                DistSq(m_pCriminal, MyVehicle(ped));
            const int32 partnerInVehicle =
                (partner && Alive(partner))
                    ? (InVehicle(partner) ? 1 : 0)
                    : 1;
            if (distSq > 225.0f) {
                if (partnerInVehicle != 0)
                    type = 724;
            } else {
                void* vehicle = MyVehicle(ped);
                const float threshold =
                    At<int32>(vehicle, 0x734) == 9 ? 5.0f : 16.0f;
                if (distSq >= threshold &&
                    (At<uint8>(vehicle, 0x4EA) & 0xFE) != 0x36)
                    type = 1000;
            }
            goto vehicleCheck;
        }
        if (m_bCantGetInCar)
            goto vehicleMission;
        if (!MyVehicle(ped))
            goto criminalVehicleCheck;
        if (DistSq(m_pCriminal, ped) <= 625.0f &&
            DistSq(MyVehicle(ped), ped) <= 250.0f)
            goto vehicleMission;
        {
            CPed* next = FindNextCriminalToKill(ped, false);
            if (next && ChangeTarget(next)) {
                type = 1000;
            } else {
                type = 701;
            }
            goto vehicleCheck;
        }
    }
    criminalVehicleFloat =
        At<float>(MyVehicle(m_pCriminal), 0x634);
    if (!InVehicle(ped) || !MyVehicle(ped)) {
        if (Speed(MyVehicle(m_pCriminal)) >= 0.2f) {
            if (!MyVehicle(ped) || m_bCantGetInCar ||
                SubTaskType(m_pSubTask) == 701 ||
                SubTaskType(m_pSubTask) == 700)
                goto hateCheck;
            if (DistSq(MyVehicle(m_pCriminal), MyVehicle(ped)) <=
                    400.0f &&
                Speed(MyVehicle(m_pCriminal)) < 0.2f)
                goto hateCheck;
            type = At<uint8>(m_pCopPed, 0x9C0) ? 701 : 700;
            goto hateOrMission;
        }
        if (DistSq(m_pCriminal, ped) < 36.0f)
            goto hateEvent;
        if (!partner || InVehicle(partner) ||
            DistSq(m_pCriminal, partner) >= 36.0f)
            goto hateCheck;
        goto hateEvent;
    }
    {
        const int32 currentType = SubTaskType(m_pSubTask);
        if (currentType == 724 || currentType == 1022) {
            if (Speed(MyVehicle(m_pCriminal)) >= 0.12f) {
                m_timeToGetOutOfCar = 1.0f;
                goto hateOrMission;
            }
            m_timeToGetOutOfCar += timerStep / -50.0f;
            if (m_timeToGetOutOfCar > 0.0f)
                goto hateCheck;
            if (ExtGetCurrentEventType(
                    At<uint8*>(m_pCriminal, 0x538) + 0x68) == 36)
                goto hateCheck;
            if (DistSq(MyVehicle(m_pCriminal), MyVehicle(ped)) >=
                225.0f)
                goto hateCheck;
            {
                CPed* next = FindNextCriminalToKill(ped, false);
                type = 1000;
                if (!next)
                    goto hateCheck;
                ChangeTarget(next);
                goto hateOrMission;
            }
        }
        if (currentType != 709)
            goto hateCheck;
        if (partner && Alive(partner) && !InVehicle(partner))
            goto hateCheck;
        type = 724;
        goto hateOrMission;
    }
criminalDead:
    if (SubTaskType(m_pSubTask) == 1000)
        goto criminalVehicleCheck;
    {
        void* candidate = PickNextFromList(m_pCopPed, m_pCriminal);
        if (candidate &&
            ChangeTarget(static_cast<CPed*>(candidate)))
            goto criminalVehicleCheck;
    }
    if (SubTaskType(m_pSubTask) == 700 ||
        SubTaskType(m_pSubTask) == 701)
        goto criminalVehicleCheck;
    if (MyVehicle(ped) && InVehicle(ped) && !m_bCantGetInCar) {
        type = At<uint8>(m_pCopPed, 0x9C0) ? 701 : 700;
        goto criminalVehicleCheck;
    }
    if (InVehicle(ped) && SubTaskType(m_pSubTask) == 709 &&
        partner && Alive(partner) && !InVehicle(partner))
        goto criminalVehicleCheck;
    goto finished;
finished:
    type = 1302;
criminalVehicleCheck:
    if (m_pCriminal && InVehicle(m_pCriminal) &&
        MyVehicle(m_pCriminal) &&
        At<uint8>(MyVehicle(m_pCriminal), 0x5E8) != 0 &&
        std::sqrt(DistSq(MyVehicle(m_pCriminal), ped)) < 60.0f) {
        void* vehicle = MyVehicle(m_pCriminal);
        for (int32 i = 0; i < At<uint8>(vehicle, 0x5EC); ++i) {
            void* passenger = At<void*>(vehicle, 0x5A8 + i * 8);
            if (passenger && InVehicle(passenger) &&
                !ExtFindTaskByType(At<void*>(passenger, 0x538),
                                   1022)) {
                CTask* task = MakeGangDriveBy(ped);
                ExtTaskManagerSetTask(
                    At<uint8*>(passenger, 0x538) + 0x8, task, 3,
                    false);
            }
            vehicle = MyVehicle(m_pCriminal);
        }
    }
    goto applyType;
hateCheck:
    if (criminalVehicleFloat >= 250.0f)
        goto vehicleMission;
    goto hateEvent;
hateOrMission:
    if (criminalVehicleFloat < 250.0f)
        goto hateEvent;
    goto vehicleMission;
hateEvent: {
    HateEvent event(
        ped, At<float>(MyVehicle(m_pCriminal), 0x634) < 250.0f
                 ? static_cast<int16>(704)
                 : static_cast<int16>(1030));
    event.AddTo(m_pCriminal);
    ExtSetPedDefaultDecisionMaker(m_pCriminal);
    void* vehicle = MyVehicle(m_pCriminal);
    void* driver = At<void*>(vehicle, 0x5A0);
    if (driver && driver != m_pCriminal && !ExtIsPlayer(driver))
        event.AddTo(driver);
    vehicle = MyVehicle(m_pCriminal);
    for (int32 i = 0; i < At<uint8>(vehicle, 0x5EC); ++i) {
        void* passenger = At<void*>(vehicle, 0x5A8 + i * 8);
        if (passenger && passenger != m_pCriminal &&
            !ExtIsPlayer(passenger)) {
            event.AddTo(passenger);
            ExtSetPedDefaultDecisionMaker(passenger);
        }
        vehicle = MyVehicle(m_pCriminal);
    }
}
    goto vehicleMission;
vehicleCheck:
    if (!MyVehicle(ped))
        goto criminalVehicleCheck;
    goto vehicleMissionBody;
vehicleMission:
    if (!MyVehicle(ped))
        goto criminalVehicleCheck;
vehicleMissionBody:
    if (At<int32>(MyVehicle(ped), 0x734) == 9) {
        const int32 currentType = SubTaskType(m_pSubTask);
        bool setMission = false;
        if (currentType == 724) {
            if (type == 1022) {
                setMission = true;
            } else if (type == 200 || type == 724) {
                if (std::sqrt(DistSq(m_pCriminal,
                                     MyVehicle(ped))) < 60.0f) {
                    type = 1022;
                    setMission = true;
                }
            }
        } else if (type == 1022 || currentType == 1022) {
            setMission = true;
        }
        if (setMission) {
            void* vehicle = MyVehicle(ped);
            At<uint8>(vehicle, 0x5A) =
                static_cast<uint8>(
                    (At<uint8>(vehicle, 0x5A) & 0x07) | 0x18);
            void* target;
            if (InVehicle(m_pCriminal) &&
                MyVehicle(m_pCriminal)) {
                At<uint8>(MyVehicle(ped), 0x4EA) = 0x35;
                At<uint8>(MyVehicle(ped), 0x500) = static_cast<uint8>(
                    At<uint8>(MyVehicle(m_pCriminal), 0x500) + 10);
                target = MyVehicle(m_pCriminal);
            } else {
                At<uint8>(MyVehicle(ped), 0x4EA) = 0x37;
                At<uint8>(MyVehicle(ped), 0x500) = 20;
                target = m_pCriminal;
            }
            vehicle = MyVehicle(ped);
            At<float>(vehicle, 0x4F8) =
                static_cast<float>(At<uint8>(vehicle, 0x500));
            At<uint8>(MyVehicle(ped), 0x4E9) = 2;
            At<void*>(MyVehicle(ped), 0x550) = target;
        }
    }
    goto criminalVehicleCheck;
applyType:
    if (type == 200)
        return subTask;
    if (!m_pSubTask->MakeAbortable(ped, 1, nullptr))
        return subTask;
    return CreateSubTask(type, ped, false);
}
