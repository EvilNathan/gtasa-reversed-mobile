#pragma once

#include "../../core/Types.h"

// RQVertexBuffer — original RWMBR/SDK/rq/RQBuffer.h:63
// (DWARF), size 0x08 (vptr only, no data members), one
// virtual: the protected destructor. All 7 ledger
// RQVertexBuffer symbols (0x260420..0x268328) are
// reimplemented in RQVertexBuffer.cpp from the arm64
// disassembly of the locked target (SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device (verified
// only by Farhan after a real-device test).
// Claims are TERAMATI (DWARF/disassembly of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI.
//
// The destructor (RQBuffer.h:68) and GetCurrent (:88) were
// inline in the original header (only the weak D2 at
// 0x2610B0, a bare ret, and no base vtable). The destructor
// is defined out-of-line here so the D2 symbol is emitted;
// that makes it the key function, so this TU also emits the
// base vtable and D0/D1 the original does not have
// (deviation, noted; the ES2VertexBuffer vtable shape is
// unchanged). GetCurrent's body is INFERENSI (returns
// curBuffer; no other state exists to return).
//
// CONFLICTS / DEDUPE for the coordinator:
// - ArrayState.h forward-declares RQVertexBuffer; this full
//   definition is compatible with that. ArrayState.cpp
//   reaches Set/Set(CPU) through local asm-labelled
//   declarations; it can include this header instead.
// - ES2VertexBuffer (RQES2Buffer.cpp:30, size 0x10) is
//   declared here minimally because Create constructs it and
//   SetSafe uses its CPU-buffer statics; only its inline
//   ctor (:42, TERAMATI in Create: size = bufferId = 0) is
//   defined. Its implicit destructor and SetData (:46, no
//   symbol in the target) stay undeclared/external. When
//   ES2VertexBuffer itself is reversed, move it to its own
//   TU. RQVertexState is NOT defined here (only reached via
//   asm-labelled externals in the .cpp) so its own reversal
//   will not collide.
// - bufferChanged (RQBuffer.cpp:10, bool, 0x852498) is
//   external here; whichever RQBuffer TU the coordinator
//   keeps should define it once (RQIndexBuffer likely also
//   writes it: BELUM TERBUKTI here).

class RQVertexBuffer {
protected:
    static RQVertexBuffer* curBuffer; // 0x89A240, :66

    // :68, inline in the original (weak D2 0x2610B0 = ret);
    // defined out-of-line here, see header note.
    virtual ~RQVertexBuffer();

public:
    // No ctor is declared in the DWARF: the implicit public
    // default ctor is the original's too.

    void Update(const void* data, uint32 size); // :76, 0x267D5C
    static RQVertexBuffer* Create(const void* data,
                                  uint32 size); // :83, 0x260420
    // :88, inline in the original (INFERENSI body).
    static RQVertexBuffer* GetCurrent() { return curBuffer; }
    static void Set(RQVertexBuffer* buffer); // :95, 0x267EC8
    static void Set(const void* data, uint32 size,
                    void (*callback)()); // :102, 0x2680F4
    static void SetSafe();               // :107, 0x260534
    static void Delete(RQVertexBuffer* buffer); // :112, 0x268328
};
VALIDATE_SIZE(RQVertexBuffer, 0x08);

// Minimal ES2VertexBuffer (see CONFLICTS above). Members and
// statics TERAMATI (DWARF RQES2Buffer.cpp:30..40); the GL
// meaning of bufferId is INFERENSI from the command handlers
// (glGenBuffers/glBindBuffer at +0x0C, size stored at +0x08
// by rqVertexBufferUpdate).
class ES2VertexBuffer : public RQVertexBuffer {
public:
    uint32 size;     // 0x08
    uint32 bufferId; // 0x0C, GLuint

    static const void* curCPUBuffer;  // 0x896068
    static uint32 curCPUSize;         // 0x896070
    static void* safeCPUBuffer;       // 0x896078
    static uint32 safeCPUSize;        // 0x896080

    // Inline in the original (:42).
    ES2VertexBuffer() : size(0), bufferId(0) {}
};
VALIDATE_SIZE(ES2VertexBuffer, 0x10);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(ES2VertexBuffer, size, 0x08);
VALIDATE_OFFSET(ES2VertexBuffer, bufferId, 0x0C);
#pragma GCC diagnostic pop
