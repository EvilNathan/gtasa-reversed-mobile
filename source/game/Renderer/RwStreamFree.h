#pragma once

#include "RwMemory.h" // RwBool / RwError / RwFreeList /
                      // RwModuleInfo / RwEngineInstance and
                      // RwFreeListCreateAndPreallocateSpace /
                      // RwFreeListDestroy (canonical), plus
                      // RwMemoryFunctions via Core/Osw.h

#include <cstddef>

// RwStreamFree free functions — original
// RWMBR/SDK/src/plcore/bastream.cpp. All 9 ledger symbols of
// that TU (0x2806B8..0x280ED8) are reimplemented in
// RwStreamFree.cpp from the arm64 disassembly + DWARF of the
// locked target (libGTASA.so SHA-256 12527bfd...c6af11,
// verified before starting). Status: reversed, NOT yet
// verified on device (verified only by Farhan after a
// real-device test). Claims are TERAMATI (DWARF/disassembly/
// nm/relocations of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// No canonical complete RwStream header exists in the repo
// yet: other headers only forward-declare RwStream (and
// Animation/AnimManager.h forward-declares the two enums,
// which is compatible with the definitions below), so the
// bastream.h layouts are defined here. RwBool/RwError/
// RwFreeList/RwModuleInfo/RwEngineInstance are reused from
// RwMemory.h/RwWorldObj.h, not duplicated. Engine state is
// reached through RwEngineInstance at the TERAMATI RwGlobals
// offsets +0x178 fileFuncs, +0x248 memoryFuncs, +0x268
// memoryAlloc, +0x270 memoryFree (full RwGlobals layout in
// RwDevice.h, which cannot be included next to RwWorldObj.h
// — dedupe at integration).
//
// TU statics (TERAMATI via nm/DWARF, defined in the .cpp):
// _rwStreamFreeListBlockSize (0x85AC64, .data init 16),
// _rwStreamFreeListPreallocBlocks (0x85AC68, .data init 1),
// _rwStreamFreeList (0x89A8D8, RwFreeList in-place storage),
// streamModule (0x89A910, RwModuleInfo, split .0/.1 in the
// binary). The module globals slot at RwEngineInstance +
// streamModule.globalsOffset holds the RwFreeList*.
//
// Quirks preserved (TERAMATI, details in RwStreamFree.cpp):
// - _rwStreamInitialize stores type/accessType/rwOwned
//   before validating anything and never touches
//   RwStream.position; a null stream returns null silently.
//   rwSTREAMFILE only checks rwftell(pData) != -1 (access
//   unvalidated); rwSTREAMFILENAME fopen failure and the
//   ftell failure return null with NO error set. Memory
//   WRITE ignores pData entirely (position/nSize/memBlock
//   zeroed); APPEND starts at pData->length.
// - ModuleOpen uses the RwEngineInstance global, not the
//   instance argument (returned verbatim, null on free-list
//   failure); ModuleClose ignores its offset/size arguments,
//   destroys the stored list if non-null, decrements
//   numInstances unconditionally and leaves the slot stale.
// - RwStreamOpen frees the allocation again when
//   initialize fails — including freeing nullptr when the
//   allocation itself failed.
// - Memory read clamps to the available bytes and reports
//   RwError{1, _rwerror(5)} (pluginID 1, unlike every other
//   error here); memory write grows by max(length, 0x200)
//   in a single realloc and reports the growth amount, not
//   the new size, on realloc failure. position > nSize
//   wraps the available count and skips the grow entirely.
// - File read returns the short count either way; feof
//   picks _rwerror(5) over _rwerror(0x8000001A). File skip
//   failure with feof clear returns null with no error.
//   Skip of 0 returns the stream without validating type.
// - Close: rwSTREAMFILE never fcloses; memory close-out
//   writes position (not nSize) into RwMemory.length and
//   only when pData is non-null and access != READ; the
//   custom close callback's return is ignored; an invalid
//   type reports _rwerror(0xE), returns 0 and does not
//   free even an rwOwned stream.
//
// Integration conflicts (do not edit those files from here):
// - Renderer/MultiTexEffect.h defines RwStreamType /
//   RwStreamAccessType with the same DWARF values; do not
//   include it next to this header until deduped.
// - Animation/AnimManager.h declares RwStreamClose
//   returning bool (DWARF: RwBool; same mangling) and
//   RwBinary.cpp / others redeclare RwStreamRead/Write/
//   Skip locally; replace with an include of this header.
// - Core/Skeleton.cpp carries a local partial
//   RwFileFunctions; the complete layout below supersedes
//   it. Collision/ColStore.h forward-declares
//   `class RwStream` (struct here).
// - tests/collision_stubs.cpp may weak-stub some of these
//   names; the strong definitions here win where linked.
//
// BELUM TERBUKTI: signatures of the unused RwFileFunctions
// slots (rwfexist/rwfgets/rwfputs/rwfflush, kept void*);
// exact source spelling of the inlined error-report macro.

// bastream.h:36 (DWARF values TERAMATI).
enum RwStreamType : int32 {
    rwNASTREAM = 0,
    rwSTREAMFILE = 1,
    rwSTREAMFILENAME = 2,
    rwSTREAMMEMORY = 3,
    rwSTREAMCUSTOM = 4,
    rwSTREAMTYPEFORCEENUMSIZEINT = 2147483647,
};

// bastream.h:53 (DWARF values TERAMATI).
enum RwStreamAccessType : int32 {
    rwNASTREAMACCESS = 0,
    rwSTREAMREAD = 1,
    rwSTREAMWRITE = 2,
    rwSTREAMAPPEND = 3,
    rwSTREAMACCESSTYPEFORCEENUMSIZEINT = 2147483647,
};

// bastream.h:70 RwStreamMemory (DWARF size 0x10).
struct RwStreamMemory {
    uint32 position; // 0x00
    uint32 nSize;    // 0x04
    uint8* memBlock; // 0x08
};
VALIDATE_SIZE(RwStreamMemory, 0x10);
VALIDATE_OFFSET(RwStreamMemory, nSize, 0x4);
VALIDATE_OFFSET(RwStreamMemory, memBlock, 0x8);

// bastream.h:81 RwStreamFile (DWARF size 0x08).
union RwStreamFile {
    void* fpFile;        // 0x00
    const void* constfpFile; // 0x00
};
VALIDATE_SIZE(RwStreamFile, 0x8);
VALIDATE_OFFSET(RwStreamFile, constfpFile, 0x0);

// bastream.h:96 custom stream callbacks (DWARF signatures).
using rwCustomStreamFnClose = RwBool (*)(void* data);
using rwCustomStreamFnRead = uint32 (*)(void* data, void* buffer,
                                        uint32 length);
using rwCustomStreamFnWrite = RwBool (*)(void* data,
                                         const void* buffer,
                                         uint32 length);
using rwCustomStreamFnSkip = RwBool (*)(void* data, uint32 offset);

// bastream.h:114 RwStreamCustom (DWARF size 0x28).
struct RwStreamCustom {
    rwCustomStreamFnClose sfnclose; // 0x00
    rwCustomStreamFnRead sfnread;   // 0x08
    rwCustomStreamFnWrite sfnwrite; // 0x10
    rwCustomStreamFnSkip sfnskip;   // 0x18
    void* data;                     // 0x20
};
VALIDATE_SIZE(RwStreamCustom, 0x28);
VALIDATE_OFFSET(RwStreamCustom, sfnread, 0x8);
VALIDATE_OFFSET(RwStreamCustom, sfnwrite, 0x10);
VALIDATE_OFFSET(RwStreamCustom, sfnskip, 0x18);
VALIDATE_OFFSET(RwStreamCustom, data, 0x20);

// bastream.h:128 RwStreamUnion (DWARF size 0x28).
union RwStreamUnion {
    RwStreamMemory memory; // 0x00
    RwStreamFile file;     // 0x00
    RwStreamCustom custom; // 0x00
};
VALIDATE_SIZE(RwStreamUnion, 0x28);
VALIDATE_OFFSET(RwStreamUnion, file, 0x0);
VALIDATE_OFFSET(RwStreamUnion, custom, 0x0);

// bastream.h:148 RwStream (DWARF size 0x40; position is
// never written by this TU).
struct RwStream {
    RwStreamType type;             // 0x00
    RwStreamAccessType accessType; // 0x04
    int32 position;                // 0x08
    uint8 pad0C[0x10 - 0x0C];
    RwStreamUnion Type; // 0x10
    RwBool rwOwned;     // 0x38
    uint8 pad3C[0x40 - 0x3C];
};
VALIDATE_SIZE(RwStream, 0x40);
VALIDATE_OFFSET(RwStream, accessType, 0x4);
VALIDATE_OFFSET(RwStream, position, 0x8);
VALIDATE_OFFSET(RwStream, Type, 0x10);
VALIDATE_OFFSET(RwStream, rwOwned, 0x38);

// bamemory.h:161 RwMemory (DWARF size 0x10): the pData
// block for rwSTREAMMEMORY open/close. Note the member
// order differs from RwStreamMemory.
struct RwMemory {
    uint8* start;  // 0x00
    uint32 length; // 0x08
    uint8 pad0C[0x10 - 0x0C];
};
VALIDATE_SIZE(RwMemory, 0x10);
VALIDATE_OFFSET(RwMemory, length, 0x8);

// bafsys.h:137 RwFileFunctions (DWARF size 0x58), reached
// at RwEngineInstance + 0x178. Only the slots this TU calls
// are typed (signatures TERAMATI from the call sites and
// Es2BaFsys.h); the rest stay void*.
struct RwFileFunctions {
    void* rwfexist; // 0x00
    void* (*rwfopen)(const char* name,
                     const char* access);       // 0x08
    int32 (*rwfclose)(void* stream);            // 0x10
    std::size_t (*rwfread)(void* ptr, std::size_t size,
                           std::size_t nmemb,
                           void* stream);       // 0x18
    std::size_t (*rwfwrite)(const void* ptr, std::size_t size,
                            std::size_t nmemb,
                            void* stream);      // 0x20
    void* rwfgets;                              // 0x28
    void* rwfputs;                              // 0x30
    int32 (*rwfeof)(void* stream);              // 0x38
    int32 (*rwfseek)(void* stream, long offset,
                     int32 whence);             // 0x40
    void* rwfflush;                             // 0x48
    int32 (*rwftell)(void* stream);             // 0x50
};
VALIDATE_SIZE(RwFileFunctions, 0x58);
VALIDATE_OFFSET(RwFileFunctions, rwfopen, 0x8);
VALIDATE_OFFSET(RwFileFunctions, rwfclose, 0x10);
VALIDATE_OFFSET(RwFileFunctions, rwfread, 0x18);
VALIDATE_OFFSET(RwFileFunctions, rwfwrite, 0x20);
VALIDATE_OFFSET(RwFileFunctions, rwfeof, 0x38);
VALIDATE_OFFSET(RwFileFunctions, rwfseek, 0x40);
VALIDATE_OFFSET(RwFileFunctions, rwftell, 0x50);

// ---- bastream.cpp API (addresses TERAMATI) -------------------
// Stores both values verbatim into the TU statics used by
// the next _rwStreamModuleOpen.
void RwStreamSetFreeListCreateParams(
    int32 blockSize, int32 numBlocksToPrealloc); // 0x2806B8
// Creates the stream free list (entrySize 0x40, alignment
// 4, in-place storage) into the module globals slot;
// returns instance, or nullptr if creation failed.
void* _rwStreamModuleOpen(void* instance, int32 offset,
                          int32 size); // 0x2806CC
// Destroys the stored free list if non-null and decrements
// numInstances unconditionally; returns instance.
void* _rwStreamModuleClose(void* instance, int32 offset,
                           int32 size); // 0x280754
// Fills stream from pData per type/access (see quirks
// above); returns stream or nullptr.
RwStream* _rwStreamInitialize(RwStream* stream, RwBool rwOwned,
                              RwStreamType type,
                              RwStreamAccessType accessType,
                              const void* pData); // 0x2807A8
// Bytes read; short file/memory reads report an error but
// still return the count actually read.
uint32 RwStreamRead(RwStream* stream, void* buffer,
                    uint32 length); // 0x28091C
// Stream on success, nullptr on failure (error reported
// except for a custom callback returning 0).
RwStream* RwStreamWrite(RwStream* stream, const void* buffer,
                        uint32 length); // 0x280A84
// Stream on success (including offset 0 for any type),
// nullptr on failure.
RwStream* RwStreamSkip(RwStream* stream,
                       uint32 offset); // 0x280C40
// RwBool result per type (see quirks); frees the stream
// through the module free list when rwOwned.
RwBool RwStreamClose(RwStream* stream, void* pData); // 0x280D24
// Allocates from the module free list and initializes with
// rwOwned 1; nullptr on failure (allocation freed again).
RwStream* RwStreamOpen(RwStreamType type,
                       RwStreamAccessType accessType,
                       const void* pData); // 0x280E44
