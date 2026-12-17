#pragma once

#include "../../core/Types.h"
#include "../Renderer/RwStringFree.h" // RwChar / RwStringFunctions /
                                      // RwEngineInstance (canonical)

// OsIntf — original RWMBR/SDK/os/mbr/osintf.cpp, both ledger
// functions of that TU reimplemented in OsIntf.cpp from the
// arm64 disassembly/DWARF/relocations of the locked target
// (libGTASA.so SHA-256 12527bfdb63889c02d24366629e808cb446d3
// 54a2b380348bd661da4edc6af11 per docs/TARGET.md; see the hash
// note in OsIntf.cpp). Status: reversed, NOT verified on
// device. Claims are TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Layout: no struct/class is defined by this TU. The only
// storage reached is RwEngineInstance (plain symbol 0x89A358,
// void* in DWARF, badevice.cpp:126) pointing at the RwGlobals
// block (size 0x288, canonical layout in Renderer/RwDevice.h);
// this TU touches only stringFuncs at +0x1D0, slots vecStrcpy
// (+0x10, absolute +0x1E0) and vecStrlen (+0x50, absolute
// +0x220). OsIntf.cpp pins that view with VALIDATE_SIZE /
// VALIDATE_OFFSET; RwStringFunctions itself is pinned in
// RwStringFree.h.
//
// Integration conflicts (do not edit those files here):
// - Renderer/RwImage.cpp declares _rwpathisabsolute locally
//   returning RwBool (= int32, same mangling); replace with
//   this header. tests/test_rw_image.cpp defines a strong
//   fake of it (standalone test only) and
//   tests/collision_stubs.cpp weak-stubs it; the strong
//   definition here wins over the weak stub.

// 0x254A48 (68 B, osintf.cpp:37): int _rwpathisabsolute(const
// RwChar* path). Returns 1 iff path[0] == '\\', or path[0] is
// an ASCII letter and path[1] == ':'; else 0. QUIRKS
// (TERAMATI): '/' is NOT absolute (Windows drive/UNC spelling
// only, so "/etc" -> 0 but "C:" and "\\server" -> 1, "C" -> 0);
// the letter test is ((path[0] & 0xDF) - 'A') & 0xFF <= 0x19
// on the unsigned byte, i.e. exactly A-Z/a-z; an empty string
// reads only path[0] and returns 0, a one-letter string reads
// the NUL at path[1]; a null path is dereferenced unchecked.
int32 _rwpathisabsolute(const RwChar* path);

// 0x254A8C (140 B, osintf.cpp:46): RwChar*
// _rwgetcurrenttime(RwChar* buffer, RwInt32 bufSiz) (bufSiz
// spelled int32 here, same mangling). time(&t) then
// timeString = ctime(&t) (both @LIBC via PLT, time's return
// ignored); if timeString is non-null and
// stringFuncs.vecStrlen(timeString) < (uint32)(bufSiz - 1),
// stringFuncs.vecStrcpy(buffer, timeString) and buffer is
// returned (vecStrcpy's own return is ignored); otherwise
// nullptr is returned and buffer is left untouched. QUIRKS
// (TERAMATI): the comparison is unsigned against bufSiz - 1,
// so bufSiz must be at least strlen + 2 — an exactly-fitting
// buffer (bufSiz == strlen + 1) is rejected, bufSiz == 1
// always fails, but bufSiz <= 0 wraps to a huge threshold and
// the copy proceeds unchecked; RwEngineInstance is
// dereferenced unchecked, but only after the ctime null check
// (a null ctime result returns nullptr without touching it),
// and it is re-read for the vecStrcpy slot after vecStrlen
// returns.
RwChar* _rwgetcurrenttime(RwChar* buffer, int32 bufSiz);
