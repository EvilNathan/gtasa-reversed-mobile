// Host tests for RwTkReg (batkreg.cpp). No device, no game
// process. Externals already reversed elsewhere (RwMemory /
// RwDevice / RwTexture TUs) are stubbed weak at the front,
// out-of-line, as recording fakes; _rwerror/RwErrorSet
// (baerr.cpp, not yet reversed) are strong recording stubs.
// libc malloc/free are not stubbed; the engine slots point
// at the recording wrappers below.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "../source/game/Renderer/RwTkReg.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- fake free list + recording state -------------------------
struct FakeFreeList {
    std::vector<void*> used;
};
static FakeFreeList* g_fakeList = nullptr;
static bool g_failCreate = false;
static int32 g_createParams[4] = {0, 0, 0, 0};
static int g_destroyCalls = 0;
static int g_engineInstances = 0;
static std::vector<void*> g_engineMallocs;
static std::vector<void*> g_engineFrees;
static std::vector<void*> g_nonFlAllocs;
static int g_freeWrapperNullList = 0;

// ---- weak stubs: already reversed elsewhere -------------------
__attribute__((weak)) void* RwEngineInstance = nullptr;

__attribute__((weak)) RwFreeList*
RwFreeListCreateAndPreallocateSpace(int32 entrySize,
                                    int32 entriesPerBlock,
                                    int32 alignment,
                                    int32 numBlocksToPreallocate,
                                    RwFreeList*) {
    g_createParams[0] = entrySize;
    g_createParams[1] = entriesPerBlock;
    g_createParams[2] = alignment;
    g_createParams[3] = numBlocksToPreallocate;
    if (g_failCreate)
        return nullptr;
    g_fakeList = new FakeFreeList;
    return reinterpret_cast<RwFreeList*>(g_fakeList);
}
__attribute__((weak)) RwBool RwFreeListDestroy(RwFreeList* freeList) {
    ++g_destroyCalls;
    CHECK(reinterpret_cast<FakeFreeList*>(freeList) == g_fakeList);
    CHECK(g_fakeList->used.empty());
    delete g_fakeList;
    g_fakeList = nullptr;
    return 1;
}
__attribute__((weak)) void* _rwFreeListAllocReal(RwFreeList* freeList) {
    void* entry = std::malloc(0x70);
    std::memset(entry, 0xAB, 0x70);
    reinterpret_cast<FakeFreeList*>(freeList)->used.push_back(entry);
    return entry;
}
__attribute__((weak)) RwFreeList* RwFreeListForAllUsed(
    RwFreeList* freeList, void (*fpCallBack)(void*, void*),
    void* pData) {
    std::vector<void*> used =
        reinterpret_cast<FakeFreeList*>(freeList)->used;
    for (void* entry : used)
        fpCallBack(entry, pData);
    return freeList;
}
__attribute__((weak)) int32 _rwGetNumEngineInstances() {
    return g_engineInstances;
}

// ---- strong stubs: baerr.cpp not yet reversed -----------------
static int32 g_lastErrorCodeArg = 0;
static RwError g_lastError = {-1, -1};
static int g_errorSetCalls = 0;
int32 _rwerror(int32 code, ...) {
    g_lastErrorCodeArg = code;
    return code ^ 0x5A5A;
}
void RwErrorSet(RwError* error) {
    g_lastError = *error;
    ++g_errorSetCalls;
}

// ---- fake RwGlobals engine slots ------------------------------
alignas(16) static char g_globals[0x288];
static void* EngineMalloc(std::size_t size) {
    void* p = std::malloc(size);
    g_engineMallocs.push_back(p);
    return p;
}
static void EngineFree(void* p) {
    g_engineFrees.push_back(p);
    std::free(p);
}
static void* MallocWrapper(RwFreeList*) {
    void* entry = std::malloc(0x70);
    std::memset(entry, 0xCD, 0x70);
    g_nonFlAllocs.push_back(entry);
    return entry;
}
static RwFreeList* FreeWrapper(RwFreeList* freeList, void* entry) {
    if (!freeList)
        ++g_freeWrapperNullList;
    if (g_fakeList) {
        auto& used = g_fakeList->used;
        for (auto it = used.begin(); it != used.end(); ++it) {
            if (*it == entry) {
                used.erase(it);
                break;
            }
        }
    }
    std::free(entry);
    return freeList;
}
static void InstallEngine(bool freeLists) {
    RwEngineInstance = g_globals;
    std::memset(g_globals, 0, sizeof(g_globals));
    *reinterpret_cast<void**>(g_globals + 0x248) =
        reinterpret_cast<void*>(&EngineMalloc);
    *reinterpret_cast<void**>(g_globals + 0x250) =
        reinterpret_cast<void*>(&EngineFree);
    *reinterpret_cast<void**>(g_globals + 0x268) =
        freeLists ? reinterpret_cast<void*>(&_rwFreeListAllocReal)
                  : reinterpret_cast<void*>(&MallocWrapper);
    *reinterpret_cast<void**>(g_globals + 0x270) =
        reinterpret_cast<void*>(&FreeWrapper);
}

// ---- recording plugin callbacks -------------------------------
struct Call {
    char kind; // c/d/y (copy)
    int32 offset;
    int32 size;
};
static std::vector<Call> g_calls;
static bool g_failCtorAtOffset = false;
static int32 g_failOffset = -1;
static void* Ctor(void* object, int32 offset, int32 size) {
    g_calls.push_back({'c', offset, size});
    if (g_failCtorAtOffset && offset == g_failOffset)
        return nullptr;
    return object;
}
static void* Dtor(void* object, int32 offset, int32 size) {
    g_calls.push_back({'d', offset, size});
    return object;
}
static void* Copy(void* dst, const void*, int32 offset, int32 size) {
    g_calls.push_back({'y', offset, size});
    return dst;
}

int main() {
    InstallEngine(true);

    // Never opened: Close is a no-op 1, AddPlugin -1 silently.
    RwPluginRegistry regA = {100, 100, 0, 0, nullptr, nullptr};
    CHECK(_rwPluginRegistryClose() == 1);
    CHECK(_rwPluginRegistryAddPlugin(&regA, 8, 1, Ctor, Dtor, Copy) ==
          -1);
    CHECK(g_errorSetCalls == 0);

    RwPluginRegistrySetFreeListCreateParams(32, 2);
    CHECK(_rwPluginRegistryOpen() == 1);
    CHECK(g_createParams[0] == 0x70 && g_createParams[1] == 32 &&
          g_createParams[2] == 8 && g_createParams[3] == 2);

    // Add two plugins; second uses the default callbacks.
    CHECK(_rwPluginRegistryAddPlugin(&regA, 10, 1, Ctor, Dtor, Copy) ==
          100);
    CHECK(regA.sizeOfStruct == 116); // 100 + align8(10)
    RwPluginRegEntry* e1 = regA.firstRegEntry;
    CHECK(e1 && e1 == regA.lastRegEntry);
    CHECK(e1->offset == 100 && e1->size == 10 && e1->pluginID == 1);
    CHECK(e1->readCB == nullptr && e1->writeCB == nullptr &&
          e1->getSizeCB == nullptr && e1->alwaysCB == nullptr &&
          e1->rightsCB == nullptr && e1->errStrCB == nullptr);
    CHECK(e1->constructCB == Ctor && e1->destructCB == Dtor &&
          e1->copyCB == Copy);
    CHECK(e1->nextRegEntry == nullptr && e1->prevRegEntry == nullptr);
    CHECK(e1->parentRegistry == &regA);
    CHECK(_rwPluginRegistryAddPlugin(&regA, 8, 2, nullptr, nullptr,
                                     nullptr) == 116);
    CHECK(regA.sizeOfStruct == 124);
    RwPluginRegEntry* e2 = regA.lastRegEntry;
    CHECK(e2 != e1 && e1->nextRegEntry == e2 &&
          e2->prevRegEntry == e1 && e2->nextRegEntry == nullptr);
    CHECK(e2->constructCB != nullptr && e2->constructCB != Ctor);

    CHECK(_rwPluginRegistryGetPluginOffset(&regA, 1) == 100);
    CHECK(_rwPluginRegistryGetPluginOffset(&regA, 2) == 116);
    CHECK(_rwPluginRegistryGetPluginOffset(&regA, 99) == -1);

    // Duplicate pluginID: error set, EXISTING offset returned.
    CHECK(_rwPluginRegistryAddPlugin(&regA, 4, 1, Ctor, Dtor, Copy) ==
          100);
    CHECK(g_errorSetCalls == 1);
    CHECK(g_lastErrorCodeArg == static_cast<int32>(0x80000017));
    CHECK(g_lastError.pluginID == 0);
    CHECK(g_lastError.errorCode ==
          (static_cast<int32>(0x80000017) ^ 0x5A5A));
    CHECK(regA.sizeOfStruct == 124);

    // Init / Copy walk first->last, DeInit last->first.
    char object[256] = {};
    g_calls.clear();
    CHECK(_rwPluginRegistryInitObject(&regA, object) == &regA);
    CHECK(g_calls.size() == 1 && g_calls[0].kind == 'c' &&
          g_calls[0].offset == 100 && g_calls[0].size == 10);
    g_calls.clear();
    char dst[256] = {};
    CHECK(_rwPluginRegistryCopyObject(&regA, dst, object) == &regA);
    CHECK(g_calls.size() == 1 && g_calls[0].kind == 'y');
    g_calls.clear();
    CHECK(_rwPluginRegistryDeInitObject(&regA, object) == &regA);
    CHECK(g_calls.size() == 1 && g_calls[0].kind == 'd' &&
          g_calls[0].offset == 100);

    // Empty registry: all three return the registry.
    RwPluginRegistry regEmpty = {16, 16, 0, 0, nullptr, nullptr};
    CHECK(_rwPluginRegistryInitObject(&regEmpty, object) == &regEmpty);
    CHECK(_rwPluginRegistryDeInitObject(&regEmpty, object) ==
          &regEmpty);
    CHECK(_rwPluginRegistryCopyObject(&regEmpty, dst, object) ==
          &regEmpty);
    CHECK(_rwPluginRegistryGetPluginOffset(&regEmpty, 1) == -1);

    // Failing constructor unwinds previous entries only.
    RwPluginRegistry regB = {0, 0, 0, 0, nullptr, nullptr};
    CHECK(_rwPluginRegistryAddPlugin(&regB, 8, 10, Ctor, Dtor, Copy) ==
          0);
    CHECK(_rwPluginRegistryAddPlugin(&regB, 8, 11, Ctor, Dtor, Copy) ==
          8);
    CHECK(_rwPluginRegistryAddPlugin(&regB, 8, 12, Ctor, Dtor, Copy) ==
          16);
    g_calls.clear();
    g_failCtorAtOffset = true;
    g_failOffset = 8;
    CHECK(_rwPluginRegistryInitObject(&regB, object) == nullptr);
    g_failCtorAtOffset = false;
    CHECK(g_calls.size() == 3);
    CHECK(g_calls[0].kind == 'c' && g_calls[0].offset == 0);
    CHECK(g_calls[1].kind == 'c' && g_calls[1].offset == 8);
    CHECK(g_calls[2].kind == 'd' && g_calls[2].offset == 0);

    // SetStaticPluginsSize quirks.
    RwPluginRegistry regC = {50, 50, 0, 0, nullptr, nullptr};
    CHECK(_rwPluginRegistrySetStaticPluginsSize(&regC, 30) == 1);
    CHECK(regC.maxSizeOfStruct == 80 && regC.staticAlloc == 1);
    // max (80) > size (10): lowered to sizeOfStruct + size.
    CHECK(_rwPluginRegistrySetStaticPluginsSize(&regC, 10) == 1);
    CHECK(regC.maxSizeOfStruct == 60);
    // max (60) <= size (64) and >= 1: left alone.
    CHECK(_rwPluginRegistrySetStaticPluginsSize(&regC, 64) == 1);
    CHECK(regC.maxSizeOfStruct == 60);
    // Exceeding maxSizeOfStruct: -1, no error set.
    int errorsBefore = g_errorSetCalls;
    CHECK(_rwPluginRegistryAddPlugin(&regC, 16, 20, Ctor, Dtor, Copy) ==
          -1); // 50 + 16 = 66 > 60
    CHECK(g_errorSetCalls == errorsBefore);
    CHECK(_rwPluginRegistryAddPlugin(&regC, 8, 20, Ctor, Dtor, Copy) ==
          50);
    // sizeOfStruct moved: static sizing now refused.
    CHECK(_rwPluginRegistrySetStaticPluginsSize(&regC, 8) == 0);

    // Engine instances open: error + -1.
    g_engineInstances = 1;
    CHECK(_rwPluginRegistryAddPlugin(&regA, 8, 3, Ctor, Dtor, Copy) ==
          -1);
    CHECK(g_errorSetCalls == errorsBefore + 1);
    g_engineInstances = 0;

    // Close (FL mode): registries reset, list destroyed.
    CHECK(_rwPluginRegistryClose() == 1);
    CHECK(g_destroyCalls == 1);
    CHECK(regA.sizeOfStruct == 100 && regA.firstRegEntry == nullptr &&
          regA.lastRegEntry == nullptr);
    CHECK(regB.sizeOfStruct == 0 && regB.firstRegEntry == nullptr);
    CHECK(regC.sizeOfStruct == 50 && regC.firstRegEntry == nullptr);
    CHECK(_rwPluginRegistryClose() == 1); // second close: no-op
    CHECK(g_destroyCalls == 1);
    CHECK(_rwPluginRegistryAddPlugin(&regA, 8, 1, Ctor, Dtor, Copy) ==
          -1);

    // Open failure: 0, still closed.
    g_failCreate = true;
    CHECK(_rwPluginRegistryOpen() == 0);
    g_failCreate = false;
    CHECK(_rwPluginRegistryClose() == 1);

    // Non-FL mode: registries tracked, Close frees chains +
    // the tracking array itself.
    InstallEngine(false);
    RwPluginRegistrySetFreeListCreateParams(64, 1);
    CHECK(_rwPluginRegistryOpen() == 1);
    RwPluginRegistry regD = {24, 24, 0, 0, nullptr, nullptr};
    RwPluginRegistry regE = {32, 32, 0, 0, nullptr, nullptr};
    RwPluginRegistry regF = {10, 10, 12, 0, nullptr, nullptr};
    CHECK(_rwPluginRegistryAddPlugin(&regD, 8, 1, Ctor, Dtor, Copy) ==
          24);
    CHECK(_rwPluginRegistryAddPlugin(&regE, 8, 1, Ctor, Dtor, Copy) ==
          32);
    CHECK(_rwPluginRegistryAddPlugin(&regD, 8, 2, Ctor, Dtor, Copy) ==
          32);
    // Failed add still tracks regF (before the size check).
    CHECK(_rwPluginRegistryAddPlugin(&regF, 100, 1, Ctor, Dtor, Copy) ==
          -1);
    CHECK(g_nonFlAllocs.size() == 3);
    CHECK(g_engineMallocs.size() == 3); // array grown per registry
    g_freeWrapperNullList = 0;
    std::size_t freesBefore = g_engineFrees.size();
    CHECK(_rwPluginRegistryClose() == 1);
    CHECK(g_freeWrapperNullList == 3); // every entry, null list
    CHECK(regD.sizeOfStruct == 24 && regD.firstRegEntry == nullptr &&
          regD.lastRegEntry == nullptr);
    CHECK(regE.sizeOfStruct == 32 && regE.firstRegEntry == nullptr);
    CHECK(regF.sizeOfStruct == 10 && regF.firstRegEntry == nullptr);
    // Tracking array freed through the engine free slot.
    CHECK(g_engineFrees.size() == freesBefore + 1);
    CHECK(g_engineFrees.back() == g_engineMallocs.back());
    CHECK(g_destroyCalls == 2);

    // Reopen after non-FL close works (array was nulled).
    CHECK(_rwPluginRegistryOpen() == 1);
    CHECK(_rwPluginRegistryAddPlugin(&regD, 8, 1, Ctor, Dtor, Copy) ==
          24);
    CHECK(_rwPluginRegistryClose() == 1);
    CHECK(regD.firstRegEntry == nullptr);

    if (failures == 0)
        std::printf("test_rw_tk_reg: all checks passed\n");
    return failures ? 1 : 0;
}
