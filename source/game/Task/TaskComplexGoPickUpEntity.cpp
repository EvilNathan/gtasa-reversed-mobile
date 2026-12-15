#include "TaskComplexGoPickUpEntity.h"

#include <cmath>
#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Entity/ped field
// offsets: +0x08 simple transform (heading at +0x14), +0x18
// matrix ptr (position at matrix+0x30, basis right/up/at at
// +0x00/+0x10/+0x20), +0x20 rw object (frame at +0x08),
// +0x28 flags (bit 0x400 set when held), +0x32 model index
// (int16), +0x5A entity type in low 3 bits (2 vehicle,
// 3 ped, 4 object). Ped: +0x538 intelligence (task manager
// at +0x08), +0x540 player data ptr (name INFERENSI).

CVector ExtMatrixMul(const void* matrix, const CVector& vec)
    asm("_ZmlRK7CMatrixRK7CVector");

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void ExtRemoveAnimBlockRef(int32 index)
    asm("_ZN12CAnimManager18RemoveAnimBlockRefEi");
void ExtAddAnimBlockRef(int32 index)
    asm("_ZN12CAnimManager15AddAnimBlockRefEi");
const char* ExtGetAnimBlockName(int32 group)
    asm("_ZN12CAnimManager16GetAnimBlockNameE12AssocGroupId");
void* ExtGetAnimationBlock(const char* name)
    asm("_ZN12CAnimManager17GetAnimationBlockEPKc");
void ExtAllocateMatrix(void* placeable)
    asm("_ZN10CPlaceable14AllocateMatrixEv");
void ExtUpdateMatrix(const void* transform, void* matrix)
    asm("_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix");
void ExtTransformUpdateRwMatrix(const void* transform, void* rw)
    asm("_ZNK16CSimpleTransform14UpdateRwMatrixEP11RwMatrixTag");
void ExtSetRotateZOnly(void* matrix, float angle)
    asm("_ZN7CMatrix14SetRotateZOnlyEf");
void ExtMatrixUpdateRwMatrix(const void* matrix, void* rw)
    asm("_ZNK7CMatrix14UpdateRwMatrixEP11RwMatrixTag");
void* ExtGetTaskSecondary(const void* taskManager, int32 slot)
    asm("_ZNK12CTaskManager16GetTaskSecondaryEi");
void ExtSetTaskSecondary(void* taskManager, void* task, int32 slot)
    asm("_ZN12CTaskManager16SetTaskSecondaryEP5CTaski");
void* ExtGetColModel(void* entity) asm("_ZN7CEntity11GetColModelEv");
void* ExtGetPadFromPlayer(void* ped)
    asm("_ZN10CPlayerPed16GetPadFromPlayerEv");
int32 ExtGetPedWalkLeftRight(void* pad)
    asm("_ZN4CPad19GetPedWalkLeftRightEv");
int32 ExtGetPedWalkUpDown(void* pad)
    asm("_ZN4CPad16GetPedWalkUpDownEv");
bool ExtJumpJustDown(void* pad) asm("_ZN4CPad12JumpJustDownEv");
bool ExtSprintJustDown(void* pad) asm("_ZN4CPad14SprintJustDownEv");
float ExtGetRadianAngleBetweenPoints(float x1, float y1, float x2,
                                     float y2)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
void ExtRequestModel(int32 model, int32 flags)
    asm("_ZN10CStreaming12RequestModelEii");
void ExtGoToPointAndStandStillCtor(void* self, int32 moveState,
                                   const CVector& target, float radius,
                                   float slowDown, bool a, bool b)
    asm("_ZN34CTaskComplexGoToPointAndStandStillC1EiRK7CVectorffbb");
void ExtAchieveHeadingCtor(void* self, float heading, float a, float b)
    asm("_ZN25CTaskSimpleAchieveHeadingC1Efff");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
int32 ExtGettPoolPedRef(void* ped) asm("_Z14GettPoolPedRefP4CPed");
int32 ExtGettPoolVehicleRef(void* vehicle)
    asm("_Z18GettPoolVehicleRefP8CVehicle");
int32 ExtGettPoolObjRef(void* object) asm("_Z14GettPoolObjRefP7CObject");
void* ExtPoolsGetPed(int32 ref) asm("_ZN6CPools6GetPedEi");
void* ExtPoolsGetVehicle(int32 ref) asm("_ZN6CPools10GetVehicleEi");
void* ExtPoolsGetObject(int32 ref) asm("_ZN6CPools9GetObjectEi");

extern uint8 useDataFence asm("UseDataFence");
extern int32 timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern void* modelInfoPtrs[] asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
extern void* animAssocGroups
    asm("_ZN12CAnimManager19ms_aAnimAssocGroupsE");
extern char animBlocks[] asm("_ZN12CAnimManager14ms_aAnimBlocksE");
extern char theCamera[] asm("TheCamera");
// Weak: resolved from the original binary at integration; host
// tests link with these null instead of stubbing vtables.
extern char vtHoldEntity[] asm("_ZTV21CTaskSimpleHoldEntity")
    __attribute__((weak));
extern char vtPickUpEntity[] asm("_ZTV23CTaskSimplePickUpEntity")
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

const CVector& Pos(const void* entity) {
    const void* matrix = At<void*>(entity, 0x18);
    const uint8* base = matrix
        ? static_cast<const uint8*>(matrix) + 0x30
        : static_cast<const uint8*>(entity) + 0x8;
    return *reinterpret_cast<const CVector*>(base);
}

// The original inlines this check before every matrix use.
void* EnsureMatrix(void* entity) {
    if (!At<void*>(entity, 0x18)) {
        ExtAllocateMatrix(entity);
        ExtUpdateMatrix(static_cast<uint8*>(entity) + 0x8,
                        At<void*>(entity, 0x18));
    }
    return At<void*>(entity, 0x18);
}

void SetHeading(void* entity, float angle) {
    if (void* matrix = At<void*>(entity, 0x18))
        ExtSetRotateZOnly(matrix, angle);
    else
        At<float>(entity, 0x14) = angle;
}

template <typename Ret, typename... Args>
Ret VCall(const void* obj, std::size_t slot, Args... args) {
    using Fn = Ret (*)(const void*, Args...);
    void* const* vtable = At<void* const*>(obj, 0);
    return reinterpret_cast<Fn>(vtable[slot])(obj, args...);
}

// Anim block index of an assoc group (32-byte assoc groups and
// anim blocks, TERAMATI); block may be resolved by name first.
int32 AnimBlockIndex(void* block) {
    return static_cast<int32>(
        (static_cast<uint8*>(block) -
         reinterpret_cast<uint8*>(animBlocks)) >>
        5);
}
void* AssocGroupBlock(int32 group) {
    return At<void*>(animAssocGroups,
                     static_cast<std::size_t>(group) * 0x20);
}

// Inline CTaskSimpleHoldEntity (pickUp=false, 0x58) /
// CTaskSimplePickUpEntity (true, 0x68) construction, exactly
// as inlined in CreateNextSubTask: heading offset (+0x28) and
// anim flags (+0x34) are never written (quirk).
void* MakeHoldEntity(void* entity, const CVector& offset,
                     int32 animId, int32 animGroup, bool pickUp,
                     float pickUpFloat, const CVector& target) {
    void* task = ExtTaskNew(pickUp ? 0x68 : 0x58);
    ExtTaskSimpleCtor(task);
    At<void*>(task, 0) = vtHoldEntity + 0x10;
    At<void*>(task, 0x10) = entity;
    At<CVector>(task, 0x18) = offset;
    At<uint16>(task, 0x24) = 0x106; // bone 6, orientate 1
    At<int32>(task, 0x2C) = animId;
    At<int32>(task, 0x30) = animGroup;
    At<void*>(task, 0x38) = nullptr;
    At<void*>(task, 0x40) = nullptr;
    At<uint8>(task, 0x48) = 0; // isFinished
    At<uint8>(task, 0x49) = 1; // isFirstTime
    At<uint8>(task, 0x4A) = 0; // dontDropWhenAnimDone
    At<void*>(task, 0x50) = nullptr;
    if (entity) {
        At<uint64>(entity, 0x28) |= 0x400;
        ExtRegisterReference(entity,
                             &At<void*>(task, 0x10));
    }
    if (pickUp) {
        At<float>(task, 0x58) = pickUpFloat;
        At<CVector>(task, 0x5C) = target;
        At<void*>(task, 0) = vtPickUpEntity + 0x10;
    }
    return task;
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

} // namespace

int32 CTaskComplexGoPickUpEntity::MAX_GOTO_TIME = 5000;
int32 CTaskComplexGoPickUpEntity::MAX_PICKUP_TIME = 8000;

CTaskComplexGoPickUpEntity::CTaskComplexGoPickUpEntity(
    CEntity* entity, AssocGroupId animGroup)
    : m_pEntity(entity),
      m_vecOffset(-999.0f, 0.0f, 0.0f),
      m_vecTarget(-999.0f, 0.0f, 0.0f),
      m_nAnimGroup(animGroup) {
    if (m_pEntity)
        ExtRegisterReference(m_pEntity,
                             reinterpret_cast<void**>(&m_pEntity));
    m_nStartTime = 0;
    m_bAnimBlockRef = false;
}

CTaskComplexGoPickUpEntity::~CTaskComplexGoPickUpEntity() {
    if (m_pEntity)
        ExtCleanUpOldReference(
            m_pEntity, reinterpret_cast<void**>(&m_pEntity));
    if (m_bAnimBlockRef) {
        ExtRemoveAnimBlockRef(
            AnimBlockIndex(AssocGroupBlock(m_nAnimGroup)));
        m_bAnimBlockRef = false;
    }
}

CTask* CTaskComplexGoPickUpEntity::CreateFirstSubTask(CPed* ped) {
    void* entity = m_pEntity;
    if (!entity)
        return nullptr;
    m_nStartTime = timerMs;
    const CVector pedPos = Pos(ped);
    const CVector entityPos = Pos(entity);
    const float dx = pedPos.x - entityPos.x;
    const float dy = pedPos.y - entityPos.y;
    const float dz = pedPos.z - entityPos.z;

    // Col model bounds (min at +0x00, max at +0x0C).
    void* modelInfo = modelInfoPtrs[At<int16>(entity, 0x32)];
    const void* col = At<void*>(modelInfo, 0x30);
    const float minX = At<float>(col, 0x0);
    const float minY = At<float>(col, 0x4);
    const float minZ = At<float>(col, 0x8);
    const float maxX = At<float>(col, 0xC);
    const float maxY = At<float>(col, 0x10);
    const float maxZ = At<float>(col, 0x14);

    m_vecOffset = CVector(-0.2f, -0.2f - minY, -minZ);

    if (maxX > maxY + maxY) {
        SetHeading(entity, std::atan2(-dx, dy));
    } else if (maxY > maxX + maxX) {
        SetHeading(entity, std::atan2(-dx, dy) - 1.5707964f);
    } else {
        void* matrix = EnsureMatrix(entity);
        // No null check on this reload in the original.
        if (At<float>(matrix, 0x28) < 0.9f) {
            void* m = At<void*>(entity, 0x18);
            if (m) {
                const float angle =
                    std::atan2(-At<float>(m, 0x10), At<float>(m, 0x14));
                ExtSetRotateZOnly(m, angle);
            }
        }
    }

    entity = m_pEntity;
    if ((At<uint8>(entity, 0x5A) & 7) == 4) { // object
        At<int32>(entity, 0x68) = 0;
        At<uint64>(entity, 0x6C) = 0;
        At<int32>(entity, 0x74) = 0;
        At<void*>(entity, 0x78) = nullptr;
        // CEntity vtable slot 5, name BELUM TERBUKTI.
        VCall<void>(entity, 5, 1);
        entity = m_pEntity;
    }
    if (void* rw = At<void*>(entity, 0x20)) {
        void* frame = At<void*>(rw, 0x8);
        void* rwMatrix = static_cast<uint8*>(frame) + 0x20;
        if (void* matrix = At<void*>(entity, 0x18))
            ExtMatrixUpdateRwMatrix(matrix, rwMatrix);
        else
            ExtTransformUpdateRwMatrix(
                static_cast<uint8*>(entity) + 0x8, rwMatrix);
    }

    void* matrix = EnsureMatrix(entity);
    const float rightX = At<float>(matrix, 0x0);
    const float rightY = At<float>(matrix, 0x4);
    const float rightZ = At<float>(matrix, 0x8);
    const float partial = std::fma(dx, rightX, dy * rightY);
    const float dotRight = std::fma(dz, rightZ, partial);
    matrix = EnsureMatrix(entity);
    const float upX = At<float>(matrix, 0x10);
    const float upZ = At<float>(matrix, 0x18);
    // Literal mix from the disassembly (quirk): the dy*up.y
    // term is computed and discarded, partial right terms are
    // kept; this is NOT dot(diff, up).
    const float mix = std::fma(dx, upX, partial) + dz * upZ;

    if (dotRight > std::fabs(mix)) {
        m_vecTarget.x = maxX + 0.4f;
        m_vecTarget.y = 0.0f;
    } else if (dotRight < -std::fabs(mix)) {
        m_vecTarget.x = minX - 0.4f;
        m_vecTarget.y = 0.0f;
    } else {
        m_vecTarget.x = 0.0f;
        m_vecTarget.y = mix > 0.0f ? maxY + 0.4f : minY - 0.4f;
    }
    m_vecTarget.z = maxZ + 1.0f;

    matrix = EnsureMatrix(entity);
    const CVector world = ExtMatrixMul(matrix, m_vecTarget);
    void* task = ExtTaskNew(0x38);
    ExtGoToPointAndStandStillCtor(task, 4, world, 0.2f, 0.0f,
                                  false, true);
    return static_cast<CTask*>(task);
}

CTask* CTaskComplexGoPickUpEntity::CreateNextSubTask(CPed* ped) {
    if (!m_pEntity)
        return nullptr;
    const int32 type = VCall<int32>(m_pSubTask, 5); // no null check
    if (type == 308) { // pick-up done: hold as secondary 4
        m_nStartTime = timerMs;
        void* intel = At<void*>(ped, 0x538);
        void* taskManager = static_cast<uint8*>(intel) + 0x8;
        if (ExtGetTaskSecondary(taskManager, 4))
            return nullptr;
        void* task = MakeHoldEntity(m_pEntity, m_vecOffset, 0x13E,
                                    0x51, false, 0.0f, m_vecTarget);
        ExtSetTaskSecondary(taskManager, task, 4);
        return nullptr;
    }
    if (type == 903) { // go-to done: face the entity
        const CVector entityPos = Pos(m_pEntity);
        const CVector pedPos = Pos(ped);
        void* task = ExtTaskNew(0x20);
        const float heading = std::atan2(
            -(entityPos.x - pedPos.x), entityPos.y - pedPos.y);
        ExtAchieveHeadingCtor(task, heading, 1.0f, 0.001f);
        return static_cast<CTask*>(task);
    }
    if (type != 902) // achieve-heading done: pick up
        return nullptr;
    float pickUpFloat = 0.6f;
    if (m_nAnimGroup == 0x51) {
        const float entityZ = Pos(m_pEntity).z;
        const void* col = ExtGetColModel(m_pEntity);
        const float baseZ = entityZ + At<float>(col, 0x8); // min.z
        const float pedZ = Pos(ped).z;
        if (pedZ < baseZ) {
            m_nAnimGroup = static_cast<AssocGroupId>(0x53);
            pickUpFloat = 0.2f;
        } else if (pedZ < baseZ + 0.55f) {
            m_nAnimGroup = static_cast<AssocGroupId>(0x52);
            pickUpFloat = 0.26666668f;
        }
    }
    void* task = MakeHoldEntity(m_pEntity, m_vecOffset, 0x13D,
                                m_nAnimGroup, true, pickUpFloat,
                                m_vecTarget);
    return static_cast<CTask*>(task);
}

CTask* CTaskComplexGoPickUpEntity::ControlSubTask(CPed* ped) {
    if (m_nAnimGroup != 0 && !m_bAnimBlockRef) {
        void* block = AssocGroupBlock(m_nAnimGroup);
        if (!block)
            block = ExtGetAnimationBlock(
                ExtGetAnimBlockName(m_nAnimGroup));
        const int32 index = AnimBlockIndex(block);
        if (At<uint8>(block, 0x10)) { // loaded
            ExtAddAnimBlockRef(index);
            m_bAnimBlockRef = true;
        } else {
            ExtRequestModel(index + 0x63E7, 8);
        }
    }
    if (!m_pSubTask)
        return m_pSubTask;
    const int32 type = VCall<int32>(m_pSubTask, 5);
    if (type == 308) {
        if (At<void*>(m_pSubTask, 0x50)) // anim playing
            return m_pSubTask;
        if (At<uint8>(m_pSubTask, 0x48)) // isFinished
            return m_pSubTask;
        if (static_cast<uint32>(timerMs) <=
            static_cast<uint32>(m_nStartTime + MAX_PICKUP_TIME))
            return m_pSubTask;
    } else if (type == 903) {
        if (static_cast<uint32>(timerMs) <=
            static_cast<uint32>(m_nStartTime + MAX_GOTO_TIME)) {
            if (!At<void*>(ped, 0x540))
                return m_pSubTask;
            void* pad = ExtGetPadFromPlayer(ped);
            if (!pad)
                return m_pSubTask;
            const float leftRight = static_cast<float>(
                static_cast<int16>(ExtGetPedWalkLeftRight(pad)));
            const float upDown = static_cast<float>(
                static_cast<int16>(ExtGetPedWalkUpDown(pad)));
            const float targetX = At<float>(m_pSubTask, 0x1C);
            const float targetY = At<float>(m_pSubTask, 0x20);
            const CVector pedPos = Pos(ped);
            const float heading = std::atan2(-(targetX - pedPos.x),
                                             targetY - pedPos.y);
            float stickAngle = ExtGetRadianAngleBetweenPoints(
                                   0.0f, 0.0f, -leftRight, upDown) -
                               At<float>(theCamera, 0x154);
            if (stickAngle > heading + 3.1415927f)
                stickAngle += -6.2831855f;
            else if (stickAngle < heading - 3.1415927f)
                stickAngle += 6.2831855f;
            if (ExtJumpJustDown(pad) || ExtSprintJustDown(pad))
                goto abort;
            const float magnitude =
                std::sqrt(upDown * upDown + leftRight * leftRight) *
                0.0078125f;
            if (magnitude <= 0.75f)
                return m_pSubTask;
            if (std::fabs(stickAngle - heading) <= 0.7853982f)
                return m_pSubTask;
        }
    } else {
        return m_pSubTask;
    }
abort:
    VCall<bool>(m_pSubTask, 7, ped, 1, nullptr); // MakeAbortable
    return nullptr;
}

CTask* CTaskComplexGoPickUpEntity::Clone() const {
    return new CTaskComplexGoPickUpEntity(m_pEntity, m_nAnimGroup);
}

int32 CTaskComplexGoPickUpEntity::GetTaskType() const {
    return 310;
}

void CTaskComplexGoPickUpEntity::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 310) {
        ExtClassSerializeError(310, GetTaskType());
        return;
    }
    if (!m_pEntity) {
        SaveValue<int32>(0);
    } else {
        const int32 entityType = At<uint8>(m_pEntity, 0x5A) & 7;
        SaveValue<int32>(entityType);
        if (entityType == 2)
            SaveValue<int32>(ExtGettPoolVehicleRef(m_pEntity));
        else if (entityType == 4)
            SaveValue<int32>(ExtGettPoolObjRef(m_pEntity));
        else if (entityType == 3)
            SaveValue<int32>(ExtGettPoolPedRef(m_pEntity));
    }
    SaveValue<int32>(m_nAnimGroup);
}

CTask* CTaskComplexGoPickUpEntity::CreateTask() {
    const int32 entityType = LoadValue<int32>();
    void* entity = nullptr;
    if (entityType == 2 || entityType == 3 || entityType == 4) {
        const int32 ref = LoadValue<int32>();
        if (ref != -1) {
            if (entityType == 2)
                entity = ExtPoolsGetVehicle(ref);
            else if (entityType == 4)
                entity = ExtPoolsGetObject(ref);
            else
                entity = ExtPoolsGetPed(ref);
        }
    }
    const int32 animGroup = LoadValue<int32>();
    return new CTaskComplexGoPickUpEntity(
        static_cast<CEntity*>(entity),
        static_cast<AssocGroupId>(animGroup));
}
