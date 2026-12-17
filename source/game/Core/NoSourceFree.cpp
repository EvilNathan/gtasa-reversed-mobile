#include "NoSourceFree.h"

// NoSourceFree — see the header for the full table and
// labels. Status: reversed, NOT verified on device.

extern "C" {
// Provided by crtbegin in the original (LOCAL OBJECT
// __dso_handle @ 0x852000) and by the host CRT in tests;
// only its address is used, as the __cxa_atexit/__cxa_finalize
// DSO cookie.
extern char __dso_handle;
int __cxa_atexit(void (*func)(void*), void* arg, void* dso);
void __cxa_finalize(void* dso);
}

namespace NoSourceFree {

void OnDlclose() { // 0x231AA0
    __cxa_finalize(&__dso_handle);
}

void AtexitHandlerWrapper(void (*fn)()) { // 0x239F68
    if (fn)
        // Quirk: x0 still holds fn itself at the blr.
        reinterpret_cast<void (*)(void*)>(fn)(
            reinterpret_cast<void*>(fn));
}

int Atexit(void (*fn)()) { // 0x239F80
    return __cxa_atexit(
        reinterpret_cast<void (*)(void*)>(&AtexitHandlerWrapper),
        reinterpret_cast<void*>(fn), &__dso_handle);
}

} // namespace NoSourceFree

// The 27 displaced-instruction fragments. aarch64: the exact
// original instruction under the exact symbol name, then ret
// (original: b X+4 back into the host function; see header).
// Other hosts: bare ret shim under the exact name.
#if defined(__aarch64__)
#define NSF_FRAG(sym, mangled, insn)                            \
    asm(".globl \"" sym "\"\n"                               \
        ".type \"" sym "\", %function\n"                     \
        ".globl " mangled "\n"                                 \
        ".type " mangled ", %function\n"                       \
        "\"" sym "\":\n"                                     \
        mangled ":\n" insn "\n"                               \
        "ret\n"                                                \
        ".size \"" sym "\", . - \"" sym "\"\n"             \
        ".size " mangled ", . - " mangled "\n")
#else
#define NSF_FRAG(sym, mangled, insn)                            \
    asm(".globl \"" sym "\"\n"                               \
        ".type \"" sym "\", @function\n"                     \
        ".globl " mangled "\n"                                 \
        ".type " mangled ", @function\n"                       \
        "\"" sym "\":\n"                                     \
        mangled ":\n"                                          \
        "ret\n"                                                \
        ".size \"" sym "\", . - \"" sym "\"\n"             \
        ".size " mangled ", . - " mangled "\n")
#endif

NSF_FRAG("e843419@0046_00000460_24", "_ZN12NoSourceFree21Frag_0046_00000460_24Ev", "ldrb w8, [x8, #0x7]"); // 0x26A2C4, in 0x269000, cont 0x269004
NSF_FRAG("e843419@00b4_00000ac6_6bf0", "_ZN12NoSourceFree23Frag_00b4_00000ac6_6bf0Ev", "ldr d1, [x8]"); // 0x33546C, in 0x322008, cont 0x32200C
NSF_FRAG("e843419@00cc_00000e3e_194", "_ZN12NoSourceFree22Frag_00cc_00000e3e_194Ev", "ldr x9, [x9, #0x9b0]"); // 0x3622E4, in 0x362004, cont 0x362008
NSF_FRAG("e843419@013b_0000203f_ef0", "_ZN12NoSourceFree22Frag_013b_0000203f_ef0Ev", "ldr s1, [x10, #0xb2c]"); // 0x3E9884, in 0x3E5004, cont 0x3E5008
NSF_FRAG("e843419@013b_0000203f_1eec", "_ZN12NoSourceFree23Frag_013b_0000203f_1eecEv", "ldr x8, [x8, #0x6e8]"); // 0x3E988C, in 0x3E6000, cont 0x3E6004
NSF_FRAG("e843419@0142_000020ae_6858", "_ZN12NoSourceFree23Frag_0142_000020ae_6858Ev", "ldr w9, [x8]"); // 0x3F7510, in 0x3F6004, cont 0x3F6008
NSF_FRAG("e843419@0142_000020ae_858", "_ZN12NoSourceFree22Frag_0142_000020ae_858Ev", "strb wzr, [x8]"); // 0x3F7518, in 0x3F0004, cont 0x3F0008
NSF_FRAG("e843419@0144_00002132_2e00", "_ZN12NoSourceFree23Frag_0144_00002132_2e00Ev", "ldr x10, [x10]"); // 0x403848, in 0x402008, cont 0x40200C
NSF_FRAG("e843419@014d_000021e8_2a6c", "_ZN12NoSourceFree23Frag_014d_000021e8_2a6cEv", "ldr x11, [x11, #0x138]"); // 0x423750, in 0x422004, cont 0x422008
NSF_FRAG("e843419@014e_000022a9_3d18", "_ZN12NoSourceFree23Frag_014e_000022a9_3d18Ev", "ldr w9, [x8, #0x4]"); // 0x42AB7C, in 0x429004, cont 0x429008
NSF_FRAG("e843419@0154_00002367_3fc", "_ZN12NoSourceFree22Frag_0154_00002367_3fcEv", "ldrsw x9, [x9]"); // 0x431374, in 0x431008, cont 0x43100C
NSF_FRAG("e843419@0163_000026ab_98", "_ZN12NoSourceFree21Frag_0163_000026ab_98Ev", "ldr x10, [x10, #0xb90]"); // 0x44F04C, in 0x44F004, cont 0x44F008
NSF_FRAG("e843419@0176_00002957_19a0", "_ZN12NoSourceFree23Frag_0176_00002957_19a0Ev", "ldr s11, [x10, #0xb74]"); // 0x468930, in 0x468008, cont 0x46800C
NSF_FRAG("e843419@01a1_00002c28_424", "_ZN12NoSourceFree22Frag_01a1_00002c28_424Ev", "ldrsw x21, [x8]"); // 0x49C064, in 0x49C000, cont 0x49C004
NSF_FRAG("e843419@01a7_00002c7d_8168", "_ZN12NoSourceFree23Frag_01a7_00002c7d_8168Ev", "ldr x11, [x11, #0xe10]"); // 0x4C0D1C, in 0x4A7008, cont 0x4A700C
NSF_FRAG("e843419@01af_00002d10_299c", "_ZN12NoSourceFree23Frag_01af_00002d10_299cEv", "ldr x9, [x9, #0xdb8]"); // 0x4CEF10, in 0x4CD004, cont 0x4CD008
NSF_FRAG("e843419@01c1_00002e57_c94", "_ZN12NoSourceFree22Frag_01c1_00002e57_c94Ev", "ldr x20, [x21, #0x200]"); // 0x4EC508, in 0x4EC004, cont 0x4EC008
NSF_FRAG("e843419@01de_00003046_5eec", "_ZN12NoSourceFree23Frag_01de_00003046_5eecEv", "ldr s1, [x13, #0x148]"); // 0x5297AC, in 0x529004, cont 0x529008
NSF_FRAG("e843419@023d_000035ea_1464", "_ZN12NoSourceFree23Frag_023d_000035ea_1464Ev", "ldr w8, [x9]"); // 0x5837F0, in 0x577008, cont 0x57700C
NSF_FRAG("e843419@023d_000035ea_460", "_ZN12NoSourceFree22Frag_023d_000035ea_460Ev", "ldr w8, [x9]"); // 0x5837F8, in 0x576004, cont 0x576008
NSF_FRAG("e843419@0252_00003c34_3458", "_ZN12NoSourceFree23Frag_0252_00003c34_3458Ev", "ldr x20, [x8]"); // 0x5C89A0, in 0x5C4004, cont 0x5C4008
NSF_FRAG("e843419@0262_00004126_7860", "_ZN12NoSourceFree23Frag_0262_00004126_7860Ev", "ldr w8, [x8]"); // 0x60886C, in 0x605000, cont 0x605004
NSF_FRAG("e843419@0262_00004126_8860", "_ZN12NoSourceFree23Frag_0262_00004126_8860Ev", "ldr s1, [x8, #0x190]"); // 0x608874, in 0x606000, cont 0x606004
NSF_FRAG("e843419@027b_00004be1_6c10", "_ZN12NoSourceFree23Frag_027b_00004be1_6c10Ev", "ldr x25, [x25, #0x410]"); // 0x689748, in 0x688004, cont 0x688008
NSF_FRAG("e843419@0286_00004d3f_18a0", "_ZN12NoSourceFree23Frag_0286_00004d3f_18a0Ev", "ldr x15, [x15, #0x808]"); // 0x696D5C, in 0x695004, cont 0x695008
NSF_FRAG("e843419@028d_00004ed8_6f78", "_ZN12NoSourceFree23Frag_028d_00004ed8_6f78Ev", "ldr w20, [x8]"); // 0x6B5F28, in 0x6AC000, cont 0x6AC004
NSF_FRAG("e843419@029f_00005073_3b10", "_ZN12NoSourceFree23Frag_029f_00005073_3b10Ev", "ldr x9, [x9, #0x2d8]"); // 0x6CF214, in 0x6CF004, cont 0x6CF008
