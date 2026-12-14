#pragma once

#include "ES2Shader.h" // RQShader, RQMatrix, RQVector, enums

// EmuShader — original RWMBR/SDK/gl2toes2/emushader.h:12
// (DWARF), size 0x20, no vtable. All 12 ledger EmuShader
// symbols (0x252D60..0x253F4C, C1/C2 and D1/D2 alias pairs)
// are reimplemented in EmuShader.cpp from the arm64
// disassembly of the locked target (SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device (verified only
// by Farhan after a real-device test).
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// CONFLICTS / DEDUPE for the coordinator:
// - RQShader/RQMatrix/RQVector and the constant-ID enums are
//   reused from Renderer/ES2Shader.h (canonical for now).
// - The free functions emu_CustomShaderSet/emu_CustomShader-
//   Uniform (emushader.h, 0x24807C/0x2480BC) are separate
//   ledger rows, not part of this class, and stay external.
// - EmuLight/EmuLightType are only forward-used in the .cpp
//   (layout offsets TERAMATI, total size BELUM TERBUKTI);
//   when that class is reversed, move it to its own header.
// - Globals curAssignedShader, ShaderClosetInitialized,
//   curShaderStateFlags, curEmulatorStateFlags,
//   emu_InternalBlendEnabled, detailTilingFactor, waterVars,
//   colorInterp, DirectionalLightColourFromDay, RQCaps and
//   renderQueue are declared external in the .cpp only.

class EmuShader {
public:
    static EmuShader* curCustomShader;   // emushader.h:19
    static RQShader* curSelectedShader;  // emushader.h:20

    // emushader.h:25. Inline in the original header (no
    // symbol); body INFERENSI from the name/member.
    static void SetCustomShader(EmuShader* shader) {
        curCustomShader = shader;
    }
    static void AssignShader(bool force);      // :32
    static void RecompileShaders();            // :37
    EmuShader(const char* pixelSource,
              const char* vertexSource);       // :40
    void Select(bool force);                   // :43
    // :45/:49, inline in the original (no symbols); bodies
    // INFERENSI.
    RQShader* GetShader() const { return shader; }
    uint32 GetFlags() const { return programFlags; }
    EmuShader(uint32 flags);                   // :95
    ~EmuShader();                              // :98

protected:
    void Recompile();                          // :58
    static void EvaluateRenderFlags();         // :63
    static void ReevaluateLightingFlags(bool force); // :68

public: // protected in the original; public here so
        // VALIDATE_OFFSET can name the members
    RQShader* shader;      // 0x00 (:71)
    bool ownsShader;       // 0x08 (:72, pad 0x09..0x0B)
    uint32 programFlags;   // 0x0C (:75)
    uint32 pCodeHash;      // 0x10 (:78)
    uint32 vCodeHash;      // 0x14 (:79)
    EmuShader* nextShader; // 0x18 (:87)

    static EmuShader* ShaderCloset[256]; // :90
};
VALIDATE_SIZE(EmuShader, 0x20);
VALIDATE_OFFSET(EmuShader, shader, 0x00);
VALIDATE_OFFSET(EmuShader, ownsShader, 0x08);
VALIDATE_OFFSET(EmuShader, programFlags, 0x0C);
VALIDATE_OFFSET(EmuShader, pCodeHash, 0x10);
VALIDATE_OFFSET(EmuShader, vCodeHash, 0x14);
VALIDATE_OFFSET(EmuShader, nextShader, 0x18);
