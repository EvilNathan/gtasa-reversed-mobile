// CTxdStore reimplemented from the arm64 disassembly of the
// locked target build (see TxdStore.h). Addresses in comments
// are the original function starts.
#include "TxdStore.h"

#include <cstring>
#include <new>

#include "../Core/KeyGen.h" // CKeyGen::GetUppercaseKey (reversed)

// External RenderWare dependencies; declared here only so this
// class links, with the original mangled name and address. Move
// to their own headers when those classes are reversed / deduped.
RwTexDictionary* RwTexDictionaryCreate()
    asm("_Z21RwTexDictionaryCreatev"); // 0x273C78
int32 RwTexDictionaryDestroy(RwTexDictionary* dict)
    asm("_Z22RwTexDictionaryDestroyP15RwTexDictionary"); // 0x273D10
RwTexDictionary* RwTexDictionaryForAllTextures(
    const RwTexDictionary* dict,
    RwTexture* (*callback)(RwTexture*, void*), void* data)
    asm("_Z29RwTexDictionaryForAllTexturesPK15RwTexDictionary"
        "PFP9RwTextureS3_PvES4_"); // 0x273DCC
int32 RwTextureDestroy(RwTexture* texture)
    asm("_Z16RwTextureDestroyP9RwTexture"); // 0x273E2C
RwTexture* RwTexDictionaryRemoveTexture(RwTexture* texture)
    asm("_Z28RwTexDictionaryRemoveTextureP9RwTexture"); // 0x27415C
RwTexture* RwTexDictionaryFindNamedTexture(RwTexDictionary* dict,
                                           const char* name)
    asm("_Z31RwTexDictionaryFindNamedTextureP15RwTexDictionaryPKc"); // 0x27417C
RwTexDictionary* RwTexDictionaryGetCurrent()
    asm("_Z25RwTexDictionaryGetCurrentv"); // 0x27427C
int32 RwTexDictionaryRegisterPlugin(
    int32 size, uint32 pluginId,
    void* (*constructor)(void*, int32, int32),
    void (*destructor)(void*, int32, int32),
    void* (*copyConstructor)(void*, const void*, int32, int32))
    asm("_Z29RwTexDictionaryRegisterPluginijPFPvS_iiES1_"
        "PFS_S_PKviiE"); // 0x2743F0
void RwTextureSetFindCallBack(RwTexture* (*callback)(const char*))
    asm("_Z24RwTextureSetFindCallBackPFP9RwTexturePKcE"); // 0x273AB4
void RwTextureSetReadCallBack(
    RwTexture* (*callback)(const char*, const char*))
    asm("_Z24RwTextureSetReadCallBackPFP9RwTexturePKcS2_E"); // 0x273AFC

CTxdPool* CTxdStore::ms_pTxdPool = nullptr;
int32 CTxdStore::ms_lastSlotFound = 0;
TextureDatabaseRuntime* CTxdStore::ms_storedDB = nullptr;
TextureDatabaseRuntime* CTxdStore::ms_curDB = nullptr;
char CTxdStore::ms_curName[64] = {};
char CTxdStore::ms_storedName[64] = {};

namespace {

// File-local statics from TxdStore.cpp (local symbols in the
// original: ms_txdPluginOffset 0xD28604, gSpecialSlots 0xD28608).
int32 ms_txdPluginOffset = 0;
int16 gSpecialSlots[4] = {};

constexpr int32 kNumTxdSlots = 5000;

// Inlined CPool<TxdDef> operations (TERAMATI at every call site).
TxdDef* GetAt(int32 slot) {
    return CTxdStore::ms_pTxdPool->m_byteMap[slot] < 0
               ? nullptr
               : &CTxdStore::ms_pTxdPool->m_pObjects[slot];
}

int32 GetIndex(const TxdDef* def) {
    return static_cast<int32>(
        (reinterpret_cast<std::uintptr_t>(def) -
         reinterpret_cast<std::uintptr_t>(
             CTxdStore::ms_pTxdPool->m_pObjects)) /
        sizeof(TxdDef));
}

// CPool::New: scan from m_nFirstFree, wrapping once; the
// generation counter in the low 7 bits is incremented on
// allocation. Returns null when the pool is full (callers
// dereference it, as in the original).
TxdDef* PoolNew() {
    CTxdPool* pool = CTxdStore::ms_pTxdPool;
    bool wrapped = false;
    int32 index;
    for (;;) {
        index = pool->m_nFirstFree + 1;
        pool->m_nFirstFree = index;
        if (index == pool->m_nSize) {
            pool->m_nFirstFree = 0;
            if (wrapped)
                return nullptr;
            wrapped = true;
            index = 0;
        }
        if (pool->m_byteMap[index] < 0)
            break;
    }
    pool->m_byteMap[index] &= 0x7F;
    uint8 generation =
        static_cast<uint8>(pool->m_byteMap[pool->m_nFirstFree]);
    pool->m_byteMap[pool->m_nFirstFree] = static_cast<int8>(
        (generation & 0x80) | ((generation + 1) & 0x7F));
    return &pool->m_pObjects[pool->m_nFirstFree];
}

// CPool::Delete. A null def (free slot) produces a negative index
// and writes before the byte map, as in the original; callers do
// not guard against it.
void PoolDelete(TxdDef* def) {
    CTxdPool* pool = CTxdStore::ms_pTxdPool;
    int32 index = GetIndex(def);
    pool->m_byteMap[index] |= static_cast<int8>(0x80);
    if (pool->m_nFirstFree > index)
        pool->m_nFirstFree = index;
}

RwTexDictionary*& ParentOf(RwTexDictionary* txd) {
    return *reinterpret_cast<RwTexDictionary**>(
        reinterpret_cast<char*>(txd) + ms_txdPluginOffset);
}

} // namespace

// 0x6F8900
void* TxdParentConstructor(void* object, int32, int32) {
    ParentOf(static_cast<RwTexDictionary*>(object)) = nullptr;
    return object;
}

// 0x6F8910
void TxdParentDestructor(void*, int32, int32) {}

// 0x6F8914
void* TxdParentCopyConstructor(void* dst, const void* src, int32,
                               int32) {
    ParentOf(static_cast<RwTexDictionary*>(dst)) =
        ParentOf(const_cast<RwTexDictionary*>(
            static_cast<const RwTexDictionary*>(src)));
    return dst;
}

// 0x6F8C70
RwTexture* TxdStoreLoadCB(const char*, const char*) { return nullptr; }

// 0x6F90F4: destroy-then-remove order is TERAMATI.
RwTexture* RemoveIfRefCountIsGreaterThanOne(RwTexture* texture,
                                            void*) {
    if (texture->refCount >= 2) {
        RwTextureDestroy(texture);
        RwTexDictionaryRemoveTexture(texture);
    }
    return texture;
}

// 0x6F8928
void CTxdStore::Initialise() {
    if (!ms_pTxdPool) {
        CTxdPool* pool =
            static_cast<CTxdPool*>(::operator new(sizeof(CTxdPool)));
        pool->m_pObjects = new TxdDef[kNumTxdSlots];
        pool->m_byteMap = new int8[kNumTxdSlots];
        pool->m_nSize = kNumTxdSlots;
        pool->m_nFirstFree = -1;
        pool->m_bOwnsAllocations = true;
        std::memset(pool->m_byteMap, 0x80, kNumTxdSlots);
        ms_pTxdPool = pool;
    }
    for (int32 i = 0; i < 4; i++)
        gSpecialSlots[i] =
            static_cast<int16>(AddTxdSlot("*", "player", false));
    RwTextureSetFindCallBack(&CTxdStore::TxdStoreFindCB);
    RwTextureSetReadCallBack(&TxdStoreLoadCB);
}

// 0x6F8A68
int32 CTxdStore::AddTxdSlot(const char* name, const char* dbname,
                            bool keepCPU) {
    TxdDef* def = PoolNew();
    def->pTxd = nullptr;
    def->refCount = 0;
    def->parentId = -1;
    def->keepCPU = keepCPU;
    def->m_hashKey = CKeyGen::GetUppercaseKey(name);
    std::strcpy(def->name, name);
    std::strcpy(def->dbname, dbname);
    return GetIndex(def);
}

// 0x6F8B54
RwTexture* CTxdStore::TxdStoreFindCB(const char* name) {
    TextureDatabaseRuntime* gtaInt =
        TextureDatabaseRuntime::GetDatabase("gta_int");
    TextureDatabaseRuntime* gta3 =
        TextureDatabaseRuntime::GetDatabase("gta3");
    // An already-registered database skips the register/
    // GetTexture/unregister cycle (TERAMATI quirk).
    if (TextureDatabaseRuntime::registered.Find(gtaInt) < 0) {
        TextureDatabaseRuntime::Register(gtaInt);
        RwTexture* texture = TextureDatabaseRuntime::GetTexture(name);
        TextureDatabaseRuntime::Unregister(gtaInt);
        if (texture)
            return texture;
    }
    if (TextureDatabaseRuntime::registered.Find(gta3) < 0) {
        TextureDatabaseRuntime::Register(gta3);
        RwTexture* texture = TextureDatabaseRuntime::GetTexture(name);
        TextureDatabaseRuntime::Unregister(gta3);
        if (texture)
            return texture;
    }
    for (RwTexDictionary* dict = RwTexDictionaryGetCurrent(); dict;
         dict = ParentOf(dict)) {
        RwTexture* texture =
            RwTexDictionaryFindNamedTexture(dict, name);
        if (texture)
            return texture;
    }
    return nullptr;
}

// 0x6F8C78
bool CTxdStore::PluginAttach() {
    ms_txdPluginOffset = RwTexDictionaryRegisterPlugin(
        8, 0x0253F2F5, &TxdParentConstructor, &TxdParentDestructor,
        &TxdParentCopyConstructor);
    return ms_txdPluginOffset != -1;
}

// 0x6F8CC4: inlined CPool destructor; ms_pTxdPool stays dangling.
void CTxdStore::Shutdown() {
    CTxdPool* pool = ms_pTxdPool;
    if (!pool)
        return;
    if (pool->m_nSize >= 1 && pool->m_bOwnsAllocations) {
        if (pool->m_pObjects)
            delete[] pool->m_pObjects;
        if (pool->m_byteMap)
            delete[] pool->m_byteMap;
    }
    pool->m_pObjects = nullptr;
    pool->m_byteMap = nullptr;
    ::operator delete(pool);
}

// 0x6F8D3C
void CTxdStore::GameShutdown() {
    for (int32 i = 0; i < kNumTxdSlots; i++) {
        TxdDef* def = GetAt(i);
        if (!def || static_cast<uint16>(def->refCount) != 0)
            continue;
        if (def->pTxd)
            RwTexDictionaryDestroy(def->pTxd);
        PoolDelete(GetAt(i));
    }
}

// 0x6F8DF4
int32 CTxdStore::GetNumRefs(int32 slot) {
    return ms_pTxdPool->m_pObjects[slot].refCount;
}

// 0x6F8E14
void CTxdStore::RemoveTxdSlot(int32 slot) {
    RwTexDictionary* txd = ms_pTxdPool->m_pObjects[slot].pTxd;
    if (txd)
        RwTexDictionaryDestroy(txd);
    PoolDelete(GetAt(slot));
}

// 0x6F8EA0
int32 CTxdStore::FindTxdSlot(const char* name) {
    uint32 hashKey = CKeyGen::GetUppercaseKey(name);
    for (int32 i = ms_lastSlotFound; i >= 0; i--) {
        TxdDef* def = GetAt(i);
        if (def && def->m_hashKey == hashKey) {
            ms_lastSlotFound = i;
            return i;
        }
    }
    for (int32 i = ms_lastSlotFound + 1; i < ms_pTxdPool->m_nSize;
         i++) {
        TxdDef* def = GetAt(i);
        if (def && def->m_hashKey == hashKey) {
            ms_lastSlotFound = i;
            return i;
        }
    }
    return -1;
}

// 0x6F8F78
int32 CTxdStore::FindTxdSlotFromHashKey(int32 hashKey) {
    for (int32 i = 0; i < ms_pTxdPool->m_nSize; i++) {
        TxdDef* def = GetAt(i);
        if (def && def->m_hashKey == static_cast<uint32>(hashKey))
            return i;
    }
    return -1;
}

// 0x6F8FDC
bool CTxdStore::LoadTxd(int32, const char*) { return true; }

// 0x6F8FE4
void CTxdStore::SetupTxdParent(int32 slot) {
    TxdDef* def = GetAt(slot);
    if (def->parentId == -1)
        return;
    ParentOf(def->pTxd) =
        ms_pTxdPool->m_pObjects[def->parentId].pTxd;
    ms_pTxdPool->m_pObjects[def->parentId].refCount++;
}

// 0x6F9058
void CTxdStore::SetTxdParent(RwTexDictionary* txd,
                             RwTexDictionary* parent) {
    ParentOf(txd) = parent;
}

// 0x6F9068
void CTxdStore::AddRef(int32 slot) {
    ms_pTxdPool->m_pObjects[slot].refCount++;
}

// 0x6F9090
bool CTxdStore::LoadTxd(int32, RwStream*) { return true; }

// 0x6F9098
bool CTxdStore::StartLoadTxd(int32, RwStream*) { return true; }

// 0x6F90A0
bool CTxdStore::FinishLoadTxd(int32, RwStream*) { return true; }

// 0x6F90A8
void CTxdStore::Create(int32 slot) {
    GetAt(slot)->pTxd = RwTexDictionaryCreate();
}

// 0x6F9130
void CTxdStore::RemoveTxd(int32 slot) {
    TxdDef* def = GetAt(slot);
    if (def->pTxd) {
        RwTexDictionaryForAllTextures(
            def->pTxd, &RemoveIfRefCountIsGreaterThanOne, nullptr);
        RwTexDictionaryDestroy(def->pTxd);
    }
    if (def->parentId != -1)
        ms_pTxdPool->m_pObjects[def->parentId].refCount--;
    def->pTxd = nullptr;
}

// 0x6F91C4: identical to RemoveRefWithoutDelete (TERAMATI).
void CTxdStore::RemoveRef(int32 slot) {
    ms_pTxdPool->m_pObjects[slot].refCount--;
}

// 0x6F91EC
void CTxdStore::SetCurrentTxd(int32 slot, const char* dbname) {
    TxdDef* def = GetAt(slot);
    TextureDatabaseRuntime* db = TextureDatabaseRuntime::GetDatabase(
        dbname ? dbname : def->dbname);
    if (ms_curDB != db) {
        if (ms_curDB && ms_curDB->name[0] != 't')
            TextureDatabaseRuntime::Unregister(ms_curDB);
        TextureDatabaseRuntime::Register(db);
        ms_curDB = db;
    }
    std::strcpy(TextureDatabaseRuntime::curParentName, def->name);
    std::strcpy(ms_curName, def->name);
}

// 0x6F92A8
void CTxdStore::PushCurrentTxd() {
    ms_storedDB = ms_curDB;
    std::strcpy(ms_storedName, ms_curName);
}

// 0x6F92D4
void CTxdStore::PopCurrentTxd() {
    if (ms_storedDB != ms_curDB) {
        if (ms_curDB && ms_curDB->name[0] != 't')
            TextureDatabaseRuntime::Unregister(ms_curDB);
        if (ms_storedDB)
            TextureDatabaseRuntime::Register(ms_storedDB);
        ms_curDB = ms_storedDB;
    }
    ms_storedDB = nullptr;
    std::strcpy(TextureDatabaseRuntime::curParentName, ms_storedName);
    std::strcpy(ms_curName, ms_storedName);
}

// 0x6F9364
void CTxdStore::RemoveRefWithoutDelete(int32 slot) {
    ms_pTxdPool->m_pObjects[slot].refCount--;
}

// 0x6F938C
int32 CTxdStore::GetSpecialTxdSlot(int32 index) {
    return gSpecialSlots[index];
}

// 0x6F939C
RwTexDictionary* CTxdStore::GetTxdParent(RwTexDictionary* txd) {
    return ParentOf(txd);
}
