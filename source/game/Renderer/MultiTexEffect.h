#pragma once

#include "RpMatFx.h" // canonical RwBool/RwError/RwStream fwd
#include "../Peds/ClothesBuilder.h" // canonical RwLLLink

// RpMTEffect multi-texture effect dictionaries — original
// RWMBR/SDK/plugin/matfx/multiTexEffect.cpp (29 ledger
// functions, 0x258574..0x259788), reimplemented in
// MultiTexEffect.cpp from the arm64 disassembly + DWARF of
// the locked target (libGTASA.so SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device (verified
// only by Farhan after a real-device test). Claims are
// TERAMATI (DWARF/disassembly of the locked build) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// Layouts (TERAMATI, DWARF multiTexEffect.h): RpMTEffect
// 0x38 {platformID 0x00, refCount 0x04, name[32] 0x08,
// dictLink 0x28}; RpMTEffectDict 0x20 {effectList 0x00,
// dictListLink 0x10}; rpMTEffectGlobals 0x30 {dictList
// 0x00, currentDict 0x10, pathSize 0x18, path 0x20,
// scratchMem 0x28} inside RwGlobals at
// RwEngineInstance + _rpMultiTextureModule.globalsOffset
// (module global 0x8945C4, multiTex.cpp's). The static
// EffectRegEntries[9] (0x8945D0, 0x28 each) and DummyDict
// (0x894738) stay file-static in the .cpp.
//
// Quirks (TERAMATI, kept as-is):
// - RegisterPlatform / stream paths index
//   EffectRegEntries[platformID] with no bounds check
//   (only 9 entries; platform IDs 10..13 overrun), and
//   streamGetSize/streamWrite call the callback with no
//   null check (destroy does check).
// - AddEffect on an already-linked effect whose refCount
//   drops to 0 destroys/frees it, then still links the
//   freed effect into the new dict and refCount++s it
//   (wrapping through DictRemoveEffect's extra decrement
//   back to 0). DictStreamRead then destroys it again.
// - DictRemoveEffect never clears dictLink: removing
//   twice re-unlinks and decrements refCount again.
// - _rpMTEffectOpen path-alloc failure destroys DummyDict
//   but leaves the DummyDict static dangling; Close only
//   destroys DummyDict if it is still in dictList, other
//   dicts are left linked.
// - SetPath realloc stores pathSize = len+1, not the
//   allocated 2*(len+1)+0x20, so growth reallocs again.
// - RpMTEffectFind searches only currentDict when one is
//   set (other dicts skipped), else all dicts, then loads
//   "<path><name>" (strncat 31) from a file stream.
// - RpMTEffectWrite returns the effect itself (non-null)
//   when the file stream cannot be opened.
// - DictStreamRead reads the chunk length into a 4-byte
//   stack count; EffectStreamRead strncpy(name, buf, 31)
//   with no explicit terminator store.
//
// CONFLICTS / DEDUPE for the coordinator:
// - RwLinkList below duplicates RwClump.h/RwWorldObj.h and
//   RwModuleInfo duplicates RwWorldObj.h (same DWARF
//   layouts); RwStreamType/RwStreamAccessType are only
//   forward-declared in Animation/AnimManager.h. Including
//   those next to this header is a redefinition until
//   deduped. RwLLLink/RwBool/RwError are reused, not
//   duplicated (RpMatFx.h + ClothesBuilder.h).
// - tests/collision_stubs.cpp may weak-stub some of these
//   names; the strong definitions here win where linked.
//
// BELUM TERBUKTI: exact source spelling of the inlined
// list/alloc-error helpers; RwGlobals string/memory fn
// names at +0x1E0..+0x258 (offsets TERAMATI, names
// INFERENSI); chunk-type names for 0x20/0x21.

// batype.h:259 (DWARF values TERAMATI; note the original
// FORCEENUMSIZEINT spelling).
enum RwPlatformID : int32 {
    rwID_PCD3D7 = 1,
    rwID_PCOGL = 2,
    rwID_MAC = 3,
    rwID_PS2 = 4,
    rwID_XBOX = 5,
    rwID_GAMECUBE = 6,
    rwID_SOFTRAS = 7,
    rwID_PCD3D8 = 8,
    rwID_PCD3D9 = 9,
    rwID_ES2_DXT = 10,
    rwID_ES2_PVR = 11,
    rwID_ES2_ATC = 12,
    rwID_ES2_UNC = 13,
    rwPLATFROMIDFORCEENUMSIZEINT = 2147483647,
};

// bastream.h (DWARF values TERAMATI).
enum RwStreamType : int32 {
    rwNASTREAM = 0,
    rwSTREAMFILE = 1,
    rwSTREAMFILENAME = 2,
    rwSTREAMMEMORY = 3,
    rwSTREAMCUSTOM = 4,
    rwSTREAMTYPEFORCEENUMSIZEINT = 2147483647,
};
enum RwStreamAccessType : int32 {
    rwNASTREAMACCESS = 0,
    rwSTREAMREAD = 1,
    rwSTREAMWRITE = 2,
    rwSTREAMAPPEND = 3,
    rwSTREAMACCESSTYPEFORCEENUMSIZEINT = 2147483647,
};

// batypes.h RwLinkList (DWARF size 0x10).
struct RwLinkList {
    RwLLLink link; // 0x00
};
VALIDATE_SIZE(RwLinkList, 0x10);
VALIDATE_OFFSET(RwLinkList, link, 0x0);

// balibtyp.h:131 RwModuleInfo (DWARF size 0x08).
struct RwModuleInfo {
    int32 globalsOffset; // 0x00
    int32 numInstances;  // 0x04
};
VALIDATE_SIZE(RwModuleInfo, 0x8);
VALIDATE_OFFSET(RwModuleInfo, numInstances, 0x4);

// multiTexEffect.h:95 (DWARF size 0x38).
struct RpMTEffect {
    RwPlatformID platformID; // 0x00 (0 = dummy)
    uint32 refCount;         // 0x04
    char name[32];           // 0x08
    RwLLLink dictLink;       // 0x28
};
VALIDATE_SIZE(RpMTEffect, 0x38);
VALIDATE_OFFSET(RpMTEffect, refCount, 0x4);
VALIDATE_OFFSET(RpMTEffect, name, 0x8);
VALIDATE_OFFSET(RpMTEffect, dictLink, 0x28);

// multiTexEffect.h:79 (DWARF size 0x20).
struct RpMTEffectDict {
    RwLinkList effectList; // 0x00
    RwLLLink dictListLink; // 0x10
};
VALIDATE_SIZE(RpMTEffectDict, 0x20);
VALIDATE_OFFSET(RpMTEffectDict, dictListLink, 0x10);

// multiTex.h rpMTEffectGlobals (DWARF size 0x30).
struct rpMTEffectGlobals {
    RwLinkList dictList;        // 0x00
    RpMTEffectDict* currentDict; // 0x10
    int32 pathSize;             // 0x18
    char* path;                 // 0x20
    char* scratchMem;           // 0x28
};
VALIDATE_SIZE(rpMTEffectGlobals, 0x30);
VALIDATE_OFFSET(rpMTEffectGlobals, currentDict, 0x10);
VALIDATE_OFFSET(rpMTEffectGlobals, pathSize, 0x18);
VALIDATE_OFFSET(rpMTEffectGlobals, path, 0x20);
VALIDATE_OFFSET(rpMTEffectGlobals, scratchMem, 0x28);

// Platform callbacks (multiTexEffect.h; typedef names
// rpMTEffect*CallBack in DWARF).
using rpMTEffectStreamReadCallBack =
    RpMTEffect* (*)(RwStream* stream, RwPlatformID platformID,
                    uint32 version, uint32 length);
using rpMTEffectStreamWriteCallBack =
    const RpMTEffect* (*)(const RpMTEffect* effect,
                          RwStream* stream);
using rpMTEffectStreamGetSizeCallBack =
    int32 (*)(const RpMTEffect* effect);
using rpMTEffectDestroyCallBack = void (*)(RpMTEffect* effect);

// multiTex.cpp's module info (0x8945C4, unmangled).
extern RwModuleInfo _rpMultiTextureModule
    asm("_rpMultiTextureModule");

// ---- the 29 multiTexEffect.cpp functions --------------------

RwBool _rpMTEffectSystemInit(); // 0x258574
RwBool _rpMTEffectRegisterPlatform( // 0x25859C
    RwPlatformID platformID,
    rpMTEffectStreamReadCallBack streamRead,
    rpMTEffectStreamWriteCallBack streamWrite,
    rpMTEffectStreamGetSizeCallBack streamGetSize,
    rpMTEffectDestroyCallBack destroy);
RwBool _rpMTEffectOpen();              // 0x2585C4
RpMTEffectDict* RpMTEffectDictCreate(); // 0x258778
void RpMTEffectDictDestroy(RpMTEffectDict* dict); // 0x258804
RwBool _rpMTEffectClose();             // 0x258890
RpMTEffect* _rpMTEffectInit(RpMTEffect* effect,
                            RwPlatformID platformID); // 0x2589A0
RpMTEffectDict* RpMTEffectDictAddEffect( // 0x258A0C
    RpMTEffectDict* dict, RpMTEffect* effect);
const char* RpMTEffectSetPath(const char* path); // 0x258AD0
char* RpMTEffectGetPath();                       // 0x258BD4
uint32 RpMTEffectDictStreamGetSize( // 0x258BF8
    const RpMTEffectDict* dict);
uint32 RpMTEffectStreamGetSize(const RpMTEffect* effect); // 0x258C88
const RpMTEffectDict* RpMTEffectDictStreamWrite( // 0x258CD4
    const RpMTEffectDict* dict, RwStream* stream);
const RpMTEffect* RpMTEffectStreamWrite( // 0x258E2C
    const RpMTEffect* effect, RwStream* stream);
RpMTEffectDict* RpMTEffectDictStreamRead(RwStream* stream); // 0x258F28
RpMTEffect* RpMTEffectStreamRead(RwStream* stream);         // 0x25917C
void RpMTEffectDestroy(RpMTEffect* effect);                 // 0x259288
RpMTEffect* RpMTEffectDictRemoveEffect(RpMTEffect* effect);  // 0x2592E4
RwBool RpMTEffectDictForAllDictionaries( // 0x25936C
    RpMTEffectDict* (*callBack)(RpMTEffectDict* dict, void* data),
    void* data);
const RpMTEffectDict* RpMTEffectDictForAllEffects( // 0x2593D8
    const RpMTEffectDict* dict,
    RpMTEffect* (*callBack)(RpMTEffect* effect, void* data),
    void* data);
RpMTEffect* RpMTEffectAddRef(RpMTEffect* effect); // 0x25942C
RpMTEffect* RpMTEffectDictFindNamedEffect(        // 0x25943C
    const RpMTEffectDict* dict, const char* name);
RpMTEffectDict* RpMTEffectDictSetCurrent( // 0x2594A8
    RpMTEffectDict* dict);
RpMTEffectDict* RpMTEffectDictGetCurrent(); // 0x2594CC
RpMTEffect* RpMTEffectCreateDummy();        // 0x2594F0
RpMTEffect* RpMTEffectSetName(RpMTEffect* effect,
                              char* name); // 0x259564
RpMTEffect* RpMTEffectFind(char* name);    // 0x2595A0
const RpMTEffect* RpMTEffectWrite(const RpMTEffect* effect); // 0x25972C
char* RpMTEffectGetName(RpMTEffect* effect);                 // 0x259780
