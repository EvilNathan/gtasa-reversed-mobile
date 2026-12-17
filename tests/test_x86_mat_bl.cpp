// Host tests for X86MatBl (x86matbl.cpp). No device, no game
// process. Externals already reversed in other TUs (RpSkin.cpp,
// RwMatrix.cpp, RwFrame.cpp, SkinMBR.cpp's _rpSkinGlobals) get
// weak recording fakes so the real definitions win when linked.
// No libc/libm/std::/new/delete/vtable/typeinfo stubs.
#undef NDEBUG
#include "../source/game/Renderer/X86MatBl.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

// ---- recording fakes ----
alignas(16) static unsigned char g_alignedBuf[0x40 * 4];
alignas(16) static unsigned char g_invBuf[0x40 * 4];
alignas(16) static unsigned char g_hierBuf[0x40 * 4];
alignas(16) static unsigned char g_ltmBuf[0x40 * 4];
static RwMatrixTag* g_aligned =
    reinterpret_cast<RwMatrixTag*>(g_alignedBuf);
static RwMatrixTag* g_inv =
    reinterpret_cast<RwMatrixTag*>(g_invBuf);
static RwMatrixTag* g_hierMats =
    reinterpret_cast<RwMatrixTag*>(g_hierBuf);
static const void* g_tmp;
static const void* g_invAtomic;
static std::vector<std::string> g_log;
static RwFrame* g_frames[4];
static int g_frameCount;

static std::string Name(const void* p) {
    const char* bases[] = {"aligned", "inv", "hier", "ltm"};
    const unsigned char* bufs[] = {g_alignedBuf, g_invBuf,
                                   g_hierBuf, g_ltmBuf};
    for (int b = 0; b < 4; b++) {
        const auto* c = static_cast<const unsigned char*>(p);
        if (c >= bufs[b] && c < bufs[b] + sizeof(g_alignedBuf))
            return bases[b] +
                   std::to_string((c - bufs[b]) / 0x40);
    }
    if (p == g_tmp)
        return "tmp";
    if (p == g_invAtomic)
        return "invAtomic";
    return "?";
}

__attribute__((weak)) SkinGlobals g_skinGlobals
    asm("_rpSkinGlobals");

extern "C" __attribute__((weak)) RwMatrixTag*
RpSkinGetSkinToBoneMatrices(RpSkin* skin) {
    g_log.push_back(skin ? "getInv" : "getInvNull");
    return g_inv;
}

RwMatrixTag* RwMatrixMultiply(RwMatrixTag* dst,
                              const RwMatrixTag* src1,
                              const RwMatrixTag* src2);
__attribute__((weak)) RwMatrixTag* RwMatrixMultiply(
    RwMatrixTag* dst, const RwMatrixTag* src1,
    const RwMatrixTag* src2) {
    if (Name(dst) == "?")
        g_tmp = dst;
    g_log.push_back("mul(" + Name(dst) + "," + Name(src1) + "," +
                    Name(src2) + ")");
    return dst;
}

RwMatrixTag* RwMatrixInvert(RwMatrixTag* matrixOut,
                            const RwMatrixTag* matrixIn);
__attribute__((weak)) RwMatrixTag* RwMatrixInvert(
    RwMatrixTag* matrixOut, const RwMatrixTag* matrixIn) {
    g_invAtomic = matrixOut;
    g_log.push_back("invert(" + Name(matrixIn) + ")");
    return matrixOut;
}

RwFrame* g_atomicFrame;
RwFrame* g_nodeFrames[2];
RwMatrixTag* RwFrameGetLTM(RwFrame* frame);
__attribute__((weak)) RwMatrixTag* RwFrameGetLTM(
    RwFrame* frame) {
    int slot = frame == g_atomicFrame ? 0
               : frame == g_nodeFrames[0] ? 1
                                          : 2;
    g_log.push_back("ltm" + std::to_string(slot));
    g_frames[g_frameCount++] = frame;
    return reinterpret_cast<RwMatrixTag*>(g_ltmBuf + slot * 0x40);
}

// ---- fixtures ----
static RpAtomic g_atomic;
static RpSkin g_skin;
static RpHAnimHierarchy g_hierarchy;
static RpHAnimNodeInfo g_nodes[2];
static RwFrame g_frameStorage[3];

static void Reset(int32 flags, int32 numNodes) {
    std::memset(&g_atomic, 0, sizeof(g_atomic));
    std::memset(&g_hierarchy, 0, sizeof(g_hierarchy));
    std::memset(g_nodes, 0, sizeof(g_nodes));
    std::memset(&_rpSkinGlobals, 0, sizeof(_rpSkinGlobals));
    _rpSkinGlobals.matrixCache.aligned = g_aligned;
    g_atomicFrame = &g_frameStorage[0];
    g_nodeFrames[0] = &g_frameStorage[1];
    g_nodeFrames[1] = &g_frameStorage[2];
    g_atomic.frame = g_atomicFrame;
    g_hierarchy.flags = flags;
    g_hierarchy.numNodes = numNodes;
    g_hierarchy.pMatrixArray = g_hierMats;
    g_hierarchy.pNodeInfo = g_nodes;
    g_nodes[0].pFrame = g_nodeFrames[0];
    g_nodes[1].pFrame = g_nodeFrames[1];
    g_log.clear();
    g_tmp = nullptr;
    g_invAtomic = nullptr;
    g_frameCount = 0;
}

static void CheckLog(std::vector<std::string> expected) {
    if (g_log != expected) {
        std::printf("FAIL log got:");
        for (auto& s : g_log)
            std::printf(" %s", s.c_str());
        std::printf("\n     expected:");
        for (auto& s : expected)
            std::printf(" %s", s.c_str());
        std::printf("\n");
        failures++;
    }
}

int main() {
    // Null hierarchy: nullptr, nothing called.
    Reset(0, 2);
    CHECK(_rpSkinPrepareAtomicMatrix(&g_atomic, &g_skin,
                                     nullptr) == nullptr);
    CHECK(_rpSkinPrepareAtomicMatrixWorldSpace(
              &g_atomic, &g_skin, nullptr) == nullptr);
    CheckLog({});

    // Prepare, default: inv*hier, then * inverse atomic LTM.
    Reset(0, 2);
    CHECK(_rpSkinPrepareAtomicMatrix(&g_atomic, &g_skin,
                                     &g_hierarchy) == g_aligned);
    CheckLog({"getInv", "ltm0", "invert(ltm0)",
              "mul(tmp,inv0,hier0)",
              "mul(aligned0,tmp,invAtomic)",
              "mul(tmp,inv1,hier1)",
              "mul(aligned1,tmp,invAtomic)"});

    // Prepare, NOMATRICES (bit 1 wins over LOCALSPACE):
    // inv*node LTM, then * inverse atomic LTM.
    Reset(0x2 | 0x4000, 2);
    CHECK(_rpSkinPrepareAtomicMatrix(&g_atomic, &g_skin,
                                     &g_hierarchy) == g_aligned);
    CheckLog({"getInv", "ltm0", "invert(ltm0)", "ltm1",
              "mul(tmp,inv0,ltm1)",
              "mul(aligned0,tmp,invAtomic)", "ltm2",
              "mul(tmp,inv1,ltm2)",
              "mul(aligned1,tmp,invAtomic)"});

    // Prepare, LOCALSPACE: inv*hier only, atomic untouched.
    Reset(0x4000, 2);
    CHECK(_rpSkinPrepareAtomicMatrix(&g_atomic, &g_skin,
                                     &g_hierarchy) == g_aligned);
    CheckLog({"getInv", "mul(aligned0,inv0,hier0)",
              "mul(aligned1,inv1,hier1)"});

    // Prepare, numNodes < 1: aligned returned; the default
    // branch still inverts, LOCALSPACE does nothing more.
    Reset(0, 0);
    CHECK(_rpSkinPrepareAtomicMatrix(&g_atomic, &g_skin,
                                     &g_hierarchy) == g_aligned);
    CheckLog({"getInv", "ltm0", "invert(ltm0)"});
    Reset(0x4000, -3);
    CHECK(_rpSkinPrepareAtomicMatrix(&g_atomic, &g_skin,
                                     &g_hierarchy) == g_aligned);
    CheckLog({"getInv"});

    // WorldSpace, default: inv*hier only.
    Reset(0, 2);
    CHECK(_rpSkinPrepareAtomicMatrixWorldSpace(
              &g_atomic, &g_skin, &g_hierarchy) == g_aligned);
    CheckLog({"getInv", "mul(aligned0,inv0,hier0)",
              "mul(aligned1,inv1,hier1)"});

    // WorldSpace, NOMATRICES: inv*node LTM.
    Reset(0x2, 2);
    CHECK(_rpSkinPrepareAtomicMatrixWorldSpace(
              &g_atomic, &g_skin, &g_hierarchy) == g_aligned);
    CheckLog({"getInv", "ltm1", "mul(aligned0,inv0,ltm1)",
              "ltm2", "mul(aligned1,inv1,ltm2)"});

    // WorldSpace, LOCALSPACE: inv*hier, then * atomic LTM
    // (fetched once, before the loop).
    Reset(0x4000, 2);
    CHECK(_rpSkinPrepareAtomicMatrixWorldSpace(
              &g_atomic, &g_skin, &g_hierarchy) == g_aligned);
    CheckLog({"getInv", "ltm0", "mul(tmp,inv0,hier0)",
              "mul(aligned0,tmp,ltm0)", "mul(tmp,inv1,hier1)",
              "mul(aligned1,tmp,ltm0)"});
    Reset(0x4000, 0);
    CHECK(_rpSkinPrepareAtomicMatrixWorldSpace(
              &g_atomic, &g_skin, &g_hierarchy) == g_aligned);
    CheckLog({"getInv", "ltm0"});

    // ---- GenericMatrixBlend ----
    // M0: identity + pos (10,20,30). M1: right (2,0,0),
    // up (0,3,0), at (0,0,4), pos (1,1,1).
    alignas(16) static float mats[2][16];
    std::memset(mats, 0, sizeof(mats));
    mats[0][0] = mats[0][5] = mats[0][10] = 1.0f;
    mats[0][12] = 10.0f;
    mats[0][13] = 20.0f;
    mats[0][14] = 30.0f;
    mats[1][0] = 2.0f;
    mats[1][5] = 3.0f;
    mats[1][10] = 4.0f;
    mats[1][12] = mats[1][13] = mats[1][14] = 1.0f;
    const RwMatrixTag* matrices =
        reinterpret_cast<const RwMatrixTag*>(mats);

    // v0: 0.5*M0 + 0.5*M1 of vert (1,2,3):
    //   M0 -> (11,22,33), M1 -> (3,7,13); blend (7,14.5,23).
    //   normal (1,0,0): M0 -> (1,0,0), M1 -> (2,0,0) => 1.5.
    // v1: w0 == 0 leaves dst untouched (sentinel).
    // v2: w1 == 0 drops w2 (quirk): only 1.0*M1 of (1,1,1)
    //   -> (3,4,5); normal (0,1,0) -> (0,3,0).
    RwMatrixWeights weights[3] = {{0.5f, 0.5f, 0.0f, 0.0f},
                                  {0.0f, 1.0f, 0.0f, 0.0f},
                                  {1.0f, 0.0f, 1.0f, 0.0f}};
    uint32 indices[3] = {0x00000100, 0x00000000, 0x00000101};
    // index bytes LE: v0 {0,1,0,0}, v2 {1,1,1,0}
    indices[0] = 0x00000100;
    RwV3d verts[3] = {{1, 2, 3}, {9, 9, 9}, {1, 1, 1}};
    RwV3d normals[3] = {{1, 0, 0}, {9, 9, 9}, {0, 1, 0}};
    alignas(16) static float dst[3][4];
    alignas(16) static float dstN[3][4];
    for (int i = 0; i < 3; i++)
        for (int c = 0; c < 4; c++)
            dst[i][c] = dstN[i][c] = -777.0f;
    _rpSkinGenericMatrixBlend(
        3, weights, indices, matrices,
        reinterpret_cast<uint8*>(dst), verts,
        reinterpret_cast<uint8*>(dstN), normals, 16);
    CHECK(dst[0][0] == 7.0f && dst[0][1] == 14.5f &&
          dst[0][2] == 23.0f && dst[0][3] == -777.0f);
    CHECK(dstN[0][0] == 1.5f && dstN[0][1] == 0.0f &&
          dstN[0][2] == 0.0f);
    CHECK(dst[1][0] == -777.0f && dstN[1][0] == -777.0f);
    CHECK(dst[2][0] == 3.0f && dst[2][1] == 4.0f &&
          dst[2][2] == 5.0f);
    CHECK(dstN[2][0] == 0.0f && dstN[2][1] == 3.0f &&
          dstN[2][2] == 0.0f);

    // Normals null: dstNormals untouched, positions blended.
    for (int c = 0; c < 4; c++)
        dst[0][c] = dstN[0][c] = -777.0f;
    _rpSkinGenericMatrixBlend(
        1, weights, indices, matrices,
        reinterpret_cast<uint8*>(dst), verts,
        reinterpret_cast<uint8*>(dstN), nullptr, 16);
    CHECK(dst[0][0] == 7.0f);
    CHECK(dstN[0][0] == -777.0f);

    // Negative w0 / -0.0f w0: untouched. Smallest denormal
    // (bits == 1) passes and assigns ~0.
    RwMatrixWeights bad[3] = {{-1.0f, 0, 0, 0},
                              {-0.0f, 0, 0, 0},
                              {0, 0, 0, 0}};
    int32 one = 1;
    std::memcpy(&bad[2].w0, &one, sizeof(one));
    uint32 idx0[3] = {0, 0, 0};
    for (int i = 0; i < 3; i++)
        dst[i][0] = -777.0f;
    _rpSkinGenericMatrixBlend(
        3, bad, idx0, matrices, reinterpret_cast<uint8*>(dst),
        verts, nullptr, nullptr, 16);
    CHECK(dst[0][0] == -777.0f);
    CHECK(dst[1][0] == -777.0f);
    CHECK(dst[2][0] != -777.0f && std::fabs(dst[2][0]) < 1e-30f);

    // numVertices < 1: nothing touched.
    dst[0][0] = -777.0f;
    _rpSkinGenericMatrixBlend(0, weights, indices, matrices,
                              reinterpret_cast<uint8*>(dst),
                              verts, nullptr, nullptr, 16);
    _rpSkinGenericMatrixBlend(-2, weights, indices, matrices,
                              reinterpret_cast<uint8*>(dst),
                              verts, nullptr, nullptr, 16);
    CHECK(dst[0][0] == -777.0f);

    if (failures)
        std::printf("%d failure(s)\n", failures);
    else
        std::printf("all x86_mat_bl tests passed\n");
    return failures ? 1 : 0;
}
