#include "AnimBlendUpdate.h"

#include <cmath>
#include <cstring>

#include "../Maths/Matrix.h" // RwMatrixUpdate
#include "AnimManager.h"     // CAnimManager::UncompressAnimation

// Reimplemented from the arm64 disassembly of the locked target
// (0x464624..0x466664), plus ScratchPadMemcpy at 0x6F7350
// (Animation/MemoryHeap.cpp in the original; see the header note).
// External calls/globals, all via PLT/GOT in the original:
//   CAnimBlendAssociation::UpdateBlend/GetNode/SetFinishCallback
//     (AnimBlendAssociation.h), CAnimBlendNode::Update[Compressed]/
//     GetCurrentTranslation[Compressed]/GetEndTranslation[Compressed]/
//     FindKeyFrame (AnimBlendNode.h),
//     CAnimBlendClumpData::ForAllFrames (AnimBlendHierarchy.h),
//     CQuaternion::Get(RwMatrixTag*) (Maths/Quaternion.h),
//     RwMatrixUpdate @ 0x27F220 (Maths/Matrix.h),
//     CAnimManager::UncompressAnimation @ 0x466740 (AnimManager.h),
//     RpAnimBlendClumpIsInitialized @ 0x46A974 (RpAnimBlend.h)
//   GetFirstAtomic(RpClump*) @ 0x6F5070,
//     RpSkinGeometryGetSkin(void*) @ 0x25DEA0,
//     RwFrameUpdateObjects(RwFrame*) @ 0x26F7B4,
//     CDefaultAnimCallback::DefaultAnimCB(CAnimBlendAssociation*,
//     void*) @ 0x466664
//   ClumpOffset (int32 global) @ 0xBA962C: byte offset of the
//     CAnimBlendClumpData* inside an RpClump
//   gpAnimBlendClump (static, below) @ 0xB8EB78
extern "C" {
RpAtomic* GetFirstAtomic(RpClump* clump) asm("_Z14GetFirstAtomicP7RpClump");
void* RpSkinGeometryGetSkin(void* geometry) asm("RpSkinGeometryGetSkin");
void RwFrameUpdateObjects(RwFrame* frame)
    asm("_Z20RwFrameUpdateObjectsP7RwFrame");
void CDefaultAnimCallback_DefaultAnimCB(CAnimBlendAssociation* association,
                                        void* data)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv");
extern int32 ClumpOffset asm("ClumpOffset");
}

// Set by RpAnimBlendClumpUpdateAnimations before anything else;
// the velocity paths read the extracted-velocity pointer from it
// (dereferenced unchecked when frame flag 0x8 is set, TERAMATI).
static CAnimBlendClumpData* gpAnimBlendClump
    asm("_ZL16gpAnimBlendClump");

// Static in the original: asm labels keep the _ZL mangling.
void FrameUpdateCallBackCompressedSkinned(AnimBlendFrameData*, void*)
    asm("_ZL36FrameUpdateCallBackCompressedSkinnedP18AnimBlendFrameDataPv");
void FrameUpdateCallBackCompressedNonSkinned(AnimBlendFrameData*, void*)
    asm("_ZL39FrameUpdateCallBackCompressedNonSkinnedP18AnimBlendFrameDataPv");
void FrameUpdateCallBackSkinned(AnimBlendFrameData*, void*)
    asm("_ZL26FrameUpdateCallBackSkinnedP18AnimBlendFrameDataPv");
void FrameUpdateCallBackNonSkinned(AnimBlendFrameData*, void*)
    asm("_ZL29FrameUpdateCallBackNonSkinnedP18AnimBlendFrameDataPv");
void FrameUpdateCallBackOffscreen(AnimBlendFrameData*, void*)
    asm("_ZL28FrameUpdateCallBackOffscreenP18AnimBlendFrameDataPv");
void FrameUpdateCallBackWithVelocityExtractionSkinned(AnimBlendFrameData*,
                                                      void*)
    asm("_ZL48FrameUpdateCallBackWithVelocityExtractionSkinnedP18AnimBlendFrameDataPv");

namespace {

template <typename T>
T& At(void* p, int32 offset) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(p) + offset);
}

// CAnimBlendSequence members are protected in its header; the
// original accesses them directly (same subsystem). Layout
// TERAMATI from DWARF: bitsFlag u16@4 (0x2 = translation).
uint16 SeqFlags(CAnimBlendNode* node) {
    return At<uint16>(node->m_pSequence, 4);
}

CAnimBlendClumpData* ClumpData(RpClump* clump) {
    return At<CAnimBlendClumpData*>(clump, ClumpOffset);
}

CAnimBlendAssociation* AssocOf(ListLink* link) {
    return reinterpret_cast<CAnimBlendAssociation*>(
        reinterpret_cast<uint8*>(link) - 8);
}

bool VelocityFrame(AnimBlendFrameData* frameData) {
    return (static_cast<uint8>(frameData->Flags) & 0x8) &&
           gpAnimBlendClump->GetVelocityPtr() != nullptr;
}

// The six frame callbacks are one body in the original, copied
// with small differences (TERAMATI); the parameters below are
// exactly those differences, nothing is unified away:
//   mode: Normal, FullVelocity (xyz extraction, frame flag 0x10
//     or compressed), PartialVelocity (x/y extraction only)
//   partialBlendMask410: the partial-blend sum counts associations
//     with (flags & 0x410) == 0x10 instead of flags & 0x10
//     (skinned velocity paths only)
//   signFlipQuat: quaternion accumulation flips tempQuat when it
//     points against the accumulator (skinned normal and
//     WithVelocityExtractionSkinned only); signFlipNaNAdd picks
//     which side a NaN dot product takes (the two differ)
enum class Mode { Normal, FullVelocity, PartialVelocity };

struct CoreParams {
    bool compressed;
    bool skinned;
    Mode mode;
    bool partialBlendMask410;
    bool signFlipQuat;
    bool signFlipNaNAdd;
};

void FrameUpdateCore(AnimBlendFrameData* pFrameData, void* pData,
                     CoreParams params) {
    AnimBlendUpdateData* data =
        static_cast<AnimBlendUpdateData*>(pData);
    const uint8 frameFlags = static_cast<uint8>(pFrameData->Flags);

    // partialBlend: non-partial associations are scaled down by
    // the partial ones present on this frame. Skipped entirely
    // (factor 1) when includePartial is 0.
    float partialBlend = 1.0f;
    if (data->includePartial) {
        float sum = 0.0f;
        for (CAnimBlendNode** pp = data->apAnimBlendNodeArrays; *pp;
             ++pp) {
            CAnimBlendNode* node = *pp;
            if (!node->m_pSequence)
                continue;
            const uint16 flags = node->m_pAssociation->m_bitsFlag;
            const bool partial = params.partialBlendMask410
                                     ? (flags & 0x410) == 0x10
                                     : (flags & 0x10) != 0;
            if (partial)
                sum += node->m_pAssociation->m_fBlendAmount;
        }
        partialBlend = 1.0f - sum;
    }

    // Velocity paths first sample where the velocity associations
    // currently are, before Update advances them.
    CVector translationBefore{};
    if (params.mode != Mode::Normal) {
        for (CAnimBlendNode** pp = data->apAnimBlendNodeArrays; *pp;
             ++pp) {
            CAnimBlendNode* node = *pp;
            if (!node->m_pSequence || !(SeqFlags(node) & 0x2))
                continue;
            const uint16 flags = node->m_pAssociation->m_bitsFlag;
            CVector tempTrans{};
            if (params.mode == Mode::FullVelocity) {
                if (!(flags & 0x40))
                    continue;
                if (params.compressed)
                    node->GetCurrentTranslationCompressed(tempTrans,
                                                          partialBlend);
                else
                    node->GetCurrentTranslation(tempTrans, partialBlend);
                translationBefore.x += tempTrans.x;
                translationBefore.y += tempTrans.y;
                translationBefore.z += tempTrans.z;
            } else {
                if ((flags & 0x2040) != 0x40)
                    continue;
                node->GetCurrentTranslation(tempTrans, partialBlend);
                translationBefore.y += tempTrans.y;
                if (flags & 0x80)
                    translationBefore.x += tempTrans.x;
            }
        }
    }

    CVector vec{};
    CQuaternion quat{};
    CVector translationAfter{}; // velocity associations only
    CVector endTrans{};
    float blendWithTrans = 0.0f;
    bool hasLooped = false;
    // QUIRK (TERAMATI 0x465314 / 0x465CFC): in the non-skinned
    // normal paths the normalised quaternion's x component (and
    // its norm) uses the last tempTrans.y instead of quat.x. The
    // value is only refreshed for nodes with a translation
    // sequence; otherwise the previous one (initially 0) is kept.
    float lastTempTransY = 0.0f;

    for (CAnimBlendNode** pp = data->apAnimBlendNodeArrays; *pp; ++pp) {
        CAnimBlendNode* node = *pp;
        if (node->m_pSequence) {
            CVector tempTrans{};
            CQuaternion tempQuat{};
            const bool animHasLooped =
                params.compressed
                    ? node->UpdateCompressed(tempTrans, tempQuat,
                                             partialBlend)
                    : node->Update(tempTrans, tempQuat, partialBlend);
            if (params.signFlipQuat) {
                const float dot =
                    std::fma(quat.w, tempQuat.w,
                             std::fma(quat.z, tempQuat.z,
                                      std::fma(quat.x, tempQuat.x,
                                               quat.y * tempQuat.y)));
                const bool flip = params.signFlipNaNAdd
                                      ? dot < 0.0f
                                      : !(dot >= 0.0f);
                if (flip) {
                    quat.x -= tempQuat.x;
                    quat.y -= tempQuat.y;
                    quat.z -= tempQuat.z;
                    quat.w -= tempQuat.w;
                } else {
                    quat.x += tempQuat.x;
                    quat.y += tempQuat.y;
                    quat.z += tempQuat.z;
                    quat.w += tempQuat.w;
                }
            } else {
                quat.x += tempQuat.x;
                quat.y += tempQuat.y;
                quat.z += tempQuat.z;
                quat.w += tempQuat.w;
            }
            if (SeqFlags(node) & 0x2) {
                lastTempTransY = tempTrans.y;
                const uint16 flags = node->m_pAssociation->m_bitsFlag;
                if (params.mode == Mode::Normal) {
                    vec.x += tempTrans.x;
                    vec.y += tempTrans.y;
                    vec.z += tempTrans.z;
                    blendWithTrans +=
                        node->m_pAssociation->m_fBlendAmount;
                } else if (params.mode == Mode::FullVelocity) {
                    vec.x += tempTrans.x;
                    vec.y += tempTrans.y;
                    vec.z += tempTrans.z;
                    if (flags & 0x40) {
                        translationAfter.x += tempTrans.x;
                        translationAfter.y += tempTrans.y;
                        translationAfter.z += tempTrans.z;
                        hasLooped = hasLooped || animHasLooped;
                        if (animHasLooped) {
                            CVector end{};
                            if (params.compressed)
                                node->GetEndTranslationCompressed(
                                    end, partialBlend);
                            else
                                node->GetEndTranslation(end,
                                                        partialBlend);
                            endTrans.x += end.x;
                            endTrans.y += end.y;
                            endTrans.z += end.z;
                        }
                    }
                } else if (!(flags & 0x2000)) {
                    vec.x += tempTrans.x;
                    vec.y += tempTrans.y;
                    vec.z += tempTrans.z;
                    if (flags & 0x40) {
                        translationAfter.y += tempTrans.y;
                        if (flags & 0x80)
                            translationAfter.x += tempTrans.x;
                        hasLooped = hasLooped || animHasLooped;
                        if (animHasLooped) {
                            CVector end{};
                            node->GetEndTranslation(end, partialBlend);
                            endTrans.y += end.y;
                            if (flags & 0x80)
                                endTrans.x += end.x;
                        }
                    }
                }
            }
        }
        *pp = node + 1; // advance even without a sequence
    }

    RwMatrixTag* modelling = nullptr;
    RwV3d* outTrans = nullptr;
    if (params.skinned) {
        RpHAnimBlendInterpFrame* interp = pFrameData->pStdKeyFrame;
        outTrans = &interp->t;
        if (!(frameFlags & 0x2)) {
            const float norm2 =
                std::fma(quat.w, quat.w,
                         std::fma(quat.z, quat.z,
                                  std::fma(quat.y, quat.y,
                                           quat.x * quat.x)));
            if (norm2 != 0.0f) {
                const float inv = 1.0f / std::sqrt(norm2);
                quat.x *= inv;
                quat.y *= inv;
                quat.z *= inv;
                quat.w *= inv;
            } else {
                quat.w = 1.0f; // x/y/z keep the accumulator
            }
            interp->q = {quat.x, quat.y, quat.z, quat.w};
        }
    } else {
        RwFrame* frame = pFrameData->pFrame;
        modelling = &frame->modelling;
        outTrans = &modelling->pos;
        if (!(frameFlags & 0x2)) {
            // Identity first (pos zeroed too, so a skipped
            // translation write leaves pos at 0: quirk), then the
            // quaternion overwrites the basis. Pads untouched.
            modelling->right = {1.0f, 0.0f, 0.0f};
            modelling->flags |= 0x20003;
            modelling->up = {0.0f, 1.0f, 0.0f};
            modelling->at = {0.0f, 0.0f, 1.0f};
            modelling->pos = {0.0f, 0.0f, 0.0f};
            const bool quirkX = params.mode == Mode::Normal;
            const float qx = quirkX ? lastTempTransY : quat.x;
            const float norm2 =
                std::fma(quat.w, quat.w,
                         std::fma(quat.z, quat.z,
                                  std::fma(qx, qx, quat.y * quat.y)));
            if (norm2 != 0.0f) {
                const float inv = 1.0f / std::sqrt(norm2);
                quat.x = qx * inv;
                quat.y *= inv;
                quat.z *= inv;
                quat.w *= inv;
            } else {
                quat.w = 1.0f; // x/y/z keep the accumulator
            }
            quat.Get(modelling);
        }
    }

    if (!(frameFlags & 0x4)) {
        const RwV3d& posn = pFrameData->posn;
        if (params.mode == Mode::Normal) {
            if (params.skinned) {
                // vec is scaled by blendWithTrans a second time
                // here (quirk, TERAMATI 0x464DD8); non-skinned
                // does not scale it.
                outTrans->x = std::fma(1.0f - blendWithTrans, posn.x,
                                       vec.x * blendWithTrans);
                outTrans->y = std::fma(1.0f - blendWithTrans, posn.y,
                                       vec.y * blendWithTrans);
                outTrans->z = std::fma(1.0f - blendWithTrans, posn.z,
                                       vec.z * blendWithTrans);
            } else {
                outTrans->x =
                    std::fma(1.0f - blendWithTrans, posn.x, vec.x);
                outTrans->y =
                    std::fma(1.0f - blendWithTrans, posn.y, vec.y);
                outTrans->z =
                    std::fma(1.0f - blendWithTrans, posn.z, vec.z);
            }
        } else {
            float* velocity = gpAnimBlendClump->GetVelocityPtr();
            velocity[0] = translationAfter.x - translationBefore.x;
            velocity[1] = translationAfter.y - translationBefore.y;
            if (params.mode == Mode::FullVelocity)
                velocity[2] = translationAfter.z - translationBefore.z;
            if (hasLooped) {
                velocity[0] += endTrans.x;
                velocity[1] += endTrans.y;
                if (params.mode == Mode::FullVelocity)
                    velocity[2] += endTrans.z;
            }
            if (params.mode == Mode::FullVelocity) {
                outTrans->x = vec.x - translationAfter.x + posn.x;
                outTrans->y = vec.y - translationAfter.y + posn.y;
                outTrans->z = vec.z - translationAfter.z + posn.z;
            } else if (params.skinned) {
                outTrans->x = vec.x - translationAfter.x + posn.x;
                outTrans->y = vec.y - translationAfter.y + posn.y;
                // z is clamped against the bind position
                // (constants .rodata 0x73E938 / 0x73ABE4).
                if (vec.z < -0.8f) {
                    outTrans->z = vec.z;
                } else if (vec.z >= -0.4f) {
                    outTrans->z = vec.z + posn.z;
                } else {
                    outTrans->z =
                        vec.z + std::fma(vec.z, 2.5f, 2.0f) * posn.z;
                }
            } else {
                // No posn added at all (quirk, TERAMATI 0x466208).
                outTrans->x = vec.x - translationAfter.x;
                outTrans->y = vec.y - translationAfter.y;
                outTrans->z = vec.z;
            }
        }
    }

    if (!params.skinned)
        RwMatrixUpdate(modelling); // always, even if writes skipped
}

} // namespace

// 0x4649B0
void FrameUpdateCallBackCompressedSkinned(AnimBlendFrameData* pFrameData,
                                          void* pData) {
    FrameUpdateCore(pFrameData, pData,
                    {true, true,
                     VelocityFrame(pFrameData) ? Mode::FullVelocity
                                               : Mode::Normal,
                     false, false, false});
}

// 0x464F10
void FrameUpdateCallBackCompressedNonSkinned(AnimBlendFrameData* pFrameData,
                                             void* pData) {
    FrameUpdateCore(pFrameData, pData,
                    {true, false,
                     VelocityFrame(pFrameData) ? Mode::FullVelocity
                                               : Mode::Normal,
                     false, false, false});
}

// 0x465448. The partial velocity case is the separate
// WithVelocityExtractionSkinned function in the original.
void FrameUpdateCallBackSkinned(AnimBlendFrameData* pFrameData,
                                void* pData) {
    if (VelocityFrame(pFrameData)) {
        if (static_cast<uint8>(pFrameData->Flags) & 0x10) {
            FrameUpdateCore(pFrameData, pData,
                            {false, true, Mode::FullVelocity, true, false,
                             false});
        } else {
            FrameUpdateCallBackWithVelocityExtractionSkinned(pFrameData,
                                                             pData);
        }
    } else {
        FrameUpdateCore(pFrameData, pData,
                        {false, true, Mode::Normal, false, true, false});
    }
}

// 0x4659E8
void FrameUpdateCallBackNonSkinned(AnimBlendFrameData* pFrameData,
                                   void* pData) {
    Mode mode = Mode::Normal;
    if (VelocityFrame(pFrameData))
        mode = (static_cast<uint8>(pFrameData->Flags) & 0x10)
                   ? Mode::FullVelocity
                   : Mode::PartialVelocity;
    FrameUpdateCore(pFrameData, pData,
                    {false, false, mode, false, false, false});
}

// 0x46621C. Offscreen frames do nothing (node pointers are not
// advanced either), except the velocity frame still extracts.
void FrameUpdateCallBackOffscreen(AnimBlendFrameData* pFrameData,
                                  void* pData) {
    if (VelocityFrame(pFrameData))
        FrameUpdateCallBackWithVelocityExtractionSkinned(pFrameData,
                                                         pData);
}

// 0x466280. No velocity-frame check of its own: called directly
// it always runs the partial velocity path.
void FrameUpdateCallBackWithVelocityExtractionSkinned(
    AnimBlendFrameData* pFrameData, void* pData) {
    FrameUpdateCore(pFrameData, pData,
                    {false, true, Mode::PartialVelocity, true, true,
                     true});
}

// 0x464624
void RpAnimBlendClumpUpdateAnimations(RpClump* pClump, float fTimeStep,
                                      bool bOnScreen) {
    CAnimBlendClumpData* pAnimBlendClump = ClumpData(pClump);
    gpAnimBlendClump = pAnimBlendClump;

    ListLink* pList = pAnimBlendClump->GetList()->pNext;
    if (!pList)
        return; // no RwFrameUpdateObjects either (quirk)

    AnimBlendUpdateData animBlendUpdateData;
    int32 index = 0;
    float syncBlendSum = 0.0f;
    float averageTime = 0.0f;
    for (ListLink* link = pList; link; link = link->pNext) {
        CAnimBlendAssociation* pAssociation = AssocOf(link);
        if (!pAssociation->UpdateBlend(fTimeStep))
            continue; // deleted itself; nothing else runs for it
        if (pAssociation->m_pAnimBlendHierarchy->GetAnimSequences()) {
            CAnimManager::UncompressAnimation(
                pAssociation->m_pAnimBlendHierarchy);
            // At most 11 node arrays are collected (the 12th slot
            // is the null terminator); further associations still
            // update blend/time but do not reach the frames.
            if (index <= 10)
                animBlendUpdateData.apAnimBlendNodeArrays[index++] =
                    pAssociation->GetNode(0);
        }
        if (pAssociation->m_bitsFlag & 0x20) {
            syncBlendSum += pAssociation->m_fBlendAmount;
            averageTime = std::fma(
                pAssociation->m_pAnimBlendHierarchy->GetTotalTime() /
                    pAssociation->m_fSpeed,
                pAssociation->m_fBlendAmount, averageTime);
        } else {
            animBlendUpdateData.includePartial = 1;
        }
    }
    animBlendUpdateData.apAnimBlendNodeArrays[index] = nullptr;

    // Time steps: sync associations share the blend-weighted
    // average period; the rest use their own speed. averageTime
    // == 0 (no sync blend) falls back to the hierarchy total.
    const float syncScale = syncBlendSum / averageTime;
    for (ListLink* link = pAnimBlendClump->GetList()->pNext; link;
         link = link->pNext) {
        CAnimBlendAssociation* pAssociation = AssocOf(link);
        if (!(pAssociation->m_bitsFlag & 0x1))
            continue;
        float scale;
        if (pAssociation->m_bitsFlag & 0x20) {
            scale = pAssociation->m_pAnimBlendHierarchy->GetTotalTime();
            if (averageTime != 0.0f)
                scale = syncScale * scale;
        } else {
            scale = pAssociation->m_fSpeed;
        }
        pAssociation->m_fTimeStep = scale * fTimeStep;
    }

    AnimBlendFrameData* firstFrame =
        &pAnimBlendClump->GetFrameDataArray()[0];
    firstFrame->Flags = static_cast<int8>(
        static_cast<uint8>(firstFrame->Flags) | 0x80);

    if (static_cast<uint8>(firstFrame->Flags) & 0x40) {
        RpAtomic* atomic = GetFirstAtomic(pClump);
        const bool skinned =
            atomic && RpSkinGeometryGetSkin(atomic->geometry);
        pAnimBlendClump->ForAllFrames(
            skinned ? FrameUpdateCallBackCompressedSkinned
                    : FrameUpdateCallBackCompressedNonSkinned,
            &animBlendUpdateData);
    } else if (bOnScreen) {
        if ((static_cast<uint8>(firstFrame->Flags) & 0x20) &&
            animBlendUpdateData.apAnimBlendNodeArrays[0]) {
            // Back on screen: resync every node to its
            // association's current time, except the velocity
            // frame while velocity extraction is active.
            const int32 count = pAnimBlendClump->GetNumberOfBones();
            for (CAnimBlendNode** pp =
                     animBlendUpdateData.apAnimBlendNodeArrays;
                 *pp; ++pp) {
                for (int32 i = 0; i < count; ++i) {
                    AnimBlendFrameData& frame =
                        pAnimBlendClump->GetFrameDataArray()[i];
                    if ((static_cast<uint8>(frame.Flags) & 0x8) &&
                        pAnimBlendClump->GetVelocityPtr())
                        continue;
                    CAnimBlendNode* node = &(*pp)[i];
                    if (node->m_pSequence)
                        node->FindKeyFrame(
                            (*pp)->m_pAssociation->m_fCurrentTime);
                }
            }
        }
        RpAtomic* atomic = GetFirstAtomic(pClump);
        const bool skinned =
            atomic && RpSkinGeometryGetSkin(atomic->geometry);
        pAnimBlendClump->ForAllFrames(
            skinned ? FrameUpdateCallBackSkinned
                    : FrameUpdateCallBackNonSkinned,
            &animBlendUpdateData);
        firstFrame->Flags = static_cast<int8>(
            static_cast<uint8>(firstFrame->Flags) & ~0x20);
    } else {
        pAnimBlendClump->ForAllFrames(FrameUpdateCallBackOffscreen,
                                      &animBlendUpdateData);
        firstFrame->Flags = static_cast<int8>(
            static_cast<uint8>(firstFrame->Flags) | 0x20);
    }

    // CAnimBlendAssociation::UpdateTime inlined (the arguments it
    // would take are unused there too).
    for (ListLink* link = pAnimBlendClump->GetList()->pNext; link;
         link = link->pNext) {
        CAnimBlendAssociation* pAssociation = AssocOf(link);
        if (!(pAssociation->m_bitsFlag & 0x1))
            continue;
        const float totalTime =
            pAssociation->m_pAnimBlendHierarchy->GetTotalTime();
        if (pAssociation->m_fCurrentTime >= totalTime) {
            pAssociation->m_bitsFlag = static_cast<uint16>(
                pAssociation->m_bitsFlag & ~0x1);
            continue;
        }
        pAssociation->m_fCurrentTime += pAssociation->m_fTimeStep;
        if (pAssociation->m_fCurrentTime < totalTime)
            continue;
        if (pAssociation->m_bitsFlag & 0x2) {
            pAssociation->m_fCurrentTime -= totalTime; // once only
            continue;
        }
        pAssociation->m_fCurrentTime = totalTime;
        if (pAssociation->m_bitsFlag & 0x8) {
            pAssociation->m_bitsFlag = static_cast<uint16>(
                pAssociation->m_bitsFlag | 0x4);
            pAssociation->m_fBlendDelta = -1.0f;
        }
        if (pAssociation->m_cbType == ABCB_FINISH) {
            CAnimBlendAssocationCallback callback = pAssociation->m_cb;
            void* data = pAssociation->m_pCBData;
            pAssociation->m_cbType = ABCB_NONE;
            callback(pAssociation, data);
            pAssociation->SetFinishCallback(
                CDefaultAnimCallback_DefaultAnimCB, nullptr);
        }
    }

    RwFrameUpdateObjects(pClump->frame);
}

// 0x46623C
CAnimBlendAssociation* RpAnimBlendClumpGetFirstAssociation(
    RpClump* pClump) {
    CAnimBlendClumpData* pAnimBlendClump = ClumpData(pClump);
    if (RpAnimBlendClumpIsInitialized(pClump)) {
        ListLink* pList = pAnimBlendClump->GetList()->pNext;
        if (pList)
            return AssocOf(pList);
    }
    return nullptr;
}

// 0x6F7350. Tail call to memcpy in the original.
void ScratchPadMemcpy(void* dest, void* src, unsigned long size) {
    std::memcpy(dest, src, size);
}
