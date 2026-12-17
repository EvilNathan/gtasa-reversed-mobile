#pragma once

#include "ControllerConfig.h" // canonical ControlsManager,
                              // CControllerConfigManager::
                              // m_arrJoyButtonState (0x38EC),
                              // CPad::GetPad /
                              // m_bMapPadOneToPadTwo (Pad.h)

// EventFree2 — the 2 ledger symbols of win/event.cpp
// (AttachInputDevices 0x709D38, decl :901; static PadHandler
// 0x709D5C, decl :880), reimplemented in EventFree2.cpp from
// the arm64 disassembly + DWARF + relocations + nm of the
// locked target (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4ed
// c6af11, verified on the merged_jni_libs arm64 copy in
// samptest, read-only). Status: reversed, NOT verified on
// device (verified only by Farhan after a real-device test).
// Claims are TERAMATI unless marked INFERENSI / BELUM
// TERBUKTI.
//
// RsEvent/RsEventStatus/RsInputDeviceType are declared here
// with the DWARF values this TU touches because
// Core/Skeleton.h's RsEvent values are wrong against DWARF
// (see Core/Osw.h) and it has no pad enumerators; do not
// include Skeleton.h together with this header — dedupe by
// fixing Skeleton.h at integration (coordinator, outside
// this worker's files). Type names match the original so
// the mangled symbols are exact.
//
// Behaviour (TERAMATI):
// - AttachInputDevices: RsInputDeviceAttach(rsPAD,
//   PadHandler), result ignored, returns 1 (RwBool) always.
// - PadHandler: only rsPADBUTTONDOWN (31) and
//   rsPADBUTTONUP (32) are handled; anything else returns
//   rsEVENTNOTPROCESSED (2) without touching param. For
//   31/32, param's first int32 is the pad id:
//   CPad::GetPad(pad) is called and its result discarded,
//   then the pad is remapped — if
//   CPad::m_bMapPadOneToPadTwo == 0 the pad becomes pad + 1,
//   otherwise it becomes 1 regardless of the input (csinc
//   quirk). ControlsManager.UpdateJoyButtonState(mappedPad)
//   runs next, then button state bytes
//   m_arrJoyButtonState[mappedPad][0..15] (raw bytes at
//   ControlsManager + 0x38EC + mappedPad * 17; the 17th
//   byte of each row is never read) are reported:
//   - down: 16 UpdateJoyInConfigMenus_ButtonDown(button,
//     mappedPad) calls, i = 0..15, button = state[i] ?
//     i + 1 : 0 — except i = 0, which passes the raw state
//     byte unnormalised (quirk: a byte of 0xAB passes 171,
//     not 1).
//   - up: only 15 UpdateJoyInConfigMenus_ButtonUp(button,
//     mappedPad) calls, i = 1..15 (i = 0 is never reported
//     on up, quirk), button = state[i] ? 0 : i + 1.
//   Both return rsEVENTPROCESSED (1). No bounds checks: a
//   mapped pad outside 0..1 reads past the [2][17] array
//   exactly as in the original (quirk kept).

// skeleton.h enumerators (DWARF TERAMATI); only the values
// this TU touches are named.
enum RsEvent : int32 {
    rsPADBUTTONDOWN = 31,
    rsPADBUTTONUP = 32,
};
enum RsEventStatus : int32 {
    rsEVENTPROCESSED = 1,
    rsEVENTNOTPROCESSED = 2,
};
enum RsInputDeviceType : int32 {
    rsPAD = 2,
};

// skeleton.cpp:369 (0x5D4914), already reversed there;
// declared here for the call. Return is RwBool (int32).
int32 RsInputDeviceAttach(RsInputDeviceType type,
                          RsEventStatus (*handler)(RsEvent,
                                                   void*));

// win/event.cpp:901. Attaches PadHandler as the pad handler
// and returns 1 even if the attach fails (quirk).
int32 AttachInputDevices(); // 0x709D38
