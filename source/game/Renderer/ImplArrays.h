#pragma once

#include "SharedGPUResource.h" // canonical ArrayState /
                               // SharedGPUResource /
                               // PreallocatedBuffers layouts
                               // (via ArrayState.h)

// ImplArrays free functions -- original
// RWMBR/SDK/gl2toes2/ImplArrays.cpp. All 17 free
// functions of that TU not already reversed elsewhere are
// reimplemented in ImplArrays.cpp from the arm64
// disassembly/DWARF of the locked target (libGTASA.so
// SHA-256 12527bfd...), plus _GLOBAL__sub_I_ImplArrays.cpp
// (0x232288, library scope), whose memset + __cxa_atexit
// registration is replicated by staticState's dynamic
// initialisation. The ArrayState / SharedGPUResource /
// PreallocatedBuffers methods of the same TU are separate
// ledger rows, already reversed in their own files, and
// stay external here. Status: reversed, NOT yet verified
// on device (verified only by Farhan after a real-device
// test). Claims are TERAMATI (DWARF/disassembly of the
// locked build) unless marked INFERENSI / BELUM TERBUKTI.
//
// The whole API operates on the TU global staticState:
// callers Reset it, fill index/vertex/attribute state,
// then Store (heap copy), DrawCurrent, or Lock/Unlock a
// stored copy back into staticState. Stored arrays are
// passed around as u_native handles (the ArrayState*
// itself, TERAMATI). u_native is spelled
// `unsigned long long` here because that is its DWARF type
// (arch64define.h:25, mangling `y`); ArrayState.h's
// `using u_native = uint64` mangles as `m` on LP64 and
// cannot be used in these signatures (conflict for the
// coordinator: fix the alias there, cf.
// RxOpenGLMeshInstanceData.h which already spells it
// `unsigned long long`).
//
// CONFLICTS / DEDUPE for the coordinator:
// - ArrayState.cpp still carries a local inlined copy of
//   GLDrawModeToRQ's cModes table; it can call the real
//   function below now.
// - EmuImmRendering.cpp, CustomBuildingDNPipeline.cpp,
//   CustomCarEnvMapPipeline.cpp, Streaming.cpp,
//   RwGeometry.cpp, OpenGLPipe.h and
//   RxOpenGLMeshInstanceData.h declare some of these
//   functions locally; compatible mangling, can include
//   this header instead.
// - tests/test_array_state.cpp defines strong
//   sharingGPUResource / curGPUResource /
//   curPreallocSource globals and
//   tests/test_shared_gpu_resource.cpp a strong
//   curPreallocSource; they will duplicate-symbol once
//   ImplArrays.cpp joins the library (the globals are
//   defined here, their original TU) and must become weak
//   or be removed. tests/collision_stubs.cpp has weak
//   inert stubs for several emu_Arrays* symbols and the
//   globals; the strong definitions here win.
// - GLTypeToRQ (EmuImmRendering.cpp, already reversed) is
//   declared in EmuImmRendering.h and included by the .cpp
//   only, to keep this header light.

// TU globals (addresses/sizes TERAMATI via nm; adjacency
// pins the byte globals: staticState 0x891088..0x891168,
// then useGPUForArrays 0x891168, sharingGPUResource
// 0x891169). curPreallocSource (0x891078) is declared in
// SharedGPUResource.h.
extern SharedGPUResource* curGPUResource; // 0x891080
extern ArrayState staticState;            // 0x891088
extern GLboolean useGPUForArrays;         // 0x891168
extern GLboolean sharingGPUResource;      // 0x891169

// :203, 0x24FFDC. cModes[mode - 1] for GL modes 1..7,
// RDM_Tris otherwise (GL_LINE_LOOP and out-of-range modes
// map to RDM_Tris: quirk kept).
RQDrawMode GLDrawModeToRQ(GLenum mode);
// :229, 0x250000. Empty body; argument ignored (quirk).
void emu_ArraysProcessQueue(GLboolean arg);
// :333, 0x25022C. memset(&staticState, 0, 0xE0); leaks
// whatever staticState owned (quirk kept).
void emu_ArraysReset();
// :337, 0x250240. indexSize is count / count*2 / count*4
// for GL_UNSIGNED_BYTE / _SHORT / _INT and is left
// unchanged for any other type (quirk kept).
void emu_ArraysIndices(void* indices, GLenum type,
                       GLuint count);
// :357, 0x250288. If staticState.isCopy, the new data is
// memcpy'd over the existing vertexPtr (buffSize bytes)
// and no field is updated; otherwise pointer and sizes
// are stored (quirk kept). Parameter names INFERENSI from
// the fields written.
void emu_ArraysVertex(void* vertices, GLuint buffSize,
                      GLuint vertexCount, GLuint vertexStride);
// :369, 0x2502BC. No bounds check on index; stride is
// reset to 0, format comes from GLTypeToRQ(type).
void emu_ArraysVertexAttrib(GLuint index, int32 size,
                            GLenum type,
                            GLboolean normalized,
                            int32 offset);
// :382, 0x250324. Heap copy of staticState via the
// ArrayState copy ctor; the two flags are forwarded
// unchanged (their meaning: see ArrayState.h, BELUM
// TERBUKTI).
unsigned long long emu_ArraysStore(GLboolean skipGPU,
                                   GLboolean shareVertex);
// :388, 0x250370. Copies the stored array over
// staticState (0xE0 bytes, no null check) and returns its
// vertexPtr.
void* emu_ArraysLock(unsigned long long arrays);
// :394, 0x2503A8. Copies staticState back over the
// stored array (0xE0 bytes, no null check).
void emu_ArraysUnlock(unsigned long long arrays);
// :401, 0x2503B8. Tail call: stored->Draw(mode).
void emu_ArraysDrawStored(unsigned long long arrays,
                          GLenum mode);
// :405, 0x2504A0. Tail call with the handles swapped:
// vertexArrays->DrawWithIndex(indexArrays, ...).
// Parameter names INFERENSI from the swap.
void emu_ArraysDrawStoredSeparate(
    unsigned long long indexArrays,
    unsigned long long vertexArrays, GLenum mode,
    GLuint startIndex, GLuint count);
// :412, 0x2505C0. staticState.Draw(mode).
void emu_ArraysDrawCurrent(GLenum mode);
// :416, 0x2505D8. Null is a no-op; otherwise ~ArrayState
// + operator delete.
void emu_ArraysDelete(unsigned long long arrays);
// :420, 0x250610. Returns the stored array's GPUresource
// as a handle; no null check (quirk kept).
unsigned long long emu_ArraysGetID(unsigned long long arrays);
// :425, 0x250618.
void emu_ArraysSetUseGPU(GLboolean useGPU);
// :430, 0x250628. Stores sharingGPUResource; when
// sharing is turned off and curGPUResource's packed size
// exceeds 0x4000 (signed), it is Construct()ed and
// cleared. At or below 0x4000 -- or with an empty
// firstArray list -- curGPUResource is left in place,
// unconstructed (quirk kept).
void emu_ArraysShareResource(GLboolean share);
// :441, 0x2506A8.
GLboolean emu_ArraysGetShareResource();
