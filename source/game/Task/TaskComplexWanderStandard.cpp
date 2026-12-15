#include "TaskComplexWanderStandard.h"

#include <cstddef>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Ped/entity field
// offsets: +0x08 position (when no matrix), +0x18 matrix ptr
// (forward at matrix+0x10, position at matrix+0x30), +0x30
// uint16 passed to TakeWidthIntoAccountForWandering, +0xEA
// surface id byte, +0x538 intelligence ptr (task manager
// +0x08, event group +0xC8, nearby-vehicle array +0x190 and
// nearby-ped array +0x228, 16 entries each), +0x584 flags
// (bit8 gates the player-vehicle speed check), +0x708 vehicle
// ptr, +0x720 int ped type (6 cop, 7..16 gang, 20 criminal).
// Vehicle offsets: +0x4A8 ptr to a struct whose +0xD8 int must
// be >= 40001, +0x634 float must be > 500, +0x68 velocity
// vector; field names BELUM TERBUKTI. CWorld::Players entries
// are 0x1D8 bytes with the player ped ptr first. The forward
// vector reads dereference the matrix ptr with no null check
// (quirk, TERAMATI).

CVector ExtTakeWidth(void* paths, CNodeAddress node, uint16 link)
    asm("_ZN9CPathFind32TakeWidthIntoAccountForWanderingE12CNodeAddresst");

namespace {

extern "C" {
void* ExtGetPedsGroup(const void* ped)
    asm("_ZN10CPedGroups12GetPedsGroupEPK4CPed");
int32 ExtCountMembers(const void* membership)
    asm("_ZNK19CPedGroupMembership27CountMembersExcludingLeaderEv");
void ExtAcquaintanceCtor(void* self, void* ped)
    asm("_ZN21CEventAcquaintancePedC2EP4CPed");
void ExtAcquaintanceDtor(void* self)
    asm("_ZN21CEventAcquaintancePedD2Ev");
void* ExtEventGroupAdd(void* group, void* event, bool flag)
    asm("_ZN11CEventGroup3AddER6CEventb");
void* ExtGetActiveTask(const void* taskManager)
    asm("_ZNK12CTaskManager13GetActiveTaskEv");
uint8 ExtIsPavement(void* infos, uint32 surface)
    asm("_ZN14SurfaceInfos_c10IsPavementEj");
bool ExtIsVeryBusy() asm("_ZN10CStreaming10IsVeryBusyEv");
bool ExtLaRiots() asm("_ZN10CGameLogic17LaRiotsActiveHereEv");
void* ExtFindTaskByType(const void* intelligence, int32 type)
    asm("_ZNK16CPedIntelligence14FindTaskByTypeEi");
void* ExtGetEventOfType(const void* group, int32 type)
    asm("_ZNK11CEventGroup14GetEventOfTypeEi");
bool ExtIsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");
bool ExtAreFriends(const void* ped1, const void* ped2)
    asm("_ZN16CPedIntelligence10AreFriendsERK4CPedS2_");
bool ExtLineOfSightClear(const CVector& from, const CVector& to,
                         bool a, bool b, bool c, bool d, bool e,
                         bool f, bool g)
    asm("_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb");
void ExtChatPartnerCtor(void* self, bool flag, void* ped)
    asm("_ZN17CEventChatPartnerC1EbP4CPed");
void ExtChatPartnerDtor(void* self)
    asm("_ZN17CEventChatPartnerD1Ev");
void ExtSexyVehicleCtor(void* self, void* vehicle)
    asm("_ZN17CEventSexyVehicleC1EP8CVehicle");
void ExtSexyVehicleDtor(void* self)
    asm("_ZN17CEventSexyVehicleD1Ev");

extern char thePaths[] asm("ThePaths");
extern char gSurfaceInfos[] asm("g_surfaceInfos");
extern char worldPlayers[] asm("_ZN6CWorld7PlayersE");
extern uint8 playerInFocus asm("_ZN6CWorld13PlayerInFocusE");
extern uint32 timerNow
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
// Weak: resolved from the original binary at integration; host
// tests link with this null instead of stubbing the vtable.
extern char vtAcquaintanceDislike[]
    asm("_ZTV28CEventAcquaintancePedDislike")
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

const CVector& EntityPos(const void* entity) {
    void* matrix = At<void*>(entity, 0x18);
    const uint8* base = matrix
        ? static_cast<const uint8*>(matrix) + 0x30
        : reinterpret_cast<const uint8*>(entity) + 0x8;
    return *reinterpret_cast<const CVector*>(base);
}
// No null check on the matrix ptr (TERAMATI).
const CVector& EntityForward(const void* entity) {
    return At<CVector>(At<void*>(entity, 0x18), 0x10);
}
void* Intelligence(const CPed* ped) {
    return At<void*>(ped, 0x538);
}
int32 PedType(const CPed* ped) { return At<int32>(ped, 0x720); }

CTaskComplexWanderStandardTail& Tail(
    CTaskComplexWanderStandard* self) {
    return *reinterpret_cast<CTaskComplexWanderStandardTail*>(
        self);
}

float DistSq(const CVector& a, const CVector& b) {
    const float dx = a.x - b.x;
    const float dy = a.y - b.y;
    const float dz = a.z - b.z;
    return dx * dx + dy * dy + dz * dz;
}
float Dot(const CVector& a, const CVector& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}
CVector Sub(const CVector& a, const CVector& b) {
    return CVector(a.x - b.x, a.y - b.y, a.z - b.z);
}

bool LineOfSightClear(const CVector& from, const CVector& to) {
    return ExtLineOfSightClear(from, to, true, false, false,
                               true, false, false, false);
}

} // namespace

const int32 CTaskComplexWanderStandard::ms_iScanPeriod = 50;
const float CTaskComplexWanderStandard::ms_fChatRange = 10.0f;
const float CTaskComplexWanderStandard::ms_fSexyVehicleRange =
    5.0f;
const int32 CTaskComplexWanderStandard::ms_iScanFreeTime =
    100000;

// The original D0 calls CTaskComplex::~CTaskComplex directly,
// skipping the empty Wander dtor; the chain here is equivalent.
CTaskComplexWanderStandard::~CTaskComplexWanderStandard() =
    default;

CTask* CTaskComplexWanderStandard::Clone() const {
    return new CTaskComplexWanderStandard(
        m_iMoveState, m_iDir, m_bWanderSensibly != 0);
}

int32 CTaskComplexWanderStandard::GetWanderType() const {
    return WANDER_TYPE_STANDARD;
}

void CTaskComplexWanderStandard::SetNextScanTime(int32 time) {
    Tail(this).m_iMinNextScanTime = time;
}

void CTaskComplexWanderStandard::SetNextMinScanTime(CPed* ped) {
    void* intelligence = Intelligence(ped);
    void* active = ExtGetActiveTask(
        static_cast<uint8*>(intelligence) + 0x8);
    if (!active)
        return;
    auto* task = static_cast<CTask*>(active);
    if (task->GetTaskType() != GetTaskType())
        return;
    if (static_cast<CTaskComplexWander*>(task)
            ->GetWanderType() != GetWanderType())
        return;
    // Re-fetched and written through with no null check, and
    // not necessarily `this` (quirk, TERAMATI). The 100000 is
    // ms_iScanFreeTime as a literal in the original.
    void* again = ExtGetActiveTask(
        static_cast<uint8*>(intelligence) + 0x8);
    At<int32>(again, 0x40) =
        static_cast<int32>(timerNow) + 100000;
}

void CTaskComplexWanderStandard::ScanForStuff(CPed* ped) {
    CTaskTimer& timer = Tail(this).m_timer;
    const uint32 now = timerNow;
    // Inlined CTaskTimer::Start(50) (ms_iScanPeriod literal);
    // m_bIsStopped is not cleared (quirk).
    if (!timer.m_bIsActive) {
        timer.m_iStartTime = static_cast<int32>(now);
        timer.m_iDuration = 50;
        timer.m_bIsActive = 1;
    }
    if (now < static_cast<uint32>(
                  Tail(this).m_iMinNextScanTime))
        return;
    // Inlined out-of-time check: a stopped timer is resumed by
    // resetting its start to now; comparisons are unsigned.
    if (timer.m_bIsStopped) {
        timer.m_iStartTime = static_cast<int32>(now);
        timer.m_bIsStopped = 0;
    }
    if (static_cast<uint32>(timer.m_iStartTime +
                            timer.m_iDuration) > now)
        return;
    timer.m_iStartTime = static_cast<int32>(now);
    timer.m_iDuration = 50;
    timer.m_bIsActive = 1;
    if (LookForGangMembers(ped))
        return;
    if (LookForChatPartners(ped))
        return;
    LookForSexyCars(ped);
}

void CTaskComplexWanderStandard::ScanForEffects(CPed* /*ped*/) {}

bool CTaskComplexWanderStandard::LookForGangMembers(CPed* ped) {
    if (ExtGetPedsGroup(ped))
        return false;
    CVector target = ExtTakeWidth(thePaths, m_NextNode,
                                  At<uint16>(ped, 0x30));
    target.z += 1.0f;
    const CVector& pedPos = EntityPos(ped);
    const CVector pedDiff = Sub(pedPos, target);
    void* intelligence = Intelligence(ped);
    for (int i = 0; i < 16; ++i) {
        void* other =
            At<void*>(intelligence, 0x228 + i * 8);
        if (!other)
            continue;
        const CVector otherDiff =
            Sub(EntityPos(other), target);
        // !(x > 0) keeps the original NaN behaviour (b.le).
        if (!(Dot(pedDiff, otherDiff) > 0.0f))
            continue;
        if (Dot(otherDiff, otherDiff) >= 25.0f)
            continue;
        void* group = ExtGetPedsGroup(other);
        if (!group)
            continue;
        if (ExtCountMembers(static_cast<uint8*>(group) +
                            0x10) < 1)
            continue;
        // Inline CEventAcquaintancePedDislike: base ctor,
        // uint16 at +0xE = 940, vtable swapped.
        alignas(8) char event[0x20];
        ExtAcquaintanceCtor(event, other);
        At<uint16>(event, 0xE) = 940;
        At<void*>(event, 0) = vtAcquaintanceDislike + 0x10;
        ExtEventGroupAdd(
            static_cast<uint8*>(intelligence) + 0xC8, event,
            false);
        SetNextMinScanTime(ped);
        ExtAcquaintanceDtor(event);
        return true;
    }
    return false;
}

bool CTaskComplexWanderStandard::WillChat(const CPed& ped1,
                                          const CPed& ped2) const {
    const int32 type1 = PedType(&ped1);
    if (type1 == 20 || type1 == 6)
        return false;
    const int32 type2 = PedType(&ped2);
    if (type2 == 6 || type2 == 20)
        return false;
    if (ExtIsPlayer(&ped1) || ExtIsPlayer(&ped2))
        return false;
    if (static_cast<uint32>(type1 - 7) < 10)
        return false;
    if (static_cast<uint32>(type2 - 7) < 10)
        return false;
    return ExtAreFriends(&ped1, &ped2);
}

bool CTaskComplexWanderStandard::LookForChatPartners(CPed* ped) {
    if (!ExtIsPavement(gSurfaceInfos, At<uint8>(ped, 0xEA)))
        return false;
    if (m_iMoveState > 4)
        return false;
    void* playerPed =
        At<void*>(worldPlayers + playerInFocus * 0x1D8, 0);
    void* playerVehicle = At<void*>(playerPed, 0x708);
    if (playerVehicle &&
        (At<uint64>(playerPed, 0x584) & 0x100)) {
        const CVector& velocity =
            At<CVector>(playerVehicle, 0x68);
        if (Dot(velocity, velocity) > 0.04f)
            return false;
    }
    if (ExtIsVeryBusy())
        return false;
    if (ExtLaRiots())
        return false;
    const CVector& pedPos = EntityPos(ped);
    void* intelligence = Intelligence(ped);
    for (int i = 0; i < 16; ++i) {
        auto* other = static_cast<CPed*>(
            At<void*>(intelligence, 0x228 + i * 8));
        if (!other)
            continue;
        if (!ExtIsPavement(gSurfaceInfos,
                           At<uint8>(other, 0xEA)))
            continue;
        void* otherIntelligence = Intelligence(other);
        if (!ExtGetActiveTask(
                static_cast<uint8*>(otherIntelligence) + 0x8))
            continue;
        // Re-fetched and dereferenced with no null check
        // (quirk, TERAMATI).
        auto* otherActive = static_cast<CTask*>(
            ExtGetActiveTask(
                static_cast<uint8*>(otherIntelligence) + 0x8));
        if (otherActive->GetTaskType() != GetTaskType())
            continue;
        if (ExtFindTaskByType(intelligence, 1204) ||
            ExtFindTaskByType(otherIntelligence, 1204))
            continue;
        if (ExtGetEventOfType(
                static_cast<uint8*>(intelligence) + 0xC8, 19) ||
            ExtGetEventOfType(
                static_cast<uint8*>(otherIntelligence) + 0xC8,
                19))
            continue;
        if (ExtFindTaskByType(intelligence, 1215) ||
            ExtFindTaskByType(otherIntelligence, 1215))
            continue;
        if (!WillChat(*ped, *other))
            continue;
        const CVector& otherPos = EntityPos(other);
        // 100 is ms_fChatRange squared as a literal.
        if (DistSq(otherPos, pedPos) >= 100.0f)
            continue;
        const CVector diff = Sub(otherPos, pedPos);
        if (!(Dot(diff, EntityForward(ped)) > 0.0f))
            continue;
        if (Dot(diff, EntityForward(other)) >= 0.0f)
            continue;
        if (!LineOfSightClear(pedPos, otherPos))
            continue;
        alignas(8) char event1[0x18];
        alignas(8) char event2[0x18];
        ExtChatPartnerCtor(event1, true, other);
        ExtEventGroupAdd(
            static_cast<uint8*>(intelligence) + 0xC8, event1,
            false);
        ExtChatPartnerCtor(event2, false, ped);
        ExtEventGroupAdd(
            static_cast<uint8*>(otherIntelligence) + 0xC8,
            event2, false);
        SetNextMinScanTime(ped);
        SetNextMinScanTime(other);
        ExtChatPartnerDtor(event2);
        ExtChatPartnerDtor(event1);
        return true;
    }
    return false;
}

bool CTaskComplexWanderStandard::LookForSexyCars(CPed* ped) {
    const CVector& pedPos = EntityPos(ped);
    void* intelligence = Intelligence(ped);
    for (int i = 0; i < 16; ++i) {
        void* vehicle =
            At<void*>(intelligence, 0x190 + i * 8);
        if (!vehicle)
            continue;
        if (At<void*>(ped, 0x708) == vehicle)
            continue;
        if (static_cast<uint32>(
                At<int32>(At<void*>(vehicle, 0x4A8), 0xD8)) <
            40001)
            continue;
        if (!(At<float>(vehicle, 0x634) > 500.0f))
            continue;
        const CVector& vehiclePos = EntityPos(vehicle);
        // 25 is ms_fSexyVehicleRange squared as a literal.
        if (DistSq(vehiclePos, pedPos) >= 25.0f)
            continue;
        const CVector diff = Sub(vehiclePos, pedPos);
        if (!(Dot(diff, EntityForward(ped)) > 0.0f))
            continue;
        if (!LineOfSightClear(pedPos, vehiclePos))
            continue;
        alignas(8) char event[0x18];
        ExtSexyVehicleCtor(event, vehicle);
        ExtEventGroupAdd(
            static_cast<uint8*>(intelligence) + 0xC8, event,
            false);
        SetNextMinScanTime(ped);
        ExtSexyVehicleDtor(event);
        return true;
    }
    return false;
}
