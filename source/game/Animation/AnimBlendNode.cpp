#include "AnimBlendNode.h"

#include <cmath>
#include <cstring>

// CAnimBlendNode from the arm64 disassembly 0x462D6C..0x463E30.
// External calls in the original: acosf/sinf (PLT) and
// CQuaternion::Slerp(const&, const&, float, float, float)
// (_ZN11CQuaternion5SlerpERKS_S1_fff @ 0x538C44, already reversed).
// No globals are touched. Comparisons are written in !(a > b) form
// where the original branches on b.le/b.ge, so NaN takes the same
// path as in the binary (TERAMATI).

namespace {

// Private layout mirrors (DWARF) for the two forward-declared
// classes; replace with their real headers when those batches land.
struct SequenceLayout {
    uint32 m_nameHashKey;   // 0x00
    uint16 m_bitsFlag;      // 0x04
    int16 m_iNumKeyFrames;  // 0x06
    uint8* m_pKeyFrames;    // 0x08
};
VALIDATE_SIZE(SequenceLayout, 0x10);
VALIDATE_OFFSET(SequenceLayout, m_bitsFlag, 0x4);
VALIDATE_OFFSET(SequenceLayout, m_iNumKeyFrames, 0x6);
VALIDATE_OFFSET(SequenceLayout, m_pKeyFrames, 0x8);

struct AssociationLayout {
    uint8 pad0[0x30];
    float m_fBlendAmount;  // 0x30
    uint8 pad1[0xC];
    float m_fTimeStep;     // 0x40
    int16 m_animId;        // 0x44
    uint16 m_bitsFlag;     // 0x46 (only the low byte is read here)
};
VALIDATE_OFFSET(AssociationLayout, m_fBlendAmount, 0x30);
VALIDATE_OFFSET(AssociationLayout, m_fTimeStep, 0x40);
VALIDATE_OFFSET(AssociationLayout, m_bitsFlag, 0x46);

// Compressed scales, .rodata constants TERAMATI: delta time
// 0x73EAFC = 1/60, quaternion 0x73E77C = 1/4096, translation
// 0x745FEC = 1/1024, quat re-encode 0x745FF0 = -4096.
constexpr float kDeltaScale = 0.016666668f;  // bits 0x3C888889
constexpr float kQuatScale = 1.0f / 4096.0f;
constexpr float kTransScale = 1.0f / 1024.0f;

const SequenceLayout& Seq(const CAnimBlendNode& node) {
    return *reinterpret_cast<const SequenceLayout*>(node.m_pSequence);
}
const AssociationLayout& Assoc(const CAnimBlendNode& node) {
    return *reinterpret_cast<const AssociationLayout*>(
        node.m_pAssociation);
}

template <typename T>
T Read(const uint8* p, int offset) {
    T value;
    std::memcpy(&value, p + offset, sizeof(T));
    return value;
}

// Keyframe strides (TERAMATI): rotation float[4] @0, delta @0x10
// (float) / @8 (int16 compressed), translation @0x14 (float[3]) /
// @0xA (int16[3] compressed); the translation flag picks the stride.
const uint8* Frame(const CAnimBlendNode& node, int index,
                   bool compressed) {
    const SequenceLayout& seq = Seq(node);
    const int stride = compressed
        ? ((seq.m_bitsFlag & 0x2) ? 16 : 10)
        : ((seq.m_bitsFlag & 0x2) ? 32 : 20);
    return seq.m_pKeyFrames + index * stride;
}

float FrameDelta(const CAnimBlendNode& node, int index,
                 bool compressed) {
    const uint8* frame = Frame(node, index, compressed);
    return compressed ? Read<int16>(frame, 8) * kDeltaScale
                      : Read<float>(frame, 0x10);
}

CQuaternion FrameQuat(const CAnimBlendNode& node, int index,
                      bool compressed) {
    const uint8* frame = Frame(node, index, compressed);
    if (!compressed)
        return Read<CQuaternion>(frame, 0);
    return {Read<int16>(frame, 0) * kQuatScale,
            Read<int16>(frame, 2) * kQuatScale,
            Read<int16>(frame, 4) * kQuatScale,
            Read<int16>(frame, 6) * kQuatScale};
}

CVector FrameTranslation(const CAnimBlendNode& node, int index,
                         bool compressed) {
    const uint8* frame = Frame(node, index, compressed);
    if (!compressed)
        return Read<CVector>(frame, 0x14);
    return {Read<int16>(frame, 0xA) * kTransScale,
            Read<int16>(frame, 0xC) * kTransScale,
            Read<int16>(frame, 0xE) * kTransScale};
}

// Association flag 0x10: blend amount alone, factor ignored.
float BlendAmount(const CAnimBlendNode& node, float factor) {
    const AssociationLayout& assoc = Assoc(node);
    return (assoc.m_bitsFlag & 0x10)
        ? assoc.m_fBlendAmount
        : assoc.m_fBlendAmount * factor;
}

void SetTheta(CAnimBlendNode& node, float dot) {
    // fminnm(dot, 1): dot is clamped above only, never below.
    node.m_fTheta = std::acos(std::fmin(dot, 1.0f));
    node.m_fOOSinTheta = node.m_fTheta == 0.0f
        ? 0.0f
        : 1.0f / std::sin(node.m_fTheta);
}


// Previous-frame fixup at the end of Advance, transcribed literally:
// the original tests (int16)(frame - 1) < 0, so a current frame of
// 0xFFFF (fresh Init) yields numFrames - 2, not -2.
void SetPrevious(CAnimBlendNode& node, int frame, int numFrames) {
    const int prev = frame - 1;
    node.m_iPreviousFrame = static_cast<int16>(prev) < 0
        ? static_cast<int16>(numFrames + static_cast<uint16>(prev))
        : static_cast<int16>(prev);
}

void CalcDeltasFor(CAnimBlendNode& node, bool compressed) {
    if (compressed)
        node.CalcDeltasCompressed();
    else
        node.CalcDeltas();
}

// Shared body of NextKeyFrame / NextKeyFrameNoCalc /
// NextKeyFrameCompressed, and the tail of UpdateTime. Returns true
// only when playback wrapped to frame 0 (repeat flag). On a
// non-repeating end the current frame is restored to the last frame
// and time remaining zeroed, with NO CalcDeltas (TERAMATI).
bool Advance(CAnimBlendNode& node, bool compressed, bool calc) {
    const int numFrames = Seq(node).m_iNumKeyFrames;
    if (numFrames < 2)
        return false;
    bool wrapped = false;
    int current = static_cast<uint16>(node.m_iCurrentFrame);
    node.m_iPreviousFrame = static_cast<int16>(current);
    if (node.m_fTimeRemaining > 0.0f) {
        SetPrevious(node, current, numFrames);
        if (calc)
            CalcDeltasFor(node, compressed);
        return false;
    }
    for (;;) {
        const int next = static_cast<int16>(current + 1);
        node.m_iCurrentFrame = static_cast<int16>(next);
        int frame;
        if (numFrames > next) {
            frame = next;
        } else if (Assoc(node).m_bitsFlag & 0x2) {
            wrapped = true;
            node.m_iCurrentFrame = 0;
            frame = 0;
        } else {
            node.m_iCurrentFrame = static_cast<int16>(current);
            node.m_fTimeRemaining = 0.0f;
            return false;
        }
        if (compressed) {
            // fmadd in the original.
            node.m_fTimeRemaining = std::fma(
                static_cast<float>(Read<int16>(Frame(node, frame, true),
                                               8)),
                kDeltaScale, node.m_fTimeRemaining);
        } else {
            node.m_fTimeRemaining += FrameDelta(node, frame, false);
        }
        current = frame;
        if (node.m_fTimeRemaining > 0.0f) {
            SetPrevious(node, frame, numFrames);
            if (calc)
                CalcDeltasFor(node, compressed);
            return wrapped;
        }
    }
}

// Interpolation factor within the current keyframe; a zero delta
// yields 0 instead of dividing (TERAMATI both variants).
float InterpFactor(const CAnimBlendNode& node, bool compressed) {
    const float delta =
        FrameDelta(node, node.m_iCurrentFrame, compressed);
    return delta == 0.0f
        ? 0.0f
        : (delta - node.m_fTimeRemaining) / delta;
}

// Uncompressed interpolates prev + t*(cur - prev) (fsub
// cur-prev, fmadd prev @0x4633E4). Compressed interpolates
// prev + t*(prev - cur): fnmsub s4, s4, s7, s0 @0x463828 is
// s0 - s4*s7 = prev - cur (fnmsub Rd,Rn,Rm,Ra = Ra - Rn*Rm),
// then fmadd prev + t*that; same @0x463D68 in
// GetCurrentTranslationCompressed. The inverted compressed
// direction is an original quirk (TERAMATI).
CVector InterpolateTranslation(const CAnimBlendNode& node,
                               bool compressed, float t) {
    const CVector prev =
        FrameTranslation(node, node.m_iPreviousFrame, compressed);
    const CVector cur =
        FrameTranslation(node, node.m_iCurrentFrame, compressed);
    if (compressed)
        return {prev.x + t * (prev.x - cur.x),
                prev.y + t * (prev.y - cur.y),
                prev.z + t * (prev.z - cur.z)};
    return {prev.x + t * (cur.x - prev.x),
            prev.y + t * (cur.y - prev.y),
            prev.z + t * (cur.z - prev.z)};
}

bool UpdateImpl(CAnimBlendNode& node, CVector& translation,
                CQuaternion& rotation, float blendFactor,
                bool compressed) {
    translation = {};
    rotation = {};
    bool wrapped = false;
    if (Assoc(node).m_bitsFlag & 0x1) {
        node.m_fTimeRemaining -= Assoc(node).m_fTimeStep;
        if (!(node.m_fTimeRemaining > 0.0f))
            wrapped = Advance(node, compressed, true);
    }
    const float blend = BlendAmount(node, blendFactor);
    if (!(blend > 0.0f))
        return wrapped;
    const float t = InterpFactor(node, compressed);
    if (Seq(node).m_bitsFlag & 0x2) {
        const CVector interp =
            InterpolateTranslation(node, compressed, t);
        translation = {blend * interp.x, blend * interp.y,
                       blend * interp.z};
    }
    if (Seq(node).m_bitsFlag & 0x1) {
        rotation.Slerp(FrameQuat(node, node.m_iPreviousFrame, compressed),
                       FrameQuat(node, node.m_iCurrentFrame, compressed),
                       node.m_fTheta, node.m_fOOSinTheta, t);
        rotation.x *= blend;
        rotation.y *= blend;
        rotation.z *= blend;
        rotation.w *= blend;
    }
    return wrapped;
}

void GetCurrentTranslationImpl(CAnimBlendNode& node,
                               CVector& translation, float blendFactor,
                               bool compressed) {
    translation = {};
    const float blend = BlendAmount(node, blendFactor);
    if (!(blend > 0.0f) || !(Seq(node).m_bitsFlag & 0x2))
        return;
    const CVector interp = InterpolateTranslation(
        node, compressed, InterpFactor(node, compressed));
    translation = {blend * interp.x, blend * interp.y,
                   blend * interp.z};
}

void GetEndTranslationImpl(CAnimBlendNode& node, CVector& translation,
                           float blendFactor, bool compressed) {
    translation = {};
    const float blend = BlendAmount(node, blendFactor);
    if (!(blend > 0.0f) || !(Seq(node).m_bitsFlag & 0x2))
        return;
    // Last frame's translation; numFrames == 0 reads before the
    // buffer in the original too.
    const CVector end = FrameTranslation(
        node, Seq(node).m_iNumKeyFrames - 1, compressed);
    translation = {blend * end.x, blend * end.y, blend * end.z};
}

} // namespace

void CAnimBlendNode::Init() {
    // m_fTheta / m_fOOSinTheta are left untouched (TERAMATI).
    m_iCurrentFrame = -1;
    m_iPreviousFrame = -1;
    m_fTimeRemaining = 0.0f;
    m_pSequence = nullptr;
    m_pAssociation = nullptr;
}

bool CAnimBlendNode::UpdateTime() {
    if (!(Assoc(*this).m_bitsFlag & 0x1))
        return false;
    m_fTimeRemaining -= Assoc(*this).m_fTimeStep;
    if (m_fTimeRemaining > 0.0f)
        return false;
    return Advance(*this, false, false);
}

bool CAnimBlendNode::NextKeyFrameNoCalc() {
    return Advance(*this, false, false);
}

bool CAnimBlendNode::NextKeyFrame() {
    return Advance(*this, false, true);
}

bool CAnimBlendNode::NextKeyFrameCompressed() {
    return Advance(*this, true, true);
}

bool CAnimBlendNode::Update(CVector& translation,
                            CQuaternion& rotation, float blendFactor) {
    return UpdateImpl(*this, translation, rotation, blendFactor, false);
}

bool CAnimBlendNode::UpdateCompressed(CVector& translation,
                                      CQuaternion& rotation,
                                      float blendFactor) {
    return UpdateImpl(*this, translation, rotation, blendFactor, true);
}

void CAnimBlendNode::CalcDeltas() {
    if (!(Seq(*this).m_bitsFlag & 0x1))
        return;
    const CQuaternion prev = FrameQuat(*this, m_iPreviousFrame, false);
    const CQuaternion cur = FrameQuat(*this, m_iCurrentFrame, false);
    // Original dot @0x46329C: separate fmul + faddp, no FMA
    // contraction (TERAMATI); volatile forces per-product rounding.
    volatile float px = prev.x * cur.x;
    volatile float py = prev.y * cur.y;
    volatile float pz = prev.z * cur.z;
    volatile float pw = prev.w * cur.w;
    SetTheta(*this, ((px + py) + pz) + pw);
}

void CAnimBlendNode::CalcDeltasCompressed() {
    if (!(Seq(*this).m_bitsFlag & 0x1))
        return;
    const CQuaternion prev = FrameQuat(*this, m_iPreviousFrame, true);
    CQuaternion cur = FrameQuat(*this, m_iCurrentFrame, true);
    // Dot order y,x,z,w in the original (fmadd chain).
    float dot = prev.y * cur.y + prev.x * cur.x + prev.z * cur.z +
                prev.w * cur.w;
    if (dot < 0.0f) {
        // Flip the current keyframe in place (re-encoded int16,
        // truncated) so slerp takes the short arc (TERAMATI).
        uint8* frame = const_cast<uint8*>(
            Frame(*this, m_iCurrentFrame, true));
        const float comps[4] = {cur.x, cur.y, cur.z, cur.w};
        for (int i = 0; i < 4; ++i) {
            const int16 encoded =
                static_cast<int16>(comps[i] * -4096.0f);
            std::memcpy(frame + i * 2, &encoded, sizeof(encoded));
        }
        cur = {-cur.x, -cur.y, -cur.z, -cur.w};
        dot = prev.y * cur.y + prev.x * cur.x + prev.z * cur.z +
              prev.w * cur.w;
    }
    SetTheta(*this, dot);
}

void CAnimBlendNode::GetCurrentTranslation(CVector& translation,
                                           float blendFactor) {
    GetCurrentTranslationImpl(*this, translation, blendFactor, false);
}

void CAnimBlendNode::GetCurrentTranslationCompressed(
    CVector& translation, float blendFactor) {
    GetCurrentTranslationImpl(*this, translation, blendFactor, true);
}

void CAnimBlendNode::GetEndTranslation(CVector& translation,
                                       float blendFactor) {
    GetEndTranslationImpl(*this, translation, blendFactor, false);
}

void CAnimBlendNode::GetEndTranslationCompressed(CVector& translation,
                                                 float blendFactor) {
    GetEndTranslationImpl(*this, translation, blendFactor, true);
}

bool CAnimBlendNode::FindKeyFrame(float time) {
    const int numFrames = Seq(*this).m_iNumKeyFrames;
    if (numFrames < 1)
        return false;
    m_iCurrentFrame = 0;
    m_iPreviousFrame = 0;
    if (numFrames == 1) {
        m_fTimeRemaining = 0.0f;
        CalcDeltas(); // self-dot of frame 0 in the original
        return true;
    }
    m_iCurrentFrame = 1;
    int prev = 0;
    int cur = 1;
    float delta = FrameDelta(*this, cur, false);
    if (!(delta >= time)) {
        for (;;) {
            if (static_cast<int16>(cur + 1) >= numFrames) {
                if (!(Assoc(*this).m_bitsFlag & 0x2)) {
                    // Theta still updated, then failure (TERAMATI).
                    CalcDeltas();
                    m_fTimeRemaining = 0.0f;
                    return false;
                }
                // Wrap restarts the search from frame 1, still
                // subtracting deltas from the given time.
                cur = 0;
                m_iCurrentFrame = 0;
            }
            prev = cur;
            cur = prev + 1;
            m_iPreviousFrame = static_cast<int16>(prev);
            m_iCurrentFrame = static_cast<int16>(cur);
            time -= delta;
            delta = FrameDelta(*this, cur, false);
            if (!(time > delta))
                break;
        }
    }
    m_fTimeRemaining = delta - time;
    CalcDeltas();
    return true;
}

bool CAnimBlendNode::SetupKeyFrameCompressed() {
    const int numFrames = Seq(*this).m_iNumKeyFrames;
    if (numFrames < 1)
        return false;
    m_iCurrentFrame = 1;
    m_iPreviousFrame = 0;
    if (numFrames == 1) {
        m_iCurrentFrame = 0;
        m_fTimeRemaining = 0.0f;
    } else {
        m_fTimeRemaining = FrameDelta(*this, 1, true);
    }
    CalcDeltasCompressed();
    return true;
}
