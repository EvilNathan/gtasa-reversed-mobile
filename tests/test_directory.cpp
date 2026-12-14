// Host tests for CDirectory. No device, no game process.
// CFileMgr/CKeyGen are already reversed: weak stubs here.
// OS_FileRead is platform layer with a weak inert stub in
// collision_stubs.cpp, so this stub is strong.
#include <cstdio>
#include <cstring>
#include <new>
#include <strings.h>
#include <vector>

#include "../source/game/Core/Directory.h"
#include "../source/game/Core/FileMgr.h"
#include "../source/game/Core/KeyGen.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// Fake file stream shared by ReadBytes/OS_FileRead (same cursor,
// like the original where both read the one handle).
static std::vector<char> g_readData;
static size_t g_readPos = 0;
static std::vector<char> g_written;
static bool g_shortWrite = false;
static const char* g_openName = nullptr;
static const char* g_openMode = nullptr;
static int g_closeCalls = 0;
static std::vector<int32> g_osReadSizes;
static int g_readBytesCalls = 0;

static int32 FakeRead(void* dst, int32 size) {
    const size_t avail = g_readData.size() - g_readPos;
    const size_t n = avail < static_cast<size_t>(size)
                         ? avail
                         : static_cast<size_t>(size);
    std::memcpy(dst, g_readData.data() + g_readPos, n);
    g_readPos += n;
    return static_cast<int32>(n);
}

__attribute__((weak)) unsigned long long
CFileMgr::OpenFile(const char* name, const char* mode) {
    g_openName = name;
    g_openMode = mode;
    g_readPos = 0;
    return 0x1234;
}
__attribute__((weak)) int32 CFileMgr::ReadBytes(unsigned long long,
                                                char* buf, int32 size) {
    ++g_readBytesCalls;
    return FakeRead(buf, size);
}
__attribute__((weak)) unsigned long long
CFileMgr::OpenFileForWriting(const char* name) {
    g_openName = name;
    g_written.clear();
    return 0x5678;
}
__attribute__((weak)) int32 CFileMgr::Write(unsigned long long, char* buf,
                                            int32 size) {
    const int32 n = g_shortWrite ? size - 1 : size;
    g_written.insert(g_written.end(), buf, buf + n);
    return n;
}
__attribute__((weak)) int32 CFileMgr::CloseFile(unsigned long long) {
    ++g_closeCalls;
    return 0;
}
// Strong: platform symbol, weak inert stub exists elsewhere.
int32 OS_FileRead(void*, void* data, int32 size) {
    g_osReadSizes.push_back(size);
    return FakeRead(data, size);
}
__attribute__((weak)) uint32 CKeyGen::GetUppercaseKey(const char* str) {
    if (strcasecmp(str, "alpha.dff") == 0)
        return 111;
    if (strcasecmp(str, "beta.txd") == 0)
        return 222;
    return 999;
}

static CDirectory::DirectoryInfo MakeInfo(uint32 posn, uint16 size,
                                         uint16 realSize,
                                         const char* name) {
    CDirectory::DirectoryInfo info{};
    info.posn = posn;
    info.size = size;
    info.realSize = realSize;
    std::strncpy(info.name, name, sizeof(info.name) - 1);
    return info;
}

int main() {
    // Default ctor: m_bOwnBuffer left uninitialized (quirk).
    alignas(CDirectory) unsigned char raw[sizeof(CDirectory)];
    std::memset(raw, 0xAB, sizeof(raw));
    CDirectory* def = new (raw) CDirectory();
    CHECK(def->m_pDirInfo == nullptr);
    CHECK(def->m_size == 0 && def->m_number == 0);
    CHECK(raw[offsetof(CDirectory, m_bOwnBuffer)] == 0xAB);
    def->~CDirectory(); // null buffer: safe despite poisoned flag

    // Sized ctor + AddItem + capacity overflow (puts, no add).
    CDirectory dir(3);
    CHECK(dir.m_size == 3 && dir.m_number == 0 && dir.m_bOwnBuffer);
    CHECK(dir.m_pDirInfo != nullptr);
    dir.AddItem(MakeInfo(10, 5, 7, "alpha.dff"));
    dir.AddItem(MakeInfo(20, 6, 8, "beta.txd"));
    dir.AddItem(MakeInfo(30, 7, 9, "gamma.col"));
    dir.AddItem(MakeInfo(40, 8, 10, "delta.dat")); // full: dropped
    CHECK(dir.m_number == 3);

    // FindItem(name): case-insensitive, pointer or nullptr.
    CHECK(dir.FindItem("ALPHA.DFF") == &dir.m_pDirInfo[0]);
    CHECK(dir.FindItem("nope") == nullptr);

    // FindItem(name, posn, size): size field, not realSize.
    uint32 posn = 777, size = 888;
    CHECK(dir.FindItem("Beta.Txd", posn, size));
    CHECK(posn == 20 && size == 6);
    posn = 777;
    size = 888;
    CHECK(!dir.FindItem("nope", posn, size));
    CHECK(posn == 777 && size == 888); // untouched on miss

    // FindItem(hash, ...).
    CHECK(dir.FindItem(111, posn, size));
    CHECK(posn == 10 && size == 5);
    posn = 777;
    size = 888;
    CHECK(!dir.FindItem(4242, posn, size));
    CHECK(posn == 777 && size == 888);

    // Init with external buffer: not owned, dtor must not free.
    CDirectory::DirectoryInfo ext[2]{};
    {
        CDirectory borrowed;
        borrowed.Init(2, ext);
        CHECK(borrowed.m_pDirInfo == ext);
        CHECK(borrowed.m_size == 2 && borrowed.m_number == 0);
        CHECK(!borrowed.m_bOwnBuffer);
        borrowed.AddItem(MakeInfo(1, 2, 3, "ext.dff"));
        CHECK(borrowed.m_number == 1);
    }
    CHECK(ext[0].posn == 1); // buffer intact after dtor

    // ReadDirFile: ident via ReadBytes, count+entries via
    // OS_FileRead, appends to existing entries (quirk).
    g_readData.clear();
    auto append = [](const void* p, size_t n) {
        const char* c = static_cast<const char*>(p);
        g_readData.insert(g_readData.end(), c, c + n);
    };
    append("VER2", 4);
    const int32 count = 2;
    append(&count, 4);
    const auto e1 = MakeInfo(100, 11, 12, "one.dff");
    const auto e2 = MakeInfo(200, 13, 14, "two.txd");
    append(&e1, sizeof(e1));
    append(&e2, sizeof(e2));

    CDirectory rd(4);
    rd.AddItem(MakeInfo(1, 1, 1, "pre.dff"));
    g_osReadSizes.clear();
    g_readBytesCalls = 0;
    g_closeCalls = 0;
    rd.ReadDirFile("MODELS\\GTA3.IMG");
    CHECK(std::strcmp(g_openName, "MODELS\\GTA3.IMG") == 0);
    CHECK(std::strcmp(g_openMode, "rb") == 0);
    CHECK(g_readBytesCalls == 1);
    CHECK((g_osReadSizes == std::vector<int32>{4, 32, 32}));
    CHECK(g_closeCalls == 1);
    CHECK(rd.m_number == 3); // appended, not reset
    CHECK(rd.FindItem("pre.dff") == &rd.m_pDirInfo[0]);
    CHECK(rd.FindItem("two.txd") == &rd.m_pDirInfo[2]);
    CHECK(rd.m_pDirInfo[1].posn == 100 && rd.m_pDirInfo[1].size == 11);

    // ReadDirFile with count 0 adds nothing.
    g_readData.clear();
    append("VER2", 4);
    const int32 zero = 0;
    append(&zero, 4);
    rd.ReadDirFile("EMPTY.IMG");
    CHECK(rd.m_number == 3);

    // WriteDirFile: raw entries only, no header.
    g_closeCalls = 0;
    g_shortWrite = false;
    CHECK(rd.WriteDirFile("OUT.DIR"));
    CHECK(std::strcmp(g_openName, "OUT.DIR") == 0);
    CHECK(g_closeCalls == 1);
    CHECK(g_written.size() == 3 * sizeof(CDirectory::DirectoryInfo));
    CHECK(std::memcmp(g_written.data(), rd.m_pDirInfo,
                      g_written.size()) == 0);
    g_shortWrite = true;
    CHECK(!rd.WriteDirFile("OUT.DIR"));

    // Empty directory lookups miss.
    CDirectory empty(0);
    CHECK(empty.FindItem("x") == nullptr);
    CHECK(!empty.FindItem("x", posn, size));
    CHECK(!empty.FindItem(111, posn, size));

    if (failures == 0)
        std::printf("test_directory: all checks passed\n");
    return failures ? 1 : 0;
}
