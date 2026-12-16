#pragma once

#include "Vehicle.h" // CAutoPilot layout (size 0xA8, DWARF)

// CAutoPilot — original in Control/autopilot.cpp/.h (DWARF decl
// autopilot.h:27, byte_size 0xA8; ModifySpeed decl line 245).
// Both ledger symbols are reimplemented in AutoPilot.cpp from
// the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...c6af11):
//   ModifySpeed(float)    0x3A68F0 (632 bytes)
//   RemoveOnePathNode()   0x3A6B68 (64 bytes)
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (DWARF/disassembly of the locked build) unless
// marked INFERENSI / BELUM TERBUKTI in AutoPilot.cpp.
//
// The canonical CAutoPilot layout already lives in Vehicle.h
// (it is a CVehicle member at +0x4C0) and is reused here, not
// redefined. Vehicle.h declares ModifySpeed but not
// RemoveOnePathNode, and this batch may not edit Vehicle.h, so
// RemoveOnePathNode is declared/defined through an asm-labelled
// alias carrying the exact original mangled name; callers with
// their own local CAutoPilot declaration (Vehicles/CarCtrl.cpp)
// bind to the same symbol. Dedupe for the coordinator: add
// `void RemoveOnePathNode();` to Vehicle.h's CAutoPilot and
// turn the alias definition into a plain member definition.
//
// Integration conflict: Core/PathFind.h (canonical
// CPathFind/CCarPathLink/ThePaths) cannot be included together
// with Vehicle.h because CarCtrl.h (pulled in by Vehicle.h)
// also defines CNodeAddress/CLinkAddress. AutoPilot.cpp
// therefore reaches ThePaths by its original C symbol and
// declares a layout-identical local CCarPathLink (size 0xE).

void CAutoPilotRemoveOnePathNode(CAutoPilot* self)
    asm("_ZN10CAutoPilot17RemoveOnePathNodeEv"); // 0x3A6B68

// Offsets exercised by the two bodies (TERAMATI, disassembly;
// size and the remaining offsets are validated in Vehicle.h).
VALIDATE_OFFSET(CAutoPilot, TimeToLeaveLink, 0x0C);
VALIDATE_OFFSET(CAutoPilot, TimeToGetToNextLink, 0x10);
VALIDATE_OFFSET(CAutoPilot, OldLink, 0x14);
VALIDATE_OFFSET(CAutoPilot, NewLink, 0x16);
VALIDATE_OFFSET(CAutoPilot, InvertDirOldLink, 0x25);
VALIDATE_OFFSET(CAutoPilot, InvertDirNewLink, 0x26);
VALIDATE_OFFSET(CAutoPilot, OldLane, 0x27);
VALIDATE_OFFSET(CAutoPilot, NewLane, 0x28);
VALIDATE_OFFSET(CAutoPilot, ActualSpeed, 0x38);
VALIDATE_OFFSET(CAutoPilot, aPathNodeList, 0x68);
VALIDATE_OFFSET(CAutoPilot, NumPathNodes, 0x88);
