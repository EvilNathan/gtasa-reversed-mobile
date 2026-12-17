// Host tests for the Effects/fxUtils.cpp free functions
// (FxUtilsFree, reversed, not device-verified). Weak stubs
// for the already-reversed CFileMgr callees; the wrappers
// must pass arguments and results through untouched, with
// ReadLine's result masked to bit 0. No libc/libm/std::/
// new/delete or vtable/typeinfo stubs.
#undef NDEBUG
#include "../source/game/Fx/FxUtilsFree.h"
#include "../source/game/Core/FileMgr.h"

#include <cstdio>
#include <cstring>

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- recording state ----
static const char* lastOpenName = nullptr;
static const char* lastOpenMode = nullptr;
static unsigned long long openResult = 0;
static int openCalls = 0;
static unsigned long long lastReadFile = 0;
static char* lastReadBuf = nullptr;
static int32 lastReadSize = 0;
static bool readResult = false;
static int readCalls = 0;
static unsigned long long lastCloseFile = 0;
static int32 closeResult = 0;
static int closeCalls = 0;

// ---- weak stubs: already reversed (Core/FileMgr.cpp) ----
__attribute__((weak)) unsigned long long
CFileMgr::OpenFile(const char* name, const char* mode) {
    ++openCalls;
    lastOpenName = name;
    lastOpenMode = mode;
    return openResult;
}
__attribute__((weak)) bool CFileMgr::ReadLine(unsigned long long file,
                                              char* buf, int32 size) {
    ++readCalls;
    lastReadFile = file;
    lastReadBuf = buf;
    lastReadSize = size;
    if (size > 0) {
        std::strncpy(buf, "line", static_cast<std::size_t>(size));
    }
    return readResult;
}
__attribute__((weak)) int32 CFileMgr::CloseFile(unsigned long long file) {
    ++closeCalls;
    lastCloseFile = file;
    return closeResult;
}

int main() {
    // OpenFile: exact pointer passthrough, handle untouched
    // (including the 0 = failure handle and a wide handle).
    openResult = 0x1122334455667788ULL;
    CHECK(OpenFile("effects.fxp", "rb") == 0x1122334455667788ULL);
    CHECK(openCalls == 1);
    CHECK(lastOpenName != nullptr &&
          std::strcmp(lastOpenName, "effects.fxp") == 0);
    CHECK(lastOpenMode != nullptr &&
          std::strcmp(lastOpenMode, "rb") == 0);
    openResult = 0;
    CHECK(OpenFile(nullptr, nullptr) == 0);
    CHECK(openCalls == 2);
    CHECK(lastOpenName == nullptr && lastOpenMode == nullptr);

    // ReadLine: args passthrough, bool8 result exactly 0/1,
    // buffer written only by the callee.
    char buf[16];
    std::memset(buf, 0x7F, sizeof(buf));
    readResult = true;
    CHECK(ReadLine(42, buf, 16) == 1);
    CHECK(readCalls == 1);
    CHECK(lastReadFile == 42 && lastReadBuf == buf &&
          lastReadSize == 16);
    CHECK(std::strcmp(buf, "line") == 0);
    readResult = false;
    CHECK(ReadLine(0, buf, -1) == 0);
    CHECK(readCalls == 2);
    CHECK(lastReadFile == 0 && lastReadSize == -1);

    // CloseFile: handle passthrough, int32 result untouched
    // (0 and the nonzero-on-error values alike).
    closeResult = 0;
    CHECK(CloseFile(42) == 0);
    CHECK(closeCalls == 1 && lastCloseFile == 42);
    closeResult = -7;
    CHECK(CloseFile(0xFFFFFFFFFFFFFFFFULL) == -7);
    CHECK(closeCalls == 2 &&
          lastCloseFile == 0xFFFFFFFFFFFFFFFFULL);

    if (failures == 0) {
        std::printf("test_fx_utils_free: all checks passed\n");
        return 0;
    }
    std::printf("test_fx_utils_free: %d failure(s)\n", failures);
    return 1;
}
