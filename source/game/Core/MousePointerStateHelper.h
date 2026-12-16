#pragma once

#include "Pad.h" // CMouseControllerState (canonical layout, reused)

// CMousePointerStateHelper — Core/Pad.cpp in the original (DWARF
// Pad.h:68, byte_size 0x02, no vtable). The single ledger symbol
// GetMouseSetUp 0x4DAD28 is reimplemented in
// MousePointerStateHelper.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256 12527bfd...c6af11,
// verified before starting). Status: reversed, NOT yet verified
// on device (verified only after Farhan's real-device test).
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Layout (TERAMATI, DWARF Pad.h:83-84): two public bool members,
// m_bLeftAndRightInverted at 0x00 and m_bUpAndDownInverted at
// 0x01. The global instance MousePointerStateHelper sits at
// 0xC1DE3C with symbol size 2 (.bss, TERAMATI); it is declared
// below and defined in the .cpp. MenuManager's raw byte +1 is
// therefore m_bUpAndDownInverted (INFERENSI from the offset).
//
// DWARF also declares a ctor (Pad.h:71), Init (:72),
// GetLeftAndRightInverted (:74), GetUpAndDownInverted (:75),
// SetLeftAndRightInverted(bool) (:76) and
// SetUpAndDownInverted(bool) (:77), but none of them has a
// symbol in the locked build or a ledger row (TERAMATI, nm), so
// they were inline and/or eliminated (INFERENSI). They are not
// declared here: their bodies are BELUM TERBUKTI (Init especially
// must not be guessed), and GetMouseSetUp does not use them.
//
// CONFLICT/integration note for the coordinator (outside this
// worker's 3 files): ControllerConfig.cpp and MenuManager.cpp
// still reach GetMouseSetUp / the global through asm-labelled
// raw declarations, tests/test_controller_config.cpp and
// tests/test_menu_manager.cpp define strong stubs for the
// global, and tests/collision_stubs.cpp has weak stubs for both
// symbols. Linking MousePointerStateHelper.cpp next to the
// strong test stubs will duplicate MousePointerStateHelper;
// those stubs (and the raw declarations) should be dropped in
// favour of this header when CMakeLists.txt gains the .cpp and
// its test. The weak collision stubs are harmless.

class CMousePointerStateHelper {
public:
    bool m_bLeftAndRightInverted; // 0x00
    bool m_bUpAndDownInverted;    // 0x01

    // 0x4DAD28 (24 bytes), Pad.cpp:412. Returns a zeroed
    // CMouseControllerState by value (sret in x8 on arm64);
    // `this` and both inverted flags are never read (TERAMATI).
    CMouseControllerState GetMouseSetUp();
};

VALIDATE_SIZE(CMousePointerStateHelper, 0x02);
VALIDATE_OFFSET(CMousePointerStateHelper, m_bLeftAndRightInverted, 0x00);
VALIDATE_OFFSET(CMousePointerStateHelper, m_bUpAndDownInverted, 0x01);

// The one global instance, libGTASA+0xC1DE3C (size 2, .bss).
extern CMousePointerStateHelper MousePointerStateHelper
    asm("MousePointerStateHelper");
