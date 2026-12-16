// FxMemoryPool_c — Effects/fxMem.cpp, 0x43E928..0x43E9C8.
// Reversed from the locked arm64 target; NOT verified on device.
// Externals: CMemoryMgr::Malloc (0x6F7A68) / ::Free (0x6F7A64),
// memset — all TERAMATI via PLT/GOT relocations.
#include "FxMemoryPool.h"

#include <cstring>

#include "../Core/MemoryMgr.h"

FxMemoryPool_c::FxMemoryPool_c() {}

FxMemoryPool_c::~FxMemoryPool_c() {}

uint8 FxMemoryPool_c::Init() {
    // One 64-bit store in the original: m_size = 0x80000 and
    // m_currByte = 0, before allocating.
    m_size = 0x80000;
    m_currByte = 0;
    m_pMem = static_cast<uint8*>(CMemoryMgr::Malloc(m_size));
    if (!m_pMem)
        return 0;
    std::memset(m_pMem, 0, m_size);
    return 1;
}

void FxMemoryPool_c::Exit() {
    if (m_pMem)
        CMemoryMgr::Free(m_pMem);
    // m_pMem deliberately not cleared (original quirk).
}

void FxMemoryPool_c::Reset() {
    m_currByte = 0;
}

uint8* FxMemoryPool_c::GetMem(int32 size, int32 align) {
    // Unsigned throughout, matching the original udiv/msub/add
    // on w registers (wrapping, no bounds check vs m_size).
    uint32 curr = m_currByte;
    const uint32 a = static_cast<uint32>(align);
    // arm64 udiv by zero yields 0, so the remainder is curr
    // itself when align == 0; spelled out to avoid UB.
    const uint32 rem = a ? curr % a : curr;
    if (rem >= 1)
        curr += a - rem;
    m_currByte = curr + static_cast<uint32>(size);
    return m_pMem + curr;
}

void FxMemoryPool_c::Optimise() {}
