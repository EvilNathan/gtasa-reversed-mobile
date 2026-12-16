#pragma once

#include "../../core/Types.h"
#include "RenderQueue.h" // RQCommand, RenderQueue, renderQueue

// RQVertexState — original RWMBR/SDK/rq/RQBuffer.h:170
// (DWARF), size 0x08 (vptr only, no data members), one
// virtual: the protected destructor. All 4 ledger
// RQVertexState symbols (0x260A6C..0x268C64) are
// reimplemented in RQVertexState.cpp from the arm64
// disassembly of the locked target (SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device (verified
// only by Farhan after a real-device test).
// Claims are TERAMATI (DWARF/disassembly of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI.
//
// The destructor (RQBuffer.h:172) was inline in the
// original header (only the weak D2 at 0x2610C4, a bare
// ret, and no base vtable/typeinfo). It is defined
// out-of-line here so the D2 symbol is emitted; that makes
// it the key function, so this TU also emits the base
// vtable and D0/D1 the original does not have (deviation,
// noted; the ES2VertexState vtable shape is unchanged:
// slot 0 = base D2, slot 1 = ES2 D0, TERAMATI).
// No ctor is declared in the DWARF: the implicit public
// default ctor is the original's too.
//
// CONFLICTS / DEDUPE for the coordinator:
// - ArrayState.h forward-declares RQVertexState (compatible
//   with this definition) and defines RQVertexBuffer-
//   Description / RQVertexAttributeDescription minimally;
//   they are only forward-declared here so the two headers
//   can coexist. When the description types move to a
//   canonical RQBuffer header, include it here instead.
// - RQVertexBuffer.cpp / RQIndexBuffer.cpp reach curState
//   and Apply through asm-labelled externals (compatible);
//   they can include this header instead. ArrayState.cpp
//   does the same for Delete.
// - ES2VertexState (RQES2Buffer.cpp:278, size 0x10) is
//   declared here minimally because Create constructs it;
//   only its inline ctor (:283, TERAMATI in Create:
//   vaoId = 0) is defined. Its implicit destructor matches
//   the original (DWARF artificial; D0 0x2610C0 is a bare
//   operator delete branch). Here the implicit dtor makes
//   the compiler emit a weak ES2VertexState vtable/D1/D0
//   (the original has the vtable and D0 but no D1:
//   deviation, noted). When ES2VertexState is reversed as
//   its own class, move it to its own TU.
// - cachedDescription (RQBuffer.cpp:178, 0x89A258) and the
//   RQVertexBuffer::curBuffer / RQIndexBuffer::curBuffer
//   statics that Apply invalidates stay external here
//   (asm-labelled in the .cpp, since both curBuffers are
//   protected). Whichever TU reverses RQSetDescription
//   (0x268B18) should define cachedDescription once.

class RQVertexBuffer;
class RQIndexBuffer;
struct RQVertexBufferDescription;

class RQVertexState {
protected:
    // :172, inline in the original (weak D2 0x2610C4 =
    // ret); defined out-of-line here, see header note.
    virtual ~RQVertexState();

public:
    static RQVertexState* curState; // 0x89A248, :175

    // :180, 0x260A6C. Allocates an ES2VertexState and
    // enqueues rqVertexStateCreate {state, vertexBuffer,
    // indexBuffer, description bytes (0x8C, copied
    // unaligned, no rounding)}. Does NOT make the new
    // state current and does no queue-space reserve
    // (quirks kept). Null buffers pass through; a null
    // description is memcpy'd from unchecked (quirk).
    static RQVertexState* Create(
        RQVertexBuffer* vertexBuffer,
        RQIndexBuffer* indexBuffer,
        RQVertexBufferDescription* description);
    // :185, 0x268C64. If state is current, Apply(nullptr)
    // first; then always enqueues rqVertexStateDelete
    // {state} (even for nullptr: quirk kept). No direct
    // delete: the queue handler virtual-deletes it
    // (TERAMATI in RQ_Command_rqVertexStateDelete).
    static void Delete(RQVertexState* state);
    // :190, 0x267FD8. No-op when state is already current
    // (including both null). Otherwise enqueues
    // rqVertexStateApply {state}, and only afterwards
    // records curState (quirk: a same-thread Process runs
    // the handler before curState changes). Applying a
    // non-null state also invalidates the cached
    // description/buffers (cachedDescription count field
    // = 0xFFFF, both curBuffers = (void*)-1); applying
    // nullptr does not (quirk kept).
    static void Apply(RQVertexState* state);
};
VALIDATE_SIZE(RQVertexState, 0x08);

// Minimal ES2VertexState (see CONFLICTS above). Layout
// TERAMATI (DWARF RQES2Buffer.cpp:278..283); vaoId is a
// GLuint in the original (uint32 here, the GL typedefs
// live in ArrayState.h), its VAO meaning is INFERENSI
// from the name. The pad at 0x0C..0x0F is left
// uninitialised by the ctor (TERAMATI in Create: quirk).
class ES2VertexState : public RQVertexState {
public:
    uint32 vaoId; // 0x08, GLuint

    // Inline in the original (:283).
    ES2VertexState() : vaoId(0) {}
};
VALIDATE_SIZE(ES2VertexState, 0x10);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(ES2VertexState, vaoId, 0x08);
#pragma GCC diagnostic pop
