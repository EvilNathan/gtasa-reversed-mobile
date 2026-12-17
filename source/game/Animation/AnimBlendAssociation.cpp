#include "AnimBlendAssociation.h"

#include <cstring>

// Reimplemented from the arm64 disassembly of the locked target:
// CAnimBlendStaticAssociation 0x461730..0x46196C,
// CAnimBlendAssociation 0x46196C..0x46210C plus
// UpdateTimeStep/UpdateTime/UpdateBlend 0x464478..0x464624.
// External calls/globals, all via PLT/GOT in the original:
//   CMemoryMgr::Malloc @ 0x6F7A68, ::Free @ 0x6F7A64
//     (declared in AnimBlendSequence.h)
//   CMemoryMgr::MallocAlign @ 0x6F7C50, ::FreeAlign @ 0x6F7C88
//   CAnimBlendNode::Init @ 0x462D6C,
//     ::FindKeyFrame(float) @ 0x463480,
//     ::SetupKeyFrameCompressed @ 0x463BE4 (parallel batch;
//     forward-declared class, called through asm labels so this
//     file does not redefine it)
//   CAnimManager::AddAnimBlockRef(int) @ 0x4688B4,
//     ::RemoveAnimBlockRef(int) @ 0x4688D4,
//     ::UncompressAnimation(CAnimBlendHierarchy*) @ 0x466740
//   RpAnimBlendClumpFindFrameFromHashKey(RpClump*, uint32)
//     @ 0x46A5A0, RpAnimBlendClumpFindBone(RpClump*, uint32)
//     @ 0x46A694 (return type AnimBlendFrameData* INFERENSI from
//     the pointer arithmetic at the call sites)
//   CDefaultAnimCallback::DefaultAnimCB(CAnimBlendAssociation*,
//     void*) @ 0x466664
//   ClumpOffset (int32 global) @ 0xBA962C: byte offset of the
//     CAnimBlendClumpData* inside an RpClump
// None of those classes are reversed in this repo yet (except the
// node, in parallel); asm labels keep the mangled names matching
// the binary without pre-empting their future headers.
extern "C" {
void* CMemoryMgr_MallocAlign(unsigned long size, unsigned long align)
    asm("_ZN10CMemoryMgr11MallocAlignEmm");
void CMemoryMgr_FreeAlign(void* ptr) asm("_ZN10CMemoryMgr9FreeAlignEPv");
void CAnimBlendNode_Init(void* node) asm("_ZN14CAnimBlendNode4InitEv");
bool CAnimBlendNode_FindKeyFrame(void* node, float time)
    asm("_ZN14CAnimBlendNode12FindKeyFrameEf");
bool CAnimBlendNode_SetupKeyFrameCompressed(void* node)
    asm("_ZN14CAnimBlendNode23SetupKeyFrameCompressedEv");
void CAnimManager_AddAnimBlockRef(int32 animBlock)
    asm("_ZN12CAnimManager15AddAnimBlockRefEi");
void CAnimManager_RemoveAnimBlockRef(int32 animBlock)
    asm("_ZN12CAnimManager18RemoveAnimBlockRefEi");
void CAnimManager_UncompressAnimation(CAnimBlendHierarchy* hierarchy)
    asm("_ZN12CAnimManager19UncompressAnimationEP19CAnimBlendHierarchy");
AnimBlendFrameData* RpAnimBlendClumpFindFrameFromHashKey(RpClump* clump,
                                                         uint32 hashKey)
    asm("_Z36RpAnimBlendClumpFindFrameFromHashKeyP7RpClumpj");
AnimBlendFrameData* RpAnimBlendClumpFindBone(RpClump* clump, uint32 boneTag)
    asm("_Z24RpAnimBlendClumpFindBoneP7RpClumpj");
void CDefaultAnimCallback_DefaultAnimCB(CAnimBlendAssociation* association,
                                        void* data)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv");
extern int32 ClumpOffset asm("ClumpOffset");
}

namespace {
// Layout mirrors for members that are protected in the reused
// headers; the original accesses them directly (same subsystem).
// CAnimBlendSequence (DWARF): hashKey/boneTag @ 0, bitsFlag @ 4,
// numKeyFrames @ 6, size 0x10. CAnimBlendClumpData: numBones @
// 0x10, frameDataArray @ 0x20. CAnimBlendNode: size 0x20,
// sequence @ 0x10, association @ 0x18.
constexpr int32 kNodeSize = 0x20;

uint8* Bytes(void* p) { return static_cast<uint8*>(p); }
template <typename T>
T& At(void* p, int32 offset) {
    return *reinterpret_cast<T*>(Bytes(p) + offset);
}

uint32 SeqHashKey(CAnimBlendSequence* s) { return At<uint32>(s, 0); }
int16 SeqBoneTag(CAnimBlendSequence* s) { return At<int16>(s, 0); }
uint8 SeqFlagsLow(CAnimBlendSequence* s) { return At<uint8>(s, 4); }
int16 SeqNumKeyFrames(CAnimBlendSequence* s) { return At<int16>(s, 6); }

CAnimBlendClumpData* ClumpData(RpClump* clump) {
    return At<CAnimBlendClumpData*>(clump, ClumpOffset);
}
int32 ClumpNumBones(CAnimBlendClumpData* data) {
    return At<int32>(data, 0x10);
}
AnimBlendFrameData* ClumpFrames(CAnimBlendClumpData* data) {
    return At<AnimBlendFrameData*>(data, 0x20);
}

CAnimBlendNode* NodeAt(CAnimBlendNode* nodes, int32 index) {
    return reinterpret_cast<CAnimBlendNode*>(Bytes(nodes) +
                                             index * kNodeSize);
}
CAnimBlendSequence*& NodeSequence(CAnimBlendNode* node) {
    return At<CAnimBlendSequence*>(node, 0x10);
}
CAnimBlendAssociation*& NodeAssociation(CAnimBlendNode* node) {
    return At<CAnimBlendAssociation*>(node, 0x18);
}

// Frame lookup shared by both Init(clump, hierarchy) bodies:
// sequences with flag 0x10 are matched by bone tag, the rest by
// name hash key. False when there is no frame or the sequence
// has no keyframes; the index itself is unchecked (TERAMATI).
bool FindFrameIndex(RpClump* clump, CAnimBlendClumpData* clumpData,
                    CAnimBlendSequence* sequence, bool signedShift,
                    int32& index) {
    AnimBlendFrameData* frame;
    if (SeqFlagsLow(sequence) & 0x10)
        frame = RpAnimBlendClumpFindBone(
            clump, static_cast<uint32>(
                       static_cast<int32>(SeqBoneTag(sequence))));
    else
        frame = RpAnimBlendClumpFindFrameFromHashKey(clump,
                                                     SeqHashKey(sequence));
    if (!frame || SeqNumKeyFrames(sequence) < 1)
        return false;
    const int64 byteOffset =
        Bytes(frame) - Bytes(ClumpFrames(clumpData));
    // Quirk: the static Init shifts logically (lsr), the
    // association Init arithmetically on 32 bits (sbfx #5, #32).
    index = signedShift
                ? static_cast<int32>(byteOffset) >> 5
                : static_cast<int32>(static_cast<uint64>(byteOffset) >> 5);
    return true;
}
} // namespace

// --- CAnimBlendStaticAssociation ---

// 0x461730. Quirk: m_iNumAnimBlendNodes is left uninitialised.
CAnimBlendStaticAssociation::CAnimBlendStaticAssociation()
    : m_animId(-1), m_animGrp(-1), m_bitsFlag(0),
      m_pAnimBlendSequences(nullptr), m_pAnimBlendHierarchy(nullptr) {}

// 0x461758. m_iNumAnimBlendNodes/m_pAnimBlendHierarchy are only
// set by Init (so a null clump leaves the count uninitialised).
CAnimBlendStaticAssociation::CAnimBlendStaticAssociation(
    RpClump* clump, CAnimBlendHierarchy* hierarchy)
    : m_animId(-1), m_animGrp(-1), m_bitsFlag(0),
      m_pAnimBlendSequences(nullptr) {
    Init(clump, hierarchy);
}

// 0x4618A0 (D1/D2; D0 0x4618D4 adds operator delete). The array
// pointer is not nulled.
CAnimBlendStaticAssociation::~CAnimBlendStaticAssociation() {
    if (m_pAnimBlendSequences)
        CMemoryMgr::Free(m_pAnimBlendSequences);
}

// 0x46177C. With a null clump only the hierarchy is stored.
// Otherwise the sequence array is sized by the clump's bone
// count and each hierarchy sequence is slotted at its frame
// index; unmatched slots stay null. No null checks on the clump
// data or the hierarchy (TERAMATI).
void CAnimBlendStaticAssociation::Init(RpClump* clump,
                                       CAnimBlendHierarchy* hierarchy) {
    if (!clump) {
        m_pAnimBlendHierarchy = hierarchy;
        return;
    }
    CAnimBlendClumpData* clumpData = ClumpData(clump);
    m_iNumAnimBlendNodes =
        static_cast<int16>(ClumpNumBones(clumpData));
    AllocateSequenceArray(m_iNumAnimBlendNodes);
    m_pAnimBlendHierarchy = hierarchy;
    for (int32 i = 0; i < hierarchy->GetNumSequences(); ++i) {
        CAnimBlendSequence* sequence = hierarchy->GetAnimSequence(i);
        int32 index;
        if (FindFrameIndex(clump, clumpData, sequence, false, index))
            m_pAnimBlendSequences[index] = sequence;
    }
}

// 0x461910. Quirk: does not set m_iNumAnimBlendNodes, does not
// free any previous array. Byte count wraps in 32 bits before
// sign-extension, as in the original.
void CAnimBlendStaticAssociation::AllocateSequenceArray(
    int32 numSequences) {
    const int64 bytes = static_cast<int64>(static_cast<int32>(
        static_cast<uint32>(numSequences) << 3));
    m_pAnimBlendSequences = static_cast<CAnimBlendSequence**>(
        CMemoryMgr::Malloc(static_cast<unsigned long>(bytes)));
    for (int32 i = 0; i < numSequences; ++i)
        m_pAnimBlendSequences[i] = nullptr;
}

// 0x4618C4. Pointer not nulled (quirk).
void CAnimBlendStaticAssociation::FreeSequenceArray() {
    if (m_pAnimBlendSequences)
        CMemoryMgr::Free(m_pAnimBlendSequences);
}

// --- CAnimBlendAssociation ---

// Shared ctor state (TERAMATI constants @ 0x70C160: blendAmount
// 1, blendDelta 0, currentTime 0, speed 1). m_iNumAnimBlendNodes,
// m_cb and m_pCBData are left uninitialised by the default and
// clump ctors; the copy ctors fill the count via Init but still
// leave the callback pair uninitialised.
CAnimBlendAssociation::CAnimBlendAssociation()
    : m_list(), m_animGrp(-1), m_pAnimBlendNodes(nullptr),
      m_pAnimBlendHierarchy(nullptr), m_fBlendAmount(1.0f),
      m_fBlendDelta(0.0f), m_fCurrentTime(0.0f), m_fSpeed(1.0f),
      m_fTimeStep(0.0f), m_animId(-1), m_bitsFlag(0),
      m_cbType(ABCB_NONE) {}

// 0x4619A8
CAnimBlendAssociation::CAnimBlendAssociation(
    RpClump* clump, CAnimBlendHierarchy* hierarchy)
    : m_list(), m_animGrp(-1), m_pAnimBlendNodes(nullptr),
      m_fBlendAmount(1.0f), m_fBlendDelta(0.0f), m_fCurrentTime(0.0f),
      m_fSpeed(1.0f), m_fTimeStep(0.0f), m_animId(-1), m_bitsFlag(0),
      m_cbType(ABCB_NONE) {
    Init(clump, hierarchy);
}

// 0x461B48. Init copies the flags; if the anim block is not
// already referenced (flag 0x4000), reference it now.
CAnimBlendAssociation::CAnimBlendAssociation(
    CAnimBlendAssociation& other)
    : m_list(), m_pAnimBlendNodes(nullptr), m_fBlendAmount(1.0f),
      m_fBlendDelta(0.0f), m_fCurrentTime(0.0f), m_fSpeed(1.0f),
      m_fTimeStep(0.0f), m_cbType(ABCB_NONE) {
    Init(other);
    ReferenceAnimBlock();
}

// 0x461CE0
CAnimBlendAssociation::CAnimBlendAssociation(
    CAnimBlendStaticAssociation& other)
    : m_list(), m_pAnimBlendNodes(nullptr), m_fBlendAmount(1.0f),
      m_fBlendDelta(0.0f), m_fCurrentTime(0.0f), m_fSpeed(1.0f),
      m_fTimeStep(0.0f), m_cbType(ABCB_NONE) {
    Init(other);
    ReferenceAnimBlock();
}

// 0x461E30 (D1/D2; D0 0x461EBC adds operator delete). Frees the
// node array (FreeAlign, pointer not nulled), unlinks from the
// intrusive list, and releases the anim block reference when
// flag 0x4000 is set (hierarchy dereferenced only then).
CAnimBlendAssociation::~CAnimBlendAssociation() {
    if (m_pAnimBlendNodes)
        CMemoryMgr_FreeAlign(m_pAnimBlendNodes);
    if (m_list.pPrev)
        m_list.pPrev->pNext = m_list.pNext;
    if (m_list.pNext)
        m_list.pNext->pPrev = m_list.pPrev;
    m_list.pNext = nullptr;
    m_list.pPrev = nullptr;
    if (m_bitsFlag & 0x4000)
        CAnimManager_RemoveAnimBlockRef(
            m_pAnimBlendHierarchy->GetAnimBlock());
}

// 0x4619E8. Unlike the static Init there is no null-clump check.
// Node array is sized by the clump's bone count, every node is
// Init()ed and pointed back at this, then each hierarchy
// sequence is slotted into its frame's node.
void CAnimBlendAssociation::Init(RpClump* clump,
                                 CAnimBlendHierarchy* hierarchy) {
    CAnimBlendClumpData* clumpData = ClumpData(clump);
    m_iNumAnimBlendNodes =
        static_cast<int16>(ClumpNumBones(clumpData));
    AllocateAnimBlendNodeArray(m_iNumAnimBlendNodes);
    for (int32 i = 0; i < m_iNumAnimBlendNodes; ++i)
        NodeAssociation(NodeAt(m_pAnimBlendNodes, i)) = this;
    m_pAnimBlendHierarchy = hierarchy;
    for (int32 i = 0; i < hierarchy->GetNumSequences(); ++i) {
        CAnimBlendSequence* sequence = hierarchy->GetAnimSequence(i);
        int32 index;
        if (FindFrameIndex(clump, clumpData, sequence, true, index))
            NodeSequence(NodeAt(m_pAnimBlendNodes, index)) = sequence;
    }
}

// 0x461BB4. Copies hierarchy/count/flags/ids and every node
// wholesale, then repoints the nodes at this. Blend amount,
// current time, speed, callback and list are NOT copied.
void CAnimBlendAssociation::Init(CAnimBlendAssociation& other) {
    m_pAnimBlendHierarchy = other.m_pAnimBlendHierarchy;
    m_iNumAnimBlendNodes = other.m_iNumAnimBlendNodes;
    m_bitsFlag = other.m_bitsFlag;
    m_animId = other.m_animId;
    m_animGrp = other.m_animGrp;
    AllocateAnimBlendNodeArray(m_iNumAnimBlendNodes);
    for (int32 i = 0; i < m_iNumAnimBlendNodes; ++i) {
        CAnimBlendNode* node = NodeAt(m_pAnimBlendNodes, i);
        std::memcpy(node, NodeAt(other.m_pAnimBlendNodes, i), kNodeSize);
        NodeAssociation(node) = this;
    }
}

// 0x461D4C. Same field copies from the static association; nodes
// get the static sequence pointers (other node state is whatever
// CAnimBlendNode::Init left).
void CAnimBlendAssociation::Init(CAnimBlendStaticAssociation& other) {
    m_pAnimBlendHierarchy = other.m_pAnimBlendHierarchy;
    m_iNumAnimBlendNodes = other.m_iNumAnimBlendNodes;
    m_bitsFlag = other.m_bitsFlag;
    m_animId = other.m_animId;
    m_animGrp = other.m_animGrp;
    AllocateAnimBlendNodeArray(m_iNumAnimBlendNodes);
    for (int32 i = 0; i < m_iNumAnimBlendNodes; ++i) {
        CAnimBlendNode* node = NodeAt(m_pAnimBlendNodes, i);
        NodeSequence(node) = other.m_pAnimBlendSequences[i];
        NodeAssociation(node) = this;
    }
}

// 0x461F34. 64-byte aligned, size rounded up to a multiple of 64
// (32-bit wrap as in the original). Quirk: does not set
// m_iNumAnimBlendNodes and does not free any previous array.
void CAnimBlendAssociation::AllocateAnimBlendNodeArray(int32 numNodes) {
    const int64 bytes = static_cast<int64>(static_cast<int32>(
        static_cast<uint32>(numNodes) << 5));
    m_pAnimBlendNodes = static_cast<CAnimBlendNode*>(
        CMemoryMgr_MallocAlign(
            static_cast<unsigned long>((bytes + 0x3f) & ~int64(0x3f)),
            0x40));
    for (int32 i = 0; i < numNodes; ++i)
        CAnimBlendNode_Init(NodeAt(m_pAnimBlendNodes, i));
}

// 0x461EAC. Pointer not nulled (quirk).
void CAnimBlendAssociation::FreeAnimBlendNodeArray() {
    if (m_pAnimBlendNodes)
        CMemoryMgr_FreeAlign(m_pAnimBlendNodes);
}

// 0x461CA4. No-op when flag 0x4000 already set.
void CAnimBlendAssociation::ReferenceAnimBlock() {
    if (m_bitsFlag & 0x4000)
        return;
    CAnimManager_AddAnimBlockRef(m_pAnimBlendHierarchy->GetAnimBlock());
    m_bitsFlag = static_cast<uint16>(m_bitsFlag | 0x4000);
}

// 0x461FAC. Clamps to the hierarchy total time, or wraps by
// repeated subtraction when flag 0x2 is set (quirk: a zero total
// time with the repeat flag loops forever, as in the original).
// Then uncompresses the hierarchy and re-seeks every node that
// has a sequence: SetupKeyFrameCompressed when the hierarchy
// runs compressed (current time not passed), else
// FindKeyFrame(currentTime). Return values ignored.
void CAnimBlendAssociation::SetCurrentTime(float time) {
    m_fCurrentTime = time;
    const float totalTime = m_pAnimBlendHierarchy->GetTotalTime();
    if (!(totalTime > time)) {
        if (m_bitsFlag & 0x2) {
            while (m_fCurrentTime >=
                   m_pAnimBlendHierarchy->GetTotalTime())
                m_fCurrentTime -=
                    m_pAnimBlendHierarchy->GetTotalTime();
        } else {
            m_fCurrentTime = totalTime;
        }
    }
    CAnimManager_UncompressAnimation(m_pAnimBlendHierarchy);
    if (m_pAnimBlendHierarchy->IsRunningCompressed()) {
        for (int32 i = 0; i < m_iNumAnimBlendNodes; ++i) {
            CAnimBlendNode* node = NodeAt(m_pAnimBlendNodes, i);
            if (NodeSequence(node))
                CAnimBlendNode_SetupKeyFrameCompressed(node);
        }
    } else {
        for (int32 i = 0; i < m_iNumAnimBlendNodes; ++i) {
            CAnimBlendNode* node = NodeAt(m_pAnimBlendNodes, i);
            if (NodeSequence(node))
                CAnimBlendNode_FindKeyFrame(node, m_fCurrentTime);
        }
    }
}

// 0x462090. Same relative position in the other animation.
void CAnimBlendAssociation::SyncAnimation(
    CAnimBlendAssociation* other) {
    SetCurrentTime(other->m_fCurrentTime /
                   other->m_pAnimBlendHierarchy->GetTotalTime() *
                   m_pAnimBlendHierarchy->GetTotalTime());
}

// 0x4620B0. No bounds check.
CAnimBlendNode* CAnimBlendAssociation::GetNode(int32 index) {
    return NodeAt(m_pAnimBlendNodes, index);
}

// 0x4620C0
void CAnimBlendAssociation::Start(float time) {
    m_bitsFlag = static_cast<uint16>(m_bitsFlag | 0x1);
    SetCurrentTime(time);
}

// 0x4620E4
void CAnimBlendAssociation::SetBlend(float blendAmount,
                                     float blendDelta) {
    m_fBlendAmount = blendAmount;
    m_fBlendDelta = blendDelta;
}

// 0x4620D0
void CAnimBlendAssociation::SetBlendTo(float blendAmount,
                                       float blendDelta) {
    m_fBlendDelta = (blendAmount - m_fBlendAmount) * blendDelta;
}

// 0x4620FC
void CAnimBlendAssociation::SetFinishCallback(
    CAnimBlendAssocationCallback callback, void* data) {
    m_cbType = ABCB_FINISH;
    m_cb = callback;
    m_pCBData = data;
}

// 0x4620EC
void CAnimBlendAssociation::SetDeleteCallback(
    CAnimBlendAssocationCallback callback, void* data) {
    m_cbType = ABCB_DELETE;
    m_cb = callback;
    m_pCBData = data;
}

// 0x464478. Only while playing (flag 0x1); otherwise m_fTimeStep
// is left untouched. Flag 0x20 scales the second argument by the
// hierarchy total time instead of using m_fSpeed.
void CAnimBlendAssociation::UpdateTimeStep(float a, float b) {
    if (!(m_bitsFlag & 0x1))
        return;
    const float scale = (m_bitsFlag & 0x20)
                            ? m_pAnimBlendHierarchy->GetTotalTime() * b
                            : m_fSpeed;
    m_fTimeStep = scale * a;
}

// 0x4644A4. Arguments are unused in the original (TERAMATI).
// Always returns true. When already at/past the end, playing is
// cleared without advancing. On reaching the end without the
// repeat flag: clamp, optionally arm blend-out (flag 0x8 ->
// flag 0x4 + blendDelta -4), then fire the finish callback once
// (cbType cleared before the call, then replaced with the
// default callback). With the repeat flag the total time is
// subtracted only once, even if still past the end (quirk).
bool CAnimBlendAssociation::UpdateTime(float, float) {
    if (!(m_bitsFlag & 0x1))
        return true;
    const float totalTime = m_pAnimBlendHierarchy->GetTotalTime();
    if (m_fCurrentTime >= totalTime) {
        m_bitsFlag = static_cast<uint16>(m_bitsFlag & ~0x1);
        return true;
    }
    m_fCurrentTime += m_fTimeStep;
    if (m_fCurrentTime < totalTime)
        return true;
    if (m_bitsFlag & 0x2) {
        m_fCurrentTime -= totalTime;
        return true;
    }
    m_fCurrentTime = totalTime;
    if (m_bitsFlag & 0x8) {
        m_bitsFlag = static_cast<uint16>(m_bitsFlag | 0x4);
        m_fBlendDelta = -4.0f; // mov w9,#0xC0800000 @0x4644F8
    }
    if (m_cbType == ABCB_FINISH) {
        CAnimBlendAssocationCallback callback = m_cb;
        void* data = m_pCBData;
        m_cbType = ABCB_NONE;
        callback(this, data);
        SetFinishCallback(CDefaultAnimCallback_DefaultAnimCB, nullptr);
    }
    return true;
}

// 0x46455C. Advances the blend amount, clamped to [0, 1] with
// the delta zeroed at the clamp it is moving towards. Returns
// false only when it deletes this: blend amount reached 0 while
// fading out (delta < 0) and flag 0x4 is set. Before deleting,
// a finish/delete callback fires once (cbType NOT cleared first,
// unlike UpdateTime; it is re-read after the call to decide
// which default callback replaces it). Quirk: hitting 0 zeroes
// m_fBlendDelta too (one 8-byte store), and a NaN blend amount
// takes the <= 0 path.
bool CAnimBlendAssociation::UpdateBlend(float delta) {
    m_fBlendAmount += m_fBlendDelta * delta;
    if (m_fBlendAmount > 0.0f) {
        if (m_fBlendAmount > 1.0f) {
            m_fBlendAmount = 1.0f;
            if (m_fBlendDelta > 0.0f)
                m_fBlendDelta = 0.0f;
        }
        return true;
    }
    if (m_fBlendDelta >= 0.0f) {
        // Original falls into the > 1 clamp check here, which
        // cannot trigger on this path; amount is left as-is
        // (possibly negative or NaN).
        return true;
    }
    m_fBlendAmount = 0.0f;
    m_fBlendDelta = 0.0f;
    if (!(m_bitsFlag & 0x4))
        return true;
    if (m_cbType == ABCB_FINISH || m_cbType == ABCB_DELETE) {
        m_cb(this, m_pCBData);
        // cbType re-read after the call; anything but DELETE
        // (including a value the callback changed it to) gets
        // the finish default.
        if (m_cbType == ABCB_DELETE)
            SetDeleteCallback(CDefaultAnimCallback_DefaultAnimCB,
                              nullptr);
        else
            SetFinishCallback(CDefaultAnimCallback_DefaultAnimCB,
                              nullptr);
    }
    delete this;
    return false;
}
