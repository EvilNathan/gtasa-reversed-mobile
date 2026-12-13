#pragma once

#include "../../core/Types.h"
#include "TextureDatabaseRuntime.h" // TextureDatabaseRuntime, RwTexture

// CTxdStore + TxdDef — original in RwStuff/TxdStore.cpp,
// declared in RwStuff/TxdStore.h:19/37 (DWARF). All 26 ledger
// CTxdStore symbols are reimplemented in TxdStore.cpp from the
// arm64 disassembly of the locked target (0x6F8928..0x6F93AC),
// plus the same-TU free callbacks TxdParentConstructor (0x6F8900),
// TxdParentDestructor (0x6F8910), TxdParentCopyConstructor
// (0x6F8914), TxdStoreLoadCB (0x6F8C70) and
// RemoveIfRefCountIsGreaterThanOne (0x6F90F4). Status: reversed,
// NOT yet verified on device. Claims are TERAMATI
// (DWARF/disassembly of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// CTxdStore is static-only (DWARF byte_size 0x1); the pool holds
// 5000 slots (TERAMATI in Initialise). This header lives in
// Renderer/ per coordinator instruction; the DWARF folder is
// RwStuff/ (no such folder in this repo yet).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Peds/ClothesBuilder.h defines its own RwTexDictionary /
//   RwTexture (same DWARF layouts); Core/FileLoader.h only
//   forward-declares RwTexDictionary (compatible).
// - Core/Streaming.cpp, Core/FileLoader.cpp, Core/WaterLevel.cpp,
//   ModelInfo/BaseModelInfo.cpp, ModelInfo/VehicleModelInfo.cpp
//   and Renderer/Shadows.cpp reach CTxdStore through asm aliases
//   or placeholder subsets; note WaterLevel.cpp and
//   VehicleModelInfo.cpp spell SetCurrentTxd's second argument
//   as a pointer type with the wrong length prefix
//   (P14RwTexDictionary / Pv instead of PKc), so those aliases do
//   not bind to the real symbol.
// - tests/collision_stubs.cpp may weak-stub methods here; the
//   strong definitions in TxdStore.cpp win.

// RwTexDictionary (batextur.h:61, size 0x30, DWARF); only the
// size is pinned, the parent pointer lives in plugin memory at
// ms_txdPluginOffset past the struct (TERAMATI).
struct RwTexDictionary {
    uint8 pad00[0x30];
};
VALIDATE_SIZE(RwTexDictionary, 0x30);

struct RwStream;

// TxdDef (TxdStore.h:19, size 0x40, DWARF).
struct TxdDef {
    RwTexDictionary* pTxd; // 0x00
    int16 refCount;        // 0x08
    int16 parentId;        // 0x0A
    uint32 m_hashKey;      // 0x0C
    char name[20];         // 0x10
    char dbname[20];       // 0x24
    bool keepCPU;          // 0x38
    // 0x39..0x3F tail padding
};
VALIDATE_SIZE(TxdDef, 0x40);
VALIDATE_OFFSET(TxdDef, pTxd, 0x0);
VALIDATE_OFFSET(TxdDef, refCount, 0x8);
VALIDATE_OFFSET(TxdDef, parentId, 0xA);
VALIDATE_OFFSET(TxdDef, m_hashKey, 0xC);
VALIDATE_OFFSET(TxdDef, name, 0x10);
VALIDATE_OFFSET(TxdDef, dbname, 0x24);
VALIDATE_OFFSET(TxdDef, keepCPU, 0x38);

// CPool<TxdDef, TxdDef> (Core/Pools.h in DWARF); only the fields
// the inlined pool operations touch are pinned (TERAMATI; names
// INFERENSI, same convention as CIplPool in IplStore.h). Flag
// bytes: bit 7 = free, low 7 bits = generation counter. Size
// 0x20 INFERENSI from the operator new(0x20) in Initialise.
struct CTxdPool {
    TxdDef* m_pObjects;      // 0x00
    int8* m_byteMap;         // 0x08
    int32 m_nSize;           // 0x10
    int32 m_nFirstFree;      // 0x14
    bool m_bOwnsAllocations; // 0x18
    // 0x19..0x1F tail padding
};
VALIDATE_SIZE(CTxdPool, 0x20);
VALIDATE_OFFSET(CTxdPool, m_pObjects, 0x0);
VALIDATE_OFFSET(CTxdPool, m_byteMap, 0x8);
VALIDATE_OFFSET(CTxdPool, m_nSize, 0x10);
VALIDATE_OFFSET(CTxdPool, m_nFirstFree, 0x14);
VALIDATE_OFFSET(CTxdPool, m_bOwnsAllocations, 0x18);

class CTxdStore {
public:
    static CTxdPool* ms_pTxdPool;              // 0xD28568
    static int32 ms_lastSlotFound;             // 0xD28600
    static TextureDatabaseRuntime* ms_storedDB; // 0xD28578
    static TextureDatabaseRuntime* ms_curDB;    // 0xD28570
    static char ms_curName[64];                // 0xD28580
    static char ms_storedName[64];             // 0xD285C0

    // Creates the 5000-slot pool if absent, then unconditionally
    // adds four special slots AddTxdSlot("*", "player", false)
    // and installs the RwTexture find/read callbacks (TERAMATI;
    // a second Initialise adds four more special slots).
    static void Initialise(); // 0x6F8928
    // Frees pool arrays + pool but does NOT null ms_pTxdPool
    // (TERAMATI quirk: a later Initialise sees the dangling
    // pointer as non-null and skips pool creation).
    static void Shutdown();     // 0x6F8CC4
    // Destroys pTxd and frees every occupied slot whose refCount
    // is 0 (unsigned 16-bit test); pTxd is not nulled first.
    static void GameShutdown(); // 0x6F8D3C
    // Registers the 8-byte parent-pointer plugin
    // (id 0x0253F2F5); returns offset != -1.
    static bool PluginAttach(); // 0x6F8C78

    // name/dbname are strcpy'd into the 20-byte fields,
    // unbounded (TERAMATI quirk); a full pool dereferences the
    // null slot. New slots: pTxd null, refCount 0, parentId -1.
    static int32 AddTxdSlot(const char* name, const char* dbname,
                            bool keepCPU); // 0x6F8A68
    // Destroys pTxd (direct slot access, no free check), then
    // frees the slot via the checked GetAt path.
    static void RemoveTxdSlot(int32 slot); // 0x6F8E14
    // Hash search outward from ms_lastSlotFound (down first,
    // then up); updates ms_lastSlotFound only on a hit.
    static int32 FindTxdSlot(const char* name); // 0x6F8EA0
    // Linear scan from slot 0; ms_lastSlotFound untouched.
    static int32 FindTxdSlotFromHashKey(int32 hashKey); // 0x6F8F78
    static void Create(int32 slot); // 0x6F90A8
    // All four loaders are stubs returning true (TERAMATI).
    static bool LoadTxd(int32 slot, const char* name);    // 0x6F8FDC
    static bool LoadTxd(int32 slot, RwStream* stream);    // 0x6F9090
    static bool StartLoadTxd(int32 slot, RwStream* stream);  // 0x6F9098
    static bool FinishLoadTxd(int32 slot, RwStream* stream); // 0x6F90A0
    // Removes textures with refCount >= 2, destroys pTxd,
    // decrements the parent slot's refCount, nulls pTxd. A free
    // slot dereferences null (TERAMATI quirk).
    static void RemoveTxd(int32 slot); // 0x6F9130
    // dbname overrides the slot's dbname when non-null. The old
    // database is unregistered unless its name starts with 't'
    // (TERAMATI: "txd"/"texdb..." stay registered).
    static void SetCurrentTxd(int32 slot, const char* dbname); // 0x6F91EC
    static void PushCurrentTxd(); // 0x6F92A8
    static void PopCurrentTxd();  // 0x6F92D4
    // Direct slot access, 16-bit wrap, no free/bounds check.
    static void AddRef(int32 slot);                // 0x6F9068
    static void RemoveRef(int32 slot);             // 0x6F91C4
    static void RemoveRefWithoutDelete(int32 slot); // 0x6F9364
    static int32 GetNumRefs(int32 slot);           // 0x6F8DF4
    // gSpecialSlots[index], sign-extended, no bounds check.
    static int32 GetSpecialTxdSlot(int32 index); // 0x6F938C
    // Searches "gta_int" then "gta3" databases — but only ones
    // NOT already registered get the register/GetTexture/
    // unregister cycle (TERAMATI quirk) — then walks the
    // current dictionary's parent chain.
    static RwTexture* TxdStoreFindCB(const char* name); // 0x6F8B54
    static void SetTxdParent(RwTexDictionary* txd,
                             RwTexDictionary* parent); // 0x6F9058
    static RwTexDictionary* GetTxdParent(RwTexDictionary* txd); // 0x6F939C
    // Links pTxd's parent to the parent slot's pTxd and bumps
    // the parent slot's refCount, when parentId != -1.
    static void SetupTxdParent(int32 slot); // 0x6F8FE4

    // DWARF-declared (TxdStore.h:45..58) but inlined at every
    // call site; no standalone symbols. Bodies INFERENSI from
    // the names/offsets, BELUM TERBUKTI against a call site.
    static int32 GetSize() { return ms_pTxdPool->m_nSize; }
    static bool IsValidSlot(int32 slot) {
        return ms_pTxdPool->m_byteMap[slot] >= 0;
    }
    static RwTexDictionary* GetTxd(int32 slot) {
        return ms_pTxdPool->m_pObjects[slot].pTxd;
    }
    static void SetTxd(int32 slot, RwTexDictionary* txd) {
        ms_pTxdPool->m_pObjects[slot].pTxd = txd;
    }
    static uint32 GetTxdHashKey(int32 slot) {
        return ms_pTxdPool->m_pObjects[slot].m_hashKey;
    }
    static void SetParentTxdSlot(int32 slot, int32 parent) {
        ms_pTxdPool->m_pObjects[slot].parentId = (int16)parent;
    }
    static int32 GetParentTxdSlot(int32 slot) {
        return ms_pTxdPool->m_pObjects[slot].parentId;
    }
    static const char* GetTxdName(int32 slot) {
        return ms_pTxdPool->m_pObjects[slot].name;
    }
};
VALIDATE_SIZE(CTxdStore, 0x1);

// Same-TU free callbacks (not ledger CTxdStore symbols).
void* TxdParentConstructor(void* object, int32 offset, int32 size); // 0x6F8900
void TxdParentDestructor(void* object, int32 offset, int32 size);   // 0x6F8910
void* TxdParentCopyConstructor(void* dst, const void* src,
                               int32 offset, int32 size); // 0x6F8914
RwTexture* TxdStoreLoadCB(const char* name, const char* mask); // 0x6F8C70, returns null
RwTexture* RemoveIfRefCountIsGreaterThanOne(RwTexture* texture,
                                            void* data); // 0x6F90F4
