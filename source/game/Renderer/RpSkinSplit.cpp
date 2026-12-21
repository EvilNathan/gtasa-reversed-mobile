// RpSkinSplit.cpp — see RpSkinSplit.h. Bodies from the arm64
// disassembly of RWMBR/SDK/plugin/skin2/bsplit.cpp in the
// locked target (0x25B790..0x25BACC). Status: reversed,
// NOT verified.

#include "RpSkinSplit.h"

#include <cstring>

// --- externals (not yet reversed; exact original mangling) ---
extern "C" void* RwEngineInstance; // 0x89A358
uint32 RwStreamRead(RwStream* stream, void* buffer, uint32 length);
RwStream* RwStreamWrite(RwStream* stream, const void* buffer,
                        uint32 length);
RwStream* RwStreamReadInt32(RwStream* stream, int32* ints,
                            uint32 numBytes);
RwStream* RwStreamWriteInt32(RwStream* stream, const int32* ints,
                             uint32 numBytes);

// Engine function pointers (TERAMATI offsets, INFERENSI names,
// same convention as RpSkin.cpp): +0x248 malloc, +0x250 free.
template <typename Fn>
static Fn EngineFn(int32 offset) {
    return *reinterpret_cast<Fn*>(
        static_cast<char*>(RwEngineInstance) + offset);
}
using MallocFn = void* (*)(uint32 size);
using FreeFn = void (*)(void* mem);

extern "C" uint8* _rpSkinGetMeshBoneRemapIndices(RpSkin* skin) {
    return skin->skinSplitData.matrixRemapIndices;
}

extern "C" uint8* _rpSkinGetMeshBoneRLECount(RpSkin* skin) {
    return skin->skinSplitData.meshRLECount;
}

extern "C" uint8* _rpSkinGetMeshBoneRLE(RpSkin* skin) {
    return skin->skinSplitData.meshRLE;
}

extern "C" RwBool _rpSkinSplitDataDestroy(RpSkin* skin) {
    if (skin->skinSplitData.matrixRemapIndices)
        EngineFn<FreeFn>(0x250)(
            skin->skinSplitData.matrixRemapIndices);
    // Quirk (TERAMATI 0x25B8A8): the original zeroes
    // boneLimit/numMeshes/numRLE and the three pointers
    // but never writes pad0C (skin+0x44); a whole-struct
    // assignment zeroed it and diverged from the original
    // whenever the pad held a seeded/residue value
    // (batch48 skin_28/39 aux @71 orig=3f rev=00, the
    // fixture float pattern 0.5f at +0x44).
    skin->skinSplitData.boneLimit = 0;
    skin->skinSplitData.numMeshes = 0;
    skin->skinSplitData.numRLE = 0;
    skin->skinSplitData.matrixRemapIndices = nullptr;
    skin->skinSplitData.meshRLECount = nullptr;
    skin->skinSplitData.meshRLE = nullptr;
    return 1;
}

extern "C" RpSkin* _rpSkinSplitDataCreate(RpSkin* skin,
                                          uint32 boneLimit,
                                          uint32 numBones,
                                          uint32 numMeshes,
                                          uint32 numRLE) {
    _rpSkinSplitDataDestroy(skin); // inlined in the original
    const uint32 size = numBones + 2 * numMeshes + 2 * numRLE;
    uint8* data =
        static_cast<uint8*>(EngineFn<MallocFn>(0x248)(size));
    skin->skinSplitData.matrixRemapIndices = data;
    if (!data)
        return nullptr;
    std::memset(data, 0, size);
    skin->skinSplitData.boneLimit = boneLimit;
    skin->skinSplitData.numMeshes = numMeshes;
    skin->skinSplitData.numRLE = numRLE;
    skin->skinSplitData.meshRLECount = data + numBones;
    skin->skinSplitData.meshRLE =
        skin->skinSplitData.meshRLECount + 2 * numMeshes;
    return skin;
}

RwStream* _rpSkinSplitDataStreamWrite(RwStream* stream,
                                      const RpSkin* skin) {
    const SkinSplitData& split = skin->skinSplitData;
    if (!RwStreamWriteInt32(
            stream,
            reinterpret_cast<const int32*>(&split.boneLimit), 4))
        return nullptr;
    if (!RwStreamWriteInt32(
            stream,
            reinterpret_cast<const int32*>(&split.numMeshes), 4))
        return nullptr;
    if (!RwStreamWriteInt32(
            stream, reinterpret_cast<const int32*>(&split.numRLE),
            4))
        return nullptr;
    if (split.numMeshes == 0)
        return stream;
    const uint32 size = skin->boneData.numBones +
                        2 * (split.numMeshes + split.numRLE);
    if (!RwStreamWrite(stream, split.matrixRemapIndices, size))
        return nullptr;
    return stream;
}

RwStream* _rpSkinSplitDataStreamRead(RwStream* stream,
                                     RpSkin* skin) {
    int32 boneLimit, numMeshes, numRLE;
    if (!RwStreamReadInt32(stream, &boneLimit, 4))
        return nullptr;
    if (!RwStreamReadInt32(stream, &numMeshes, 4))
        return nullptr;
    if (!RwStreamReadInt32(stream, &numRLE, 4))
        return nullptr;
    if (numMeshes < 1)
        return stream;
    // _rpSkinSplitDataCreate is inlined here in the original
    // (DWARF call line 239); calling it is equivalent.
    if (!_rpSkinSplitDataCreate(skin, boneLimit,
                                skin->boneData.numBones, numMeshes,
                                numRLE))
        return nullptr;
    const uint32 size = skin->boneData.numBones +
                        2 * (static_cast<uint32>(numRLE) +
                             static_cast<uint32>(numMeshes));
    if (RwStreamRead(stream,
                     skin->skinSplitData.matrixRemapIndices,
                     size) == 0) {
        // Quirk (TERAMATI 0x25BA6C): frees &skinSplitData
        // itself, not the allocation.
        EngineFn<FreeFn>(0x250)(&skin->skinSplitData);
        return nullptr;
    }
    return stream;
}

int32 _rpSkinSplitDataStreamGetSize(const RpSkin* skin) {
    const SkinSplitData& split = skin->skinSplitData;
    if (split.numMeshes == 0)
        return 12;
    return static_cast<int32>(12 + skin->boneData.numBones +
                              2 * (split.numMeshes + split.numRLE));
}
