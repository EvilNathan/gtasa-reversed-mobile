// Host tests for RwStreamFree (bastream.cpp). No device, no
// game process. Externals get strong recording fakes with
// the original mangled names: RwEngineInstance block with
// fileFuncs/memoryFuncs/memoryAlloc/memoryFree slots,
// RwFreeListCreateAndPreallocateSpace/Destroy, _rwerror/
// RwErrorSet.
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "../source/game/Renderer/RwStreamFree.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- fake engine block -------------------------------------------
static uint8 g_engine[0x288];
void* RwEngineInstance = g_engine;
static const int32 kGlobalsOffset = 0x100; // free-list slot

template <typename T>
static T& Slot(std::size_t offset) {
    return *reinterpret_cast<T*>(g_engine + offset);
}

// ---- recording fakes ---------------------------------------------
static int32 g_errPlugin = -99, g_errCode = 0, g_errCount = 0;
static uint32 g_errArg = 0;
int32 _rwerror(int32 code, ...) {
    va_list ap;
    va_start(ap, code);
    g_errArg = va_arg(ap, uint32);
    va_end(ap);
    return code;
}
void RwErrorSet(RwError* error) {
    g_errPlugin = error->pluginID;
    g_errCode = error->errorCode;
    ++g_errCount;
}

static int32 g_createArgs[4];
static bool g_createFail = false;
static RwFreeList g_fakeFreeList;
static int g_destroyCount = 0;
static void* g_destroyed = nullptr;
RwFreeList* RwFreeListCreateAndPreallocateSpace(
    int32 entrySize, int32 entriesPerBlock, int32 alignment,
    int32 numBlocksToPreallocate, RwFreeList*) {
    g_createArgs[0] = entrySize;
    g_createArgs[1] = entriesPerBlock;
    g_createArgs[2] = alignment;
    g_createArgs[3] = numBlocksToPreallocate;
    return g_createFail ? nullptr : &g_fakeFreeList;
}
RwBool RwFreeListDestroy(RwFreeList* freeList) {
    ++g_destroyCount;
    g_destroyed = freeList;
    return 1;
}

// memoryFuncs / memoryAlloc / memoryFree
static bool g_mallocFail = false, g_reallocFail = false;
static std::vector<std::size_t> g_mallocSizes, g_reallocSizes;
static void* FakeMalloc(unsigned long size) {
    g_mallocSizes.push_back(size);
    return g_mallocFail ? nullptr : std::malloc(size);
}
static void FakeFree(void* p) { std::free(p); }
static void* FakeRealloc(void* p, unsigned long size) {
    g_reallocSizes.push_back(size);
    return g_reallocFail ? nullptr : std::realloc(p, size);
}
static void* FakeCalloc(unsigned long n, unsigned long size) {
    return std::calloc(n, size);
}
static bool g_allocFail = false;
static int g_allocCount = 0, g_freeCount = 0;
static void* g_lastFreed = reinterpret_cast<void*>(1);
static void* FakeAlloc(RwFreeList*) {
    ++g_allocCount;
    return g_allocFail ? nullptr : std::malloc(sizeof(RwStream));
}
static RwFreeList* FakeMemFree(RwFreeList* freeList, void* entry) {
    ++g_freeCount;
    g_lastFreed = entry;
    std::free(entry);
    return freeList;
}

// fake file layer
struct FakeFile {
    std::vector<uint8> data;
    std::size_t pos = 0;
    int fcloseRet = 0;
    int ftellRet = 0;
    bool eof = false;
    bool seekFail = false;
    std::size_t readCap = ~std::size_t(0);
    std::size_t writeCap = ~std::size_t(0);
};
static FakeFile g_file;
static std::string g_openName, g_openMode;
static bool g_openFail = false;
static int g_fcloseCount = 0;
static void* FakeFopen(const char* name, const char* mode) {
    g_openName = name;
    g_openMode = mode;
    return g_openFail ? nullptr : &g_file;
}
static int32 FakeFclose(void*) {
    ++g_fcloseCount;
    return g_file.fcloseRet;
}
static std::size_t FakeFread(void* ptr, std::size_t size,
                             std::size_t nmemb, void*) {
    std::size_t want = size * nmemb;
    std::size_t avail = g_file.data.size() - g_file.pos;
    std::size_t n = want < avail ? want : avail;
    if (n > g_file.readCap)
        n = g_file.readCap;
    std::memcpy(ptr, g_file.data.data() + g_file.pos, n);
    g_file.pos += n;
    return n / size;
}
static std::size_t FakeFwrite(const void* ptr, std::size_t size,
                              std::size_t nmemb, void*) {
    std::size_t want = size * nmemb;
    std::size_t n = want < g_file.writeCap ? want : g_file.writeCap;
    const uint8* p = static_cast<const uint8*>(ptr);
    if (g_file.pos + n > g_file.data.size())
        g_file.data.resize(g_file.pos + n);
    std::memcpy(g_file.data.data() + g_file.pos, p, n);
    g_file.pos += n;
    return n / size;
}
static int32 FakeFeof(void*) { return g_file.eof ? 1 : 0; }
static int32 FakeFseek(void*, long offset, int32 whence) {
    CHECK(whence == 1);
    if (g_file.seekFail)
        return -1;
    g_file.pos += static_cast<std::size_t>(offset);
    return 0;
}
static int32 FakeFtell(void*) { return g_file.ftellRet; }

// custom callbacks
static int g_customClose = 0, g_customRead = 0, g_customWrite = 0,
           g_customSkip = 0;
static RwBool g_customRet = 1;
static RwBool CustomClose(void*) {
    ++g_customClose;
    return g_customRet;
}
static uint32 CustomRead(void*, void* buffer, uint32 length) {
    ++g_customRead;
    std::memset(buffer, 0xAB, length);
    return length - 1;
}
static RwBool CustomWrite(void*, const void*, uint32) {
    ++g_customWrite;
    return g_customRet;
}
static RwBool CustomSkip(void*, uint32) {
    ++g_customSkip;
    return g_customRet;
}

static void Reset() {
    std::memset(g_engine, 0, sizeof(g_engine));
    RwFileFunctions& ff = Slot<RwFileFunctions>(0x178);
    ff.rwfopen = &FakeFopen;
    ff.rwfclose = &FakeFclose;
    ff.rwfread = &FakeFread;
    ff.rwfwrite = &FakeFwrite;
    ff.rwfeof = &FakeFeof;
    ff.rwfseek = &FakeFseek;
    ff.rwftell = &FakeFtell;
    RwMemoryFunctions& mf = Slot<RwMemoryFunctions>(0x248);
    mf.rwmalloc = &FakeMalloc;
    mf.rwfree = &FakeFree;
    mf.rwrealloc = &FakeRealloc;
    mf.rwcalloc = &FakeCalloc;
    Slot<void* (*)(RwFreeList*)>(0x268) = &FakeAlloc;
    Slot<RwFreeList* (*)(RwFreeList*, void*)>(0x270) = &FakeMemFree;
    g_errPlugin = -99;
    g_errCode = 0;
    g_errCount = 0;
    g_errArg = 0;
    g_createFail = false;
    g_destroyCount = 0;
    g_destroyed = nullptr;
    g_mallocFail = g_reallocFail = false;
    g_mallocSizes.clear();
    g_reallocSizes.clear();
    g_allocFail = false;
    g_allocCount = g_freeCount = 0;
    g_lastFreed = reinterpret_cast<void*>(1);
    g_file = FakeFile();
    g_openName.clear();
    g_openMode.clear();
    g_openFail = false;
    g_fcloseCount = 0;
    g_customClose = g_customRead = g_customWrite = g_customSkip = 0;
    g_customRet = 1;
    // module open with default params (16/1 unless a test
    // changed them; SetFreeListCreateParams is tested first)
    CHECK(_rwStreamModuleOpen(g_engine, kGlobalsOffset, 8) ==
          g_engine);
}

int main() {
    // SetFreeListCreateParams -> ModuleOpen args; defaults
    // are only observable before any test changes them, so
    // check the stored values through a fresh open first.
    Reset();
    CHECK(g_createArgs[0] == 0x40 && g_createArgs[1] == 16 &&
          g_createArgs[2] == 4 && g_createArgs[3] == 1);
    CHECK(Slot<RwFreeList*>(kGlobalsOffset) == &g_fakeFreeList);
    RwStreamSetFreeListCreateParams(7, 3);
    CHECK(_rwStreamModuleOpen(g_engine, kGlobalsOffset, 8) ==
          g_engine);
    CHECK(g_createArgs[1] == 7 && g_createArgs[3] == 3);
    RwStreamSetFreeListCreateParams(16, 1);
    // ModuleOpen failure returns null, slot nulled.
    Reset();
    g_createFail = true;
    CHECK(_rwStreamModuleOpen(g_engine, kGlobalsOffset, 8) ==
          nullptr);
    CHECK(Slot<RwFreeList*>(kGlobalsOffset) == nullptr);
    // ModuleClose destroys stored list, ignores offset/size.
    Reset();
    CHECK(_rwStreamModuleClose(g_engine, 0x999, 0) == g_engine);
    CHECK(g_destroyCount == 1 && g_destroyed == &g_fakeFreeList);
    // Close with null slot: no destroy, still returns.
    Slot<RwFreeList*>(kGlobalsOffset) = nullptr;
    CHECK(_rwStreamModuleClose(g_engine, 0, 0) == g_engine);
    CHECK(g_destroyCount == 1);

    // Initialize: null stream, invalid type/access, fields
    // stored before validation, position untouched.
    Reset();
    CHECK(_rwStreamInitialize(nullptr, 1, rwSTREAMMEMORY,
                              rwSTREAMWRITE, nullptr) == nullptr);
    CHECK(g_errCount == 0);
    RwStream s;
    std::memset(&s, 0x5A, sizeof(s));
    s.position = 1234;
    CHECK(_rwStreamInitialize(&s, 0, rwNASTREAM, rwSTREAMREAD,
                              nullptr) == nullptr);
    CHECK(g_errCount == 1 && g_errPlugin == 0 && g_errCode == 0xE);
    CHECK(s.type == rwNASTREAM && s.accessType == rwSTREAMREAD &&
          s.rwOwned == 0 && s.position == 1234);
    CHECK(_rwStreamInitialize(&s, 0, rwSTREAMFILENAME,
                              rwNASTREAMACCESS, "x") == nullptr);
    CHECK(g_errCode == 0xD && g_errCount == 2);
    CHECK(_rwStreamInitialize(&s, 0, rwSTREAMMEMORY,
                              rwNASTREAMACCESS, nullptr) ==
          nullptr);
    CHECK(g_errCode == 0xD && g_errCount == 3);

    // Initialize FILE: ftell gate, no error on failure.
    Reset();
    g_file.ftellRet = -1;
    CHECK(_rwStreamInitialize(&s, 0, rwSTREAMFILE, rwSTREAMREAD,
                              &g_file) == nullptr);
    CHECK(g_errCount == 0);
    g_file.ftellRet = 42;
    CHECK(_rwStreamInitialize(&s, 0, rwSTREAMFILE,
                              rwNASTREAMACCESS, &g_file) == &s);
    CHECK(s.Type.file.fpFile == &g_file);

    // Initialize FILENAME modes + fopen failure (no error).
    Reset();
    CHECK(_rwStreamInitialize(&s, 0, rwSTREAMFILENAME,
                              rwSTREAMREAD, "a.bin") == &s);
    CHECK(g_openName == "a.bin" && g_openMode == "rb");
    CHECK(_rwStreamInitialize(&s, 0, rwSTREAMFILENAME,
                              rwSTREAMWRITE, "a.bin") == &s);
    CHECK(g_openMode == "wb");
    CHECK(_rwStreamInitialize(&s, 0, rwSTREAMFILENAME,
                              rwSTREAMAPPEND, "a.bin") == &s);
    CHECK(g_openMode == "ab");
    g_openFail = true;
    CHECK(_rwStreamInitialize(&s, 0, rwSTREAMFILENAME,
                              rwSTREAMREAD, "a.bin") == nullptr);
    CHECK(g_errCount == 0);

    // Initialize MEMORY read/write/append.
    Reset();
    uint8 backing[8] = {1, 2, 3, 4, 5, 6, 7, 8};
    RwMemory mem = {backing, 8, {}};
    CHECK(_rwStreamInitialize(&s, 0, rwSTREAMMEMORY, rwSTREAMREAD,
                              &mem) == &s);
    CHECK(s.Type.memory.position == 0 && s.Type.memory.nSize == 8 &&
          s.Type.memory.memBlock == backing);
    CHECK(_rwStreamInitialize(&s, 0, rwSTREAMMEMORY,
                              rwSTREAMAPPEND, &mem) == &s);
    CHECK(s.Type.memory.position == 8);
    CHECK(_rwStreamInitialize(&s, 0, rwSTREAMMEMORY, rwSTREAMWRITE,
                              &mem) == &s);
    CHECK(s.Type.memory.position == 0 && s.Type.memory.nSize == 0 &&
          s.Type.memory.memBlock == nullptr);

    // Initialize CUSTOM copies the whole block.
    RwStreamCustom custom = {&CustomClose, &CustomRead,
                             &CustomWrite, &CustomSkip, &g_file};
    CHECK(_rwStreamInitialize(&s, 0, rwSTREAMCUSTOM, rwSTREAMREAD,
                              &custom) == &s);
    CHECK(s.Type.custom.sfnread == &CustomRead &&
          s.Type.custom.data == &g_file);

    // Memory read/write/skip round trip + growth.
    Reset();
    RwStream* ms = RwStreamOpen(rwSTREAMMEMORY, rwSTREAMWRITE,
                                nullptr);
    CHECK(ms != nullptr && ms->rwOwned == 1);
    CHECK(RwStreamWrite(ms, "hello", 5) == ms);
    CHECK(g_mallocSizes.size() == 1 && g_mallocSizes[0] == 0x200);
    CHECK(ms->Type.memory.nSize == 0x200 &&
          ms->Type.memory.position == 5);
    std::vector<uint8> big(600, 0x77);
    CHECK(RwStreamWrite(ms, big.data(), 600) == ms);
    // grow by max(600, 0x200) = 600 -> 0x200 + 600
    CHECK(g_reallocSizes.size() == 1 &&
          g_reallocSizes[0] == 0x200 + 600);
    CHECK(ms->Type.memory.position == 605);
    RwMemory out = {};
    CHECK(RwStreamClose(ms, &out) == 1);
    CHECK(out.start != nullptr && out.length == 605); // position
    CHECK(g_freeCount == 1);
    // read back, clamp + pluginID 1 error
    RwStream* rs = RwStreamOpen(rwSTREAMMEMORY, rwSTREAMREAD, &out);
    CHECK(rs != nullptr);
    char buf[16] = {};
    CHECK(RwStreamRead(rs, buf, 5) == 5);
    CHECK(std::memcmp(buf, "hello", 5) == 0);
    CHECK(RwStreamSkip(rs, 600) == rs);
    CHECK(rs->Type.memory.position == 605);
    CHECK(RwStreamRead(rs, buf, 4) == 0);
    CHECK(g_errCount == 1 && g_errPlugin == 1 && g_errCode == 5);
    // skip past end clamps position, error, null
    CHECK(RwStreamSkip(rs, 10) == nullptr);
    CHECK(rs->Type.memory.position == 605);
    CHECK(g_errCount == 2 && g_errPlugin == 0 && g_errCode == 5);
    // close read stream: pData untouched
    RwMemory out2 = {backing, 99, {}};
    CHECK(RwStreamClose(rs, &out2) == 1);
    CHECK(out2.start == backing && out2.length == 99);
    std::free(out.start);

    // Memory write alloc/realloc failures.
    Reset();
    ms = RwStreamOpen(rwSTREAMMEMORY, rwSTREAMWRITE, nullptr);
    g_mallocFail = true;
    CHECK(RwStreamWrite(ms, "x", 1) == nullptr);
    CHECK(g_errPlugin == 0 &&
          g_errCode == static_cast<int32>(0x80000013u) &&
          g_errArg == 0x200);
    CHECK(ms->Type.memory.memBlock == nullptr &&
          ms->Type.memory.nSize == 0);
    g_mallocFail = false;
    CHECK(RwStreamWrite(ms, "x", 1) == ms);
    g_reallocFail = true;
    CHECK(RwStreamWrite(ms, big.data(), 600) == nullptr);
    CHECK(g_errArg == 600); // growth amount, not new size
    CHECK(ms->Type.memory.nSize == 0x200 &&
          ms->Type.memory.position == 1);
    g_reallocFail = false;
    RwMemory out3 = {};
    CHECK(RwStreamClose(ms, &out3) == 1);
    std::free(out3.start);

    // File read/write/skip/close through FILENAME.
    Reset();
    g_file.data = {'a', 'b', 'c', 'd'};
    RwStream* fs = RwStreamOpen(rwSTREAMFILENAME, rwSTREAMREAD,
                                "f.bin");
    CHECK(fs != nullptr);
    CHECK(RwStreamRead(fs, buf, 2) == 2 && buf[0] == 'a');
    CHECK(RwStreamSkip(fs, 1) == fs && g_file.pos == 3);
    CHECK(RwStreamRead(fs, buf, 4) == 1); // short, feof clear
    CHECK(g_errCode == static_cast<int32>(0x8000001Au) &&
          g_errPlugin == 0);
    g_file.eof = true;
    g_file.pos = 4;
    CHECK(RwStreamRead(fs, buf, 4) == 0);
    CHECK(g_errCode == 5);
    // skip failure: feof set -> error 5; clear -> silent
    g_file.seekFail = true;
    int before = g_errCount;
    CHECK(RwStreamSkip(fs, 1) == nullptr);
    CHECK(g_errCount == before + 1 && g_errCode == 5);
    g_file.eof = false;
    CHECK(RwStreamSkip(fs, 1) == nullptr);
    CHECK(g_errCount == before + 1);
    // skip 0 always succeeds, even invalid type
    CHECK(RwStreamSkip(fs, 0) == fs);
    RwStream bad;
    std::memset(&bad, 0, sizeof(bad));
    bad.type = rwNASTREAM;
    CHECK(RwStreamSkip(&bad, 0) == &bad);
    CHECK(RwStreamRead(&bad, buf, 1) == 0 && g_errCode == 0xE);
    CHECK(RwStreamWrite(&bad, buf, 1) == nullptr &&
          g_errCode == 0xE);
    CHECK(RwStreamSkip(&bad, 1) == nullptr && g_errCode == 0xE);
    // close filename: fclose result, rwOwned freed
    g_file.fcloseRet = 1;
    CHECK(RwStreamClose(fs, nullptr) == 0);
    CHECK(g_fcloseCount == 1 && g_freeCount == 1);
    // invalid close: error, no free even if rwOwned
    bad.rwOwned = 1;
    before = g_freeCount;
    CHECK(RwStreamClose(&bad, nullptr) == 0);
    CHECK(g_errCode == 0xE && g_freeCount == before);
    // file write short -> 0x8000001C
    Reset();
    fs = RwStreamOpen(rwSTREAMFILENAME, rwSTREAMWRITE, "f.bin");
    g_file.writeCap = 2;
    CHECK(RwStreamWrite(fs, "abcd", 4) == nullptr);
    CHECK(g_errCode == static_cast<int32>(0x8000001Cu));
    g_file.writeCap = ~std::size_t(0);
    CHECK(RwStreamWrite(fs, "abcd", 4) == fs);
    CHECK(RwStreamClose(fs, nullptr) == 1);
    // FILE close never fcloses
    Reset();
    fs = RwStreamOpen(rwSTREAMFILE, rwSTREAMREAD, &g_file);
    CHECK(fs != nullptr);
    CHECK(RwStreamClose(fs, nullptr) == 1);
    CHECK(g_fcloseCount == 0 && g_freeCount == 1);

    // Custom stream dispatch + ignored close return.
    Reset();
    RwStream* cs = RwStreamOpen(rwSTREAMCUSTOM, rwSTREAMREAD,
                                &custom);
    CHECK(cs != nullptr);
    CHECK(RwStreamRead(cs, buf, 4) == 3 && g_customRead == 1);
    CHECK(RwStreamWrite(cs, buf, 4) == cs && g_customWrite == 1);
    CHECK(RwStreamSkip(cs, 4) == cs && g_customSkip == 1);
    g_customRet = 0;
    CHECK(RwStreamWrite(cs, buf, 4) == nullptr);
    CHECK(RwStreamSkip(cs, 4) == nullptr);
    CHECK(g_errCount == 0);
    CHECK(RwStreamClose(cs, nullptr) == 1 && g_customClose == 1);
    // null sfnclose is fine
    RwStreamCustom noClose = {nullptr, &CustomRead, &CustomWrite,
                              &CustomSkip, nullptr};
    cs = RwStreamOpen(rwSTREAMCUSTOM, rwSTREAMREAD, &noClose);
    CHECK(RwStreamClose(cs, nullptr) == 1 && g_customClose == 1);

    // Open failure frees the allocation; alloc failure frees
    // nullptr (recorded).
    Reset();
    g_openFail = true;
    CHECK(RwStreamOpen(rwSTREAMFILENAME, rwSTREAMREAD, "x") ==
          nullptr);
    CHECK(g_allocCount == 1 && g_freeCount == 1 &&
          g_lastFreed != nullptr);
    g_allocFail = true;
    CHECK(RwStreamOpen(rwSTREAMMEMORY, rwSTREAMWRITE, nullptr) ==
          nullptr);
    CHECK(g_freeCount == 2 && g_lastFreed == nullptr);
    CHECK(g_errCount == 0);

    if (failures == 0)
        std::printf("test_rw_stream_free: all checks passed\n");
    return failures ? 1 : 0;
}
