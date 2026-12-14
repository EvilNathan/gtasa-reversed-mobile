#pragma once

#include "../../core/Types.h"

// ES2Shader — original RWMBR/SDK/rq/es2/RQES2.h:151 (DWARF),
// size 0x3F8, derived from RQShader (RQShader.h, size 0x08,
// vtable 7 slots: ~RQShader, deleting dtor, SetVectorConstant,
// SetMatrixConstant, SetBonesConstant, SetColorAttribute,
// Select). All 13 ledger ES2Shader symbols
// (0x2616A0..0x263350, D1/D2 share 0x261B6C) are
// reimplemented in ES2Shader.cpp from the arm64 disassembly of
// the locked target (SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device (verified only
// by Farhan after a real-device test).
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// CONFLICTS / DEDUPE for the coordinator:
// - RQShader, RQVector, RQMatrix, the two constant-ID enums and
//   the ES2*Binding structs are defined here minimally (DWARF
//   layout) because no canonical header defines them yet;
//   Core/TimeCycle.h and Renderer/PostEffects.cpp carry local
//   RQVector copies (arr[4] only) that must not be included
//   together with this header. When RQShader/RQVector/RQMatrix
//   are reversed as their own classes, move them out.
// - ES2VectorBinding::Apply (0x263178) and
//   ES2RQShaderBinding::Setup (0x26151C) are separate ledger
//   classes and stay external here; the binding Set*/Apply44/
//   Apply33 bodies were inline in the original header and are
//   folded into ES2Shader's methods where the disassembly
//   shows them inlined.
// - RenderQueue is only declared (Flush/Process); the queue
//   fields are reached by offset in the .cpp, as in
//   RQTexture.cpp. Field names BELUM TERBUKTI.

// RQShader.h enums, DWARF enumerator values TERAMATI.
enum RQShaderVectorConstantID : int32 {
    SCV_AmbientLightColor = 0,
    SCV_DirLightDiffuseColor = 1,
    SCV_DirLightDirection = 2,
    SCV_DirBackLightDirection = 3,
    SCV_DirLight2DiffuseColor = 4,
    SCV_DirLight2Direction = 5,
    SCV_DirLight3DiffuseColor = 6,
    SCV_DirLight3Direction = 7,
    SCV_MaterialEmissive = 8,
    SCV_MaterialAmbient = 9,
    SCV_MaterialDiffuse = 10,
    SCV_EnvMapCoefficient = 11,
    SCV_CameraPosition = 12,
    SCV_FogDistances = 13,
    SCV_FogColor = 14,
    SCV_ContrastMult = 15,
    SCV_ContrastAdd = 16,
    SCV_DetailTilingFactor = 17,
    SCV_AlphaModulate = 18,
    SCV_ColorInterp = 19,
    SCV_RedGrade = 20,
    SCV_GreenGrade = 21,
    SCV_BlueGrade = 22,
    SCV_WaterSpecs = 23,
    SCV_MAX = 24,
};

enum RQShaderMatrixConstantID : int32 {
    SCM_ProjectionMatrix = 0,
    SCM_ViewMatrix = 1,
    SCM_ObjectMatrix = 2,
    SCM_NormalMatrix = 3,
    SCM_MAX = 4,
};

// RQVector (RQVector.h:11, size 0x10). Ctors were inline in
// the original header (no symbols); bodies INFERENSI from the
// inlined forms in ES2Shader's ctor (value = (1,1,1,1)).
struct RQVector {
    union {
        float arr[4];
        struct { float x, y, z, w; };
        struct { float r, g, b, a; };
    };
    RQVector() : arr{0.0f, 0.0f, 0.0f, 0.0f} {}
    RQVector(float withX, float withY, float withZ, float withW)
        : arr{withX, withY, withZ, withW} {}
};
VALIDATE_SIZE(RQVector, 0x10);

// RQMatrix (RQMatrix.h:8, size 0x44): 16 floats + dirty flag
// at 0x40. Default ctor was inline; TERAMATI inlined in
// ES2Shader's ctor as identity with dirty = true.
struct RQMatrix {
    union {
        float arr[16];
        struct {
            float f11, f21, f31, f41;
            float f12, f22, f32, f42;
            float f13, f23, f33, f43;
            float f14, f24, f34, f44;
        };
    };                  // 0x00
    bool dirty;         // 0x40 (pad 0x41..0x43 uninitialised)
    RQMatrix()
        : arr{1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f,
              0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f},
          dirty(true) {}
};
VALIDATE_SIZE(RQMatrix, 0x44);
VALIDATE_OFFSET(RQMatrix, dirty, 0x40);

// External (0x268FBC, unreversed): compares the 16 floats
// (INFERENSI from SetMatrixConstant's use; dirty not read
// there). Declared, not defined, here.
bool operator!=(const RQMatrix& a, const RQMatrix& b);

// ES2RQShaderBinding (RQES2.h, size 0x08). Inline ctor
// TERAMATI in ES2Shader's ctor: uniformID = -2, isDirty = true.
struct ES2RQShaderBinding {
    int32 uniformID;    // 0x00 (GLint)
    bool isDirty;       // 0x04 (pad 0x05..0x07 uninitialised)
    ES2RQShaderBinding() : uniformID(-2), isDirty(true) {}
    // External 0x26151C: uniformID = glGetUniformLocation(
    // program, name); isDirty untouched (TERAMATI).
    void Setup(uint32 program, const char* name);
};
VALIDATE_SIZE(ES2RQShaderBinding, 0x08);
VALIDATE_OFFSET(ES2RQShaderBinding, isDirty, 0x04);

// ES2VectorBinding (RQES2.h:46, size 0x1C). Inline ctor
// TERAMATI: value = (1,1,1,1), numVals = 4.
struct ES2VectorBinding : ES2RQShaderBinding {
    RQVector value;     // 0x08
    uint32 numVals;     // 0x18
    ES2VectorBinding() : value(1.0f, 1.0f, 1.0f, 1.0f), numVals(4) {}
    // External 0x263178 (own ledger class).
    void Apply(uint32 index);
};
VALIDATE_SIZE(ES2VectorBinding, 0x1C);
VALIDATE_OFFSET(ES2VectorBinding, value, 0x08);
VALIDATE_OFFSET(ES2VectorBinding, numVals, 0x18);

// ES2MatrixBinding (RQES2.h:120, size 0x4C).
struct ES2MatrixBinding : ES2RQShaderBinding {
    RQMatrix value;     // 0x08
};
VALIDATE_SIZE(ES2MatrixBinding, 0x4C);
VALIDATE_OFFSET(ES2MatrixBinding, value, 0x08);

// ES2AttributeVectorBinding (RQES2.h, size 0x14). Inline ctor
// TERAMATI in the TU global ctor: isDirty = true,
// value = (1,1,1,1).
struct ES2AttributeVectorBinding {
    bool isDirty;       // 0x00 (pad 0x01..0x03 uninitialised)
    RQVector value;     // 0x04
    ES2AttributeVectorBinding()
        : isDirty(true), value(1.0f, 1.0f, 1.0f, 1.0f) {}
};
VALIDATE_SIZE(ES2AttributeVectorBinding, 0x14);
VALIDATE_OFFSET(ES2AttributeVectorBinding, value, 0x04);

// RQShader (RQShader.h, size 0x08): abstract; the dtor was
// inline-empty in the original header (no symbol, and
// ES2Shader's dtor makes no base call — TERAMATI).
class RQShader {
public:
    virtual ~RQShader() {}
    virtual void SetVectorConstant(RQShaderVectorConstantID id,
                                   const float* data,
                                   int32 numVals) = 0;
    virtual void SetMatrixConstant(RQShaderMatrixConstantID id,
                                   const float* data) = 0;
    virtual void SetBonesConstant(int32 numBones,
                                  const float* data) = 0;
    virtual void SetColorAttribute(const float* data) = 0;
    virtual void Select() = 0;
};
VALIDATE_SIZE(RQShader, 0x08);

// RenderQueue (RenderQueue.h): only the two methods the
// inlined queue push calls; layout reached by offset in .cpp.
class RenderQueue {
public:
    void Process(); // external 0x2677D4
    void Flush();   // external 0x267878
};

class ES2Shader : public RQShader {
public:
    ES2VectorBinding vBindings[24];   // 0x008
    ES2MatrixBinding mBindings[4];    // 0x2A8
    int32 bonesLocation;              // 0x3D8 (GLint)
    uint32 pixelShader;               // 0x3DC (GLuint)
    bool ownsPixelShader;             // 0x3E0 (pad 0x3E1..0x3E3)
    uint32 vertexShader;              // 0x3E4
    bool ownsVertexShader;            // 0x3E8 (pad 0x3E9..0x3EB)
    uint32 fullProgram;               // 0x3EC
    uint32 flags;                     // 0x3F0 (pad 0x3F4..0x3F7)

    static ES2AttributeVectorBinding aBindings[1];
    static ES2Shader* activeShader;

    // RQES2.h:174. Second argument unused by the callee
    // (TERAMATI); Build passes the GL shader type (INFERENSI,
    // the call sites leave the register unset).
    bool CheckCompile(uint32 shader, uint32 type,
                      const char* source);
    void InitializeAfterCompile();    // RQES2.h:179
    ES2Shader();                      // RQES2.h:182 (weak symbol)
    ~ES2Shader() override;            // RQES2.h:185
    bool Build(const char* pixelSource,
               const char* vertexSource); // RQES2.h:190
    void SetVectorConstant(RQShaderVectorConstantID id,
                           const float* data,
                           int32 numVals) override;
    void SetMatrixConstant(RQShaderMatrixConstantID id,
                           const float* data) override;
    void SetBonesConstant(int32 numBones,
                          const float* data) override;
    void SetColorAttribute(const float* data) override;
    void Select() override;
    void SetActive();                 // RQES2.h:197
};
VALIDATE_SIZE(ES2Shader, 0x3F8);
VALIDATE_OFFSET(ES2Shader, vBindings, 0x008);
VALIDATE_OFFSET(ES2Shader, mBindings, 0x2A8);
VALIDATE_OFFSET(ES2Shader, bonesLocation, 0x3D8);
VALIDATE_OFFSET(ES2Shader, pixelShader, 0x3DC);
VALIDATE_OFFSET(ES2Shader, ownsPixelShader, 0x3E0);
VALIDATE_OFFSET(ES2Shader, vertexShader, 0x3E4);
VALIDATE_OFFSET(ES2Shader, ownsVertexShader, 0x3E8);
VALIDATE_OFFSET(ES2Shader, fullProgram, 0x3EC);
VALIDATE_OFFSET(ES2Shader, flags, 0x3F0);
