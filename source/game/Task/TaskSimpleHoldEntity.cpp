// CTaskSimpleHoldEntity — see TaskSimpleHoldEntity.h. Bodies
// reimplemented from the arm64 disassembly at
// 0x65E724..0x65F9F8, 0x661758 (dtor) and 0x661C10..0x661D84
// (Clone/GetTaskType) of the locked target build. Reversed,
// NOT verified on device.
//
// Raw-offset field map for the forward-declared classes
// (TERAMATI from the accesses below; names INFERENSI where
// the owning class is not reversed yet):
//   CEntity/CPhysical/CObject: +0x08 simple-transform pos
//     (heading float at +0x14), +0x18 matrix*, +0x20 rw
//     object*, +0x28 flags (uint64; bit 0, bit 7 copied from
//     ped, bit 10 set on register, bit 11 set in dtor),
//     +0x5A type byte (low 3 bits, 4 = object), +0x64 int32
//     (bit 2 gates DropEntity throw path, bit 25 set while
//     held), +0x68 velocity, +0xE8 byte cleared while held,
//     +0x180 ped* set on drop, +0x1A0 object state byte
//     (2/3/6 tested, set to 3), +0x1A5 flag byte (bit 5 =
//     sound-event gate), +0x1B4 int32 zeroed on drop.
//     Vtable slot 5 (bool arg) and slot 14 (bool arg, bool
//     result) are called on the held entity (names BELUM
//     TERBUKTI).
//   CPed: +0x08 pos, +0x18 matrix*, +0x20 clump, +0x28 flags,
//     +0x68 velocity, +0x538 intelligence* (task manager at
//     +0x08, event group at +0xC8), +0x540 ptr gating the
//     drop sound event, +0x58D flag byte (bit 2 = orientate
//     to bone), +0x598 bone node ptr array (stride 8, id
//     int32 at +0x18 in a node), +0x634/+0x638 floats the
//     PickUp path nudges, +0x6C4 heading, +0x6C8 heading
//     written by the PickUp path.
//   CAnimBlendAssociation: +0x30 blend amount, +0x34 blend
//     delta, +0x38 current time, +0x46 flags (uint16).
//   CAnimBlock: +0x10 loaded byte. CColModel: +0x08 float
//     subtracted from drop height. CColPoint: pos at +0x00.
//   Subclass fields: +0x58 float (PickUp/PutDown anim-time
//     threshold), +0x5C CVector (PickUp target offset).

#include "TaskSimpleHoldEntity.h"

#include <cmath>
#include <cstddef>
#include <cstdlib>

extern CVector ExtMatrixMulVector(const void* matrix, const CVector& vec)
    asm("_ZmlRK7CMatrixRK7CVector");
extern CVector ExtMultiply3x3(const void* matrix, const CVector& vec)
    asm("_Z11Multiply3x3RK7CMatrixRK7CVector");

namespace {

template <typename T>
T& At(void* p, int32 offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(p) + offset);
}
template <typename T>
const T& At(const void* p, int32 offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(p) + offset);
}

using AnimCallback = void (*)(CAnimBlendAssociation*, void*);

// --- externals (asm labels, original mangled names) ------------
extern "C" {
void ExtTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void* ExtGetColModel(void* entity) asm("_ZN7CEntity11GetColModelEv");
void ExtUpdateRwFrame(void* entity)
    asm("_ZN7CEntity13UpdateRwFrameEv");
void* ExtGetAnimationBlock(const char* name)
    asm("_ZN12CAnimManager17GetAnimationBlockEPKc");
void* ExtGetAnimation(const char* name, const void* block)
    asm("_ZN12CAnimManager12GetAnimationEPKcPK10CAnimBlock");
void ExtAddAnimBlockRef(int32 index)
    asm("_ZN12CAnimManager15AddAnimBlockRefEi");
void ExtRemoveAnimBlockRef(int32 index)
    asm("_ZN12CAnimManager18RemoveAnimBlockRefEi");
const char* ExtGetAnimBlockName(int32 group)
    asm("_ZN12CAnimManager16GetAnimBlockNameE12AssocGroupId");
void* ExtBlendAnimationHierarchy(void* clump, void* hierarchy,
                                 int32 flags, float delta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClumpP19CAnimBlendHierarchyif");
void* ExtBlendAnimationGroup(void* clump, int32 group, int32 anim,
                             float delta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf");
void ExtSetFinishCallback(void* anim, AnimCallback cb, void* data)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallbackEPFvPS_PvES1_");
void ExtSetDeleteCallback(void* anim, AnimCallback cb, void* data)
    asm("_ZN21CAnimBlendAssociation17SetDeleteCallbackEPFvPS_PvES1_");
void ExtDefaultAnimCB(CAnimBlendAssociation* anim, void* data)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv");
void ExtAddToMovingList(void* physical)
    asm("_ZN9CPhysical15AddToMovingListEv");
void ExtRemoveFromMovingList(void* physical)
    asm("_ZN9CPhysical20RemoveFromMovingListEv");
void ExtEventEditableResponseCtor(void* self)
    asm("_ZN22CEventEditableResponseC2Ev");
void ExtEventEditableResponseDtor(void* self)
    asm("_ZN22CEventEditableResponseD2Ev");
void* ExtGetEventGlobalGroup() asm("_Z19GetEventGlobalGroupv");
void ExtEventGroupAdd(void* group, void* event, bool flag)
    asm("_ZN11CEventGroup3AddER6CEventb");
bool ExtProcessVerticalLine(const CVector& point, float endZ,
                            void* colPoint, void** entity,
                            bool a, bool b, bool c, bool d, bool e,
                            bool f, void* poly)
    asm("_ZN6CWorld19ProcessVerticalLineERK7CVectorfR9CColPointRP7CEntitybbbbbbP15CStoredCollPoly");
void* ExtGetTaskSecondary(const void* taskManager, int32 slot)
    asm("_ZNK12CTaskManager16GetTaskSecondaryEi");
void ExtAllocateMatrix(void* placeable)
    asm("_ZN10CPlaceable14AllocateMatrixEv");
void ExtSimpleTransformUpdateMatrix(const void* transform,
                                    void* matrix)
    asm("_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix");
void ExtSimpleTransformUpdateRwMatrix(const void* transform,
                                      void* rwMatrix)
    asm("_ZNK16CSimpleTransform14UpdateRwMatrixEP11RwMatrixTag");
void ExtMatrixUpdateRwMatrix(const void* matrix, void* rwMatrix)
    asm("_ZNK7CMatrix14UpdateRwMatrixEP11RwMatrixTag");
void ExtMatrixCopyCtor(void* self, const void* other)
    asm("_ZN7CMatrixC1ERKS_");
void ExtMatrixDtor(void* self) asm("_ZN7CMatrixD1Ev");
void ExtMatrixRotateZ(void* self, float angle)
    asm("_ZN7CMatrix7RotateZEf");
void ExtMatrixAssign(void* self, const void* other)
    asm("_ZN7CMatrixaSERKS_");
void ExtMatrixUpdateMatrix(void* self, const void* rwMatrix)
    asm("_ZN7CMatrix12UpdateMatrixEP11RwMatrixTag");
void* ExtGetAnimHierarchyFromSkinClump(void* clump)
    asm("_Z29GetAnimHierarchyFromSkinClumpP7RpClump");
int32 ExtRpHAnimIDGetIndex(void* hierarchy, int32 id)
    asm("_Z17RpHAnimIDGetIndexP16RpHAnimHierarchyi");
char* ExtRpHAnimHierarchyGetMatrixArray(void* hierarchy)
    asm("_Z30RpHAnimHierarchyGetMatrixArrayP16RpHAnimHierarchy");
void ExtRwV3dTransformPoints(CVector* out, const CVector* in,
                             int32 count, const void* matrix)
    asm("_Z20RwV3dTransformPointsP5RwV3dPKS_iPK11RwMatrixTag");
bool ExtPedIsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");
void* ExtGetPadFromPlayer(void* ped)
    asm("_ZN10CPlayerPed16GetPadFromPlayerEv");
bool ExtDropItemJustDown(void* pad) asm("_ZN4CPad16DropItemJustDownEv");
void ExtEventScriptCommandCtor(void* self, int32 type, void* task,
                               bool flag)
    asm("_ZN19CEventScriptCommandC1EiP5CTaskb");
void ExtEventScriptCommandDtor(void* self)
    asm("_ZN19CEventScriptCommandD1Ev");
void ExtRequestModel(int32 model, int32 flags)
    asm("_ZN10CStreaming12RequestModelEii");

extern char animBlocks[] asm("_ZN12CAnimManager14ms_aAnimBlocksE");
extern char* animAssocGroups
    asm("_ZN12CAnimManager19ms_aAnimAssocGroupsE");
extern uint16 noTempObjects asm("_ZN7CObject14nNoTempObjectsE");
extern uint32 timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern float timerTimeStep asm("_ZN6CTimer12ms_fTimeStepE");
extern char eventSoundQuietVTable[]
    asm("_ZTV16CEventSoundQuiet");
extern char taskSimplePutDownVTable[]
    asm("_ZTV24CTaskSimplePutDownEntity");
} // extern "C"


template <typename Ret, typename... Args>
Ret VCall(const void* obj, std::size_t slot, Args... args) {
    using Fn = Ret (*)(const void*, Args...);
    void* const* vtable = At<void* const*>(obj, 0);
    return reinterpret_cast<Fn>(vtable[slot])(obj, args...);
}

int32 AnimBlockIndex(const void* block) {
    const auto diff = static_cast<const char*>(block) - animBlocks;
    return static_cast<int32>(
        static_cast<uint64>(diff) >> 5);
}

// Position of a placeable: matrix translation if it has a
// matrix, else the simple-transform position (TERAMATI
// pattern throughout).
CVector& PlaceablePos(void* p) {
    void* matrix = At<void*>(p, 0x18);
    return matrix ? At<CVector>(matrix, 0x30)
                  : At<CVector>(p, 0x08);
}

void SetPlaceablePos(void* p, const CVector& pos) {
    void* matrix = At<void*>(p, 0x18);
    if (matrix)
        At<CVector>(matrix, 0x30) = pos;
    else
        At<CVector>(p, 0x08) = pos;
}

void UpdateEntityRw(void* entity) {
    void* rwObject = At<void*>(entity, 0x20);
    if (rwObject) {
        void* rwMatrix = At<char*>(rwObject, 0x08) + 0x20;
        void* matrix = At<void*>(entity, 0x18);
        if (matrix)
            ExtMatrixUpdateRwMatrix(matrix, rwMatrix);
        else
            ExtSimpleTransformUpdateRwMatrix(
                static_cast<char*>(entity) + 0x08, rwMatrix);
    }
    ExtUpdateRwFrame(entity);
}

void* EnsureMatrix(void* placeable) {
    void* matrix = At<void*>(placeable, 0x18);
    if (!matrix) {
        ExtAllocateMatrix(placeable);
        ExtSimpleTransformUpdateMatrix(
            static_cast<char*>(placeable) + 0x08,
            At<void*>(placeable, 0x18));
        matrix = At<void*>(placeable, 0x18);
    }
    return matrix;
}

constexpr int32 kAnimNone = 0xBF;
constexpr int32 kTypeHold = 307;
constexpr int32 kTypePickUp = 308;
constexpr int32 kTypePutDown = 309;

} // namespace

int32 CTaskSimpleHoldEntity::m_nPutDownTimer = 0;

namespace {
// Shared ctor tail: fields every ctor writes, then register.
// m_fHeadingOffset/m_nAnimFlags are deliberately not touched
// here (see header quirk).
void InitHold(CTaskSimpleHoldEntity* self, CEntity* entity,
              const CVector* offset, uint8 boneId,
              uint8 orientateFlags) {
    self->m_pHoldEntity = entity;
    self->m_vecAttachOffset = CVector(0.0f, 0.0f, 0.0f);
    if (offset)
        self->m_vecAttachOffset = *offset;
    self->m_nBoneId = boneId;
    self->m_nOrientateFlags = orientateFlags;
    self->m_bIsFinished = false;
    self->m_bIsFirstTime = true;
    self->m_pAnim = nullptr;
    if (entity) {
        At<uint64>(entity, 0x28) |= 0x400;
        ExtRegisterReference(
            entity,
            reinterpret_cast<void**>(&self->m_pHoldEntity));
    }
}
} // namespace

CTaskSimpleHoldEntity::CTaskSimpleHoldEntity(
    CEntity* entity, const CVector* offset, uint8 boneId,
    uint8 orientateFlags, AnimationId animId,
    AssocGroupId animGroup, bool dontDropWhenAnimDone)
{
    m_nAnimId = animId;
    m_nAnimGroup = animGroup;
    m_pAnimBlock = nullptr;
    m_pAnimHierarchy = nullptr;
    m_bDontDropWhenAnimDone = dontDropWhenAnimDone;
    InitHold(this, entity, offset, boneId, orientateFlags);
}

CTaskSimpleHoldEntity::CTaskSimpleHoldEntity(
    CEntity* entity, const CVector* offset, uint8 boneId,
    uint8 orientateFlags, const char* animName,
    const char* blockName, int32 animFlags)
{
    m_nAnimId = static_cast<AnimationId>(kAnimNone);
    m_nAnimGroup = static_cast<AssocGroupId>(0);
    m_bDontDropWhenAnimDone = false;
    InitHold(this, entity, offset, boneId, orientateFlags);
    m_nAnimFlags = animFlags;
    m_pAnimBlock = static_cast<CAnimBlock*>(
        ExtGetAnimationBlock(blockName));
    m_pAnimHierarchy = static_cast<CAnimBlendHierarchy*>(
        ExtGetAnimation(animName, m_pAnimBlock));
    ExtAddAnimBlockRef(AnimBlockIndex(m_pAnimBlock));
}

CTaskSimpleHoldEntity::CTaskSimpleHoldEntity(
    CEntity* entity, const CVector* offset, uint8 boneId,
    uint8 orientateFlags, CAnimBlock* animBlock,
    CAnimBlendHierarchy* animHierarchy, int32 animFlags)
{
    m_fHeadingOffset = 0.0f;
    m_nAnimId = static_cast<AnimationId>(kAnimNone);
    m_nAnimGroup = static_cast<AssocGroupId>(0);
    m_bDontDropWhenAnimDone = false;
    InitHold(this, entity, offset, boneId, orientateFlags);
    m_nAnimFlags = animFlags;
    m_pAnimBlock = animBlock;
    m_pAnimHierarchy = animHierarchy;
    ExtAddAnimBlockRef(AnimBlockIndex(m_pAnimBlock));
}

CTaskSimpleHoldEntity::~CTaskSimpleHoldEntity() {
    if (!m_bIsFirstTime && m_pHoldEntity) {
        At<uint64>(m_pHoldEntity, 0x28) &= ~uint64(0x400);
        ExtCleanUpOldReference(
            m_pHoldEntity,
            reinterpret_cast<void**>(&m_pHoldEntity));
        At<uint64>(m_pHoldEntity, 0x28) |= 0x800;
        m_pHoldEntity = nullptr;
    }
    if (m_pAnim)
        ExtSetFinishCallback(m_pAnim, ExtDefaultAnimCB, nullptr);
    if (m_pAnimBlock)
        ExtRemoveAnimBlockRef(AnimBlockIndex(m_pAnimBlock));
}

CTask* CTaskSimpleHoldEntity::Clone() const {
    if (m_pAnimHierarchy)
        return new CTaskSimpleHoldEntity(
            m_pHoldEntity, &m_vecAttachOffset, m_nBoneId,
            m_nOrientateFlags, m_pAnimBlock, m_pAnimHierarchy,
            m_nAnimFlags);
    return new CTaskSimpleHoldEntity(
        m_pHoldEntity, &m_vecAttachOffset, m_nBoneId,
        m_nOrientateFlags, m_nAnimId, m_nAnimGroup, false);
}

int32 CTaskSimpleHoldEntity::GetTaskType() const {
    return kTypeHold;
}

void CTaskSimpleHoldEntity::ReleaseEntity() {
    if (m_pHoldEntity) {
        ExtCleanUpOldReference(
            m_pHoldEntity,
            reinterpret_cast<void**>(&m_pHoldEntity));
        m_pHoldEntity = nullptr;
    }
}

bool CTaskSimpleHoldEntity::CanThrowEntity() {
    return m_pHoldEntity && m_nOrientateFlags == 0x10 &&
           m_nBoneId == 6;
}

void CTaskSimpleHoldEntity::PlayAnim(AnimationId animId,
                                     AssocGroupId animGroup) {
    m_nAnimId = animId;
    m_nAnimGroup = animGroup;
}

void CTaskSimpleHoldEntity::FinishAnimHoldEntityCB(
    CAnimBlendAssociation* anim, void* data) {
    auto* self = static_cast<CTaskSimpleHoldEntity*>(data);
    if (self->m_bDontDropWhenAnimDone) {
        self->m_pAnim = nullptr;
        self->m_nAnimId = static_cast<AnimationId>(kAnimNone);
        self->m_nAnimGroup = static_cast<AssocGroupId>(0);
        return;
    }
    if (self->GetTaskType() == kTypePickUp &&
        At<float>(anim, 0x30) > 0.0f)
        self->ReleaseEntity();
    self->m_pAnim = nullptr;
    self->m_bIsFinished = true;
}

bool CTaskSimpleHoldEntity::MakeAbortable(CPed* ped,
                                          int32 priority,
                                          const CEvent*) {
    if (static_cast<uint32>(priority - 1) <= 1) {
        if (m_pAnim) {
            At<float>(m_pAnim, 0x34) = -1.0f;
            ExtSetFinishCallback(m_pAnim, ExtDefaultAnimCB,
                                 nullptr);
            m_pAnim = nullptr;
        }
        DropEntity(ped, true);
        m_bIsFinished = true;
        return true;
    }
    if (m_pAnim)
        At<float>(m_pAnim, 0x34) = -1.0f;
    return false;
}

void CTaskSimpleHoldEntity::DropEntity(CPed* ped,
                                       bool throwEntity) {
    if (!m_pHoldEntity)
        return;
    void* entity = m_pHoldEntity;
    At<uint64>(entity, 0x28) |= 1;
    if ((At<uint8>(entity, 0x5A) & 7) != 4) {
        ReleaseEntity();
        return;
    }
    const int32 flags64 = At<int32>(entity, 0x64);
    At<void*>(entity, 0x180) = ped;
    bool placeAtPed = false; // w22 in the original
    if ((flags64 & 4) && throwEntity) {
        if (At<uint8>(entity, 0x1A5) & 0x20) {
            placeAtPed = true;
        } else {
            const uint8 state = At<uint8>(entity, 0x1A0);
            placeAtPed = true;
            if (state != 2 && state != 6) {
                if (state != 3)
                    ++noTempObjects;
                At<uint8>(entity, 0x1A0) = 3;
                At<uint64>(entity, 0x28) &= ~uint64(0x81);
                placeAtPed = false;
                At<int32>(entity, 0x1B4) = 0;
            }
        }
    } else {
        At<int32>(entity, 0x64) = flags64 & ~0x02000000;
        if (!throwEntity) {
            placeAtPed = false;
            At<CVector>(entity, 0x68) = CVector(0, 0, 0);
        } else {
            if (At<uint32>(entity, 0x28) & 0x40004) {
                VCall<void>(entity, 5, false);
                ExtAddToMovingList(entity);
            }
            CVector& vel = At<CVector>(entity, 0x68);
            vel = At<CVector>(ped, 0x68);
            void* pedMatrix = At<void*>(ped, 0x18);
            // rand() scaled by 1/2^31 (TERAMATI constants).
            const float r1 = std::rand() * 4.6566129e-10f;
            const float side = r1 * 0.03f + 0.03f;
            vel.x += At<float>(pedMatrix, 0x10) * side;
            vel.y += At<float>(pedMatrix, 0x14) * side;
            vel.z += At<float>(pedMatrix, 0x18) * side;
            const float r2 = std::rand() * 4.6566129e-10f;
            const float fwd = r2 * 0.06f - 0.03f;
            vel.x += At<float>(pedMatrix, 0x00) * fwd;
            vel.y += At<float>(pedMatrix, 0x04) * fwd;
            vel.z += At<float>(pedMatrix, 0x08) * fwd;
            vel.x += At<float>(pedMatrix, 0x20) * 0.01f;
            vel.y += At<float>(pedMatrix, 0x24) * 0.01f;
            vel.z += At<float>(pedMatrix, 0x28) * 0.01f;
            placeAtPed = VCall<bool>(entity, 14, false);
        }
    }
    if ((At<uint8>(entity, 0x1A5) & 0x20) &&
        At<void*>(ped, 0x540) && throwEntity) {
        // CEventSoundQuiet built over a CEventEditableResponse
        // (vtable overwritten, TERAMATI).
        alignas(8) char event[0x38] = {};
        ExtEventEditableResponseCtor(event);
        At<void*>(event, 0x00) = eventSoundQuietVTable + 0x10;
        At<void*>(event, 0x18) = ped;
        At<int32>(event, 0x20) = static_cast<int32>(0xFFFF0000);
        At<float>(event, 0x24) = 60.0f;
        At<int32>(event, 0x28) = 0;
        At<uint64>(event, 0x2C) = 0;
        ExtRegisterReference(
            ped, reinterpret_cast<void**>(event + 0x18));
        // Never true as written (field is 60.0f); kept exact.
        if (At<int32>(event, 0x24) == -1) {
            At<uint32>(event, 0x24) = timerMs;
            At<CVector>(event, 0x28) =
                PlaceablePos(At<void*>(event, 0x18));
        }
        ExtEventGroupAdd(ExtGetEventGlobalGroup(), event, false);
        At<void*>(event, 0x00) = eventSoundQuietVTable + 0x10;
        if (At<void*>(event, 0x18))
            ExtCleanUpOldReference(
                At<void*>(event, 0x18),
                reinterpret_cast<void**>(event + 0x18));
        ExtEventEditableResponseDtor(event);
    }
    if (placeAtPed) {
        At<CVector>(entity, 0x68) = CVector(0, 0, 0);
        VCall<void>(entity, 5, true);
        ExtRemoveFromMovingList(entity);
        const CVector pedPos = PlaceablePos(ped);
        void* colModel = ExtGetColModel(entity);
        CVector pos = pedPos;
        pos.z = pedPos.z - 1.0f - At<float>(colModel, 0x08);
        SetPlaceablePos(entity, pos);
        UpdateEntityRw(entity);
    }
    ReleaseEntity();
}

void CTaskSimpleHoldEntity::ChoosePutDownHeight(CPed* ped) {
    void* pedMatrix = At<void*>(ped, 0x18);
    const CVector pedPos = PlaceablePos(ped);
    // Matrix row dereferenced without a null check (quirk).
    CVector point;
    point.x = At<float>(pedMatrix, 0x10) * 0.65f + pedPos.x;
    point.y = At<float>(pedMatrix, 0x14) * 0.65f + pedPos.y;
    point.z = At<float>(pedMatrix, 0x18) * 0.65f + pedPos.z +
              0.2f;
    alignas(8) char colPoint[0x40] = {};
    void* hitEntity = nullptr;
    const bool hit = ExtProcessVerticalLine(
        point, point.z - 1.5f, colPoint, &hitEntity, true,
        false, false, true, false, false, nullptr);
    int32 group = 0x51;
    if (hit) {
        const float colZ = At<float>(colPoint, 0x08);
        if (colZ >= pedPos.z - 0.2f)
            group = 0x53;
        else if (colZ >= pedPos.z - 0.7f)
            group = 0x52;
    }
    m_nAnimGroup = static_cast<AssocGroupId>(group);
    if (GetTaskType() == kTypePutDown) {
        float& threshold = At<float>(this, 0x58);
        if (group == 0x53)
            threshold = 0.43333334f;
        else if (group == 0x52)
            threshold = 0.36666667f;
        else
            threshold = 0.6f;
    }
}

void CTaskSimpleHoldEntity::StartAnim(CPed* ped) {
    if (m_pAnimHierarchy) {
        m_nAnimFlags |= 0x414;
        m_pAnim = static_cast<CAnimBlendAssociation*>(
            ExtBlendAnimationHierarchy(At<void*>(ped, 0x20),
                                       m_pAnimHierarchy,
                                       m_nAnimFlags, 4.0f));
    } else {
        if (m_nAnimGroup != 0 && !m_pAnimBlock) {
            void* block = At<void*>(
                animAssocGroups +
                    static_cast<int32>(m_nAnimGroup) * 0x20,
                0);
            if (!block)
                block = ExtGetAnimationBlock(
                    ExtGetAnimBlockName(m_nAnimGroup));
            if (!At<uint8>(block, 0x10)) {
                ExtRequestModel(AnimBlockIndex(block) + 0x63E7,
                                8);
                return;
            }
            ExtAddAnimBlockRef(AnimBlockIndex(block));
            m_pAnimBlock = static_cast<CAnimBlock*>(block);
        }
        m_pAnim = static_cast<CAnimBlendAssociation*>(
            ExtBlendAnimationGroup(At<void*>(ped, 0x20),
                                   m_nAnimGroup, m_nAnimId,
                                   4.0f));
        At<uint16>(m_pAnim, 0x46) |= 4;
        if (GetTaskType() == kTypeHold)
            At<uint16>(m_pAnim, 0x46) |= 0x400;
    }
    if (GetTaskType() == kTypePickUp)
        ExtSetFinishCallback(m_pAnim, FinishAnimHoldEntityCB,
                             this);
    else
        ExtSetDeleteCallback(m_pAnim, FinishAnimHoldEntityCB,
                             this);
}

bool CTaskSimpleHoldEntity::ProcessPed(CPed* ped) {
    void* taskManager =
        static_cast<char*>(At<void*>(ped, 0x538)) + 0x08;
    if (m_bIsFirstTime) {
        m_bIsFirstTime = false;
        if (GetTaskType() == kTypePutDown && !m_pHoldEntity &&
            !m_pAnimHierarchy && m_nAnimGroup == 0) {
            void* secondary =
                ExtGetTaskSecondary(taskManager, 4);
            if (!secondary ||
                VCall<int32>(secondary, 5) != kTypeHold)
                goto markFinished;
            {
                auto* other =
                    static_cast<CTaskSimpleHoldEntity*>(
                        ExtGetTaskSecondary(taskManager, 4));
                if (!other || !other->m_pHoldEntity ||
                    other->m_nAnimGroup == 0)
                    goto markFinished;
                m_pHoldEntity = other->m_pHoldEntity;
                ExtRegisterReference(
                    m_pHoldEntity,
                    reinterpret_cast<void**>(&m_pHoldEntity));
                m_vecAttachOffset = other->m_vecAttachOffset;
                m_nAnimId = static_cast<AnimationId>(0x13F);
                m_nAnimGroup = other->m_nAnimGroup;
                ChoosePutDownHeight(ped);
                other->ReleaseEntity();
            }
            if (!m_pHoldEntity)
                goto noEntity;
            goto setupEntity;
        markFinished:
            m_bIsFinished = true;
        }
        if (!m_pHoldEntity)
            goto noEntity;
        goto setupEntity;
    }
    if (m_bIsFinished)
        return true;
    goto animPhase;
noEntity:
    m_bIsFinished = true;
    return true;
setupEntity: {
    if (m_bIsFinished) {
        m_bIsFinished = true;
        return true;
    }
    void* entity = m_pHoldEntity;
    At<uint64>(entity, 0x28) &= ~uint64(1);
    if ((At<uint8>(entity, 0x5A) & 7) == 4) {
        if (At<uint32>(entity, 0x28) & 0x40004) {
            VCall<void>(entity, 5, false);
            ExtAddToMovingList(entity);
        }
        At<int32>(entity, 0x64) |= 0x02000000;
        At<uint8>(entity, 0xE8) = 0;
    }
    float heading;
    void* matrix = At<void*>(entity, 0x18);
    if (matrix)
        heading = std::atan2(-At<float>(matrix, 0x10),
                             At<float>(matrix, 0x14));
    else
        heading = At<float>(entity, 0x14);
    m_fHeadingOffset = heading - At<float>(ped, 0x6C4);
    if (m_bIsFinished)
        return true;
}
animPhase:
    if (!(m_nAnimId == kAnimNone && !m_pAnimHierarchy)) {
        if (m_pAnim) {
            if (At<float>(m_pAnim, 0x34) < 0.0f &&
                !m_bDontDropWhenAnimDone) {
                DropEntity(ped, true);
                if (!m_pHoldEntity)
                    return false;
                goto typePhase;
            }
        } else {
            StartAnim(ped);
        }
    }
    if (!m_pHoldEntity)
        return false;
typePhase: {
    const int32 type = GetTaskType();
    if (type == kTypeHold) {
        if (static_cast<uint32>(m_nAnimGroup - 0x51) > 2)
            return false;
        if (!ExtPedIsPlayer(ped))
            return false;
        if (!ExtDropItemJustDown(ExtGetPadFromPlayer(ped)))
            return false;
        // Inline CTaskSimplePutDownEntity construction
        // (0x60 bytes, TERAMATI field writes; m_vecAttachOffset.y,
        // m_fHeadingOffset and m_nAnimFlags left unwritten).
        char* task = static_cast<char*>(ExtTaskNew(0x60));
        ExtTaskSimpleCtor(task);
        At<void*>(task, 0x10) = nullptr;
        At<float>(task, 0x18) = 0.0f;
        At<float>(task, 0x20) = 0.0f;
        At<uint8>(task, 0x24) = 6;
        At<uint8>(task, 0x25) = 1;
        At<int32>(task, 0x2C) = kAnimNone;
        At<int32>(task, 0x30) = 0;
        At<void*>(task, 0x38) = nullptr;
        At<void*>(task, 0x40) = nullptr;
        At<uint8>(task, 0x48) = 0;
        At<uint8>(task, 0x49) = 1;
        At<uint8>(task, 0x4A) = 0;
        At<void*>(task, 0x50) = nullptr;
        At<float>(task, 0x58) = 0.6f;
        At<void*>(task, 0x00) = taskSimplePutDownVTable + 0x10;
        m_nPutDownTimer = 2000;
        alignas(8) char event[0x40] = {};
        ExtEventScriptCommandCtor(event, 3, task, false);
        ExtEventGroupAdd(
            static_cast<char*>(At<void*>(ped, 0x538)) + 0xC8,
            event, false);
        ExtEventScriptCommandDtor(event);
        return false;
    }
    if (type == kTypePutDown) {
        void* secondary = ExtGetTaskSecondary(taskManager, 4);
        if (!secondary)
            return false;
        if (VCall<int32>(secondary, 5) != kTypeHold)
            return false;
        secondary = ExtGetTaskSecondary(taskManager, 4);
        VCall<bool>(secondary, 7, ped, 1,
                    static_cast<const CEvent*>(nullptr));
        return false;
    }
    if (type != kTypePickUp)
        return false;
    if (m_pAnim &&
        At<float>(m_pAnim, 0x38) < At<float>(this, 0x58))
        return false;
    const CVector& target = At<CVector>(this, 0x5C);
    if (target.x == 0.0f && target.y == 0.0f)
        return false;
    void* entity = m_pHoldEntity;
    void* entityMatrix = EnsureMatrix(entity);
    const CVector world =
        ExtMatrixMulVector(entityMatrix, target);
    const CVector pedPos = PlaceablePos(ped);
    void* pedMatrix = At<void*>(ped, 0x18);
    const CVector diff(world.x - pedPos.x, world.y - pedPos.y,
                       world.z - pedPos.z);
    At<float>(ped, 0x634) +=
        (diff.x * At<float>(pedMatrix, 0x00) +
         diff.y * At<float>(pedMatrix, 0x04) +
         diff.z * At<float>(pedMatrix, 0x08)) *
        0.1f / timerTimeStep;
    At<float>(ped, 0x638) +=
        (diff.x * At<float>(pedMatrix, 0x10) +
         diff.y * At<float>(pedMatrix, 0x14) +
         diff.z * At<float>(pedMatrix, 0x18)) *
        0.1f / timerTimeStep;
    const CVector entityPos = PlaceablePos(entity);
    At<float>(ped, 0x6C8) =
        std::atan2(-(entityPos.x - pedPos.x),
                   entityPos.y - pedPos.y);
    return false;
}
}

bool CTaskSimpleHoldEntity::SetPedPosition(CPed* ped) {
    const int32 type = GetTaskType();
    if (type == kTypePickUp) {
        if (!m_pAnim ||
            At<float>(m_pAnim, 0x38) < At<float>(this, 0x58))
            return false;
    } else if (type == kTypePutDown && !m_bIsFirstTime) {
        if (!m_pAnim ||
            At<float>(m_pAnim, 0x38) > At<float>(this, 0x58)) {
            if (m_pHoldEntity)
                DropEntity(ped, false);
            return false;
        }
    }
    if (!m_pHoldEntity) {
        MakeAbortable(ped, 1, nullptr);
        return false;
    }
    void* entity = m_pHoldEntity;
    // Copy ped flag bit 7 into the entity flags.
    uint64 flags = At<uint64>(entity, 0x28);
    flags = (flags & ~uint64(0x80)) |
            (At<uint64>(ped, 0x28) & 0x80);
    At<uint64>(entity, 0x28) = flags;
    if (!(At<uint8>(ped, 0x58D) & 4)) {
        SetPlaceablePos(entity, PlaceablePos(ped));
        UpdateEntityRw(entity);
        return true;
    }
    // Bone matrix for m_nBoneId.
    void* hierarchy =
        ExtGetAnimHierarchyFromSkinClump(At<void*>(ped, 0x20));
    void* boneNode =
        At<void*>(ped, 0x598 + m_nBoneId * 8);
    const int32 index = ExtRpHAnimIDGetIndex(
        hierarchy, At<int32>(boneNode, 0x18));
    char* boneMatrix =
        ExtRpHAnimHierarchyGetMatrixArray(hierarchy) +
        index * 0x40;
    if (m_nOrientateFlags & 0x10) {
        CVector pos = m_vecAttachOffset;
        ExtRwV3dTransformPoints(&pos, &pos, 1, boneMatrix);
        void* entityMatrix = EnsureMatrix(entity);
        ExtMatrixUpdateMatrix(entityMatrix, boneMatrix);
        SetPlaceablePos(entity, pos);
    } else {
        CVector pos = ExtMultiply3x3(At<void*>(ped, 0x18),
                                     m_vecAttachOffset);
        pos.x += At<float>(boneMatrix, 0x30);
        pos.y += At<float>(boneMatrix, 0x34);
        pos.z += At<float>(boneMatrix, 0x38);
        alignas(8) char matrix[0x50];
        ExtMatrixCopyCtor(matrix, At<void*>(ped, 0x18));
        ExtMatrixRotateZ(matrix, m_fHeadingOffset);
        void* entityMatrix = EnsureMatrix(entity);
        ExtMatrixAssign(entityMatrix, matrix);
        SetPlaceablePos(entity, pos);
        ExtMatrixDtor(matrix);
    }
    UpdateEntityRw(entity);
    return true;
}
