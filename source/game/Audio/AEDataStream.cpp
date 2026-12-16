// CAEDataStream — see AEDataStream.h. Reimplemented from
// the arm64 disassembly of the locked build,
// 0x4700C0..0x4702EC. Original quirks are preserved and
// marked; deviations are noted where they occur.

#include "AEDataStream.h"

// ---- External platform layer, not yet reversed ----------
// Mangled names/addresses TERAMATI from the locked binary
// (same declarations as Core/FileMgr.cpp). The enum
// values passed below are TERAMATI (both 0); what 0 means
// for area/access is BELUM TERBUKTI.
enum OSFileDataArea : int32;
enum OSFileAccessType : int32;

int32 OS_FileOpen(OSFileDataArea area, void** handle,
                  const char* name,
                  OSFileAccessType access); // _Z11OS_FileOpen14OSFileDataAreaPPvPKc16OSFileAccessType @ 0x31B7CC
int32 OS_FileRead(void* handle, void* buf,
                  int32 size); // _Z11OS_FileReadPvS_i @ 0x31C190
int32 OS_FileClose(void* handle);  // _Z12OS_FileClosePv @ 0x31C04C
int32 OS_FileSize(void* handle);   // _Z11OS_FileSizePv @ 0x31C680
int32 OS_FileGetPosition(void* handle); // _Z18OS_FileGetPositionPv @ 0x31C850
int32 OS_FileSetPosition(void* handle,
                         int32 pos); // _Z18OS_FileSetPositionPvi @ 0x31BF34

// 0x4700C0. Quirk: m_File (and the padding) are left
// uninitialised; m_cRefs starts at 1. Parameter names
// TERAMATI from DWARF.
CAEDataStream::CAEDataStream(int ID, char* file, int start,
                             int size, bool encrypted)
    : m_pHeader(nullptr),
      m_pFileName(file),
      m_bInitialised(false),
      m_cur(0),
      m_start(static_cast<uint32>(start)),
      m_size(static_cast<uint32>(size)),
      m_ID(ID),
      m_bEncrypted(encrypted),
      m_cRefs(1) {}

// 0x4700E8. Quirks: the file is closed only when
// initialised (flag cleared before the close call), the
// filename is delete[]d, but m_pHeader is never freed
// here and m_File is not nulled.
CAEDataStream::~CAEDataStream() {
    if (m_bInitialised) {
        void* file = m_File;
        m_bInitialised = false;
        OS_FileClose(file);
    }
    if (m_pFileName) {
        delete[] m_pFileName;
        m_pFileName = nullptr;
    }
}

// 0x470128. Quirks: no initialised check (a second Close
// closes the same handle again), flag cleared before the
// call, the OS_FileClose result is ignored and 0 is
// always returned, m_File is not nulled.
int CAEDataStream::Close() {
    void* file = m_File;
    m_bInitialised = false;
    OS_FileClose(file);
    return 0;
}

// 0x47014C. Quirks: no initialised check; the byte count
// is clamped in 32 bits (size is truncated to uint32 in
// the compare, and m_size - m_cur wraps if m_cur passes
// m_size); the OS_FileRead result is ignored and m_cur
// advances by the clamped count regardless of how much
// was actually read. Encrypted streams are transformed
// in place at the pre-read m_cur position.
std::size_t CAEDataStream::FillBuffer(void* buffer,
                                      std::size_t size) {
    uint32 remaining = m_size - m_cur;
    uint32 count = remaining > static_cast<uint32>(size)
                       ? static_cast<uint32>(size)
                       : remaining;
    OS_FileRead(m_File, buffer, static_cast<int32>(count));
    if (m_bEncrypted)
        AEStreamTransformer.TransformBuffer(buffer, count,
                                            m_cur);
    m_cur += count;
    return count;
}

// 0x4701C4. Quirks: no initialised check; the real file
// position is used (m_cur is ignored) and the 32-bit
// difference is zero-extended, so a position before
// m_start returns a huge positive long, not a negative.
long CAEDataStream::GetCurrentPosition() {
    return static_cast<uint32>(OS_FileGetPosition(m_File)) -
           m_start;
}

// 0x4701F0. Whence: 0 = m_start + offset, 1 = current
// file position + offset, 2 = (m_start + m_size) -
// offset (quirk: positive offset moves back from the
// end); any other whence uses offset as the absolute
// file position. No clamp and no initialised check; the
// OS_FileSetPosition result is ignored. Returns the new
// m_cur (target - m_start, 32-bit wrap).
int CAEDataStream::Seek(long offset, int whence) {
    long target;
    if (whence == 2)
        target = static_cast<long>(m_start + m_size) - offset;
    else if (whence == 1)
        target = offset + OS_FileGetPosition(m_File);
    else if (whence == 0)
        target = static_cast<long>(m_start) + offset;
    else
        target = offset;
    OS_FileSetPosition(m_File, static_cast<int32>(target));
    m_cur = static_cast<uint32>(target) - m_start;
    return static_cast<int32>(m_cur);
}

// 0x470264. Already-initialised is a no-op success. On
// open failure m_bInitialised stays false. Quirks: the
// seek to m_start result is ignored, m_cur is computed
// as (m_start before the seek) - (m_start after it) —
// normally 0 — and a zero m_size is replaced by the
// whole file size, not file size minus m_start.
bool CAEDataStream::Initialise() {
    if (m_bInitialised)
        return true;
    m_File = nullptr;
    if (OS_FileOpen(static_cast<OSFileDataArea>(0), &m_File,
                    m_pFileName,
                    static_cast<OSFileAccessType>(0)) != 0)
        return false;
    uint32 start = m_start;
    OS_FileSetPosition(m_File, static_cast<int32>(start));
    m_bInitialised = true;
    m_cur = start - m_start;
    if (m_size == 0)
        m_size = static_cast<uint32>(OS_FileSize(m_File));
    return true;
}
