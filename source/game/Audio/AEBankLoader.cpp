// CAEBankLoader — see AEBankLoader.h. Reimplemented from
// the arm64 disassembly of the locked target build
// (0x337290..0x337648). Status: reversed, NOT verified on
// device. Quirks of the original are preserved and marked.
//
// All three loaders share one shape (TERAMATI): open the
// .DAT via CFileMgr, size it with GetTotalSize, allocate
// the record array with operator new[], read it with
// OS_FileRead directly (not CFileMgr::ReadBytes), and
// accept only when the file size is an exact multiple of
// the record size (plus the 2-byte count header for
// BANKSLOT.DAT). The OS_FileRead return value is only
// tested against zero: a short nonzero read still counts
// as success when the size divides evenly (quirk).

#include "AEBankLoader.h"

#include "../Core/FileMgr.h" // CFileMgr (reversed)

// External, not reversed yet (0x31C190). Same spelling as
// Audio/AEMP3BankLoader.cpp and Collision/ColAccel.h.
int32 OS_FileRead(void* file, void* buffer, int32 size);

// 0x337290. Quirk: only m_bInitialised is cleared; the
// pointers and counts are left uninitialised.
CAEBankLoader::CAEBankLoader() { m_bInitialised = 0; }

// 0x337298. Quirk: m_pSfxPakLookupData is never freed
// here (CAEMP3BankLoader::Initialise delete[]s it), the
// freed pointers are not nulled, and m_bInitialised is
// not cleared. Nothing is freed when not initialised.
CAEBankLoader::~CAEBankLoader() {
    if (m_bInitialised) {
        delete[] m_pBankSlotData;
        delete[] m_pBankLookupData;
    }
}

// 0x3372DC. Short-circuits on the first failing loader;
// m_bInitialised is set only on full success and is not
// cleared on failure (quirk: a re-Initialise that fails
// leaves a previously set flag standing).
uint8 CAEBankLoader::Initialise() {
    if (LoadBankSlotFile() && LoadBankLookupFile() &&
        LoadSFXPakLookupFile()) {
        m_bInitialised = 1;
        return 1;
    }
    return 0;
}

// 0x337334. BANKSLOT.DAT: int16 slot count, then that
// many tBankSlot records. Quirks: the size test is
// unsigned (a negative GetTotalSize passes as huge); the
// byte count read is derived from the file size, not
// from the header count, so a header count smaller than
// the file implies reads past the allocation; the header
// read's return value is ignored.
uint8 CAEBankLoader::LoadBankSlotFile() {
    unsigned long long file = CFileMgr::OpenFile(
        "AUDIO\\CONFIG\\BANKSLOT.DAT", "rb");
    if (!file)
        return 0;
    uint32 fileSize =
        static_cast<uint32>(CFileMgr::GetTotalSize(file));
    if (fileSize <= 2) {
        CFileMgr::CloseFile(file);
        return 0;
    }
    OS_FileRead(reinterpret_cast<void*>(file),
                &m_nBankSlotCount, 2);
    m_pBankSlotData = new tBankSlot[m_nBankSlotCount];
    int32 bytesToRead = static_cast<int32>(
        (fileSize - 2) / sizeof(tBankSlot) *
        sizeof(tBankSlot));
    int32 read = OS_FileRead(reinterpret_cast<void*>(file),
                             m_pBankSlotData, bytesToRead);
    CFileMgr::CloseFile(file);
    if (fileSize - 2 ==
        static_cast<uint32>(read ? bytesToRead : 0))
        return 1;
    delete[] m_pBankSlotData;
    m_pBankSlotData = nullptr;
    return 0;
}

// 0x337440. BANKLKUP.DAT: bare tBankLookup records, no
// header. Quirks: m_nBankCount is the file-derived count
// truncated to int16 and stays set on failure; the
// allocation and read use the truncated count, so a file
// with more than 32767 records allocates short (or throws
// via operator new[] when the truncation goes negative)
// and then fails the size check. On failure the array is
// freed before the file is closed (reverse of the other
// two loaders, TERAMATI).
uint8 CAEBankLoader::LoadBankLookupFile() {
    unsigned long long file = CFileMgr::OpenFile(
        "AUDIO\\CONFIG\\BANKLKUP.DAT", "rb");
    if (!file)
        return 0;
    uint32 fileSize =
        static_cast<uint32>(CFileMgr::GetTotalSize(file));
    if (!fileSize) {
        CFileMgr::CloseFile(file);
        return 0;
    }
    m_nBankCount =
        static_cast<int16>(fileSize / sizeof(tBankLookup));
    m_pBankLookupData = new tBankLookup[m_nBankCount];
    int32 bytesToRead =
        m_nBankCount * static_cast<int32>(sizeof(tBankLookup));
    int32 read = OS_FileRead(reinterpret_cast<void*>(file),
                             m_pBankLookupData, bytesToRead);
    if (fileSize == static_cast<uint32>(read ? bytesToRead : 0)) {
        CFileMgr::CloseFile(file);
        return 1;
    }
    delete[] m_pBankLookupData;
    m_pBankLookupData = nullptr;
    CFileMgr::CloseFile(file);
    return 0;
}

// 0x337528. PAKFILES.DAT: bare tSfxPackFile records, no
// header. Same int16-truncation quirks as
// LoadBankLookupFile; the file is closed before the size
// check and free (TERAMATI).
uint8 CAEBankLoader::LoadSFXPakLookupFile() {
    unsigned long long file = CFileMgr::OpenFile(
        "AUDIO\\CONFIG\\PAKFILES.DAT", "rb");
    if (!file)
        return 0;
    uint32 fileSize =
        static_cast<uint32>(CFileMgr::GetTotalSize(file));
    if (!fileSize) {
        CFileMgr::CloseFile(file);
        return 0;
    }
    m_nSfxPakCount =
        static_cast<int16>(fileSize / sizeof(tSfxPackFile));
    m_pSfxPakLookupData = new tSfxPackFile[m_nSfxPakCount];
    int32 bytesToRead =
        m_nSfxPakCount * static_cast<int32>(sizeof(tSfxPackFile));
    int32 read = OS_FileRead(reinterpret_cast<void*>(file),
                             m_pSfxPakLookupData, bytesToRead);
    CFileMgr::CloseFile(file);
    if (fileSize == static_cast<uint32>(read ? bytesToRead : 0))
        return 1;
    delete[] m_pSfxPakLookupData;
    m_pSfxPakLookupData = nullptr;
    return 0;
}

// 0x337610. Signed comparison against m_nBankCount, so
// bank == count (and any bank when the count is negative)
// yields nullptr; no check that m_pBankLookupData itself
// is non-null (quirk).
tBankLookup* CAEBankLoader::GetBankLookup(uint16 bank) {
    if (!m_bInitialised)
        return nullptr;
    if (bank >= m_nBankCount)
        return nullptr;
    return &m_pBankLookupData[bank];
}
