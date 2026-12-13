// CPedGroupMembership reimplementation from the arm64
// disassembly of the locked target build. Status: reversed,
// NOT verified on device. Claims TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI. Externals (all already reversed
// in this repo except rand/MI_*/ms_pPedPool data) are
// asm-label free functions/variables carrying the original
// mangled name.
//
// Raw field offsets (TERAMATI): CPed m_areaCode +0x4B,
// m_pPedIntelligence +0x538, m_pPlayerData +0x540,
// CharCreatedBy +0x548, m_nPedFlags +0x584 (qwords at
// +0x584/+0x58C; bit names BELUM TERBUKTI), weapon slots
// +0x730 (stride 0x20, type at +0), m_nCurrentWeapon +0x8DC,
// matrix ptr +0x18 (pos at matrix+0x30, else pos at +0x8);
// CPedGroup flag byte +0x498 (name BELUM TERBUKTI; nonzero
// suppresses the gang-object handout in SetLeader/AddFollower).
// Ped pool stride 0x9C8 (TERAMATI, cf. Ped.cpp); pool header
// objects +0x0, flag bytes +0x8.
//
// Quirks kept: leader is m_pMembers[7], followers [0..6];
// ctor leaves m_pPedGroup uninitialised; From/AddMember/
// SetLeader register + IsPlayer-check even a null ped;
// RemoveMember(int) IsPlayer-checks a null slot;
// RemoveMember(CPed*) with nullptr matches the first empty
// slot; AddFollower clears ped flag bits before the
// already-member/full checks; RemoveAllFollowers/
// RemoveNFollowers/Process separation pass never touch the
// leader slot; Process keeps a dead player leader.

#include "PedGroupMembership.h"

#include <cstdlib>

#define EXT(ret, name, mangled, args) \
    extern ret name args __asm__(mangled)
#define EXTV(type, name, mangled) extern type name __asm__(mangled)

EXT(void, ext_RegisterReference, "_ZN7CEntity17RegisterReferenceEPPS_",
    (void*, void**));
EXT(void, ext_CleanUpOldReference, "_ZN7CEntity19CleanUpOldReferenceEPPS_",
    (void*, void**));
EXT(bool, ext_IsPlayer, "_ZNK4CPed8IsPlayerEv", (const void*));
EXT(bool, ext_IsAlive, "_ZNK4CPed7IsAliveEv", (const void*));
EXT(void*, ext_GiveObjectToPedToHold,
    "_ZN4CPed21GiveObjectToPedToHoldEih", (void*, int32, uint8));
EXT(void, ext_SetPedDecisionMakerType,
    "_ZN16CPedIntelligence23SetPedDecisionMakerTypeEi", (void*, int32));
EXT(void, ext_RestorePedDecisionMakerType,
    "_ZN16CPedIntelligence27RestorePedDecisionMakerTypeEv", (void*));
EXT(void, ext_ClearBlipForEntity, "_ZN6CRadar18ClearBlipForEntityE9eBlipTypei",
    (int32, int32));

EXTV(void*, ext_ms_pPedPool, "_ZN6CPools11ms_pPedPoolE");
extern uint16 MI_GANG_SMOKE;
extern uint16 MI_GANG_DRINK;

const float CPedGroupMembership::ms_fMaxSeparation = 60.0f;
const float CPedGroupMembership::ms_fPlayerGroupMaxSeparation = 80.0f;

namespace {

template <typename T>
T& at(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}

// Store ped in slot, register the reference, and put a
// non-player ped on decision maker 0 (inlined AddMember body
// at every call site in the original).
void addToSlot(CPed* ped, CPed** slot) {
    *slot = ped;
    ext_RegisterReference(ped, reinterpret_cast<void**>(slot));
    if (!ext_IsPlayer(*slot))
        ext_SetPedDecisionMakerType(at<void*>(*slot, 0x538), 0);
}

const float* pedPos(const CPed* ped) {
    const void* matrix = at<const void*>(const_cast<CPed*>(ped), 0x18);
    const uint8* base = static_cast<const uint8*>(
        matrix ? matrix : static_cast<const void*>(ped));
    return reinterpret_cast<const float*>(base + (matrix ? 0x30 : 0x8));
}

} // namespace

CPedGroupMembership::CPedGroupMembership() {
    for (CPed*& member : m_pMembers)
        member = nullptr;
    m_fMaxSeparation = 60.0f;
    // m_pPedGroup deliberately not initialised (TERAMATI).
}

CPedGroupMembership::CPedGroupMembership(
    const CPedGroupMembership& other) {
    From(other);
}

void CPedGroupMembership::From(const CPedGroupMembership& other) {
    for (int32 i = 0; i < 8; i++)
        addToSlot(other.m_pMembers[i], &m_pMembers[i]);
    m_pPedGroup = other.m_pPedGroup;
    m_fMaxSeparation = other.m_fMaxSeparation;
}

CPedGroupMembership::~CPedGroupMembership() {
    Flush();
}

void CPedGroupMembership::Flush() {
    for (int32 i = 0; i < 8; i++)
        if (m_pMembers[i])
            RemoveMember(i);
}

void CPedGroupMembership::RemoveMember(int32 index) {
    CPed** slot = &m_pMembers[index];
    CPed* ped = *slot;
    if (ped) {
        ext_CleanUpOldReference(ped, reinterpret_cast<void**>(slot));
        ped = *slot;
    }
    if (!ext_IsPlayer(ped)) {
        if (at<uint8>(ped, 0x58D) & 0x20) {
            void* pool = ext_ms_pPedPool;
            const uint8* objects = at<const uint8*>(pool, 0x0);
            const uint8* flags = at<const uint8*>(pool, 0x8);
            int32 poolIndex = static_cast<int32>(
                (reinterpret_cast<const uint8*>(ped) - objects) / 0x9C8);
            ext_ClearBlipForEntity(2, (poolIndex << 8) | flags[poolIndex]);
            at<uint64>(ped, 0x58C) &= ~0x2000ULL;
        }
        ext_RestorePedDecisionMakerType(at<void*>(ped, 0x538));
        CPed* leader = m_pMembers[7];
        if (leader && at<void*>(leader, 0x540))
            at<uint64>(ped, 0x584) |= 1ULL << 52;
    }
    *slot = nullptr;
}

void CPedGroupMembership::RemoveAllFollowers(bool keepCreatedByMission) {
    for (int32 i = 0; i < 7; i++) {
        CPed* ped = m_pMembers[i];
        if (ped && !(keepCreatedByMission && at<uint8>(ped, 0x548) == 2))
            RemoveMember(i);
    }
}

void CPedGroupMembership::RemoveNFollowers(int32 count) {
    for (int32 i = 0; i < 7; i++) {
        CPed* ped = m_pMembers[i];
        if (count > 0 && ped && at<uint8>(ped, 0x548) != 2) {
            RemoveMember(i);
            count--;
        }
    }
}

void CPedGroupMembership::AddMember(CPed* ped, int32 index) {
    addToSlot(ped, &m_pMembers[index]);
}

int32 CPedGroupMembership::GetObjectForPedToHold() {
    float value = static_cast<float>(std::rand() & 0xFFFF);
    value *= 1.0f / 65536.0f;
    value *= 100.0f;
    int32 roll = static_cast<int32>(value);
    if (roll <= 32)
        return MI_GANG_SMOKE;
    if (roll <= 65)
        return MI_GANG_DRINK;
    return -1;
}

namespace {

// Gang-object handout inlined in SetLeader/AddFollower:
// only when the group flag byte is clear and the ped's
// current weapon slot type is 0 (unarmed).
void maybeGiveObject(CPedGroupMembership* self, CPed* ped) {
    if (at<uint8>(self->m_pPedGroup, 0x498) != 0)
        return;
    int8 currentWeapon = at<int8>(ped, 0x8DC);
    if (at<int32>(ped, 0x730 + currentWeapon * 0x20) != 0)
        return;
    int32 object = self->GetObjectForPedToHold();
    if (object != -1)
        ext_GiveObjectToPedToHold(ped, object, 1);
}

} // namespace

void CPedGroupMembership::SetLeader(CPed* ped) {
    if (ped) {
        for (int32 i = 0; i < 7; i++) {
            if (m_pMembers[i] == ped) {
                RemoveMember(i);
                break;
            }
        }
    }
    if (m_pMembers[7])
        RemoveMember(7);
    addToSlot(ped, &m_pMembers[7]);
    maybeGiveObject(this, ped);
}

bool CPedGroupMembership::IsFollower(const CPed* ped) const {
    if (!ped)
        return false;
    for (int32 i = 0; i < 7; i++)
        if (m_pMembers[i] == ped)
            return true;
    return false;
}

void CPedGroupMembership::RemoveMember(CPed* ped) {
    for (int32 i = 0; i < 8; i++) {
        if (m_pMembers[i] == ped) {
            RemoveMember(i);
            return;
        }
    }
}

void CPedGroupMembership::AddFollower(CPed* ped) {
    at<uint64>(ped, 0x58C) &= ~0x02000000ULL;
    CPed* leader = m_pMembers[7];
    if (leader && at<void*>(leader, 0x540)) {
        at<uint64>(ped, 0x584) &= ~(1ULL << 52);
        at<uint64>(ped, 0x58C) &= ~0x02000000ULL;
    }
    if (IsMember(ped))
        return;
    for (int32 i = 0; i < 7; i++) {
        if (!m_pMembers[i]) {
            addToSlot(ped, &m_pMembers[i]);
            maybeGiveObject(this, ped);
            return;
        }
    }
}

CPed* CPedGroupMembership::GetLeader() const {
    return m_pMembers[7];
}

bool CPedGroupMembership::IsMember(const CPed* ped) const {
    if (!ped)
        return false;
    for (CPed* member : m_pMembers)
        if (member == ped)
            return true;
    return false;
}

CPed* CPedGroupMembership::GetMember(int32 index) const {
    return m_pMembers[index];
}

bool CPedGroupMembership::IsLeader(const CPed* ped) const {
    return ped && m_pMembers[7] == ped;
}

int32 CPedGroupMembership::CountMembers() const {
    int32 count = 0;
    for (CPed* member : m_pMembers)
        if (member)
            count++;
    return count;
}

int32 CPedGroupMembership::CountMembersExcludingLeader() const {
    int32 count = 0;
    for (int32 i = 0; i < 7; i++)
        if (m_pMembers[i])
            count++;
    return count;
}

void CPedGroupMembership::Process() {
    for (int32 i = 0; i < 7; i++) {
        CPed* ped = m_pMembers[i];
        if (ped && !ext_IsAlive(ped))
            RemoveMember(i);
    }
    CPed* leader = m_pMembers[7];
    if (leader && !ext_IsAlive(leader) && !ext_IsPlayer(leader))
        RemoveMember(7);
    if (!m_pMembers[7]) {
        AppointNewLeader();
        if (!m_pMembers[7])
            return;
    }
    leader = m_pMembers[7];
    const float* leaderPos = pedPos(leader);
    for (int32 i = 0; i < 7; i++) {
        CPed* ped = m_pMembers[i];
        if (!ped || (at<uint8>(ped, 0x58D) & 0x40))
            continue;
        const float* pos = pedPos(ped);
        float dx = pos[0] - leaderPos[0];
        float dy = pos[1] - leaderPos[1];
        float dz = pos[2] - leaderPos[2];
        float distSq = dx * dx + dy * dy + dz * dz;
        if (distSq > m_fMaxSeparation * m_fMaxSeparation &&
            at<uint8>(ped, 0x4B) == at<uint8>(leader, 0x4B))
            RemoveMember(i);
    }
}

void CPedGroupMembership::AppointNewLeader() {
    if (m_pMembers[7])
        return;
    for (int32 i = 0; i < 7; i++) {
        if (m_pMembers[i]) {
            CPed* ped = m_pMembers[i];
            RemoveMember(i);
            addToSlot(ped, &m_pMembers[7]);
            return;
        }
    }
}
