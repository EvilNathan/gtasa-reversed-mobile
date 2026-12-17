#include "EmuTextureUsage.h"

// EmuTextureUsage, reversed from libGTASA.so arm64 (locked
// SHA-256 12527bfd...). Status: reversed, NOT verified on
// device. Quirks of the original are kept and noted inline.

namespace emuext { // external symbols, original names
extern uint32 curShaderStateFlags asm("curShaderStateFlags");
} // namespace emuext

// TU globals. Initial values TERAMATI from the .data image
// at 0x8521A8: 01 01 00 00 00 00 00 41.
bool emu_TrilinearEnabled = true;
bool emu_4444Conversion = true;
float detailTilingFactor = 8.0f;

void emu_TexturingSetTrilinear(uint8 enable) {
    // Any nonzero byte is true (tst/cset ne).
    emu_TrilinearEnabled = enable != 0;
}

void emu_TexturingSetEnhancedDetail(uint8 enable) {
    if (enable != 0)
        emuext::curShaderStateFlags |= 0x800;
    else
        emuext::curShaderStateFlags &= ~0x800u;
}

uint8 emu_TexturingGetEnhancedDetail() {
    return (emuext::curShaderStateFlags >> 11) & 1;
}

void emu_TextureSetDetailTexture(void* tex, uint32 tiling) {
    if (!tex) {
        // Quirk: detailTilingFactor is left untouched.
        emuext::curShaderStateFlags &= ~0x10000u;
        return;
    }
    // Stored before the virtual calls, as in the original:
    // Select/SetWrap observe the detail bit already set.
    emuext::curShaderStateFlags |= 0x10000;
    RQTexture* texture = static_cast<RQTexture*>(tex);
    texture->Select(1); // vtable +0x30
    texture->SetWrap(WM_Repeat, WM_Repeat); // vtable +0x18
    // Unsigned conversion (ucvtf), then / 10.0f.
    detailTilingFactor = (float)tiling / 10.0f;
}

void emu_TexturingSet4444Conversion(uint8 enable) {
    // Quirk: only exactly 1 is true (cmp/cset eq), unlike
    // emu_TexturingSetTrilinear above.
    emu_4444Conversion = enable == 1;
}

uint8 emu_TexturingGet4444Conversion() {
    return emu_4444Conversion ? 1 : 0;
}
