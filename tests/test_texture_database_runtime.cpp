// Host tests for TextureDatabaseRuntime (reversed, not
// device-verified). External symbols are stubbed here only;
// none of them is reversed in the repo yet, so the stubs are
// strong. No libc/libm/std::/new/delete/vtable/typeinfo stubs.

#include "../source/game/Renderer/TextureDatabaseRuntime.h"

#include <cstdio>
#include <cstring>
#include <vector>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

// ---- globals the .cpp expects ------------------------------------
uint8 RQCaps[16];
int32 RasterExtOffset = 0x48;
bool pumpHack;

// ---- recording state ---------------------------------------------
static int g_pumpCalls;
static int g_annihilateCalls;
static std::vector<RwTexture*> g_destroyed;
static int g_fileCloseCalls;
static bool g_hiDetailPlayer;
static bool g_loadEntriesOk = true;
static bool g_loadThumbsOk = true;
static int g_loadInstanceCalls;
static uint32 g_lastContainerWidth;
static uint32 g_lastContainerDataSize;
static bool g_lastContainerOwnsData;
static int g_containerFrees;
static char g_lastPng[256];

struct FakeFile {
    std::vector<uint8> data;
    int32 pos = 0;
};
static FakeFile g_file;

// ---- stubs --------------------------------------------------------
uint32 HashString(const char* name) {
    uint32 hash = 5381;
    while (*name)
        hash = hash * 33 + (uint8)*name++;
    return hash;
}
void OS_FileSetPosition(OSFile file, int32 position) {
    ((FakeFile*)file)->pos = position;
}
void OS_FileRead(OSFile file, void* dst, int32 size) {
    FakeFile* f = (FakeFile*)file;
    std::memcpy(dst, f->data.data() + f->pos, (size_t)size);
    f->pos += size;
}
void OS_FileClose(OSFile) { g_fileCloseCalls++; }
uint32 OS_TimeMS() { return 1234; }
void RLEDecompress(uint8* dst, uint32 dstSize, const uint8* src,
                   uint32, uint32) {
    std::memset(dst, src[0], dstSize);
}
void TextureAnnihilate(RwTexture*) { g_annihilateCalls++; }
void RwTextureDestroy(RwTexture* texture) {
    g_destroyed.push_back(texture);
}
void CheckForPump() { g_pumpCalls++; }
bool UseHiDetailPlayer() { return g_hiDetailPlayer; }

uint32 TextureListing::GetTotalSize() const {
    return (uint32)width * height;
}
uint32 TextureListing::GetRLESegSize() const { return 16; }

TextureListingContainer::~TextureListingContainer() {
    if (ownsData) {
        g_containerFrees++;
        std::free(data);
    }
    data = nullptr;
    dataSize = 0;
}

static RwTexture* MakeTexture(int32 w, int32 h, int32 refCount) {
    RwTexture* texture = (RwTexture*)std::calloc(1, sizeof(RwTexture));
    uint8* raster = (uint8*)std::calloc(1, 0x48 + 16);
    texture->raster = (RwRaster*)raster;
    *(int32*)(raster + RasterExtOffset + 8) = w;
    *(int32*)(raster + RasterExtOffset + 12) = h;
    texture->refCount = refCount;
    return texture;
}

RwTexture* TextureDatabaseEntry::LoadInstance(
    const TextureListingContainer& container) {
    g_loadInstanceCalls++;
    g_lastContainerWidth = container.listing.width;
    g_lastContainerDataSize = container.dataSize;
    g_lastContainerOwnsData = container.ownsData;
    instance = MakeTexture(container.listing.width,
                           container.listing.height, 1);
    return instance;
}
RwTexture* TextureDatabaseEntry::LoadPNG(const char* filename) {
    std::strncpy(g_lastPng, filename, sizeof(g_lastPng) - 1);
    instance = MakeTexture(2, 3, 1);
    return instance;
}

// EntryIndex as declared in the .cpp (batexdb_runtime.cpp local).
struct EntryIndex {
    uint32 index;
    int32 hash;
    static int32 sort(const void* a, const void* b);
};
int32 EntryIndex::sort(const void* a, const void* b) {
    return ((const EntryIndex*)a)->hash -
           ((const EntryIndex*)b)->hash;
}

// Scripted LoadEntries: names/hashes the next call installs.
static std::vector<const char*> g_scriptNames;
static std::vector<uint16> g_scriptFlags;
bool TextureDatabase::LoadEntries(bool, bool) {
    if (!g_loadEntriesOk)
        return false;
    for (uint32 i = 0; i < entries.numEntries; i++) {
        std::free((void*)entries[i].name);
        if (entries[i].flags & 4)
            std::free((void*)entries[i].matchingName);
    }
    entries.numEntries = 0;
    for (size_t i = 0; i < g_scriptNames.size(); i++) {
        TextureDatabaseEntry entry{};
        entry.name = strdup(g_scriptNames[i]);
        entry.nameHash = HashString(g_scriptNames[i]);
        entry.flags = i < g_scriptFlags.size() ? g_scriptFlags[i] : 0;
        entry.instance = nullptr;
        entries.Add(entry);
    }
    if (!categories.numEntries) {
        TextureCategory category{};
        category.name = strdup("cat");
        category.onFootPriority = 1;
        categories.Add(category);
    }
    return true;
}
bool TextureDatabase::LoadThumbs(TextureDatabaseFormat format,
                                 bool) {
    if (!g_loadThumbsOk)
        return false;
    for (uint32 i = 0; i < entries.numEntries; i++) {
        TextureListingContainer container{};
        container.listing.width = 4;
        container.listing.height = 4;
        container.data = std::malloc(16);
        container.dataSize = 16;
        container.ownsData = true;
        thumbs[format].Add(container);
        container.ownsData = false; // ownership moved to array
    }
    return true;
}
bool TextureDatabase::LoadDataOffsets(TextureDatabaseFormat,
                                      TDBArray<uint32>& offsets,
                                      OSFile& file, bool) {
    for (uint32 i = 0; i < entries.numEntries; i++)
        offsets.Add(i * 64);
    file = &g_file;
    return true;
}
void TextureDatabase::GetPNGFilename(char* out,
                                     const char* entryName) {
    std::snprintf(out, 256, "%s.png", entryName);
}

// ---- helpers ------------------------------------------------------
static TextureDatabaseRuntime* MakeDb(const char* name) {
    TextureDatabaseRuntime* db = new TextureDatabaseRuntime(name);
    db->streamFile = nullptr; // ctor leaves it uninitialised
    db->numHashes = 0;
    db->loadedFormat = DF_DXT;
    TextureCategory category{};
    category.name = strdup("cat");
    category.onFootPriority = 1;
    db->categories.Add(category);
    return db;
}
static uint32 AddEntry(TextureDatabaseRuntime* db, const char* name,
                       uint16 flags = 0) {
    TextureDatabaseEntry entry{};
    entry.name = strdup(name);
    entry.nameHash = HashString(name);
    entry.flags = flags;
    entry.instance = nullptr;
    return db->entries.Add(entry);
}
static int32 FindEntry(TextureDatabaseRuntime* db, const char* name) {
    for (uint32 i = 0; i < db->entries.numEntries; i++)
        if (!std::strcmp(db->entries[i].name, name))
            return (int32)i;
    return -1;
}
static void WriteListing(uint16 width, uint16 height, bool mip,
                         uint32 compressedSize, uint32 segCount,
                         const uint8* payload, uint32 payloadSize) {
    g_file.data.clear();
    g_file.pos = 0;
    TextureListing listing{};
    listing.width = width;
    listing.height = height;
    listing.hasMipChain = mip ? 1 : 0;
    auto append = [&](const void* p, size_t n) {
        const uint8* b = (const uint8*)p;
        g_file.data.insert(g_file.data.end(), b, b + n);
    };
    append(&listing, 8);
    append(&compressedSize, 4);
    append(&segCount, 4);
    append(payload, payloadSize);
}

int main() {
    // ---- SortEntries + GetEntry (incl. affiliate/parent) ----
    {
        TextureDatabaseRuntime* db = MakeDb("sortdb");
        AddEntry(db, "alpha");
        AddEntry(db, "beta", 2); // has parent
        AddEntry(db, "gamma");
        uint32 alias = AddEntry(db, "alias", 4);
        db->entries[alias].matchingName = strdup("gamma");
        db->SortEntries(true);
        CHECK(db->numHashes == 8);
        CHECK(db->hashOffsets.numEntries == 9);
        CHECK(db->hashOffsets[8] == 4);
        for (uint32 i = 1; i < db->entries.numEntries; i++)
            CHECK(db->entries[i - 1].nameHash % 8 <=
                  db->entries[i].nameHash % 8);
        bool hasParent = false;
        CHECK(db->GetEntry("alpha", hasParent) ==
              FindEntry(db, "alpha"));
        CHECK(!hasParent);
        CHECK(db->GetEntry("beta", hasParent) ==
              FindEntry(db, "beta"));
        CHECK(hasParent);
        hasParent = false;
        CHECK(db->GetEntry("alias", hasParent) ==
              FindEntry(db, "gamma")); // affiliate restart
        CHECK(db->GetEntry("missing", hasParent) == -1);
        delete db;
    }

    // ---- queues / status transitions ----
    {
        TextureDatabaseRuntime* db = MakeDb("queuedb");
        for (int i = 0; i < 4; i++) {
            char name[8];
            std::snprintf(name, sizeof(name), "e%d", i);
            AddEntry(db, name);
        }
        db->entries[0].streamMode = 2;
        db->entries[1].streamMode = 2;
        db->StreamFullTexture(0);
        db->StreamFullTexture(1);
        db->StreamFullTexture(2);
        CHECK(db->priorityStreamingQueue.numEntries == 2);
        CHECK(db->priorityStreamingQueue[0] == 1); // insert front
        CHECK(db->priorityStreamingQueue[1] == 0);
        CHECK(db->unrenderedStreamingQueue[0] == 2);
        CHECK(db->entries[0].status == 2);
        CHECK(db->entries[2].status == 1);
        db->SetAsRendered(2);
        CHECK(db->unrenderedStreamingQueue.numEntries == 0);
        CHECK(db->renderedStreamingQueue[0] == 2);
        CHECK(db->entries[2].status == 1); // untouched (quirk)
        db->MarkTexturesAsUnrendered();
        CHECK(db->renderedStreamingQueue.numEntries == 0);
        CHECK(db->unrenderedStreamingQueue[0] == 2);
        db->StopStreaming(1);
        CHECK(db->priorityStreamingQueue.numEntries == 1);
        CHECK(db->priorityStreamingQueue[0] == 0);
        db->QueueForDeletion(3);
        db->QueueForDeletion(2);
        db->CancelDeletion(3);
        CHECK(db->deletionQueue.numEntries == 1);
        CHECK(db->deletionQueue[0] == 2); // swap-remove
        db->deletionQueue.numEntries = 0; // keep dtor quiet
        delete db;
    }

    // ---- GetRWTexture paths ----
    {
        TextureDatabaseRuntime* db = MakeDb("rwdb");
        AddEntry(db, "a");
        AddEntry(db, "b");
        AddEntry(db, "c");
        CHECK(db->GetRWTexture(-1) == nullptr);
        // status 5: cancels deletion, returns instance.
        RwTexture* texA = MakeTexture(4, 4, 1);
        db->entries[0].instance = texA;
        db->entries[0].status = 5;
        db->QueueForDeletion(0);
        CHECK(db->GetRWTexture(0) == texA);
        CHECK(db->deletionQueue.numEntries == 0);
        CHECK(db->entries[0].status == 5); // quirk
        // status 4: re-streams.
        db->entries[1].instance = MakeTexture(4, 4, 1);
        db->entries[1].status = 4;
        db->entries[1].streamMode = 0;
        db->GetRWTexture(1);
        CHECK(db->entries[1].status == 1);
        CHECK(db->unrenderedStreamingQueue.numEntries == 1);
        db->unrenderedStreamingQueue.numEntries = 0;
        // no instance, streamMode 0: thumb + queue full.
        TextureListingContainer thumb{};
        thumb.listing.width = 2;
        thumb.listing.height = 2;
        db->thumbs[DF_DXT].Add(thumb);
        db->thumbs[DF_DXT].Add(thumb);
        db->thumbs[DF_DXT].Add(thumb);
        RwTexture* texC = db->GetRWTexture(2);
        CHECK(texC != nullptr);
        CHECK(db->entries[2].status == 1);
        CHECK(db->unrenderedStreamingQueue.numEntries == 1);
        db->unrenderedStreamingQueue.numEntries = 0;
        delete db;
    }

    // ---- LoadFullTexture: plain, RLE, half, PNG ----
    {
        TextureDatabaseRuntime* db = MakeDb("fulldb");
        AddEntry(db, "plain");
        AddEntry(db, "rle");
        AddEntry(db, "half");
        AddEntry(db, "png");
        db->streamFile = &g_file;
        for (int i = 0; i < 4; i++)
            db->fullDataOffsets.Add(0);
        uint8 payload[64];
        std::memset(payload, 0xAB, sizeof(payload));

        WriteListing(4, 4, false, 0, 0, payload, 16);
        CHECK(db->LoadFullTexture(0) == 16);
        CHECK(db->entries[0].status == 3);
        CHECK(g_lastContainerDataSize == 16);
        CHECK(g_lastContainerOwnsData);

        WriteListing(4, 4, false, 12, 2, payload, 8);
        CHECK(db->LoadFullTexture(1) == 16);
        CHECK(db->entries[1].status == 3);

        RQCaps[8] = 1;
        int freesBefore = g_containerFrees;
        WriteListing(8, 8, true, 0, 0, payload, 64);
        db->LoadFullTexture(2);
        CHECK(g_lastContainerWidth == 4);   // halved
        CHECK(g_lastContainerDataSize == 16);
        CHECK(!g_lastContainerOwnsData);    // half copy
        CHECK(g_containerFrees == freesBefore + 1); // original
        RQCaps[8] = 0;

        db->loadedFormat = DF_UNC;
        CHECK(db->LoadFullTexture(3) == 6); // 2x3 stub texture
        CHECK(!std::strcmp(g_lastPng, "png.png"));
        CHECK(db->entries[3].status == 3);
        db->streamFile = nullptr;
        delete db;
    }

    // ---- DeleteTextures ----
    {
        TextureDatabaseRuntime* db = MakeDb("deldb");
        AddEntry(db, "keep");
        AddEntry(db, "gone");
        AddEntry(db, "zero");
        db->entries[0].instance = MakeTexture(4, 4, 2); // ref 2
        db->entries[1].instance = MakeTexture(4, 4, 1);
        db->entries[2].instance = MakeTexture(0, 4, 1);
        for (uint32 i = 0; i < 3; i++) {
            db->entries[i].status = 5;
            db->QueueForDeletion(i);
        }
        // Pops from back: zero (status 3, no texels), gone
        // (16 texels, budget met), keep stays queued.
        CHECK(db->DeleteTextures(16) == 16);
        CHECK(db->entries[2].status == 3);
        CHECK(db->entries[2].instance == nullptr);
        CHECK(db->entries[1].status == 0);
        CHECK(db->entries[1].instance == nullptr);
        CHECK(db->deletionQueue.numEntries == 1);
        CHECK(db->DeleteTextures(0) == 0); // quirk: no-op
        CHECK(db->deletionQueue.numEntries == 1);
        CHECK(db->DeleteTextures(100) == 0); // refCount 2 kept
        CHECK(db->entries[0].status == 3);
        CHECK(db->entries[0].instance != nullptr);
        CHECK(g_annihilateCalls == 2);
        delete db;
    }

    // ---- UpdateTextureStreaming order + budget ----
    {
        TextureDatabaseRuntime* db = MakeDb("streamdb");
        for (int i = 0; i < 3; i++) {
            char name[8];
            std::snprintf(name, sizeof(name), "s%d", i);
            AddEntry(db, name);
            db->fullDataOffsets.Add(0);
        }
        db->streamFile = &g_file;
        uint8 payload[16] = {};
        WriteListing(4, 4, false, 0, 0, payload, 16);
        db->unrenderedStreamingQueue.Add(0);
        db->unrenderedStreamingQueue.Add(1);
        db->unrenderedStreamingQueue.Add(2);
        // Unrendered pops from the back; budget 16 stops after
        // the first 16-texel load exceeds it... 16 > 16 false,
        // so a second loads and then breaks.
        CHECK(db->UpdateTextureStreaming(16, 2) == 32);
        CHECK(db->entries[2].status == 3);
        CHECK(db->entries[1].status == 3);
        CHECK(db->entries[0].status == 0);
        CHECK(db->unrenderedStreamingQueue.numEntries == 1);
        CHECK(g_pumpCalls >= 1);
        db->streamFile = nullptr;
        delete db;
    }

    // ---- Register / GetTexture last-match + parent ----
    {
        TextureDatabaseRuntime* db1 = MakeDb("db1");
        TextureDatabaseRuntime* db2 = MakeDb("db2");
        AddEntry(db1, "shared");
        AddEntry(db2, "shared");
        RwTexture* tex1 = MakeTexture(4, 4, 1);
        RwTexture* tex2 = MakeTexture(4, 4, 1);
        db1->entries[0].instance = tex1;
        db1->entries[0].status = 3;
        db2->entries[0].instance = tex2;
        db2->entries[0].status = 3;
        TextureDatabaseRuntime::Register(db1);
        TextureDatabaseRuntime::Register(db2);
        TextureDatabaseRuntime::Register(db1); // no duplicate
        CHECK(TextureDatabaseRuntime::registered.numEntries == 2);
        db1->SortEntries(true);
        db2->SortEntries(true);
        CHECK(TextureDatabaseRuntime::GetTexture("shared") == tex2);
        CHECK(TextureDatabaseRuntime::GetTexture("nope") == nullptr);
        // Parent-name search overwrites the plain match.
        AddEntry(db1, "kid", 2);
        AddEntry(db1, "kid_mom");
        int32 kid = FindEntry(db1, "kid");
        int32 kidMom = FindEntry(db1, "kid_mom");
        RwTexture* texKid = MakeTexture(4, 4, 1);
        RwTexture* texMom = MakeTexture(4, 4, 1);
        db1->entries[kid].instance = texKid;
        db1->entries[kid].status = 3;
        db1->entries[kidMom].instance = texMom;
        db1->entries[kidMom].status = 3;
        db1->SortEntries(true);
        std::strcpy(TextureDatabaseRuntime::curParentName, "mom");
        CHECK(TextureDatabaseRuntime::GetTexture("kid") == texMom);
        TextureDatabaseRuntime::curParentName[0] = 0;
        TextureDatabaseRuntime::ListOverrun(); // must not crash
        TextureDatabaseRuntime::Unregister(db1);
        TextureDatabaseRuntime::Unregister(db2);
        CHECK(TextureDatabaseRuntime::registered.numEntries == 0);
        delete db1;
        delete db2;
    }

    // ---- GetDatabaseFor / Rendering / CanUnload ----
    {
        TextureDatabaseRuntime* db = MakeDb("entrydb");
        AddEntry(db, "x");
        AddEntry(db, "y");
        TextureDatabaseRuntime::loaded.Add(db);
        uint32 index = 999;
        CHECK(TextureDatabaseRuntime::GetDatabaseFor(
                  &db->entries[1], &index) == db);
        CHECK(index == 1);
        TextureDatabaseEntry stray{};
        CHECK(TextureDatabaseRuntime::GetDatabaseFor(&stray,
                                                     &index) ==
              nullptr);
        CHECK(index == 1); // untouched on failure
        db->entries[0].status = 1;
        db->unrenderedStreamingQueue.Add(0);
        TextureDatabaseRuntime::RenderingTextureEntry(
            &db->entries[0]);
        CHECK(db->entries[0].status == 2);
        CHECK(db->renderedStreamingQueue.numEntries == 1);
        CHECK(db->unrenderedStreamingQueue.numEntries == 0);
        pumpHack = true;
        db->entries[1].status = 1;
        TextureDatabaseRuntime::RenderingTextureEntry(
            &db->entries[1]);
        CHECK(db->entries[1].status == 1); // pumpHack blocks
        pumpHack = false;
        TextureDatabaseRuntime::CanUnloadTextureEntry(
            &db->entries[0]); // status 2 -> 4, stop streaming
        CHECK(db->entries[0].status == 4);
        CHECK(db->renderedStreamingQueue.numEntries == 0);
        db->entries[1].status = 3;
        TextureDatabaseRuntime::CanUnloadTextureEntry(
            &db->entries[1]); // status 3 -> 5, queue deletion
        CHECK(db->entries[1].status == 5);
        CHECK(db->deletionQueue.numEntries == 1);
        db->deletionQueue.numEntries = 0;
        delete db; // also removes itself from loaded
        CHECK(TextureDatabaseRuntime::loaded.numEntries == 0);
    }

    // ---- FullyLoad ----
    {
        TextureDatabaseRuntime* db = MakeDb("fullydb");
        AddEntry(db, "done");
        AddEntry(db, "todo");
        AddEntry(db, "affil", 4);
        db->entries[2].matchingName = strdup("done");
        db->entries[0].instance = MakeTexture(4, 4, 1);
        db->entries[0].status = 3;
        db->streamFile = &g_file;
        db->fullDataOffsets.Add(0);
        db->fullDataOffsets.Add(0);
        db->fullDataOffsets.Add(0);
        uint8 payload[16] = {};
        WriteListing(4, 4, false, 0, 0, payload, 16);
        uint32 before = TextureDatabaseRuntime::storedTexels;
        db->FullyLoad();
        CHECK(db->entries[0].instance->refCount == 2);
        CHECK(db->entries[1].status == 3);
        CHECK(db->entries[1].instance->refCount == 2);
        CHECK(TextureDatabaseRuntime::storedTexels == before + 16);
        db->streamFile = nullptr;
        delete db;
    }

    // ---- Load / GetDatabase / Unload / detail / dtor ----
    {
        g_scriptNames = {"one", "detail"};
        g_scriptFlags = {0, 0x10};
        RQCaps[5] = 1; // PVR
        TextureDatabaseRuntime* db = TextureDatabaseRuntime::Load(
            "loaddb", false, DF_Default);
        CHECK(db != nullptr);
        CHECK(db->loadedFormat == DF_PVR);
        CHECK(db->entries.numEntries == 2);
        CHECK(TextureDatabaseRuntime::loaded.numEntries == 1);
        // Already loaded: same pointer, fullyLoad ignored.
        CHECK(TextureDatabaseRuntime::Load("loaddb", true,
                                           DF_UNC) == db);
        CHECK(TextureDatabaseRuntime::GetDatabase("loaddb") == db);
        CHECK(TextureDatabaseRuntime::GetDatabase("other") ==
              nullptr);
        RQCaps[5] = 0;
        // Detail entry: detailTexture was 0 in the script, so
        // set it up manually for the destructor check.
        int32 detail = FindEntry(db, "detail");
        RwTexture* detailTex = MakeTexture(4, 4, 1);
        TextureDatabaseRuntime::detailTextures.Add(detailTex);
        db->entries[detail].detailTexture = 1;
        int closesBefore = g_fileCloseCalls;
        size_t destroyedBefore = g_destroyed.size();
        delete db;
        CHECK(g_fileCloseCalls == closesBefore + 1);
        CHECK(g_destroyed.size() == destroyedBefore + 1);
        CHECK(g_destroyed.back() == detailTex);
        CHECK(TextureDatabaseRuntime::detailTextures[0] == nullptr);
        CHECK(TextureDatabaseRuntime::loaded.numEntries == 0);
        TextureDatabaseRuntime::detailTextures.Dealloc();
    }
    {
        // LoadEntries failure: nullptr (database leaked, quirk).
        g_loadEntriesOk = false;
        CHECK(TextureDatabaseRuntime::Load("faildb", false,
                                           DF_DXT) == nullptr);
        g_loadEntriesOk = true;
        // player -> playerhi redirect.
        g_scriptNames = {"p"};
        g_scriptFlags = {};
        TextureDatabaseRuntime* hi = TextureDatabaseRuntime::Load(
            "playerhi", false, DF_DXT);
        CHECK(hi != nullptr);
        g_hiDetailPlayer = true;
        CHECK(TextureDatabaseRuntime::GetDatabase("player") == hi);
        g_hiDetailPlayer = false;
        CHECK(TextureDatabaseRuntime::GetDatabase("player") ==
              nullptr);
        // Unload destroys non-affiliate instances, keeps ptrs.
        hi->entries[0].instance = MakeTexture(4, 4, 1);
        size_t destroyedBefore = g_destroyed.size();
        hi->Unload();
        CHECK(g_destroyed.size() == destroyedBefore + 1);
        CHECK(hi->entries[0].instance != nullptr); // quirk
        hi->entries[0].instance = nullptr;
        delete hi;
    }

    // ---- ReloadEntries ----
    {
        TextureDatabaseRuntime* db = MakeDb("reloaddb");
        AddEntry(db, "keep");
        RwTexture* tex = MakeTexture(4, 4, 1);
        db->entries[0].instance = tex;
        db->entries[0].status = 3;
        *(uint16*)((uint8*)tex->raster + 0x40) = 0xFFFF;
        g_scriptNames = {"keep"};
        g_scriptFlags = {0x008 | 0x100}; // -> 0x80 | 0x200
        db->ReloadEntries();
        CHECK(db->entries.numEntries == 1);
        CHECK(db->entries[0].instance == tex);
        CHECK(db->entries[0].status == 3);
        uint16 privateFlags =
            *(uint16*)((uint8*)tex->raster + 0x40);
        CHECK(privateFlags == (uint16)((0xFFFF & ~0x6F0) | 0x80 |
                                       0x200));
        delete db;
    }

    // ---- UpdateStreaming (force) + SetWriteMode ----
    {
        TextureDatabaseRuntime* db = MakeDb("upddb");
        AddEntry(db, "u0");
        AddEntry(db, "u1");
        db->streamFile = &g_file;
        db->fullDataOffsets.Add(0);
        db->fullDataOffsets.Add(0);
        uint8 payload[16] = {};
        WriteListing(4, 4, false, 0, 0, payload, 16);
        db->unrenderedStreamingQueue.Add(0);
        db->renderedStreamingQueue.Add(1);
        db->entries[0].status = 1;
        db->entries[1].status = 2;
        TextureDatabaseRuntime::loaded.Add(db);
        TextureDatabaseRuntime::UpdateStreaming(0.0f, true);
        CHECK(db->entries[0].status == 3);
        CHECK(db->entries[1].status == 3);
        CHECK(db->unrenderedStreamingQueue.numEntries == 0);
        CHECK(db->renderedStreamingQueue.numEntries == 0);
        db->streamFile = nullptr;
        delete db;
        TextureDatabaseRuntime::SetWriteMode(true);
        CHECK(TextureDatabaseRuntime::isWriteMode);
        TextureDatabaseRuntime::SetWriteMode(false);
        CHECK(!TextureDatabaseRuntime::isWriteMode);
    }

    if (failures == 0) {
        std::printf("all texture_database_runtime tests passed\n");
        return 0;
    }
    std::printf("%d check(s) failed\n", failures);
    return 1;
}
