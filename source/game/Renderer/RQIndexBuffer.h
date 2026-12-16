#pragma once

#include "../../core/Types.h"
#include "RenderQueue.h"

// RQIndexBuffer — original RWMBR/SDK/rq/RQBuffer.h:116
// (DWARF), size 0x10, vtable 1 slot (~RQIndexBuffer; the
// original has no RQIndexBuffer vtable/typeinfo symbol,
// only ES2IndexBuffer's). All 7 ledger RQIndexBuffer
// symbols (0x260740..0x26897C) are reimplemented in
// RQIndexBuffer.cpp from the arm64 disassembly of the
// locked target (SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device (verified
// only by Farhan after a real-device test).
// Claims are TERAMATI (DWARF/disassembly of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI.
//
// The ctor (RQBuffer.h:124) and GetCurrent (:145) have no
// ledger symbols: inline in the original. The ctor body is
// TERAMATI inlined in Create (format store at +0x08);
// GetCurrent returning curBuffer is INFERENSI.
//
// CONFLICTS / DEDUPE for the coordinator:
// - ArrayState.h forward-declares RQIndexBuffer and reaches
//   Set/SetCPU through asm-labelled free functions; both
//   are compatible with this definition, migrate when
//   convenient.
// - ES2IndexBuffer (RQES2Buffer.cpp:154, size 0x18) is
//   declared here minimally because Create constructs it
//   and SetSafe touches its statics. Its ctor (:166) is
//   inline (TERAMATI in Create); its dtor is implicit in
//   the original (DWARF artificial; D0 0x2610BC is a bare
//   operator delete branch, vtable slot 0 points at the
//   base D2). Here the implicit dtor makes the compiler
//   emit a weak ES2IndexBuffer vtable/D1/D0 instead
//   (deviation, noted). Its statics stay external; when
//   ES2IndexBuffer is reversed as its own class, move it
//   (and the statics' definitions) to its own TU.
// - RQVertexState is only forward-declared; its curState
//   static and Apply (0x267FD8, unreversed) are reached
//   through asm-labelled externs in the .cpp.

// RQEnums.h:94, values TERAMATI (DWARF enumerators).
enum RQIndexBufferFormat : int32 {
    IBF_16bit = 0,
    IBF_8bit = 1,
};

class RQIndexBuffer {
protected:
    RQIndexBufferFormat format; // 0x08 (pad 0x0C..0x0F)

    static RQIndexBuffer* curBuffer; // 0x89A250

    // Inline in the original (RQBuffer.h:124).
    RQIndexBuffer(RQIndexBufferFormat format_)
        : format(format_) {}
    virtual ~RQIndexBuffer(); // 0x2610B8 (empty)

public:

    // 0x2684C0. Selects this buffer first, then enqueues
    // command 7 with the size rounded up to 4 and that many
    // bytes copied from data (up to 3 pad bytes past size
    // are read: quirk kept).
    void Update(const void* data, uint32 size); // :133

    // 0x260740. Allocates an ES2IndexBuffer, makes it
    // curBuffer, enqueues command 6, then Update()s it
    // unconditionally (even for size 0 / null data).
    static RQIndexBuffer* Create(RQIndexBufferFormat format,
                                 const void* data,
                                 uint32 size); // :140
    // Inline in the original (:145); body INFERENSI.
    static RQIndexBuffer* GetCurrent() { return curBuffer; }
    // 0x268644. Un-applies any current RQVertexState first
    // (even when buffer is already current: quirk kept),
    // then, if changed, records curBuffer and enqueues
    // command 5. A null buffer is passed through as-is.
    static void Set(RQIndexBuffer* buffer); // :152
    // 0x268748. CPU-side indices: un-applies the vertex
    // state, deselects any current buffer (command 5 with
    // null), then enqueues command 8 carrying the size
    // rounded up to 4 but only `size` bytes of data.
    static void Set(const void* data, uint32 size); // :157
    // 0x260860. Static (DWARF: no this; defined in
    // RQES2Buffer.cpp). Copies ES2IndexBuffer::curCPUBuffer
    // into the safe buffer (grown to ~4/3 when too small)
    // and points curCPUBuffer at it.
    static void SetSafe(); // :162
    // 0x26897C. If buffer is current (including both null:
    // quirk kept) deselects it first (command 5, null);
    // always enqueues command 9. No direct delete: the
    // queue handler owns destruction (INFERENSI).
    static void Delete(RQIndexBuffer* buffer); // :167

    // Layout pin (format is protected, so the offsetof
    // check lives in this complete-class context; never
    // called, emits nothing).
    static void ValidateLayout() {
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
    VALIDATE_OFFSET(RQIndexBuffer, format, 0x08);
#pragma GCC diagnostic pop
    }
};

VALIDATE_SIZE(RQIndexBuffer, 0x10);

// Minimal ES2IndexBuffer (see CONFLICTS above).
class ES2IndexBuffer : public RQIndexBuffer {
public:
    uint32 size;     // 0x0C
    uint32 bufferId; // 0x10 (GLuint; pad 0x14..0x17)

    // External statics (RQES2Buffer.cpp:160..164).
    static const void* curCPUBuffer; // 0x896088
    static uint32 curCPUSize;        // 0x896090
    static void* safeCPUBuffer;      // 0x896098
    static uint32 safeCPUSize;       // 0x8960A0

    // Inline in the original (RQES2Buffer.cpp:166); the
    // size/bufferId zeroing is one 8-byte store at +0x0C
    // in Create (TERAMATI).
    ES2IndexBuffer(RQIndexBufferFormat format_)
        : RQIndexBuffer(format_), size(0), bufferId(0) {}
};

VALIDATE_SIZE(ES2IndexBuffer, 0x18);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(ES2IndexBuffer, size, 0x0C);
VALIDATE_OFFSET(ES2IndexBuffer, bufferId, 0x10);
#pragma GCC diagnostic pop
