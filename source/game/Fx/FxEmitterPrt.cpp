#include "FxEmitterPrt.h"

#include "FxMemoryPool.h" // FxMemoryPool_c::GetMem (canonical)

// FxManager_c is owned by Fx/FxManager.h, which cannot be
// included here (duplicate FxEmitterPrt_c, see FxEmitterPrt.h);
// only the pool member at g_fxMan+0x100 is touched, exactly as
// the original does (TERAMATI, 0x4370C0: GOT load of g_fxMan,
// add #0x100).
extern uint8 g_fxMan[] asm("g_fxMan"); // 0xA06380

// 0x4370C0
void* FxEmitterPrt_c::operator new[](unsigned long size) {
    // Tail-call g_fxMan.m_fxMemPool.GetMem((int32)size, 4):
    // align hard-coded to 4, size truncated to int32, result
    // returned unchecked (TERAMATI).
    return reinterpret_cast<FxMemoryPool_c*>(g_fxMan + 0x100)
        ->GetMem(static_cast<int32>(size), 4);
}
