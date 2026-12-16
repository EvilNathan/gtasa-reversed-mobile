#pragma once

#include "../../core/Types.h"
#include "ES2Texture.h"     // ES2Texture, es2texture::activeTextures
#include "RQIndexBuffer.h"  // ES2IndexBuffer (includes RenderQueue.h)
#include "RQVertexBuffer.h" // ES2VertexBuffer

// RenderQueueFree — free functions whose ledger
// source_file_dwarf is RWMBR/SDK/rq/RenderQueue.h (19
// symbols, 0x243AF0..0x2676D0), reimplemented in
// RenderQueueFree.cpp from the arm64 disassembly of the
// locked target (SHA-256 12527bfd...). Status: reversed,
// NOT yet verified on device (verified only by Farhan
// after a real-device test). Claims are TERAMATI
// (DWARF/disassembly/relocations of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// DWARF decl files differ from the ledger attribution
// (TERAMATI): dxtSwizzler_GetNativeFormat is declared in
// RWMBR/SDK/driver/mbr/DXTTextureSwizzler.cpp:101, the
// buffer/texture/state handlers in the RQES2*.cpp TUs.
// The ledger grouping is kept as assigned.
//
// CONFLICTS / DEDUPE for the coordinator:
// - ES2Shader.h is NOT included: it carries a minimal
//   RenderQueue declaration conflicting with the canonical
//   RenderQueue.h (already noted there). Nothing from
//   ES2Shader.h is needed here.
// - ES2Texture::texID (+0x30) is private in RQTexture.h
//   (DWARF: public, see ES2Texture.h), so the select
//   handler reads it by offset in the .cpp.
// - RQCullMode enumerator names/values beyond the
//   es2SetCull disassembly (0 = none, 1/2/3 = front/back/
//   both, INFERENSI) are BELUM TERBUKTI; only a forward
//   declaration is given, which is all the mangling needs.
// - The globals below are external (defined in the
//   original RQES2Misc/RQES2State/DXT TUs, unreversed);
//   other TUs declare RQCaps locally as uint8[]/bool[].

// RQEnums.h (INFERENSI), forward only, see note above.
enum RQCullMode : int32;

extern bool RQCaps[16];       // 0x896130, bool[16] DWARF
extern int32 NativeFormat;    // 0x852120 (.data)
extern RQCullMode curMode;    // 0x89A1A4
extern bool cullDisabled;     // 0x89A1A8
// 0x264E80, unreversed (RQES2State.cpp:115).
void es2SetCull(RQCullMode mode);

// 0x243AF0. NativeFormat = RQCaps[3] ? 0
//                            : RQCaps[4] ? 1 : 4.
// (Caps indices 3/4 = DXT/ATC per other TUs, INFERENSI;
// the stored values' meaning is BELUM TERBUKTI here.)
void dxtSwizzler_GetNativeFormat();

// Command handlers: each consumes its payload from p
// (char*& cursor into the queue stream) and advances p
// past it. Payload layouts TERAMATI from the loads.
// No null/bounds checks beyond those noted (quirks).

// 0x260614. {ES2VertexBuffer*}: glBindBuffer(
// GL_ARRAY_BUFFER, buf ? buf->bufferId : 0); only the
// non-null path clears ES2VertexBuffer::curCPUBuffer
// (quirk: deselecting leaves the CPU buffer current).
void RQ_Command_rqVertexBufferSelect(char*& p);
// 0x2606B0. {uint32 size, pad to 8, data[size] rounded
// up to 8}: curCPUBuffer = data, curCPUSize = size.
void RQ_Command_rqVertexBufferCPU(char*& p);
// 0x2609DC. Same payload, ES2IndexBuffer statics.
void RQ_Command_rqIndexBufferCPU(char*& p);
// 0x260BC4. Skips 0xA4 payload bytes, does nothing else
// (quirk: vertex-state creation is a no-op here).
void RQ_Command_rqVertexStateCreate(char*& p);
// 0x260BD4. Skips 8 payload bytes, does nothing else.
void RQ_Command_rqVertexStateApply(char*& p);
// 0x2614BC. {int32 x, y, w, h, void* pixels}:
// glReadPixels(x, y, w, h, GL_RGBA, GL_UNSIGNED_BYTE,
// pixels).
void RQ_Command_rqReadPixels(char*& p);
// 0x264D04. {int32}: glFrontFace(v == 1 ? GL_CW
// : GL_CCW) (every other value, incl. 0, is CCW: quirk).
void RQ_Command_rqSetWindingOrder(char*& p);
// 0x264D30. {int32}: glEnable/glDisable(GL_BLEND).
void RQ_Command_rqEnableBlend(char*& p);
// 0x264D4C. {int32}: glEnable/glDisable(GL_DEPTH_TEST).
void RQ_Command_rqEnableDepthRead(char*& p);
// 0x264D68. {int32}: glDepthMask(v != 0).
void RQ_Command_rqEnableDepthWrite(char*& p);
// 0x264D88. {int32}: glEnable/glDisable(
// GL_POLYGON_OFFSET_FILL); no offset factor is set.
void RQ_Command_rqSetZBias(char*& p);
// 0x264E5C. {uint32}: glDepthFunc(v < 8 ? GL_NEVER + v
// : GL_ALWAYS) (out-of-range clamps to ALWAYS, quirk).
void RQ_Command_rqDepthFunc(char*& p);
// 0x264F3C. {int32}: es2SetCull((RQCullMode)v).
void RQ_Command_rqSetCull(char*& p);
// 0x264F50. {int32}: if cullDisabled changes, store it
// and re-apply curMode via es2SetCull when curMode != 0.
void RQ_Command_rqDisableCull(char*& p);
// 0x265830. {ES2Texture*, int32 stage} (12 bytes, p
// advances 12, unaligned): activeTextures[stage] =
// tex->texID. No null or stage bounds check (quirk).
void RQ_Command_rqSelectTexture(char*& p);
// 0x2667B4. {int32 x, y, w, h}: glViewport(x, y, w, h).
void RQ_Command_rqTargetViewport(char*& p);
// 0x26768C. {void*}: free(ptr).
void RQ_Command_rqFree(char*& p);
// 0x2676A0. {void* dst, void* src, uint32 size}
// (20 bytes): memcpy(dst, src, size).
void RQ_Command_rqCopy(char*& p);
