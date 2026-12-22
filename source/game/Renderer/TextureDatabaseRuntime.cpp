#include <cstdio>
#include "TextureDatabaseRuntime.h"

// TextureDatabaseRuntime bodies from the arm64 disassembly of
// the locked target (0x285630..0x287CAC). Reversed, NOT
// verified. Quirks are kept and marked; see the header for
// status/streamMode/flags values.

// ---- External symbols (mangled names TERAMATI via PLT/GOT) --
uint32 HashString(const char* name);
void OS_FileSetPosition(OSFile file, int32 position);
void OS_FileRead(OSFile file, void* dst, int32 size);
void OS_FileClose(OSFile file);
uint32 OS_TimeMS();
void RLEDecompress(uint8* dst, uint32 dstSize, const uint8* src,
                   uint32 segSize, uint32 segCount);
void TextureAnnihilate(RwTexture* texture);
void RwTextureDestroy(RwTexture* texture);
void CheckForPump();
bool UseHiDetailPlayer();

extern uint8 RQCaps[] asm("RQCaps");
extern int32 RasterExtOffset asm("RasterExtOffset");
extern bool pumpHack asm("pumpHack");

// Local to batexdb_runtime.cpp:1217 (DWARF); sort is the qsort
// comparator (returns a.hash - b.hash, TERAMATI at 0x287D14)
// and stays external here.
struct EntryIndex {
    uint32 index;
    int32 hash;
    static int32 sort(const void* a, const void* b);
};

namespace {
constexpr uint32 kMaxTexels = 0x2D00000; // streaming budget cap

// Texels of a loaded texture from the raster extension
// block. Field pertama ext adalah pointer RQTexture*
// (TERAMATI, sama seperti TextureDatabaseEntry::Delete);
// width/height dibaca dari tex itu di +8/+12, BUKAN
// inline di ext+8/ext+12 (batch66: DeleteTextures rev
// menghitung 0 texel, annihilate semua entry).
uint32 TextureTexels(RwTexture* texture) {
    const uint8* ext = (const uint8*)texture->raster +
                       RasterExtOffset;
    const uint8* tex = *(const uint8* const*)ext;
    return (uint32)(*(const int32*)(tex + 8) *
                    *(const int32*)(tex + 12));
}
} // namespace

TDBArray<TextureDatabaseRuntime*>
    TextureDatabaseRuntime::registered;
TDBArray<TextureDatabaseRuntime*> TextureDatabaseRuntime::loaded;
uint32 TextureDatabaseRuntime::storedTexels;
char TextureDatabaseRuntime::curParentName[64];
TDBArray<RwTexture*> TextureDatabaseRuntime::detailTextures;
bool TextureDatabaseRuntime::isWriteMode;

// 0x285630. Hash-only match (names are never compared, quirk);
// affiliate entries (flags & 4) restart the search with the
// matching name's hash, in the same database.
int32 TextureDatabaseRuntime::GetEntry(const char* name,
                                       bool& hasParent) {
    uint32 hash = HashString(name);
    for (;;) {
        uint32 bucket = hash % numHashes;
        uint32 end = hashOffsets[bucket + 1];
        for (uint32 i = hashOffsets[bucket]; i < end; i++) {
            if (entries[i].nameHash != hash)
                continue;
            hasParent = hasParent || (entries[i].flags & 2);
            if (!(entries[i].flags & 4))
                return (int32)i;
            hash = HashString(entries[i].matchingName);
            goto nextBucket;
        }
        return -1;
    nextBucket:;
    }
}

// 0x285710.
RwTexture* TextureDatabaseRuntime::GetRWTexture(int32 index) {
    if (index == -1)
        return nullptr;
    TextureDatabaseEntry& entry = entries[(uint32)index];
    if (entry.instance) {
        if (entry.status == 5) {
            // Cancel the pending deletion, keep the texture.
            deletionQueue.RemoveItemUnordered((uint32)index);
        } else if (entry.status == 4) {
            StreamFullTexture((uint32)index);
        }
    } else if (entry.streamMode == 1) {
        storedTexels += LoadFullTexture((uint32)index);
    } else {
        // Thumb first, then queue the full texture (quirk:
        // both happen on this path).
        entry.LoadInstance(thumbs[loadedFormat][(uint32)index]);
        StreamFullTexture((uint32)index);
    }
    return entry.instance;
}

// 0x28582C. Returns the loaded texture's texel count.
uint32 TextureDatabaseRuntime::LoadFullTexture(uint32 index) {
    TextureDatabaseEntry& entry = entries[index];
    if (loadedFormat == DF_UNC) {
        char filename[256];
        GetPNGFilename(filename, entry.name);
        entry.LoadPNG(filename);
    } else {
        TextureListingContainer container;
        OS_FileSetPosition(streamFile, (int32)fullDataOffsets[index]);
        OS_FileRead(streamFile, &container.listing, 8);
        container.dataSize = container.listing.GetTotalSize();
        container.ownsData = true;
        uint32 compressedSize, segCount;
        OS_FileRead(streamFile, &compressedSize, 4);
        OS_FileRead(streamFile, &segCount, 4);
        if (segCount) {
            uint8* src =
                (uint8*)std::malloc(compressedSize - 4);
            OS_FileRead(streamFile, src,
                        (int32)(compressedSize - 4));
            uint32 segSize = container.listing.GetRLESegSize();
            uint32 dstSize =
                ((container.dataSize + segSize - 1) &
                 (0u - segSize)) +
                7;
            dstSize &= ~7u;
            container.data = std::malloc(dstSize);
            std::memset(container.data, 0, dstSize);
            RLEDecompress((uint8*)container.data,
                          container.dataSize, src, segSize,
                          segCount);
            std::free(src);
        } else {
            uint32 dstSize = (container.dataSize + 7) & ~7u;
            container.data = std::malloc(dstSize);
            std::memset(container.data, 0, dstSize);
            OS_FileRead(streamFile, container.data,
                        (int32)container.dataSize);
        }
        // Half-resolution path: mip-chained listing on a
        // capable device, wide enough, category priority not
        // 10, entry format not 7 (all TERAMATI).
        if (container.listing.hasMipChain && RQCaps[8] &&
            container.listing.width >= 5 &&
            categories[entry.category].onFootPriority != 10 &&
            entry.format != 7) {
            TextureListingContainer half = container;
            half.ownsData = false;
            half.listing.width >>= 1;
            half.listing.height >>= 1;
            half.dataSize = half.listing.GetTotalSize();
            half.data = (uint8*)container.data +
                        container.dataSize - half.dataSize;
            entry.LoadInstance(half);
        } else {
            entry.LoadInstance(container);
        }
    } // container (and half) destroyed here, as in the original
    entry.status = 3;
    return TextureTexels(entry.instance);
}

// 0x285B50. No dedupe: queueing twice queues twice (quirk).
void TextureDatabaseRuntime::StreamFullTexture(uint32 index) {
    if (entries[index].streamMode == 2) {
        priorityStreamingQueue.Insert(index, 0);
        entries[index].status = 2;
    } else {
        unrenderedStreamingQueue.Add(index);
        entries[index].status = 1;
    }
}

// 0x285CCC. Status is left at 5 (quirk).
void TextureDatabaseRuntime::CancelDeletion(uint32 index) {
    deletionQueue.RemoveItemUnordered(index);
}

// 0x285D18.
void TextureDatabaseRuntime::FullyLoad() {
    for (uint32 i = 0; i < entries.numEntries; i++) {
        if (entries[i].flags & 4)
            continue; // affiliate
        if (entries[i].status != 3)
            storedTexels += LoadFullTexture(i);
        entries[i].instance->refCount++;
    }
}

// 0x285DBC.
void TextureDatabaseRuntime::UpdateStreaming(float deltaTime,
                                             bool force) {
    static int32 texelOverrun; // 0x89AA84
    // Texels per second by device class (rodata TERAMATI).
    static const float rates[2] = {512000.0f, 768000.0f};
    float rate = RQCaps[0xE] ? 225280.0f : rates[RQCaps[0xD]];
    int32 budget = texelOverrun + (int32)(rate * deltaTime);

    if ((int32)storedTexels > (int32)kMaxTexels || force) {
        int32 toDelete = (int32)storedTexels +
                         (budget > 0 ? budget * 2 : 0) -
                         (int32)kMaxTexels;
        for (int32 i = (int32)loaded.numEntries - 1;
             i >= 0 && (toDelete > 0 || force); i--) {
            uint32 deleted = loaded[(uint32)i]->DeleteTextures(
                force ? kMaxTexels : (uint32)toDelete);
            toDelete -= (int32)deleted;
            storedTexels -= deleted;
        }
    }

    for (uint32 kind = 0; kind < 3; kind++) {
        for (int32 i = (int32)loaded.numEntries - 1;
             i >= 0 && (budget > 0 || force); i--) {
            uint32 loadedHere =
                loaded[(uint32)i]->UpdateTextureStreaming(
                    force ? kMaxTexels : (uint32)budget, kind);
            budget -= (int32)loadedHere;
            storedTexels += loadedHere;
        }
    }

    for (uint32 i = 0; i < loaded.numEntries; i++)
        loaded[i]->MarkTexturesAsUnrendered();

    // Only a negative remainder is carried over; a positive
    // budget leaves the old overrun in place (quirk).
    if (budget < 0 && !force)
        texelOverrun = budget;
}

// 0x286054. Pops the deletion queue from the back; textures
// still referenced (refCount != 1) are dropped from the queue
// with status 3, as are zero-texel ones after annihilation.
uint32 TextureDatabaseRuntime::DeleteTextures(uint32 maxTexels) {
    uint32 deleted = 0;
    if (!maxTexels)
        return 0;
    while (deletionQueue.numEntries) {
        uint32 index = deletionQueue.Pop();
        TextureDatabaseEntry& entry = entries[index];
        RwTexture* texture = entry.instance;
        if (texture->refCount != 1) {
            entry.status = 3;
            continue;
        }
        uint32 texels = TextureTexels(texture);
        texture->refCount = 0;
        TextureAnnihilate(texture);
        entry.instance = nullptr;
        if (!texels) {
            entry.status = 3;
            continue;
        }
        deleted += texels;
        entry.status = 0;
        if (deleted >= maxTexels)
            break;
    }
    return deleted;
}

// 0x286148. queueKind: 0 priority, 1 rendered, 2 unrendered
// (popped from the back; the others from the front). Any
// other kind dereferences a null queue in the original.
uint32 TextureDatabaseRuntime::UpdateTextureStreaming(
    uint32 budget, uint32 queueKind) {
    TDBArray<uint32>* queue = queueKind == 0
                                  ? &priorityStreamingQueue
                              : queueKind == 1
                                  ? &renderedStreamingQueue
                              : queueKind == 2
                                  ? &unrenderedStreamingQueue
                                  : nullptr;
    OS_TimeMS(); // result discarded (quirk)
    uint32 loadedHere = 0;
    while (queue->numEntries) {
        uint32 index;
        if (queueKind == 2) {
            index = queue->Pop();
        } else {
            index = (*queue)[0];
            queue->Remove(0);
        }
        loadedHere += LoadFullTexture(index);
        if (budget != kMaxTexels && loadedHere > budget)
            break;
        CheckForPump();
    }
    return loadedHere;
}

// 0x286238.
void TextureDatabaseRuntime::MarkTexturesAsUnrendered() {
    if (!renderedStreamingQueue.numEntries)
        return;
    for (uint32 i = 0; i < renderedStreamingQueue.numEntries;
         i++)
        entries[renderedStreamingQueue[i]].status = 1;
    unrenderedStreamingQueue.AddArray(
        renderedStreamingQueue.dataPtr,
        renderedStreamingQueue.numEntries);
    renderedStreamingQueue.numEntries = 0;
}

// 0x286360. Adds to the rendered queue unconditionally and
// does not touch the entry status (quirks).
void TextureDatabaseRuntime::SetAsRendered(uint32 index) {
    unrenderedStreamingQueue.RemoveItemUnordered(index);
    renderedStreamingQueue.Add(index);
}

// 0x28644C. Status is not touched (quirk).
void TextureDatabaseRuntime::StopStreaming(uint32 index) {
    unrenderedStreamingQueue.RemoveItemUnordered(index);
    renderedStreamingQueue.RemoveItemUnordered(index);
    priorityStreamingQueue.RemoveItemUnordered(index);
}

// 0x286538. Status is not touched here (quirk); the caller
// (CanUnloadTextureEntry) sets it to 5.
void TextureDatabaseRuntime::QueueForDeletion(uint32 index) {
    deletionQueue.Add(index);
}

// 0x2865D8.
void TextureDatabaseRuntime::Register(
    TextureDatabaseRuntime* db) {
    if (!IsRegistered(db))
        registered.Add(db);
}

// 0x2866A4. Order-preserving removal, first match only.
void TextureDatabaseRuntime::Unregister(
    TextureDatabaseRuntime* db) {
    int32 pos = registered.Find(db);
    if (pos >= 0)
        registered.Remove((uint32)pos);
}

// 0x286718. Every registered database is searched and the
// LAST match wins (quirk). If any match had a parent flag and
// a parent name is set, "<name>_<parent>" is searched too and
// also overwrites the result.
RwTexture* TextureDatabaseRuntime::GetTexture(const char* name) {
    bool hasParent = false;
    int32 foundDb = -1, foundEntry = -1;
    for (uint32 i = 0; i < registered.numEntries; i++) {
        int32 entry = registered[i]->GetEntry(name, hasParent);
        if (entry != -1) {
            foundDb = (int32)i;
            foundEntry = entry;
        }
    }
    if (hasParent && curParentName[0]) {
        char parentName[128];
        std::snprintf(parentName, sizeof(parentName), "%s_%s",
                      name, curParentName);
        for (uint32 i = 0; i < registered.numEntries; i++) {
            bool dummy = false;
            int32 entry =
                registered[i]->GetEntry(parentName, dummy);
            if (entry != -1) {
                foundDb = (int32)i;
                foundEntry = entry;
            }
        }
    }
    if (foundDb == -1)
        return nullptr;
    return registered[(uint32)foundDb]->GetRWTexture(foundEntry);
}

// 0x28699C. Pointer-range search over the loaded databases;
// the index uses the original multiply-by-inverse-of-31
// (exact for entry-aligned pointers, garbage otherwise).
TextureDatabaseRuntime* TextureDatabaseRuntime::GetDatabaseFor(
    TextureDatabaseEntry* entry, uint32* outIndex) {
    for (uint32 i = 0; i < loaded.numEntries; i++) {
        TextureDatabaseRuntime* db = loaded[i];
        TextureDatabaseEntry* first = db->entries.dataPtr;
        if (first <= entry &&
            entry < first + db->entries.numEntries) {
            uint32 index =
                (uint32)((const uint8*)entry -
                         (const uint8*)first) *
                0xBDEF7BDFu;
            if (index != 0xFFFFFFFFu) {
                if (outIndex)
                    *outIndex = index;
                return db;
            }
        }
    }
    return nullptr;
}

// 0x286A24.
void TextureDatabaseRuntime::RenderingTextureEntry(
    TextureDatabaseEntry* entry) {
    if (pumpHack)
        return;
    uint32 index = 0; // unset only when db == nullptr (already a null deref)
    TextureDatabaseRuntime* db = GetDatabaseFor(entry, &index);
    if (entry->status == 1) {
        entry->status = 2;
        db->SetAsRendered(index); // db may be null (quirk)
    }
}

// 0x286AC4.
void TextureDatabaseRuntime::CanUnloadTextureEntry(
    TextureDatabaseEntry* entry) {
    uint32 index = 0; // unset only when db == nullptr (already a null deref)
    TextureDatabaseRuntime* db = GetDatabaseFor(entry, &index);
    if (entry->status == 1 || entry->status == 2) {
        entry->status = 4;
        db->StopStreaming(index); // db may be null (quirk)
    } else if (entry->status == 3) {
        entry->status = 5;
        db->QueueForDeletion(index);
    }
}

// 0x286CE4.
void TextureDatabaseRuntime::SetWriteMode(bool writeMode) {
    isWriteMode = writeMode;
}

// 0x286CF8. Sorts entries by nameHash % numHashes so each
// hash bucket is contiguous, permuting thumbs/fullDataOffsets
// along unless entriesOnly, then rebuilds hashOffsets
// (hashOffsets[b] = first index of bucket b, or numEntries;
// hashOffsets[numHashes] = numEntries) and shrinks the arrays.
void TextureDatabaseRuntime::SortEntries(bool entriesOnly) {
    uint32 count = entries.numEntries;
    uint32 t = count >> 4;
    if (!t) {
        numHashes = 8;
    } else {
        uint32 p = 1;
        do {
            t >>= 1;
            p <<= 1;
        } while (t);
        numHashes = p > 7 ? p : 8;
    }

    EntryIndex* indices = count ? (EntryIndex*)std::malloc(
                                      sizeof(EntryIndex) * count)
                                : nullptr;
    std::memset(indices, 0, sizeof(EntryIndex) * count);
    for (uint32 i = 0; i < count; i++) {
        indices[i].index = i;
        indices[i].hash = (int32)(entries[i].nameHash % numHashes);
    }
    std::qsort(indices, count, sizeof(EntryIndex),
               EntryIndex::sort);

    TDBArray<TextureDatabaseEntry> newEntries((int32)count);
    TDBArray<TextureListingContainer> newThumbs((int32)count);
    TDBArray<uint32> newOffsets((int32)count);
    for (uint32 i = 0; i < count; i++) {
        uint32 old = indices[i].index;
        newEntries[i] = entries[old];
        if (!entriesOnly) {
            newThumbs[i] = thumbs[loadedFormat][old];
            newOffsets[i] = fullDataOffsets[old];
        }
    }
    std::memcpy(entries.dataPtr, newEntries.dataPtr,
                sizeof(TextureDatabaseEntry) * count);
    if (!entriesOnly) {
        std::memcpy((void*)thumbs[loadedFormat].dataPtr,
                    newThumbs.dataPtr,
                    sizeof(TextureListingContainer) * count);
        std::memcpy(fullDataOffsets.dataPtr, newOffsets.dataPtr,
                    sizeof(uint32) * count);
    }

    hashOffsets.numEntries = 0;
    hashOffsets.Preallocate(numHashes + 1);
    for (uint32 i = 0; i <= numHashes; i++)
        hashOffsets.Add(count);
    for (uint32 i = 0; i < count; i++) {
        uint32 bucket = entries[i].nameHash % numHashes;
        if (hashOffsets[bucket] > i)
            hashOffsets[bucket] = i;
    }

    entries.Shrink();
    hashOffsets.Shrink();
    if (!entriesOnly) {
        thumbs[loadedFormat].Shrink();
        fullDataOffsets.Shrink();
    }

    // The thumb containers were transferred by the memcpy
    // above; stop the temporaries from freeing their data.
    for (uint32 i = 0; i < count; i++) {
        newThumbs[i].data = nullptr;
        newThumbs[i].ownsData = false;
        newThumbs[i].~TextureListingContainer();
    }
    std::free(indices);
}

// 0x287330. Reloads the entry list and, if the hashes still
// line up positionally, restores instance/status and remaps
// the raster privateFlags from the entry flags.
void TextureDatabaseRuntime::ReloadEntries() {
    uint32 oldCount = entries.numEntries;
    categories.numEntries = 0;
    TextureDatabaseEntry* old =
        oldCount ? (TextureDatabaseEntry*)std::malloc(
                       sizeof(TextureDatabaseEntry) * oldCount)
                 : nullptr;
    std::memset(old, 0, sizeof(TextureDatabaseEntry) * oldCount);
    std::memcpy(old, entries.dataPtr,
                sizeof(TextureDatabaseEntry) * oldCount);
    entries.numEntries = 0;
    if (LoadEntries(true, false)) {
        SortEntries(true);
        bool match = true;
        for (uint32 i = 0; i < entries.numEntries; i++) {
            if (entries[i].nameHash != old[i].nameHash) {
                match = false;
                break;
            }
        }
        if (match) {
            for (uint32 i = 0; i < oldCount; i++) {
                entries[i].instance = old[i].instance;
                entries[i].status = old[i].status;
                if ((entries[i].flags & 4) ||
                    !entries[i].instance)
                    continue;
                // RwRaster::privateFlags at +0x40 (DWARF;
                // inside Sprite2d.h's pad28).
                uint16& privateFlags = *(uint16*)(
                    (uint8*)entries[i].instance->raster + 0x40);
                privateFlags &= (uint16)~0x6F0;
                if (entries[i].flags & 0x008)
                    privateFlags |= 0x080;
                if ((entries[i].flags & 0x020) &&
                    entries[i].detailTiling)
                    privateFlags |= 0x040;
                if (entries[i].flags & 0x040)
                    privateFlags |= 0x020;
                if (entries[i].flags & 0x080)
                    privateFlags |= 0x010;
                if (entries[i].flags & 0x100)
                    privateFlags |= 0x200;
                if (entries[i].flags & 0x200)
                    privateFlags |= 0x400;
            }
        }
    }
    std::free(old);
}

// 0x28753C (D1/D2). Member arrays and the base class are
// destroyed after this body, in the original's order.
TextureDatabaseRuntime::~TextureDatabaseRuntime() {
    if (streamFile) {
        OS_FileClose(streamFile);
        streamFile = nullptr;
    }
    for (uint32 i = 0; i < entries.numEntries; i++) {
        if ((entries[i].flags & 0x10) && entries[i].detailTexture) {
            RwTextureDestroy(
                detailTextures[entries[i].detailTexture - 1]);
            detailTextures[entries[i].detailTexture - 1] =
                nullptr;
        }
    }
    DeleteTextures(kMaxTexels);
    int32 pos = loaded.Find(this);
    if (pos >= 0)
        loaded.Remove((uint32)pos);
}

// 0x28771C. An already-loaded database is returned as-is
// (fullyLoad ignored). On LoadEntries failure the new
// database is leaked and nullptr returned (quirks).
TextureDatabaseRuntime* TextureDatabaseRuntime::Load(
    const char* name, bool fullyLoad,
    TextureDatabaseFormat format) {
    for (uint32 i = 0; i < loaded.numEntries; i++)
        if (!std::strcmp(loaded[i]->name, name))
            return loaded[i];

    TextureDatabaseRuntime* db = new TextureDatabaseRuntime(name);
    if (format == DF_Default) {
        // Device capability bytes (TERAMATI): PVR if caps[5],
        // else DXT if caps[3]|caps[4], else stays DF_Default.
        format = RQCaps[5] ? DF_PVR
                 : (RQCaps[3] | RQCaps[4]) ? DF_DXT
                                           : DF_Default;
    }
    db->loadedFormat = format;
    if (!db->LoadEntries(true, false))
        return nullptr;
    if (db->LoadThumbs(db->loadedFormat, true))
        db->LoadDataOffsets(db->loadedFormat,
                            db->fullDataOffsets, db->streamFile,
                            false);
    db->SortEntries(false);
    for (uint32 i = 0; i < db->entries.numEntries; i++) {
        TextureDatabaseEntry& entry = db->entries[i];
        if ((entry.flags & 0x10) && entry.detailTexture) {
            if (entry.detailTexture >
                detailTextures.numEntries)
                detailTextures.AddZeroed(
                    entry.detailTexture -
                    detailTextures.numEntries);
            detailTextures[entry.detailTexture - 1] =
                db->GetRWTexture((int32)i);
            detailTextures[entry.detailTexture - 1]->refCount++;
        }
    }
    loaded.Add(db);
    if (fullyLoad)
        db->FullyLoad();
    return db;
}

// 0x287A94. Instances are destroyed but neither nulled nor
// status-reset (quirk).
void TextureDatabaseRuntime::Unload() {
    for (uint32 i = 0; i < entries.numEntries; i++) {
        if (!(entries[i].flags & 4) && entries[i].instance)
            RwTextureDestroy(entries[i].instance);
    }
}

// 0x287AF4.
TextureDatabaseRuntime* TextureDatabaseRuntime::GetDatabase(
    const char* name) {
    if (!std::strcmp(name, "player") && UseHiDetailPlayer())
        name = "playerhi";
    for (uint32 i = 0; i < loaded.numEntries; i++)
        if (!std::strcmp(loaded[i]->name, name))
            return loaded[i];
    return nullptr;
}

// 0x287B8C. Looks every entry of every registered database up
// in itself and all later-registered databases, discarding
// the results (hash-table warm-up / overrun check).
void TextureDatabaseRuntime::ListOverrun() {
    for (uint32 a = 0; a < registered.numEntries; a++) {
        TextureDatabaseRuntime* dbA = registered[a];
        for (uint32 i = 0; i < dbA->entries.numEntries; i++) {
            for (uint32 b = a; b < registered.numEntries; b++) {
                bool dummy = false;
                registered[b]->GetEntry(dbA->entries[i].name,
                                        dummy);
            }
        }
    }
}

// TextureDatabase::~TextureDatabase D1 (0x283808, same address as
// D2 in the original): the inline virtual dtor in the header only
// emitted the weak D2 symbol, so D1 was missing structurally.
// Explicit D1 entry forwarding to D2 (identical body/address in
// the original, TERAMATI ledger rows share 0x283808).
#if defined(__aarch64__)
extern "C" void TextureDatabaseBaseD2(void* self)
    asm("_ZN15TextureDatabaseD2Ev");
extern "C" void TextureDatabaseCompleteD1(void* self)
    asm("_ZN15TextureDatabaseD1Ev");
extern "C" void TextureDatabaseCompleteD1(void* self) {
    TextureDatabaseBaseD2(self);
}
#else
// Host (x86) build: the header's inline virtual dtor already emits
// weak D1/D2 here, so the asm-label forwarding above collides
// ("redefined symbol cannot be used on reloc"). Host tests only
// need the class dtor itself.
extern "C" void TextureDatabaseCompleteD1Host(void* self) {
    reinterpret_cast<TextureDatabase*>(self)->~TextureDatabase();
}
#endif
