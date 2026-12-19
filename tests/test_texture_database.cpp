// Host tests for TextureDatabase (reversed, not
// device-verified). External symbols are stubbed here only;
// none of them is reversed in the repo yet, so the stubs are
// strong. No libc/libm/std::/new/delete/vtable/typeinfo stubs,
// and no vptr assertions.

#undef NDEBUG
#include "../source/game/Renderer/TextureDatabase.h"

#include <cstdio>
#include <cstring>
#include <map>
#include <string>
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

// ---- fake file system --------------------------------------------
enum OSFileDataArea : int32 {};
enum OSFileAccessType : int32 {};
struct FakeFile {
    std::vector<uint8> data;
    uint32 pos = 0;
    bool writeMode = false;
    std::string path;
};
static std::map<std::string, std::vector<uint8>> g_files;
static int g_closeCalls;
static bool g_failNextRead;

int32 OS_FileOpen(OSFileDataArea, OSFile* file,
                  const char* filename, OSFileAccessType access) {
    FakeFile* f = new FakeFile();
    f->path = filename;
    f->writeMode = (int32)access == 1;
    if (!f->writeMode) {
        auto it = g_files.find(filename);
        if (it == g_files.end()) {
            delete f;
            return 1;
        }
        f->data = it->second;
    }
    *file = f;
    return 0;
}
int32 OS_FileSize(OSFile file) {
    return (int32)((FakeFile*)file)->data.size();
}
int32 OS_FileRead(OSFile file, void* dst, int32 size) {
    FakeFile* f = (FakeFile*)file;
    if (g_failNextRead) {
        g_failNextRead = false;
        return 1;
    }
    if (f->pos + (uint32)size > f->data.size())
        return 1;
    std::memcpy(dst, f->data.data() + f->pos, (size_t)size);
    f->pos += (uint32)size;
    return 0;
}
void OS_FileClose(OSFile file) {
    FakeFile* f = (FakeFile*)file;
    g_closeCalls++;
    if (f->writeMode)
        g_files[f->path] = f->data;
    delete f;
}
void OS_FileSetPosition(OSFile file, int32 position) {
    ((FakeFile*)file)->pos = (uint32)position;
}
void OS_FileWrite(OSFile file, const void* src, int32 size) {
    FakeFile* f = (FakeFile*)file;
    if (f->pos + (uint32)size > f->data.size())
        f->data.resize(f->pos + (uint32)size);
    std::memcpy(f->data.data() + f->pos, src, (size_t)size);
    f->pos += (uint32)size;
}

// ---- other external stubs ----------------------------------------
static int g_rleCalls;
static uint32 g_rleSegSize;
static uint32 g_rleSegCount;
void RLEDecompress(uint8* dst, uint32 dstSize, const uint8*,
                   uint32 segSize, uint32 segCount) {
    g_rleCalls++;
    g_rleSegSize = segSize;
    g_rleSegCount = segCount;
    std::memset(dst, 0xAB, dstSize);
}
uint32 TextureListing::GetTotalSize() const {
    return (uint32)width * height;
}
uint32 TextureListing::GetRLESegSize() const { return 8; }
static int g_containerFrees;
TextureListingContainer::~TextureListingContainer() {
    if (ownsData) {
        g_containerFrees++;
        std::free(data);
    }
    data = nullptr;
    dataSize = 0;
}

// ---- helpers ------------------------------------------------------
static TextureDatabase* MakeDb(const char* name) {
    TextureDatabase* db = new TextureDatabase(name);
    db->loadedFormat = DF_DXT; // ctor leaves it uninitialised
    return db;
}
static void LoadLine(TextureDatabase* db, const char* text) {
    char line[512];
    std::strncpy(line, text, sizeof(line) - 1);
    line[sizeof(line) - 1] = '\0';
    TextureDatabase_LoadEntry(db, line, false);
}
static uint32 ExpectedHash(const char* name) {
    uint32 hash = 0;
    while (*name)
        hash = hash * 33 + (uint8)*name++;
    return hash + (hash >> 5);
}
static void AddEntry(TextureDatabase* db, const char* name,
                     uint16 flags = 0) {
    TextureDatabaseEntry entry{};
    entry.name = strdup(name);
    entry.flags = flags;
    if (flags & 4)
        entry.matchingName = strdup("target");
    db->entries.Add(entry);
}
static void AppendRecord(std::vector<uint8>& out, uint16 width,
                         uint16 height, uint32 storedSize,
                         uint32 segCount, uint8 payloadByte) {
    TextureListing listing{};
    listing.width = width;
    listing.height = height;
    const uint8* bytes = (const uint8*)&listing;
    out.insert(out.end(), bytes, bytes + 8);
    auto append32 = [&](uint32 v) {
        const uint8* b = (const uint8*)&v;
        out.insert(out.end(), b, b + 4);
    };
    append32(storedSize);
    append32(segCount);
    for (uint32 i = 0; i + 4 < storedSize; i++)
        out.push_back(payloadByte);
}
static void SetTextFile(const char* path, const char* text) {
    g_files[path] =
        std::vector<uint8>(text, text + std::strlen(text));
}

int main() {
    // ---- GetPNGFilename ----
    {
        TextureDatabase* db = MakeDb("vehicles");
        char out[256];
        db->GetPNGFilename(out, "wheel");
        CHECK(!std::strcmp(out, "texdb/vehicles/src/wheel.png"));
        delete db;
    }

    // ---- LoadEntry: category, defaults, flags, affiliate ----
    {
        TextureDatabase* db = MakeDb("db");
        LoadLine(db, "cat=0 name=Vehicles onfoot=3 slow=4 fast=5 "
                     "defaultformat=6 defaultstream=2");
        CHECK(db->categories.numEntries == 1);
        CHECK(!std::strcmp(db->categories[0].name, "Vehicles"));
        CHECK(db->categories[0].onFootPriority == 3);
        CHECK(db->categories[0].slowCarPriority == 4);
        CHECK(db->categories[0].fastCarPriority == 5);
        CHECK(db->categories[0].defaultFormat == 6);
        CHECK(db->categories[0].defaultStreamMode == 2);

        LoadLine(db, "wheel cat=0 width=64 height=32 bogus=9");
        CHECK(db->entries.numEntries == 1);
        const TextureDatabaseEntry& wheel = db->entries[0];
        CHECK(!std::strcmp(wheel.name, "wheel"));
        CHECK(wheel.nameHash == ExpectedHash("wheel"));
        CHECK(wheel.format == 6);     // category default
        CHECK(wheel.streamMode == 2); // category default, not forced
        CHECK(wheel.flags == 1);      // mipmode default on
        CHECK(wheel.width == 64 && wheel.height == 32);
        CHECK(wheel.detailTiling == 80);
        CHECK(wheel.instance == nullptr);

        LoadLine(db, "detailtex cat=0 isdetail=3 format=7 "
                     "streammode=2 alphamode=5 mipmode=0 hassibling=1 "
                     "hasbias=1 camnorm=1 forcez=1 decalz=1 "
                     "noalphatest=1 detailtile=7");
        const TextureDatabaseEntry& detail = db->entries[1];
        CHECK(detail.format == 7 && detail.alphaFormat == 5);
        CHECK(detail.streamMode == 1); // detail: forced (0x284124)
        CHECK(detail.flags ==
              (2 | 8 | 0x10 | 0x40 | 0x80 | 0x100 | 0x200));
        CHECK(detail.detailTexture == 3);
        CHECK(detail.detailTiling == 7);

        LoadLine(db, "alias cat=0 affiliate=wheel");
        const TextureDatabaseEntry& alias = db->entries[2];
        CHECK(alias.flags == (1 | 4));
        CHECK(!std::strcmp(alias.matchingName, "wheel"));

        // Quoted name with a space: the space still splits the
        // token and the second half overwrites the name (quirk).
        LoadLine(db, "\"my tex\" cat=0");
        CHECK(!std::strcmp(db->entries[3].name, "tex"));
        delete db;
    }

    // ---- LoadEntries: lines, carry-over, backup, errors ----
    {
        g_files.clear();
        SetTextFile("texdb/db/db.txt",
                    "cat=0 name=Cat onfoot=1 slow=2 fast=3\r\n"
                    "x\n"
                    "wheel2 cat=0\n"
                    "last cat=0");
        TextureDatabase* db = MakeDb("db");
        CHECK(db->LoadEntries(false, false));
        CHECK(db->categories.numEntries == 1);
        CHECK(db->entries.numEntries == 2);
        // Short line "x" is not reset and prefixes the next
        // line's name (quirk).
        CHECK(!std::strcmp(db->entries[0].name, "xwheel2"));
        CHECK(!std::strcmp(db->entries[1].name, "last"));
        delete db;

        SetTextFile("texdb/db/db.txt.bak",
                    "cat=0 name=Bak onfoot=1\nentry1 cat=0\n");
        db = MakeDb("db");
        CHECK(db->LoadEntries(false, true));
        CHECK(db->entries.numEntries == 1);
        delete db;

        db = MakeDb("missing");
        CHECK(!db->LoadEntries(false, false));
        delete db;

        db = MakeDb("db");
        int closesBefore = g_closeCalls;
        g_failNextRead = true;
        CHECK(!db->LoadEntries(false, false));
        CHECK(g_closeCalls == closesBefore); // not closed
        delete db;
    }

    // ---- LoadEntries: Default category + long-name affiliate --
    {
        g_files.clear();
        SetTextFile("texdb/db/db.txt",
                    "solo format=3 streammode=2\n");
        TextureDatabase* db = MakeDb("db");
        CHECK(db->LoadEntries(false, false));
        CHECK(db->categories.numEntries == 1);
        CHECK(!std::strcmp(db->categories[0].name, "Default"));
        CHECK(db->categories[0].onFootPriority == 5);
        CHECK(db->categories[0].slowCarPriority == 5);
        CHECK(db->categories[0].fastCarPriority == 5);
        delete db;

        char longName[41];
        std::memset(longName, 'a', 40);
        longName[40] = '\0';
        std::string text = "cat=0 name=Cat onfoot=1\n";
        text += longName;
        text += " cat=0\n";
        SetTextFile("texdb/db/db.txt", text.c_str());
        db = MakeDb("db");
        CHECK(db->LoadEntries(true, false));
        CHECK(db->entries.numEntries == 2);
        CHECK(std::strlen(db->entries[1].name) == 31);
        CHECK(db->entries[1].flags == 4);
        CHECK(!std::strcmp(db->entries[1].matchingName, longName));
        CHECK(db->entries[1].nameHash ==
              ExpectedHash(db->entries[1].name));
        delete db;
    }

    // ---- LoadDataFile: raw, affiliate, RLE, truncation ----
    {
        g_files.clear();
        TextureDatabase* db = MakeDb("db");
        AddEntry(db, "one");
        AddEntry(db, "alias", 4);
        AddEntry(db, "two");
        std::vector<uint8> data;
        AppendRecord(data, 4, 4, 20, 0, 0x11); // 16 payload
        AppendRecord(data, 2, 2, 14, 2, 0x22); // 10 payload, RLE
        g_files["x.tmb"] = data;
        TDBArray<TextureListingContainer> into;
        g_rleCalls = 0;
        CHECK(TextureDatabase_LoadDataFile(db, "x.tmb", into));
        CHECK(into.numEntries == 3);
        CHECK(into[0].dataSize == 16 && !into[0].ownsData);
        CHECK(((const uint8*)into[0].data)[0] == 0x11);
        CHECK(into[1].data == nullptr && into[1].dataSize == 0);
        CHECK(into[2].dataSize == 4 && into[2].ownsData);
        CHECK(((const uint8*)into[2].data)[0] == 0xAB);
        CHECK(g_rleCalls == 1 && g_rleSegSize == 8 &&
              g_rleSegCount == 2);
        CHECK(db->toFree.numEntries == 1);
        for (uint32 i = 0; i < into.numEntries; i++)
            into[i].~TextureListingContainer();
        into.Dealloc();

        // Truncated record destroys even pre-existing
        // containers and deallocates the array (quirk).
        TextureListingContainer pre{};
        pre.data = std::malloc(8);
        pre.dataSize = 8;
        pre.ownsData = true;
        into.Add(pre);
        pre.ownsData = false; // ownership moved to array
        g_files["short.tmb"] = std::vector<uint8>(7, 0);
        int freesBefore = g_containerFrees;
        CHECK(!TextureDatabase_LoadDataFile(db, "short.tmb",
                                            into));
        CHECK(into.numEntries == 0 && into.dataPtr == nullptr);
        CHECK(g_containerFrees == freesBefore + 1);
        CHECK(db->toFree.numEntries == 1); // buffer freed, not kept
        CHECK(!TextureDatabase_LoadDataFile(db, "nope.tmb", into));
        delete db;
    }

    // ---- LoadThumbs ----
    {
        g_files.clear();
        TextureDatabase* db = MakeDb("db");
        AddEntry(db, "one");
        std::vector<uint8> data;
        AppendRecord(data, 4, 4, 20, 0, 0x33);
        g_files["texdb/db/db.dxt.tmb"] = data;
        CHECK(db->LoadThumbs(DF_DXT, true)); // bool ignored
        CHECK(db->thumbs[DF_DXT].numEntries == 1);
        CHECK(!db->LoadThumbs(DF_ETC, false));
        delete db;
    }

    // ---- LoadDataOffsets: UNC, scan, toc write/read, BE ----
    {
        g_files.clear();
        TextureDatabase* db = MakeDb("db");
        AddEntry(db, "one");
        AddEntry(db, "alias", 4);
        AddEntry(db, "two");
        TDBArray<uint32> offsets;
        OSFile file = nullptr;
        CHECK(db->LoadDataOffsets(DF_UNC, offsets, file, false));
        CHECK(offsets.numEntries == 0 && file == nullptr);

        std::vector<uint8> dat;
        AppendRecord(dat, 4, 4, 20, 0, 0x11); // record 32 bytes
        AppendRecord(dat, 2, 2, 14, 0, 0x22); // record 26 bytes
        g_files["texdb/db/db.dxt.dat"] = dat;
        CHECK(db->LoadDataOffsets(DF_DXT, offsets, file, true));
        CHECK(offsets.numEntries == 3);
        CHECK(offsets[0] == 0 && offsets[1] == 0xFFFFFFFFu &&
              offsets[2] == 32);
        OS_FileClose(file);
        file = nullptr;
        // .toc was written: fileSize + offsets.
        const std::vector<uint8>& toc =
            g_files["texdb/db/db.dxt.toc"];
        CHECK(toc.size() == 16);
        CHECK(*(const uint32*)toc.data() == dat.size());
        CHECK(((const uint32*)toc.data())[3] == 32);

        // Toc hit: stored offsets win over scanning.
        std::vector<uint8> fakeToc;
        auto append32 = [&](uint32 v) {
            const uint8* b = (const uint8*)&v;
            fakeToc.insert(fakeToc.end(), b, b + 4);
        };
        append32((uint32)dat.size());
        append32(111);
        append32(222);
        append32(333);
        g_files["texdb/db/db.dxt.toc"] = fakeToc;
        CHECK(db->LoadDataOffsets(DF_DXT, offsets, file, false));
        CHECK(offsets[0] == 111 && offsets[1] == 222 &&
              offsets[2] == 333);
        OS_FileClose(file);
        file = nullptr;

        // Toc size mismatch falls back to scanning.
        fakeToc[0] ^= 0xFF;
        g_files["texdb/db/db.dxt.toc"] = fakeToc;
        CHECK(db->LoadDataOffsets(DF_DXT, offsets, file, false));
        CHECK(offsets[2] == 32);
        OS_FileClose(file);
        file = nullptr;
        offsets.Dealloc();
        delete db;
    }
    {
        // 360: big-endian stored sizes and toc.
        g_files.clear();
        TextureDatabase* db = MakeDb("db");
        AddEntry(db, "one");
        AddEntry(db, "two");
        std::vector<uint8> dat;
        AppendRecord(dat, 4, 4, 0, 0, 0x11);
        // Rewrite storedSize as big-endian 20 and pad payload.
        dat[8] = 0;
        dat[9] = 0;
        dat[10] = 0;
        dat[11] = 20;
        dat.resize(32, 0x11);
        AppendRecord(dat, 2, 2, 14, 0, 0x22);
        g_files["texdb/db/db.360.dat"] = dat;
        TDBArray<uint32> offsets;
        OSFile file = nullptr;
        CHECK(db->LoadDataOffsets(DF_360, offsets, file, true));
        CHECK(offsets.numEntries == 2 && offsets[1] == 32);
        OS_FileClose(file);
        const std::vector<uint8>& toc =
            g_files["texdb/db/db.360.toc"];
        CHECK(toc.size() == 12);
        CHECK(toc[3] == (uint8)dat.size()); // BE fileSize
        CHECK(toc[11] == 32);               // BE offset 32
        offsets.Dealloc();

        // Scan read error deallocates offsets, returns false.
        g_files["texdb/db/db.dxt.dat"] =
            std::vector<uint8>(4, 0);
        CHECK(!db->LoadDataOffsets(DF_DXT, offsets, file, true));
        CHECK(offsets.numEntries == 0 &&
              offsets.numAlloced == 0 &&
              offsets.dataPtr == nullptr);
        delete db;
    }

    if (failures)
        std::printf("%d failures\n", failures);
    else
        std::printf("all TextureDatabase tests passed\n");
    return failures ? 1 : 0;
}
