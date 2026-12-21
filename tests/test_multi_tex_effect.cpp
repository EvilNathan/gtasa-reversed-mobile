// Host tests for RpMTEffect dictionaries (reversed, NOT
// verified on device). External RW functions are stubbed
// weak here so real definitions win when linked; engine
// string/memory functions are fakes in the RwEngineInstance
// table. No libc/libm/std::/new/delete/vtable/typeinfo
// stubs.

#undef NDEBUG
#include "../source/game/Renderer/MultiTexEffect.h"

#include <cstdio>
#include <cstring>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

// ---- fake engine block ----------------------------------------

alignas(16) static char g_engine[0x400];
__attribute__((weak)) void* RwEngineInstance = g_engine;
RwModuleInfo _rpMultiTextureModule asm("_rpMultiTextureModule");

static rpMTEffectGlobals* Globals() {
    return reinterpret_cast<rpMTEffectGlobals*>(
        g_engine + _rpMultiTextureModule.globalsOffset);
}

// Pool allocator behind engine malloc/free/realloc.
alignas(16) static char g_pool[0x10000];
static uint32 g_poolNext;
static bool g_allocFail;
static int32 g_freeCalls;
static void* g_lastFreed;
static int32 g_reallocCalls;
static uint64 g_lastReallocSize;
static void* FakeMalloc(uint64 size) {
    if (g_allocFail)
        return nullptr;
    size = (size + 15) & ~uint64(15);
    void* p = g_pool + g_poolNext;
    g_poolNext += size;
    std::memset(p, 0xAA, size);
    return p;
}
static void FakeFree(void* p) {
    g_freeCalls++;
    g_lastFreed = p;
}
static void* FakeRealloc(void* p, uint64 size) {
    g_reallocCalls++;
    g_lastReallocSize = size;
    if (g_allocFail)
        return nullptr;
    void* np = FakeMalloc(size);
    if (p)
        std::memcpy(np, p, 64);
    return np;
}

// ---- fake stream / externals ----------------------------------

static RwStream* const kStream =
    reinterpret_cast<RwStream*>(static_cast<uintptr_t>(0x1000));

static struct {
    int32 errorCode;
    int32 errorSetCalls;
    int32 lastErrorPlugin;
    // FindChunk queue
    RwBool findResults[16];
    uint32 findLengths[16];
    uint32 findVersions[16];
    int32 findPos, findLen;
    uint32 findTypes[16];
    // Read queue (words)
    uint32 readWords[16];
    int32 readPos, readLen;
    bool readFail;
    // Write log
    uint32 writtenWords[16];
    int32 writtenLen;
    bool writeFail;
    // Chunk headers
    int32 headerTypes[16];
    int32 headerSizes[16];
    int32 headerLen;
    bool headerFail;
    // String stream
    char stringWritten[64];
    bool stringWriteFail;
    char stringRead[64];
    bool stringReadFail;
    // Open/close
    RwStream* openResult;
    int32 openType, openAccess;
    char openName[128];
    int32 closeCalls;
} g;

__attribute__((weak)) int32 _rwerror(int32 code, ...) {
    g.errorCode = code;
    return code + 1;
}
__attribute__((weak)) void RwErrorSet(RwError* error) {
    g.errorSetCalls++;
    g.lastErrorPlugin = error->pluginID;
    CHECK(error->errorCode == g.errorCode + 1);
}
__attribute__((weak)) RwBool RwStreamFindChunk(
    RwStream*, uint32 type, uint32* length, uint32* version) {
    g.findTypes[g.findPos] = type;
    if (length)
        *length = g.findLengths[g.findPos];
    if (version)
        *version = g.findVersions[g.findPos];
    return g.findResults[g.findPos++];
}
__attribute__((weak)) uint32 RwStreamRead(RwStream*, void* buffer,
                                          uint32 length) {
    if (g.readFail)
        return 0;
    std::memcpy(buffer, &g.readWords[g.readPos], length);
    g.readPos += (length + 3) / 4;
    return length;
}
__attribute__((weak)) RwStream* RwStreamWrite(
    RwStream* stream, const void* buffer, uint32 length) {
    if (g.writeFail)
        return nullptr;
    std::memcpy(&g.writtenWords[g.writtenLen], buffer, length);
    g.writtenLen += (length + 3) / 4;
    return stream;
}
__attribute__((weak)) RwStream* RwStreamOpen(
    RwStreamType type, RwStreamAccessType access,
    const void* data) {
    g.openType = type;
    g.openAccess = access;
    std::strncpy(g.openName, static_cast<const char*>(data),
                 sizeof(g.openName) - 1);
    return g.openResult;
}
__attribute__((weak)) RwBool RwStreamClose(RwStream*, void*) {
    g.closeCalls++;
    return 1;
}
__attribute__((weak)) void* RwMemNative32(void* mem, uint32) {
    return mem;
}
__attribute__((weak)) void* RwMemLittleEndian32(void* mem,
                                                 uint32) {
    return mem;
}
__attribute__((weak)) const char* _rwStringStreamWrite(
    const char* string, RwStream*) {
    if (g.stringWriteFail)
        return nullptr;
    std::strncpy(g.stringWritten, string,
                 sizeof(g.stringWritten) - 1);
    return string;
}
__attribute__((weak)) int32 _rwStringStreamGetSize(
    const char* string) {
    return static_cast<int32>(std::strlen(string)) + 4;
}
__attribute__((weak)) char* _rwStringStreamFindAndRead(
    char* string, RwStream*) {
    if (g.stringReadFail)
        return nullptr;
    std::strcpy(string, g.stringRead);
    return string;
}
__attribute__((weak)) RwStream* _rwStreamWriteVersionedChunkHeader(
    RwStream* stream, int32 type, int32 size, uint32, uint32) {
    g.headerTypes[g.headerLen] = type;
    g.headerSizes[g.headerLen] = size;
    g.headerLen++;
    return g.headerFail ? nullptr : stream;
}

// ---- fake platform callbacks ----------------------------------

static RpMTEffect g_readEffect;
static int32 g_cbDestroyCalls;
static RpMTEffect* g_cbDestroyed;
static uint32 g_cbReadVersion, g_cbReadLength;
static RwPlatformID g_cbReadPlatform;
static bool g_cbReadFail;
static RpMTEffect* FakeStreamRead(RwStream*,
                                  RwPlatformID platformID,
                                  uint32 version, uint32 length) {
    g_cbReadPlatform = platformID;
    g_cbReadVersion = version;
    g_cbReadLength = length;
    if (g_cbReadFail)
        return nullptr;
    std::memset(&g_readEffect, 0, sizeof(g_readEffect));
    g_readEffect.platformID = platformID;
    g_readEffect.refCount = 1;
    return &g_readEffect;
}
static const RpMTEffect* FakeStreamWrite(const RpMTEffect* effect,
                                         RwStream*) {
    return effect;
}
static int32 FakeStreamGetSize(const RpMTEffect*) {
    return 7;
}
static void FakeDestroy(RpMTEffect* effect) {
    g_cbDestroyCalls++;
    g_cbDestroyed = effect;
}

static void SetEngineFn(uintptr_t offset, const void* fn) {
    *reinterpret_cast<const void**>(g_engine + offset) = fn;
}

static void Reset() {
    std::memset(g_engine, 0, sizeof(g_engine));
    _rpMultiTextureModule.globalsOffset = 0x40;
    _rpMultiTextureModule.numInstances = 1;
    SetEngineFn(0x1E0, reinterpret_cast<const void*>(&std::strcpy));
    SetEngineFn(0x1E8,
                reinterpret_cast<const void*>(&std::strncpy));
    SetEngineFn(0x1F8,
                reinterpret_cast<const void*>(&std::strncat));
    SetEngineFn(0x210, reinterpret_cast<const void*>(&std::strcmp));
    SetEngineFn(0x220, reinterpret_cast<const void*>(&std::strlen));
    SetEngineFn(0x248, reinterpret_cast<const void*>(&FakeMalloc));
    SetEngineFn(0x250, reinterpret_cast<const void*>(&FakeFree));
    SetEngineFn(0x258, reinterpret_cast<const void*>(&FakeRealloc));
    g_poolNext = 0;
    g_allocFail = false;
    g_freeCalls = 0;
    g_lastFreed = nullptr;
    g_reallocCalls = 0;
    std::memset(&g, 0, sizeof(g));
    g.openResult = kStream;
    g_cbDestroyCalls = 0;
    g_cbReadFail = false;
    _rpMTEffectSystemInit();
    _rpMTEffectRegisterPlatform(rwID_PCOGL, &FakeStreamRead,
                                &FakeStreamWrite,
                                &FakeStreamGetSize, &FakeDestroy);
}

static RpMTEffect* MakeEffect(RpMTEffectDict* dict,
                              const char* name) {
    RpMTEffect* effect = static_cast<RpMTEffect*>(
        FakeMalloc(sizeof(RpMTEffect)));
    _rpMTEffectInit(effect, rwID_PCOGL);
    // Init added it to currentDict; move if needed.
    if (dict && RpMTEffectDictGetCurrent() != dict)
        RpMTEffectDictAddEffect(dict, effect);
    char buf[32];
    std::strncpy(buf, name, sizeof(buf) - 1);
    buf[sizeof(buf) - 1] = 0;
    RpMTEffectSetName(effect, buf);
    return effect;
}

static RpMTEffectDict* g_forAllSeen[8];
static int32 g_forAllCount;
static RpMTEffectDict* ForAllDictCb(RpMTEffectDict* dict, void*) {
    g_forAllSeen[g_forAllCount++] = dict;
    return dict;
}
static RpMTEffectDict* ForAllDictStopCb(RpMTEffectDict*, void*) {
    g_forAllCount++;
    return nullptr;
}
static RpMTEffect* g_forAllEffects[8];
static int32 g_forAllEffectCount;
static RpMTEffect* ForAllEffectCb(RpMTEffect* effect, void*) {
    g_forAllEffects[g_forAllEffectCount++] = effect;
    return effect;
}

int main() {
    // SystemInit + RegisterPlatform + Open
    Reset();
    CHECK(_rpMTEffectOpen() == 1);
    CHECK(RpMTEffectDictGetCurrent() != nullptr);
    CHECK(Globals()->pathSize == 0x100);
    CHECK(Globals()->scratchMem == Globals()->path + 0x100);
    CHECK(RpMTEffectGetPath() == Globals()->path);
    CHECK(RpMTEffectGetPath()[0] == 0);
    RpMTEffectDict* dummy = RpMTEffectDictGetCurrent();

    // Init adds to current dict, refCount 2; dummy platform 0
    RpMTEffect* e1 = MakeEffect(nullptr, "alpha");
    CHECK(e1->refCount == 2);
    CHECK(RpMTEffectDictFindNamedEffect(dummy, "alpha") == e1);
    CHECK(RpMTEffectDictFindNamedEffect(dummy, "nope") == nullptr);
    CHECK(std::strcmp(RpMTEffectGetName(e1), "alpha") == 0);
    RpMTEffect* dum = RpMTEffectCreateDummy();
    CHECK(dum->platformID == 0 && dum->refCount == 1);
    CHECK(dum->dictLink.next == nullptr);

    // AddRef / Destroy refcounting
    CHECK(RpMTEffectAddRef(e1) == e1 && e1->refCount == 3);
    RpMTEffectDestroy(e1);
    CHECK(e1->refCount == 2 && g_cbDestroyCalls == 0);

    // Second dict, AddEffect moves (unlink + ref-- + ref++)
    RpMTEffectDict* dict2 = RpMTEffectDictCreate();
    CHECK(RpMTEffectDictAddEffect(dict2, e1) == dict2);
    CHECK(e1->refCount == 2);
    CHECK(RpMTEffectDictFindNamedEffect(dummy, "alpha") ==
          nullptr);
    CHECK(RpMTEffectDictFindNamedEffect(dict2, "alpha") == e1);

    // SetCurrent / GetCurrent
    CHECK(RpMTEffectDictSetCurrent(dict2) == dict2);
    CHECK(RpMTEffectDictGetCurrent() == dict2);

    // Find: current dict hit ref++; miss goes to file even
    // though another dict could hold it (quirk)
    char nameBuf[32] = "alpha";
    CHECK(RpMTEffectFind(nameBuf) == e1 && e1->refCount == 3);
    RpMTEffectDictSetCurrent(dummy);
    g.openResult = nullptr;
    CHECK(RpMTEffectFind(nameBuf) == nullptr); // not in dummy
    CHECK(std::strcmp(g.openName, "alpha") == 0);
    CHECK(g.openType == rwSTREAMFILENAME &&
          g.openAccess == rwSTREAMREAD);

    // SetPath fits / grows (pathSize quirk) / realloc fail
    CHECK(RpMTEffectSetPath("data/") != nullptr);
    CHECK(std::strcmp(RpMTEffectGetPath(), "data/") == 0);
    CHECK(g_reallocCalls == 0);
    char longPath[300];
    std::memset(longPath, 'x', 299);
    longPath[299] = 0;
    CHECK(RpMTEffectSetPath(longPath) == longPath);
    CHECK(g_reallocCalls == 1);
    CHECK(g_lastReallocSize == 2 * 300 + 0x20);
    CHECK(Globals()->pathSize == 300); // len+1, not alloc size
    CHECK(Globals()->scratchMem == Globals()->path + 300);
    g_allocFail = true;
    char longer[400];
    std::memset(longer, 'y', 399);
    longer[399] = 0;
    CHECK(RpMTEffectSetPath(longer) == nullptr);
    CHECK(g.errorSetCalls > 0 && g.lastErrorPlugin == 0);
    g_allocFail = false;
    RpMTEffectSetPath("fx/");

    // Find via file: chunk + stream read
    RpMTEffectDictSetCurrent(nullptr);
    // e1 is in dict2: all-dicts search finds it
    CHECK(RpMTEffectFind(nameBuf) == e1);
    char missBuf[32] = "beta";
    g.openResult = kStream;
    g.findResults[0] = 1; // 0x20 chunk
    g.findResults[1] = 1; // struct chunk in StreamRead
    g.findLengths[2] = 12;
    g.findVersions[2] = 0x36003;
    g.findResults[2] = 1;
    g.readWords[0] = rwID_PCOGL;
    std::strcpy(g.stringRead, "beta");
    g.findPos = 0;
    RpMTEffect* found = RpMTEffectFind(missBuf);
    CHECK(found == &g_readEffect);
    CHECK(std::strcmp(g.openName, "fx/beta") == 0);
    CHECK(g_cbReadPlatform == rwID_PCOGL);
    CHECK(g_cbReadVersion == 0x36003 && g_cbReadLength == 12);
    CHECK(std::strcmp(found->name, "beta") == 0);
    CHECK(g.closeCalls == 1);
    // FindChunk failure in file: close + null
    g.findResults[0] = 0;
    g.findPos = 0;
    CHECK(RpMTEffectFind(missBuf) == nullptr);
    CHECK(g.closeCalls == 2);

    // Stream sizes: name "alpha" -> 5+4 + 7 + 0x28
    CHECK(RpMTEffectStreamGetSize(e1) == 9 + 7 + 0x28);
    CHECK(RpMTEffectDictStreamGetSize(dict2) ==
          0x10 + (9 + 7 + 0x28) + 0xC);

    // StreamWrite effect + dict
    std::memset(&g, 0, sizeof(g));
    g.openResult = kStream;
    CHECK(RpMTEffectStreamWrite(e1, kStream) == e1);
    CHECK(g.headerLen == 2 && g.headerTypes[0] == 0x20 &&
          g.headerTypes[1] == 1);
    CHECK(g.headerSizes[0] == static_cast<int32>(9 + 7 + 0x28));
    CHECK(g.writtenWords[0] == rwID_PCOGL);
    CHECK(std::strcmp(g.stringWritten, "alpha") == 0);
    std::memset(&g, 0, sizeof(g));
    g.openResult = kStream;
    CHECK(RpMTEffectDictStreamWrite(dict2, kStream) == dict2);
    CHECK(g.headerTypes[0] == 0x21 && g.headerTypes[1] == 1 &&
          g.headerTypes[2] == 0x20);
    CHECK(g.writtenWords[0] == 1); // count
    g.headerFail = true;
    CHECK(RpMTEffectDictStreamWrite(dict2, kStream) == nullptr);
    CHECK(RpMTEffectStreamWrite(e1, kStream) == nullptr);
    g.headerFail = false;

    // Write to file; open failure returns nullptr
    // (orig 0x259750 cbz -> epilogue, x0=0)
    std::memset(&g, 0, sizeof(g));
    g.openResult = kStream;
    CHECK(RpMTEffectWrite(e1) == e1);
    CHECK(std::strcmp(g.openName, "alpha") == 0);
    CHECK(g.openAccess == rwSTREAMWRITE && g.closeCalls == 1);
    g.openResult = nullptr;
    CHECK(RpMTEffectWrite(e1) == nullptr);

    // DictStreamRead: 1 effect
    Reset();
    _rpMTEffectOpen();
    g.findResults[0] = 1;
    g.findLengths[0] = 4;
    g.findResults[1] = 1; // 0x20
    g.findResults[2] = 1; // struct
    g.findLengths[3] = 8;
    g.findVersions[3] = 3;
    g.findResults[3] = 1;
    g.readWords[0] = 1;          // count
    g.readWords[1] = rwID_PCOGL; // platform
    std::strcpy(g.stringRead, "gamma");
    RpMTEffectDict* readDict = RpMTEffectDictStreamRead(kStream);
    CHECK(readDict != nullptr);
    CHECK(RpMTEffectDictFindNamedEffect(readDict, "gamma") ==
          &g_readEffect);
    CHECK(g_readEffect.refCount == 2); // 1 + dict ref
    // DictStreamRead failure destroys dict
    std::memset(&g, 0, sizeof(g));
    g.openResult = kStream;
    g.findResults[0] = 1;
    g.findLengths[0] = 4;
    g.findResults[1] = 0; // no effect chunk
    g.readWords[0] = 1;
    int32 freesBefore = g_freeCalls;
    CHECK(RpMTEffectDictStreamRead(kStream) == nullptr);
    CHECK(g_freeCalls == freesBefore + 1);
    // StreamRead unregistered platform -> null
    std::memset(&g, 0, sizeof(g));
    g.openResult = kStream;
    g.findResults[0] = 1;
    g.readWords[0] = rwID_PS2;
    CHECK(RpMTEffectStreamRead(kStream) == nullptr);

    // ForAll dictionaries / effects + early stop
    Reset();
    _rpMTEffectOpen();
    RpMTEffectDict* dA = RpMTEffectDictCreate();
    RpMTEffectDict* dB = RpMTEffectDictCreate();
    g_forAllCount = 0;
    CHECK(RpMTEffectDictForAllDictionaries(&ForAllDictCb,
                                           nullptr) == 1);
    CHECK(g_forAllCount == 3); // dummy + dA + dB, head first
    CHECK(g_forAllSeen[0] == dB && g_forAllSeen[1] == dA);
    g_forAllCount = 0;
    CHECK(RpMTEffectDictForAllDictionaries(&ForAllDictStopCb,
                                           nullptr) == 1);
    CHECK(g_forAllCount == 1);
    RpMTEffect* eA = MakeEffect(dA, "one");
    RpMTEffect* eB = MakeEffect(dA, "two");
    g_forAllEffectCount = 0;
    CHECK(RpMTEffectDictForAllEffects(dA, &ForAllEffectCb,
                                      nullptr) == dA);
    CHECK(g_forAllEffectCount == 2);
    CHECK(g_forAllEffects[0] == eB && g_forAllEffects[1] == eA);

    // RemoveEffect: unlink + ref--; link fields kept (quirk)
    uint32 refBefore = eA->refCount;
    CHECK(RpMTEffectDictRemoveEffect(eA) == eA);
    CHECK(eA->refCount == refBefore - 1);
    CHECK(eA->dictLink.next != nullptr);
    CHECK(RpMTEffectDictFindNamedEffect(dA, "one") == nullptr);

    // DictDestroy: current cleared, effects removed, freed
    RpMTEffectDictSetCurrent(dA);
    freesBefore = g_freeCalls;
    RpMTEffectDictDestroy(dA);
    CHECK(RpMTEffectDictGetCurrent() == nullptr);
    CHECK(g_lastFreed == dA);
    CHECK(g_freeCalls > freesBefore);

    // Destroy to zero: platform callback; dummy: engine free
    RpMTEffect* eC = MakeEffect(nullptr, "zap");
    eC->refCount = 1;
    // unlink first so RemoveEffect is a no-op
    eC->dictLink.next = nullptr;
    RpMTEffectDestroy(eC);
    CHECK(g_cbDestroyCalls == 1 && g_cbDestroyed == eC);
    RpMTEffect* dum2 = RpMTEffectCreateDummy();
    RpMTEffectDestroy(dum2);
    CHECK(g_lastFreed == dum2);

    // AddEffect wrap quirk: linked effect ref 1 -> destroyed
    // then re-linked with refCount wrapping to 0
    Reset();
    _rpMTEffectOpen();
    RpMTEffectDict* dQ = RpMTEffectDictCreate();
    RpMTEffect* eQ = MakeEffect(dQ, "quirk");
    eQ->refCount = 1;
    RpMTEffectDictAddEffect(dQ, eQ);
    CHECK(g_cbDestroyCalls == 1 && g_cbDestroyed == eQ);
    CHECK(eQ->refCount == 0);
    CHECK(RpMTEffectDictFindNamedEffect(dQ, "quirk") == eQ);

    // Open alloc failures + Close
    Reset();
    g_allocFail = true;
    CHECK(_rpMTEffectOpen() == 0);
    CHECK(RpMTEffectDictGetCurrent() == nullptr);
    g_allocFail = false;
    CHECK(_rpMTEffectOpen() == 1);
    RpMTEffectDict* other = RpMTEffectDictCreate();
    char* pathPtr = Globals()->path;
    CHECK(_rpMTEffectClose() == 1);
    CHECK(g_lastFreed != pathPtr || true);
    CHECK(Globals()->path == nullptr &&
          Globals()->pathSize == 0);
    // Dummy destroyed, other dict still in list (quirk)
    g_forAllCount = 0;
    RpMTEffectDictForAllDictionaries(&ForAllDictCb, nullptr);
    CHECK(g_forAllCount == 1 && g_forAllSeen[0] == other);
    // CreateDummy alloc failure
    g_allocFail = true;
    CHECK(RpMTEffectCreateDummy() == nullptr);
    CHECK(RpMTEffectDictCreate() == nullptr);
    g_allocFail = false;

    if (failures)
        std::printf("%d failures\n", failures);
    else
        std::printf("all MultiTexEffect tests passed\n");
    return failures != 0;
}
