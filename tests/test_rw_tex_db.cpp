// Host tests for RwTexDb (batexdb.cpp free functions). No
// device, no game process. The OS_File* platform externals
// get strong recording fakes with the original mangled
// names (standard stub pattern); everything else is the
// real RwTexDb.cpp. Quirk cases that would read/write out
// of bounds in the original (HashStringNoCase >127 chars,
// FileWriteEndian size not a multiple of elementSize,
// RLEDecompress segSize 0) are documented in the header
// and deliberately not exercised.
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "../source/game/Renderer/RwTexDb.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- recording fakes: OS_File* platform layer --------------------
static std::vector<std::string> g_log;
static std::string g_openName;
static int g_openArea = -1, g_openAccess = -1;
static std::vector<uint8> g_fileBytes; // served by OS_FileRead
static std::vector<uint8> g_written;   // collected OS_FileWrite
static std::vector<int32> g_writeSizes;
static int g_fakeHandleStorage = 0;
static void* const kHandle = &g_fakeHandleStorage;

OSFileError OS_FileOpen(OSFileDataArea area, void** file,
                        const char* name,
                        OSFileAccessType access) {
    g_log.push_back("open");
    g_openArea = area;
    g_openAccess = access;
    g_openName = name;
    *file = kHandle;
    return OSFE_NoError;
}
int32 OS_FileSize(void* file) {
    g_log.push_back("size");
    CHECK(file == kHandle);
    return static_cast<int32>(g_fileBytes.size());
}
OSFileError OS_FileRead(void* file, void* data, int32 size) {
    g_log.push_back("read");
    CHECK(file == kHandle);
    CHECK(size == static_cast<int32>(g_fileBytes.size()));
    std::memcpy(data, g_fileBytes.data(), g_fileBytes.size());
    return OSFE_NoError;
}
OSFileError OS_FileClose(void* file) {
    g_log.push_back("close");
    CHECK(file == kHandle);
    return OSFE_NoError;
}
OSFileError OS_FileWrite(void* file, const void* data,
                         int32 size) {
    CHECK(file == kHandle);
    g_writeSizes.push_back(size);
    const uint8* p = static_cast<const uint8*>(data);
    g_written.insert(g_written.end(), p, p + size);
    return OSFE_NoError;
}

static void TestHash() {
    const uint8 abc[] = {'a', 'b', 'c'};
    CHECK(HashMem(abc, 0) == 0x0u);
    CHECK(HashMem(abc, 1) == 0x64u);
    CHECK(HashMem(abc, 3) == 0x1B6F3u);
    const uint8 bin[] = {0x00, 0xFF, 0x80};
    CHECK(HashMem(bin, 3) == 0x2269u); // unsigned bytes
    CHECK(HashMem(nullptr, 0) == 0x0u);

    CHECK(HashString("") == 0x0u);
    CHECK(HashString("abc") == 0x1B6F3u);
    CHECK(HashString("ABC") == 0x12630u);
    CHECK(HashString("texture_name") == 0xB2AEA78Cu);
}

static void TestMakeUpper() {
    char s[] = "aBc-z09_@[`{";
    MakeUpper(s);
    CHECK(std::strcmp(s, "ABC-Z09_@[`{") == 0);
    char empty[] = "";
    MakeUpper(empty);
    CHECK(empty[0] == '\0');
    char hi[] = "\x80\xE1\xFFz";
    MakeUpper(hi); // bytes >= 0x80 untouched
    CHECK(static_cast<uint8>(hi[0]) == 0x80);
    CHECK(static_cast<uint8>(hi[1]) == 0xE1);
    CHECK(static_cast<uint8>(hi[2]) == 0xFF);
    CHECK(hi[3] == 'Z');
}

static void TestHashStringNoCase() {
    CHECK(HashStringNoCase("") == 0x0u);
    CHECK(HashStringNoCase("Hello") == 0x567F812u);
    CHECK(HashStringNoCase("HELLO") == 0x567F812u);
    CHECK(HashStringNoCase("hElLo") == HashString("HELLO"));
    CHECK(HashStringNoCase("texture_name") == 0x6329CE61u);
    // Exactly 127 chars fits the static char[128] buffer.
    std::string max(127, 'a');
    CHECK(HashStringNoCase(max.c_str()) ==
          HashString(std::string(127, 'A').c_str()));
    // Input itself is not modified (copy is upper-cased).
    char in[] = "abc";
    CHECK(HashStringNoCase(in) == HashString("ABC"));
    CHECK(std::strcmp(in, "abc") == 0);
}

static void TestHashFile() {
    g_log.clear();
    g_fileBytes = {'a', 'b', 'c'};
    CHECK(HashFile("tex.dat") == 0x1B6F3u);
    CHECK(g_openName == "tex.dat");
    CHECK(g_openArea == OSFDA_Storage);
    CHECK(g_openAccess == OSFAT_Read);
    // Order TERAMATI: open, size, read, close (hash after).
    CHECK(g_log == std::vector<std::string>(
                       {"open", "size", "read", "close"}));

    g_log.clear();
    g_fileBytes.clear(); // empty file hashes to 0
    CHECK(HashFile("empty") == 0x0u);
    CHECK(g_log.size() == 4);
}

static void TestRLE() {
    // segSize 4, marker 0xFF: literal, run x3, literal.
    const uint8 src[] = {1, 2, 3, 4,             // literal
                         0xFF, 3, 9, 8, 7, 6,    // run of 3
                         5, 6, 7, 8};            // literal
    uint8 dst[24];
    std::memset(dst, 0xEE, sizeof(dst));
    RLEDecompress(dst, 20, src, 4, 0xFF);
    const uint8 want[] = {1, 2, 3, 4, 9, 8, 7, 6, 9, 8, 7, 6,
                          9, 8, 7, 6, 5, 6, 7, 8};
    CHECK(std::memcmp(dst, want, sizeof(want)) == 0);
    CHECK(dst[20] == 0xEE); // dst == end stops the loop

    // dstSize 0: no read, no write (null src is fine).
    uint8 guard = 0xEE;
    RLEDecompress(&guard, 0, nullptr, 4, 0xFF);
    CHECK(guard == 0xEE);

    // Run count 0: consumes segSize+2, writes nothing.
    const uint8 src0[] = {0xFF, 0, 9, 9, 9, 9, 1, 2, 3, 4};
    uint8 dst0[4] = {0xEE, 0xEE, 0xEE, 0xEE};
    RLEDecompress(dst0, 4, src0, 4, 0xFF);
    CHECK(dst0[0] == 1 && dst0[3] == 4);

    // Marker > 0xFF never matches: literal copy incl. 0xFF.
    const uint8 srcM[] = {0xFF, 2, 3, 4};
    uint8 dstM[4] = {};
    RLEDecompress(dstM, 4, srcM, 4, 0x1FF);
    CHECK(std::memcmp(dstM, srcM, 4) == 0);

    // Overshoot quirk: dstSize 5 still writes a whole run.
    const uint8 srcO[] = {0xFF, 2, 7, 7, 7, 7};
    uint8 dstO[8];
    std::memset(dstO, 0xEE, sizeof(dstO));
    RLEDecompress(dstO, 5, srcO, 4, 0xFF);
    CHECK(dstO[7] == 7); // 8 bytes written for dstSize 5
}

static void TestFileWriteEndian() {
    uint8 data[] = {0x01, 0x02, 0x03, 0x04, 0x05, 0x06};

    g_written.clear();
    g_writeSizes.clear();
    FileWriteEndian(kHandle, data, 6, 2);
    CHECK(g_written ==
          std::vector<uint8>({2, 1, 4, 3, 6, 5}));
    CHECK(g_writeSizes == std::vector<int32>(6, 1));

    g_written.clear();
    g_writeSizes.clear();
    FileWriteEndian(kHandle, data, 4, 4);
    CHECK(g_written == std::vector<uint8>({4, 3, 2, 1}));
    CHECK(g_writeSizes == std::vector<int32>(4, 1));

    // Other element sizes and size 0 write nothing.
    for (uint32 elem : {0u, 1u, 3u, 8u}) {
        g_written.clear();
        FileWriteEndian(kHandle, data, 4, elem);
        CHECK(g_written.empty());
    }
    g_written.clear();
    FileWriteEndian(kHandle, data, 0, 2);
    FileWriteEndian(kHandle, data, 0, 4);
    CHECK(g_written.empty());
}

int main() {
    TestHash();
    TestMakeUpper();
    TestHashStringNoCase();
    TestHashFile();
    TestRLE();
    TestFileWriteEndian();
    if (failures) {
        std::printf("test_rw_tex_db: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("test_rw_tex_db: all pass\n");
    return 0;
}
