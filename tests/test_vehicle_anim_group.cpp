// Host tests for VehicleAnimGroup.cpp (CVehicleAnimGroup, 3
// ledger symbols). Weak functional stubs for the already
// reversed CAnimManager::GetAnimAssociation /
// UncompressAnimation come first (out-of-line, so the real
// AnimManager.cpp wins when linked into gtarev and these win
// over tests/collision_stubs.cpp's weak-inert stubs by link
// order); exp2f is the real libm one. No libc/libm/std::/
// new/delete or vtable/typeinfo stubs. The group and the fake
// association/hierarchy/sequence are raw storage at the DWARF
// offsets, so no ctor externals run and no vptr is asserted.
// Build (standalone):
//   g++ -std=c++17 -Wall -Wextra -O2 tests/test_vehicle_anim_group.cpp
//       source/game/Vehicles/VehicleAnimGroup.cpp -o /tmp/test_vag
#undef NDEBUG
#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>

#include "../source/game/Animation/AnimManager.h"
#include "../source/game/Vehicles/VehicleAnimGroup.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            ++failures;                                                 \
        }                                                               \
    } while (0)

template <typename T>
static T& At(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}

// --- fake association -> hierarchy -> sequence[0] ---------------
alignas(8) static char assocBuf[0x20];
alignas(8) static char hierBuf[0x28];
alignas(8) static char seqBuf[0x10];
alignas(8) static char seqBuf2[0x10];
alignas(8) static char framesBuf[3 * 32];

static int getAssocCalls = 0;
static int32 lastGroup = -999;
static int32 lastAnim = -999;
static int uncompressCalls = 0;
static void* lastHierarchy = nullptr;
static bool swapSequencesOnUncompress = false;

// --- weak stubs: already reversed (AnimManager.cpp) ------------
__attribute__((weak)) CAnimBlendStaticAssociation*
CAnimManager::GetAnimAssociation(AssocGroupId group,
                                AnimationId anim) {
    ++getAssocCalls;
    lastGroup = group;
    lastAnim = anim;
    return reinterpret_cast<CAnimBlendStaticAssociation*>(assocBuf);
}

__attribute__((weak)) void CAnimManager::UncompressAnimation(
    CAnimBlendHierarchy* hierarchy) {
    ++uncompressCalls;
    lastHierarchy = hierarchy;
    if (swapSequencesOnUncompress)
        At<void*>(hierarchy, 0x8) = seqBuf2; // m_pSequences
}

static void ResetFakeAnim(uint16 bitsFlag, int16 numKeyFrames) {
    std::memset(assocBuf, 0, sizeof(assocBuf));
    std::memset(hierBuf, 0, sizeof(hierBuf));
    std::memset(seqBuf, 0, sizeof(seqBuf));
    std::memset(seqBuf2, 0, sizeof(seqBuf2));
    std::memset(framesBuf, 0, sizeof(framesBuf));
    At<void*>(assocBuf, 0x18) = hierBuf; // m_pAnimBlendHierarchy
    At<void*>(hierBuf, 0x8) = seqBuf;    // m_pSequences
    At<uint16>(seqBuf, 0x4) = bitsFlag;  // m_bitsFlag
    At<int16>(seqBuf, 0x6) = numKeyFrames;
    At<void*>(seqBuf, 0x8) = framesBuf; // m_pKeyFrames
    // Decoy sequence swapped in by Uncompress: 1 frame, no
    // translation flag, different keyframe storage.
    At<uint16>(seqBuf2, 0x4) = 0;
    At<int16>(seqBuf2, 0x6) = 1;
    At<void*>(seqBuf2, 0x8) = framesBuf + 64;
    getAssocCalls = 0;
    uncompressCalls = 0;
    lastGroup = lastAnim = -999;
    lastHierarchy = nullptr;
    swapSequencesOnUncompress = false;
}

static void SetFrameTrans(int frame, int stride, float x, float y,
                          float z) {
    CVector& v = At<CVector>(framesBuf, frame * stride + 0x14);
    v.x = x;
    v.y = y;
    v.z = z;
}

int main() {
    alignas(8) static char groupBuf[sizeof(CVehicleAnimGroup)];
    std::memset(groupBuf, 0, sizeof(groupBuf));
    CVehicleAnimGroup& g =
        *reinterpret_cast<CVehicleAnimGroup*>(groupBuf);
    g.m_firstGroup = 10;
    g.m_secondGroup = 20;

    // --- GetGroup ----------------------------------------------
    g.m_flags = 0;
    CHECK(g.GetGroup(355) == 10);
    CHECK(g.GetGroup(359) == 10);
    CHECK(g.GetGroup(390) == 10);
    CHECK(g.GetGroup(0) == 10);
    g.m_flags = ~0;
    CHECK(g.GetGroup(355) == 20);
    CHECK(g.GetGroup(377) == 20); // default mask 1
    CHECK(g.GetGroup(-5) == 20);
    g.m_flags = 1 << 3; // getin front + getin window
    CHECK(g.GetGroup(359) == 20);
    CHECK(g.GetGroup(360) == 20);
    CHECK(g.GetGroup(363) == 20);
    CHECK(g.GetGroup(361) == 10); // getin rear is bit 4
    CHECK(g.GetGroup(355) == 10);
    CHECK(g.GetGroup(377) == 10); // mask 1, not bit 3
    CHECK(g.GetGroup(351) == 10); // align: default mask 1
    g.m_flags = 1; // default-class anims only
    CHECK(g.GetGroup(377) == 20);
    CHECK(g.GetGroup(351) == 20);
    CHECK(g.GetGroup(999) == 20);
    CHECK(g.GetGroup(355) == 10);
    g.m_flags = (1 << 15) | (1 << 17);
    CHECK(g.GetGroup(386) == 20); // close door rolling
    CHECK(g.GetGroup(389) == 20);
    CHECK(g.GetGroup(390) == 20);
    CHECK(g.GetGroup(387) == 10); // fall out is bit 16
    // Sign extension of the int8 groups.
    g.m_firstGroup = -3;
    g.m_secondGroup = -7;
    g.m_flags = 0;
    CHECK(g.GetGroup(359) == -3);
    g.m_flags = ~0;
    CHECK(g.GetGroup(359) == -7);
    g.m_firstGroup = 10;
    g.m_secondGroup = 20;

    // --- ComputeCriticalBlendTime ------------------------------
    for (int i = 0; i < 5; ++i)
        g.m_criticalBlendTimes[i] = 0.1f * (i + 1);
    CHECK(g.ComputeCriticalBlendTime(351) == 0.1f);
    CHECK(g.ComputeCriticalBlendTime(363) == 0.1f);
    CHECK(g.ComputeCriticalBlendTime(384) == 0.2f);
    CHECK(g.ComputeCriticalBlendTime(385) == 0.2f);
    CHECK(g.ComputeCriticalBlendTime(373) == 0.3f);
    CHECK(g.ComputeCriticalBlendTime(376) == 0.3f);
    CHECK(g.ComputeCriticalBlendTime(378) == 0.4f);
    CHECK(g.ComputeCriticalBlendTime(379) == 0.4f);
    CHECK(g.ComputeCriticalBlendTime(387) == 0.5f);
    CHECK(g.ComputeCriticalBlendTime(388) == 0.5f);
    CHECK(g.ComputeCriticalBlendTime(364) == 0.0f); // pullout
    CHECK(g.ComputeCriticalBlendTime(377) == 0.0f);
    CHECK(g.ComputeCriticalBlendTime(380) == 0.0f);
    CHECK(g.ComputeCriticalBlendTime(386) == 0.0f);
    CHECK(g.ComputeCriticalBlendTime(389) == 0.0f);
    CHECK(g.ComputeCriticalBlendTime(0) == 0.0f);
    CHECK(g.ComputeCriticalBlendTime(-1) == 0.0f);

    // --- ComputeAnimDoorOffsets: cache hit ---------------------
    ResetFakeAnim(0x2, 2);
    g.m_flags = 0;
    g.m_offsets[0] = CVector(1.0f, 2.0f, 3.0f);
    CVector out = g.ComputeAnimDoorOffsets(0);
    CHECK(out.x == 1.0f && out.y == 2.0f && out.z == 3.0f);
    CHECK(getAssocCalls == 0 && uncompressCalls == 0);
    // NaN squared length also counts as "already computed".
    g.m_offsets[0] = CVector(
        std::numeric_limits<float>::quiet_NaN(), 0.0f, 0.0f);
    out = g.ComputeAnimDoorOffsets(0);
    CHECK(std::isnan(out.x));
    CHECK(getAssocCalls == 0);

    // --- ComputeAnimDoorOffsets: fill from last keyframe -------
    ResetFakeAnim(0x2, 2); // translation frames, stride 32
    SetFrameTrans(0, 32, 9.0f, 9.0f, 9.0f);
    SetFrameTrans(1, 32, 1.5f, -2.5f, 3.5f);
    g.m_offsets[0] = CVector(0.0f, 0.0f, 0.0f);
    g.m_flags = 1 << 3; // door 0 -> anim 359, bit 3 -> second
    out = g.ComputeAnimDoorOffsets(0);
    CHECK(getAssocCalls == 1 && lastAnim == 359 && lastGroup == 20);
    CHECK(uncompressCalls == 1 && lastHierarchy == hierBuf);
    CHECK(out.x == 1.5f && out.y == -2.5f && out.z == 3.5f);
    CHECK(g.m_offsets[0].x == 1.5f); // cached in place
    out = g.ComputeAnimDoorOffsets(0); // now a cache hit
    CHECK(getAssocCalls == 1);

    // Door -> anim mapping (flags 0 => first group).
    const int32 doorAnim[7] = {359, 361, 363, 373, 375, 378, 379};
    for (int door = 0; door < 7; ++door) {
        ResetFakeAnim(0x2, 1);
        SetFrameTrans(0, 32, 4.0f, 5.0f, 6.0f);
        g.m_flags = 0;
        g.m_offsets[door] = CVector(0.0f, 0.0f, 0.0f);
        out = g.ComputeAnimDoorOffsets(door);
        CHECK(lastAnim == doorAnim[door] && lastGroup == 10);
        CHECK(out.x == 4.0f && out.y == 5.0f && out.z == 6.0f);
    }
    // Door 3 -> anim 373 is bit 9.
    ResetFakeAnim(0x2, 1);
    SetFrameTrans(0, 32, 4.0f, 5.0f, 6.0f);
    g.m_flags = 1 << 9;
    g.m_offsets[3] = CVector(0.0f, 0.0f, 0.0f);
    g.ComputeAnimDoorOffsets(3);
    CHECK(lastGroup == 20);

    // No keyframes: offset stays zero, uncompress still ran.
    ResetFakeAnim(0x2, 0);
    g.m_offsets[1] = CVector(0.0f, 0.0f, 0.0f);
    out = g.ComputeAnimDoorOffsets(1);
    CHECK(out.x == 0.0f && out.y == 0.0f && out.z == 0.0f);
    CHECK(getAssocCalls == 1 && uncompressCalls == 1);

    // No-translation flag: stride 20, but 12 bytes at +0x14 are
    // still copied (reads past the 20-byte frame, quirk).
    ResetFakeAnim(0x0, 2);
    SetFrameTrans(1, 20, 7.0f, 8.0f, 9.0f); // at 20+0x14
    g.m_offsets[2] = CVector(0.0f, 0.0f, 0.0f);
    out = g.ComputeAnimDoorOffsets(2);
    CHECK(out.x == 7.0f && out.y == 8.0f && out.z == 9.0f);

    // Sequence pointer is taken before UncompressAnimation: a
    // swap inside it is not seen (quirk).
    ResetFakeAnim(0x2, 1);
    SetFrameTrans(0, 32, 2.0f, 3.0f, 4.0f);
    swapSequencesOnUncompress = true;
    g.m_offsets[4] = CVector(0.0f, 0.0f, 0.0f);
    out = g.ComputeAnimDoorOffsets(4);
    CHECK(out.x == 2.0f && out.y == 3.0f && out.z == 4.0f);

    if (failures == 0)
        std::printf("test_vehicle_anim_group: all checks passed\n");
    return failures ? 1 : 0;
}
