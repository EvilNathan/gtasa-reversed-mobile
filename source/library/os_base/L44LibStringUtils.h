#pragma once

// L44_os_base (1 function, LIBStringUtils.cpp) + L45_oswrapper
// (3 functions, OSWrapperInt.cpp) — reimplementation from the
// arm64 disassembly/DWARF of libGTASA.so (SHA-256
// ab39a4ce9f3e83ef8a54e7772b42fd86772ab720e30eb4f50ce38fb79a073355).
// Status: reversed, NOT verified on device. Claims are TERAMATI
// (disassembly/nm/relocations/DWARF) unless marked INFERENSI /
// BELUM TERBUKTI.
//
//   OS_ConvertUTF16toUTF8          0x3271F8 (260 B)
//     _Z21OS_ConvertUTF16toUTF8PtPhi
//   GlobalArrayDtor_pointers       0x232464 (128 B)
//     __cxx_global_array_dtor (pointers[4]; batch16, was
//     declaration-only)
//   GlobalArrayDtor_OSWrapperInt   0x2324E4 (128 B)
//     __cxx_global_array_dtor.42
//   GlobalSubI_OSWrapperInt_cpp    0x232564 (748 B)
//     _GLOBAL__sub_I_OSWrapperInt.cpp
//
// shortcut: the globals/ctors touched by the OSWrapperInt global
// constructor are declared here as opaque storage with the exact
// sizes (nm/DWARF) and the exact byte ranges the disassembly
// writes, instead of including canonical OSWrapper headers (none
// reversed yet); upgrade when integrating by including those
// headers and deleting these declarations. Field names inside
// ButtonContainer<N> are BELUM TERBUKTI, so only offsets/widths
// are modelled.

#include <cstddef>
#include <cstdint>

namespace gtasa_lib_l44 {

// ---- L44: LIBStringUtils.cpp ---------------------------------------
// int OS_ConvertUTF16toUTF8(unsigned short* src, unsigned char* dst,
//                           int maxLen)
// Converts a NUL-terminated UTF-16 string to UTF-8 in dst.
// Returns 1 on success, 0 when the next encoded character would
// reach/exceed maxLen (dst is then NUL-terminated at the previous
// offset; no partial character is copied). TERAMATI quirks:
//  - surrogate pairs are NOT combined: each UTF-16 code unit is
//    encoded independently (CESU-8 style, 3 bytes per surrogate);
//  - null or empty src writes dst[0]=0 and returns 1, even when
//    maxLen <= 0; non-empty src with maxLen <= 0 still writes
//    dst[0]=0 and returns 0;
//  - success needs newOffset < maxLen per character, so the final
//    NUL lands at an offset < maxLen.
int OS_ConvertUTF16toUTF8(unsigned short* src, unsigned char* dst,
                          int maxLen)
    asm("_Z21OS_ConvertUTF16toUTF8PtPhi");

// ---- L45: OSWrapperInt.cpp globals ---------------------------------
// AND_TouchPoint[2] Points @ 0x8B4EBC, size 0x38 (DWARF type,
// element size 0x1C). The ctor writes seven int32 per element:
// [-1, -1, 1, 0, 0, 0, 0] (TERAMATI values; field names
// BELUM TERBUKTI).
struct AndTouchPointStorage {
    std::int32_t field[7];
};
static_assert(sizeof(AndTouchPointStorage) == 0x1C, "AND_TouchPoint size");
extern AndTouchPointStorage Points[2] asm("Points");

// OSArray<T*> storage, size 0x10: two int32 + data pointer
// (INFERENSI from the inlined OSArray dtors in the array dtors:
// int32@+0 and int32@+4 zeroed, pointer@+8 freed and zeroed).
struct OSArrayStorage {
    std::int32_t field00; // +0x00
    std::int32_t field04; // +0x04
    void* data;           // +0x08
};
static_assert(sizeof(OSArrayStorage) == 0x10, "OSArray size");
static_assert(offsetof(OSArrayStorage, data) == 0x08, "OSArray data");

// OSArray<LeaderboardQuerySt*> queries @ 0x8B4FF8 (DWARF).
extern OSArrayStorage queries asm("queries");
// OSArray<ZIPFile*> ZIPFile::storageFiles @ 0x8B5010 (DWARF).
extern OSArrayStorage storageFiles asm("_ZN7ZIPFile12storageFilesE");
// OSArray<char*> assetsFiles @ 0x8B6098, internal linkage (DWARF
// linkage name _ZL11assetsFiles).
extern OSArrayStorage assetsFiles asm("_ZL11assetsFiles");

// ButtonContainer<3>[4] pointers @ 0x8B5028, size 480 = 4*0x78
// (DWARF type + nm size). Its OSArray member sits at +0x28
// (TERAMATI from __cxx_global_array_dtor @ 0x232464 disasm,
// batch8; body defined below since batch16).
struct ButtonContainer3Storage {
    char bytes[0x78];
};
static_assert(sizeof(ButtonContainer3Storage) == 0x78, "BC<3> size");
extern ButtonContainer3Storage pointers[4] asm("pointers");

// ButtonContainer<100> keys @ 0x8B5208, size 2152 = 0x868
// (DWARF type + nm size). Its OSArray member sits at +0x1A8
// (INFERENSI from _ZN15ButtonContainerILi100EED2Ev @ 0x336894).
struct ButtonContainer100Storage {
    char bytes[0x868];
};
static_assert(sizeof(ButtonContainer100Storage) == 0x868, "BC<100> size");
extern ButtonContainer100Storage keys asm("keys");

// ButtonContainer<16>[4] gamepads @ 0x8B5A70, size 1568 = 4*0x188
// (DWARF type + nm size). Its OSArray member sits at +0x58
// (TERAMATI from __cxx_global_array_dtor.42 below).
struct ButtonContainer16Storage {
    char bytes[0x188];
};
static_assert(sizeof(ButtonContainer16Storage) == 0x188, "BC<16> size");
extern ButtonContainer16Storage gamepads[4] asm("gamepads");

// ---- external dtors registered with __cxa_atexit -------------------
// _ZN7OSArrayIP18LeaderboardQueryStED2Ev @ 0x33682C.
void OSArrayLeaderboardQuery_dtor(void* self)
    asm("_ZN7OSArrayIP18LeaderboardQueryStED2Ev");
// _ZN7OSArrayIP7ZIPFileED2Ev @ 0x336860.
void OSArrayZIPFile_dtor(void* self) asm("_ZN7OSArrayIP7ZIPFileED2Ev");
// _ZN15ButtonContainerILi100EED2Ev @ 0x336894.
void ButtonContainer100_dtor(void* self)
    asm("_ZN15ButtonContainerILi100EED2Ev");
// _ZN7OSArrayIPcED2Ev @ 0x336FC4.
void OSArrayCharPtr_dtor(void* self) asm("_ZN7OSArrayIPcED2Ev");
// ---- the 3 OSWrapperInt functions ----------------------------------
// __cxx_global_array_dtor @ 0x232464: destroys pointers[3..0];
// per element only the OSArray member at +0x28 is torn down
// (int32@+0x28/+0x2C zeroed, free(ptr@+0x30) if non-null, ptr
// zeroed), mirroring GlobalArrayDtor_OSWrapperInt below
// (batch16; was declaration-only, so no callable rev body
// existed for this ledger row).
void GlobalArrayDtor_pointers();
// __cxx_global_array_dtor.42 @ 0x2324E4: destroys gamepads[3..0];
// per element only the OSArray member at +0x58 is torn down
// (int32@+0x58/+0x5C zeroed, free(ptr@+0x60) if non-null, ptr
// zeroed), in the original interleaved store order.
void GlobalArrayDtor_OSWrapperInt();
// _GLOBAL__sub_I_OSWrapperInt.cpp @ 0x232564: constructs Points,
// queries, ZIPFile::storageFiles, pointers, keys, gamepads and
// assetsFiles (in that order), registering 6 __cxa_atexit dtors.
void GlobalSubI_OSWrapperInt_cpp()
    asm("_GLOBAL__sub_I_OSWrapperInt.cpp");

} // namespace gtasa_lib_l44
