#pragma once

#include <cstdint>

#include "HookRegistry.h"

namespace gtarev {

// Minimal arm64 inline hook: overwrite the first 16 bytes with
//   LDR X16, #8 ; BR X16 ; <8-byte absolute address>
// and keep the overwritten bytes in a trampoline that jumps back.
//
// shortcut: refuses functions whose first 16 bytes contain PC-relative
// instructions (ADR/ADRP, B/BL, B.cond, CBZ/CBNZ, TBZ/TBNZ, LDR literal),
// because relocating those needs a real instruction relocator.
// Upgrade to ShadowHook if/when a needed function is refused.
inline bool IsPcRelativeArm64(std::uint32_t insn) {
    const std::uint32_t op = insn & 0x9F000000u;
    if (op == 0x10000000u || op == 0x90000000u) return true; // ADR / ADRP
    if ((insn & 0x7C000000u) == 0x14000000u) return true;    // B / BL
    if ((insn & 0xFF000010u) == 0x54000000u) return true;    // B.cond
    if ((insn & 0x7E000000u) == 0x34000000u) return true;    // CBZ / CBNZ
    if ((insn & 0x7E000000u) == 0x36000000u) return true;    // TBZ / TBNZ
    if ((insn & 0x3B000000u) == 0x18000000u) return true;    // LDR literal
    return false;
}

inline void EncodeAbsoluteJumpArm64(std::uint32_t out[4], std::uintptr_t target) {
    out[0] = 0x58000050u; // LDR X16, #8
    out[1] = 0xD61F0200u; // BR X16
    out[2] = static_cast<std::uint32_t>(target & 0xFFFFFFFFu);
    out[3] = static_cast<std::uint32_t>(target >> 32);
}

class InlineHookBackendArm64 : public IHookBackend {
public:
    bool Install(HookEntry& entry) override;
    bool Remove(HookEntry& entry) override;
};

} // namespace gtarev
