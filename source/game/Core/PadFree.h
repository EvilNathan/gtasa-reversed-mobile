#pragma once

#include "Pad.h" // CPad/CControllerState canonical layout + VALIDATEs

// PadFree — the 6 free functions of the original Core/Pad.cpp
// not yet reversed (ledger source_file_dwarf='Core/Pad.cpp',
// class='', status != reversed), reimplemented in PadFree.cpp
// from the arm64 disassembly of the locked target (libGTASA.so
// SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11,
// verified). Status: reversed, NOT verified on device. Claims
// are TERAMATI (DWARF/disassembly/relocations of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI. Return types
// are DWARF (bool, except LittleTest void); parameter names are
// INFERENSI from use (no formal-parameter DIEs survive).
//
// NOTE: Pad.cpp already carries inlined copies of DisableHorn /
// PlayerIsEnteringCar / IsPinchZooming at their call sites.
// The standalone bodies below differ from those copies in
// TERAMATI ways (see PadFree.cpp); which form each inlined
// call site really has is BELUM TERBUKTI here and Pad.cpp was
// not touched.

// 0x234F80, size 4. Compiler-generated array destructor for a
// file-scope array in Pad.cpp; the body is a bare `ret`
// (TERAMATI), so the array's elements are trivially
// destructible. Which array it belongs to is BELUM TERBUKTI.
// Declared under an invented C++ name bound to the original
// symbol so the empty body exists with the exact name.
extern "C" void PadFreeGlobalArrayDtor()
    asm("__cxx_global_array_dtor.PadFree");

// 0x4DAD40, size 32, decl Pad.cpp:464, return bool (DWARF).
// (LIB_PointerGetButton(a, b) | 1) == 3, i.e. the raw button
// state is 2 or 3 (TERAMATI orr/cmp/cset).
bool IsPointerDown(uint32 a, uint32 b);

// 0x4DD204, size 152, decl Pad.cpp:2588, return bool (DWARF).
// False with no player vehicle. If the player ped's vehicle
// pointer (+0x708, dereferenced unchecked) is set and the
// player vehicle's type (+0x738) is 3/4/5/6, true. Else true
// if CWorld::Players[0]+0xE0 (remote vehicle, INFERENSI name
// from Pad.cpp) is set, else !CVehicle::IsDriver(veh, ped)
// with FindPlayerPed(-1) called again (TERAMATI).
bool DisableHorn();

// 0x4DD96C, size 100, decl Pad.cpp:2928, return bool (DWARF).
// False if FindPlayerPed(-1) is null; else true iff the task
// manager embedded at ped intelligence (+0x538) + 8 has an
// active task of type 0x2BD or 0x2BC. FindPlayerPed(-1) is
// re-called for each check, unchecked after the first
// (TERAMATI).
bool PlayerIsEnteringCar();

// 0x4DF468, size 244, return bool (DWARF; decl line BELUM
// TERBUKTI). Pinch-zoom on widget 175 (0xAF): false if the
// widget is missing (zoom state untouched); <= 1 touch clears
// the file-scope bZooming flag and returns false; a second
// GetNumTouches() < 2 also returns false (TERAMATI double
// call). Otherwise the widget vtable slot 6 distance is
// compared against fLastDistance: delta = last - current
// must pass +-(RsGlobal width * 0.005f), sign and strictness
// depending on the argument, and fLastDistance only advances
// on a true result or the first zooming frame (TERAMATI).
bool IsPinchZooming(bool zoomIn);

// 0x4E0224, size 20, decl Pad.cpp:4379, return void (DWARF).
// Increments a function-local static counter (symbol
// _ZZ10LittleTestvE4Cunt, TERAMATI) and does nothing else.
void LittleTest();
