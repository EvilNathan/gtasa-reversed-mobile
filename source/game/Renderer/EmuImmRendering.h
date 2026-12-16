#pragma once

#include "ArrayState.h" // RQVertexBufferDescription, RQ enums,
                        // GLenum (canonical); pulls EmuShader.h

// EmuImmRendering — original RWMBR/SDK/gl2toes2/
// EmuImmRendering.cpp. All 86 ledger free functions
// (0x2482B8..0x24CDDC) are reimplemented in
// EmuImmRendering.cpp from the arm64 disassembly of the
// locked target (SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device (verified
// only by Farhan after a real-device test).
// Claims are TERAMATI (disassembly/symtab of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI.
//
// CONFLICTS / DEDUPE for the coordinator:
// - RQVertexBufferDescription / RQVertexAttributeFormat /
//   RQDrawMode / GLenum are reused from ArrayState.h;
//   RQShader/RenderQueue (minimal) via EmuShader.h ->
//   ES2Shader.h. Do not also include RenderQueue.h here
//   (it defines the full RenderQueue class).
// - emu_glEnd (0x248734, between emu_glEndInternal and
//   emu_glColor3b) is NOT a ledger row for this file, so
//   it is not defined here; it stays external.
// - SetGlobalColor (0x248260) likewise is not in this
//   file's ledger rows and stays external.
// - The TU globals Imm/storageInited/ImmArrayMode/desc/
//   GlobalColor/GlobalColorDirty are defined in the .cpp
//   under their original (unmangled) symbol names.

// One immediate-mode attribute array, size 0x20 (TERAMATI:
// Imm is 0x80 = 4 arrays; field offsets from the append /
// QueueImmCPUData / emu_glEndInternal disassembly).
// Member names INFERENSI.
struct ImmArray {
    void* data;       // 0x00 malloc'd, may be null
    int32 capacity;   // 0x08 bytes allocated
    int32 used;       // 0x0C bytes appended this Begin
    uint32 count;     // 0x10 components per vertex
    uint32 stride;    // 0x14 bytes per vertex; 0 = unset
    RQVertexAttributeFormat format; // 0x18
    uint32 pad1C;     // 0x1C (never touched: TERAMATI)
};
VALIDATE_SIZE(ImmArray, 0x20);
VALIDATE_OFFSET(ImmArray, data, 0x00);
VALIDATE_OFFSET(ImmArray, capacity, 0x08);
VALIDATE_OFFSET(ImmArray, used, 0x0C);
VALIDATE_OFFSET(ImmArray, count, 0x10);
VALIDATE_OFFSET(ImmArray, stride, 0x14);
VALIDATE_OFFSET(ImmArray, format, 0x18);

// The four immediate arrays, in VAT order (TERAMATI from
// GetImmediate*Array and the desc fill in
// emu_glEndInternal: vertex->VAT_Position,
// texCoord->VAT_TexCoord, normal->VAT_Normal,
// color->VAT_Color).
struct ImmArrays {
    ImmArray vertex;   // 0x00
    ImmArray texCoord; // 0x20
    ImmArray normal;   // 0x40
    ImmArray color;    // 0x60
};
VALIDATE_SIZE(ImmArrays, 0x80);
VALIDATE_OFFSET(ImmArrays, texCoord, 0x20);
VALIDATE_OFFSET(ImmArrays, normal, 0x40);
VALIDATE_OFFSET(ImmArrays, color, 0x60);

float* GetGlobalColor();       // 0x2482B8
bool* GetGlobalColorDirty();   // 0x2482C4
ImmArray* GetImmediateVertexArray();   // 0x2482D0
ImmArray* GetImmediateColorArray();    // 0x2482DC
ImmArray* GetImmediateTexCoordArray(); // 0x2482EC
ImmArray* GetImmediateNormalArray();   // 0x2482FC
void emu_glBegin(GLenum mode); // 0x24830C
void QueueImmCPUData();        // 0x24839C
void emu_glEndInternal();      // 0x2484EC
void emu_glColor3b(int8, int8, int8);
void emu_glColor3bv(const int8*);
void emu_glColor3d(double, double, double);
void emu_glColor3dv(const double*);
void emu_glColor3f(float, float, float);
void emu_glColor3fv(const float*);
void emu_glColor3s(int16, int16, int16);
void emu_glColor3sv(const int16*);
void emu_glColor3ub(uint8, uint8, uint8);
void emu_glColor3ubv(const uint8*);
void emu_glColor3us(uint16, uint16, uint16);
void emu_glColor3usv(const uint16*);
void emu_glColor4b(int8, int8, int8, int8);
void emu_glColor4bv(const int8*);
void emu_glColor4d(double, double, double, double);
void emu_glColor4dv(const double*);
void emu_glColor4f(float, float, float, float);
void emu_glColor4fv(const float*);
void emu_glColor4s(int16, int16, int16, int16);
void emu_glColor4sv(const int16*);
void emu_glColor4ub(uint8, uint8, uint8, uint8);
void emu_glColor4ubv(const uint8*);
void emu_glColor4us(uint16, uint16, uint16, uint16);
void emu_glColor4usv(const uint16*);
void emu_glTexCoord1d(double);
void emu_glTexCoord1dv(const double*);
void emu_glTexCoord1f(float);
void emu_glTexCoord1fv(const float*);
void emu_glTexCoord1s(int16);
void emu_glTexCoord1sv(const int16*);
void emu_glTexCoord2d(double, double);
void emu_glTexCoord2dv(const double*);
void emu_glTexCoord2f(float, float);
void emu_glTexCoord2fv(const float*);
void emu_glTexCoord2s(int16, int16);
void emu_glTexCoord2sv(const int16*);
void emu_glTexCoord3d(double, double, double);
void emu_glTexCoord3dv(const double*);
void emu_glTexCoord3f(float, float, float);
void emu_glTexCoord3fv(const float*);
void emu_glTexCoord3s(int16, int16, int16);
void emu_glTexCoord3sv(const int16*);
void emu_glTexCoord4d(double, double, double, double);
void emu_glTexCoord4dv(const double*);
void emu_glTexCoord4f(float, float, float, float);
void emu_glTexCoord4fv(const float*);
void emu_glTexCoord4s(int16, int16, int16, int16);
void emu_glTexCoord4sv(const int16*);
void emu_glVertex2d(double, double);
void emu_glVertex2dv(const double*);
void emu_glVertex2f(float, float);
void emu_glVertex2fv(const float*);
void emu_glVertex2s(int16, int16);
void emu_glVertex2sv(const int16*);
void emu_glVertex3d(double, double, double);
void emu_glVertex3dv(const double*);
void emu_glVertex3f(float, float, float);
void emu_glVertex3fv(const float*);
void emu_glVertex3s(int16, int16, int16);
void emu_glVertex3sv(const int16*);
void emu_glVertex4d(double, double, double, double);
void emu_glVertex4dv(const double*);
void emu_glVertex4f(float, float, float, float);
void emu_glVertex4fv(const float*);
void emu_glVertex4s(int16, int16, int16, int16);
void emu_glVertex4sv(const int16*);
void emu_glNormal3b(int8, int8, int8);
void emu_glNormal3bv(const int8*);
void emu_glNormal3d(double, double, double);
void emu_glNormal3dv(const double*);
void emu_glNormal3f(float, float, float);
void emu_glNormal3fv(const float*);
void emu_glNormal3s(int16, int16, int16);
void emu_glNormal3sv(const int16*);
RQVertexAttributeFormat GLTypeToRQ(GLenum type); // 0x24CD38
void emu_glColorMaterial(GLenum, GLenum); // 0x24CD58, no-op
void emu_ShutdownImm(); // 0x24CD5C
