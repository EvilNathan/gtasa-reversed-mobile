// Host tests for RwFileSystem (bafsys.cpp). No device, no
// game process. The es2bafsys.inl shims (reversed in
// Es2BaFsys.cpp, tested there) get strong recording stubs
// with the original mangled names so slot identity is
// checkable; RwEngineInstance points at a fake RwGlobals
// buffer. Everything else is the real RwFileSystem.cpp.
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

#include "../source/game/Renderer/RwFileSystem.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- fake engine instance -----------------------------------------
// Sized past fileFuncs (0x178 + 0x58); a second buffer proves
// rwfexist re-reads RwEngineInstance for the fclose slot.
alignas(16) static unsigned char g_globals[0x200];
alignas(16) static unsigned char g_globals2[0x200];
void* RwEngineInstance = g_globals; // extern "C" via header

static RwFileFunctions* FileFuncs(unsigned char* base) {
    return reinterpret_cast<RwFileFunctions*>(base + 0x178);
}

// ---- recording stubs for the es2bafsys.inl slots -------------------
static int g_handleStorage;
static void* g_openResult = &g_handleStorage;
static int g_openCalls = 0;
static std::string g_openName;
static std::string g_openMode;
static int g_closeCalls = 0;
static void* g_closedWith = nullptr;
static int32 g_closeResult = 0;
static bool g_swapInstanceOnOpen = false;

void* rwES2fopen(const char* name, const char* access) {
    ++g_openCalls;
    g_openName = name;
    g_openMode = access;
    if (g_swapInstanceOnOpen)
        RwEngineInstance = g_globals2;
    return g_openResult;
}
int32 _rwES2fclose(void* stream) {
    ++g_closeCalls;
    g_closedWith = stream;
    return g_closeResult;
}
std::size_t _rwES2fread(void*, std::size_t, std::size_t, void*) {
    return 0;
}
std::size_t _rwES2fwrite(const void*, std::size_t, std::size_t,
                         void*) {
    return 0;
}
char* _rwES2fgets(char*, int32, void*) { return nullptr; }
int32 _rwES2fputs(const char*, void*) { return 0; }
int32 _rwES2feof(void*) { return 0; }
int32 _rwES2fseek(void*, long, int32) { return 0; }
int32 _rwES2ftell(void*) { return 0; }
int32 _rwES2fflush(void*) { return 0; }

// Replacement slots proving rwfexist goes through the table.
static int g_altOpenCalls = 0;
static int g_altCloseCalls = 0;
static void* AltFopen(const char*, const char*) {
    ++g_altOpenCalls;
    return &g_handleStorage;
}
static int32 AltFclose(void*) {
    ++g_altCloseCalls;
    return 0;
}

static void Reset() {
    std::memset(g_globals, 0xA5, sizeof(g_globals));
    std::memset(g_globals2, 0xA5, sizeof(g_globals2));
    RwEngineInstance = g_globals;
    g_openResult = &g_handleStorage;
    g_openCalls = g_closeCalls = 0;
    g_altOpenCalls = g_altCloseCalls = 0;
    g_closedWith = nullptr;
    g_closeResult = 0;
    g_swapInstanceOnOpen = false;
}

int main() {
    // RwOsGetFileInterface: bare +0x178, no null check.
    Reset();
    CHECK(RwOsGetFileInterface() == FileFuncs(g_globals));
    RwEngineInstance = nullptr;
    CHECK(reinterpret_cast<std::uintptr_t>(
              RwOsGetFileInterface()) == 0x178);
    RwEngineInstance = g_globals;

    // _rwFileSystemOpen: returns 1, overwrites all 11 slots
    // (sentinel-filled), nothing outside fileFuncs touched.
    Reset();
    CHECK(_rwFileSystemOpen() == 1);
    RwFileFunctions* ff = FileFuncs(g_globals);
    CHECK(ff->rwfexist != nullptr);
    CHECK(ff->rwfopen == &rwES2fopen);
    CHECK(ff->rwfclose == &_rwES2fclose);
    CHECK(ff->rwfread == &_rwES2fread);
    CHECK(ff->rwfwrite == &_rwES2fwrite);
    CHECK(ff->rwfgets == &_rwES2fgets);
    CHECK(ff->rwfputs == &_rwES2fputs);
    CHECK(ff->rwfeof == &_rwES2feof);
    CHECK(ff->rwfseek == &_rwES2fseek);
    CHECK(ff->rwfflush == &_rwES2fflush);
    CHECK(ff->rwftell == &_rwES2ftell);
    for (int i = 0; i < 0x178; ++i)
        CHECK(g_globals[i] == 0xA5);
    for (std::size_t i = 0x178 + sizeof(RwFileFunctions);
         i < sizeof(g_globals); ++i)
        CHECK(g_globals[i] == 0xA5);

    // _rwFileSystemClose: bare ret, slots stay installed.
    _rwFileSystemClose();
    CHECK(ff->rwfopen == &rwES2fopen);
    CHECK(ff->rwfexist != nullptr);

    // rwfexist via the slot: "rb", close on success only,
    // fclose return ignored, 1/0 result.
    Reset();
    _rwFileSystemOpen();
    CHECK(ff->rwfexist("data.dat") == 1);
    CHECK(g_openCalls == 1);
    CHECK(g_openName == "data.dat");
    CHECK(g_openMode == "rb");
    CHECK(g_closeCalls == 1);
    CHECK(g_closedWith == &g_handleStorage);
    g_closeResult = 1; // fclose error: still exists
    CHECK(ff->rwfexist("data.dat") == 1);
    CHECK(g_closeCalls == 2);
    g_openResult = nullptr;
    CHECK(ff->rwfexist("missing.dat") == 0);
    CHECK(g_openName == "missing.dat");
    CHECK(g_closeCalls == 2); // no close without a handle

    // rwfexist uses the currently installed slots, not the
    // ES2 functions directly.
    Reset();
    _rwFileSystemOpen();
    ff->rwfopen = &AltFopen;
    ff->rwfclose = &AltFclose;
    CHECK(ff->rwfexist("anything") == 1);
    CHECK(g_altOpenCalls == 1);
    CHECK(g_altCloseCalls == 1);
    CHECK(g_openCalls == 0);
    CHECK(g_closeCalls == 0);

    // RwEngineInstance is re-read for the fclose slot: a
    // fopen that swaps the instance makes fclose come from
    // the new instance's table.
    Reset();
    _rwFileSystemOpen();
    RwFileFunctions* ff2 = FileFuncs(g_globals2);
    ff2->rwfclose = &AltFclose;
    g_swapInstanceOnOpen = true;
    CHECK(ff->rwfexist("swap.dat") == 1);
    CHECK(g_openCalls == 1);      // fopen from first table
    CHECK(g_altCloseCalls == 1);  // fclose from second table
    CHECK(g_closeCalls == 0);

    if (failures == 0)
        std::printf("test_rw_file_system: all checks passed\n");
    return failures ? 1 : 0;
}
