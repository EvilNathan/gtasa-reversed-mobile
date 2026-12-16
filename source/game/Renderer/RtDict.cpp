// RtDict — see RtDict.h. Reimplemented from the arm64
// disassembly of the locked target at 0x28AE00..0x28B724
// (RWMBR/SDK/tool/dict/rtdict.cpp, 18 ledger symbols).
// Status: reversed, NOT yet verified on device.
//
// Engine function pointers (TERAMATI offsets into the block
// pointed to by RwEngineInstance): +0x210 strcmp, +0x248
// malloc, +0x250 free (names INFERENSI, cf. MultiTexEffect.cpp).

#include "RtDict.h"

// baerr.h:39 (DWARF size 0x08); TU-local copy, canonical
// definition is in Renderer/RwTexture.h (dedupe at integration;
// including it here would pull Sprite2d.h/TxdStore.h along).
struct RwError {
    int32 pluginID;  // 0x00
    int32 errorCode; // 0x04
};
VALIDATE_SIZE(RwError, 0x8);
VALIDATE_OFFSET(RwError, errorCode, 0x4);

// Not-yet-reversed RenderWare externals (TERAMATI calls;
// unmapped in the ledger).
RwSList* _rwSListCreate(int32 entrySize, uint32 hint);
RwBool _rwSListDestroy(RwSList* list);
void** _rwSListGetNewEntry(RwSList* list, uint32 hint);
void** _rwSListGetBegin(RwSList* list);
void** _rwSListGetEnd(RwSList* list);
int32 _rwSListGetNumEntries(const RwSList* list);
void** _rwSListGetEntry(RwSList* list, int32 index);
RwBool _rwSListDestroyEndEntries(RwSList* list, int32 numEntries);
RwBool RwStreamFindChunk(RwStream* stream, uint32 type,
                         uint32* length, uint32* version);
RwStream* RwStreamRead(RwStream* stream, void* data, uint32 length);
RwStream* RwStreamWrite(RwStream* stream, const void* data,
                        uint32 length);
RwStream* _rwStreamWriteVersionedChunkHeader(RwStream* stream,
                                             int32 type, int32 length,
                                             uint32 version,
                                             uint32 buildNum);
void* RwMemNative32(void* data, uint32 length);
void* RwMemLittleEndian32(void* data, uint32 length);
int32 _rwerror(int32 code, ...);
void RwErrorSet(RwError* error);

extern "C" void* RwEngineInstance; // 0x89A358

namespace {

template <typename Fn>
Fn EngineFn(int32 offset) {
    return *reinterpret_cast<Fn*>(static_cast<char*>(RwEngineInstance) +
                                  offset);
}
using StrcmpFn = int32 (*)(const char*, const char*);
using MallocFn = void* (*)(uint32);
using FreeFn = void (*)(void*);

// Swap-with-last removal shared by RtDictSchemaRemoveDict and
// the inlined copy in RtDictDestroy (TERAMATI identical code).
bool RemoveDictFromSchema(RtDictSchema* schema, RtDict* dict) {
    void** begin = _rwSListGetBegin(schema->dictionaries);
    void** end = _rwSListGetEnd(schema->dictionaries);
    for (void** slot = begin; slot != end; ++slot) {
        if (*slot == dict) {
            *slot = *_rwSListGetEntry(
                schema->dictionaries,
                _rwSListGetNumEntries(schema->dictionaries) - 1);
            _rwSListDestroyEndEntries(schema->dictionaries, 1);
            return true;
        }
    }
    return false;
}

// Entry destruction shared by _rtDictDestruct and the inlined
// copy in RtDictDestroy (TERAMATI identical code).
void DestructEntries(RtDict* dict) {
    void** end = _rwSListGetEnd(dict->entries);
    void** begin = _rwSListGetBegin(dict->entries);
    for (void** slot = begin; slot != end; ++slot)
        dict->schema->destroyCB(*slot);
    _rwSListDestroy(dict->entries);
}

} // namespace

// 0x28AE00
RtDictSchema* RtDictSchemaInit(RtDictSchema* schema) {
    schema->dictionaries =
        _rwSListCreate(8, schema->dictChunkType | 0x40000);
    if (!schema->dictionaries)
        return nullptr;
    schema->current = nullptr;
    return schema;
}

// 0x28AE44
RwBool RtDictSchemaDestruct(RtDictSchema* schema) {
    _rwSListDestroy(schema->dictionaries);
    return 1;
}

// 0x28AE60
RtDict* RtDictSchemaCreateDict(RtDictSchema* schema) {
    RtDict* dict = static_cast<RtDict*>(EngineFn<MallocFn>(0x248)(0x10));
    if (!dict) {
        RwError error;
        error.pluginID = 0;
        error.errorCode = _rwerror(static_cast<int32>(0x80000013), 0x10);
        RwErrorSet(&error);
        return nullptr;
    }
    dict->entries =
        _rwSListCreate(8, schema->dictChunkType | 0x30000);
    if (dict->entries) {
        dict->schema = schema;
        void** slot = _rwSListGetNewEntry(
            schema->dictionaries, schema->dictChunkType | 0x30000);
        if (slot) {
            *slot = dict;
            return dict;
        }
        _rwSListDestroy(dict->entries);
    }
    EngineFn<FreeFn>(0x250)(dict);
    return nullptr;
}

// 0x28AF20. Quirk: on append failure the entries list is
// destroyed but the dict is not freed and dict->entries is
// left dangling.
RtDict* _rtDictSchemaInitDict(RtDictSchema* schema, RtDict* dict) {
    dict->entries =
        _rwSListCreate(8, schema->dictChunkType | 0x30000);
    if (!dict->entries)
        return nullptr;
    dict->schema = schema;
    void** slot = _rwSListGetNewEntry(schema->dictionaries,
                                      schema->dictChunkType | 0x30000);
    if (!slot) {
        _rwSListDestroy(dict->entries);
        return nullptr;
    }
    *slot = dict;
    return dict;
}

// 0x28AF88
RtDictSchema* RtDictSchemaAddDict(RtDictSchema* schema, RtDict* dict) {
    void** slot = _rwSListGetNewEntry(schema->dictionaries,
                                      schema->dictChunkType | 0x30000);
    if (!slot)
        return nullptr;
    *slot = dict;
    return schema;
}

// 0x28AFCC
RtDictSchema* RtDictSchemaRemoveDict(RtDictSchema* schema,
                                     RtDict* dict) {
    if (!RemoveDictFromSchema(schema, dict))
        return nullptr;
    return schema;
}

// 0x28B064
RtDict* RtDictSchemaGetCurrentDict(RtDictSchema* schema) {
    return schema->current;
}

// 0x28B06C
void RtDictSchemaSetCurrentDict(RtDictSchema* schema, RtDict* dict) {
    schema->current = dict;
}

// 0x28B074
RwBool _rtDictDestruct(RtDict* dict) {
    DestructEntries(dict);
    return 1;
}

// 0x28B0E0. Quirk: no null check on the new-entry slot.
RtDict* RtDictAddEntry(RtDict* dict, void* entry) {
    void** slot = _rwSListGetNewEntry(
        dict->entries, dict->schema->dictChunkType | 0x30000);
    *slot = entry;
    dict->schema->addRefCB(entry);
    return dict;
}

// 0x28B128
void* RtDictFindNamedEntry(RtDict* dict, const char* name) {
    RtDictEntryGetNameCallBack getNameCB = dict->schema->getNameCB;
    void** end = _rwSListGetEnd(dict->entries);
    void** begin = _rwSListGetBegin(dict->entries);
    for (void** slot = begin; slot != end; ++slot) {
        void* entry = *slot;
        if (!EngineFn<StrcmpFn>(0x210)(getNameCB(entry), name))
            return entry;
    }
    return nullptr;
}

// 0x28B1BC
const RtDict* RtDictForAllEntries(const RtDict* dict,
                                  void* (*callBack)(void*, void*),
                                  void* data) {
    void** end = _rwSListGetEnd(dict->entries);
    void** begin = _rwSListGetBegin(dict->entries);
    for (void** slot = begin; slot != end; ++slot) {
        if (!callBack(*slot, data))
            break;
    }
    return dict;
}

// 0x28B228. Quirk: copies *_rwSListGetEntry(entries,
// numEntries) -- one past the last entry -- into the removed
// slot (cf. RemoveDictFromSchema, which uses numEntries-1).
RtDict* RtDictRemoveEntry(RtDict* dict, void* entry) {
    void** end = _rwSListGetEnd(dict->entries);
    void** begin = _rwSListGetBegin(dict->entries);
    for (void** slot = begin; slot != end; ++slot) {
        if (*slot == entry) {
            dict->schema->destroyCB(entry);
            *slot = *_rwSListGetEntry(
                dict->entries, _rwSListGetNumEntries(dict->entries));
            _rwSListDestroyEndEntries(dict->entries, 1);
            return dict;
        }
    }
    return nullptr;
}

// 0x28B2D0
RwBool RtDictDestroy(RtDict* dict) {
    RtDictSchema* schema = dict->schema;
    if (schema->current == dict)
        schema->current = nullptr;
    RemoveDictFromSchema(dict->schema, dict);
    DestructEntries(dict);
    EngineFn<FreeFn>(0x250)(dict);
    return 1;
}

// 0x28B3D4
uint32 RtDictStreamGetSize(const RtDict* dict) {
    void** end = _rwSListGetEnd(dict->entries);
    void** begin = _rwSListGetBegin(dict->entries);
    uint32 size = 0x10;
    for (void** slot = begin; slot != end; ++slot)
        size += dict->schema->streamGetSizeCB(*slot) + 0xC;
    return size;
}

// 0x28B444
RtDict* RtDictSchemaStreamReadDict(RtDictSchema* schema,
                                   RwStream* stream) {
    uint32 length;
    uint32 version;
    if (!RwStreamFindChunk(stream, 1, &length, &version))
        return nullptr;
    if (version < schema->compatibilityVersion)
        return static_cast<RtDict*>(
            schema->streamReadCompatibilityCB(stream));
    uint32 numEntries;
    if (!RwStreamRead(stream, &numEntries, length))
        return nullptr;
    RwMemNative32(&numEntries, 4);
    RtDict* dict = RtDictSchemaCreateDict(schema);
    if (!dict)
        return nullptr;
    while (numEntries--) {
        if (!RwStreamFindChunk(stream, schema->entryChunkType,
                               &length, &version)) {
            RtDictDestroy(dict);
            return nullptr;
        }
        void* entry = schema->streamReadCB(stream);
        if (!entry) {
            RtDictDestroy(dict);
            return nullptr;
        }
        RtDictAddEntry(dict, entry);
        schema->destroyCB(entry);
    }
    return dict;
}

// 0x28B560
const RtDict* RtDictStreamWrite(const RtDict* dict, RwStream* stream) {
    uint32 size = RtDictStreamGetSize(dict);
    if (!size)
        return nullptr;
    if (!_rwStreamWriteVersionedChunkHeader(
            stream, static_cast<int32>(dict->schema->dictChunkType),
            static_cast<int32>(size), 0x36003, 0xFFFF))
        return nullptr;
    if (!_rwStreamWriteVersionedChunkHeader(stream, 1, 4, 0x36003,
                                            0xFFFF))
        return nullptr;
    void** end = _rwSListGetEnd(dict->entries);
    void** begin = _rwSListGetBegin(dict->entries);
    uint32 numEntries = 0;
    if (begin != end)
        numEntries = static_cast<uint32>(end - begin);
    RwMemLittleEndian32(&numEntries, 4);
    if (!RwStreamWrite(stream, &numEntries, 4))
        return nullptr;
    end = _rwSListGetEnd(dict->entries);
    begin = _rwSListGetBegin(dict->entries);
    for (void** slot = begin; slot != end; ++slot) {
        if (!dict->schema->streamWriteCB(*slot, stream))
            return nullptr;
    }
    return dict;
}

// 0x28B6C0
RwBool RtDictSchemaForAllDictionaries(
    RtDictSchema* schema, RtDict* (*callBack)(RtDict*, void*),
    void* data) {
    void** end = _rwSListGetEnd(schema->dictionaries);
    void** begin = _rwSListGetBegin(schema->dictionaries);
    for (void** slot = begin; slot != end; ++slot) {
        if (!callBack(static_cast<RtDict*>(*slot), data))
            break;
    }
    return 1;
}
