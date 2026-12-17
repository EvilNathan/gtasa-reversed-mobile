#pragma once

#include "Mirrors.h" // RxObjSpace3DVertex (size 0x24: pos 0x00,
                     // normal 0x0C, colour 0x18, u 0x1C, v 0x20)
                     // and RwMatrixTag (flags 0x0C), canonical
#include "RwIm3D.h"  // rwIm3DPool / _rwIm3DPoolStash /
                     // RwPrimitiveType / RxNodeDefinition /
                     // RxPipelineNodeParam / RwError (canonical
                     // via P2Core.h)

// NodeOpenGLSubmitNoLight — original RWMBR/SDK/src/pipe/p2/
// mbr/nodeOpenGLSubmitNoLight.cpp. All 5 ledger symbols of
// that TU (0x276B00..0x277068) reimplemented in
// NodeOpenGLSubmitNoLight.cpp from the arm64 disassembly /
// DWARF / relocations of the locked target (libGTASA.so
// SHA-256 12527bfdb63889c02d24366629e808cb446d354a2b380348bd
// 661da4edc6af11, verified before starting on a copy taken
// from git HEAD; the samptest jniLibs working-tree copy no
// longer matches that hash and was not touched). Status:
// reversed, NOT verified on device (verified only by Farhan
// after a real-device test). Claims are TERAMATI
// (DWARF/disassembly/relocations of the locked build) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// TU state (TERAMATI, DWARF lines 39/41, defined in the .cpp
// under the original static names):
// - openGLImmPool (0x89A780, rwIm3DPool*): written only by
//   openGLImmInstanceNode from params->dataParam, read only
//   by openGLSubmitNoLightNode. The submit node therefore
//   renders whatever pool the imm-instance node last stored,
//   not its own params (which it ignores, as does the
//   imm-instance node ignore self).
// - openGLPrimConvTbl (0x89A788, GLenum[7]): written only by
//   openGLSubmitNoLightNodeInit to {0, 1, 3, 4, 5, 6, 0}
//   (GL_POINTS/LINES/LINE_STRIP/TRIANGLES/TRIANGLE_STRIP/
//   TRIANGLE_FAN/0, names INFERENSI), indexed by
//   stash.primType. Before nodeInit runs it is all zero.
//
// Node definitions (TERAMATI .data + relocations): both hold
// only name + nodeMethods.nodeBody, except the submit
// definition also holds nodeMethods.nodeInit =
// openGLSubmitNoLightNodeInit; io, privateDataSize, editable
// and InputPipesCnt are all zero. Names are
// "OpenGLImmInstance.csl" (RwChar[22], 0x85A6F8) and
// "OpenGLSubmitNoLight.csl" (RwChar[24], 0x85A788).
//
// Pool fields reached (rwIm3DPool/_rwIm3DPoolStash layouts
// canonical in RwIm3D.h): numElements 0x00, elements 0x08,
// stash.flags 0x18 (bit 0 = emit texcoords, INFERENSI name
// rwIM3D_VERTEXUV), stash.ltm 0x20 (RwMatrixTag flags 0x0C,
// bit 17 = identity), stash.primType 0x60, stash.indices
// 0x68, stash.numIndices 0x70. Vertex stride is a hard-coded
// 0x24, pool.stride is never read.
//
// Quirks preserved verbatim (TERAMATI, details in the .cpp):
// - emu_glBegin(openGLPrimConvTbl[primType]) runs BEFORE the
//   primType switch validates 1..5, so an out-of-range
//   primType indexes the table unchecked (primType 0 and 6
//   read the zero entries) and glBegin/glEnd still bracket
//   the error path. The error is RwError{0, _rwerror(0x25)}
//   via RwErrorSet; the node still returns TRUE.
// - Every path returns TRUE, including the error path.
// - Counts are truncated to uint16 iterations: indexed
//   line/tri lists use (uint16)(numIndices/2) resp.
//   (uint16)(numIndices/3), other indexed types
//   (uint16)numIndices; non-indexed uses numElements
//   likewise. Remainder indices/vertices are dropped.
// - Per vertex: emu_glColor4ubv(colour), then
//   emu_glTexCoord2fv(&u) only when stash.flags bit 0, then
//   emu_glVertex3fv(pos). Normals are never emitted (the
//   "NoLight" point). The flag is read once per submission.
// - emu_glMatrixMode(0x1700) (GL_MODELVIEW, INFERENSI name)
//   runs unconditionally; the LTM is pushed only when
//   non-null and not identity-flagged, and popped after
//   emu_glEnd only when it was pushed.
// - openGLSubmitNoLightNodeInit ignores its definition
//   argument and rewrites the whole conversion table on
//   every call.
//
// CONFLICTS / DEDUPE for the coordinator: emu_glBegin /
// emu_glColor4ubv / emu_glTexCoord2fv / emu_glVertex3fv are
// declared here with uint32 where EmuImmRendering.h uses its
// GLenum (= uint32) alias — same mangling; emu_glMatrixMode /
// emu_glPushAndLoadMatrix / emu_glPopMatrix are canonical in
// EmuMatrices.h; RwErrorSet / _rwerror are canonical in
// RwErrorFree.h, which cannot be included next to RwIm3D.h
// (both define RwModuleInfo). emu_glEnd is external
// everywhere (not a ledger row of EmuImmRendering.cpp).
//
// BELUM TERBUKTI: parameter names (DWARF carries none for
// these subprograms; self/params/nodeDef follow the sibling
// node TUs) and the symbolic names of the GL constants,
// stash.flags bit 0 and error code 0x25.

// Externals (TERAMATI addresses; defined elsewhere).
void emu_glMatrixMode(uint32 mode);          // 0x24D8DC
void emu_glPushAndLoadMatrix(float* m);      // 0x24D960
void emu_glPopMatrix();                      // 0x24DA00
void emu_glBegin(uint32 mode);               // 0x24830C
void emu_glEnd();                            // 0x248734
void emu_glColor4ubv(const uint8* v);        // 0x249F48
void emu_glTexCoord2fv(const float* v);      // 0x24AA98
void emu_glVertex3fv(const float* v);        // 0x24BEA8
RwError* RwErrorSet(RwError* code);          // 0x27D274
int32 _rwerror(int32 code, ...);             // 0x27D308

// ---- the 5 nodeOpenGLSubmitNoLight.cpp functions ------------

RxNodeDefinition* RxNodeDefinitionGetOpenGLImmInstance();
    // 0x276B00, decl line 82
static RwBool openGLImmInstanceNode(
    RxPipelineNode* self,
    const RxPipelineNodeParam* params);      // 0x276B0C, line 191
RxNodeDefinition* RxNodeDefinitionGetOpenGLSubmitNoLight();
    // 0x276B20, decl line 135
static RwBool openGLSubmitNoLightNode(
    RxPipelineNode* self,
    const RxPipelineNodeParam* params);      // 0x276B2C, line 240
static RwBool openGLSubmitNoLightNodeInit(
    RxNodeDefinition* nodeDef);              // 0x27703C, line 212
