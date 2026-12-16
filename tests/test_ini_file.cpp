// Host tests for CIniFile (reversed, not device-verified).
// Externals are the already reversed CFileMgr entry points,
// CPopulation::MaxNumberOfPedsInUse,
// CCarCtrl::MaxNumberOfCarsInUse and the gString buffer,
// stubbed weak at the front, out-of-line, so strong
// definitions win when linked with the real TUs. The class
// has no base, so no inert base fake is needed. No
// libc/libm/std::/new/delete/vtable/typeinfo stubs (sscanf
// and fmax/fmin are the real libc/libm ones).
#undef NDEBUG
#include <cmath>
#include <cstdio>
#include <cstring>

#include "../source/game/Core/IniFile.h"

static int failures = 0;
#define CHECK(cond)                                             \
    do {                                                        \
        if (!(cond)) {                                          \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, \
                        #cond);                                 \
            ++failures;                                         \
        }                                                       \
    } while (0)

// ---- weak stubs: reversed externals ------------------------------
// Mangled names are the locked target's (TERAMATI via
// llvm-nm / PLT relocations).
__attribute__((weak)) char gString[0x160] asm("gString");
__attribute__((weak)) int32 MaxNumberOfPedsInUse
    asm("_ZN11CPopulation20MaxNumberOfPedsInUseE");
__attribute__((weak)) int32 MaxNumberOfCarsInUse
    asm("_ZN8CCarCtrl20MaxNumberOfCarsInUseE");

// Fake file layer state.
static const char* g_setDirArg;
static const char* g_openName;
static const char* g_openMode;
static unsigned long long g_openResult;
static const char* g_lines[2];
static int g_readLineCalls;
static int32 g_readLineSize;
static unsigned long long g_closedFile;
static int g_closeCalls;

__attribute__((weak)) void SetDirStub(const char* dir)
    asm("_ZN8CFileMgr6SetDirEPKc");
__attribute__((weak)) void SetDirStub(const char* dir) {
    g_setDirArg = dir;
}

__attribute__((weak)) unsigned long long
OpenFileStub(const char* name, const char* mode)
    asm("_ZN8CFileMgr8OpenFileEPKcS1_");
__attribute__((weak)) unsigned long long
OpenFileStub(const char* name, const char* mode) {
    g_openName = name;
    g_openMode = mode;
    return g_openResult;
}

__attribute__((weak)) bool ReadLineStub(unsigned long long,
                                        char* buf, int32 size)
    asm("_ZN8CFileMgr8ReadLineEyPci");
__attribute__((weak)) bool
ReadLineStub(unsigned long long, char* buf, int32 size) {
    g_readLineSize = size;
    const char* line =
        g_readLineCalls < 2 ? g_lines[g_readLineCalls]
                            : nullptr;
    ++g_readLineCalls;
    if (!line) {
        buf[0] = '\0'; // EOF: empty buffer, false return
        return false;
    }
    std::strncpy(buf, line, static_cast<std::size_t>(size - 1));
    buf[size - 1] = '\0';
    return true;
}

__attribute__((weak)) int32
CloseFileStub(unsigned long long file)
    asm("_ZN8CFileMgr9CloseFileEy");
__attribute__((weak)) int32
CloseFileStub(unsigned long long file) {
    g_closedFile = file;
    ++g_closeCalls;
    return 0;
}

static void ResetFake(unsigned long long openResult,
                      const char* line1, const char* line2) {
    g_setDirArg = nullptr;
    g_openName = nullptr;
    g_openMode = nullptr;
    g_openResult = openResult;
    g_lines[0] = line1;
    g_lines[1] = line2;
    g_readLineCalls = 0;
    g_readLineSize = 0;
    g_closedFile = 0;
    g_closeCalls = 0;
    MaxNumberOfPedsInUse = -7;
    MaxNumberOfCarsInUse = -9;
}

int main() {
    CHECK(sizeof(CIniFile) == 0x1);
    // .data initial values (TERAMATI).
    CHECK(CIniFile::PedNumberMultiplier == 1.0f);
    CHECK(CIniFile::CarNumberMultiplier == 1.0f);

    // Open failure: multipliers untouched (not even
    // clamped), no reads/close, but Max* still assigned.
    CIniFile::PedNumberMultiplier = 9.0f;
    CIniFile::CarNumberMultiplier = -9.0f;
    ResetFake(0, "2.0", "2.0");
    CIniFile::LoadIniFile();
    CHECK(g_setDirArg && g_setDirArg[0] == '\0');
    CHECK(g_openName &&
          std::strcmp(g_openName, "gta3.ini") == 0);
    CHECK(g_openMode && std::strcmp(g_openMode, "r") == 0);
    CHECK(g_readLineCalls == 0);
    CHECK(g_closeCalls == 0);
    CHECK(CIniFile::PedNumberMultiplier == 9.0f);
    CHECK(CIniFile::CarNumberMultiplier == -9.0f);
    CHECK(MaxNumberOfPedsInUse == 25);
    CHECK(MaxNumberOfCarsInUse == 12);

    // Normal two lines; Max* are plain constants, not
    // scaled by the multipliers (quirk).
    ResetFake(0x1234, "2.0\n", "0.75\n");
    CIniFile::LoadIniFile();
    CHECK(CIniFile::PedNumberMultiplier == 2.0f);
    CHECK(CIniFile::CarNumberMultiplier == 0.75f);
    CHECK(g_readLineCalls == 2);
    CHECK(g_readLineSize == 200);
    CHECK(g_closeCalls == 1);
    CHECK(g_closedFile == 0x1234);
    CHECK(MaxNumberOfPedsInUse == 25);
    CHECK(MaxNumberOfCarsInUse == 12);

    // Clamp both ends; exact bounds pass through.
    ResetFake(1, "99", "0.1");
    CIniFile::LoadIniFile();
    CHECK(CIniFile::PedNumberMultiplier == 3.0f);
    CHECK(CIniFile::CarNumberMultiplier == 0.5f);
    ResetFake(1, "3.0", "0.5");
    CIniFile::LoadIniFile();
    CHECK(CIniFile::PedNumberMultiplier == 3.0f);
    CHECK(CIniFile::CarNumberMultiplier == 0.5f);

    // Unparsable lines: sscanf fails, previous values kept
    // and then clamped (return values ignored, quirk).
    CIniFile::PedNumberMultiplier = 9.0f;
    CIniFile::CarNumberMultiplier = -9.0f;
    ResetFake(1, "abc", "xyz");
    CIniFile::LoadIniFile();
    CHECK(CIniFile::PedNumberMultiplier == 3.0f);
    CHECK(CIniFile::CarNumberMultiplier == 0.5f);
    CHECK(g_closeCalls == 1);

    // Missing second line: ReadLine false + empty buffer,
    // car multiplier keeps its previous (clamped) value.
    CIniFile::CarNumberMultiplier = 1.25f;
    ResetFake(1, "1.5", nullptr);
    CIniFile::LoadIniFile();
    CHECK(CIniFile::PedNumberMultiplier == 1.5f);
    CHECK(CIniFile::CarNumberMultiplier == 1.25f);

    // Extra tokens after the number are ignored; leading
    // whitespace is skipped by %f.
    ResetFake(1, "  1.5 junk", "\t2.5 9.9");
    CIniFile::LoadIniFile();
    CHECK(CIniFile::PedNumberMultiplier == 1.5f);
    CHECK(CIniFile::CarNumberMultiplier == 2.5f);

    // NaN parses via %f, then fmaxnm/fminnm semantics
    // (std::fmax/std::fmin) pull it to the lower bound.
    ResetFake(1, "nan", "inf");
    CIniFile::LoadIniFile();
    CHECK(CIniFile::PedNumberMultiplier == 0.5f);
    CHECK(CIniFile::CarNumberMultiplier == 3.0f);

    if (failures == 0)
        std::printf("test_ini_file: all checks passed\n");
    return failures == 0 ? 0 : 1;
}
