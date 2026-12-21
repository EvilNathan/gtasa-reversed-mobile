#pragma once

#include "../Core/CdStreamOsw.h" // OSFileDataArea/OSFileAccessType
                                 // (canonical OSFile.h enums, DWARF)
#include "../Core/GenericGameStorage.h" // ms_Slots (GetSlot inlined)
#include "../Core/PcSave.h" // C_PcSave, PcSaveHelper

// CloudSavesFree — free functions of original
// FrontEnd/CloudSaves.cpp. All 10 ledger symbols of that file
// (all unmapped) reimplemented in CloudSavesFree.cpp from the
// arm64 disassembly at 0x341C1C..0x342384 of the locked target
// (libGTASA.so SHA-256 12527bfd...c6af11, verified before
// starting). Status: reversed, NOT verified on device.
// Claims TERAMATI (DWARF/disassembly/relocations/nm) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// NOTE (integration/dedupe, coordinator):
// - PcSave.cpp, MenuManager.cpp, SelectScreen.cpp, SaveScreen.cpp,
//   SaveSelectScreen.cpp, StartGameScreen.cpp and Osw.cpp carry
//   local asm-labelled/plain declarations of IsSCCloudAvailable,
//   SaveGameToSCCloud, NewSCCloudSaveAvailable,
//   SCCloudSaveStateUpdate and UpdateCloudSaves; this header's
//   declarations mangle identically and can replace them.
// - OS_TimeMS is declared uint32 here (DWARF "unsigned int",
//   ANDTiming.cpp:87); MainFree.h/TelemetryFree.h declare the
//   same symbol int32, so those headers cannot share a TU with
//   this one until deduped. Return type does not mangle.
// - OS_FileOpen is declared int32 here (FileMgr.cpp/PcSave.cpp
//   convention); CdStreamOsw.cpp declares it returning
//   OSFileError. Same TU restriction as above.
// - The cloud*/scmainUpdate functions are undefined imports in
//   the locked build (Social Club backend, ScCloud.h); they have
//   C linkage (no mangling in relocations) and their signatures
//   are INFERENSI from the call sites in this TU.

// cloudMod (ScCloud.h:33, typedef :39, DWARF byte_size 0xC1).
struct cloudMod {
    bool IsModified; // 0x00
    char Path[128];  // 0x01
    char Date[64];   // 0x81
};
VALIDATE_SIZE(cloudMod, 0xC1);
VALIDATE_OFFSET(cloudMod, IsModified, 0x00);
VALIDATE_OFFSET(cloudMod, Path, 0x01);
VALIDATE_OFFSET(cloudMod, Date, 0x81);

// Globals of FrontEnd/CloudSaves.cpp (DWARF type/decl line and
// nm address/size TERAMATI; .bss zero-init unless noted).
extern bool TempSignIn;              // :8,   0x8BE550
extern int32 NextCheckTime;          // :9,   0x8BE554
extern int32 CloudSaveState;         // :80,  0x8BE558
extern cloudMod myCloudSaves[2];     // :101, 0x8BE568
extern const char* cloudFilename[2]; // :103, 0x85DDD0 (.data:
                                     // "SaveGame0.save",
                                     // "SaveGame1.save")
extern bool isWatching;              // :119, 0x8BE6EA

// Owned elsewhere (undefined in the locked build, byte global;
// GameScreen.cpp reads it the same way).
extern bool hasTouchScreen;

// The 10 free functions (DWARF decl lines in the .cpp).
bool IsSCCloudAvailable(); // 0x341C1C
bool IsSCCloudFree();      // 0x341C7C
void SaveSCCloudGameToDisk(int32 SlotNum, void* pSaveData,
                           int32 nBytes); // 0x341C98
void UpdateCloudSaves();                  // 0x341D34
void WriteCloudInfo();                    // 0x341E14
void AddSCCloudWatch();                   // 0x341E64
bool NewSCCloudSaveAvailable(int32 slot); // 0x341F3C
void SaveGameToSCCloud(int32 SlotNum, const char* saveGameData,
                       int32 filesize);   // 0x341FDC
void OS_ApplicationPreinit();             // 0x342008
void SCCloudSaveStateUpdate();            // 0x342058

// External platform/SC layer (TERAMATI PLT/relocations;
// signatures INFERENSI from use where not DWARF).
bool IsSCSignedIn();     // undefined import, PLT 0x22DAF0
uint32 OS_TimeMS();      // 0x321F68, DWARF unsigned int
int32 OS_FileOpen(OSFileDataArea area, void** file,
                  const char* name,
                  OSFileAccessType access); // 0x31B7CC
int32 OS_FileRead(void* file, void* data, int32 size);  // 0x31C190
int32 OS_FileWrite(void* file, const void* data,
                   int32 size);                        // 0x31C548
int32 OS_FileClose(void* file);                        // 0x31C04C
int32 OS_ServiceAppCommand(const char* cmd,
                           const char* arg); // 0x333150
void SetupDataDownload();                    // 0x352698, reversed
                                             // in MobileMenuFree.cpp
void* AND_GetJNIFunc();                      // 0x332678, DWARF void*
void SetJNEEnvFunc(void* (*func)()); // undefined import _Z13SetJNEEnvFuncPFPvvE (TERAMATI dynsym; void*(*)(void*) mangled PFpvS_E = stub BSS, akar crash OS_ApplicationPreinit batch53)
int32 OS_GetDeviceInfo(int32 index);         // 0x321584

extern "C" {
// Social Club cloud backend (ScCloud.h, undefined imports).
void* cloudGetBufferPtr();
int32 cloudGetBufferLen();
void cloudGetFree();
bool cloudIsBusy();
bool cloudStartDownload(const char* filename);
void cloudStartCheckMod(const char* filename);
void cloudStartUpload(const char* filename, const char* mimeType,
                      const char* data, int32 size);
cloudMod* cloudModFind(const char* filename);
void cloudModReset(const char* filename);
void cloudModAddWatch(const char* filename);
void scmainUpdate();
} // extern "C"
