// Host tests for CTxdStore. No device, no game process.
// Symbols already reversed elsewhere (TextureDatabaseRuntime,
// CKeyGen) are stubbed weak at the front so this TU links
// standalone; the RenderWare externals get recording fakes with
// the original mangled names (asm labels).
#include <cctype>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>

#include "../source/game/Core/KeyGen.h"
#include "../source/game/Renderer/TxdStore.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- fake databases / dictionaries (state for the stubs) ------------
struct FakeDB {
    void* vtable;
    const char* name; // +0x08, as in TextureDatabase
    std::map<std::string, RwTexture*> textures;
};
static std::map<std::string, FakeDB*> g_databases;
static std::vector<std::string> g_dbLog;
static std::map<RwTexDictionary*, std::vector<RwTexture*>> g_dictTextures;
static std::map<RwTexDictionary*, std::map<std::string, RwTexture*>>
    g_dictNamed;
static RwTexDictionary* g_currentDict = nullptr;
static std::vector<RwTexDictionary*> g_destroyedDicts;
static std::vector<RwTexture*> g_destroyedTextures, g_removedTextures;
static RwTexture* (*g_findCB)(const char*) = nullptr;
static RwTexture* (*g_readCB)(const char*, const char*) = nullptr;
static int32 g_pluginOffset = 0x30;

static FakeDB* MakeDB(const char* name) {
    FakeDB* db = new FakeDB{nullptr, name, {}};
    g_databases[name] = db;
    return db;
}
static TextureDatabaseRuntime* AsDB(FakeDB* db) {
    return reinterpret_cast<TextureDatabaseRuntime*>(db);
}
static RwTexDictionary* MakeDict() {
    auto* dict = reinterpret_cast<RwTexDictionary*>(new uint8[0x40]());
    return dict;
}
static RwTexture* MakeTexture(int32 refCount) {
    RwTexture* tex = new RwTexture{};
    tex->refCount = refCount;
    return tex;
}

// ---- weak stubs: already reversed ----------------------------------
__attribute__((weak)) TDBArray<TextureDatabaseRuntime*>
    TextureDatabaseRuntime::registered;
__attribute__((weak)) char TextureDatabaseRuntime::curParentName[64] = {};

__attribute__((weak)) TextureDatabaseRuntime*
TextureDatabaseRuntime::GetDatabase(const char* name) {
    auto it = g_databases.find(name);
    return it == g_databases.end() ? nullptr : AsDB(it->second);
}
__attribute__((weak)) void
TextureDatabaseRuntime::Register(TextureDatabaseRuntime* db) {
    g_dbLog.push_back(std::string("reg:") + db->name);
    if (registered.Find(db) < 0)
        registered.Add(db);
}
__attribute__((weak)) void
TextureDatabaseRuntime::Unregister(TextureDatabaseRuntime* db) {
    g_dbLog.push_back(std::string("unreg:") + db->name);
    int32 i = registered.Find(db);
    if (i >= 0)
        registered.Remove((uint32)i);
}
__attribute__((weak)) RwTexture*
TextureDatabaseRuntime::GetTexture(const char* name) {
    for (uint32 i = 0; i < registered.numEntries; i++) {
        FakeDB* db = reinterpret_cast<FakeDB*>(registered[i]);
        auto it = db->textures.find(name);
        if (it != db->textures.end())
            return it->second;
    }
    return nullptr;
}
// Uppercase FNV-1a stand-in; only self-consistency matters here.
__attribute__((weak)) uint32 CKeyGen::GetUppercaseKey(const char* str) {
    uint32 hash = 2166136261u;
    for (; *str; str++) {
        hash ^= (uint8)std::toupper((uint8)*str);
        hash *= 16777619u;
    }
    return hash;
}

// ---- RenderWare fakes ------------------------------------------------
RwTexDictionary* RwTexDictionaryCreate()
    asm("_Z21RwTexDictionaryCreatev");
RwTexDictionary* RwTexDictionaryCreate() { return MakeDict(); }

int32 RwTexDictionaryDestroy(RwTexDictionary* dict)
    asm("_Z22RwTexDictionaryDestroyP15RwTexDictionary");
int32 RwTexDictionaryDestroy(RwTexDictionary* dict) {
    g_destroyedDicts.push_back(dict);
    delete[] reinterpret_cast<uint8*>(dict);
    return 1;
}

RwTexDictionary* RwTexDictionaryForAllTextures(
    const RwTexDictionary* dict,
    RwTexture* (*callback)(RwTexture*, void*), void* data)
    asm("_Z29RwTexDictionaryForAllTexturesPK15RwTexDictionary"
        "PFP9RwTextureS3_PvES4_");
RwTexDictionary* RwTexDictionaryForAllTextures(
    const RwTexDictionary* dict,
    RwTexture* (*callback)(RwTexture*, void*), void* data) {
    for (RwTexture* tex :
         g_dictTextures[const_cast<RwTexDictionary*>(dict)])
        callback(tex, data);
    return const_cast<RwTexDictionary*>(dict);
}

int32 RwTextureDestroy(RwTexture* texture)
    asm("_Z16RwTextureDestroyP9RwTexture");
int32 RwTextureDestroy(RwTexture* texture) {
    g_destroyedTextures.push_back(texture);
    return 1;
}

RwTexture* RwTexDictionaryRemoveTexture(RwTexture* texture)
    asm("_Z28RwTexDictionaryRemoveTextureP9RwTexture");
RwTexture* RwTexDictionaryRemoveTexture(RwTexture* texture) {
    g_removedTextures.push_back(texture);
    return texture;
}

RwTexture* RwTexDictionaryFindNamedTexture(RwTexDictionary* dict,
                                           const char* name)
    asm("_Z31RwTexDictionaryFindNamedTextureP15RwTexDictionaryPKc");
RwTexture* RwTexDictionaryFindNamedTexture(RwTexDictionary* dict,
                                           const char* name) {
    auto it = g_dictNamed[dict].find(name);
    return it == g_dictNamed[dict].end() ? nullptr : it->second;
}

RwTexDictionary* RwTexDictionaryGetCurrent()
    asm("_Z25RwTexDictionaryGetCurrentv");
RwTexDictionary* RwTexDictionaryGetCurrent() { return g_currentDict; }

int32 RwTexDictionaryRegisterPlugin(
    int32, uint32, void* (*)(void*, int32, int32),
    void (*)(void*, int32, int32),
    void* (*)(void*, const void*, int32, int32))
    asm("_Z29RwTexDictionaryRegisterPluginijPFPvS_iiES1_"
        "PFS_S_PKviiE");
int32 RwTexDictionaryRegisterPlugin(
    int32, uint32, void* (*)(void*, int32, int32),
    void (*)(void*, int32, int32),
    void* (*)(void*, const void*, int32, int32)) {
    return g_pluginOffset;
}

void RwTextureSetFindCallBack(RwTexture* (*callback)(const char*))
    asm("_Z24RwTextureSetFindCallBackPFP9RwTexturePKcE");
void RwTextureSetFindCallBack(RwTexture* (*callback)(const char*)) {
    g_findCB = callback;
}

void RwTextureSetReadCallBack(
    RwTexture* (*callback)(const char*, const char*))
    asm("_Z24RwTextureSetReadCallBackPFP9RwTexturePKcS2_E");
void RwTextureSetReadCallBack(
    RwTexture* (*callback)(const char*, const char*)) {
    g_readCB = callback;
}

static TxdDef& Def(int32 slot) {
    return CTxdStore::ms_pTxdPool->m_pObjects[slot];
}
static bool LogHas(const char* entry) {
    for (auto& e : g_dbLog)
        if (e == entry)
            return true;
    return false;
}

int main() {
    FakeDB* gtaInt = MakeDB("gta_int");
    FakeDB* gta3 = MakeDB("gta3");
    FakeDB* txdDb = MakeDB("txd");

    // PluginAttach + parent plugin callbacks.
    CHECK(CTxdStore::PluginAttach());
    RwTexDictionary* dictA = MakeDict();
    RwTexDictionary* dictB = MakeDict();
    CHECK(TxdParentConstructor(dictA, 0, 0) == dictA);
    CHECK(CTxdStore::GetTxdParent(dictA) == nullptr);
    CTxdStore::SetTxdParent(dictA, dictB);
    CHECK(CTxdStore::GetTxdParent(dictA) == dictB);
    RwTexDictionary* dictC = MakeDict();
    TxdParentCopyConstructor(dictC, dictA, 0, 0);
    CHECK(CTxdStore::GetTxdParent(dictC) == dictB);
    TxdParentDestructor(dictA, 0, 0);
    CHECK(TxdStoreLoadCB("x", "y") == nullptr);

    // Initialise: pool + four special slots + callbacks.
    CTxdStore::Initialise();
    CHECK(CTxdStore::ms_pTxdPool != nullptr);
    CHECK(CTxdStore::ms_pTxdPool->m_nSize == 5000);
    for (int32 i = 0; i < 4; i++) {
        CHECK(CTxdStore::GetSpecialTxdSlot(i) == i);
        CHECK(std::strcmp(Def(i).name, "*") == 0);
        CHECK(std::strcmp(Def(i).dbname, "player") == 0);
        CHECK(Def(i).pTxd == nullptr && Def(i).refCount == 0 &&
              Def(i).parentId == -1 && !Def(i).keepCPU);
    }
    CHECK(g_findCB == &CTxdStore::TxdStoreFindCB);
    CHECK(g_readCB == &TxdStoreLoadCB);
    // Second Initialise: pool kept, four more specials (quirk).
    CTxdPool* pool = CTxdStore::ms_pTxdPool;
    CTxdStore::Initialise();
    CHECK(CTxdStore::ms_pTxdPool == pool);
    CHECK(CTxdStore::GetSpecialTxdSlot(0) == 4);
    CHECK(CTxdStore::GetSpecialTxdSlot(3) == 7);

    // Add / find.
    int32 vehicle = CTxdStore::AddTxdSlot("vehicle", "txd", true);
    CHECK(vehicle == 8);
    CHECK(Def(vehicle).keepCPU);
    int32 particle = CTxdStore::AddTxdSlot("particle", "gta3", false);
    CHECK(CTxdStore::FindTxdSlot("VEHICLE") == vehicle);
    CHECK(CTxdStore::ms_lastSlotFound == vehicle);
    CHECK(CTxdStore::FindTxdSlot("particle") == particle);
    CHECK(CTxdStore::FindTxdSlot("nope") == -1);
    CHECK(CTxdStore::ms_lastSlotFound == particle); // unchanged
    CHECK(CTxdStore::FindTxdSlotFromHashKey(
              (int32)Def(vehicle).m_hashKey) == vehicle);
    CHECK(CTxdStore::FindTxdSlotFromHashKey(12345) == -1);

    // Refcounts, including 16-bit wrap.
    CTxdStore::AddRef(vehicle);
    CTxdStore::AddRef(vehicle);
    CHECK(CTxdStore::GetNumRefs(vehicle) == 2);
    CTxdStore::RemoveRef(vehicle);
    CTxdStore::RemoveRefWithoutDelete(vehicle);
    CHECK(CTxdStore::GetNumRefs(vehicle) == 0);
    Def(vehicle).refCount = 32767;
    CTxdStore::AddRef(vehicle);
    CHECK(CTxdStore::GetNumRefs(vehicle) == -32768);
    Def(vehicle).refCount = 1;

    // Create + SetupTxdParent.
    CTxdStore::Create(particle);
    CHECK(Def(particle).pTxd != nullptr);
    CTxdStore::Create(vehicle);
    Def(vehicle).parentId = (int16)particle;
    int16 parentRefs = Def(particle).refCount;
    CTxdStore::SetupTxdParent(vehicle);
    CHECK(CTxdStore::GetTxdParent(Def(vehicle).pTxd) ==
          Def(particle).pTxd);
    CHECK(Def(particle).refCount == parentRefs + 1);
    CTxdStore::SetupTxdParent(particle); // parentId -1: no-op
    CHECK(Def(particle).refCount == parentRefs + 1);

    // Loaders are true stubs.
    CHECK(CTxdStore::LoadTxd(vehicle, "vehicle"));
    CHECK(CTxdStore::LoadTxd(vehicle, (RwStream*)nullptr));
    CHECK(CTxdStore::StartLoadTxd(vehicle, (RwStream*)nullptr));
    CHECK(CTxdStore::FinishLoadTxd(vehicle, (RwStream*)nullptr));

    // RemoveTxd: only refCount >= 2 textures destroyed+removed,
    // parent ref decremented, pTxd nulled.
    RwTexture* tex1 = MakeTexture(1);
    RwTexture* tex2 = MakeTexture(2);
    RwTexture* tex3 = MakeTexture(3);
    g_dictTextures[Def(vehicle).pTxd] = {tex1, tex2, tex3};
    RwTexDictionary* vehicleDict = Def(vehicle).pTxd;
    CTxdStore::RemoveTxd(vehicle);
    CHECK(Def(vehicle).pTxd == nullptr);
    CHECK(g_destroyedTextures.size() == 2);
    CHECK(g_removedTextures.size() == 2);
    CHECK(g_destroyedDicts.back() == vehicleDict);
    CHECK(Def(particle).refCount == parentRefs);
    CHECK(RemoveIfRefCountIsGreaterThanOne(tex1, nullptr) == tex1);
    CHECK(g_destroyedTextures.size() == 2);

    // SetCurrentTxd / Push / Pop, incl. the 't' unregister skip.
    g_dbLog.clear();
    CTxdStore::SetCurrentTxd(particle, nullptr); // dbname gta3
    CHECK(CTxdStore::ms_curDB == AsDB(gta3));
    CHECK(std::strcmp(CTxdStore::ms_curName, "particle") == 0);
    CHECK(std::strcmp(TextureDatabaseRuntime::curParentName,
                      "particle") == 0);
    CTxdStore::PushCurrentTxd();
    CHECK(CTxdStore::ms_storedDB == AsDB(gta3));
    CHECK(std::strcmp(CTxdStore::ms_storedName, "particle") == 0);
    CTxdStore::SetCurrentTxd(vehicle, nullptr); // dbname txd
    CHECK(CTxdStore::ms_curDB == AsDB(txdDb));
    CHECK(LogHas("unreg:gta3")); // 'g' database unregistered
    CHECK(LogHas("reg:txd"));
    g_dbLog.clear();
    CTxdStore::PopCurrentTxd();
    CHECK(CTxdStore::ms_curDB == AsDB(gta3));
    CHECK(CTxdStore::ms_storedDB == nullptr);
    CHECK(!LogHas("unreg:txd")); // 't' database stays registered
    CHECK(LogHas("reg:gta3"));
    CHECK(std::strcmp(CTxdStore::ms_curName, "particle") == 0);
    // Explicit dbname override.
    CTxdStore::SetCurrentTxd(vehicle, "gta_int");
    CHECK(CTxdStore::ms_curDB == AsDB(gtaInt));
    CHECK(std::strcmp(CTxdStore::ms_curName, "vehicle") == 0);

    // TxdStoreFindCB: unregistered databases searched in order,
    // already-registered ones skipped, then dictionary chain.
    RwTexture* texInt = MakeTexture(1);
    RwTexture* texGta3 = MakeTexture(1);
    gtaInt->textures["shared"] = texInt;
    gta3->textures["shared"] = texGta3;
    TextureDatabaseRuntime::registered.Clear();
    CHECK(CTxdStore::TxdStoreFindCB("shared") == texInt);
    CHECK(TextureDatabaseRuntime::registered.numEntries == 0);
    TextureDatabaseRuntime::Register(AsDB(gtaInt)); // now skipped
    g_dbLog.clear();
    // Skipped = no register/unregister cycle for gta_int; the
    // gta3 GetTexture still sees it via the registered list.
    CHECK(CTxdStore::TxdStoreFindCB("shared") == texInt);
    CHECK(!LogHas("reg:gta_int") && !LogHas("unreg:gta_int"));
    CHECK(LogHas("reg:gta3") && LogHas("unreg:gta3"));
    TextureDatabaseRuntime::Register(AsDB(gta3)); // both skipped
    RwTexture* texDict = MakeTexture(1);
    g_currentDict = dictA; // parent dictB
    g_dictNamed[dictB]["shared"] = texDict;
    CHECK(CTxdStore::TxdStoreFindCB("shared") == texDict);
    CHECK(CTxdStore::TxdStoreFindCB("missing") == nullptr);
    g_currentDict = nullptr;
    TextureDatabaseRuntime::registered.Clear();

    // GameShutdown: refCount 0 slots destroyed + freed, others kept.
    int32 keep = CTxdStore::AddTxdSlot("keepme", "gta3", false);
    CTxdStore::Create(keep);
    CTxdStore::AddRef(keep);
    RwTexDictionary* particleDict = Def(particle).pTxd;
    Def(particle).refCount = 0;
    CTxdStore::GameShutdown();
    CHECK(g_destroyedDicts.back() == particleDict);
    CHECK(CTxdStore::ms_pTxdPool->m_byteMap[particle] < 0);
    CHECK(CTxdStore::FindTxdSlot("particle") == -1);
    CHECK(CTxdStore::ms_pTxdPool->m_byteMap[keep] >= 0);
    CHECK(Def(keep).pTxd != nullptr);

    // RemoveTxdSlot destroys pTxd and frees the slot.
    RwTexDictionary* keepDict = Def(keep).pTxd;
    CTxdStore::RemoveTxdSlot(keep);
    CHECK(g_destroyedDicts.back() == keepDict);
    CHECK(CTxdStore::ms_pTxdPool->m_byteMap[keep] < 0);

    // Shutdown frees the pool but leaves ms_pTxdPool dangling.
    CTxdStore::Shutdown();
    CHECK(CTxdStore::ms_pTxdPool != nullptr); // quirk, do not deref
    CTxdStore::ms_pTxdPool = nullptr;
    CTxdStore::Shutdown(); // null pool: no-op

    if (failures == 0)
        std::printf("test_txd_store: all checks passed\n");
    return failures ? 1 : 0;
}
