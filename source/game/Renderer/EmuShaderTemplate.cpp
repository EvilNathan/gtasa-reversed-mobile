#include "EmuShaderTemplate.h"

#include "ImplShader.h" // curAssignedShader (0x891988)

// emu_CustomShaderSet / emu_CustomShaderUniform, reversed
// from libGTASA.so arm64 (locked SHA-256 12527bfd... per
// docs/TARGET.md). Status: reversed, NOT verified on device.
// Quirks of the original are kept and noted inline.

// 0x24807C (48 B). Store order TERAMATI: curCustomShader =
// shader (inlined SetCustomShader, emushader.h:25), then
// curAssignedShader = nullptr, then — only when shader is
// non-null (cbz) — curSelectedShader = shader->shader
// (+0x00). Set(nullptr) leaves curSelectedShader stale
// (quirk kept).
void emu_CustomShaderSet(void* shader) {
    EmuShader* emu = static_cast<EmuShader*>(shader);
    EmuShader::SetCustomShader(emu);
    curAssignedShader = nullptr;
    if (emu)
        EmuShader::curSelectedShader = emu->GetShader();
}

// 0x2480BC (28 B). No null checks (TERAMATI): loads
// shader->shader (+0x00), then tail-calls (br) vtable slot 2
// (+0x10) = RQShader::SetVectorConstant with the int32 and
// float* arguments swapped into (id, data, numVals) order.
// The uint32 id is forwarded bit-for-bit as the enum-typed
// constant ID (callers pass e.g. 20 = SCV_RedGrade).
void emu_CustomShaderUniform(void* shader, uint32 id,
                             int32 numVals, float* data) {
    EmuShader* emu = static_cast<EmuShader*>(shader);
    emu->GetShader()->SetVectorConstant(
        static_cast<RQShaderVectorConstantID>(id), data,
        numVals);
}
