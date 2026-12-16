#include "TaskAllocatorPlayerCommandRetreat.h"

// See header. This TU is the key-function TU (AllocateTasks
// is the first non-inline virtual), so it emits the vtable
// plus the weak inline D0/GetType, matching the locked
// build's symbol set. The only externals are the inherited
// CTaskAllocator bodies (D2/ProcessGroup/IsFinished/Abort)
// and the pool operator delete the D0 inlines in the
// original; all are already reversed in TaskAllocator.cpp,
// so nothing is stubbed or redeclared here. The generated
// D0 therefore calls the (empty) base dtors and tail-calls
// the pool operator delete instead of inlining it — same
// observable effect (INFERENSI from the reversed base
// bodies), different codegen from the locked build.

// 0x669A74 — a single `ret` in the locked build: `this` and
// intel are both ignored (nullptr intel included, quirk
// TERAMATI) and no task is ever allocated.
void CTaskAllocatorPlayerCommandRetreat::AllocateTasks(
    CPedGroupIntelligence* /*intel*/) {}
