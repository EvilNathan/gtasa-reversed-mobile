// Host tests for CGridRef (reversed, not device-verified).
// Externals have weak inert stubs in collision_stubs.cpp, so
// the recording stubs here are strong. No libc/libm/std::/
// new/delete/vtable/typeinfo stubs; sscanf/strcpy/atoi are
// the real libc ones, as in the original.

#include "../source/game/Core/FileLoader.h"
#include "../source/game/Core/FileMgr.h"
#include "../source/game/Renderer/GridRef.h"

#include <cstdio>
#include <cstring>

#undef NDEBUG
#include <cassert>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

// ---- strong recording stubs (weak-inert base) ---------------------

static char g_setDir[64];
static int g_setDirCalls;
void CFileMgr::SetDir(const char* dir) {
    g_setDirCalls++;
    std::strncpy(g_setDir, dir, sizeof(g_setDir) - 1);
}

static char g_openName[64], g_openMode[16];
static int g_openCalls;
unsigned long long CFileMgr::OpenFile(const char* name,
                                      const char* mode) {
    g_openCalls++;
    std::strncpy(g_openName, name, sizeof(g_openName) - 1);
    std::strncpy(g_openMode, mode, sizeof(g_openMode) - 1);
    return 0x1234ULL;
}

static unsigned long long g_closeArg;
static int g_closeCalls;
int32 CFileMgr::CloseFile(unsigned long long file) {
    g_closeCalls++;
    g_closeArg = file;
    return 0;
}

static const char* g_lines[8];
static int g_lineCount, g_lineIdx;
static unsigned long long g_loadLineArg;
char* CFileLoader::LoadLine(unsigned long long file) {
    g_loadLineArg = file;
    if (g_lineIdx >= g_lineCount)
        return nullptr;
    return const_cast<char*>(g_lines[g_lineIdx++]);
}

static int g_coorsCalls;
static int32 g_coorsArg[4];
static CVector g_coorsRet[4];
CVector StubFindPlayerCoors(int32 player)
    asm("_Z15FindPlayerCoorsi");
CVector StubFindPlayerCoors(int32 player) {
    int i = g_coorsCalls < 4 ? g_coorsCalls : 3;
    g_coorsArg[i] = player;
    g_coorsCalls++;
    return g_coorsRet[i];
}

// RwEngineInstance: +0x230 function pointer, uppercase stub.
static char g_engine[0x238];
void* RwEngineInstance asm("RwEngineInstance") = g_engine;
static int g_transformCalls;
static char* UpperStub(char* s) {
    g_transformCalls++;
    for (char* p = s; *p; p++)
        if (*p >= 'a' && *p <= 'z')
            *p = static_cast<char>(*p - 'a' + 'A');
    return s;
}

int main() {
    *reinterpret_cast<char* (**)(char*)>(g_engine + 0x230) =
        &UpperStub;

    // Init: comment/empty lines skipped, entries stored at
    // [letter-'A'][number-1] after the +0x230 transform.
    g_lines[0] = "# comment";
    g_lines[1] = "";
    g_lines[2] = "A1 downtown";
    g_lines[3] = "J10 42";
    g_lines[4] = "B3 mixedCase";
    g_lineCount = 5;
    CGridRef::Init();
    CHECK(g_setDirCalls == 1 && g_setDir[0] == '\0');
    CHECK(g_openCalls == 1);
    CHECK(std::strcmp(g_openName, "DATA\\GRIDREF.DAT") == 0);
    CHECK(std::strcmp(g_openMode, "rb") == 0);
    CHECK(g_loadLineArg == 0x1234ULL);
    CHECK(g_closeCalls == 1 && g_closeArg == 0x1234ULL);
    CHECK(g_transformCalls == 3);
    CHECK(std::strcmp(GridRefList[0].name[0], "DOWNTOWN") == 0);
    CHECK(std::strcmp(GridRefList[9].name[9], "42") == 0);
    CHECK(std::strcmp(GridRefList[1].name[2], "MIXEDCASE") == 0);

    // Init with immediate EOF still closes the file.
    g_lineCount = 0;
    g_lineIdx = 0;
    CGridRef::Init();
    CHECK(g_closeCalls == 2);

    // GetGridRefPositions(CVector, ...): (pos+3000)/600
    // truncated, y flipped as 9-..., no clamping.
    uint8 x = 0xEE, y = 0xEE;
    CGridRef::GetGridRefPositions(CVector(-3000.0f, -3000.0f, 0),
                                  &x, &y);
    CHECK(x == 0 && y == 9);
    CGridRef::GetGridRefPositions(CVector(2999.0f, 2999.0f, 0),
                                  &x, &y);
    CHECK(x == 9 && y == 0);
    CGridRef::GetGridRefPositions(CVector(0.0f, 0.0f, 0), &x, &y);
    CHECK(x == 5 && y == 4);
    // Negative truncation toward zero, then uint8 wrap.
    CGridRef::GetGridRefPositions(CVector(-3601.0f, 3600.0f, 0),
                                  &x, &y);
    CHECK(x == 0xFF && y == static_cast<uint8>(9 - 11));

    // GetGridRefPositions(uint8*, uint8*): FindPlayerCoors(-1)
    // twice, first result discarded (quirk).
    g_coorsRet[0] = CVector(-3000.0f, -3000.0f, 0);
    g_coorsRet[1] = CVector(0.0f, 0.0f, 0);
    CGridRef::GetGridRefPositions(&x, &y);
    CHECK(g_coorsCalls == 2);
    CHECK(g_coorsArg[0] == -1 && g_coorsArg[1] == -1);
    CHECK(x == 5 && y == 4);

    // GetAreaName quirk: in-range "", out-of-range nullptr,
    // never the stored name.
    char* area = CGridRef::GetAreaName(0, 0);
    CHECK(area != nullptr && area[0] == '\0');
    CHECK(CGridRef::GetAreaName(9, 9) != nullptr);
    CHECK(CGridRef::GetAreaName(10, 0) == nullptr);
    CHECK(CGridRef::GetAreaName(0, 10) == nullptr);
    CHECK(CGridRef::GetAreaName(0xFF, 0xFF) == nullptr);

    // GetArtistBugstarID: atoi of stored entry, 0 out of range.
    CHECK(CGridRef::GetArtistBugstarID(9, 9) == 42);
    CHECK(CGridRef::GetArtistBugstarID(0, 0) == 0); // "DOWNTOWN"
    CHECK(CGridRef::GetArtistBugstarID(10, 0) == 0);
    CHECK(CGridRef::GetArtistBugstarID(0, 10) == 0);
    CHECK(CGridRef::GetArtistBugstarID(0xFF, 0) == 0);

    // Statics exist and are byte-sized writable.
    CGridRef::displayWalls = 1;
    CGridRef::displayAllTheWalls = 1;
    CGridRef::displayCamCords = 1;
    CGridRef::displayGridRef = 1;
    CHECK(CGridRef::displayWalls + CGridRef::displayGridRef == 2);

    if (failures == 0)
        std::printf("test_grid_ref: all checks passed\n");
    return failures ? 1 : 0;
}
