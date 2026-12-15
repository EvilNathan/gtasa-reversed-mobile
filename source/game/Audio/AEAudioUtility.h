#pragma once

#include "../../core/Types.h"

// CAEAudioUtility — original Audio/AEAudioUtility.cpp (decl
// Audio/AEAudioUtility.h:62, size 0x01: static-only class, no
// instance members, no vtable). All 11 ledger symbols are
// reimplemented in AEAudioUtility.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...), 0x46DBD0..0x46DEF8 plus StaticInitialise at
// 0x5591B4 (Audio/AudioEngineInit_overlay.cpp per ledger).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (DWARF/disassembly of the locked build) unless
// marked INFERENSI / BELUM TERBUKTI. gta-reversed PC was used
// as a logic/name reference only.
//
// DWARF types spelled with repo aliases (same ABI/mangling):
// Int32 -> int32, Bool8 -> uint8, Int16 -> int16,
// UInt32 -> uint32, UInt16 -> uint16, uint64 as-is. The
// tAudioEvent* parameter of GetBankAndSound... is spelled
// int32* (tAudioEvent = int32, INFERENSI; cf. AudioEngine.h,
// whose alias is not included here to avoid clashing with
// AEScriptAudioEntity.h's identical alias). Ctor/dtor (DWARF
// decl lines 67/68) have no out-of-line symbol, so both are
// defaulted inline.
//
// m_sfLogLookup is float[50][2] (DWARF decl line 91, BSS
// 0xBAADF8, size 0x190). In this build nothing reads it:
// AudioLog10 tail-calls log10f directly (TERAMATI 0x46DE7C),
// so the table StaticInitialise fills is dead data kept for
// fidelity. Whether some other TU reads it through a raw
// address is BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Audio/AudioEngine.cpp, AEVehicleAudioEntity.cpp,
//   AEPedSpeechAudioEntity.cpp, AEScriptAudioEntity.cpp,
//   AEStreamingChannel.cpp, AEStreamThread.cpp,
//   AEMP3BankLoader.cpp and AEAudioChannel.cpp each define a
//   local minimal CAEAudioUtility; this header cannot be
//   included together with any of them. Signatures agree
//   except GetCurrentTimeInMilliseconds (AEStreamThread.cpp
//   declares uint32, DWARF says uint64 — the original
//   zero-extends a 32-bit OS_TimeMS result, TERAMATI) and
//   ConvertFromBytesToMS (AEMP3BankLoader.cpp declares
//   uint32, DWARF says Int32).
// - Audio/AudioEngine.cpp also asm-labels its m_sfLogLookup
//   extern "_ZN14CAEAudioUtility13m_sfLogLookupE" — wrong
//   length prefix (14 for the 15-char class name), so it
//   does not bind to the real symbol — and duplicates
//   StaticInitialise's body inline in CAudioEngine::
//   Initialise. Both should be replaced by this class.
// - tests/collision_stubs.cpp weak-stubs 10 of the 11
//   symbols below (all but StaticInitialise) plus the
//   wrongly-named _ZN14...m_sfLogLookupE data symbol; the
//   strong definitions in AEAudioUtility.cpp must replace
//   those stubs.

class CVehicle;

class CAEAudioUtility {
public:
    CAEAudioUtility() = default;  // DWARF :67, no symbol
    ~CAEAudioUtility() = default; // DWARF :68, no symbol

    static void StaticInitialise(); // 0x5591B4
    static int32 GetRandomNumberInRange(int32 min, int32 max); // 0x46DBD0
    static float GetRandomNumberInRange(float min, float max); // 0x46DC24
    static uint8 ResolveProbability(float probability);        // 0x46DC60
    // event is tAudioEvent* in DWARF; slot name INFERENSI.
    static uint8 GetBankAndSoundFromScriptSlotAudioEvent(
        int32* event, int32* bank, int32* sound,
        int32 slot);                                        // 0x46DCB0
    static float GetPiecewiseLinear(float x, int16 numPoints,
                                    float (*points)[2]);    // 0x46DD64
    static CVehicle* FindVehicleOfPlayer();                 // 0x46DE00
    static float AudioLog10(float value);                   // 0x46DE64
    static uint64 GetCurrentTimeInMilliseconds();           // 0x46DE80
    // Parameter names INFERENSI (DWARF carries no names).
    static int32 ConvertFromBytesToMS(uint32 bytes,
                                      uint32 sampleRate,
                                      uint16 channels);     // 0x46DE98
    static int32 ConvertFromMSToBytes(uint32 ms,
                                      uint32 sampleRate,
                                      uint16 channels);     // 0x46DEC0

    static float m_sfLogLookup[50][2]; // 0xBAADF8
};

VALIDATE_SIZE(CAEAudioUtility, 0x01);
// No instance members, so no VALIDATE_OFFSET applies; the
// only data member is the static table above (0x190 bytes).
static_assert(sizeof(CAEAudioUtility::m_sfLogLookup) == 0x190,
              "m_sfLogLookup size mismatch");
