// Host tests for EmuDebug (reversed, not device-verified).
// Build: g++ -std=c++17 -O2 tests/test_emu_debug.cpp
//            source/game/Renderer/EmuDebug.cpp
// EmuShader::RecompileShaders is reversed (EmuShader.cpp);
// the weak out-of-line definition below stands in for it
// when that TU is not linked, and yields to it when it is.
// It records each call and the debug_* values it observes,
// proving the store happens before the recompile. No
// libc/libm/std::/new/delete/vtable/typeinfo stubs.
#undef NDEBUG
#include "../source/game/Renderer/EmuDebug.h"
#include "../source/game/Renderer/EmuShader.h"

#include <cstdio>

static int recompileCalls;
static uint8 seenLighting, seenTexturing, seenAlphaTest;

__attribute__((weak)) void EmuShader::RecompileShaders() {
    recompileCalls++;
    seenLighting = debug_Lighting;
    seenTexturing = debug_Texturing;
    seenAlphaTest = debug_AlphaTest;
}

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

static void ResetState() {
    debug_DrawCalls = 1;
    debug_Lighting = 1;
    debug_Texturing = 1;
    debug_AlphaTest = 1;
    debug_BlendDrawing = 1;
    recompileCalls = 0;
    seenLighting = seenTexturing = seenAlphaTest = 0xEE;
}

int main() {
    // Global initial values (.data), before any reset.
    CHECK(debug_DrawCalls == 1);
    CHECK(debug_Lighting == 1);
    CHECK(debug_Texturing == 1);
    CHECK(debug_AlphaTest == 1);
    CHECK(debug_BlendDrawing == 1);

    // DrawCalls: raw byte stored, never normalised, and
    // no shader recompile; other globals untouched.
    ResetState();
    emu_DebugDrawCallsEnabled(0);
    CHECK(debug_DrawCalls == 0);
    emu_DebugDrawCallsEnabled(2);
    CHECK(debug_DrawCalls == 2);
    emu_DebugDrawCallsEnabled(255);
    CHECK(debug_DrawCalls == 255);
    CHECK(recompileCalls == 0);
    CHECK(debug_Lighting == 1 && debug_Texturing == 1 &&
          debug_AlphaTest == 1 && debug_BlendDrawing == 1);

    // Lighting: raw byte, stored before RecompileShaders,
    // recompiled even when the value is unchanged.
    ResetState();
    emu_DebugLightingEnabled(0);
    CHECK(debug_Lighting == 0);
    CHECK(recompileCalls == 1 && seenLighting == 0);
    emu_DebugLightingEnabled(0); // unchanged: still recompiles
    CHECK(recompileCalls == 2 && seenLighting == 0);
    emu_DebugLightingEnabled(7);
    CHECK(debug_Lighting == 7);
    CHECK(recompileCalls == 3 && seenLighting == 7);
    CHECK(debug_DrawCalls == 1 && debug_Texturing == 1 &&
          debug_AlphaTest == 1 && debug_BlendDrawing == 1);

    // Texturing: same shape.
    ResetState();
    emu_DebugTexturingEnabled(0);
    CHECK(debug_Texturing == 0);
    CHECK(recompileCalls == 1 && seenTexturing == 0);
    emu_DebugTexturingEnabled(255);
    CHECK(debug_Texturing == 255);
    CHECK(recompileCalls == 2 && seenTexturing == 255);
    CHECK(debug_DrawCalls == 1 && debug_Lighting == 1 &&
          debug_AlphaTest == 1 && debug_BlendDrawing == 1);

    // AlphaTest: same shape.
    ResetState();
    emu_DebugAlphaTestEnabled(0);
    CHECK(debug_AlphaTest == 0);
    CHECK(recompileCalls == 1 && seenAlphaTest == 0);
    emu_DebugAlphaTestEnabled(3);
    CHECK(debug_AlphaTest == 3);
    CHECK(recompileCalls == 2 && seenAlphaTest == 3);
    CHECK(debug_DrawCalls == 1 && debug_Lighting == 1 &&
          debug_Texturing == 1 && debug_BlendDrawing == 1);

    // DrawWhenBlend quirk: debug_DrawCalls forced to 1
    // unconditionally (even when disabling), raw blend
    // byte, and still no recompile.
    ResetState();
    debug_DrawCalls = 0;
    emu_DebugDrawWhenBlendEnabled(0);
    CHECK(debug_BlendDrawing == 0);
    CHECK(debug_DrawCalls == 1);
    debug_DrawCalls = 42;
    emu_DebugDrawWhenBlendEnabled(9);
    CHECK(debug_BlendDrawing == 9);
    CHECK(debug_DrawCalls == 1);
    CHECK(recompileCalls == 0);
    CHECK(debug_Lighting == 1 && debug_Texturing == 1 &&
          debug_AlphaTest == 1);

    if (failures == 0)
        std::printf("test_emu_debug: all checks passed\n");
    return failures ? 1 : 0;
}
