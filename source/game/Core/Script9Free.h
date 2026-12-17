#pragma once

#include "../Scripts/RunningScript.h" // canonical CRunningScript layout
#include "Vector.h"                   // canonical CVector

// Script9Free — the 2 unmapped game functions of the original
// Control/script9.cpp (ledger source_file_dwarf=
// 'Control/script9.cpp', status != reversed, scope=game),
// reimplemented in Script9Free.cpp from the arm64
// disassembly/DWARF of the locked target (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11,
// verified on the merged_jni_libs copy; the jniLibs copy in
// samptest hashes differently and was NOT used). Status:
// reversed, NOT verified on device. Claims are TERAMATI unless
// marked INFERENSI / BELUM TERBUKTI.
//
// The 2 functions (declared in RunningScript.h):
//   CRunningScript::ProcessCommands1600To1699  0x42627C, 9488 B,
//     script9.cpp:1208 (DWARF decl), switch at line 1436
//   CRunningScript::ProcessCommands1700To1799  0x42878C, 9196 B,
//     script9.cpp:4970 (DWARF decl), switch at line 5222
// Other script9.cpp functions are already reversed in
// Scripts/TheScripts.cpp and are only declared minimally in
// the .cpp where called. _GLOBAL__sub_I_script9.cpp (ledger
// scope=library) is not defined: compiler-generated
// initializer, as in Script12Free/Script10Free; its CRGBA
// colour values (COLMISSIONTUBE 255,0,0,100 / COLMISSIONTORUS
// 255,0,0,255) were read from that initializer and are baked
// into case 1749.
//
// Coordinator notes:
//  - CRunningScript layout/VALIDATE_* are the canonical
//    RunningScript.h ones (size 0x130); new structs mirroring
//    originals in the .cpp carry VALIDATE_SIZE/OFFSET (pool
//    header view, RwV3d, CRect).
//  - External classes are minimal declarations with exact
//    signatures (mangling TERAMATI); dedupe against canonical
//    headers on integration. TheScripts.h cannot be included
//    next to RunningScript.h (placeholder CRunningScript).
//
// Handler contract (TERAMATI): 1600To1699 dispatches
// 1602..1699 (1600/1601 fall out of range); 1700To1799
// dispatches 1700..1799. Out of range returns 0xFF (-1 as
// int8). In-range opcodes returning 0xFF: 1604, 1605, 1609,
// 1624, 1680..1686 and 1720, 1740, 1741, 1747, 1748. In-range
// opcodes with no case return 0 without touching the
// PC/parameters: 1610, 1613, 1617, 1625, 1626, 1638, 1647,
// 1648, 1649, 1653, 1656, 1679, 1692..1697 and 1700, 1702,
// 1734, 1739, 1742, 1780, 1782, 1783, 1785, 1787, 1790, 1792.
// Implemented cases return 0. ScriptParams is the global
// int32 array at 0xA001AC; float parameters are its bit
// patterns unless a case converts (noted per case). Pool
// lookups come in two flavours and both are kept: checked
// (handle < 0 or generation-byte mismatch -> nullptr, which
// several cases then dereference anyway — quirk kept) and
// unchecked (objects + (handle >> 8) * stride, no
// validation, no bounds check on the index either).
