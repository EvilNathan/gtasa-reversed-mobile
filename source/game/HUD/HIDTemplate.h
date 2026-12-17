#pragma once

#include "HID.h"               // canonical CHID (do not redefine)
#include "../Core/Vector.h"    // CVector

// Free functions whose ledger source_file_dwarf is exactly
// AndNSight/C:/Projects/GTASANew/Code/FrontEnd/HID.h and which
// were still unmapped (17 rows for that file: 14 CHID rows
// already reversed in HID.cpp, these 3 unmapped; TERAMATI,
// ledger filter). The DWARF file is HID.h only because the
// first inlined call in each body comes from there
// (CHID::SetDeadFrames HID.h:288, CHID::GetInstanceIndex
// HID.h:293; TERAMATI, llvm-dwarfdump --lookup): the bodies
// live in FrontEnd/MobileMenuImpl.cpp (Menu_SwitchOffToGame,
// call line 413) and Core/player.cpp (FindPlayerPed /
// FindPlayerCentreOfWorldForMap, call line 1600).
// Reimplemented in HIDTemplate.cpp from the arm64 disassembly
// of the locked target (libGTASA.so SHA-256 12527bfd...c6af11;
// the copy read has the same symbol addresses/sizes but a
// different file hash, see worker report). Status: reversed,
// NOT yet verified on device. Claims are TERAMATI unless
// marked INFERENSI / BELUM TERBUKTI.
//
//   Menu_SwitchOffToGame()              0x3682F0, 244 B
//   FindPlayerPed(int32)                0x4EFAE0,  76 B
//   FindPlayerCentreOfWorldForMap(int32) 0x4F05A8, 280 B
//
// Behaviour / quirks kept (TERAMATI, disassembly):
// - Menu_SwitchOffToGame: if CHID::m_pInstance[0] is non-null
//   (slot 0 literally, not currentInstanceIndex) it sets
//   CHID::m_nDeadFrames = 1. A function-local static
//   bInitWidgets (0x8BEAF6) gates a one-time
//   CTouchInterface::CreateAll(). Then, in order:
//   CPad::GetPad(0)->Clear(false, true),
//   ->ClearKeyBoardHistory(), ->ClearMouseHistory(),
//   CTimer::EndUserPause(), CTimer::Update(),
//   SaveTelemetry(), GetPad(0)->JustOutOfFrontEnd = 1,
//   GetPad(0)->LastTimeTouched = 0,
//   GetPad(1)->LastTimeTouched = 0 (pad 1 gets nothing else),
//   GetPad(0)->DisablePlayerControls =
//   oldDisablePlayerControls (file static 0x8BEAF4, defined in
//   MobileMenuImplFree.cpp), and finally
//   CRenderer::ms_lodDistScale = 0.875f +
//   MobileSettings::settings[MS_DrawDistance].value * 0.875f
//   * 0.01f (settings+0x60 = entry 2 value, 0x28 stride;
//   the int->float conversion and fmadd order are as read).
//   GetPad is re-called for every access, never cached.
// - FindPlayerPed: if CHID::currentInstanceIndex == 1 the
//   argument is ignored and CWorld::Players[1].pPed is
//   returned; otherwise the slot is player < 0 ?
//   CWorld::PlayerInFocus : player, with no bounds check.
//   Return type CPed* is INFERENSI (repo-wide declaration;
//   mangling does not encode it).
// - FindPlayerCentreOfWorldForMap: same slot selection for
//   the existence check (Players[slot].pPed null -> return
//   (0,0,0) without touching anything else). The entity whose
//   position is returned is then chosen asymmetrically: the
//   currentInstanceIndex==1 forcing does NOT apply to the
//   later lookups, which use player < 0 ? PlayerInFocus :
//   player. Priority: TheCamera if
//   CCarCtrl::bCarsGeneratedAroundCamera, else
//   Players[idx].pRemoteVehicle (+0xE0) if set, else
//   Players[PlayerInFocus].pPed->m_pMyVehicle (+0x708) when
//   that ped exists and its bInVehicle flag (byte +0x585
//   bit 0, CPedFlags word 0 bit 8) is set, else
//   Players[idx].pPed (dereferenced unchecked: null there
//   crashes in the original when the slot ped was non-null).
//   Position is CPlaceable::m_pMat ? matrix translation
//   (+0x30) : m_transform.m_translate (+0x08), then
//   CEntryExitManager::GetPositionRelativeToOutsideWorld
//   adjusts it in place before returning.

class CPed;

void Menu_SwitchOffToGame();                    // 0x3682F0
CPed* FindPlayerPed(int32 player);              // 0x4EFAE0
CVector FindPlayerCentreOfWorldForMap(int32 player); // 0x4F05A8

VALIDATE_SIZE(CVector, 0xC);
VALIDATE_SIZE(CHID, 0x8);
