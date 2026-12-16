#include "UserDisplay.h"

// Bodies for CUserDisplay; see UserDisplay.h for the symbol
// map. External dependencies (all already reversed):
// CPlaceName ctor/Init/Process (Core/PlaceName.cpp),
// COnscreenTimer::Init/Process (HUD/OnscreenTimer.cpp) and
// CCurrentVehicle ctor/Init/Process (Core/CurrentVehicle.cpp).
// No other external is touched directly: the CWorld/TheText/
// CHud accesses visible in the original Process body belong to
// the inlined CCurrentVehicle::Process (TERAMATI, see below).
//
// The three statics are defined here, in DWARF declaration /
// original BSS address order (PlaceName 0xBDC5C0, OnscnTimer
// 0xBDC5D0, CurrentVehicle 0xBDC728; TERAMATI, nm). Other TUs
// still reach OnscnTimer (and Game.cpp Init/Process) through
// asm-labelled aliases with the original mangled names; those
// now resolve to the strong definitions here — dedupe those
// aliases when integrating (coordinator, not this worker).

CPlaceName CUserDisplay::PlaceName;
COnscreenTimer CUserDisplay::OnscnTimer;
CCurrentVehicle CUserDisplay::CurrentVehicle;

// 0x504C80 (56 bytes). Order TERAMATI from the disassembly:
//   1. PlaceName zeroed in place — an 8-byte store at +0x00
//      (pNavZone) and a 2-byte store at +0x08 (Timer), i.e.
//      CPlaceName::Init inlined; the padding bytes 0x0A..0x0F
//      are NOT touched (quirk TERAMATI, kept by delegating to
//      CPlaceName::Init, which writes only those two fields).
//   2. OnscnTimer.Init() — real PLT call to
//      _ZN14COnscreenTimer4InitEv with this=&OnscnTimer
//      (TERAMATI, GOT/PLT relocations).
//   3. CurrentVehicle.pCurrentVehicle = nullptr — 8-byte zero
//      store, i.e. CCurrentVehicle::Init inlined.
// Nothing else: no HUD/text state is reset here.
void CUserDisplay::Init() {
    PlaceName.Init();
    OnscnTimer.Init();
    CurrentVehicle.Init();
}

// 0x504CB8 (160 bytes). Order TERAMATI from the disassembly:
//   1. PlaceName.Process() — direct call to 0x504A40 with
//      this=&PlaceName.
//   2. OnscnTimer.Process() — PLT call to
//      _ZN14COnscreenTimer7ProcessEv with this=&OnscnTimer
//      (TERAMATI, GOT/PLT relocations).
//   3. CCurrentVehicle::Process inlined in full: ped =
//      CWorld::Players[CWorld::PlayerInFocus].pPed (stride
//      0x1D8, index unchecked), bInVehicle byte at ped+0x585
//      bit 0 selects ped->m_pMyVehicle (+0x708) or nullptr
//      into CurrentVehicle.pCurrentVehicle, then the vehicle
//      name (model index +0x32 -> CModelInfo::ms_modelInfoPtrs
//      -> m_gameName +0x62 -> TheText.Get) or nullptr is
//      tail-pushed to CHud::SetVehicleName. All of that —
//      including the unchecked index, the null-ped fault, and
//      the flag/pointer inconsistency quirk — lives in
//      CCurrentVehicle::Process already, so delegating keeps
//      it bit-for-bit semantically; no check is added here.
void CUserDisplay::Process() {
    PlaceName.Process();
    OnscnTimer.Process();
    CurrentVehicle.Process();
}
