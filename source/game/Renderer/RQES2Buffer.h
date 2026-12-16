#pragma once

#include "../../core/Types.h"
#include "RQIndexBuffer.h"  // ES2IndexBuffer
#include "RQVertexBuffer.h" // ES2VertexBuffer
#include "RQVertexState.h"  // ES2VertexState

// RQES2Buffer — free functions of the original
// RWMBR/SDK/rq/es2/RQES2Buffer.cpp: the 12 ledger symbols
// of that file not yet reversed (0x260400..0x2610B4;
// RQVertexBuffer/RQIndexBuffer/RQVertexState Create/SetSafe
// and the ES2 destructors of the same file live in their
// class TUs). Reimplemented in RQES2Buffer.cpp from the
// arm64 disassembly of the locked target (SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on
// device (verified only by Farhan after a real-device
// test). Claims are TERAMATI (DWARF/disassembly/relocations
// of the locked build) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// CONFLICTS / DEDUPE for the coordinator:
// - ArrayState.h defines RQVertexBufferDescription /
//   RQVertexAttributeDescription and the RQ* enums
//   canonically, but it pulls in ES2Shader.h whose minimal
//   RenderQueue redefines the canonical RenderQueue.h
//   (included via RQIndexBuffer.h/RQVertexState.h), so the
//   description type is only forward-declared here and the
//   .cpp accesses it by its TERAMATI offsets (attribute
//   stride 0x14; enabled +0x00, normalized +0x01, count
//   +0x04, stride +0x08, offset +0x0C, format +0x10;
//   7 attributes, total 0x8C — same layout ArrayState.h
//   pins with VALIDATE_SIZE/OFFSET). Including ArrayState.h
//   alongside this header completes the type.
// - ES2VertexBuffer's CPU-buffer statics are defined in
//   RQVertexBuffer.cpp (originally this TU); they are not
//   redefined here. ES2IndexBuffer's statics were defined
//   nowhere in the repo and are defined in RQES2Buffer.cpp
//   (their original TU, RQES2Buffer.cpp:160..164).
// - RenderQueue.cpp reaches these handlers through
//   asm-labelled declarations in namespace rqext; they are
//   compatible and can include this header instead.
// - RQCaps (RQES2Misc.cpp, 0x896130) and
//   ES2BindActiveTextures (0x265434, RQES2Texture.cpp) are
//   unreversed externals. RQCaps[13]'s meaning is
//   BELUM TERBUKTI (it gates the DrawIndexed strip fixup).

// stubbedgl.h typedef (DWARF); identical alias to the one
// in ArrayState.h.
using GLenum = uint32;

// RQEnums.h:85 / :39, defined in ArrayState.h; forward
// declarations are all the mangling needs here.
enum RQVertexAttributeFormat : int32;
enum RQDrawMode : int32;
struct RQVertexBufferDescription;

// RQES2Buffer.cpp:12, 0x896060. Plain (unmangled) symbol
// in the target, hence the asm label.
extern bool invalidateActiveAttribs
    asm("invalidateActiveAttribs");
// RQES2Buffer.cpp:378, 0x8960A4, size 0x8C. Plain symbol.
extern RQVertexBufferDescription activeDesc
    asm("activeDesc");
// 0x896130, bool[16] DWARF. Plain symbol.
extern bool RQCaps[16] asm("RQCaps");
// 0x265434, unreversed external.
void ES2BindActiveTextures();

// 0x260400, RQES2Buffer.cpp:14. Table TERAMATI at
// 0x710B70: Float/Byte/UByte/Short/UShort ->
// GL_FLOAT/GL_BYTE/GL_UNSIGNED_BYTE/GL_SHORT/
// GL_UNSIGNED_SHORT (0x1406/0x1400/0x1401/0x1402/0x1403);
// VAF_CMP (5) and every other value (incl. negative)
// return 0 (quirk kept).
GLenum RQVertexAttrFormatToGL(
    RQVertexAttributeFormat format);

// Command handlers: each consumes its payload from p
// (char*& cursor into the queue stream) and advances p
// past it. Payload layouts TERAMATI from the loads.
// No null/bounds checks beyond those noted (quirks).

// 0x2605DC. {ES2VertexBuffer*}: glGenBuffers(1,
// &buf->bufferId), then glBindBuffer(GL_ARRAY_BUFFER,
// buf->bufferId). No null check (quirk).
void RQ_Command_rqVertexBufferCreate(char*& p);
// 0x260658. {ES2VertexBuffer*, uint32 size, pad to 8,
// data[size] rounded up to 8}: size 0 advances p by only
// 12 and does nothing else (buf untouched). Otherwise
// buf->size = size and glBufferData(GL_ARRAY_BUFFER,
// size, data, GL_DYNAMIC_DRAW). No null check (quirk).
void RQ_Command_rqVertexBufferUpdate(char*& p);
// 0x2606F0. {ES2VertexBuffer*}: glDeleteBuffers(1,
// &buf->bufferId), buf->bufferId = 0, then delete buf.
// The null check guards only the delete; a null buf is
// dereferenced before it (quirk kept).
void RQ_Command_rqVertexBufferDelete(char*& p);
// 0x260908. {ES2IndexBuffer*}: glGenBuffers(1,
// &buf->bufferId), glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,
// buf->bufferId). No null check (quirk).
void RQ_Command_rqIndexBufferCreate(char*& p);
// 0x260940. {ES2IndexBuffer*}: glBindBuffer(
// GL_ELEMENT_ARRAY_BUFFER, buf ? buf->bufferId : 0), then
// ES2IndexBuffer::curCPUBuffer = nullptr unconditionally
// (unlike rqVertexBufferSelect, deselecting also clears
// the CPU buffer: quirk kept).
void RQ_Command_rqIndexBufferSelect(char*& p);
// 0x260984. Same payload/shape as rqVertexBufferUpdate
// with GL_ELEMENT_ARRAY_BUFFER and buf->size at +0x0C.
void RQ_Command_rqIndexBufferUpdate(char*& p);
// 0x260A1C. Same shape as rqVertexBufferDelete.
void RQ_Command_rqIndexBufferDelete(char*& p);
// 0x260BE4. {ES2VertexState*}: delete state (null-safe).
void RQ_Command_rqVertexStateDelete(char*& p);
// 0x260C08, :380. {int32 head, RQVertexBufferDescription
// desc} (0x90 bytes). Per attribute i: if desc enabled,
// glEnableVertexAttribArray(i) when activeDesc's was
// disabled or invalidateActiveAttribs, and
// glVertexAttribPointer(i, count, RQVertexAttrFormatToGL(
// format), normalized, stride, curCPUBuffer + offset)
// unless head == -invalidateActiveAttribs (read once,
// before the loop) and the attribute is memcmp-equal to
// activeDesc's and ES2VertexBuffer::curCPUBuffer is null;
// if desc disabled, glDisableVertexAttribArray(i) when
// activeDesc's was enabled or invalidateActiveAttribs.
// Finally activeDesc = desc and invalidateActiveAttribs
// = false. What `head` means on the enqueue side is
// BELUM TERBUKTI; the comparison is replicated exactly.
void RQ_Command_rqSetVertexDescription(char*& p);
// 0x260D54, :414. {int32 mode, int32 count, int64 offset}
// (0x10 bytes). ES2BindActiveTextures() always runs
// first. RQDrawMode -> GL mode: Tris/TriStrip/TriFan/
// Lines/LineStrip -> GL_TRIANGLES/GL_TRIANGLE_STRIP/
// GL_TRIANGLE_FAN/GL_LINES/GL_LINE_STRIP (4/5/6/1/3);
// glDrawElements(glMode, count, GL_UNSIGNED_SHORT,
// ES2IndexBuffer::curCPUBuffer + offset). Quads draws
// GL_TRIANGLE_FAN count/4 times (rounded up, count 0 =
// none) always from curCPUBuffer + offset + count, never
// advancing the pointer (quirk kept). TriStrip with both
// CPU buffers non-null and RQCaps[13] first points every
// disabled activeDesc attribute at (3, GL_FLOAT, 0,
// activeDesc attribute 0's stride, vertex curCPUBuffer)
// and disables it again, then draws the strip. Modes
// outside 0..5 draw nothing (after the bind call).
void RQ_Command_rqDrawIndexed(char*& p);
// 0x260FE8. {int32 mode, int32 first, int32 count}
// (0x0C bytes). ES2BindActiveTextures() always runs
// first; same mode mapping, glDrawArrays(glMode, first,
// count). Quads draws GL_TRIANGLE_FAN (first + i, 4) for
// i = 0, 4, ... < count (count 0 = none). Modes outside
// 0..5 draw nothing (after the bind call).
void RQ_Command_rqDrawNonIndexed(char*& p);
