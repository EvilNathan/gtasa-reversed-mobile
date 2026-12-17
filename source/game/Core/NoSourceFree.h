#pragma once

// NoSourceFree — the 30 ledger rows with scope=game,
// status != reversed and an empty source_file_dwarf
// (ledger/functions-arm64.csv), reimplemented in
// NoSourceFree.cpp from the arm64 disassembly of the locked
// target (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11,
// verified on the merged_jni_libs copy read; the jniLibs copy
// differs). Status: reversed, NOT verified on device. Claims
// are TERAMATI (symtab/disassembly/relocations of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI. No DWARF
// source file exists for any of the 30, so there is no
// original translation unit to mirror; they live here.
//
// CRT trio (TERAMATI, classic crtbegin shape):
// - __on_dlclose (0x231AA0, 12 bytes):
//   x0 = &__dso_handle (0x852000); tail-branch PLT 0x230740,
//   whose GOT slot 0x849450 relocates to __cxa_finalize@LIBC.
//   I.e. __cxa_finalize(__dso_handle).
// - __atexit_handler_wrapper (0x239F68, 24 bytes): if the
//   argument (x0, the function pointer registered as the
//   __cxa_atexit arg) is non-null, call it. Quirk kept: x0 is
//   not cleared, so the callee receives its own address in
//   x0 (ignored by a void(void) handler).
// - atexit (0x239F80, 24 bytes): x1 = fn, x2 = &__dso_handle,
//   x0 = &__atexit_handler_wrapper; tail-branch PLT 0x226810,
//   GOT 0x8444B8 -> __cxa_atexit@LIBC. Return value is
//   __cxa_atexit's. All three are LOCAL symtab symbols in the
//   original; here the exact names are emitted via asm labels
//   on uniquely-named C++ functions. Linking this file into a
//   host executable therefore interposes libc atexit for that
//   executable — semantically identical (it forwards to
//   __cxa_atexit the same way), but callers/tests should use
//   the NoSourceFree:: aliases explicitly.
//
// The 27 e843419@... symbols (8 bytes each, TERAMATI): each is
// exactly one load/store instruction followed by an
// unconditional branch back into the middle of another
// function, and each has exactly one incoming unconditional
// branch, from the instruction immediately before that
// continuation. I.e. a single instruction displaced
// out-of-line: site X branches to the fragment, the fragment
// executes the load/store with the register state live at X,
// then branches to X+4. INFERENSI: produced by some binary
// rewriting/protection pass (the e843419@ name shape is not a
// compiler symbol); which tool and why is BELUM TERBUKTI.
// Register operands include callee-saved x20/x21/x25/s11 and
// the result is NOT returned in x0/s0 — in situ that is
// exactly right, standalone it clobbers those registers.
// Reimplementation: on aarch64 the exact instruction is
// emitted under the exact (quoted, '@'-containing) symbol
// name — plus the mangled label of the C++ declaration below
// at the same address, because compilers emit unquoted
// references to asm-label names and '@' breaks those —
// followed by ret instead of the branch to X+4 — there
// is no host function to continue into, so continuation
// equivalence standalone is BELUM TERBUKTI / not applicable.
// On non-aarch64 hosts the symbol is a bare ret shim so host
// tests can link and call it; the load/store itself is
// register-level and only meaningful in situ.
//
// Fragment table (addr symbol: instruction; in = sole
// incoming branch site X, cont = X+4 continuation):
// 0x26A2C4 e843419@0046_00000460_24: ldrb w8, [x8, #0x7]; in 0x269000, cont 0x269004 <_ZN9RQTexture8SetAnisoE11RQAnisoMode+0x28>
// 0x33546C e843419@00b4_00000ac6_6bf0: ldr d1, [x8]; in 0x322008, cont 0x32200C <_Z9OS_TimeMSv+0xa4>
// 0x3622E4 e843419@00cc_00000e3e_194: ldr x9, [x9, #0x9b0]; in 0x362004, cont 0x362008 <_ZN12SelectScreen16SettingSelection11HandleInputEPS_f+0x198>
// 0x3E9884 e843419@013b_0000203f_ef0: ldr s1, [x10, #0xb2c]; in 0x3E5004, cont 0x3E5008 <_ZN7CPickup6UpdateEP10CPlayerPedP8CVehiclei+0x554>
// 0x3E988C e843419@013b_0000203f_1eec: ldr x8, [x8, #0x6e8]; in 0x3E6000, cont 0x3E6004 <_ZN7CPickup6UpdateEP10CPlayerPedP8CVehiclei+0x1550>
// 0x3F7510 e843419@0142_000020ae_6858: ldr w9, [x8]; in 0x3F6004, cont 0x3F6008 <_ZN14CRunningScript23ProcessCommands100To199Ei+0x117c>
// 0x3F7518 e843419@0142_000020ae_858: strb wzr, [x8]; in 0x3F0004, cont 0x3F0008 <_ZN15CMissionCleanup7ProcessEv+0x38c>
// 0x403848 e843419@0144_00002132_2e00: ldr x10, [x10]; in 0x402008, cont 0x40200C <_ZN14CRunningScript25ProcessCommands2100To2199Ei+0x248>
// 0x423750 e843419@014d_000021e8_2a6c: ldr x11, [x11, #0x138]; in 0x422004, cont 0x422008 <_ZN14CRunningScript25ProcessCommands1500To1599Ei+0x990>
// 0x42AB7C e843419@014e_000022a9_3d18: ldr w9, [x8, #0x4]; in 0x429004, cont 0x429008 <_ZN14CRunningScript25ProcessCommands1700To1799Ei+0x87c>
// 0x431374 e843419@0154_00002367_3fc: ldrsw x9, [x9]; in 0x431008, cont 0x43100C <_ZN11CTagManager10ResetAlphaEP7CEntity+0x1c>
// 0x44F04C e843419@0163_000026ab_98: ldr x10, [x10, #0xb90]; in 0x44F004, cont 0x44F008 <_ZNK12CEventDanger13CloneEditableEv+0x9c>
// 0x468930 e843419@0176_00002957_19a0: ldr s11, [x10, #0xb74]; in 0x468008, cont 0x46800C <_ZN12CAnimManager12LoadAnimFileEP8RwStreambPA32_Kc+0x8a0>
// 0x49C064 e843419@01a1_00002c28_424: ldrsw x21, [x8]; in 0x49C000, cont 0x49C004 <_ZN11CAudioZones15SwitchAudioZoneEPcb+0x7c>
// 0x4C0D1C e843419@01a7_00002c7d_8168: ldr x11, [x11, #0xe10]; in 0x4A7008, cont 0x4A700C <_ZN4CCam17Process_AimWeaponERK7CVectorfff+0x1508>
// 0x4CEF10 e843419@01af_00002d10_299c: ldr x9, [x9, #0xdb8]; in 0x4CD004, cont 0x4CD008 <_ZN7CEntity6RenderEv+0xe4>
// 0x4EC508 e843419@01c1_00002e57_c94: ldr x20, [x21, #0x200]; in 0x4EC004, cont 0x4EC008 <_ZN10CPlaceable14AllocateMatrixEv+0x30>
// 0x5297AC e843419@01de_00003046_5eec: ldr s1, [x13, #0x148]; in 0x529004, cont 0x529008 <_ZN6CRadar15DrawAreaOnRadarERK5CRectRK5CRGBAb+0x144>
// 0x5837F0 e843419@023d_000035ea_1464: ldr w8, [x9]; in 0x577008, cont 0x57700C <_ZN22CGangWarsSaveStructure9ConstructEv+0x1a4>
// 0x5837F8 e843419@023d_000035ea_460: ldr w8, [x9]; in 0x576004, cont 0x576008 <_ZN29CSimpleVariablesSaveStructure9ConstructEv+0x2c4>
// 0x5C89A0 e843419@0252_00003c34_3458: ldr x20, [x8]; in 0x5C4004, cont 0x5C4008 <_ZN10CPlayerPed21ProcessGroupBehaviourEP4CPad+0x398>
// 0x60886C e843419@0262_00004126_7860: ldr w8, [x8]; in 0x605000, cont 0x605004 <_ZN19CTaskSimpleCarDrive10ProcessPedEP4CPed+0x234>
// 0x608874 e843419@0262_00004126_8860: ldr s1, [x8, #0x190]; in 0x606000, cont 0x606004 <_ZN19CTaskSimpleCarDrive18ProcessHeadBoppingEP4CPedhf+0xa8>
// 0x689748 e843419@027b_00004be1_6c10: ldr x25, [x25, #0x410]; in 0x688004, cont 0x688008 <_ZN5CBike26DoBurstAndSoftGroundRatiosEv+0x2e8>
// 0x696D5C e843419@0286_00004d3f_18a0: ldr x15, [x15, #0x808]; in 0x695004, cont 0x695008 <_ZN5CHeli9PreRenderEv+0xa4>
// 0x6B5F28 e843419@028d_00004ed8_6f78: ldr w20, [x8]; in 0x6AC000, cont 0x6AC004 <_ZN8CVehicle18BladeColSectorListER8CPtrListR9CColModelR7CMatrixsf+0x66c>
// 0x6CF214 e843419@029f_00005073_3b10: ldr x9, [x9, #0x2d8]; in 0x6CF004, cont 0x6CF008 <_ZN5CFont12SetFontStyleEh+0x10>

namespace NoSourceFree {

// 0x231AA0: __cxa_finalize(__dso_handle).
void OnDlclose() asm("__on_dlclose");

// 0x239F68: if (fn) fn(fn) — see x0 quirk above.
void AtexitHandlerWrapper(void (*fn)())
    asm("__atexit_handler_wrapper");

// 0x239F80: __cxa_atexit(wrapper, fn, __dso_handle).
int Atexit(void (*fn)()) asm("atexit");

// 0x26A2C4: ldrb w8, [x8, #0x7]; in 0x269000, cont 0x269004.
void Frag_0046_00000460_24();
// 0x33546C: ldr d1, [x8]; in 0x322008, cont 0x32200C.
void Frag_00b4_00000ac6_6bf0();
// 0x3622E4: ldr x9, [x9, #0x9b0]; in 0x362004, cont 0x362008.
void Frag_00cc_00000e3e_194();
// 0x3E9884: ldr s1, [x10, #0xb2c]; in 0x3E5004, cont 0x3E5008.
void Frag_013b_0000203f_ef0();
// 0x3E988C: ldr x8, [x8, #0x6e8]; in 0x3E6000, cont 0x3E6004.
void Frag_013b_0000203f_1eec();
// 0x3F7510: ldr w9, [x8]; in 0x3F6004, cont 0x3F6008.
void Frag_0142_000020ae_6858();
// 0x3F7518: strb wzr, [x8]; in 0x3F0004, cont 0x3F0008.
void Frag_0142_000020ae_858();
// 0x403848: ldr x10, [x10]; in 0x402008, cont 0x40200C.
void Frag_0144_00002132_2e00();
// 0x423750: ldr x11, [x11, #0x138]; in 0x422004, cont 0x422008.
void Frag_014d_000021e8_2a6c();
// 0x42AB7C: ldr w9, [x8, #0x4]; in 0x429004, cont 0x429008.
void Frag_014e_000022a9_3d18();
// 0x431374: ldrsw x9, [x9]; in 0x431008, cont 0x43100C.
void Frag_0154_00002367_3fc();
// 0x44F04C: ldr x10, [x10, #0xb90]; in 0x44F004, cont 0x44F008.
void Frag_0163_000026ab_98();
// 0x468930: ldr s11, [x10, #0xb74]; in 0x468008, cont 0x46800C.
void Frag_0176_00002957_19a0();
// 0x49C064: ldrsw x21, [x8]; in 0x49C000, cont 0x49C004.
void Frag_01a1_00002c28_424();
// 0x4C0D1C: ldr x11, [x11, #0xe10]; in 0x4A7008, cont 0x4A700C.
void Frag_01a7_00002c7d_8168();
// 0x4CEF10: ldr x9, [x9, #0xdb8]; in 0x4CD004, cont 0x4CD008.
void Frag_01af_00002d10_299c();
// 0x4EC508: ldr x20, [x21, #0x200]; in 0x4EC004, cont 0x4EC008.
void Frag_01c1_00002e57_c94();
// 0x5297AC: ldr s1, [x13, #0x148]; in 0x529004, cont 0x529008.
void Frag_01de_00003046_5eec();
// 0x5837F0: ldr w8, [x9]; in 0x577008, cont 0x57700C.
void Frag_023d_000035ea_1464();
// 0x5837F8: ldr w8, [x9]; in 0x576004, cont 0x576008.
void Frag_023d_000035ea_460();
// 0x5C89A0: ldr x20, [x8]; in 0x5C4004, cont 0x5C4008.
void Frag_0252_00003c34_3458();
// 0x60886C: ldr w8, [x8]; in 0x605000, cont 0x605004.
void Frag_0262_00004126_7860();
// 0x608874: ldr s1, [x8, #0x190]; in 0x606000, cont 0x606004.
void Frag_0262_00004126_8860();
// 0x689748: ldr x25, [x25, #0x410]; in 0x688004, cont 0x688008.
void Frag_027b_00004be1_6c10();
// 0x696D5C: ldr x15, [x15, #0x808]; in 0x695004, cont 0x695008.
void Frag_0286_00004d3f_18a0();
// 0x6B5F28: ldr w20, [x8]; in 0x6AC000, cont 0x6AC004.
void Frag_028d_00004ed8_6f78();
// 0x6CF214: ldr x9, [x9, #0x2d8]; in 0x6CF004, cont 0x6CF008.
void Frag_029f_00005073_3b10();

} // namespace NoSourceFree
