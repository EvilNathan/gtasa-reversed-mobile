#include "RwTexDbTemplate.h"

// Bodies from the arm64 disassembly (see the header for the
// DWARF lines, quirks and the staticOffsets deviation).
// Reversed, NOT verified on device.

// 0x263144 (52 B, weak D2 only; batexdb.h:101, emitted in
// the RQES2Shader.cpp CU). The canonical TDBArray dtor is
// Dealloc(): numEntries = 0, free(dataPtr) + null it when
// non-null, numAlloced = 0; elements are not destructed.
// Explicit instantiation of just the destructor, matching
// the single ledger symbol for this instantiation.
template TDBArray<RQCompiledShader>::~TDBArray();

// batexdb_runtime.cpp:811. Never assigned in the original
// (folded to null there); extern here, see the header.
TDBArray<uint32>* staticOffsets = nullptr;

// 0x286338 (40 B, batexdb_runtime.cpp:812-813). Unsigned
// comparison, never returns 0 (equal -> 1): quirk kept.
// Indices and staticOffsets are unchecked, as shipped.
int32 textureCompare(const void* a, const void* b) {
    return (*staticOffsets)[*(const uint32*)a] >=
                   (*staticOffsets)[*(const uint32*)b]
               ? 1
               : -1;
}
