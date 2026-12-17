#include "PedFree.h"

#include <cstddef>
#include <cstdint>

#include "../Animation/AnimManager.h" // CAnimManager, CAnimBlock,
                                      // CAnimBlendAssociation
#include "../Core/Pools.h"            // CPools::ms_pPedPool, CPedPool

// Bodies from the arm64 disassembly of the locked target
// (0x59B0A0, 0x59DE5C, 0x59E3D8, 0x59E460). Reversed, NOT
// verified. Quirks kept and marked in the header.
//
// Externals whose headers cannot coexist with Ped.h
// (Renderer/VisibilityPlugins.h redefines RtQuat via
// RpAnimBlend.h; Animation/AnimBlendUpdate.h likewise), so
// they are declared here with their exact symbols instead of
// included — the standard pattern in this repo.
int32 ext_GetAtomicId(RwObject* atomic)
    asm("_ZN18CVisibilityPlugins11GetAtomicIdEP8RpAtomic"); // 0x6F9D68
bool IsEntityPointerValid(CEntity* entity);   // 0x4CE0E4, unmapped
CPed* FindPlayerPed(int32 player);            // 0x4EFAE0, unmapped
CAnimBlendAssociation* RpAnimBlendClumpGetFirstAssociation(
    RpClump* clump);                          // 0x46623C
CAnimBlendAssociation* RpAnimBlendGetNextAssociation(
    CAnimBlendAssociation* association);      // 0x46ADAC

namespace {

// RwObject head (DWARF layout via Peds/ClothesBuilder.h, size
// 0x10 there); only flags +0x02 is touched here.
struct RwObjectHead {
    uint8 type;         // 0x00
    uint8 subType;      // 0x01
    uint8 flags;        // 0x02
    uint8 privateFlags; // 0x03
};
VALIDATE_OFFSET(RwObjectHead, flags, 0x2);

constexpr int32 kPedStride = 0x9C8; // sizeof(CCopPed), pool stride

// CPool<CPed, CCopPed>::IsValidPtr (Templates/pool.h), inlined
// by the original. File-local readable form of the modular-
// inverse index arithmetic (same treatment as
// Core/PoolsTemplate.cpp): only a pointer within the first
// 8 bytes of a slot derives an in-range index; only a pointer
// ~2^32 slots away could wrap the original's 32-bit index
// back into range, which this form rejects instead (BELUM
// TERBUKTI that any caller can produce such a pointer). The
// canonical CPool in Pools.h has no IsValidPtr member, so it
// is not redefined/extended from here.
bool IsValidPedPtr(const CPed* ped) {
    const CPedPool* pool = CPools::ms_pPedPool;
    const auto diff = reinterpret_cast<const uint8*>(ped) -
                      reinterpret_cast<const uint8*>(pool->m_aStorage);
    if (diff < 0)
        return false;
    const int32 index = static_cast<int32>(diff / kPedStride);
    if (index >= pool->m_nSize)
        return false;
    if (diff % kPedStride >= 8)
        return false;
    return static_cast<int8>(pool->m_aFlags[index]) >= 0;
}

} // namespace

RwObject* SetAtomicVisibilityCB(RwObject* object, void* data) {
    // 32-bit compare; flags byte overwritten with 0x04 or 0x00
    // (other bits cleared — TERAMATI quirk).
    const bool match =
        static_cast<uint32>(ext_GetAtomicId(object)) ==
        static_cast<uint32>(reinterpret_cast<uintptr_t>(data));
    reinterpret_cast<RwObjectHead*>(object)->flags =
        match ? 0x04 : 0x00;
    return object;
}

bool IsPedPointerValid(CPed* ped) {
    if (!IsValidPedPtr(ped))
        return false;
    if (ped->m_nPedFlags.bInVehicle && ped->m_pMyVehicle)
        return IsEntityPointerValid(
            reinterpret_cast<CEntity*>(ped->m_pMyVehicle));
    if (ped->m_listEntryInfo.m_pHead)
        return true;
    return FindPlayerPed(-1) == ped;
}

void RemoveAnimsFromAnimationBlock(RpClump* clump,
                                   const char* blockName) {
    // Fetched before the first association, never null-checked
    // (TERAMATI order/quirk).
    CAnimBlock* block = CAnimManager::GetAnimationBlock(blockName);
    for (CAnimBlendAssociation* assoc =
             RpAnimBlendClumpGetFirstAssociation(clump);
         assoc; assoc = RpAnimBlendGetNextAssociation(assoc)) {
        // Original index arithmetic verbatim: (diff >> 3) *
        // 0xCCCCCCCD, low 32 bits — equals the element index
        // only within the first 8 bytes of the 0x28 element.
        const uintptr_t diff =
            reinterpret_cast<uintptr_t>(assoc->m_pAnimBlendHierarchy) -
            reinterpret_cast<uintptr_t>(CAnimManager::ms_aAnimations);
        const int32 index = static_cast<int32>(
            static_cast<uint32>(diff >> 3) * 0xCCCCCCCDu);
        const int32 end = static_cast<int32>(
            static_cast<uint32>(block->m_animIndex) +
            static_cast<uint32>(block->m_numAnims));
        if (index >= block->m_animIndex && index < end)
            assoc->m_fBlendDelta = -1000.0f;
    }
}

void PlayRandomAnimationsFromAnimBlock(CPed*, AssocGroupId, uint32,
                                       int32) {
    // Single ret in the original: empty (TERAMATI).
}
