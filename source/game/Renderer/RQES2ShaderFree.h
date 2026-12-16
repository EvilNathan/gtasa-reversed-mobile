#pragma once

#include "../../core/Types.h"
#include "ES2Shader.h" // ES2Shader / RQShader / bindings (canonical)

// RQES2ShaderFree — free functions of the original
// RWMBR/SDK/rq/es2/RQES2Shader.cpp: the 8 ledger symbols of
// that file not yet reversed (0x261548..0x263144; the
// ES2Shader methods and ES2RQShaderBinding::Setup of the
// same file live in their class TUs). Reimplemented in
// RQES2ShaderFree.cpp from the arm64 disassembly of the
// locked target (SHA-256 12527bfd...). Status: reversed,
// NOT yet verified on device (verified only by Farhan
// after a real-device test). Claims are TERAMATI
// (DWARF/disassembly/relocations of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// CONFLICTS / DEDUPE for the coordinator:
// - ES2Shader.cpp carries a local RQCompiledShader copy, an
//   anonymous-namespace OutputShaderCode copy and extern
//   declarations of pixelShaders/vertexShaders; this header
//   + RQES2ShaderFree.cpp are their original TU and
//   supersede those copies (the local struct layout is
//   identical, so the two TUs link today).
// - EmuShader.cpp (RQCreateShader/RQDeleteShader) and
//   RenderQueue.cpp (the three RQ_Command_* handlers) reach
//   these through asm-labelled declarations; they are
//   compatible and can include this header instead.
// - ES2Shader.h's minimal RenderQueue declaration conflicts
//   with the canonical RenderQueue.h if both are included;
//   the queue is therefore reached by TERAMATI offsets in
//   the .cpp, as in ES2Shader.cpp. Field names come from
//   RenderQueue.h (multiThread +0x3E8, useMutex +0x3E9,
//   commandMutex +0x3F0, queueEnd +0x400, mainPointer
//   +0x418, mainWorkPointer +0x420, curQueueingCommand
//   +0x428).
// - TDBArray<T> is defined in TextureDatabaseRuntime.h
//   (canonical); only forward-declared here because that
//   header pulls in Sprite2d.h. Include it to complete
//   the type (the .cpp does).
// - Consumer/enqueue mismatch BELUM TERBUKTI: the bones
//   subcommand of RQ_Command_rqSelectShader reads its data
//   at align8(countField + 11) (TERAMATI), which does not
//   match the align8-after-count layout ES2Shader::
//   SetBonesConstant enqueues in ES2Shader.cpp. One of the
//   two reconstructions is off by a field; the consumer
//   side here is byte-exact from the disassembly.

// batexdb.h:73; defined in TextureDatabaseRuntime.h.
template <typename T> struct TDBArray;

// RQES2Shader.cpp cache entry (DWARF/disassembly layout;
// member names INFERENSI from Build's use).
struct RQCompiledShader {
    uint32 hash;   // 0x00 HashString(source)
    uint32 shader; // 0x04 GL shader id
};
VALIDATE_SIZE(RQCompiledShader, 0x08);
VALIDATE_OFFSET(RQCompiledShader, hash, 0x00);
VALIDATE_OFFSET(RQCompiledShader, shader, 0x04);

// RQES2Shader.cpp TU globals (0x896170 / 0x896180), plain
// (unmangled) symbols in the target, hence the asm labels.
// Defined in RQES2ShaderFree.cpp.
extern TDBArray<RQCompiledShader> pixelShaders
    asm("pixelShaders");
extern TDBArray<RQCompiledShader> vertexShaders
    asm("vertexShaders");

// 0x261548, RQES2Shader.cpp:25. Linear search of cache by
// HashString(code); returns the first entry whose hash
// matches (hash-only compare, source never compared:
// quirk kept) or nullptr. Empty cache returns nullptr
// without touching dataPtr.
RQCompiledShader*
GetCompiledShaderWithCode(const char* code,
                          TDBArray<RQCompiledShader>& cache);

// 0x26159C, RQES2Shader.cpp:37. Dumps source one statement
// per OS_DebugOut call, splitting after every ';', '{' or
// '}' (delimiter included). Statements while inside braces
// are prefixed with four spaces, except the statement
// ending in '}' itself (which also clears the indent; a
// single bool, nesting is not counted: quirk kept). A
// trailing segment with no delimiter is never printed
// (quirk kept). The 512-byte line buffer is unchecked
// (quirk kept). No null check.
void OutputShaderCode(const char* source);

// 0x262A9C, RQES2Shader.cpp:331. Allocates and constructs
// an ES2Shader, enqueues {16 rqBuildShader, shader,
// pixelSource, vertexSource, flags} on renderQueue and
// returns the shader immediately (the build runs later in
// RQ_Command_rqBuildShader, which frees both sources).
// The enqueue has NO reserve/align step (quirk kept): the
// 0x1C-byte payload is written at the raw cursor, the
// opcode mirrored at curQueueingCommand, then committed
// (mutex if useMutex, atomic mainPointer advance), Process
// unless multiThread, Flush when mainPointer + 0x400
// passes queueEnd.
RQShader* RQCreateShader(const char* pixelSource,
                         const char* vertexSource,
                         uint32 flags);

// 0x262BD4, RQES2Shader.cpp:340. Enqueues {18
// rqDeleteShader, shader} (0x0C bytes, same commit shape
// as RQCreateShader, no reserve/align, no null check:
// quirks kept).
void RQDeleteShader(RQShader* shader);

// 0x262CA4, RQES2Shader.cpp:344. Replaces every occurrence
// of find in str with replace, in place, via
// strstr/memcpy: the replacement is copied over the match
// (strlen(replace) truncated to uint32) and the search
// restarts AT the replaced text, so a replacement
// containing find loops forever and a longer replacement
// overwrites past the match (quirks kept; the two callers
// pass equal-length strings).
void strreplace(char* str, const char* find,
                const char* replace);

// Command handlers: each consumes its payload from p
// (char*& cursor into the queue stream) and advances p
// past it. Payload layouts TERAMATI from the loads.
// No null/bounds checks beyond those noted (quirks).

// 0x262D08, RQES2Shader.cpp:355. {ES2Shader* shader,
// char* pixelSource, char* vertexSource, uint32 flags}
// (0x1C bytes). shader->Build(pixel, vertex); on failure
// retries once with a stack copy (4096 bytes, unchecked
// strcpy: quirk kept) of the pixel source where
// "/*ATBEGIN*/" -> "/*ATBEGIN  " and "/*ATEND*/" ->
// "  ATEND*/" (strreplace, equal length). A second failure
// traps (brk #1, the original assert) without freeing the
// sources or setting flags (quirk kept). On success frees
// both sources and only then stores flags into
// shader->flags.
void RQ_Command_rqBuildShader(char*& p);

// 0x262E78, RQES2Shader.cpp:383. {ES2Shader* shader, then
// subcommands until subcommand 8}. RQ_CheckThread runs
// after the shader pointer is consumed. If
// ES2Shader::activeShader != shader it is stored and
// glUseProgram(shader->fullProgram) runs (a null shader
// with a non-null active one is dereferenced: quirk
// kept). Subcommands {int32 sub, int32 index, align8,
// data} except 6 and 8:
//   0..3 vector binding vBindings[index]: glUniform{1,2,3,
//        4}fv(uniformID, 1, data); data advance 8/16/16/16
//        (3 floats still advance 16: quirk kept).
//   4    matrix binding mBindings[index]: the 3x3 corner
//        (floats 0,1,2, 4,5,6, 8,9,10) is copied out and
//        glUniformMatrix3fv(uniformID, 1, 0, tmp) runs;
//        advance 0x40.
//   5    matrix binding: glUniformMatrix4fv(uniformID, 1,
//        0, data); advance 0x40.
//   6    bones {int32 count, data at align8(countField +
//        11)}: glUniform4fv(bonesLocation, count, data);
//        advance (uint32)(count * 16) (32-bit wrap: quirk
//        kept). No index field.
//   7    colour attribute: glVertexAttrib4fv(3, data);
//        advance 0x10. The index field is read and ignored
//        and no binding is dereferenced.
//   8    end of block, return.
// A negative uniformID/bonesLocation skips the GL call
// but still consumes the data (same advances). Index is
// never bounds-checked and the binding's uniformID is
// read before the subcommand range check, so an unknown
// subcommand (> 7 or negative, != 8) still dereferences
// vBindings[index] (mBindings for 4/5), consumes only
// {sub, index} and loops on, desyncing the stream (quirks
// kept).
void RQ_Command_rqSelectShader(char*& p);

// 0x263120, RQES2Shader.cpp:473. {RQShader* shader}:
// delete shader (deleting-destructor vtable slot) when
// non-null.
void RQ_Command_rqDeleteShader(char*& p);
