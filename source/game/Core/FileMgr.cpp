#include "FileMgr.h"

#include <cstdlib>
#include <cstring>

// CFileMgr bodies, reversed from the arm64 disassembly of the
// locked target (0x4D282C..0x4D2FA8). Status: reversed, NOT yet
// verified on device. See FileMgr.h for the quirk list.

// ---- External platform layer, not yet reversed ------------------
// Mangled names/addresses TERAMATI from the locked binary.
enum OSFileArchive : int32;
enum OSFileAccessType : int32;
struct ZIPFile;

char* OS_FileGetArchiveName(OSFileArchive archive); // _Z21OS_FileGetArchiveName13OSFileArchive @ 0x31B69C
ZIPFile* ZIP_FileCreate(const char* name);          // _Z14ZIP_FileCreatePKc @ 0x326C78
void ZIP_AddStorage(ZIPFile* zip);                  // _Z14ZIP_AddStorageP7ZIPFile @ 0x326DEC
int32 OS_ServiceAppCommand(const char* cmd,
                           const char* arg); // _Z20OS_ServiceAppCommandPKcS0_ @ 0x333150
void AddAmazonFiles(bool);                   // _Z14AddAmazonFilesb @ 0x352A18
int32 OS_FileOpen(OSFileDataArea area, void** handle,
                  const char* name,
                  OSFileAccessType access); // _Z11OS_FileOpen14OSFileDataAreaPPvPKc16OSFileAccessType @ 0x31B7CC
int32 OS_FileRead(void* handle, void* buf,
                  int32 size); // _Z11OS_FileReadPvS_i @ 0x31C190
int32 OS_FileWrite(void* handle, const void* buf,
                   int32 size); // _Z12OS_FileWritePvPKvi @ 0x31C548
int32 OS_FileClose(void* handle);  // _Z12OS_FileClosePv @ 0x31C04C
int32 OS_FileSize(void* handle);   // _Z11OS_FileSizePv @ 0x31C680
int32 OS_FileGetPosition(void* handle); // _Z18OS_FileGetPositionPv @ 0x31C850
int32 OS_FileSetPosition(void* handle,
                         int32 pos); // _Z18OS_FileSetPositionPvi @ 0x31BF34

char CFileMgr::ms_dirName[128];
char CFileMgr::ms_rootDirName[128];
OSFileDataArea CFileMgr::fileDataArea;
int32 CFileMgr::ms_dualLayer;
int32 CFileMgr::ms_layerStart;

// 0x4D282C
void CFileMgr::Initialise() {
    for (int32 archive = 1; archive <= 2; archive++) {
        char* name = OS_FileGetArchiveName(
            static_cast<OSFileArchive>(archive));
        ZIPFile* zip = ZIP_FileCreate(name);
        if (zip)
            ZIP_AddStorage(zip);
        std::free(name);
    }
    if (OS_ServiceAppCommand("IsAmazonBuild", "") & 1)
        AddAmazonFiles(false);
    fileDataArea = static_cast<OSFileDataArea>(0);
}

namespace {
// Shared tail of ChangeDir/SetDir (TERAMATI identical code):
// append dir to ms_dirName and force a trailing backslash.
void AppendDir(const char* dir) {
    if (!*dir)
        return;
    std::strcat(CFileMgr::ms_dirName, dir);
    if (dir[std::strlen(dir) - 1] != '\\') {
        std::size_t len = std::strlen(CFileMgr::ms_dirName);
        CFileMgr::ms_dirName[len] = '\\';
        CFileMgr::ms_dirName[len + 1] = '\0';
    }
}
} // namespace

// 0x4D28B0
void CFileMgr::ChangeDir(const char* dir) {
    fileDataArea = static_cast<OSFileDataArea>(0);
    if (dir[0] == '\\') {
        std::strcpy(ms_dirName, ms_rootDirName);
        dir++;
    }
    AppendDir(dir);
}

// 0x4D293C
void CFileMgr::SetDir(const char* dir) {
    fileDataArea = static_cast<OSFileDataArea>(0);
    std::strcpy(ms_dirName, ms_rootDirName);
    AppendDir(dir);
}

// 0x4D29BC
void CFileMgr::SetDirMyDocuments() {
    fileDataArea = static_cast<OSFileDataArea>(1);
}

// 0x4D2A80. The fourth parameter is never read (TERAMATI).
unsigned long long CFileMgr::LoadFile(const char* name, uint8* buf,
                                      int32 size, const char*) {
    char path[0x200];
    const char* fullName = name;
    if (!std::strchr(name, ':')) {
        std::strcpy(path, ms_dirName);
        std::strcat(path, name);
        fullName = path;
    }
    void* handle;
    if (OS_FileOpen(fileDataArea, &handle, fullName,
                    static_cast<OSFileAccessType>(0)) != 0)
        return static_cast<unsigned long long>(-1);
    int32 fileSize = OS_FileSize(handle);
    if (static_cast<uint32>(fileSize) < static_cast<uint32>(size))
        size = fileSize;
    OS_FileRead(handle, buf, size);
    buf[size] = 0;
    OS_FileClose(handle);
    return static_cast<unsigned long long>(size);
}

// 0x4D2B74. Quirk: any mode starting with 'a' fails immediately.
unsigned long long CFileMgr::OpenFile(const char* name,
                                      const char* mode) {
    if (mode[0] == 'a')
        return 0;
    char path[0x200];
    const char* fullName = name;
    if (!std::strchr(name, ':')) {
        std::strcpy(path, ms_dirName);
        std::strcat(path, name);
        fullName = path;
    }
    void* handle = nullptr;
    int32 result = OS_FileOpen(
        fileDataArea, &handle, fullName,
        static_cast<OSFileAccessType>(mode[0] == 'w' ? 1 : 0));
    return result == 0
               ? reinterpret_cast<unsigned long long>(handle)
               : 0;
}

// 0x4D2C4C
unsigned long long CFileMgr::OpenFileForWriting(const char* name) {
    return OpenFile(name, "wb");
}

// 0x4D2C58. Quirk: passes just "a", which OpenFile rejects, so
// this always returns 0 (TERAMATI).
unsigned long long CFileMgr::OpenFileForAppending(const char* name) {
    return OpenFile(name, "a");
}

// 0x4D2C64
int32 CFileMgr::Read_old(unsigned long long file, char* buf,
                         int32 size) {
    return OS_FileRead(reinterpret_cast<void*>(file), buf, size) == 0
               ? size
               : 0;
}

// 0x4D2C8C
int32 CFileMgr::ReadBytes(unsigned long long file, char* buf,
                          int32 size) {
    return OS_FileRead(reinterpret_cast<void*>(file), buf, size) == 0
               ? size
               : 0;
}

// 0x4D2CB4
int32 CFileMgr::Write(unsigned long long file, char* buf,
                      int32 size) {
    return OS_FileWrite(reinterpret_cast<void*>(file), buf, size) == 0
               ? size
               : 0;
}

// 0x4D2CDC. whence: 0 = absolute, 1 = relative, 2 = from end;
// anything else does nothing and returns false.
bool CFileMgr::Seek(unsigned long long file, int32 offset,
                    int32 whence) {
    void* handle = reinterpret_cast<void*>(file);
    switch (whence) {
    case 0:
        OS_FileSetPosition(handle, offset);
        return true;
    case 1:
        OS_FileSetPosition(handle,
                           OS_FileGetPosition(handle) + offset);
        return true;
    case 2:
        OS_FileSetPosition(handle, OS_FileSize(handle) + offset);
        return true;
    default:
        return false;
    }
}

// 0x4D2D48. Literal transcription of the disassembly, including
// the two different '\n' behaviours (see FileMgr.h).
bool CFileMgr::ReadLine(unsigned long long file, char* buf,
                        int32 size) {
    void* handle = reinterpret_cast<void*>(file);
    int32 pos = OS_FileGetPosition(handle);
    int32 readSize = size - 1;
    int32 result = OS_FileRead(handle, buf, readSize);
    if (result == 2) {
        // Short read: rewind and go byte at a time. The '\n' is
        // kept in the buffer on this path.
        OS_FileSetPosition(handle, pos);
        if (OS_FileRead(handle, buf, 1) != 0) {
            buf[0] = 0;
            return false;
        }
        int32 i = 0;
        for (;;) {
            if (i + 1 == readSize) {
                buf[readSize] = 0;
                return readSize != 0;
            }
            char c = buf[i];
            if (c == '\r') {
                if (OS_FileRead(handle, &buf[i], 1) != 0) {
                    buf[i] = 0;
                    return i != 0;
                }
                continue;
            }
            if (c == '\n') {
                buf[i + 1] = 0;
                return true;
            }
            i++;
            if (OS_FileRead(handle, &buf[i], 1) != 0) {
                buf[i] = 0;
                return i != 0;
            }
        }
    }
    if (result != 0)
        return false;
    // Fast path: strip '\r's in place, stop at '\n' or the end of
    // the buffer, then rewind to just past the '\n'.
    int32 removedCR = 0;
    int32 index = 0;
    if (size >= 1 && buf[0] != '\n') {
        // Register-literal: base=w26, offset=x27, scan=x24,
        // size=w23 and readSize=w21 both shrink per removed '\r'.
        int32 base = 0;
        char* scan = buf;
        char c = buf[0];
        for (;;) {
            int32 offset = 0;
            for (;;) {
                if (c == '\r') {
                    std::memmove(
                        scan + offset, scan + offset + 1,
                        static_cast<std::size_t>(readSize - base -
                                                 offset));
                    scan += offset;
                    size--;
                    removedCR++;
                    if (size <= base + offset) {
                        index = base + offset;
                        goto scanned;
                    }
                    c = scan[0];
                    readSize--;
                    if (c == '\n') {
                        index = base + offset;
                        goto scanned;
                    }
                    base = base + offset;
                    break; // restart with offset = 0
                }
                if (size <= base + offset + 1) {
                    index = base + offset + 1;
                    goto scanned;
                }
                c = scan[offset + 1];
                offset++;
                if (c == '\n') {
                    index = base + offset;
                    goto scanned;
                }
            }
        }
    scanned:;
    }
    if (buf[index] == '\n') {
        buf[index] = 0;
        OS_FileSetPosition(handle, pos + index + removedCR + 1);
    } else {
        buf[size] = 0;
    }
    return true;
}

// 0x4D2F4C. Returns true when OS_FileClose reports an error.
int32 CFileMgr::CloseFile(unsigned long long file) {
    return OS_FileClose(reinterpret_cast<void*>(file)) != 0;
}

// 0x4D2F68
int32 CFileMgr::GetTotalSize(unsigned long long file) {
    return OS_FileSize(reinterpret_cast<void*>(file));
}

// 0x4D2F6C
int32 CFileMgr::Tell(unsigned long long file) {
    return OS_FileGetPosition(reinterpret_cast<void*>(file));
}

// 0x4D2F70
void CFileMgr::InitCdSystem() {}

// 0x4D2F74
void CFileMgr::InitCd() {}

// 0x4D2F78
int32 CFileMgr::GetErrorReadWrite(unsigned long long) { return 0; }

// 0x4D2F80
int32 CFileMgr::GetCdError() { return 0; }

// 0x4D2F88
const char* CFileMgr::GetCdErrorString(int32) { return nullptr; }

// 0x4D2F90
int32 CFileMgr::GetCdFile(const char*, uint32&, uint32&) { return 0; }

// 0x4D2F98
int32 CFileMgr::ReadCd(uint32, char*, uint32) { return 0; }

// 0x4D2FA0
int32 CFileMgr::SyncCd() { return 0; }
