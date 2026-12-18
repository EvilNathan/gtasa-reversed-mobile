// Host tests for CAnimBlendNode (Animation/AnimBlendNode.cpp).
// Standalone main; build with AnimBlendNode.cpp + Quaternion.cpp +
// Vector.cpp. Sequence/association objects are layout buffers cast
// to the forward-declared types, matching the DWARF offsets.
#include <cmath>
#include <cstdio>
#include <cstring>

#include "../source/game/Animation/AnimBlendNode.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            ++failures;                                                 \
        }                                                               \
    } while (0)
#define CHECK_NEAR(a, b) CHECK(std::fabs((a) - (b)) < 1e-5f)

struct SeqBuf {
    uint32 hash = 0;
    uint16 flags = 0x3; // rotation + translation
    int16 num = 3;
    uint8* frames = nullptr;
};
struct AssocBuf {
    uint8 pad0[0x30] = {};
    float blend = 1.0f;
    uint8 pad1[0xC] = {};
    float timeStep = 0.0f;
    int16 animId = 0;
    uint16 flags = 0x1; // playing
    uint8 pad2[0x18] = {};
};

struct KeyFrame {
    float quat[4];
    float delta;
    float trans[3];
};
static_assert(sizeof(KeyFrame) == 32, "");

static void Attach(CAnimBlendNode& node, SeqBuf& seq, AssocBuf& assoc) {
    node.m_pSequence = reinterpret_cast<CAnimBlendSequence*>(&seq);
    node.m_pAssociation =
        reinterpret_cast<CAnimBlendAssociation*>(&assoc);
}

int main() {
    // Init: frames -1, pointers/time cleared, theta untouched.
    {
        CAnimBlendNode node;
        node.m_fTheta = 7.0f;
        node.m_fOOSinTheta = 8.0f;
        node.m_fTimeRemaining = 3.0f;
        node.Init();
        CHECK(node.m_iCurrentFrame == -1 && node.m_iPreviousFrame == -1);
        CHECK(node.m_fTimeRemaining == 0.0f);
        CHECK(node.m_pSequence == nullptr &&
              node.m_pAssociation == nullptr);
        CHECK(node.m_fTheta == 7.0f && node.m_fOOSinTheta == 8.0f);
    }

    // Uncompressed: 3 frames, deltas 0/1/2, translations x=0/10/20,
    // identity -> 90deg about z (quat z=w=sin/cos 45deg) -> identity.
    const float s = 0.70710678f;
    KeyFrame frames[3] = {
        {{0, 0, 0, 1}, 0.0f, {0, 0, 0}},
        {{0, 0, s, s}, 1.0f, {10, 0, 0}},
        {{0, 0, 0, 1}, 2.0f, {20, 0, 0}},
    };
    SeqBuf seq;
    seq.frames = reinterpret_cast<uint8*>(frames);
    AssocBuf assoc;
    CAnimBlendNode node;
    Attach(node, seq, assoc);

    // FindKeyFrame(0.25): inside frame 1, 0.75 remaining.
    CHECK(node.FindKeyFrame(0.25f));
    CHECK(node.m_iPreviousFrame == 0 && node.m_iCurrentFrame == 1);
    CHECK_NEAR(node.m_fTimeRemaining, 0.75f);
    CHECK_NEAR(node.m_fTheta, 0.78539816f); // acos(0.7071)
    CHECK_NEAR(node.m_fOOSinTheta, 1.0f / std::sin(0.78539816f));

    // GetCurrentTranslation at t=0.25, blend factor 0.5.
    CVector trans;
    node.GetCurrentTranslation(trans, 0.5f);
    CHECK_NEAR(trans.x, 1.25f);
    // Association flag 0x10 ignores the factor.
    assoc.flags |= 0x10;
    node.GetCurrentTranslation(trans, 0.5f);
    CHECK_NEAR(trans.x, 2.5f);
    assoc.flags &= ~0x10;
    // End translation = last frame * blend.
    node.GetEndTranslation(trans, 0.5f);
    CHECK_NEAR(trans.x, 10.0f);

    // Update with no time step: slerp a quarter of the way.
    CQuaternion rot;
    CHECK(!node.Update(trans, rot, 1.0f));
    CHECK_NEAR(trans.x, 2.5f);
    // CQuaternion::Slerp coeffA = sin(theta - t*theta)/sin(theta)
    // (fmsub angle - t*angle @0x538CD8), coeffB = sin(t*theta)/
    // sin(theta): the standard slerp weights.
    const float coeffA =
        std::sin(0.78539816f - 0.25f * 0.78539816f) /
        std::sin(0.78539816f);
    const float coeffB =
        std::sin(0.25f * 0.78539816f) / std::sin(0.78539816f);
    CHECK_NEAR(rot.z, coeffB * s);
    CHECK_NEAR(rot.w, coeffA + coeffB * s);

    // Advance past frame 1 into frame 2 (delta 2).
    assoc.timeStep = 1.0f;
    CHECK(!node.UpdateTime());
    CHECK(node.m_iPreviousFrame == 1 && node.m_iCurrentFrame == 2);
    CHECK_NEAR(node.m_fTimeRemaining, 1.75f);

    // Non-repeating end: restored to last frame, time zeroed.
    assoc.timeStep = 5.0f;
    CHECK(!node.UpdateTime());
    CHECK(node.m_iCurrentFrame == 2);
    CHECK(node.m_fTimeRemaining == 0.0f);

    // Repeating end wraps and reports true.
    assoc.flags |= 0x2;
    node.m_iCurrentFrame = 2;
    node.m_fTimeRemaining = -0.5f;
    // One call wraps through frame 0 (delta 0) into frame 1.
    CHECK(node.NextKeyFrameNoCalc());
    CHECK(node.m_iPreviousFrame == 0 && node.m_iCurrentFrame == 1);
    CHECK_NEAR(node.m_fTimeRemaining, 0.5f);
    assoc.flags &= ~0x2;

    // FindKeyFrame past the end, non-repeating: false, time zeroed,
    // theta still computed for the last pair.
    CHECK(!node.FindKeyFrame(100.0f));
    CHECK(node.m_iPreviousFrame == 1 && node.m_iCurrentFrame == 2);
    CHECK(node.m_fTimeRemaining == 0.0f);
    CHECK_NEAR(node.m_fTheta, 0.78539816f);

    // Single frame sequence.
    seq.num = 1;
    CHECK(node.FindKeyFrame(0.0f));
    CHECK(node.m_iCurrentFrame == 0 && node.m_iPreviousFrame == 0);
    CHECK_NEAR(node.m_fTheta, 0.0f); // self-dot of identity
    CHECK(node.m_fOOSinTheta == 0.0f);
    seq.num = 0;
    CHECK(!node.FindKeyFrame(0.0f));
    CHECK(!node.SetupKeyFrameCompressed());
    seq.num = 3;

    // Compressed: stride 16, quat int16/4096, delta int16/60,
    // translation int16/1024. Frame 1 quat negated identity so
    // CalcDeltasCompressed must flip it in place.
    struct CFrame {
        int16 quat[4];
        int16 delta;
        int16 trans[3];
    };
    static_assert(sizeof(CFrame) == 16, "");
    CFrame cframes[3] = {
        {{0, 0, 0, 4096}, 0, {0, 0, 0}},
        {{0, 0, 0, -4096}, 60, {10240, 0, 0}},
        {{0, 0, 0, 4096}, 120, {20480, 0, 0}},
    };
    seq.frames = reinterpret_cast<uint8*>(cframes);
    CHECK(node.SetupKeyFrameCompressed());
    CHECK(node.m_iPreviousFrame == 0 && node.m_iCurrentFrame == 1);
    CHECK_NEAR(node.m_fTimeRemaining, 1.0f);
    CHECK(cframes[1].quat[3] == 4096); // flipped in place
    CHECK_NEAR(node.m_fTheta, 0.0f);

    // Compressed translation quirk: prev + t*(prev - cur).
    node.m_fTimeRemaining = 0.75f; // t = 0.25
    node.GetCurrentTranslationCompressed(trans, 1.0f);
    CHECK_NEAR(trans.x, -2.5f);
    node.GetEndTranslationCompressed(trans, 0.5f);
    CHECK_NEAR(trans.x, 10.0f);

    // UpdateCompressed, not playing: rotation is identity * blend.
    assoc.flags &= ~0x1;
    CHECK(!node.UpdateCompressed(trans, rot, 0.5f));
    CHECK_NEAR(trans.x, -1.25f);
    CHECK_NEAR(rot.w, 0.5f);

    // Zero blend: outputs zeroed, no interpolation.
    assoc.blend = 0.0f;
    trans = {9, 9, 9};
    rot = {9, 9, 9, 9};
    CHECK(!node.Update(trans, rot, 1.0f));
    CHECK(trans.x == 0.0f && rot.w == 0.0f);

    if (failures == 0)
        std::printf("test_anim_node: PASS\n");
    return failures ? 1 : 0;
}
