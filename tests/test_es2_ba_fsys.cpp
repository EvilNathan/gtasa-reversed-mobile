// Host tests for Es2BaFsys (es2bafsys.inl). No device, no
// game process. The OSWrapper file layer (not yet reversed)
// gets strong recording fakes with the original mangled
// names; everything else is the real Es2BaFsys.cpp.
#include <cstdio>
#include <cstring>
#include <string>

#include "../source/game/Core/CdStreamOsw.h" // OSFileError etc.
#include "../source/game/Renderer/Es2BaFsys.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- recording fake OS file layer --------------------------------
struct FakeFile {
    std::string data;
    int32 pos = 0;
    std::string written;
};
static FakeFile g_file;
static OSFileError g_openError = OSFE_NoError;
static OSFileError g_closeError = OSFE_NoError;
static OSFileError g_writeError = OSFE_NoError;
static OSFileError g_setPosError = OSFE_NoError;
static OSFileError g_nextReadError = OSFE_NoError;
static int g_readCalls = 0;
static int32 g_lastReadSize = -1;
static int32 g_lastWriteSize = -1;
static int g_openCalls = 0;
static OSFileDataArea g_openArea = OSFDA_MAX;
static OSFileAccessType g_openAccess = OSFAT_MAX;
static std::string g_openName;
static void* g_closedWith = nullptr;

OSFileError OS_FileOpen(OSFileDataArea area, void** file,
                        const char* filename,
                        OSFileAccessType access) {
    ++g_openCalls;
    g_openArea = area;
    g_openAccess = access;
    g_openName = filename;
    *file = &g_file; // set even on error: must be ignored
    return g_openError;
}
OSFileError OS_FileClose(void* file) {
    g_closedWith = file;
    return g_closeError;
}
OSFileError OS_FileRead(void* file, void* buffer, int32 size) {
    ++g_readCalls;
    g_lastReadSize = size;
    if (g_nextReadError != OSFE_NoError) {
        OSFileError e = g_nextReadError;
        g_nextReadError = OSFE_NoError;
        return e;
    }
    FakeFile* f = static_cast<FakeFile*>(file);
    int32 avail = static_cast<int32>(f->data.size()) - f->pos;
    if (avail <= 0)
        return OSFE_EndOfFile;
    int32 n = size < avail ? size : avail;
    std::memcpy(buffer, f->data.data() + f->pos, n);
    f->pos += n;
    return n == size ? OSFE_NoError : OSFE_EndOfFile;
}
OSFileError OS_FileWrite(void* file, const void* buffer,
                         int32 size) {
    g_lastWriteSize = size;
    if (g_writeError != OSFE_NoError)
        return g_writeError;
    static_cast<FakeFile*>(file)->written.append(
        static_cast<const char*>(buffer), size);
    return OSFE_NoError;
}
OSFileError OS_FileSetPosition(void* file, int32 pos) {
    if (g_setPosError != OSFE_NoError)
        return g_setPosError;
    static_cast<FakeFile*>(file)->pos = pos;
    return OSFE_NoError;
}
int32 OS_FileGetPosition(void* file) {
    return static_cast<FakeFile*>(file)->pos;
}

static void Reset(const char* data) {
    g_file = FakeFile{};
    g_file.data = data;
    g_openError = g_closeError = g_writeError = OSFE_NoError;
    g_setPosError = g_nextReadError = OSFE_NoError;
    g_readCalls = 0;
    g_lastReadSize = g_lastWriteSize = -1;
}

int main() {
    char buf[64];

    // rwES2fopen: area always Storage, 'w' anywhere = Write.
    Reset("");
    CHECK(rwES2fopen("a.dat", "rb") == &g_file);
    CHECK(g_openArea == OSFDA_Storage);
    CHECK(g_openAccess == OSFAT_Read);
    CHECK(g_openName == "a.dat");
    CHECK(rwES2fopen("a.dat", "wb") == &g_file);
    CHECK(g_openAccess == OSFAT_Write);
    CHECK(rwES2fopen("a.dat", "rw") == &g_file);
    CHECK(g_openAccess == OSFAT_Write); // strchr, not mode[0]
    CHECK(rwES2fopen("a.dat", "r+") == &g_file);
    CHECK(g_openAccess == OSFAT_Read); // quirk: no ReadWrite
    CHECK(rwES2fopen("a.dat", "W") == &g_file);
    CHECK(g_openAccess == OSFAT_Read); // lowercase only
    g_openError = OSFE_FileNotFound;
    CHECK(rwES2fopen("nope", "r") == nullptr);

    // fread: full nmemb or 0, lastError drives feof.
    Reset("0123456789");
    std::memset(buf, 0, sizeof(buf));
    CHECK(_rwES2fread(buf, 2, 3, &g_file) == 3);
    CHECK(std::memcmp(buf, "012345", 6) == 0);
    CHECK(g_lastReadSize == 6);
    CHECK(_rwES2feof(&g_file) == 0);
    CHECK(_rwES2fread(buf, 4, 2, &g_file) == 0); // only 4 left
    CHECK(_rwES2feof(&g_file) == 1);
    CHECK(_rwES2feof(nullptr) == 1); // stream ignored
    // 32-bit truncated product: (uint32)0x100000001 == 1.
    Reset("abcdef");
    CHECK(_rwES2fread(buf, 0x100000001ULL, 3, &g_file) == 3);
    CHECK(g_lastReadSize == 3);
    CHECK(_rwES2feof(&g_file) == 0);

    // fwrite: same return shape, lastError untouched.
    Reset("x");
    CHECK(_rwES2fread(buf, 1, 5, &g_file) == 0); // EOF latched
    CHECK(_rwES2feof(&g_file) == 1);
    CHECK(_rwES2fwrite("hello", 1, 5, &g_file) == 5);
    CHECK(g_file.written == "hello");
    CHECK(_rwES2feof(&g_file) == 1); // success did not clear
    g_writeError = OSFE_UnknownError;
    CHECK(_rwES2fwrite("hello", 5, 1, &g_file) == 0);
    CHECK(_rwES2feof(&g_file) == 1); // error did not overwrite
    g_writeError = OSFE_NoError;
    CHECK(_rwES2fwrite("abcdef", 0x100000002ULL, 2, &g_file) ==
          2);
    CHECK(g_lastWriteSize == 4); // truncated product

    // fgets: CRLF, lone CR, limit, EOF, partial, n < 2.
    Reset("ab\r\ncd\ref\nlast");
    CHECK(_rwES2fgets(buf, sizeof(buf), &g_file) == buf);
    CHECK(std::strcmp(buf, "ab\n") == 0); // '\r' dropped
    CHECK(_rwES2fgets(buf, sizeof(buf), &g_file) == buf);
    CHECK(std::strcmp(buf, "cdef\n") == 0); // lone '\r' dropped
    CHECK(_rwES2fgets(buf, sizeof(buf), &g_file) == buf);
    CHECK(std::strcmp(buf, "last") == 0); // partial at EOF
    CHECK(_rwES2feof(&g_file) == 1);
    CHECK(_rwES2fgets(buf, sizeof(buf), &g_file) == nullptr);
    Reset("abcdef\n");
    CHECK(_rwES2fgets(buf, 4, &g_file) == buf);
    CHECK(std::strcmp(buf, "abc") == 0); // n - 1 stored
    CHECK(_rwES2fgets(buf, 2, &g_file) == buf);
    CHECK(std::strcmp(buf, "d") == 0);
    int readsBefore = g_readCalls;
    CHECK(_rwES2fgets(buf, 1, &g_file) == nullptr);
    CHECK(_rwES2fgets(buf, 0, &g_file) == nullptr);
    CHECK(_rwES2fgets(buf, -5, &g_file) == nullptr);
    CHECK(g_readCalls == readsBefore); // no read attempted
    // Mid-line non-EOF error: partial line, feof stays 0.
    Reset("xyz\n");
    CHECK(_rwES2fgets(buf, 2, &g_file) == buf); // consumes 'x'
    g_nextReadError = OSFE_UnknownError;
    CHECK(_rwES2fgets(buf, sizeof(buf), &g_file) == nullptr);
    CHECK(_rwES2feof(&g_file) == 0);

    // fputs / fflush: no-ops, lastError untouched.
    Reset("");
    CHECK(_rwES2fread(buf, 1, 1, &g_file) == 0); // latch EOF
    CHECK(_rwES2fputs("never written", &g_file) == 0);
    CHECK(g_file.written.empty());
    CHECK(_rwES2fflush(&g_file) == 0);
    CHECK(_rwES2feof(&g_file) == 1);

    // fseek/ftell: only SEEK_CUR (1) is relative.
    Reset("0123456789");
    CHECK(_rwES2fseek(&g_file, 3, 0) == 0);
    CHECK(_rwES2ftell(&g_file) == 3);
    CHECK(_rwES2feof(&g_file) == 0); // success clears latch
    CHECK(_rwES2fseek(&g_file, 2, 1) == 0);
    CHECK(_rwES2ftell(&g_file) == 5);
    CHECK(_rwES2fseek(&g_file, -1, 1) == 0);
    CHECK(_rwES2ftell(&g_file) == 4);
    CHECK(_rwES2fseek(&g_file, 1, 2) == 0); // SEEK_END quirk
    CHECK(_rwES2ftell(&g_file) == 1);       // absolute, not 11
    CHECK(_rwES2fseek(&g_file, 0x100000005L, 0) == 0);
    CHECK(_rwES2ftell(&g_file) == 5); // 32-bit truncation
    g_setPosError = OSFE_UnknownError;
    CHECK(_rwES2fseek(&g_file, 0, 0) == -1);
    CHECK(_rwES2feof(&g_file) == 0); // error latched, not EOF
    g_setPosError = OSFE_NoError;

    // fclose: 1 on error, 0 on success, lastError untouched.
    Reset("");
    CHECK(_rwES2fread(buf, 1, 1, &g_file) == 0); // latch EOF
    CHECK(_rwES2fclose(&g_file) == 0);
    CHECK(g_closedWith == &g_file);
    CHECK(_rwES2feof(&g_file) == 1);
    g_closeError = OSFE_UnknownError;
    CHECK(_rwES2fclose(&g_file) == 1);
    CHECK(_rwES2feof(&g_file) == 1);

    if (failures == 0)
        std::printf("test_es2_ba_fsys: all checks passed\n");
    return failures ? 1 : 0;
}
