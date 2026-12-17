#include "MiscFree4.h"

#include <cstring>
#include <new>

// MiscFree4 — reimplemented from the arm64 disassembly of
// the locked target build (SHA-256 12527bfd...c6af11):
// OSWOpenFile 0x4D29D0, TestModelIndices 0x4D9530,
// CheckReferences 0x4F3EC0, GetTextureCorners 0x5284CC,
// CPool<COctTree, COctTree>::~CPool 0x54790C,
// ForceVehiclePipeOnAtomicCB 0x5511BC. Status: reversed,
// NOT verified on device. Claims are TERAMATI unless
// marked INFERENSI / BELUM TERBUKTI; quirks are kept as-is
// (see the header).

// External platform layer, already reversed elsewhere;
// mangled name/address TERAMATI from the locked binary.
OSFileError OS_FileOpen(OSFileDataArea area, void** file,
                        const char* name,
                        OSFileAccessType access); // @ 0x31B7CC

// 0x4D29D0. ':' anywhere in the name skips the directory
// prefix; otherwise ms_dirName is prepended with unbounded
// strcpy/strcat into the 512-byte stack buffer.
OSFileError OSWOpenFile(OSFileDataArea area, void** file,
                        const char* name,
                        OSFileAccessType access) {
    if (std::strchr(name, ':'))
        return OS_FileOpen(area, file, name, access);
    char fullName[512];
    std::strcpy(fullName, CFileMgr::ms_dirName);
    std::strcat(fullName, name);
    return OS_FileOpen(area, file, fullName, access);
}

// 0x4D9530. Bare ret in the original.
void TestModelIndices() {}

// 0x4F3EC0. Walks the reference list to its null tail,
// reading nothing but pNext. The volatile loop variable
// only stops the host compiler eliding the walk (and with
// it the original's fault-on-dangling-node /
// hang-on-cycle behaviour); the loads themselves are the
// original's plain loads.
void CheckReferences(CEntity* entity) {
    for (CReference* volatile ref = entity->pReferences; ref;
         ref = ref->pNext) {
    }
}

// 0x5284CC. Raw 500-unit tile corners, y flipped about 11,
// int32 wrap kept via unsigned arithmetic, then converted
// to float exactly as the original's scvtf.
void GetTextureCorners(int32 x, int32 y, CVector2D* corners) {
    const auto wrap = [](uint32 v) {
        return static_cast<float>(static_cast<int32>(v));
    };
    const uint32 xTile = static_cast<uint32>(x) * 500u;
    const uint32 yTile =
        (11u - static_cast<uint32>(y)) * 500u;
    const float xMin = wrap(xTile - 3000u);
    const float xMax = wrap(xTile - 2500u);
    const float yMin = wrap(yTile - 3000u);
    const float yMax = wrap(yTile - 2500u);
    corners[0].x = xMin;
    corners[0].y = yMin;
    corners[1].x = xMax;
    corners[1].y = yMin;
    corners[2].x = xMax;
    corners[2].y = yMax;
    corners[3].x = xMin;
    corners[3].y = yMax;
}

// CPool<COctTree, COctTree>::~CPool(), 0x54790C, weak D2
// only in the binary (no D1). Explicit instantiation of
// the pool, as in StoreTemplate.cpp: it emits no code
// today because the canonical Pools.h CPool declares no
// destructor (DWARF has ~CPool declared at Pool.h:50, but
// adding it there is outside this worker's files, and
// explicit instantiation/specialisation of the implicit
// destructor is ill-formed — probed), so the D2 symbol is
// defined through a weak asm-label function with exactly
// the ledger mangling. If Pools.h ever gains the declared
// destructor plus this instantiation, delete the asm-label
// definition to avoid duplication (weak/weak would still
// link, picking either copy).
template class CPool<COctTree, COctTree>;

extern "C" __attribute__((weak)) void
CPoolCOctTreeD2(COctTreePool* pool)
    asm("_ZN5CPoolI8COctTreeS0_ED2Ev");
extern "C" __attribute__((weak)) void
CPoolCOctTreeD2(COctTreePool* pool) {
    if (pool->m_nSize < 1)
        return; // nothing freed or nulled (quirk)
    if (pool->m_bOwnsArrays) {
        if (pool->m_aStorage)
            ::operator delete[](pool->m_aStorage);
        if (pool->m_aFlags)
            ::operator delete[](pool->m_aFlags);
    }
    pool->m_aStorage = nullptr;
    pool->m_aFlags = nullptr;
    pool->m_nSize = 0;
    pool->m_nFreeIndex = 0;
}

// 0x5511BC, file-static in the original; the asm label
// keeps the _ZL mangling with global binding (repo
// convention) so the host test can extern it. `data` is
// never read; `atomic` is returned whatever the callee
// does, with no null check here.
RpAtomic* ForceVehiclePipeOnAtomicCB(RpAtomic* atomic,
                                     void* data)
    asm("_ZL26ForceVehiclePipeOnAtomicCBP8RpAtomicPv");
RpAtomic* ForceVehiclePipeOnAtomicCB(RpAtomic* atomic, void*) {
    CCarFXRenderer::CustomCarPipeAtomicSetup(atomic);
    return atomic;
}
