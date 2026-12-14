#include "Directory.h"

#include <cstdio>
#include <strings.h>

#include "FileMgr.h"
#include "KeyGen.h"

// Platform layer (TERAMATI: PLT _Z11OS_FileReadPvS_i); the file
// handle from CFileMgr is passed through as the void* directly.
int32 OS_FileRead(void* file, void* data, int32 size);

// 0x4CA0B8 — m_bOwnBuffer deliberately not initialized
// (TERAMATI: only the first 16 bytes are zeroed).
CDirectory::CDirectory() : m_pDirInfo(nullptr), m_size(0), m_number(0) {}

// 0x4CA0C0
CDirectory::CDirectory(int32 size)
    : m_pDirInfo(new DirectoryInfo[size]),
      m_size(size),
      m_number(0),
      m_bOwnBuffer(true) {}

// 0x4CA108
CDirectory::~CDirectory() {
    if (m_pDirInfo && m_bOwnBuffer)
        delete[] m_pDirInfo;
}

// 0x4CA124 — previous buffer is not freed (TERAMATI).
void CDirectory::Init(int32 size, void* buffer) {
    m_size = size;
    m_number = 0;
    m_pDirInfo = static_cast<DirectoryInfo*>(buffer);
    m_bOwnBuffer = false;
}

// 0x4CA134
void CDirectory::AddItem(const DirectoryInfo& item) {
    if (m_number < m_size)
        m_pDirInfo[m_number++] = item;
    else
        std::puts("Too many objects without modelinfo structures");
}

// 0x4CA174 — .dir layout: 4-byte ident (discarded), int32
// count, then count DirectoryInfo records (TERAMATI). Entries
// are appended; m_number is not reset first. A negative count
// would loop ~2^32 times (while (count--) on the old value);
// kept as-is.
void CDirectory::ReadDirFile(const char* filename) {
    const unsigned long long file = CFileMgr::OpenFile(filename, "rb");
    char ident[4] = {};
    CFileMgr::ReadBytes(file, ident, sizeof(ident));
    int32 count = 0;
    OS_FileRead(reinterpret_cast<void*>(file), &count, sizeof(count));
    while (count--) {
        DirectoryInfo info;
        OS_FileRead(reinterpret_cast<void*>(file), &info, sizeof(info));
        AddItem(info);
    }
    CFileMgr::CloseFile(file);
}

// 0x4CA278 — writes the raw entries only, no header (TERAMATI).
bool CDirectory::WriteDirFile(const char* filename) {
    const unsigned long long file =
        CFileMgr::OpenFileForWriting(filename);
    const int32 bytes =
        static_cast<int32>(static_cast<uint32>(m_number) << 5);
    const int32 written =
        CFileMgr::Write(file, reinterpret_cast<char*>(m_pDirInfo), bytes);
    CFileMgr::CloseFile(file);
    return written == bytes;
}

// 0x4CA2D4
CDirectory::DirectoryInfo* CDirectory::FindItem(const char* name) {
    for (int32 i = 0; i < m_number; ++i) {
        if (strcasecmp(m_pDirInfo[i].name, name) == 0)
            return &m_pDirInfo[i];
    }
    return nullptr;
}

// 0x4CA334 — size out is DirectoryInfo::size, not realSize
// (TERAMATI); outputs untouched on a miss.
bool CDirectory::FindItem(const char* name, uint32& posn, uint32& size) {
    DirectoryInfo* info = FindItem(name);
    if (!info)
        return false;
    size = info->size;
    posn = info->posn;
    return true;
}

// 0x4CA3C8
bool CDirectory::FindItem(uint32 hash, uint32& posn, uint32& size) {
    for (int32 i = 0; i < m_number; ++i) {
        if (CKeyGen::GetUppercaseKey(m_pDirInfo[i].name) == hash) {
            size = m_pDirInfo[i].size;
            posn = m_pDirInfo[i].posn;
            return true;
        }
    }
    return false;
}
