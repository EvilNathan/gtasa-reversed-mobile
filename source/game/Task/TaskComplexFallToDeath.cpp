#include "TaskComplexFallToDeath.h"

#include <cmath>
#include <cstdlib>
#include <utility>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. CPed raw offsets used:
// +0x08 position fallback, +0x18 matrix*, +0x20 clump,
// +0x64 flag word (bit8), +0x65 flag byte (bit0), +0x70 move
// speed z (INFERENSI name), +0x538 intelligence*, +0x584 flag
// qword (bit0 cleared, bit47 set), +0x585 flag byte (bit0),
// +0x58C flag qword (rewritten with itself), +0x6F8 entity*
// whose +0x5A byte & 7 == 1 counts as vehicle-like (INFERENSI).
// Inline subtask layouts (their ctors inlined here):
// CTaskSimpleInAir 0x50: qword +0x28 = 0, int +0x30 = 0, byte
// +0x34 = (old & 0xF8) | 2, qword +0x38 = 0, int +0x3C =
// CTimer::m_snTimeInMilliseconds, int +0x40 = 500, byte +0x44
// = 1, bytes +0x3E..0x45 zeroed before those stores, qword
// +0x48 = 0; bytes +0x10..0x27, +0x35..0x37, +0x46, +0x47
// untouched. CTaskSimpleLand 0x20: qword +0x10 =
// 0, int +0x18 = animID, byte +0x1C = (old & 0xF8) | bits;
// bytes +0x1D..0x1F untouched.

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void ExtApplyMoveForce(void* ped, CVector force)
    asm("_ZN9CPhysical14ApplyMoveForceE7CVector");
void* ExtGetAssociation(void* clump, uint32 animID)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
void ExtBlendAnimation(void* clump, int32 animGroup,
                       int32 animID, float blendDelta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf");
void ExtClearTasks(void* intelligence, bool a, bool b)
    asm("_ZN16CPedIntelligence10ClearTasksEbb");
void ExtSimpleDeadCtor(void* self, int32 time, bool a)
    asm("_ZN15CTaskSimpleDeadC1Eib");
void ExtComplexDieCtor(void* self, int32 weaponType,
                       int32 animGroup, int32 animID,
                       float blendDelta, float animSpeed,
                       bool stealth, bool fallingToDeath,
                       int32 fallToDeathDir, bool overRailing)
    asm("_ZN15CTaskComplexDieC1E11eWeaponType12AssocGroupId11AnimationIdffbbib");
bool ExtLineOfSightClear(const CVector& from, const CVector& to,
                         bool a, bool b, bool c, bool d, bool e,
                         bool f, bool g)
    asm("_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern uint8 useDataFence asm("UseDataFence");
extern int32 timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
// Weak: resolved from the original binary at integration; host
// tests link with these null instead of stubbing the vtables.
extern char vtInAir[] asm("_ZTV16CTaskSimpleInAir")
    __attribute__((weak));
extern char vtLand[] asm("_ZTV15CTaskSimpleLand")
    __attribute__((weak));
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}
template <typename T>
const T& AtC(const void* base, std::size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(base) + off);
}

using Self = CTaskComplexFallToDeath;

// Flags byte at 0x2D, manipulated raw so the padding bits
// 5..7 behave exactly as in the original.
uint8& Flags(Self* self) {
    return *(reinterpret_cast<uint8*>(self) + 0x2D);
}

// Kill an anim blend outright (blend delta -1000.0f at
// association +0x34, INFERENSI field name).
void KillAnim(CPed* ped, int32 animID) {
    if (animID == -1)
        return;
    void* assoc = ExtGetAssociation(At<void*>(ped, 0x20),
                                    static_cast<uint32>(animID));
    if (assoc)
        At<float>(assoc, 0x34) = -1000.0f;
}

// Inline CTaskSimpleInAir construction, shared by
// CreateFirstSubTask and the CreateNextSubTask re-fall path.
CTask* MakeInAir() {
    void* task = ExtTaskNew(0x50);
    ExtTaskSimpleCtor(task);
    const uint8 old34 = At<uint8>(task, 0x34);
    At<uint64>(task, 0x28) = 0;
    At<int32>(task, 0x30) = 0;
    At<uint64>(task, 0x48) = 0;
    At<uint64>(task, 0x3E) = 0;
    At<uint64>(task, 0x38) = 0;
    At<void*>(task, 0) = vtInAir + 0x10;
    At<uint8>(task, 0x34) = (old34 & 0xF8) | 2;
    At<int32>(task, 0x3C) = timerMs;
    At<int32>(task, 0x40) = 500;
    At<uint8>(task, 0x44) = 1;
    return static_cast<CTask*>(task);
}

// Inline CTaskSimpleLand construction.
CTask* MakeLand(int32 animID, uint8 bits) {
    void* task = ExtTaskNew(0x20);
    ExtTaskSimpleCtor(task);
    const uint8 old1C = At<uint8>(task, 0x1C);
    At<uint64>(task, 0x10) = 0;
    At<void*>(task, 0) = vtLand + 0x10;
    At<int32>(task, 0x18) = animID;
    At<uint8>(task, 0x1C) = (old1C & 0xF8) | bits;
    return static_cast<CTask*>(task);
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
// Direct-pointer save (no malloc copy), as for m_NudgeDir and
// the two flag bytes in the original.
void SaveRaw(void* data, int32 size) {
    if (useDataFence)
        ExtAddDataFence();
    ExtSaveData(data, size);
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

bool LineOfSightClear(const CVector& from, const CVector& to) {
    return ExtLineOfSightClear(from, to, true, true, false, true,
                               false, false, false);
}

// Ped position: matrix translation at matrix+0x30, or the
// entity position at ped+0x08 when there is no matrix.
CVector PedPos(const CPed* ped) {
    const void* matrix = AtC<void*>(ped, 0x18);
    const uint8* base = matrix
                            ? static_cast<const uint8*>(matrix) + 0x30
                            : static_cast<const uint8*>(
                                  static_cast<const void*>(ped)) +
                                  0x08;
    return CVector(AtC<float>(base, 0), AtC<float>(base, 4),
                   AtC<float>(base, 8));
}

} // namespace

float Self::ms_NearEdgeDist = 1.5f;
float Self::ms_FallVerticalDistance = 4.0f;
float Self::ms_PedChestHeightOffset = 0.375f;
float Self::ms_PedShinHeightOffset = 0.5f;
float Self::ms_NoRailingVerticalForce = 4.5f;
float Self::ms_OverRailingVerticalForce = 9.0f;
float Self::ms_LateralForceMagnitude = 6.0f;

Self::CTaskComplexFallToDeath(int32 nudgeDir,
                              const CVector& nudgeVec,
                              bool fallingOverRailing,
                              bool tumbleWhilstFalling)
    : m_NudgeVec(nudgeVec),
      m_KnockedBackAnimID(static_cast<AnimationId>(-1)),
      m_DeathAnimID(static_cast<AnimationId>(-1)),
      m_NudgeDir(static_cast<uint8>(nudgeDir)) {
    // Bits 5..7 keep whatever the allocation contained; bits
    // 0..2 are cleared (quirk, TERAMATI).
    uint8& flags = Flags(this);
    flags = (flags & 0xE0) |
            (fallingOverRailing ? 0x08 : 0) |
            (tumbleWhilstFalling ? 0x10 : 0);
}

Self::~CTaskComplexFallToDeath() {}

CTask* Self::Clone() const {
    return new Self(m_NudgeDir, m_NudgeVec, m_bFallingOverRailing,
                    m_bTumbleWhilstFalling);
}

int32 Self::GetTaskType() const { return 277; }

bool Self::MakeAbortable(CPed* ped, int32 priority,
                         const CEvent* /*event*/) {
    if (priority != 2)
        return false;
    KillAnim(ped, m_KnockedBackAnimID);
    KillAnim(ped, m_DeathAnimID);
    return true;
}

CTask* Self::CreateFirstSubTask(CPed* ped) {
    const float lateral = ms_LateralForceMagnitude;
    const float vertical = m_bFallingOverRailing
                               ? ms_OverRailingVerticalForce
                               : ms_NoRailingVerticalForce;
    // Rewrite ped+0x58C with itself, then clear ped+0x584 bit0
    // (compiler artifact of the original flag write, kept).
    At<uint64>(ped, 0x58C) = At<uint64>(ped, 0x58C);
    At<uint64>(ped, 0x584) &= ~uint64(1);
    ExtApplyMoveForce(ped, CVector(m_NudgeVec.x * lateral,
                                   m_NudgeVec.y * lateral,
                                   vertical));
    // m_NudgeVec.z is not used. Signed dir: negatives fail the
    // unsigned <= 3 test (TERAMATI).
    const int32 dir = static_cast<int8>(m_NudgeDir);
    if (static_cast<uint32>(dir) <= 3) {
        static const int32 kKnockedBackAnims[4] = {26, 27, 24, 25};
        m_KnockedBackAnimID =
            static_cast<AnimationId>(kKnockedBackAnims[dir]);
    } else if (static_cast<uint32>(m_KnockedBackAnimID) <= 3) {
        ExtBlendAnimation(At<void*>(ped, 0x20), 0,
                          m_KnockedBackAnimID, 1000.0f);
    }
    return MakeInAir();
}

CTask* Self::CreateNextSubTask(CPed* ped) {
    const int32 subType = m_pSubTask->GetTaskType();
    if (subType == 241) { // CTaskSimpleInAir finished
        if (std::fabs(At<float>(ped, 0x70)) >= 0.1f) {
            Flags(this) |= 0x04; // m_bLandedWithImpact
            return MakeLand(24, 4);
        }
        Flags(this) &= ~0x04;
        return MakeLand(-1, 6);
    }
    if (subType != 242) // not CTaskSimpleLand either
        return nullptr;
    if (!m_bReadyToDie &&
        std::fabs(At<float>(ped, 0x70)) >= 0.01f) {
        const void* entity = At<void*>(ped, 0x6F8);
        if (!entity || (AtC<uint8>(entity, 0x5A) & 7) == 1) {
            Flags(this) |= 0x01; // m_bReadyToDie: fall again
            return MakeInAir();
        }
    }
    if (!m_bLandedWithImpact) {
        KillAnim(ped, m_KnockedBackAnimID);
        m_DeathAnimID = static_cast<AnimationId>(24);
        ExtBlendAnimation(At<void*>(ped, 0x20), 0, 24, 8.0f);
    }
    ExtClearTasks(At<void*>(ped, 0x538), false, true);
    void* task = ExtTaskNew(0x18);
    ExtSimpleDeadCtor(task, timerMs, false);
    return static_cast<CTask*>(task);
}

CTask* Self::ControlSubTask(CPed* ped) {
    CTask* subTask = m_pSubTask;
    if ((At<uint32>(ped, 0x64) & 0x100) && !m_bDying) {
        Flags(this) |= 0x02; // m_bDying
        At<uint64>(ped, 0x584) |= uint64(1) << 47;
        void* task = ExtTaskNew(0x38);
        // Weapon 53 / anim 140 names BELUM TERBUKTI. The last
        // bool is the unset stack argument (see header).
        ExtComplexDieCtor(task, 53, 0, 140, 4.0f, 1.0f, false,
                          false, 0, false);
        return static_cast<CTask*>(task);
    }
    if ((Flags(this) & 0x03) != 0x01)
        return subTask;
    if (subTask->GetTaskType() == 218)
        return subTask;
    if (std::fabs(At<float>(ped, 0x70)) >= 0.01f)
        return subTask;
    Flags(this) |= 0x06; // m_bDying | m_bLandedWithImpact
    KillAnim(ped, m_KnockedBackAnimID);
    KillAnim(ped, m_DeathAnimID);
    return MakeLand(24, 4);
}

bool Self::CalcFall(CPed* ped, int32& dir, bool& overRailing) {
    if (At<uint8>(ped, 0x585) & 0x01)
        return false;
    if (At<uint8>(ped, 0x65) & 0x01)
        return false;
    int32 dirs[4] = {0, 1, 2, 3};
    for (int i = 0; i < 8; ++i) {
        const int a = std::rand() & 3;
        const int b = std::rand() & 3;
        std::swap(dirs[a], dirs[b]);
    }
    const void* matrix = At<void*>(ped, 0x18);
    // Only the first two shuffled directions are tried.
    for (int i = 0; i < 2; ++i) {
        dir = dirs[i];
        // Direction vector from the ped matrix axes (raw
        // offsets; axis names INFERENSI). Dereferenced even
        // when matrix is null (quirk, TERAMATI).
        CVector v;
        switch (dir) {
        case 0:
            v = CVector(AtC<float>(matrix, 0x10),
                        AtC<float>(matrix, 0x14),
                        AtC<float>(matrix, 0x18));
            break;
        case 1:
            v = CVector(-AtC<float>(matrix, 0x00),
                        -AtC<float>(matrix, 0x04),
                        -AtC<float>(matrix, 0x08));
            break;
        case 2:
            v = CVector(-AtC<float>(matrix, 0x10),
                        -AtC<float>(matrix, 0x14),
                        -AtC<float>(matrix, 0x18));
            break;
        default: // 3; dirs only ever holds 0..3
            v = CVector(AtC<float>(matrix, 0x00),
                        AtC<float>(matrix, 0x04),
                        AtC<float>(matrix, 0x08));
            break;
        }
        const float nearEdge = ms_NearEdgeDist;
        const float chest = ms_PedChestHeightOffset;
        CVector pos = PedPos(ped);
        // Point past the edge at chest height, and the same
        // point ms_FallVerticalDistance below it: both must be
        // reachable with clear line of sight.
        const CVector edge(v.x * nearEdge + pos.x,
                           v.y * nearEdge + pos.y,
                           v.z * nearEdge + (chest + pos.z));
        const CVector below(edge.x, edge.y,
                            edge.z - ms_FallVerticalDistance);
        if (!LineOfSightClear(edge, below))
            continue;
        // Railing check: from 0.7 past the edge point back to
        // the ped's chest.
        const CVector past(edge.x + v.x * 0.7f,
                           edge.y + v.y * 0.7f,
                           edge.z + v.z * 0.7f);
        pos = PedPos(ped);
        const CVector chestPos(pos.x, pos.y, chest + pos.z);
        if (!LineOfSightClear(past, chestPos))
            continue;
        // Shin-height check decides overRailing: blocked means
        // something (a railing) is in the way.
        pos = PedPos(ped);
        const float shinZ = pos.z - ms_PedShinHeightOffset;
        const CVector shin(pos.x, pos.y, shinZ);
        const CVector shinPast(v.x * nearEdge + pos.x + v.x * 0.7f,
                               v.y * nearEdge + pos.y + v.y * 0.7f,
                               v.z * nearEdge + shinZ + v.z * 0.7f);
        overRailing = !LineOfSightClear(shin, shinPast);
        return true;
    }
    return false;
}

void Self::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 277) {
        ExtClassSerializeError(277, GetTaskType());
        return;
    }
    SaveRaw(&m_NudgeDir, 1);
    SaveValue<CVector>(m_NudgeVec);
    uint8 overRailing = m_bFallingOverRailing;
    SaveRaw(&overRailing, 1);
    uint8 tumble = m_bTumbleWhilstFalling;
    SaveRaw(&tumble, 1);
}

CTask* Self::CreateTask() {
    const uint8 dir = LoadValue<uint8>();
    const CVector vec = LoadValue<CVector>();
    const uint8 overRailing = LoadValue<uint8>();
    const uint8 tumble = LoadValue<uint8>();
    return new Self(dir, vec, overRailing != 0, tumble != 0);
}
