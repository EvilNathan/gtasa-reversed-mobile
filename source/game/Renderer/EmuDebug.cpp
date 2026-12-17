#include "EmuDebug.h"

#include "EmuShader.h" // canonical EmuShader::RecompileShaders

// EmuDebug, reversed from libGTASA.so arm64 (locked
// SHA-256 12527bfd...). Status: reversed, NOT verified on
// device. Quirks of the original are kept and noted inline.

// TU globals. Initial values TERAMATI from the .data image
// at 0x852134: 01 01 01 01 01.
uint8 debug_DrawCalls = 1;
uint8 debug_Lighting = 1;
uint8 debug_Texturing = 1;
uint8 debug_AlphaTest = 1;
uint8 debug_BlendDrawing = 1;

void emu_DebugDrawCallsEnabled(uint8 enable) {
    // Raw byte store (strb), no normalisation, and quirk:
    // no RecompileShaders, unlike Lighting/Texturing/
    // AlphaTest below.
    debug_DrawCalls = enable;
}

void emu_DebugLightingEnabled(uint8 enable) {
    // Stored before the tail call, so the recompile
    // observes the new value. No unchanged-value check.
    debug_Lighting = enable;
    EmuShader::RecompileShaders();
}

void emu_DebugTexturingEnabled(uint8 enable) {
    debug_Texturing = enable;
    EmuShader::RecompileShaders();
}

void emu_DebugAlphaTestEnabled(uint8 enable) {
    debug_AlphaTest = enable;
    EmuShader::RecompileShaders();
}

void emu_DebugDrawWhenBlendEnabled(uint8 enable) {
    // Store order as in the original (blend first), and
    // quirk: debug_DrawCalls is forced to 1 even when
    // enable is 0, still without recompiling shaders.
    debug_BlendDrawing = enable;
    debug_DrawCalls = 1;
}
