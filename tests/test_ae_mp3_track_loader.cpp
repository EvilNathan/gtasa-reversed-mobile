// Host tests for CAEMP3TrackLoader. No device, no game
// process. Stubs for already-reversed symbols (CFileMgr,
// CMemoryMgr, CAEDataStream) are weak and come first,
// out-of-line; stubs for not-yet-reversed externals
// (OS_File*, ZIP_FileCreate; weak-inert in
// collision_stubs.cpp) are strong. ZIPFile::Find is
// reached through a fake vtable, as in the original. No
// libc/std:: new/delete/vtable/typeinfo symbols are
// stubbed, and no vptr is asserted.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <string>
#include <vector>

#include "../source/game/Audio/AEMP3TrackLoader.h"
#include "../source/game/Core/MemoryMgr.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

enum OSFileAccessType : int32;

struct FakeFile {
    const uint8* data = nullptr;
    int32 size = 0;
    int32 pos = 0;
};

static struct {
    std::vector<std::string> events;
    // OS_File* / table files
    FakeFile packFile, trackFile;
    int packOpenResult = 0, trackOpenResult = 0;
    int osOpenCalls = 0, osCloseCalls = 0;
    std::string osOpenPath;
    int osOpenArea = -1, osOpenAccess = -1;
    void* osOpenHandleIn = reinterpret_cast<void*>(1);
    int headerReadCalls = 0;
    int32 headerReadSize = -1;
    // CFileMgr
    unsigned long long headerHandle = 0x1234;
    std::string openName, openMode, setDir;
    int closeFileCalls = 0;
    unsigned long long closeFileHandle = 0;
    int seekCalls = 0;
    unsigned long long seekFile = 0;
    int32 seekOffset = -1, seekWhence = -1;
    // CMemoryMgr
    std::vector<unsigned long> mallocSizes;
    std::vector<void*> freed;
    // ZIP
    int zipCreateCalls = 0;
    std::string zipCreatePath;
    int findCalls = 0;
    std::string findName;
    int findResult = 0;
    // CAEDataStream
    int streamCtorCalls = 0, streamDtorCalls = 0;
    int streamID = -1, streamStart = -1, streamSize = -1;
    bool streamEncrypted = true;
    std::string streamFile;
    bool streamInitResult = true;
    int streamSeekCalls = 0;
    long streamSeekOffset = -1;
    int streamSeekWhence = -1;
    bool headerSetAtSeek = false;
} g;

static uint8 headerData[sizeof(tTrackHeader)];
static int32 headerPos = 0;

static void reset() {
    g = decltype(g){};
    headerPos = 0;
    std::memset(headerData, 0, sizeof(headerData));
}

// --- weak stubs: already reversed (CFileMgr, CMemoryMgr,
// CAEDataStream), out-of-line, first ---
__attribute__((weak)) unsigned long long
CFileMgr::OpenFile(const char* name, const char* mode) {
    g.events.push_back("filemgr-open");
    g.openName = name;
    g.openMode = mode;
    return g.headerHandle;
}
__attribute__((weak)) int32
CFileMgr::CloseFile(unsigned long long file) {
    ++g.closeFileCalls;
    g.closeFileHandle = file;
    return 0;
}
__attribute__((weak)) void CFileMgr::SetDir(const char* dir) {
    g.events.push_back("setdir");
    g.setDir = dir;
}
__attribute__((weak)) bool CFileMgr::Seek(unsigned long long file,
                                          int32 offset, int32 whence) {
    ++g.seekCalls;
    g.seekFile = file;
    g.seekOffset = offset;
    g.seekWhence = whence;
    headerPos = offset;
    return true;
}
__attribute__((weak)) void* CMemoryMgr::Malloc(unsigned long size) {
    g.mallocSizes.push_back(size);
    return std::malloc(size);
}
__attribute__((weak)) void CMemoryMgr::Free(void* ptr) {
    g.freed.push_back(ptr);
    std::free(ptr);
}
__attribute__((weak))
CAEDataStream::CAEDataStream(int ID, char* file, int start, int size,
                             bool encrypted)
    : m_pHeader(nullptr), m_File(nullptr), m_pFileName(file),
      m_bInitialised(false), m_cur(0), m_start(0), m_size(0),
      m_ID(ID), m_bEncrypted(encrypted), m_cRefs(0) {
    g.events.push_back("stream-ctor");
    ++g.streamCtorCalls;
    g.streamID = ID;
    g.streamFile = file;
    g.streamStart = start;
    g.streamSize = size;
    g.streamEncrypted = encrypted;
}
__attribute__((weak)) CAEDataStream::~CAEDataStream() {
    ++g.streamDtorCalls;
}
__attribute__((weak)) bool CAEDataStream::Initialise() {
    g.events.push_back("stream-init");
    return g.streamInitResult;
}
__attribute__((weak)) int CAEDataStream::Seek(long offset, int whence) {
    ++g.streamSeekCalls;
    g.streamSeekOffset = offset;
    g.streamSeekWhence = whence;
    g.headerSetAtSeek = m_pHeader != nullptr;
    return 0;
}

// --- strong stubs: not yet reversed (OS_File*, ZIP) ---
int32 OS_FileOpen(OSFileDataArea area, void** handle, const char* name,
                  OSFileAccessType access) {
    g.events.push_back(std::string("os-open:") + name);
    ++g.osOpenCalls;
    g.osOpenPath = name;
    g.osOpenArea = static_cast<int>(area);
    g.osOpenAccess = static_cast<int>(access);
    g.osOpenHandleIn = *handle;
    if (std::strstr(name, "STRMPAKS")) {
        if (g.packOpenResult != 0)
            return g.packOpenResult;
        g.packFile.pos = 0;
        *handle = &g.packFile;
    } else {
        if (g.trackOpenResult != 0)
            return g.trackOpenResult;
        g.trackFile.pos = 0;
        *handle = &g.trackFile;
    }
    return 0;
}
int32 OS_FileClose(void*) {
    ++g.osCloseCalls;
    return 0;
}
int32 OS_FileSize(void* handle) {
    return static_cast<FakeFile*>(handle)->size;
}
int32 OS_FileRead(void* handle, void* buffer, int32 size) {
    if (handle == reinterpret_cast<void*>(g.headerHandle)) {
        ++g.headerReadCalls;
        g.headerReadSize = size;
        // One canned header served at any seek offset.
        std::memcpy(buffer, headerData,
                    static_cast<std::size_t>(size));
        headerPos += size;
        return size;
    }
    FakeFile* file = static_cast<FakeFile*>(handle);
    std::memcpy(buffer, file->data + file->pos,
                static_cast<std::size_t>(size));
    file->pos += size;
    return size;
}

// Fake ZIPFile with the DWARF layout: vptr, entries
// OSArray at +0x08. Find is vtable slot 0.
struct FakeZipEntry {
    uint32 offset;
    uint32 length;
    char* filename;
};
struct FakeZIP {
    void* vptr;
    uint32 numAlloced;
    uint32 numEntries;
    FakeZipEntry* entries;
};
static int fakeFind(ZIPFile*, const char* name) {
    ++g.findCalls;
    g.findName = name;
    return g.findResult;
}
static void* fakeVtable[] = {reinterpret_cast<void*>(&fakeFind)};
static FakeZipEntry fakeEntries[] = {{111, 222, nullptr},
                                     {333, 444, nullptr}};
static FakeZIP fakeZip = {fakeVtable, 2, 2, fakeEntries};

ZIPFile* ZIP_FileCreate(const char* name) {
    g.events.push_back("zip-create");
    ++g.zipCreateCalls;
    g.zipCreatePath = name;
    return reinterpret_cast<ZIPFile*>(&fakeZip);
}

static void setHeaderBeat(int i, int32 time, int32 type) {
    tTrackHeader* header = reinterpret_cast<tTrackHeader*>(headerData);
    header->BeatInfoList[i].Time = time;
    header->BeatInfoList[i].Type = type;
}

// Loader with manually installed tables (m_bInitialised
// left false on purpose: GetDataStream must not check it).
static void installTables(CAEMP3TrackLoader& loader,
                          tTrackLookup* tracks, uint32 numTracks,
                          tStreamPackFile* packs, uint32 numPacks,
                          ZIPFile** zips, uint32 numZips) {
    loader.m_numTracks = numTracks;
    loader.m_numPacks = numPacks;
    loader.m_pTrackLookupTable = tracks;
    loader.m_pStreamPackTable = packs;
    loader.headerFile = g.headerHandle;
    loader.zipFiles.numAlloced = numZips;
    loader.zipFiles.numEntries = numZips;
    loader.zipFiles.dataPtr = zips;
}

int main() {
    // Layout (also static-asserted in the header).
    CHECK(sizeof(CAEMP3TrackLoader) == 0x38);
    CHECK(sizeof(tTrackHeader) == 0x1F84);

    // Ctor: only m_bInitialised + zipFiles cleared, the
    // rest keeps its poison (quirk).
    {
        reset();
        alignas(CAEMP3TrackLoader) uint8 storage[sizeof(CAEMP3TrackLoader)];
        std::memset(storage, 0xA5, sizeof(storage));
        CAEMP3TrackLoader* loader = new (storage) CAEMP3TrackLoader;
        CHECK(!loader->m_bInitialised);
        CHECK(loader->zipFiles.numAlloced == 0);
        CHECK(loader->zipFiles.numEntries == 0);
        CHECK(loader->zipFiles.dataPtr == nullptr);
        CHECK(loader->m_numTracks == 0xA5A5A5A5u);
        CHECK(loader->m_numPacks == 0xA5A5A5A5u);
        loader->~CAEMP3TrackLoader();
        CHECK(g.freed.empty());
        CHECK(g.closeFileCalls == 0);
    }

    // Dtor uninitialised: zip array storage freed, element
    // not deleted, tables/header untouched.
    {
        reset();
        alignas(CAEMP3TrackLoader) uint8 storage[sizeof(CAEMP3TrackLoader)];
        CAEMP3TrackLoader* loader = new (storage) CAEMP3TrackLoader;
        void* trackPtr = std::malloc(12);
        loader->m_pTrackLookupTable =
            static_cast<tTrackLookup*>(trackPtr);
        loader->zipFiles.dataPtr =
            static_cast<ZIPFile**>(std::malloc(sizeof(ZIPFile*)));
        loader->zipFiles.dataPtr[0] =
            reinterpret_cast<ZIPFile*>(&fakeZip);
        loader->zipFiles.numAlloced = loader->zipFiles.numEntries = 1;
        loader->~CAEMP3TrackLoader();
        CHECK(g.freed.empty());
        CHECK(g.closeFileCalls == 0);
        // (zipFiles zeroing by ~OSArray is internal;
        // observable part: element not deleted, below.)
        std::free(trackPtr);
        // fakeZip element was not deleted (still usable).
        CHECK(fakeZip.numEntries == 2);
    }

    // Dtor initialised: both tables freed, header closed
    // and nulled, table pointers left dangling (quirk).
    {
        reset();
        alignas(CAEMP3TrackLoader) uint8 storage[sizeof(CAEMP3TrackLoader)];
        CAEMP3TrackLoader* loader = new (storage) CAEMP3TrackLoader;
        loader->m_bInitialised = true;
        loader->m_pTrackLookupTable =
            static_cast<tTrackLookup*>(std::malloc(12));
        loader->m_pStreamPackTable =
            static_cast<tStreamPackFile*>(std::malloc(16));
        loader->headerFile = 0x9999;
        void* trackPtr = loader->m_pTrackLookupTable;
        void* packPtr = loader->m_pStreamPackTable;
        loader->~CAEMP3TrackLoader();
        CHECK(g.freed.size() == 2);
        CHECK(g.freed[0] == trackPtr);
        CHECK(g.freed[1] == packPtr);
        CHECK(g.closeFileCalls == 1);
        CHECK(g.closeFileHandle == 0x9999);
        // (headerFile nulled, table pointers and
        // m_bInitialised left as-is: internal, TERAMATI
        // in disassembly.)
    }

    // SwapEndianness is a no-op.
    {
        tTrackLookup entry = {3, {0, 0, 0}, 0x11223344, 0x55667788};
        SwapEndianness(&entry);
        CHECK(entry.PackFile == 3);
        CHECK(entry.FileOffset == 0x11223344u);
        CHECK(entry.NumBytes == 0x55667788u);
    }

    // Table loading + Initialise success.
    {
        reset();
        static tStreamPackFile packs[2] = {};
        std::strcpy(packs[0].BaseFilename, "STRM1");
        packs[0].FileLSN = 10;
        std::strcpy(packs[1].BaseFilename, "STRM2");
        packs[1].FileLSN = 20;
        static tTrackLookup tracks[3] = {};
        tracks[0] = {0, {0, 0, 0}, 100, 1000};
        tracks[1] = {0, {0, 0, 0}, 50, 2000};
        tracks[2] = {1, {0, 0, 0}, 7, 3000};
        g.packFile = {reinterpret_cast<const uint8*>(packs), 32, 0};
        g.trackFile = {reinterpret_cast<const uint8*>(tracks), 36, 0};

        {
        CAEMP3TrackLoader loader;
        CHECK(loader.Initialise());
        CHECK(loader.m_bInitialised);
        CHECK(loader.m_numPacks == 2);
        CHECK(loader.m_numTracks == 3);
        CHECK(loader.headerFile == g.headerHandle);
        CHECK(std::strcmp(loader.m_pStreamPackTable[1].BaseFilename,
                          "STRM2") == 0);
        CHECK(loader.m_pStreamPackTable[1].FileLSN == 20);
        CHECK(loader.m_pTrackLookupTable[2].PackFile == 1);
        CHECK(loader.m_pTrackLookupTable[2].NumBytes == 3000);
        // zipFiles: 2 zeroed slots, shrunk to exact fit.
        CHECK(loader.zipFiles.numEntries == 2);
        CHECK(loader.zipFiles.numAlloced == 2);
        CHECK(loader.zipFiles.dataPtr[0] == nullptr);
        CHECK(loader.zipFiles.dataPtr[1] == nullptr);
        CHECK(g.osOpenArea == 0);
        CHECK(g.osOpenAccess == 0);
        CHECK(g.osOpenHandleIn == nullptr);
        CHECK(g.osCloseCalls == 2);
        CHECK(g.openName == "AUDIO/CONFIG/TRKHEAD.DAT");
        CHECK(g.openMode == "rb");
        CHECK(g.events.size() == 3);
        CHECK(g.events[0] == "os-open:AUDIO\\CONFIG\\STRMPAKS.DAT");
        CHECK(g.events[1] == "os-open:AUDIO\\CONFIG\\TRAKLKUP.DAT");
        CHECK(g.events[2] == "filemgr-open");
        } // scope-exit dtor frees tables + closes header
        CHECK(g.freed.size() == 2);
        CHECK(g.closeFileCalls == 1);
    }

    // LoadStreamPackTable appends to existing zipFiles and
    // truncates a non-multiple size.
    {
        reset();
        static uint8 packBytes[40] = {};
        g.packFile = {packBytes, 40, 0};
        CAEMP3TrackLoader loader;
        loader.zipFiles.dataPtr =
            static_cast<ZIPFile**>(std::malloc(sizeof(ZIPFile*)));
        loader.zipFiles.dataPtr[0] =
            reinterpret_cast<ZIPFile*>(&fakeZip);
        loader.zipFiles.numAlloced = loader.zipFiles.numEntries = 1;
        CHECK(loader.LoadStreamPackTable());
        CHECK(loader.m_numPacks == 2); // 40 / 16
        CHECK(loader.zipFiles.numEntries == 3);
        CHECK(loader.zipFiles.numAlloced == 3);
        CHECK(loader.zipFiles.dataPtr[0] ==
              reinterpret_cast<ZIPFile*>(&fakeZip));
        CHECK(loader.zipFiles.dataPtr[1] == nullptr);
        CHECK(loader.zipFiles.dataPtr[2] == nullptr);
        std::free(loader.m_pStreamPackTable);
    }

    // Initialise failures: pack, then track, then header.
    {
        reset();
        g.packOpenResult = 1;
        CAEMP3TrackLoader loader;
        CHECK(!loader.Initialise());
        CHECK(!loader.m_bInitialised);
        CHECK(g.osOpenCalls == 1);
        CHECK(g.openName.empty());
    }
    {
        reset();
        static uint8 packBytes[16] = {};
        g.packFile = {packBytes, 16, 0};
        g.trackOpenResult = 1;
        {
        CAEMP3TrackLoader loader;
        CHECK(!loader.Initialise());
        CHECK(!loader.m_bInitialised);
        CHECK(loader.m_numPacks == 1); // pack table stays
        CHECK(g.openName.empty());
        std::free(loader.m_pStreamPackTable);
        }
        CHECK(g.freed.empty()); // dtor frees nothing (quirk)
    }
    {
        reset();
        static uint8 packBytes[16] = {};
        static uint8 trackBytes[12] = {};
        g.packFile = {packBytes, 16, 0};
        g.trackFile = {trackBytes, 12, 0};
        g.headerHandle = 0;
        CAEMP3TrackLoader loader;
        CHECK(!loader.Initialise());
        CHECK(!loader.m_bInitialised);
        CHECK(loader.headerFile == 0);
        std::free(loader.m_pStreamPackTable);
        std::free(loader.m_pTrackLookupTable);
    }

    // GetDataStream guards + success + beat compaction.
    {
        reset();
        static tTrackLookup tracks[4] = {};
        tracks[0] = {0, {0, 0, 0}, 100, 0};
        tracks[1] = {0, {0, 0, 0}, 50, 0};
        tracks[2] = {0, {0, 0, 0}, 200, 0};
        tracks[3] = {5, {0, 0, 0}, 0, 0}; // pack past the end
        static tStreamPackFile packs[1] = {};
        std::strcpy(packs[0].BaseFilename, "STRM1");
        ZIPFile* zips[1] = {nullptr};
        CAEMP3TrackLoader loader;
        installTables(loader, tracks, 4, packs, 1, zips, 1);
        CHECK(!loader.m_bInitialised);

        CHECK(loader.GetDataStream(4) == nullptr); // == numTracks
        CHECK(loader.GetDataStream(99) == nullptr);
        CHECK(loader.GetDataStream(3) == nullptr); // pack 5 > 1
        CHECK(g.zipCreateCalls == 0);

        // Header: sentinel Type 33 at odd index 3.
        setHeaderBeat(0, 10, 1);
        setHeaderBeat(1, 20, 2);
        setHeaderBeat(2, 30, 3);
        setHeaderBeat(3, 40, 33);
        setHeaderBeat(4, 999, 7);
        tTrackHeader* hdr =
            reinterpret_cast<tTrackHeader*>(headerData);
        hdr->Streams[0] = {12345, 44100, -100};
        hdr->NumStreams = 1;
        g.findResult = 1;

        CAEDataStream* stream = loader.GetDataStream(2);
        CHECK(stream != nullptr);
        // Count: pack-0 offsets <= 200 are 100, 50, 200.
        CHECK(g.findName == "Track_003.mp3");
        CHECK(g.zipCreateCalls == 1);
        CHECK(g.zipCreatePath == "AUDIO\\STREAMS\\STRM1.osw");
        CHECK(zips[0] == reinterpret_cast<ZIPFile*>(&fakeZip));
        CHECK(g.streamID == 2);
        CHECK(g.streamFile == "AUDIO\\STREAMS\\STRM1.osw");
        CHECK(g.streamStart == 333); // zip entry 1 offset
        CHECK(g.streamSize == 444);  // zip entry 1 length
        CHECK(!g.streamEncrypted);
        CHECK(g.setDir == "");
        CHECK(g.seekFile == g.headerHandle);
        CHECK(g.seekOffset ==
              static_cast<int32>(2 * sizeof(tTrackHeader)));
        CHECK(g.seekWhence == 0);
        CHECK(g.headerReadCalls == 1);
        CHECK(g.headerReadSize ==
              static_cast<int32>(sizeof(tTrackHeader)));
        CHECK(g.streamSeekCalls == 1);
        CHECK(g.streamSeekOffset == 0);
        CHECK(g.streamSeekWhence == 0);
        CHECK(g.headerSetAtSeek);
        // Order: zip-create, stream-ctor, setdir, init.
        CHECK(g.events.size() == 4);
        CHECK(g.events[0] == "zip-create");
        CHECK(g.events[1] == "stream-ctor");
        CHECK(g.events[2] == "setdir");
        CHECK(g.events[3] == "stream-init");
        // Compaction: even beats + sentinel, then Time -1.
        CHECK(stream->m_pHeader->BeatInfoList[0].Time == 10);
        CHECK(stream->m_pHeader->BeatInfoList[0].Type == 1);
        CHECK(stream->m_pHeader->BeatInfoList[1].Time == 30);
        CHECK(stream->m_pHeader->BeatInfoList[1].Type == 3);
        CHECK(stream->m_pHeader->BeatInfoList[2].Time == 40);
        CHECK(stream->m_pHeader->BeatInfoList[2].Type == 33);
        CHECK(stream->m_pHeader->BeatInfoList[3].Time == -1);
        CHECK(stream->m_pHeader->BeatInfoList[999].Time == -1);
        CHECK(stream->m_pHeader->Streams[0].NumBytes == 12345);
        CHECK(stream->m_pHeader->Streams[0].Frequency == 44100);
        CHECK(stream->m_pHeader->NumStreams == 1);
        delete[] stream->m_pFileName;
        delete stream->m_pHeader;
        delete stream;

        // Second request reuses the cached ZIP.
        g.events.clear();
        stream = loader.GetDataStream(1); // offset 50: count 1
        CHECK(stream != nullptr);
        CHECK(g.zipCreateCalls == 1);
        CHECK(g.findName == "Track_001.mp3");
        delete[] stream->m_pFileName;
        delete stream->m_pHeader;
        delete stream;
        loader.zipFiles.dataPtr = nullptr; // stack array
        loader.zipFiles.numAlloced = loader.zipFiles.numEntries = 0;
    }

    // Pack == m_numPacks passes the guard (quirk): with
    // one extra table/zip slot installed it succeeds.
    {
        reset();
        static tTrackLookup tracks[1] = {};
        tracks[0] = {1, {0, 0, 0}, 0, 0};
        static tStreamPackFile packs[2] = {};
        std::strcpy(packs[1].BaseFilename, "EXTRA");
        ZIPFile* zips[2] = {nullptr, nullptr};
        CAEMP3TrackLoader loader;
        installTables(loader, tracks, 1, packs, 1, zips, 2);
        setHeaderBeat(0, 5, 0); // first Type 0: no compaction
        setHeaderBeat(1, 6, 9);
        CAEDataStream* stream = loader.GetDataStream(0);
        CHECK(stream != nullptr);
        CHECK(g.zipCreatePath == "AUDIO\\STREAMS\\EXTRA.osw");
        CHECK(stream->m_pHeader->BeatInfoList[0].Time == 5);
        CHECK(stream->m_pHeader->BeatInfoList[1].Time == 6);
        CHECK(stream->m_pHeader->BeatInfoList[1].Type == 9);
        delete[] stream->m_pFileName;
        delete stream->m_pHeader;
        delete stream;
        loader.zipFiles.dataPtr = nullptr;
        loader.zipFiles.numAlloced = loader.zipFiles.numEntries = 0;
    }

    // No Type 33 beat: whole list filled with Time -1.
    {
        reset();
        static tTrackLookup tracks[1] = {};
        tracks[0] = {0, {0, 0, 0}, 0, 0};
        static tStreamPackFile packs[1] = {};
        std::strcpy(packs[0].BaseFilename, "STRM1");
        ZIPFile* zips[1] = {reinterpret_cast<ZIPFile*>(&fakeZip)};
        CAEMP3TrackLoader loader;
        installTables(loader, tracks, 1, packs, 1, zips, 1);
        for (int i = 0; i < 1000; ++i)
            setHeaderBeat(i, i, 1);
        CAEDataStream* stream = loader.GetDataStream(0);
        CHECK(stream != nullptr);
        CHECK(stream->m_pHeader->BeatInfoList[0].Time == -1);
        CHECK(stream->m_pHeader->BeatInfoList[500].Time == -1);
        CHECK(stream->m_pHeader->BeatInfoList[999].Time == -1);
        delete[] stream->m_pFileName;
        delete stream->m_pHeader;
        delete stream;
        loader.zipFiles.dataPtr = nullptr;
        loader.zipFiles.numAlloced = loader.zipFiles.numEntries = 0;
    }

    // Find failure and stream Initialise failure.
    {
        reset();
        static tTrackLookup tracks[1] = {};
        tracks[0] = {0, {0, 0, 0}, 0, 0};
        static tStreamPackFile packs[1] = {};
        std::strcpy(packs[0].BaseFilename, "STRM1");
        ZIPFile* zips[1] = {reinterpret_cast<ZIPFile*>(&fakeZip)};
        CAEMP3TrackLoader loader;
        installTables(loader, tracks, 1, packs, 1, zips, 1);
        g.findResult = -1;
        CHECK(loader.GetDataStream(0) == nullptr);
        CHECK(g.streamCtorCalls == 0);
        g.findResult = 0;
        g.streamInitResult = false;
        CHECK(loader.GetDataStream(0) == nullptr);
        CHECK(g.streamCtorCalls == 1);
        CHECK(g.streamDtorCalls == 1);
        CHECK(g.setDir == "");
        CHECK(g.seekCalls == 0); // header never read
        CHECK(g.headerReadCalls == 0);
        loader.zipFiles.dataPtr = nullptr;
        loader.zipFiles.numAlloced = loader.zipFiles.numEntries = 0;
    }

    if (failures == 0)
        std::printf("all tests passed\n");
    return failures ? 1 : 0;
}
