// CTaskSimpleBeKickedOnGround — see
// TaskSimpleBeKickedOnGround.h. Bodies reimplemented from the
// arm64 disassembly at 0x5E1864..0x5E1B1C and
// 0x5EE544..0x5EE590 of the locked target build. Reversed,
// NOT verified on device.
//
// Raw-offset field map for the forward-declared classes
// (TERAMATI from the accesses below; names INFERENSI where the
// owning class is not reversed yet):
//   CPed/CEntity: +0x20 clump, +0x5A8 pointer to a struct
//     whose +0x18 int32 is passed as the bone/node id to
//     RpHAnimIDGetIndex (INFERENSI).
//   CAnimBlendAssociation: +0x34 blend delta (float),
//     +0x46 flags (uint16).

#include "TaskSimpleBeKickedOnGround.h"

#include <cstddef>

namespace {

template <typename T>
T& At(void* p, int32 offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(p) + offset);
}

using AnimCallback = void (*)(CAnimBlendAssociation*, void*);

struct RwV3d {
    float x, y, z;
};

// --- externals (asm labels, original mangled names) ------------
extern "C" {
bool ExtKickingWhenDown()
    asm("_ZN13CLocalisation15KickingWhenDownEv");
void* ExtGetFirstAssociation(void* clump, uint32 mask)
    asm("_Z35RpAnimBlendClumpGetFirstAssociationP7RpClumpj");
void* ExtBlendAnimation(void* clump, int32 group, int32 anim,
                        float delta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump"
        "12AssocGroupId11AnimationIdf");
void ExtSetCurrentTime(void* anim, float time)
    asm("_ZN21CAnimBlendAssociation14SetCurrentTimeEf");
void ExtSetFinishCallback(void* anim, AnimCallback cb, void* data)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallback"
        "EPFvPS_PvES1_");
void ExtDefaultAnimCB(CAnimBlendAssociation* anim, void* data)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCB"
        "EP21CAnimBlendAssociationPv");
void* ExtGetAnimHierarchy(void* clump)
    asm("_Z29GetAnimHierarchyFromSkinClumpP7RpClump");
int32 ExtHAnimIdGetIndex(void* hierarchy, int32 id)
    asm("_Z17RpHAnimIDGetIndexP16RpHAnimHierarchyi");
void* ExtHAnimGetMatrixArray(void* hierarchy)
    asm("_Z30RpHAnimHierarchyGetMatrixArrayP16RpHAnimHierarchy");
void* ExtTransformPoints(RwV3d* out, const RwV3d* in, int32 count,
                         const void* matrix)
    asm("_Z20RwV3dTransformPointsP5RwV3dPKS_iPK11RwMatrixTag");
} // extern "C"

} // namespace

CTaskSimpleBeKickedOnGround::CTaskSimpleBeKickedOnGround()
    : m_bIsFinished(false), m_pAnim(nullptr) {}

CTaskSimpleBeKickedOnGround::~CTaskSimpleBeKickedOnGround() {
    if (m_pAnim) {
        At<float>(m_pAnim, 0x34) = -4.0f; // blend delta
        ExtSetFinishCallback(m_pAnim, ExtDefaultAnimCB, nullptr);
        // m_pAnim deliberately not nulled (quirk, TERAMATI).
    }
}

CTask* CTaskSimpleBeKickedOnGround::Clone() const {
    return new CTaskSimpleBeKickedOnGround();
}

int32 CTaskSimpleBeKickedOnGround::GetTaskType() const {
    return 1007;
}

bool CTaskSimpleBeKickedOnGround::MakeAbortable(
    CPed* /*ped*/, int32 priority, const CEvent* /*event*/) {
    if (static_cast<uint32>(priority) - 1u <= 1u) {
        if (m_pAnim) {
            ExtSetFinishCallback(m_pAnim, ExtDefaultAnimCB,
                                 nullptr);
            m_pAnim = nullptr;
        }
        // m_bIsFinished deliberately not set (quirk, TERAMATI).
        return true;
    }
    if (m_pAnim) {
        At<uint16>(m_pAnim, 0x46) |= 4; // flags bit 2
        At<float>(m_pAnim, 0x34) = -4.0f;
        // Anim pointer and finish callback kept (quirk).
    }
    return false;
}

void CTaskSimpleBeKickedOnGround::FinishAnimBeKickedOnGroundCB(
    CAnimBlendAssociation* /*anim*/, void* data) {
    auto* task =
        static_cast<CTaskSimpleBeKickedOnGround*>(data);
    task->m_pAnim = nullptr;
    task->m_bIsFinished = true;
}

void CTaskSimpleBeKickedOnGround::StartAnim(CPed* ped) {
    if (!ExtKickingWhenDown()) {
        m_bIsFinished = true;
        return;
    }
    void* clump = At<void*>(ped, 0x20);
    void* existing = ExtGetFirstAssociation(clump, 0x800);
    const int32 animId = existing ? 39 : 36;
    m_pAnim = static_cast<CAnimBlendAssociation*>(
        ExtBlendAnimation(clump, 0, animId, 8.0f));
    ExtSetCurrentTime(m_pAnim, 0.0f);
    At<uint16>(m_pAnim, 0x46) |= 1;    // flags bit 0
    At<uint16>(m_pAnim, 0x46) &= 0xFFF7; // clear bit 3
    if (ExtKickingWhenDown()) {
        // Dead transform: zero vector through the bone matrix,
        // result discarded (quirk, TERAMATI). Matrix stride
        // is 64 bytes, index sign-extended from int32.
        RwV3d point{0.0f, 0.0f, 0.0f};
        // Clump reloaded from the ped here (TERAMATI).
        void* hierarchy =
            ExtGetAnimHierarchy(At<void*>(ped, 0x20));
        void* boneStruct = At<void*>(ped, 0x5A8);
        const int32 index =
            ExtHAnimIdGetIndex(hierarchy,
                               At<int32>(boneStruct, 0x18));
        char* matrices =
            static_cast<char*>(ExtHAnimGetMatrixArray(hierarchy));
        ExtTransformPoints(&point, &point, 1,
                           matrices +
                               static_cast<std::ptrdiff_t>(index) *
                                   64);
    }
    ExtSetFinishCallback(m_pAnim, FinishAnimBeKickedOnGroundCB,
                         this);
}

bool CTaskSimpleBeKickedOnGround::ProcessPed(CPed* ped) {
    if (m_bIsFinished)
        return true;
    if (m_pAnim)
        return false;
    StartAnim(ped);
    return false;
}
