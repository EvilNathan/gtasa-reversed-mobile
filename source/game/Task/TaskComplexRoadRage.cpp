#include "TaskComplexRoadRage.h"

#include <cstdlib>

#include "TaskComplexDestroyCar.h"      // already reversed (1003)
#include "TaskComplexKillPedOnFoot.h"   // already reversed (1000)
#include "TaskComplexLeaveCar.h"        // already reversed (704)
#include "TaskComplexTurnToFaceEntityOrCoord.h" // reversed (920)
#include "TaskSimpleAchieveHeading.h"   // heading statics (920)

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw field offsets:
// entity +0x08 inline position (matrix ptr at +0x18, position
// at matrix+0x30), vehicle +0x32 int16 model index, +0x4EA /
// +0x500 bytes written when the 701 subtask finishes (names
// BELUM TERBUKTI); ped +0x584 flag qword (bit 8 = in vehicle,
// byte +0x585 bit 0 the same flag), +0x708 vehicle ptr,
// +0x720 int32 ped type (6 and the gang range 7..16 tested),
// +0x730 weapon slots (0x20 stride, type int at +0x00),
// +0x8DC current weapon slot int8. Model info:
// ms_modelInfoPtrs[modelIndex] +0x30 col model ptr, its
// +0x24 float is the bounding radius (INFERENSI, same chain
// other reversed tasks read). The 907/1000/1003 constructions
// were inlined in the original; 1000/1003 go through the
// already-reversed constructors with the same arguments,
// 907 is built field by field below.

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void ExtGiveDelayedWeapon(void* ped, int32 weapon, uint32 ammo)
    asm("_ZN4CPed17GiveDelayedWeaponE11eWeaponTypej");
void ExtSetCurrentWeapon(void* ped, int32 weapon)
    asm("_ZN4CPed16SetCurrentWeaponE11eWeaponType");
void ExtInterestingEventsAdd(void* self, int32 type, void* entity)
    asm("_ZN18CInterestingEvents3AddENS_5ETypeEP7CEntity");
void ExtShakeFistCtor(void* self)
    asm("_ZN20CTaskSimpleShakeFistC1Ev");
void ExtEnterCarAsDriverCtor(void* self, void* vehicle)
    asm("_ZN28CTaskComplexEnterCarAsDriverC1EP8CVehicle");

extern char interestingEvents[] asm("g_InterestingEvents");
extern void* modelInfoPtrs[]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
// Weak vtable references for the inline-constructed 907
// subtask, so host tests link with these null instead of
// stubbing vtables (pattern from TaskComplexDestroyCar.cpp).
extern char vtSeekEntity[]
    asm("_ZTV22CTaskComplexSeekEntityI32"
        "CEntitySeekPosCalculatorStandardE")
    __attribute__((weak));
extern char vtSeekPosCalc[]
    asm("_ZTV32CEntitySeekPosCalculatorStandard")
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

void SetVTable(void* obj, char* vtable) {
    At<void*>(obj, 0) =
        vtable ? static_cast<void*>(vtable + 0x10) : nullptr;
}

using Self = CTaskComplexRoadRage;

bool InVehicle(const void* ped) {
    return At<uint8>(ped, 0x585) & 1;
}
void* PedVehicle(const void* ped) {
    return At<void*>(ped, 0x708);
}

// Entity position: matrix+0x30, or entity+0x08 when the
// matrix ptr is null (TERAMATI, inlined GetPosition).
const float* EntityPos(const void* entity) {
    const void* matrix = At<void*>(entity, 0x18);
    const uint8* base = static_cast<const uint8*>(
        matrix ? matrix : entity);
    return reinterpret_cast<const float*>(
        base + (matrix ? 0x30 : 0x08));
}
float DistSq(const void* a, const void* b) {
    const float* pa = EntityPos(a);
    const float* pb = EntityPos(b);
    const float dx = pa[0] - pb[0];
    const float dy = pa[1] - pb[1];
    const float dz = pa[2] - pb[2];
    return dx * dx + dy * dy + dz * dz;
}

// Inline CTaskComplexSeekEntity<Standard> construction
// (size 0x60; member names from TaskComplexSeekEntityAiming
// .cpp, DWARF TaskSeekEntity.h): m_pEntity=target vehicle,
// m_iMaxSeekTime=20000, m_iPeriod=1000,
// m_fTargetRadius=bounding radius + 1, m_fSlowDownDistance=2,
// m_fGoToPointDistance=0,
// m_fFollowNodeThresholdHeightChange=2, both timers zeroed,
// calculator vtable only (no members), m_iMoveState=6, flag
// byte low nibble 3 with the high nibble left as allocation
// garbage (quirk, TERAMATI). The radius is read before the
// allocation, as in the original.
CTask* MakeSeekEntity(void* targetVehicle) {
    const void* info =
        modelInfoPtrs[At<int16>(targetVehicle, 0x32)];
    const float radius =
        At<float>(At<void*>(info, 0x30), 0x24) + 1.0f;
    void* seek = ExtTaskNew(0x60);
    ExtTaskComplexCtor(seek);
    SetVTable(seek, vtSeekEntity);
    At<void*>(seek, 0x18) = targetVehicle;
    At<int32>(seek, 0x20) = 20000;
    At<int32>(seek, 0x24) = 1000;
    At<float>(seek, 0x28) = radius;
    At<float>(seek, 0x2C) = 2.0f;
    At<float>(seek, 0x30) = 0.0f;
    At<float>(seek, 0x34) = 2.0f;
    At<uint64>(seek, 0x38) = 0;
    At<uint16>(seek, 0x40) = 0;
    At<uint64>(seek, 0x44) = 0;
    At<uint16>(seek, 0x4C) = 0;
    SetVTable(static_cast<uint8*>(seek) + 0x50, vtSeekPosCalc);
    At<int32>(seek, 0x58) = 6;
    At<uint8>(seek, 0x5C) =
        static_cast<uint8>((At<uint8>(seek, 0x5C) & 0xF0) | 3);
    if (targetVehicle)
        ExtRegisterReference(targetVehicle,
                             &At<void*>(seek, 0x18));
    return static_cast<CTask*>(seek);
}

CTask* MakeEnterCarAsDriver(void* vehicle) {
    void* task = ExtTaskNew(0x70);
    ExtEnterCarAsDriverCtor(task, vehicle);
    return static_cast<CTask*>(task);
}

// (rand() & 0xFFFF) / 65536 * 100 truncated (TERAMATI
// constants 1/65536 and 100).
int32 RandPercent() {
    return static_cast<int32>(
        static_cast<float>(std::rand() & 0xFFFF) *
        (1.0f / 65536.0f) * 100.0f);
}

} // namespace

Self::CTaskComplexRoadRage(CPed* targetPed)
    : m_pTargetPed(targetPed) {
    if (m_pTargetPed)
        ExtRegisterReference(
            m_pTargetPed,
            reinterpret_cast<void**>(&m_pTargetPed));
}

Self::~CTaskComplexRoadRage() {
    if (m_pTargetPed)
        ExtCleanUpOldReference(
            m_pTargetPed,
            reinterpret_cast<void**>(&m_pTargetPed));
}

CTask* Self::Clone() const {
    return new Self(m_pTargetPed);
}

int32 Self::GetTaskType() const { return 1031; }

bool Self::MakeAbortable(CPed* ped, int32 priority,
                         const CEvent* event) {
    return m_pSubTask->MakeAbortable(ped, priority, event);
}

CTask* Self::CreateSubTask(int32 type, CPed* ped) const {
    if (!m_pTargetPed)
        return nullptr;
    switch (type) {
    case 302: { // CTaskSimpleShakeFist
        void* task = ExtTaskNew(0x20);
        ExtShakeFistCtor(task);
        return static_cast<CTask*>(task);
    }
    case 701: // CTaskComplexEnterCarAsDriver, own vehicle
        return MakeEnterCarAsDriver(PedVehicle(ped));
    case 704:
        return new CTaskComplexLeaveCar(
            static_cast<CVehicle*>(PedVehicle(ped)), 0, 0, true,
            false);
    case 907: { // seek the target's vehicle; on foot the
                // target is killed instead (TERAMATI)
        void* targetVehicle = PedVehicle(m_pTargetPed);
        if (!targetVehicle)
            return CreateSubTask(1000, ped);
        return MakeSeekEntity(targetVehicle);
    }
    case 920:
        return new CTaskComplexTurnToFaceEntityOrCoord(
            reinterpret_cast<CEntity*>(m_pTargetPed),
            CTaskSimpleAchieveHeading::
                ms_fHeadingChangeRateFrac,
            CTaskSimpleAchieveHeading::ms_fHeadingTolerance);
    case 1000:
        return new CTaskComplexKillPedOnFoot(m_pTargetPed, -1,
                                             0, 0, 0, 1);
    case 1003: { // destroy the target's vehicle; on foot the
                 // target is killed instead (TERAMATI)
        void* targetVehicle = PedVehicle(m_pTargetPed);
        if (!targetVehicle)
            return CreateSubTask(1000, ped);
        return new CTaskComplexDestroyCar(
            static_cast<CVehicle*>(targetVehicle), 0, 0, 0);
    }
    default:
        return nullptr;
    }
}

CTask* Self::CreateFirstSubTask(CPed* ped) {
    if (!m_pTargetPed || !PedVehicle(ped) || !InVehicle(ped) ||
        At<int32>(m_pTargetPed, 0x720) == 6)
        return nullptr;
    if (static_cast<uint32>(At<int32>(ped, 0x720) - 7) <= 9) {
        // Gang ped type: weapon 22 with 2000 ammo (TERAMATI).
        ExtGiveDelayedWeapon(ped, 22, 2000);
        ExtSetCurrentWeapon(ped, 22);
    } else if (RandPercent() <= 49) {
        const int32 roll = RandPercent();
        const int32 weapon = roll < 34 ? 5 : (roll < 67 ? 2 : 6);
        ExtGiveDelayedWeapon(ped, weapon, 1);
        ExtSetCurrentWeapon(ped, weapon);
    }
    ExtInterestingEventsAdd(interestingEvents, 18, ped);
    // Target still in a vehicle: leave own car first (704),
    // otherwise kill the target on foot (1000).
    return CreateSubTask(
        (At<uint64>(m_pTargetPed, 0x584) & 0x100) ? 704 : 1000,
        ped);
}

CTask* Self::CreateNextSubTask(CPed* ped) {
    if (!m_pTargetPed)
        return nullptr;
    int32 next;
    switch (m_pSubTask->GetTaskType()) {
    case 920:
        next = 302;
        break;
    case 302:
        next = 907;
        break;
    case 701: {
        void* vehicle = PedVehicle(ped);
        if (vehicle) {
            At<uint8>(vehicle, 0x4EA) = 1;
            At<uint8>(vehicle, 0x500) = 10;
        }
        next = 1302;
        break;
    }
    case 704:
        next = InVehicle(ped) ? 1302 : 920;
        break;
    case 907:
        next = 1000;
        if (InVehicle(m_pTargetPed) &&
            PedVehicle(m_pTargetPed)) {
            const int32 slot = At<int8>(ped, 0x8DC);
            if (At<int32>(ped, 0x730 + slot * 0x20) != 0)
                next = 1003;
        }
        break;
    case 1000:
    case 1003:
        next = 1302;
        break;
    default:
        return nullptr;
    }
    return CreateSubTask(next, ped);
}

CTask* Self::ControlSubTask(CPed* ped) {
    if (!m_pTargetPed) {
        // Result ignored; the subtask is kept (TERAMATI). No
        // null check on the subtask (quirk).
        m_pSubTask->MakeAbortable(ped, 0, nullptr);
        return m_pSubTask;
    }
    const int32 type = m_pSubTask->GetTaskType();
    if (type == 1003) {
        if (!InVehicle(m_pTargetPed))
            return CreateSubTask(1000, ped);
        if (!PedVehicle(ped))
            return m_pSubTask;
        // 400 = 20^2 (TERAMATI constant). Written as
        // !(dist > 400) so a NaN distance keeps the subtask,
        // matching the original fcmp/b.le (quirk).
        if (!(DistSq(m_pTargetPed, ped) > 400.0f))
            return m_pSubTask;
        return MakeEnterCarAsDriver(PedVehicle(ped));
    }
    if (type == 1000) {
        if (!PedVehicle(ped))
            return m_pSubTask;
        if (!(DistSq(m_pTargetPed, ped) > 400.0f))
            return m_pSubTask;
        return MakeEnterCarAsDriver(PedVehicle(ped));
    }
    return m_pSubTask;
}
