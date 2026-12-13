#pragma once

#include "../../core/Types.h"
#include "Sprite2d.h" // RwTexture / RwRaster (DWARF layout)

// TextureDatabaseRuntime — original in RWMBR/SDK/src/texdb/
// batexdb_runtime.cpp, declared in batexdb.h:601 (DWARF), size
// 0x118, derived from TextureDatabase (batexdb.h:516, size 0xA8).
// All 29 ledger TextureDatabaseRuntime symbols (0x285630..
// 0x287CAC) are reimplemented in TextureDatabaseRuntime.cpp from
// the arm64 disassembly of the locked target. Status: reversed,
// NOT yet verified on device (verified only by Farhan after a
// real-device test).
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Entry status values (bits 12..15 of the packed bitfield word,
// TERAMATI from every transition): 0 = unloaded, 1 = queued
// unrendered, 2 = queued rendered/priority, 3 = fully loaded,
// 4 = streaming stopped (re-stream on next GetRWTexture),
// 5 = queued for deletion. streamMode (bits 8..11): 1 = load
// full immediately in GetRWTexture, 2 = priority queue, else
// unrendered queue. Entry flags (uint16 at +0xE): bit1 = has
// parent texture, bit2 = affiliate (instance union holds
// matchingName), bit4 = has detail texture.
//
// CONFLICTS / DEDUPE for the coordinator (do not include
// together):
// - HUD/Radar.cpp + tests/test_radar.cpp define a partial
//   TextureDatabaseRuntime (GetDatabase/Register/GetTexture,
//   the last wrongly non-static; DWARF says static). Replace
//   with this header. HUD/Widget.h and HUD/TouchInterface.h
//   only forward-declare it (compatible).
// - Core/Streaming.cpp declares UpdateStreaming through an
//   asm-label free function; the real static below supersedes
//   it (same mangled name).
// - TextureDatabase / TextureDatabaseEntry / TextureCategory /
//   TextureListing(Container) / TDBArray are defined here
//   (minimal, DWARF layout) because no other TU defines them
//   yet. TextureDatabase's ctor/dtor are inline here only so
//   the base vtable/typeinfo are emitted without stubbing;
//   when TextureDatabase itself is reversed, move its dtor
//   (0x283808) to that TU and dedupe. Its other methods stay
//   external declarations below.
// - RwTexture/RwRaster come from Sprite2d.h; RwRaster's
//   privateFlags (+0x40, DWARF) is inside its pad28 there and
//   is reached by offset in the .cpp. Add the named member to
//   Sprite2d.h at integration.

#include <cstdlib>
#include <cstring>

extern "C" char* strdup(const char*);

// batexdb.h:60 (DWARF values TERAMATI).
enum TextureDatabaseFormat : int32 {
    DF_UNC = 0,
    DF_DXT = 1,
    DF_360 = 2,
    DF_PS3 = 3,
    DF_PVR = 4,
    DF_ETC = 5,
    DF_Default = 6,
    DF_ALL = 7,
};

// OSFile is a void* typedef (OSFile.h:44, DWARF).
using OSFile = void*;

// TDBArray<T> (batexdb.h:73, size 0x10). Method bodies are
// reconstructed from their inlined forms in this TU (TERAMATI):
// Reserve grows to needed*3/2+3, Preallocate/Shrink are exact,
// Remove shifts, RemoveUnordered swap-removes, the dtor is
// Dealloc. INFERENSI: exact return values of Add/Insert/
// AddZeroed (callers here ignore them) and Pop/Last/Clear
// bodies (not exercised in this TU).
template <typename T>
struct TDBArray {
    uint32 numAlloced = 0; // 0x00
    uint32 numEntries = 0; // 0x04
    T* dataPtr = nullptr;  // 0x08

    TDBArray() = default;
    // Allocates and zeroes n elements, numEntries = n
    // (TERAMATI in SortEntries' temporaries).
    explicit TDBArray(int32 n) {
        if (n > 0) {
            numAlloced = numEntries = (uint32)n;
            dataPtr = (T*)std::malloc(sizeof(T) * (uint32)n);
            std::memset((void*)dataPtr, 0, sizeof(T) * (uint32)n);
        }
    }
    TDBArray(const TDBArray& other) { *this = other; }
    TDBArray& operator=(const TDBArray& other) {
        Dealloc();
        if (other.numEntries) {
            Preallocate(other.numEntries);
            numEntries = other.numEntries;
            std::memmove((void*)dataPtr, other.dataPtr,
                         sizeof(T) * numEntries);
        }
        return *this;
    }
    ~TDBArray() { Dealloc(); }

    void Realloc(uint32 newAlloced, bool copy) {
        T* newData = (T*)std::malloc(sizeof(T) * newAlloced);
        if (dataPtr) {
            if (copy)
                std::memmove((void*)newData, dataPtr,
                             sizeof(T) * numEntries);
            std::free(dataPtr);
        }
        numAlloced = newAlloced;
        dataPtr = newData;
    }
    void Preallocate(uint32 n) {
        if (numAlloced < n)
            Realloc(n, true);
    }
    void Reserve(uint32 needed) {
        if (numAlloced < needed) {
            uint32 newAlloced = needed * 3 / 2 + 3;
            if (newAlloced != numAlloced)
                Realloc(newAlloced, true);
        }
    }
    uint32 Add(const T& value) {
        Reserve(numEntries + 1);
        dataPtr[numEntries] = value;
        return numEntries++;
    }
    uint32 AddZeroed(uint32 count) {
        Reserve(numEntries + count);
        std::memset((void*)(dataPtr + numEntries), 0, sizeof(T) * count);
        uint32 first = numEntries;
        numEntries += count;
        return first;
    }
    void AddArray(const T* values, uint32 count) {
        Reserve(numEntries + count);
        std::memmove((void*)(dataPtr + numEntries), values,
                     sizeof(T) * count);
        numEntries += count;
    }
    uint32 Insert(const T& value, uint32 pos) {
        Reserve(numEntries + 1);
        std::memmove((void*)(dataPtr + pos + 1), dataPtr + pos,
                     sizeof(T) * (numEntries - pos));
        dataPtr[pos] = value;
        return numEntries++;
    }
    void Remove(uint32 pos) {
        std::memmove((void*)(dataPtr + pos), dataPtr + pos + 1,
                     sizeof(T) * (numEntries - pos - 1));
        numEntries--;
    }
    void RemoveUnordered(uint32 pos) {
        dataPtr[pos] = dataPtr[numEntries - 1];
        numEntries--;
    }
    void RemoveItemUnordered(const T& value) {
        int32 pos = Find(value);
        if (pos >= 0)
            RemoveUnordered((uint32)pos);
    }
    T Pop() { return dataPtr[--numEntries]; }
    T& Last() { return dataPtr[numEntries - 1]; }
    const T& Last() const { return dataPtr[numEntries - 1]; }
    void Clear() { numEntries = 0; }
    void Dealloc() {
        numEntries = 0;
        if (dataPtr) {
            std::free(dataPtr);
            dataPtr = nullptr;
        }
        numAlloced = 0;
    }
    int32 Find(const T& value) const {
        for (uint32 i = 0; i < numEntries; i++)
            if (dataPtr[i] == value)
                return (int32)i;
        return -1;
    }
    T* FindPointer(const T* value) const {
        for (uint32 i = 0; i < numEntries; i++)
            if (&dataPtr[i] == value)
                return &dataPtr[i];
        return nullptr;
    }
    uint32 n() const { return numEntries; }
    T& operator[](uint32 i) { return dataPtr[i]; }
    const T& operator[](uint32 i) const { return dataPtr[i]; }
    void Shrink() {
        if (numAlloced != numEntries)
            Realloc(numEntries, true);
    }
};
VALIDATE_SIZE(TDBArray<uint32>, 0x10);
VALIDATE_OFFSET(TDBArray<uint32>, numEntries, 0x4);
VALIDATE_OFFSET(TDBArray<uint32>, dataPtr, 0x8);

// TextureListing (batexdb.h:277, size 0x08, packed in file).
struct TextureListing {
    uint16 nameHash;          // 0x00
    uint16 format;            // 0x02
    uint16 width;             // 0x04
    uint16 height : 15;       // 0x06 bits 0..14
    uint16 hasMipChain : 1;   // 0x06 bit 15

    uint32 GetTotalSize() const;  // external
    uint32 GetRLESegSize() const; // external
};
VALIDATE_SIZE(TextureListing, 0x8);
VALIDATE_OFFSET(TextureListing, width, 0x4);

// TextureListingContainer (batexdb.h:294, size 0x15, packed).
#pragma pack(push, 1)
struct TextureListingContainer {
    TextureListing listing; // 0x00
    void* data;             // 0x08
    uint32 dataSize;        // 0x10
    bool ownsData;          // 0x14

    ~TextureListingContainer(); // external (0x2852xx TU)
};
#pragma pack(pop)
VALIDATE_SIZE(TextureListingContainer, 0x15);
VALIDATE_OFFSET(TextureListingContainer, data, 0x8);
VALIDATE_OFFSET(TextureListingContainer, dataSize, 0x10);
VALIDATE_OFFSET(TextureListingContainer, ownsData, 0x14);

// TextureCategory (batexdb.h:332, size 0x18).
struct TextureCategory {
    const char* name;        // 0x00
    uint32 onFootPriority;   // 0x08
    uint32 slowCarPriority;  // 0x0C
    uint32 fastCarPriority;  // 0x10
    uint16 defaultFormat;    // 0x14
    uint16 defaultStreamMode;// 0x16
};
VALIDATE_SIZE(TextureCategory, 0x18);
VALIDATE_OFFSET(TextureCategory, onFootPriority, 0x8);
VALIDATE_OFFSET(TextureCategory, defaultFormat, 0x14);

struct TextureDatabaseEntry;

// TextureDatabaseEntry (batexdb.h:352, size 0x1F, packed;
// width/height/instance are unaligned, TERAMATI).
#pragma pack(push, 1)
struct TextureDatabaseEntry {
    const char* name;        // 0x00
    uint32 nameHash;         // 0x08
    uint16 format : 4;       // 0x0C bits 0..3
    uint16 alphaFormat : 4;  // 0x0C bits 4..7
    uint16 streamMode : 4;   // 0x0C bits 8..11
    uint16 status : 4;       // 0x0C bits 12..15
    uint16 flags;            // 0x0E
    uint8 category;          // 0x10
    uint8 detailTexture;     // 0x11 (1-based detailTextures idx)
    uint8 detailTiling;      // 0x12
    uint16 width;            // 0x13
    uint16 height;           // 0x15
    union {                  // 0x17
        RwTexture* instance;
        const char* matchingName; // when flags & 4 (affiliate)
    };

    RwTexture* LoadInstance(const TextureListingContainer& c);
    RwTexture* LoadPNG(const char* filename);
};
#pragma pack(pop)
VALIDATE_SIZE(TextureDatabaseEntry, 0x1F);
VALIDATE_OFFSET(TextureDatabaseEntry, nameHash, 0x8);
VALIDATE_OFFSET(TextureDatabaseEntry, flags, 0xE);
VALIDATE_OFFSET(TextureDatabaseEntry, category, 0x10);
VALIDATE_OFFSET(TextureDatabaseEntry, width, 0x13);
VALIDATE_OFFSET(TextureDatabaseEntry, instance, 0x17);

// TextureDatabase (batexdb.h:516, size 0xA8). Only the layout
// and the ctor/dtor (inlined into Load / the runtime dtor in
// the original) are defined here; the rest is external.
class TextureDatabase {
public:
    const char* name; // 0x08 (vptr at 0x00)
    TDBArray<TextureCategory> categories;          // 0x10
    TDBArray<TextureDatabaseEntry> entries;        // 0x20
    TDBArray<TextureListingContainer> thumbs[6];   // 0x30
    TDBArray<void*> toFree;                        // 0x90
    TextureDatabaseFormat loadedFormat;            // 0xA0
    // 0xA4 padding to 0xA8

    // Inlined in the original (no standalone symbol): vptr,
    // zeroed arrays, name = strdup(name). loadedFormat is NOT
    // initialised by the original ctor (TERAMATI: the memset
    // stops at +0xA0); Load stores it before any use.
    explicit TextureDatabase(const char* name_)
        : name(strdup(name_)) {}

    // Body from 0x283808 (TERAMATI); inline here only to emit
    // the base vtable/typeinfo. Member TDBArrays then Dealloc
    // again (dataPtr already null, harmless).
    virtual ~TextureDatabase() {
        for (uint32 i = 0; i < entries.numEntries; i++) {
            std::free((void*)entries[i].name);
            if (entries[i].flags & 4)
                std::free((void*)entries[i].matchingName);
        }
        for (uint32 i = 0; i < categories.numEntries; i++)
            std::free((void*)categories[i].name);
        for (uint32 i = 0; i < toFree.numEntries; i++)
            std::free(toFree[i]);
        std::free((void*)name);
        toFree.Dealloc();
        for (int32 f = 5; f >= 0; f--) {
            for (uint32 i = 0; i < thumbs[f].numEntries; i++)
                thumbs[f][i].~TextureListingContainer();
            thumbs[f].Dealloc();
        }
        entries.Dealloc();
        categories.Dealloc();
    }

    int32 GetEntryIndex(const TextureDatabaseEntry* entry);
    const char* GetName() const { return name; }
    bool LoadEntries(bool a, bool b);       // external
    bool LoadThumbs(TextureDatabaseFormat format, bool b);
    bool LoadDataOffsets(TextureDatabaseFormat format,
                         TDBArray<uint32>& offsets,
                         OSFile& file, bool b);
    void GetPNGFilename(char* out, const char* entryName);
};
VALIDATE_SIZE(TextureDatabase, 0xA8);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(TextureDatabase, name, 0x8);
VALIDATE_OFFSET(TextureDatabase, categories, 0x10);
VALIDATE_OFFSET(TextureDatabase, entries, 0x20);
VALIDATE_OFFSET(TextureDatabase, thumbs, 0x30);
VALIDATE_OFFSET(TextureDatabase, toFree, 0x90);
VALIDATE_OFFSET(TextureDatabase, loadedFormat, 0xA0);
#pragma GCC diagnostic pop

class TextureDatabaseRuntime : public TextureDatabase {
public:
    // Statics (addresses TERAMATI via nm).
    static TDBArray<TextureDatabaseRuntime*> registered; // 0x89AA08
    static TDBArray<TextureDatabaseRuntime*> loaded;     // 0x89AA18
    static uint32 storedTexels;                          // 0x89AA28
    static char curParentName[64];                       // 0x89AA2C
    static TDBArray<RwTexture*> detailTextures;          // 0x89AA70
    static bool isWriteMode;                             // 0x89AA80

    TDBArray<uint32> priorityStreamingQueue;   // 0xA8
    TDBArray<uint32> renderedStreamingQueue;   // 0xB8
    TDBArray<uint32> unrenderedStreamingQueue; // 0xC8
    TDBArray<uint32> deletionQueue;            // 0xD8
    // streamFile/numHashes have no initialiser: the original
    // ctor leaves both uninitialised (TERAMATI in Load's
    // inlined construction); LoadDataOffsets/SortEntries set
    // them before use. Quirk kept.
    OSFile streamFile;                         // 0xE8
    TDBArray<uint32> fullDataOffsets;          // 0xF0
    TDBArray<uint32> hashOffsets;              // 0x100
    uint32 numHashes;                          // 0x110
    // 0x114 padding to 0x118

    // Inlined in the original (no standalone symbol).
    explicit TextureDatabaseRuntime(const char* name_)
        : TextureDatabase(name_) {}
    ~TextureDatabaseRuntime() override; // 0x28753C

    int32 GetEntry(const char* name, bool& hasParent); // 0x285630
    RwTexture* GetRWTexture(int32 index);              // 0x285710
    uint32 UpdateTextureStreaming(uint32 budget,
                                  uint32 queueKind);   // 0x286148
    uint32 DeleteTextures(uint32 maxTexels);           // 0x286054
    void MarkTexturesAsUnrendered();                   // 0x286238
    void SetAsRendered(uint32 index);                  // 0x286360
    void StopStreaming(uint32 index);                  // 0x28644C
    void QueueForDeletion(uint32 index);               // 0x286538
    void CancelDeletion(uint32 index);                 // 0x285CCC
    static void UpdateStreaming(float deltaTime,
                                bool force);           // 0x285DBC
    uint32 LoadFullTexture(uint32 index);              // 0x28582C
    void StreamFullTexture(uint32 index);              // 0x285B50
    void SortEntries(bool entriesOnly);                // 0x286CF8
    void ReloadEntries();                              // 0x287330
    void FullyLoad();                                  // 0x285D18
    void Unload();                                     // 0x287A94
    static TextureDatabaseRuntime* Load(
        const char* name, bool fullyLoad,
        TextureDatabaseFormat format);                 // 0x28771C
    static TextureDatabaseRuntime* GetDatabase(
        const char* name);                             // 0x287AF4
    // Declared in DWARF (batexdb.h:722) but inlined at every
    // call site; no standalone symbol. BELUM TERBUKTI body.
    static void SetParentName(const char* name);
    static void ListOverrun();                         // 0x287B8C
    static void Register(TextureDatabaseRuntime* db);  // 0x2865D8
    static void Unregister(TextureDatabaseRuntime* db);// 0x2866A4
    // Inlined in Register (no standalone symbol, TERAMATI).
    static bool IsRegistered(TextureDatabaseRuntime* db) {
        return registered.Find(db) >= 0;
    }
    static RwTexture* GetTexture(const char* name);    // 0x286718
    static TextureDatabaseRuntime* GetDatabaseFor(
        TextureDatabaseEntry* entry,
        uint32* outIndex);                             // 0x28699C
    static void RenderingTextureEntry(
        TextureDatabaseEntry* entry);                  // 0x286A24
    static void CanUnloadTextureEntry(
        TextureDatabaseEntry* entry);                  // 0x286AC4
    static void SetWriteMode(bool writeMode);          // 0x286CE4
};
VALIDATE_SIZE(TextureDatabaseRuntime, 0x118);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(TextureDatabaseRuntime, priorityStreamingQueue, 0xA8);
VALIDATE_OFFSET(TextureDatabaseRuntime, renderedStreamingQueue, 0xB8);
VALIDATE_OFFSET(TextureDatabaseRuntime, unrenderedStreamingQueue, 0xC8);
VALIDATE_OFFSET(TextureDatabaseRuntime, deletionQueue, 0xD8);
VALIDATE_OFFSET(TextureDatabaseRuntime, streamFile, 0xE8);
VALIDATE_OFFSET(TextureDatabaseRuntime, fullDataOffsets, 0xF0);
VALIDATE_OFFSET(TextureDatabaseRuntime, hashOffsets, 0x100);
VALIDATE_OFFSET(TextureDatabaseRuntime, numHashes, 0x110);
#pragma GCC diagnostic pop
