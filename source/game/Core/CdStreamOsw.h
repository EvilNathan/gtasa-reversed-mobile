#pragma once

#include "../../core/Types.h"

// CdStreamOsw — IOP/cdstream/eecdstream_osw.cpp in the
// original. All 17 ledger free functions of that TU
// (0x38A900..0x38B080) reimplemented in CdStreamOsw.cpp from
// the arm64 disassembly/DWARF/relocations of the locked
// target (libGTASA.so SHA-256 12527bfd...c6af11, verified
// before starting). Status: reversed, NOT verified on
// device. Claims are TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Integration conflicts (coordinator, outside this worker's
// 3 files): the OS* void* aliases below are also aliased in
// Audio/AEAudioHardware.h, Audio/AEStreamThread.h,
// Audio/AESmoothFadeThread.h (OSThreadHandle/OSMutex/
// OSSemaphore), Renderer/RenderQueue.h (OSMutex) and
// Renderer/TextureDatabaseRuntime.h (OSFile); including this
// header together with any of those redefines the alias.
// FileMgr.h only forward-declares OSFileDataArea, which is
// compatible with the definition here. Dedupe into one OS
// platform header when one exists.

// OS platform typedefs (DWARF: all void*).
using OSSemaphore = void*;    // OSSemaphore.h:12
using OSMutex = void*;        // OSMutex.h:13
using OSFile = void*;         // OSFile.h:44
using OSThreadHandle = void*; // OSThread.h:12

// OSThreadPriority (OSThread.h:14, enumerators TERAMATI).
// Quirk: CdStreamInitThread launches with OSTP_MAX (3).
enum OSThreadPriority : int32 {
    OSTP_LOW = 0,
    OSTP_NORMAL = 1,
    OSTP_HIGH = 2,
    OSTP_MAX = 3,
};

// OSFileError (OSFile.h:26, enumerators TERAMATI).
enum OSFileError : int32 {
    OSFE_NoError = 0,
    OSFE_FileNotFound = 1,
    OSFE_EndOfFile = 2,
    OSFE_UnknownError = 3,
    OSFE_IOPending = 4,
    OSFE_IOStillInProgress = 5,
    OSFE_MAX = 6,
};

// OSFileDataArea (OSFile.h:20, enumerators TERAMATI).
enum OSFileDataArea : int32 {
    OSFDA_Storage = 0,
    OSFDA_User = 1,
    OSFDA_MAX = 2,
};

// OSFileAccessType (OSFile.h:12, enumerators TERAMATI).
enum OSFileAccessType : int32 {
    OSFAT_Read = 0,
    OSFAT_Write = 1,
    OSFAT_ReadWrite = 2,
    OSFAT_ReadAsync = 3,
    OSFAT_MAX = 4,
};

// CdStreamReadInfo (eecdstream_osw.cpp:29, size 0x30, DWARF
// TERAMATI). posn/size are in 2048-byte sectors.
struct CdStreamReadInfo {
    uint32 posn;          // 0x00
    uint32 size;          // 0x04
    void* pBuffer;        // 0x08
    uint8 dmaToEE;        // 0x10 (never touched by this TU)
    uint8 sync;           // 0x11
    uint8 loading;        // 0x12
    uint8 pad_13[1];      // 0x13
    int32 error;          // 0x14
    OSSemaphore semaphore; // 0x18
    OSMutex mutex;        // 0x20
    OSFile hImgFile;      // 0x28
};
VALIDATE_SIZE(CdStreamReadInfo, 0x30);
VALIDATE_OFFSET(CdStreamReadInfo, posn, 0x00);
VALIDATE_OFFSET(CdStreamReadInfo, size, 0x04);
VALIDATE_OFFSET(CdStreamReadInfo, pBuffer, 0x08);
VALIDATE_OFFSET(CdStreamReadInfo, dmaToEE, 0x10);
VALIDATE_OFFSET(CdStreamReadInfo, sync, 0x11);
VALIDATE_OFFSET(CdStreamReadInfo, loading, 0x12);
VALIDATE_OFFSET(CdStreamReadInfo, error, 0x14);
VALIDATE_OFFSET(CdStreamReadInfo, semaphore, 0x18);
VALIDATE_OFFSET(CdStreamReadInfo, mutex, 0x20);
VALIDATE_OFFSET(CdStreamReadInfo, hImgFile, 0x28);

// Queue (eecdstream_osw.cpp:43, size 0x18, DWARF TERAMATI).
// Ring of channel ids; empty iff first == last. No full
// check anywhere (TERAMATI).
struct Queue {
    int32* pMem; // 0x00
    int32 first; // 0x08
    int32 last;  // 0x0C
    int32 size;  // 0x10
    int32 pad_14; // 0x14
};
VALIDATE_SIZE(Queue, 0x18);
VALIDATE_OFFSET(Queue, pMem, 0x00);
VALIDATE_OFFSET(Queue, first, 0x08);
VALIDATE_OFFSET(Queue, last, 0x0C);
VALIDATE_OFFSET(Queue, size, 0x10);

// External globals of the TU (TERAMATI addresses).
extern char gCdImageNames[32][64]; // 0x8EA208
extern OSSemaphore cdSemaphore;    // 0x8EAA08

int CdStreamInitThread();              // 0x38A900
uint32 CdStreamThread(void* data);     // 0x38AA00, never returns
void CdStreamInit(int numChannels);    // 0x38AB1C
int32 GetGTA3ImgSize();                // 0x38AC00
int32 CdStreamShutdown();              // 0x38AC0C
int CdStreamRead(int cid, void* pBuffer, uint32 posn,
                 uint32 size);         // 0x38ACB8
void AddToQueue(Queue* queue, int value); // 0x38AD80
int CdStreamGetStatus(int cid);        // 0x38ADA4
int CdStreamGetLastPosn();             // 0x38AE04
int CdStreamSync(int cid);             // 0x38AE10
int GetFirstInQueue(Queue* queue);     // 0x38AEA0
void RemoveFirstInQueue(Queue* queue); // 0x38AEC4
int CdStreamRemoveImages();            // 0x38AEE8
void CdStreamSuspend();                // 0x38AF94, empty
void CdStreamResume();                 // 0x38AF98, empty
int CdStreamOpen(const char* pFilename,
                 bool bUseHardDrive = false); // 0x38AF9C
bool CdStreamClose(int32 image);       // 0x38B030
