#pragma once

#include "../../core/Types.h"
#include "EmuShader.h" // RQShader, EmuShader (canonical)

// ArrayState — original RWMBR/SDK/gl2toes2/ImplArrays.cpp:162
// (DWARF), size 0xE0, no vtable. All 8 ledger ArrayState
// symbols (0x2503BC..0x250BC0, C1/C2 and D1/D2 share
// addresses) are reimplemented in ArrayState.cpp from the
// arm64 disassembly of the locked target (SHA-256
// 12527bfd...). The default ctor (:183) and Reset (:191)
// were inline in the original (no symbols); both are a
// memset of the whole object (TERAMATI in the TU global
// ctor 0x232288 and emu_ArraysReset 0x25022C).
// Status: reversed, NOT yet verified on device (verified
// only by Farhan after a real-device test).
// Claims are TERAMATI (DWARF/disassembly of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI.
//
// CONFLICTS / DEDUPE for the coordinator:
// - No canonical header defines SharedGPUResource,
//   RQVertexBufferDescription, RQVertexAttributeDescription,
//   the RQ* enums or the GL typedefs yet, so they are defined
//   here minimally (DWARF layout). When SharedGPUResource /
//   RQBuffer.h types are reversed as their own classes, move
//   them out. SharedGPUResource's ctor/Construct/GetCurrent-
//   Size and PreallocatedBuffers::ForceDeallocate are
//   separate ledger rows in the same TU and stay external.
// - GLDrawModeToRQ (0x24FFDC, separate ledger row) is
//   inlined into Draw/DrawWithIndex in the original; the
//   cModes table is replicated in ArrayState.cpp instead of
//   calling it. Dedupe when that function is reversed.
// - The emu_Arrays* free functions and the TU globals
//   (staticState, sharingGPUResource, curGPUResource,
//   curPreallocSource) belong to the rest of ImplArrays.cpp
//   and stay external here.

// stubbedgl.h typedefs (DWARF).
using GLenum = uint32;    // :11
using GLboolean = uint8;  // :12
using GLuint = uint32;    // :20
// arch64define.h:25.
using u_native = uint64;

// RQEnums.h:39, values TERAMATI (DWARF enumerators).
enum RQDrawMode : int32 {
    RDM_Tris = 0,
    RDM_TriStrip = 1,
    RDM_TriFan = 2,
    RDM_Quads = 3,
    RDM_Lines = 4,
    RDM_LineStrip = 5,
};

// RQEnums.h:74.
enum RQVertexAttributeType : int32 {
    VAT_Position = 0,
    VAT_TexCoord = 1,
    VAT_Normal = 2,
    VAT_Color = 3,
    VAT_BoneWeight = 4,
    VAT_BoneIndices = 5,
    VAT_Color2 = 6,
    VAT_MAX = 7,
};

// RQEnums.h:85.
enum RQVertexAttributeFormat : int32 {
    VAF_Float = 0,
    VAF_Byte = 1,
    VAF_UByte = 2,
    VAF_Short = 3,
    VAF_UShort = 4,
    VAF_CMP = 5,
};

class PreallocatedBuffers;
class RQIndexBuffer;
class RQVertexBuffer;
class RQVertexState;
struct ArrayState;

// RQBuffer.h:8, size 0x14. The inline ctor only clears
// `enabled` (TERAMATI in ArrayState's copy ctor); the rest
// is left uninitialised (quirk kept).
struct RQVertexAttributeDescription {
    bool enabled;    // 0x00
    bool normalized; // 0x01 (pad 0x02..0x03 uninitialised)
    uint32 count;    // 0x04
    uint32 stride;   // 0x08
    uint32 offset;   // 0x0C
    RQVertexAttributeFormat format; // 0x10

    RQVertexAttributeDescription() : enabled(false) {}
    // operator==/!= (RQBuffer.h:19/:23) were inline in the
    // original header and are not reimplemented here.
};
VALIDATE_SIZE(RQVertexAttributeDescription, 0x14);
VALIDATE_OFFSET(RQVertexAttributeDescription, normalized, 0x01);
VALIDATE_OFFSET(RQVertexAttributeDescription, count, 0x04);
VALIDATE_OFFSET(RQVertexAttributeDescription, stride, 0x08);
VALIDATE_OFFSET(RQVertexAttributeDescription, offset, 0x0C);
VALIDATE_OFFSET(RQVertexAttributeDescription, format, 0x10);

// RQBuffer.h:28, size 0x8C. SetAttribute/DisableAttribute/
// operator==/!= were inline in the original header (no
// symbols) and are not reimplemented here.
struct RQVertexBufferDescription {
    RQVertexAttributeDescription attributes[VAT_MAX]; // 0x00
};
VALIDATE_SIZE(RQVertexBufferDescription, 0x8C);

// ImplArrays.cpp:98, size 0x28. Only the layout and the
// declarations ArrayState uses; the bodies are separate
// ledger rows (ctor 0x250BC0, Construct 0x25004C,
// GetCurrentSize 0x250004) and stay external. DecRefCount
// (:123) has no out-of-line symbol: its body is inlined
// into ~ArrayState (TERAMATI).
struct SharedGPUResource {
    int32 referenceCount;              // 0x00
    PreallocatedBuffers* bufferSource; // 0x08
    RQVertexBuffer* vertexGPU;         // 0x10
    RQIndexBuffer* indexGPU;           // 0x18
    ArrayState* firstArray;            // 0x20

    SharedGPUResource(); // external 0x250BC0
    void Construct();    // external 0x25004C
    int32 GetCurrentSize(); // external 0x250004
};
VALIDATE_SIZE(SharedGPUResource, 0x28);
VALIDATE_OFFSET(SharedGPUResource, bufferSource, 0x08);
VALIDATE_OFFSET(SharedGPUResource, vertexGPU, 0x10);
VALIDATE_OFFSET(SharedGPUResource, indexGPU, 0x18);
VALIDATE_OFFSET(SharedGPUResource, firstArray, 0x20);

struct ArrayState {
    void* indexPtr;        // 0x00
    GLenum indexType;      // 0x08
    GLuint indexCount;     // 0x0C
    GLuint indexSize;      // 0x10 (pad 0x14..0x17)
    void* vertexPtr;       // 0x18
    GLuint vertexBuffSize; // 0x20
    GLuint vertexCount;    // 0x24
    GLuint vertexStride;   // 0x28
    GLboolean isCopy;      // 0x2C (pad 0x2D..0x2F)
    SharedGPUResource* GPUresource; // 0x30
    ArrayState* nextGPUArray;       // 0x38
    u_native indexGPUOffset;        // 0x40
    RQVertexBufferDescription desc; // 0x48
    RQVertexState* state;           // 0xD8

    // :183, inline in the original: memset(this, 0, 0xE0).
    ArrayState() { Reset(); }
    ~ArrayState(); // :187
    // :189. Parameter names INFERENSI from the body:
    // skipGPU != 0 returns before any SharedGPUResource is
    // created/linked; shareVertex != 0 keeps the source
    // vertexPtr instead of copying it. BELUM TERBUKTI.
    ArrayState(const ArrayState& src, GLboolean skipGPU,
               GLboolean shareVertex);
    // :191, inline in the original: memset(this, 0, 0xE0).
    // Leaks whatever the object owned (quirk kept).
    void Reset() {
        __builtin_memset((void*)this, 0, sizeof(*this));
    }
    // :195. Returns bool but always false (quirk kept).
    // Second parameter name INFERENSI: true takes the index
    // buffer from `other`, false from this. BELUM TERBUKTI.
    bool SetupVertexState(ArrayState* other,
                          bool indexFromOther);
    void SetupDrawState(); // :196
    void Draw(GLenum mode); // :197
    // :198. Parameter names INFERENSI (start index / count).
    void DrawWithIndex(ArrayState* other, GLenum mode,
                       GLuint startIndex, GLuint count);
};
VALIDATE_SIZE(ArrayState, 0xE0);
VALIDATE_OFFSET(ArrayState, indexPtr, 0x00);
VALIDATE_OFFSET(ArrayState, indexType, 0x08);
VALIDATE_OFFSET(ArrayState, indexCount, 0x0C);
VALIDATE_OFFSET(ArrayState, indexSize, 0x10);
VALIDATE_OFFSET(ArrayState, vertexPtr, 0x18);
VALIDATE_OFFSET(ArrayState, vertexBuffSize, 0x20);
VALIDATE_OFFSET(ArrayState, vertexCount, 0x24);
VALIDATE_OFFSET(ArrayState, vertexStride, 0x28);
VALIDATE_OFFSET(ArrayState, isCopy, 0x2C);
VALIDATE_OFFSET(ArrayState, GPUresource, 0x30);
VALIDATE_OFFSET(ArrayState, nextGPUArray, 0x38);
VALIDATE_OFFSET(ArrayState, indexGPUOffset, 0x40);
VALIDATE_OFFSET(ArrayState, desc, 0x48);
VALIDATE_OFFSET(ArrayState, state, 0xD8);
