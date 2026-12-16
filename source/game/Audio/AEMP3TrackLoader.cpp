// CAEMP3TrackLoader — see AEMP3TrackLoader.h.
// Reimplemented from the arm64 disassembly of the locked
// target build (0x3395E8..0x339C5C). Status: reversed,
// NOT verified on device. Quirks of the original are
// preserved and marked.

#include "AEMP3TrackLoader.h"

#include "../Core/MemoryMgr.h" // CMemoryMgr (reversed)

#include <cstdio>
#include <cstdlib>
#include <cstring>

// --- Externals (original mangled names; OS_File*/ZIP are
// not reversed yet, CFileMgr/CMemoryMgr/CAEDataStream are
// reversed and declared in their headers) ---

enum OSFileAccessType : int32;

int32 OS_FileOpen(OSFileDataArea area, void** handle,
                  const char* name,
                  OSFileAccessType access); // 0x31B7CC
int32 OS_FileClose(void* handle);           // 0x31C04C
int32 OS_FileRead(void* handle, void* buffer,
                  int32 size);              // 0x31C190
int32 OS_FileSize(void* handle);            // 0x31C680
ZIPFile* ZIP_FileCreate(const char* name);  // 0x326C78

namespace {

// ZIPFile layout (DWARF LIBZipFile.h:10, size 0x128) as
// used here: virtual Find at vtable slot 0, entries
// OSArray at +0x08 (dataPtr +0x10). AEMP3BankLoader.h's
// ZIPFile is opaque, so access goes through this cast;
// see the conflict note in AEMP3TrackLoader.h.
struct ZipEntryLayout {
    uint32 offset;  // 0x00
    uint32 length;  // 0x04
    char* filename; // 0x08
};
VALIDATE_SIZE(ZipEntryLayout, 0x10);
VALIDATE_OFFSET(ZipEntryLayout, length, 0x4);
VALIDATE_OFFSET(ZipEntryLayout, filename, 0x8);

struct ZIPFileLayout {
    void* vptr;                       // 0x00
    OSArray<ZipEntryLayout> entries;  // 0x08
};
VALIDATE_OFFSET(ZIPFileLayout, entries, 0x8);

// OSArray operations inlined in the original (LIBArray.h);
// OALSource.h only defines Add/Remove/Find/~OSArray.
// Growth TERAMATI: newCap = 4 * needed / 3 + 3, malloc +
// memcpy + free of the old buffer (not realloc).
template <typename T>
void ArrayRealloc(OSArray<T>& array, uint32 newCap) {
    T* newData = static_cast<T*>(std::malloc(newCap * sizeof(T)));
    if (array.dataPtr) {
        std::memcpy(static_cast<void*>(newData), array.dataPtr,
                    array.numEntries * sizeof(T));
        std::free(array.dataPtr);
    }
    array.numAlloced = newCap;
    array.dataPtr = newData;
}

template <typename T>
void ArrayAddZeroed(OSArray<T>& array, uint32 count) {
    if (array.numAlloced < array.numEntries + count)
        ArrayRealloc(array,
                     4 * (array.numEntries + count) / 3 + 3);
    std::memset(static_cast<void*>(array.dataPtr + array.numEntries),
                0, count * sizeof(T));
    array.numEntries += count;
}

// Shrink (name INFERENSI): exact-fit realloc when the
// capacity differs from the entry count (TERAMATI).
template <typename T>
void ArrayShrink(OSArray<T>& array) {
    if (array.numAlloced != array.numEntries)
        ArrayRealloc(array, array.numEntries);
}

// Whole-file read shared by both table loaders (inlined
// in the original, TERAMATI): open in data area 0 with
// access 0, CMemoryMgr::Malloc the file size, read it
// all, close. Only the open result is checked; the read
// and close results are ignored (quirk). The handle
// starts null.
bool ReadWholeFile(const char* path, void** outTable,
                   uint32* outSize) {
    void* file = nullptr;
    if (OS_FileOpen(static_cast<OSFileDataArea>(0), &file, path,
                    static_cast<OSFileAccessType>(0)) != 0)
        return false;
    const int32 size = OS_FileSize(file);
    void* table = CMemoryMgr::Malloc(
        static_cast<unsigned long>(static_cast<uint32>(size)));
    *outTable = table; // stored before the read (TERAMATI)
    OS_FileRead(file, table, size);
    OS_FileClose(file);
    *outSize = static_cast<uint32>(size);
    return true;
}

} // namespace

// 0x3395E8. Empty (little-endian); explicit instantiation
// only, nothing in this TU calls it (TERAMATI).
template <typename T>
void SwapEndianness(T*) {}
template void SwapEndianness<tTrackLookup>(tTrackLookup*);

// 0x3395EC. Only m_bInitialised and zipFiles are cleared;
// the counts, table pointers and headerFile are left
// uninitialised (quirk, TERAMATI).
CAEMP3TrackLoader::CAEMP3TrackLoader() : m_bInitialised(false) {}

// 0x3395F8. Tables and headerFile are released only when
// initialised, and the table pointers / m_bInitialised
// are not cleared (quirk). The zipFiles elements are
// never deleted, only the array storage is freed by
// ~OSArray (quirk, unlike CAEMP3BankLoader).
CAEMP3TrackLoader::~CAEMP3TrackLoader() {
    if (m_bInitialised) {
        CMemoryMgr::Free(m_pTrackLookupTable);
        CMemoryMgr::Free(m_pStreamPackTable);
        CFileMgr::CloseFile(headerFile);
        headerFile = 0;
    }
}

// 0x339710. zipFiles grows by m_numPacks zeroed slots
// (appended, existing entries kept) and is then shrunk
// to exact fit. A size that is not a multiple of 16
// truncates m_numPacks (quirk).
bool CAEMP3TrackLoader::LoadStreamPackTable() {
    uint32 size = 0;
    if (!ReadWholeFile("AUDIO\\CONFIG\\STRMPAKS.DAT",
                       reinterpret_cast<void**>(&m_pStreamPackTable),
                       &size))
        return false;
    m_numPacks = size / sizeof(tStreamPackFile);
    ArrayAddZeroed(zipFiles, m_numPacks);
    ArrayShrink(zipFiles);
    return true;
}

// 0x339874. A size that is not a multiple of 12 truncates
// m_numTracks (quirk).
bool CAEMP3TrackLoader::LoadTrackLookupTable() {
    uint32 size = 0;
    if (!ReadWholeFile("AUDIO\\CONFIG\\TRAKLKUP.DAT",
                       reinterpret_cast<void**>(&m_pTrackLookupTable),
                       &size))
        return false;
    m_numTracks = size / sizeof(tTrackLookup);
    return true;
}

// 0x339650. The original inlines LoadTrackLookupTable
// (TERAMATI); calling it is observably identical. No
// already-initialised check, and on failure the loaded
// tables stay behind with m_bInitialised false, so the
// destructor will not free them (quirk).
bool CAEMP3TrackLoader::Initialise() {
    if (!LoadStreamPackTable())
        return false;
    if (!LoadTrackLookupTable())
        return false;
    headerFile =
        CFileMgr::OpenFile("AUDIO/CONFIG/TRKHEAD.DAT", "rb");
    if (!headerFile)
        return false;
    m_bInitialised = true;
    return true;
}

// 0x33990C. No m_bInitialised check (quirk). The pack
// guard is inclusive: PackFile == m_numPacks passes and
// reads one entry past both tables (quirk, TERAMATI),
// unlike the track guard. The filename buffer
// (strlen(BaseFilename) + 25 bytes) is leaked when Find
// fails (quirk); on success it is handed to the stream.
CAEDataStream* CAEMP3TrackLoader::GetDataStream(uint32 trackID) {
    if (m_numTracks <= trackID)
        return nullptr;
    const tTrackLookup& track = m_pTrackLookupTable[trackID];
    const uint8 pack = track.PackFile;
    if (m_numPacks < pack)
        return nullptr;
    const tStreamPackFile& packFile = m_pStreamPackTable[pack];

    char* filename =
        new char[std::strlen(packFile.BaseFilename) + 25];
    std::strcpy(filename, "AUDIO\\STREAMS\\");
    std::strcat(filename, packFile.BaseFilename);
    std::strcat(filename, ".osw");

    ZIPFile* zip = zipFiles.dataPtr[pack];
    if (!zip) {
        zip = ZIP_FileCreate(filename);
        zipFiles.dataPtr[pack] = zip;
    }

    // 1-based index of this track within its pack, by
    // FileOffset order (INFERENSI from the count and the
    // Track_%03d.mp3 name): every same-pack track with
    // FileOffset <= this one counts, including itself.
    uint32 count = 0;
    for (uint32 i = 0; i < m_numTracks; ++i) {
        const tTrackLookup& other = m_pTrackLookupTable[i];
        if (other.PackFile == pack &&
            other.FileOffset <= track.FileOffset)
            ++count;
    }
    char name[64];
    std::snprintf(name, sizeof(name), "Track_%03d.mp3",
                  static_cast<int>(count));

    using ZIPFindFn = int (*)(ZIPFile*, const char*);
    ZIPFindFn* vtable = *reinterpret_cast<ZIPFindFn**>(zip);
    const int index = vtable[0](zip, name); // ZIPFile::Find
    if (index == -1)
        return nullptr;
    const ZipEntryLayout& entry =
        reinterpret_cast<ZIPFileLayout*>(zip)->entries.dataPtr[index];

    CAEDataStream* stream = new CAEDataStream(
        static_cast<int>(trackID), filename,
        static_cast<int>(entry.offset),
        static_cast<int>(entry.length), false);
    CFileMgr::SetDir("");
    if (!stream->Initialise()) {
        delete stream;
        return nullptr;
    }

    tTrackHeader* header = new tTrackHeader;
    CFileMgr::Seek(headerFile,
                   static_cast<int32>(trackID * sizeof(tTrackHeader)),
                   0);
    OS_FileRead(reinterpret_cast<void*>(headerFile), header,
                static_cast<int32>(sizeof(tTrackHeader)));

    // Beat list compaction (TERAMATI): skipped entirely
    // when the first Type is 0. Otherwise every even-index
    // beat is kept until a Type 33 beat, which is kept
    // (even at an odd index) and ends the list; the rest
    // is filled with Time = -1. If no Type 33 beat exists
    // the whole list is filled with Time = -1. The Type
    // of filled entries is left as-is (uninitialised
    // stack in the original scalar path, 0 in its
    // vectorised path; BELUM TERBUKTI which the source
    // wrote). Streams/NumStreams are not touched.
    if (header->BeatInfoList[0].Type != 0) {
        tBeatInfoBeat beats[1000];
        uint32 numBeats = 0;
        bool foundEnd = false;
        for (uint32 i = 0; i < 1000; ++i) {
            if (header->BeatInfoList[i].Type == 33) {
                beats[numBeats++] = header->BeatInfoList[i];
                foundEnd = true;
                break;
            }
            if ((i & 1) == 0)
                beats[numBeats++] = header->BeatInfoList[i];
        }
        for (uint32 i = foundEnd ? numBeats : 0; i < 1000; ++i)
            beats[i].Time = -1;
        std::memcpy(header->BeatInfoList, beats, sizeof(beats));
    }

    stream->m_pHeader = header;
    stream->Seek(0, 0);
    return stream;
}
