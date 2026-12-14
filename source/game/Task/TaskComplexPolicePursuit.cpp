#include "TaskComplexPolicePursuit.h"

#include <cfloat>
#include <cstddef>
#include <new>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw field offsets:
// entity +0x08 position (when no matrix), +0x18 matrix ptr
// (position at matrix+0x30), +0x32 model index (int16);
// ped +0x538 intelligence ptr (event group at +0xC8 inside
// it), +0x54C ped state, +0x584 ped flags (bit8 in-vehicle,
// bit11 hit-something-last-frame, bit21 stay-in-same-place;
// names INFERENSI from Peds/Ped.h CPedFlags order), +0x6AC
// health, +0x6D8 ground physical, +0x708 my vehicle,
// +0x730 weapon slots (0x20 each, type at +0), +0x8DC
// current weapon slot (int8); vehicle +0x68 move speed;
// model info +0x30 col model, col model +0x24 bound radius
// (INFERENSI names); wanted +0x2C wanted level;
// CWorld::Players stride 0x1D8, player ped at +0.
//
// Quirks preserved (TERAMATI): MakeAbortable/ControlSubTask
// dereference m_pSubTask with no null check; ClearPursuit
// and SetWeapon never touch `this` (ControlSubTask even
// passes the subtask as SetWeapon's this); Clone does not
// copy the flags/cop/player; CreateSubTask(907) dereferences
// ped->m_pMyVehicle with no null check and leaves several
// seek-task fields untouched, as does the 1101 arrest task
// (+0x18/+0x28/+0x30); PersistPursuit may call
// CCullZones::NoPolice() twice.

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void* ExtFindPlayerPed(int32 id) asm("_Z13FindPlayerPedi");
void* ExtFindPlayerWanted(int32 id) asm("_Z16FindPlayerWantedi");
bool ExtSetPursuitCop(void* wanted, void* cop)
    asm("_ZN7CWanted13SetPursuitCopEP7CCopPed");
void ExtRemovePursuitCop(void* wanted, void* cop)
    asm("_ZN7CWanted16RemovePursuitCopEP7CCopPed");
void ExtRemoveExcessPursuitCops(void* wanted)
    asm("_ZN7CWanted23RemoveExcessPursuitCopsEv");
bool ExtIsInPursuit(void* wanted, void* cop)
    asm("_ZN7CWanted11IsInPursuitEP7CCopPed");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
bool ExtNoPolice() asm("_ZN10CCullZones8NoPoliceEv");
void ExtSetCurrentWeapon(void* ped, int32 type)
    asm("_ZN4CPed16SetCurrentWeaponE11eWeaponType");
bool ExtDoWeHaveWeaponAvailable(void* ped, int32 type)
    asm("_ZN4CPed23DoWeHaveWeaponAvailableE11eWeaponType");
void* ExtGetWeaponInfo(int32 type, int8 skill)
    asm("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
void ExtStandStillCtor(void* self, int32 time, bool a, bool b,
                       float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void ExtRunAnimCtor(void* self, int32 group, int32 anim,
                    float blend, int32 taskType, const char* name,
                    bool flag)
    asm("_ZN18CTaskSimpleRunAnimC2E12AssocGroupId11AnimationId"
        "fiPKcb");
void ExtEventVehicleToStealCtor(void* self, void* vehicle)
    asm("_ZN20CEventVehicleToStealC1EP8CVehicle");
void ExtEventVehicleToStealDtor(void* self)
    asm("_ZN20CEventVehicleToStealD1Ev");
void ExtEventGroupAdd(void* group, void* event, bool persistent)
    asm("_ZN11CEventGroup3AddER6CEventb");
extern char players[] asm("_ZN6CWorld7PlayersE");
extern void* modelInfoPtrs[] asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
// Weak: resolved from the original binary at integration; host
// tests link with these null instead of stubbing vtables.
extern char vtScratchHead[] asm("_ZTV22CTaskSimpleScratchHead")
    __attribute__((weak));
extern char vtArrestPed[] asm("_ZTV21CTaskComplexArrestPed")
    __attribute__((weak));
extern char vtSeekEntity[]
    asm("_ZTV22CTaskComplexSeekEntityI32CEntitySeekPos"
        "CalculatorStandardE") __attribute__((weak));
extern char vtSeekCalculator[]
    asm("_ZTV32CEntitySeekPosCalculatorStandard")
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

int32 CurrentWeaponType(const void* ped) {
    const int8 slot = At<int8>(ped, 0x8DC);
    return At<int32>(ped, 0x730 + slot * 0x20);
}

// 421: CTaskSimpleScratchHead inline-constructed from the
// CTaskSimpleRunAnim base ctor, vtable overwritten after.
CTask* MakeScratchHead() {
    void* mem = ExtTaskNew(0x30);
    ExtRunAnimCtor(mem, 0, 0x87, 4.0f, 421, "ScratchHead", false);
    At<void*>(mem, 0) = vtScratchHead + 0x10;
    return static_cast<CTask*>(mem);
}

} // namespace

CTaskComplexPolicePursuit::CTaskComplexPolicePursuit()
    : m_pCopPed(nullptr), m_pClosestPlayer(nullptr) {
    uint8& flags = At<uint8>(this, 0x18);
    flags = static_cast<uint8>((flags & 0xF8) | 0x04);
}

CTaskComplexPolicePursuit::~CTaskComplexPolicePursuit() {
    if (m_pCopPed && ExtFindPlayerPed(-1))
        ExtRemovePursuitCop(ExtFindPlayerWanted(-1), m_pCopPed);
    if (m_pClosestPlayer)
        ExtCleanUpOldReference(m_pClosestPlayer,
                               reinterpret_cast<void**>(
                                   &m_pClosestPlayer));
}

CTask* CTaskComplexPolicePursuit::Clone() const {
    void* mem = ExtTaskNew(0x30);
    return ::new (mem) CTaskComplexPolicePursuit();
}

int32 CTaskComplexPolicePursuit::GetTaskType() const {
    return 1103;
}

bool CTaskComplexPolicePursuit::MakeAbortable(
    CPed* ped, int32 priority, const CEvent* event) {
    return m_pSubTask->MakeAbortable(ped, priority, event);
}

CTask* CTaskComplexPolicePursuit::CreateNextSubTask(CPed*) {
    return nullptr;
}

CTask* CTaskComplexPolicePursuit::CreateFirstSubTask(CPed* ped) {
    m_pCopPed = ped;
    if (SetPursuit(ped))
        return CreateSubTask(1101, ped);
    m_bCouldJoinPursuit = 0;
    return CreateSubTask(1302, ped);
}

bool CTaskComplexPolicePursuit::SetPursuit(CPed* ped) {
    void* closest = nullptr;
    float best = FLT_MAX; // literal at 0x7442C4 (TERAMATI)
    for (int32 i = 0; i < 2; ++i) {
        void* player = At<void*>(players + i * 0x1D8, 0);
        if (!player)
            continue;
        const float distSq = DistSq(player, ped);
        if (distSq >= best)
            continue;
        if (At<uint8>(player, 0x585) & 0x01) {
            const void* vehicle = At<void*>(player, 0x708);
            const float* speed = &At<float>(vehicle, 0x68);
            const float speedSq = speed[1] * speed[1] +
                                  speed[0] * speed[0] +
                                  speed[2] * speed[2];
            if (distSq * speedSq >= 16.0f)
                continue;
        }
        closest = player;
        if (i == 0)
            best = distSq;
    }
    if (m_pClosestPlayer)
        ExtCleanUpOldReference(m_pClosestPlayer,
                               reinterpret_cast<void**>(
                                   &m_pClosestPlayer));
    void* wanted = ExtFindPlayerWanted(-1);
    if (closest && ExtSetPursuitCop(wanted, ped)) {
        m_pClosestPlayer = static_cast<CPlayerPed*>(closest);
        ExtRegisterReference(closest,
                             reinterpret_cast<void**>(
                                 &m_pClosestPlayer));
        return true;
    }
    m_pClosestPlayer = nullptr;
    return false;
}

void CTaskComplexPolicePursuit::ClearPursuit(CPed* ped) {
    // `this` is never touched in the original (TERAMATI).
    if (ExtFindPlayerPed(-1))
        ExtRemovePursuitCop(ExtFindPlayerWanted(-1), ped);
}

bool CTaskComplexPolicePursuit::PersistPursuit(CPed* ped) {
    void* wanted = ExtFindPlayerWanted(-1);
    if (At<float>(ped, 0x6AC) > 0.0f) {
        uint8& flags = At<uint8>(this, 0x18);
        if (ExtNoPolice() && !m_bRoadBlockCop) {
            if (!(At<uint8>(ped, 0x585) & 0x08))
                goto inPursuit;
            flags = static_cast<uint8>(flags | 0x03);
            goto remove;
        }
        if (m_bPlayerInCullZone && !ExtNoPolice()) {
            flags = static_cast<uint8>(flags & 0xFC);
            goto remove;
        }
        if (At<int32>(wanted, 0x2C) != 0)
            goto inPursuit;
        if ((flags & 0x03) == 0x01) {
            flags = static_cast<uint8>(flags & 0xFC);
            goto remove;
        }
        goto inPursuit;
    }
remove:
    if (ExtFindPlayerPed(-1))
        ExtRemovePursuitCop(ExtFindPlayerWanted(-1), ped);
inPursuit:
    ExtRemoveExcessPursuitCops(wanted);
    return ExtIsInPursuit(wanted, ped);
}

void CTaskComplexPolicePursuit::SetWeapon(CPed* ped) {
    // `this` is never touched in the original (TERAMATI).
    const int32 level = At<int32>(ExtFindPlayerWanted(-1), 0x2C);
    if (level >= 2) {
        if (CurrentWeaponType(ped) != 0)
            return;
    } else if (level == 1) {
        void* player = ExtFindPlayerPed(-1);
        if (At<void*>(player, 0x6D8))
            return;
        if (At<int32>(ped, 0x54C) == 49)
            return;
        if (ExtDoWeHaveWeaponAvailable(ped, 3)) {
            // Each check re-fetches the player and its weapon
            // info in the original (TERAMATI).
            for (int32 kind = 1; kind <= 2; ++kind) {
                void* p = ExtFindPlayerPed(-1);
                void* info =
                    ExtGetWeaponInfo(CurrentWeaponType(p), 1);
                if (At<int32>(info, 0) == kind)
                    goto pistolOrBaton;
            }
            ExtSetCurrentWeapon(ped, 3);
            return;
        }
    } else {
        return;
    }
pistolOrBaton:
    ExtSetCurrentWeapon(
        ped, ExtDoWeHaveWeaponAvailable(ped, 25) ? 25 : 22);
}

CTask* CTaskComplexPolicePursuit::CreateSubTask(int32 type,
                                                CPed* ped) const {
    switch (type) {
    case 203: {
        void* mem = ExtTaskNew(0x28);
        ExtStandStillCtor(mem, 0, false, false, 8.0f);
        return static_cast<CTask*>(mem);
    }
    case 421:
        return MakeScratchHead();
    case 907: {
        void* mem = ExtTaskNew(0x60);
        void* vehicle = At<void*>(ped, 0x708);
        void* modelInfo =
            modelInfoPtrs[At<int16>(vehicle, 0x32)];
        const float radius =
            At<float>(At<void*>(modelInfo, 0x30), 0x24) + 1.0f;
        ExtTaskComplexCtor(mem);
        At<void*>(mem, 0) = vtSeekEntity + 0x10;
        At<void*>(mem, 0x18) = vehicle;
        At<float>(mem, 0x2C) = 2.0f;
        At<int32>(mem, 0x30) = 0;
        At<float>(mem, 0x34) = 2.0f;
        uint8& seekFlags = At<uint8>(mem, 0x5C);
        seekFlags = static_cast<uint8>((seekFlags & 0xF0) | 0x03);
        At<int32>(mem, 0x20) = 50000;
        At<int32>(mem, 0x24) = 1000;
        At<void*>(mem, 0x50) = vtSeekCalculator + 0x10;
        At<float>(mem, 0x28) = radius;
        At<int16>(mem, 0x40) = 0;
        At<void*>(mem, 0x38) = nullptr;
        At<int16>(mem, 0x4C) = 0;
        At<uint64>(mem, 0x44) = 0;
        At<int32>(mem, 0x58) = 6;
        if (vehicle)
            ExtRegisterReference(vehicle, &At<void*>(mem, 0x18));
        return static_cast<CTask*>(mem);
    }
    case 1101: {
        if (!m_pClosestPlayer)
            return nullptr;
        void* mem = ExtTaskNew(0x40);
        ExtTaskComplexCtor(mem);
        At<void*>(mem, 0) = vtArrestPed + 0x10;
        At<void*>(mem, 0x20) = m_pClosestPlayer;
        At<void*>(mem, 0x38) = nullptr;
        ExtRegisterReference(m_pClosestPlayer,
                             &At<void*>(mem, 0x20));
        return static_cast<CTask*>(mem);
    }
    default:
        return nullptr;
    }
}

CTask* CTaskComplexPolicePursuit::ControlSubTask(CPed* ped) {
    void* wanted = ExtFindPlayerWanted(-1);
    int32 type;
    bool giveWeapon = false;
    if (PersistPursuit(ped)) {
        type = 200;
    } else if (m_bRoadBlockCop &&
               (!(At<uint8>(ped, 0x586) & 0x20) ||
                CurrentWeaponType(ped) != 22)) {
        giveWeapon = true;
        type = 1101;
    } else if (m_pSubTask->GetTaskType() != 1101) {
        type = 200;
    } else if (At<uint8>(ped, 0x585) & 0x01) {
        type = 1302;
    } else if (!At<void*>(ped, 0x708)) {
        type = 203;
    } else if (At<int32>(wanted, 0x2C) == 0) {
        type = 701;
    } else {
        type = DistSq(At<void*>(ped, 0x708), ped) < 25.0f ? 907
                                                            : 203;
    }
    if (giveWeapon) {
        ExtSetCurrentWeapon(ped, 22);
        At<uint64>(ped, 0x584) |= 0x200000;
    }
    if (type == 1101 || m_pSubTask->GetTaskType() == 1101)
        SetWeapon(ped);
    CTask* subTask = m_pSubTask;
    if (type == 200)
        return subTask;
    if (!subTask->MakeAbortable(ped, 1, nullptr))
        return subTask;
    if (type == 701) {
        alignas(8) char event[0x18];
        ExtEventVehicleToStealCtor(event, At<void*>(ped, 0x708));
        ExtEventGroupAdd(At<uint8*>(ped, 0x538) + 0xC8, event,
                         false);
        CTask* task = MakeScratchHead();
        ExtEventVehicleToStealDtor(event);
        return task;
    }
    return CreateSubTask(type, ped);
}
