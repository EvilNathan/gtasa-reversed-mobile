// PalQuant — RWMBR/SDK/driver/common/palquant.cpp.
// Reversed from the arm64 disassembly/DWARF of the locked target;
// see PalQuant.h for layouts, quirks and labels. Status:
// reversed, NOT yet verified on device.

#include "PalQuant.h"

#include <cstring>

#if defined(__GNUC__) && !defined(__clang__)
#define PALQUANT_NOINLINE __attribute__((noinline, noclone))
#else
#define PALQUANT_NOINLINE __attribute__((noinline))
#endif

// Canonical signatures from RwMemory.h (bamemory.cpp, already
// reversed there); declared locally because that header cannot
// be included next to RwTexture.h. PLT calls TERAMATI.
RwFreeList* RwFreeListCreate(int32 entrySize,
                             int32 entriesPerBlock,
                             int32 alignment); // 0x27F2CC
RwBool RwFreeListDestroy(RwFreeList* freeList); // 0x27F4AC

namespace {

// rwPalQuant field overlay (palquant.h:70, DWARF TERAMATI);
// RwTexture.h only carries the opaque 0x20 pad.
struct PalQuantLayout {
    box* Mcube;                 // 0x00
    float* Mvv;                 // 0x08
    OctNode* root;              // 0x10
    RwFreeList* cubefreelist;   // 0x18
};
VALIDATE_SIZE(PalQuantLayout, 0x20);
VALIDATE_OFFSET(PalQuantLayout, Mvv, 0x8);
VALIDATE_OFFSET(PalQuantLayout, root, 0x10);
VALIDATE_OFFSET(PalQuantLayout, cubefreelist, 0x18);

PalQuantLayout* Layout(rwPalQuant* pq) {
    return reinterpret_cast<PalQuantLayout*>(pq);
}

inline uint8* Channels(RwRGBA* c) {
    return reinterpret_cast<uint8*>(c);
}
inline const uint8* Channels(const RwRGBA* c) {
    return reinterpret_cast<const uint8*>(c);
}

template <typename Fn>
Fn EngineFn(int32 offset) {
    return *reinterpret_cast<Fn*>(
        static_cast<char*>(RwEngineInstance) + offset);
}

using FreeFn = void (*)(void* ptr);
using CallocFn = void* (*)(uint64 numObj, uint64 sizeObj);
using FreeListAllocFn = void* (*)(RwFreeList* freeList);
using FreeListFreeFn = void (*)(RwFreeList* freeList, void* entry);

// File-static ColShift[32] (0x88F8D0, TERAMATI): spreads the top
// 5 bits of a channel into bit positions 0/4/8/12/16 (level 0
// gets bit 7, level 4 gets bit 3). Zero until _rwPalQuantInit.
uint64 ColShift[32];

// Inlined in the original (DWARF abstract origin, palquant.cpp:85).
inline uint64 GetOctAdr(const RwRGBA* c) {
    return (ColShift[c->g >> 3] << 2) | (ColShift[c->r >> 3] << 3) |
           (ColShift[c->b >> 3] << 1) | ColShift[c->a >> 3];
}

// Inlined InitLeaf (palquant.cpp:37): only 0x1C bytes touched.
inline LeafNode* InitLeaf(LeafNode* leaf) {
    leaf->weight = 0.0f;
    leaf->ac[0] = leaf->ac[1] = leaf->ac[2] = leaf->ac[3] = 0.0f;
    leaf->m2 = 0.0f;
    leaf->palIndex = 0xFF;
    return leaf;
}

// Inlined CreateCube + InitBranch (palquant.cpp:72/55): branch
// nodes are fully zeroed.
inline OctNode* CreateCube(RwFreeList* fl) {
    OctNode* cube =
        static_cast<OctNode*>(EngineFn<FreeListAllocFn>(0x268)(fl));
    std::memset(cube, 0, sizeof(OctNode));
    return cube;
}

// Inlined AllocateToLeaf (palquant.cpp:98): walk/create the 5
// levels under root following the nibbles of Octs, low first.
inline LeafNode* AllocateToLeaf(rwPalQuant* pq, OctNode* root,
                                uint64 Octs, int32 depth) {
    OctNode* node = root;
    for (int32 level = 0; level < depth; ++level) {
        const uint64 index = (Octs >> (level * 4)) & 0xF;
        OctNode* child = node->Branch.dir[index];
        if (!child) {
            if (level == depth - 1) {
                child = static_cast<OctNode*>(
                    EngineFn<FreeListAllocFn>(0x268)(
                        Layout(pq)->cubefreelist));
                node->Branch.dir[index] = child;
                InitLeaf(&child->Leaf);
            } else {
                child = CreateCube(Layout(pq)->cubefreelist);
                node->Branch.dir[index] = child;
            }
        }
        node = child;
    }
    return &node->Leaf;
}

// Inlined GetIndex (palquant.cpp:911): same walk, no creation;
// a missing node dereferences null exactly like the original.
inline int32 GetIndex(OctNode* root, uint64 Octs, int32 depth) {
    OctNode* node = root;
    for (int32 level = 0; level < depth; ++level)
        node = node->Branch.dir[(Octs >> (level * 4)) & 0xF];
    return node->Leaf.palIndex;
}

inline __attribute__((always_inline)) void AccumulatePixel(rwPalQuant* pq, const RwRGBA* color,
                            float weight) {
    LeafNode* leaf =
        AllocateToLeaf(pq, Layout(pq)->root, GetOctAdr(color), 5);
    // rColor = color * (1/255) * weight (TERAMATI constant
    // 0x3B808081 and multiply order).
    const float inv = 0.0039215689f; // 1/255
    float rColor[4];
    for (int32 i = 0; i < 4; ++i)
        rColor[i] = static_cast<float>(Channels(color)[i]) * inv * weight;
    leaf->weight += weight;
    for (int32 i = 0; i < 4; ++i)
        leaf->ac[i] += rColor[i];
    leaf->m2 += weight * (rColor[0] * rColor[0] +
                          rColor[1] * rColor[1] +
                          rColor[2] * rColor[2] +
                          rColor[3] * rColor[3]);
}

inline float SumSq(const float ac[4]) {
    return ac[0] * ac[0] + ac[1] * ac[1] + ac[2] * ac[2] +
           ac[3] * ac[3];
}

// Box variance as ResolvePalette computes it: no zero guard on
// the weight division (TERAMATI).
inline float Variance(const LeafNode* volume) {
    return volume->m2 - SumSq(volume->ac) / volume->weight;
}

inline LeafNode ZeroVolume() {
    LeafNode volume;
    InitLeaf(&volume);
    return volume;
}

inline void StorePaletteEntry(RwRGBA* entry, const LeafNode* volume) {
    // 255.99989f (TERAMATI constant 0x437FFFF9 at 0x70BD94).
    const float scale =
        volume->weight > 0.0f ? 255.99989f / volume->weight : 0.0f;
    uint8* dst = Channels(entry);
    for (int32 i = 0; i < 4; ++i)
        dst[i] = static_cast<uint8>(
            static_cast<int32>(volume->ac[i] * scale));
}

// Shared region test of assignindex/addvolume (TERAMATI): the
// node cube [origin, origin + (1<<depth)) must overlap region,
// tested with the original's sign tricks. Returns 1 when the
// node is a leaf fully inside region, 0 to recurse, -1 to skip.
inline int32 RegionTest(const RwRGBA* origin, int32 depth,
                        const box* region) {
    const uint8* o = Channels(origin);
    const uint8* lo = Channels(&region->col0);
    const uint8* hi = Channels(&region->col1);
    int32 d[4]; // origin - col1, all must be < 0
    int32 D[4]; // col0 - origin
    for (int32 i = 0; i < 4; ++i) {
        d[i] = static_cast<int32>(o[i]) - static_cast<int32>(hi[i]);
        D[i] = static_cast<int32>(lo[i]) - static_cast<int32>(o[i]);
    }
    if (((d[1] & d[0]) & d[2] & d[3]) >= 0)
        return -1;
    // width = 1 << depth, shift masked like the original lsl.
    const int32 width =
        static_cast<int32>(1u << (static_cast<uint32>(depth) & 31));
    for (int32 i = 0; i < 4; ++i)
        if (D[i] >= width)
            return -1;
    for (int32 i = 0; i < 4; ++i)
        if (d[i] > -width)
            return 0;
    if (depth != 0)
        return 0;
    for (int32 i = 0; i < 4; ++i)
        if (D[i] > 0)
            return 0;
    return 1;
}

inline RwRGBA SubOrigin(const RwRGBA* origin, int32 i, int32 depth) {
    // Child i offsets: r bit3, g bit2, b bit1, a bit0, each
    // shifted by depth-1 and truncated to uint8 (TERAMATI).
    const uint32 shift = static_cast<uint32>(depth - 1) & 31;
    RwRGBA sub = *origin;
    uint8* s = Channels(&sub);
    for (int32 c = 0; c < 4; ++c)
        s[c] = static_cast<uint8>(
            s[c] + (((i >> (3 - c)) & 1) << shift));
    return sub;
}

} // namespace

// 0x23BBAC
void _rwPalQuantAddImage(rwPalQuant* pq, RwImage* img, float weight) {
    const int32 depth = img->depth;
    if (depth != 4 && depth != 8 && depth != 32)
        return;
    int32 height = img->height;
    if (height == 0)
        return;
    uint8* pixels = img->cpPixels;
    do {
        const int32 width = img->width;
        if (depth == 32) {
            int32 x = width;
            if (x != 0) {
                const RwRGBA* line =
                    reinterpret_cast<const RwRGBA*>(pixels);
                do {
                    AccumulatePixel(pq, line, weight);
                    ++line;
                } while (--x != 0);
            }
        } else {
            // Depth 4 and 8 alike: one byte per pixel indexing
            // the palette (quirk, TERAMATI).
            int32 x = width;
            if (x != 0) {
                const uint8* line = pixels;
                do {
                    AccumulatePixel(pq, &img->palette[*line], weight);
                    ++line;
                } while (--x != 0);
            }
        }
        pixels += img->stride;
    } while (--height != 0);
}

// 0x23C58C
static PALQUANT_NOINLINE int32 CountLeafs(OctNode* root, int32 depth) {
    if (!root)
        return 0;
    if (depth <= 0)
        return 1;
    int32 n = 0;
    for (int32 i = 0; i < 16; ++i)
        n += CountLeafs(root->Branch.dir[i], depth - 1);
    return n;
}

// 0x23C700
static PALQUANT_NOINLINE int32 ExtractNodes(OctNode* root, RwRGBA* palette,
                          int32 nodeIndex, int32 depth) {
    if (!root)
        return nodeIndex;
    if (depth > 0) {
        for (int32 i = 0; i < 16; ++i)
            nodeIndex = ExtractNodes(root->Branch.dir[i], palette,
                                     nodeIndex, depth - 1);
        return nodeIndex;
    }
    StorePaletteEntry(&palette[nodeIndex], &root->Leaf);
    root->Leaf.palIndex = static_cast<uint8>(nodeIndex);
    return nodeIndex + 1;
}

// 0x23D53C
static PALQUANT_NOINLINE void addvolume(OctNode* root, RwRGBA* origin, int32 depth,
                      box* region, LeafNode* volume) {
    if (!root)
        return;
    const int32 test = RegionTest(origin, depth, region);
    if (test < 0)
        return;
    if (test > 0) {
        volume->weight += root->Leaf.weight;
        for (int32 i = 0; i < 4; ++i)
            volume->ac[i] += root->Leaf.ac[i];
        volume->m2 += root->Leaf.m2;
        return;
    }
    for (int32 i = 0; i < 16; ++i) {
        RwRGBA suborigin = SubOrigin(origin, i, depth);
        addvolume(root->Branch.dir[i], &suborigin, depth - 1, region,
                  volume);
    }
}

// 0x23D39C
static PALQUANT_NOINLINE void assignindex(OctNode* root, RwRGBA* origin, int32 depth,
                        box* region, int32 palIndex) {
    if (!root)
        return;
    const int32 test = RegionTest(origin, depth, region);
    if (test < 0)
        return;
    if (test > 0) {
        root->Leaf.palIndex = static_cast<uint8>(palIndex);
        return;
    }
    for (int32 i = 0; i < 16; ++i) {
        RwRGBA suborigin = SubOrigin(origin, i, depth);
        assignindex(root->Branch.dir[i], &suborigin, depth - 1, region,
                    palIndex);
    }
}

// 0x23CF70
static PALQUANT_NOINLINE float nMaximize(OctNode* root, box* cube, int32 dir,
                       int32* cut, LeafNode* whole) {
    *cut = -1;
    float maxsum = 0.0f;
    if (dir < 1 || dir > 4)
        return maxsum;
    const int32 channel = dir - 1; // 1=r, 2=g, 3=b, 4=a
    const int32 lo = Channels(&cube->col0)[channel];
    const int32 hi = Channels(&cube->col1)[channel];
    if (lo >= hi)
        return maxsum;
    float lastval = 0.0f;
    RwRGBA origin = {0, 0, 0, 0};
    for (int32 i = lo; i < hi; ++i) {
        box infcube = *cube;
        Channels(&infcube.col1)[channel] = static_cast<uint8>(i);
        LeafNode left = ZeroVolume();
        addvolume(root, &origin, 5, &infcube, &left);
        float val;
        const float rightWeight = whole->weight - left.weight;
        if (left.weight > 0.0f && rightWeight > 0.0f) {
            float rightAc[4];
            for (int32 c = 0; c < 4; ++c)
                rightAc[c] = whole->ac[c] - left.ac[c];
            val = SumSq(left.ac) / left.weight +
                  SumSq(rightAc) / rightWeight;
            if (val > maxsum) {
                *cut = i;
                maxsum = val;
            } else if (val < lastval) {
                break;
            }
        } else {
            val = lastval;
        }
        lastval = val;
    }
    return maxsum;
}

// 0x23C0D8
int32 _rwPalQuantResolvePalette(RwRGBA* palette, int32 maxcols,
                                rwPalQuant* pq) {
    PalQuantLayout* layout = Layout(pq);
    const int32 uniquecols = CountLeafs(layout->root, 5);
    if (uniquecols > maxcols) {
        RwRGBA origin = {0, 0, 0, 0};
        layout->Mcube[0].col0 = origin;
        layout->Mcube[0].col1 = RwRGBA{32, 32, 32, 32};
        LeafNode whole = ZeroVolume();
        addvolume(layout->root, &origin, 5, &layout->Mcube[0], &whole);
        layout->Mvv[0] = Variance(&whole);

        int32 next = 1;
        while (next < maxcols) {
            // Box with the largest positive variance.
            float maxvar = 0.0f;
            int32 k = -1;
            for (int32 i = 0; i < next; ++i) {
                if (layout->Mvv[i] > maxvar) {
                    maxvar = layout->Mvv[i];
                    k = i;
                }
            }
            if (k < 0)
                break;
            layout->Mcube[next] = layout->Mcube[k];
            whole = ZeroVolume();
            addvolume(layout->root, &origin, 5, &layout->Mcube[k],
                      &whole);
            int32 cut[4];
            float gain[4];
            for (int32 dir = 1; dir <= 4; ++dir)
                gain[dir - 1] = nMaximize(layout->root,
                                          &layout->Mcube[k], dir,
                                          &cut[dir - 1], &whole);
            if (gain[0] <= 0.0f && gain[1] <= 0.0f &&
                gain[2] <= 0.0f && gain[3] <= 0.0f) {
                layout->Mvv[k] = 0.0f;
                continue; // next unchanged (TERAMATI)
            }
            // Argmax with the original's tie-breaking tree.
            int32 channel;
            if (gain[0] >= gain[1]) {
                if (gain[0] >= gain[2])
                    channel = gain[0] >= gain[3] ? 0 : 3;
                else
                    channel = gain[2] >= gain[3] ? 2 : 3;
            } else {
                if (gain[1] < gain[2])
                    channel = gain[2] >= gain[3] ? 2 : 3;
                else
                    channel = gain[1] >= gain[3] ? 1 : 3;
            }
            Channels(&layout->Mcube[next].col0)[channel] =
                static_cast<uint8>(cut[channel]);
            Channels(&layout->Mcube[k].col1)[channel] =
                static_cast<uint8>(cut[channel]);
            whole = ZeroVolume();
            addvolume(layout->root, &origin, 5, &layout->Mcube[k],
                      &whole);
            layout->Mvv[k] = Variance(&whole);
            whole = ZeroVolume();
            addvolume(layout->root, &origin, 5, &layout->Mcube[next],
                      &whole);
            layout->Mvv[next] = Variance(&whole);
            ++next;
        }

        // All maxcols boxes, even if splitting stopped early
        // (quirk, TERAMATI).
        for (int32 i = 0; i < maxcols; ++i) {
            assignindex(layout->root, &origin, 5, &layout->Mcube[i],
                        i);
            whole = ZeroVolume();
            addvolume(layout->root, &origin, 5, &layout->Mcube[i],
                      &whole);
            StorePaletteEntry(&palette[i], &whole);
        }
        return maxcols;
    }
    const int32 extracted =
        ExtractNodes(layout->root, palette, 0, 5);
    if (extracted < maxcols)
        std::memset(&palette[extracted], 0,
                    static_cast<uint64>(maxcols - extracted) *
                        sizeof(RwRGBA));
    return uniquecols;
}

// 0x23C920
void _rwPalQuantMatchImage(uint8* dstpixels, int32 dststride,
                           int32 dstdepth, int32 dstPacked,
                           rwPalQuant* pq, RwImage* img) {
    const bool packed = dstdepth == 4 && dstPacked != 0;
    if (img->depth != 4 && img->depth != 8 && img->depth != 32)
        return;
    int32 height = img->height;
    if (height == 0)
        return;
    const uint8* pixels = img->cpPixels;
    do {
        const int32 width = img->width;
        int32 x = width;
        if (x != 0) {
            int32 index = 0;
            do {
                const RwRGBA* color;
                if (img->depth == 32)
                    color = reinterpret_cast<const RwRGBA*>(pixels) +
                            index;
                else
                    color = &img->palette[pixels[index]];
                const int32 palIndex = GetIndex(
                    Layout(pq)->root, GetOctAdr(color), 5);
                if (packed) {
                    uint8* dst = dstpixels + index / 2;
                    if ((index & 1) == 0)
                        *dst = static_cast<uint8>(
                            (*dst & 0xF0) | (palIndex & 0xF));
                    else
                        *dst = static_cast<uint8>(
                            (*dst & 0x0F) | ((palIndex & 0xF) << 4));
                } else {
                    dstpixels[index] = static_cast<uint8>(palIndex);
                }
                ++index;
            } while (--x != 0);
        }
        pixels += img->stride;
        dstpixels += dststride;
    } while (--height != 0);
}

// 0x23CCA4
RwBool _rwPalQuantInit(rwPalQuant* pq) {
    for (uint64 i = 0; i < 32; ++i)
        ColShift[i] = ((i << 16) & 0x10000) | ((i << 11) & 0x1000) |
                      ((i << 6) & 0x100) | ((i << 1) & 0x10) |
                      ((i >> 4) & 1);
    PalQuantLayout* layout = Layout(pq);
    layout->Mcube = static_cast<box*>(
        EngineFn<CallocFn>(0x260)(sizeof(box), 256));
    layout->Mvv = static_cast<float*>(
        EngineFn<CallocFn>(0x260)(sizeof(float), 256));
    layout->cubefreelist = RwFreeListCreate(sizeof(OctNode), 64, 4);
    layout->root = CreateCube(layout->cubefreelist);
    return 1;
}

// 0x23CE14
static PALQUANT_NOINLINE void DeleteOctTree(rwPalQuant* pq, OctNode* root, int32 depth) {
    if (!root)
        return;
    if (depth > 0)
        for (int32 i = 0; i < 16; ++i)
            DeleteOctTree(pq, root->Branch.dir[i], depth - 1);
    EngineFn<FreeListFreeFn>(0x270)(Layout(pq)->cubefreelist, root);
}

// 0x23CDBC
void _rwPalQuantTerm(rwPalQuant* pq) {
    PalQuantLayout* layout = Layout(pq);
    DeleteOctTree(pq, layout->root, 5);
    RwFreeList* cubefreelist = layout->cubefreelist;
    layout->root = nullptr;
    RwFreeListDestroy(cubefreelist);
    EngineFn<FreeFn>(0x250)(layout->Mvv);
    EngineFn<FreeFn>(0x250)(layout->Mcube);
}
