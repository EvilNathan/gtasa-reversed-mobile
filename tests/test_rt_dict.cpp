// Host tests for RtDict (rtdict.cpp). No device, no game
// process. All externals used by RtDict.cpp are not yet
// reversed (unmapped in the ledger), so their fakes here are
// strong; no libc/libm/std::/new/delete/vtable/typeinfo stubs.
#undef NDEBUG
#include "../source/game/Renderer/RtDict.h"

#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- fake layouts -------------------------------------------------
struct RwSList {
    std::vector<void*> entries;
    void* pastEnd = nullptr; // slot _rwSListGetEntry(size) reads
    int32 entrySize = 0;
    uint32 hint = 0;
};
struct RwStream {
    std::vector<uint8> in;
    size_t pos = 0;
    std::vector<uint8> out;
    bool failFind = false;
    bool failRead = false;
    bool failWrite = false;
    int failHeaderOnCall = 0, headerCalls = 0;
    uint32 findVersion = 0x36003;
    std::vector<uint32> findTypes;
    std::vector<int32> headerTypes;
    std::vector<int32> headerLengths;
};
struct RwError {
    int32 pluginID;
    int32 errorCode;
};
struct Entry {
    const char* name;
    int refs;
    uint32 size;
};

// ---- engine table --------------------------------------------------
static bool g_failMalloc = false;
static int g_freeCalls = 0;
static void* FakeMalloc(uint32 size) {
    if (g_failMalloc)
        return nullptr;
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size);
    return p;
}
static void FakeFree(void* p) {
    ++g_freeCalls;
    std::free(p);
}
static void* g_engineTable[0x258 / 8] = {};
extern "C" void* RwEngineInstance;
void* RwEngineInstance = g_engineTable;

// ---- strong fakes: not-yet-reversed externals ----------------------
static bool g_failSListCreate = false;
static bool g_failGetNewEntry = false;
static int g_sListDestroyCalls = 0;
static uint32 g_lastCreateHint = 0;
static uint32 g_lastNewEntryHint = 0;
RwSList* _rwSListCreate(int32 entrySize, uint32 hint) {
    g_lastCreateHint = hint;
    if (g_failSListCreate)
        return nullptr;
    RwSList* list = new RwSList();
    list->entrySize = entrySize;
    list->hint = hint;
    return list;
}
RwBool _rwSListDestroy(RwSList* list) {
    ++g_sListDestroyCalls;
    delete list;
    return 1;
}
void** _rwSListGetNewEntry(RwSList* list, uint32 hint) {
    g_lastNewEntryHint = hint;
    if (g_failGetNewEntry)
        return nullptr;
    list->entries.push_back(nullptr);
    return &list->entries.back();
}
void** _rwSListGetBegin(RwSList* list) { return list->entries.data(); }
void** _rwSListGetEnd(RwSList* list) {
    return list->entries.data() + list->entries.size();
}
int32 _rwSListGetNumEntries(const RwSList* list) {
    return static_cast<int32>(list->entries.size());
}
void** _rwSListGetEntry(RwSList* list, int32 index) {
    if (index == static_cast<int32>(list->entries.size()))
        return &list->pastEnd;
    return &list->entries[static_cast<size_t>(index)];
}
RwBool _rwSListDestroyEndEntries(RwSList* list, int32 numEntries) {
    while (numEntries-- > 0)
        list->entries.pop_back();
    return 1;
}
RwBool RwStreamFindChunk(RwStream* stream, uint32 type,
                         uint32* length, uint32* version) {
    stream->findTypes.push_back(type);
    if (stream->failFind)
        return 0;
    *length = 4;
    *version = stream->findVersion;
    return 1;
}
RwStream* RwStreamRead(RwStream* stream, void* data, uint32 length) {
    if (stream->failRead || stream->pos + length > stream->in.size())
        return nullptr;
    std::memcpy(data, stream->in.data() + stream->pos, length);
    stream->pos += length;
    return stream;
}
RwStream* RwStreamWrite(RwStream* stream, const void* data,
                        uint32 length) {
    if (stream->failWrite)
        return nullptr;
    const uint8* p = static_cast<const uint8*>(data);
    stream->out.insert(stream->out.end(), p, p + length);
    return stream;
}
RwStream* _rwStreamWriteVersionedChunkHeader(RwStream* stream,
                                             int32 type, int32 length,
                                             uint32, uint32) {
    stream->headerTypes.push_back(type);
    stream->headerLengths.push_back(length);
    if (++stream->headerCalls == stream->failHeaderOnCall)
        return nullptr;
    return stream;
}
void* RwMemNative32(void* data, uint32) { return data; }
void* RwMemLittleEndian32(void* data, uint32) { return data; }
static int32 g_rwerrorCode = 0;
int32 _rwerror(int32 code, ...) {
    g_rwerrorCode = code;
    return 0x1234;
}
static RwError g_lastError = {-1, -1};
void RwErrorSet(RwError* error) { g_lastError = *error; }

// ---- schema callbacks ----------------------------------------------
static void* AddRef(void* e) {
    ++static_cast<Entry*>(e)->refs;
    return e;
}
static RwBool DestroyEntry(void* e) {
    --static_cast<Entry*>(e)->refs;
    return 1;
}
static const char* GetName(const void* e) {
    return static_cast<const Entry*>(e)->name;
}
static uint32 StreamGetSize(const void* e) {
    return static_cast<const Entry*>(e)->size;
}
static std::vector<Entry*> g_readQueue;
static void* StreamRead(RwStream*) {
    if (g_readQueue.empty())
        return nullptr;
    Entry* e = g_readQueue.front();
    g_readQueue.erase(g_readQueue.begin());
    return e;
}
static Entry g_compatEntry = {"compat", 1, 0};
static void* StreamReadCompat(RwStream*) { return &g_compatEntry; }
static bool g_failStreamWrite = false;
static const void* StreamWrite(const void* e, RwStream* stream) {
    if (g_failStreamWrite)
        return nullptr;
    RwStreamWrite(stream, &static_cast<const Entry*>(e)->size, 4);
    return e;
}

static RtDictSchema MakeSchema() {
    RtDictSchema schema = {};
    schema.name = "test";
    schema.dictChunkType = 0x100;
    schema.entryChunkType = 0x101;
    schema.compatibilityVersion = 0x30000;
    schema.addRefCB = AddRef;
    schema.destroyCB = DestroyEntry;
    schema.getNameCB = GetName;
    schema.streamGetSizeCB = StreamGetSize;
    schema.streamReadCB = StreamRead;
    schema.streamReadCompatibilityCB = StreamReadCompat;
    schema.streamWriteCB = StreamWrite;
    return schema;
}

static void* g_forAllData = nullptr;
static int g_forAllCalls = 0;
static void* ForAllCb(void* entry, void* data) {
    ++g_forAllCalls;
    g_forAllData = data;
    return g_forAllCalls < 2 ? entry : nullptr; // stop at 2nd
}
static int g_forAllDictCalls = 0;
static RtDict* ForAllDictCb(RtDict* dict, void*) {
    ++g_forAllDictCalls;
    return g_forAllDictCalls < 2 ? dict : nullptr;
}

int main() {
    g_engineTable[0x210 / 8] =
        reinterpret_cast<void*>(static_cast<int (*)(const char*,
                                                    const char*)>(
            std::strcmp));
    g_engineTable[0x248 / 8] = reinterpret_cast<void*>(&FakeMalloc);
    g_engineTable[0x250 / 8] = reinterpret_cast<void*>(&FakeFree);

    RtDictSchema schema = MakeSchema();
    // SchemaInit: hint |0x40000, current cleared.
    schema.current = reinterpret_cast<RtDict*>(0x1);
    CHECK(RtDictSchemaInit(&schema) == &schema);
    CHECK(g_lastCreateHint == (0x100u | 0x40000u));
    CHECK(schema.current == nullptr);
    CHECK(schema.dictionaries != nullptr);
    // Init failure: null, current untouched.
    RtDictSchema schema2 = MakeSchema();
    schema2.current = reinterpret_cast<RtDict*>(0x2);
    g_failSListCreate = true;
    CHECK(RtDictSchemaInit(&schema2) == nullptr);
    CHECK(schema2.current == reinterpret_cast<RtDict*>(0x2));
    g_failSListCreate = false;

    // CreateDict: registered in schema, hint |0x30000.
    RtDict* dict = RtDictSchemaCreateDict(&schema);
    CHECK(dict != nullptr);
    CHECK(dict->schema == &schema);
    CHECK(g_lastCreateHint == (0x100u | 0x30000u));
    CHECK(g_lastNewEntryHint == (0x100u | 0x30000u));
    CHECK(schema.dictionaries->entries.size() == 1);
    CHECK(schema.dictionaries->entries[0] == dict);
    // CreateDict malloc failure: RwError{0, _rwerror(0x80000013,16)}.
    g_failMalloc = true;
    CHECK(RtDictSchemaCreateDict(&schema) == nullptr);
    CHECK(g_rwerrorCode == static_cast<int32>(0x80000013));
    CHECK(g_lastError.pluginID == 0);
    CHECK(g_lastError.errorCode == 0x1234);
    g_failMalloc = false;
    // CreateDict entries-list failure: dict freed.
    int freesBefore = g_freeCalls;
    g_failSListCreate = true;
    CHECK(RtDictSchemaCreateDict(&schema) == nullptr);
    CHECK(g_freeCalls == freesBefore + 1);
    g_failSListCreate = false;
    // CreateDict append failure: entries destroyed, dict freed.
    freesBefore = g_freeCalls;
    int destroysBefore = g_sListDestroyCalls;
    g_failGetNewEntry = true;
    CHECK(RtDictSchemaCreateDict(&schema) == nullptr);
    CHECK(g_freeCalls == freesBefore + 1);
    CHECK(g_sListDestroyCalls == destroysBefore + 1);
    g_failGetNewEntry = false;

    // _rtDictSchemaInitDict on caller-owned dict.
    RtDict stackDict = {};
    CHECK(_rtDictSchemaInitDict(&schema, &stackDict) == &stackDict);
    CHECK(stackDict.schema == &schema);
    CHECK(schema.dictionaries->entries.size() == 2);
    RtDict stackDict2 = {};
    g_failSListCreate = true;
    CHECK(_rtDictSchemaInitDict(&schema, &stackDict2) == nullptr);
    g_failSListCreate = false;
    // Append failure quirk: entries destroyed, dict not freed,
    // entries pointer left dangling (only check the return).
    RtDict stackDict3 = {};
    destroysBefore = g_sListDestroyCalls;
    g_failGetNewEntry = true;
    CHECK(_rtDictSchemaInitDict(&schema, &stackDict3) == nullptr);
    CHECK(g_sListDestroyCalls == destroysBefore + 1);
    g_failGetNewEntry = false;

    // AddDict / RemoveDict (swap-with-last).
    RtDict extra = {};
    CHECK(RtDictSchemaAddDict(&schema, &extra) == &schema);
    CHECK(schema.dictionaries->entries.size() == 3);
    g_failGetNewEntry = true;
    CHECK(RtDictSchemaAddDict(&schema, &extra) == nullptr);
    g_failGetNewEntry = false;
    CHECK(RtDictSchemaRemoveDict(&schema, &stackDict) == &schema);
    CHECK(schema.dictionaries->entries.size() == 2);
    CHECK(schema.dictionaries->entries[1] == &extra); // swapped last
    RtDict absent = {};
    CHECK(RtDictSchemaRemoveDict(&schema, &absent) == nullptr);
    CHECK(RtDictSchemaRemoveDict(&schema, &extra) == &schema);
    _rwSListDestroy(stackDict.entries);

    // Current dict get/set.
    CHECK(RtDictSchemaGetCurrentDict(&schema) == nullptr);
    RtDictSchemaSetCurrentDict(&schema, dict);
    CHECK(RtDictSchemaGetCurrentDict(&schema) == dict);

    // Entries: add (addRef), find, for-all, size.
    Entry a = {"alpha", 1, 10}, b = {"beta", 1, 20}, c = {"gamma", 1, 30};
    CHECK(RtDictAddEntry(dict, &a) == dict);
    RtDictAddEntry(dict, &b);
    RtDictAddEntry(dict, &c);
    CHECK(a.refs == 2 && b.refs == 2 && c.refs == 2);
    CHECK(RtDictFindNamedEntry(dict, "beta") == &b);
    CHECK(RtDictFindNamedEntry(dict, "nope") == nullptr);
    int marker = 0;
    g_forAllCalls = 0;
    CHECK(RtDictForAllEntries(dict, ForAllCb, &marker) == dict);
    CHECK(g_forAllCalls == 2); // stopped on null return
    CHECK(g_forAllData == &marker);
    CHECK(RtDictStreamGetSize(dict) == 0x10u + 3 * 0xCu + 60u);

    // StreamWrite: headers, count, entry payloads.
    RwStream out;
    CHECK(RtDictStreamWrite(dict, &out) == dict);
    CHECK(out.headerTypes.size() == 2);
    CHECK(out.headerTypes[0] == 0x100);
    CHECK(out.headerLengths[0] ==
          static_cast<int32>(RtDictStreamGetSize(dict)));
    CHECK(out.headerTypes[1] == 1 && out.headerLengths[1] == 4);
    uint32 writtenCount = 0;
    std::memcpy(&writtenCount, out.out.data(), 4);
    CHECK(writtenCount == 3);
    CHECK(out.out.size() == 4 + 12);
    RwStream outFailHeader;
    outFailHeader.failHeaderOnCall = 2;
    CHECK(RtDictStreamWrite(dict, &outFailHeader) == nullptr);
    RwStream outFailWrite;
    outFailWrite.failWrite = true;
    CHECK(RtDictStreamWrite(dict, &outFailWrite) == nullptr);
    RwStream outFailEntry;
    g_failStreamWrite = true;
    CHECK(RtDictStreamWrite(dict, &outFailEntry) == nullptr);
    g_failStreamWrite = false;
    // Empty dict still writes (size 0x10, count 0).
    RtDict* empty = RtDictSchemaCreateDict(&schema);
    RwStream outEmpty;
    CHECK(RtDictStreamWrite(empty, &outEmpty) == empty);
    std::memcpy(&writtenCount, outEmpty.out.data(), 4);
    CHECK(writtenCount == 0);
    CHECK(RtDictDestroy(empty) == 1);

    // RemoveEntry quirk: slot gets *GetEntry(numEntries) (pastEnd).
    void* sentinel = &marker;
    dict->entries->pastEnd = sentinel;
    CHECK(RtDictRemoveEntry(dict, &b) == dict);
    CHECK(b.refs == 1); // destroyCB ran
    CHECK(dict->entries->entries.size() == 2);
    CHECK(dict->entries->entries[1] == sentinel);
    CHECK(RtDictRemoveEntry(dict, &b) == nullptr);
    dict->entries->entries[1] = &c; // restore for destroy below

    // _rtDictDestruct: destroyCB per entry, list destroyed.
    RtDict* dict2 = RtDictSchemaCreateDict(&schema);
    Entry d = {"delta", 1, 1};
    RtDictAddEntry(dict2, &d);
    CHECK(_rtDictDestruct(dict2) == 1);
    CHECK(d.refs == 1);
    // dict2 still registered; remove + free manually.
    CHECK(RtDictSchemaRemoveDict(&schema, dict2) == &schema);
    std::free(dict2);

    // ForAllDictionaries: stops early, still returns TRUE.
    RtDict* dict3 = RtDictSchemaCreateDict(&schema);
    g_forAllDictCalls = 0;
    CHECK(RtDictSchemaForAllDictionaries(&schema, ForAllDictCb,
                                         nullptr) == 1);
    CHECK(g_forAllDictCalls == 2);
    CHECK(RtDictDestroy(dict3) == 1);

    // StreamReadDict: 2 entries, ref dropped after add.
    Entry e1 = {"e1", 1, 5}, e2 = {"e2", 1, 6};
    g_readQueue = {&e1, &e2};
    RwStream in;
    uint32 two = 2;
    in.in.assign(reinterpret_cast<uint8*>(&two),
                 reinterpret_cast<uint8*>(&two) + 4);
    RtDict* read = RtDictSchemaStreamReadDict(&schema, &in);
    CHECK(read != nullptr);
    CHECK(in.findTypes.size() == 3);
    CHECK(in.findTypes[0] == 1);
    CHECK(in.findTypes[1] == 0x101u);
    CHECK(read->entries->entries.size() == 2);
    CHECK(e1.refs == 1 && e2.refs == 1); // addRef then destroyCB
    CHECK(RtDictDestroy(read) == 1);
    CHECK(e1.refs == 0 && e2.refs == 0);
    // Old version: compatibility entry returned as the dict.
    RwStream inOld;
    inOld.findVersion = 0x20000;
    CHECK(RtDictSchemaStreamReadDict(&schema, &inOld) ==
          reinterpret_cast<RtDict*>(&g_compatEntry));
    // FindChunk failure / read failure.
    RwStream inFail;
    inFail.failFind = true;
    CHECK(RtDictSchemaStreamReadDict(&schema, &inFail) == nullptr);
    RwStream inFailRead;
    inFailRead.failRead = true;
    CHECK(RtDictSchemaStreamReadDict(&schema, &inFailRead) == nullptr);
    // Entry read failure: partial dict destroyed.
    Entry e3 = {"e3", 1, 5};
    g_readQueue = {&e3}; // second read returns null
    RwStream inPartial;
    inPartial.in.assign(reinterpret_cast<uint8*>(&two),
                        reinterpret_cast<uint8*>(&two) + 4);
    CHECK(RtDictSchemaStreamReadDict(&schema, &inPartial) == nullptr);
    CHECK(e3.refs == 0); // added, dropped, then destroyed with dict

    // Destroy: clears current, unregisters, destroys entries, frees.
    CHECK(schema.current == dict);
    freesBefore = g_freeCalls;
    CHECK(RtDictDestroy(dict) == 1);
    CHECK(schema.current == nullptr);
    CHECK(g_freeCalls == freesBefore + 1);
    CHECK(a.refs == 1 && c.refs == 1);
    CHECK(schema.dictionaries->entries.empty());

    // SchemaDestruct.
    destroysBefore = g_sListDestroyCalls;
    CHECK(RtDictSchemaDestruct(&schema) == 1);
    CHECK(g_sListDestroyCalls == destroysBefore + 1);

    if (failures == 0)
        std::printf("test_rt_dict: all checks passed\n");
    return failures ? 1 : 0;
}
