// RpMTEffect dictionaries — from arm64 disassembly at
// 0x258574..0x259788 of the locked target (see
// MultiTexEffect.h). Status: reversed, NOT verified on
// device.
//
// Helpers in the anonymous namespace were inlined in the
// original (list insert/unlink, dict create/destroy,
// add-effect, destroy-or-free, alloc-error reporting).

#include "MultiTexEffect.h"

#include <cstring>

// ---- statics (TERAMATI addresses in MultiTexEffect.h) -------

namespace {

// multiTexEffect.cpp:45 EffectRegEntry (DWARF size 0x28).
struct EffectRegEntry {
    RwPlatformID platformID;                    // 0x00
    uint8 pad04[4];
    rpMTEffectDestroyCallBack destroy;          // 0x08
    rpMTEffectStreamReadCallBack streamRead;    // 0x10
    rpMTEffectStreamWriteCallBack streamWrite;  // 0x18
    rpMTEffectStreamGetSizeCallBack streamGetSize; // 0x20
};
VALIDATE_SIZE(EffectRegEntry, 0x28);
VALIDATE_OFFSET(EffectRegEntry, destroy, 0x8);
VALIDATE_OFFSET(EffectRegEntry, streamRead, 0x10);
VALIDATE_OFFSET(EffectRegEntry, streamWrite, 0x18);
VALIDATE_OFFSET(EffectRegEntry, streamGetSize, 0x20);

EffectRegEntry EffectRegEntries[9]; // 0x8945D0
RpMTEffectDict* DummyDict;         // 0x894738

} // namespace

// ---- externals (other RW files, not reversed here) ----------

extern void* RwEngineInstance asm("RwEngineInstance"); // 0x89A358

int32 _rwerror(int32 code, ...);
void RwErrorSet(RwError* error);
RwBool RwStreamFindChunk(RwStream* stream, uint32 type,
                         uint32* length, uint32* version);
uint32 RwStreamRead(RwStream* stream, void* buffer, uint32 length);
RwStream* RwStreamWrite(RwStream* stream, const void* buffer,
                        uint32 length);
RwStream* RwStreamOpen(RwStreamType type,
                       RwStreamAccessType accessType,
                       const void* data);
RwBool RwStreamClose(RwStream* stream, void* data);
void* RwMemNative32(void* mem, uint32 size);
void* RwMemLittleEndian32(void* mem, uint32 size);
const char* _rwStringStreamWrite(const char* string,
                                 RwStream* stream);
int32 _rwStringStreamGetSize(const char* string);
char* _rwStringStreamFindAndRead(char* string, RwStream* stream);
RwStream* _rwStreamWriteVersionedChunkHeader(
    RwStream* stream, int32 type, int32 size, uint32 version,
    uint32 buildNum);

namespace {

// Engine function table (TERAMATI offsets, INFERENSI names):
// +0x1E0 strcpy, +0x1E8 strncpy, +0x1F8 strncat,
// +0x210 strcmp, +0x220 strlen, +0x248 malloc, +0x250 free,
// +0x258 realloc.
template <typename Fn>
Fn EngineFn(uintptr_t offset) {
    return *reinterpret_cast<Fn*>(
        static_cast<char*>(RwEngineInstance) + offset);
}
using StrcpyFn = char* (*)(char*, const char*);
using StrncpyFn = char* (*)(char*, const char*, uint64);
using StrncatFn = char* (*)(char*, const char*, uint64);
using StrcmpFn = int32 (*)(const char*, const char*);
using StrlenFn = uint64 (*)(const char*);
using MallocFn = void* (*)(uint64);
using FreeFn = void (*)(void*);
using ReallocFn = void* (*)(void*, uint64);

rpMTEffectGlobals* Globals() {
    return reinterpret_cast<rpMTEffectGlobals*>(
        static_cast<char*>(RwEngineInstance) +
        _rpMultiTextureModule.globalsOffset);
}

// Alloc failure report (inlined): pluginID stored 0,
// errorCode is the _rwerror result (quirk).
void AllocError(int32 size) {
    RwError error;
    error.pluginID = 0;
    error.errorCode = _rwerror(static_cast<int32>(0x80000013u),
                               size);
    RwErrorSet(&error);
}

// Insert link at the head of list (inlined).
void AddLink(RwLinkList* list, RwLLLink* link) {
    link->next = list->link.next;
    link->prev = &list->link;
    list->link.next->prev = link;
    list->link.next = link;
}
// Unlink; the link fields themselves are NOT cleared
// (quirk: a second unlink replays the same stores).
void RemoveLink(RwLLLink* link) {
    link->next->prev = link->prev;
    link->prev->next = link->next;
}

RpMTEffect* EffectFromLink(RwLLLink* link) {
    return reinterpret_cast<RpMTEffect*>(
        reinterpret_cast<char*>(link) -
        offsetof(RpMTEffect, dictLink));
}
RpMTEffectDict* DictFromLink(RwLLLink* link) {
    return reinterpret_cast<RpMTEffectDict*>(
        reinterpret_cast<char*>(link) -
        offsetof(RpMTEffectDict, dictListLink));
}

// Platform destroy callback if registered, else engine
// free (inlined; platform 0 always frees).
void DestroyOrFree(RpMTEffect* effect) {
    if (effect->platformID != 0) {
        rpMTEffectDestroyCallBack destroy =
            EffectRegEntries[effect->platformID].destroy;
        if (destroy) {
            destroy(effect);
            return;
        }
    }
    EngineFn<FreeFn>(0x250)(effect);
}

// Dict create body (inlined into Open/StreamRead too).
RpMTEffectDict* DictCreate() {
    RpMTEffectDict* dict = static_cast<RpMTEffectDict*>(
        EngineFn<MallocFn>(0x248)(sizeof(RpMTEffectDict)));
    if (!dict) {
        AllocError(sizeof(RpMTEffectDict));
        return nullptr;
    }
    dict->effectList.link.next = &dict->effectList.link;
    dict->effectList.link.prev = &dict->effectList.link;
    AddLink(&Globals()->dictList, &dict->dictListLink);
    return dict;
}

// Dict destroy body (inlined into Open/Close/StreamRead
// failure paths too).
void DictDestroy(RpMTEffectDict* dict) {
    rpMTEffectGlobals* globals = Globals();
    if (globals->currentDict == dict)
        globals->currentDict = nullptr;
    RwLLLink* link = dict->effectList.link.next;
    while (link != &dict->effectList.link) {
        RwLLLink* next = link->next;
        RpMTEffectDictRemoveEffect(EffectFromLink(link));
        link = next;
    }
    RemoveLink(&dict->dictListLink);
    EngineFn<FreeFn>(0x250)(dict);
}

// Add-effect body (inlined into DictStreamRead too, which
// adds its own refCount==0 destroy check afterwards).
void AddEffect(RpMTEffectDict* dict, RpMTEffect* effect) {
    if (effect->dictLink.next) {
        RemoveLink(&effect->dictLink);
        if (--effect->refCount == 0) {
            // Quirk: RemoveEffect decrements again (wrapping
            // to UINT32_MAX), the effect is destroyed/freed,
            // and then still linked below with refCount++
            // wrapping back to 0.
            RpMTEffectDictRemoveEffect(effect);
            DestroyOrFree(effect);
        }
    }
    AddLink(&dict->effectList, &effect->dictLink);
    effect->refCount++;
}

// Effect stream size body (inlined into both GetSize and
// both StreamWrite functions; callback not null-checked).
uint32 EffectStreamSize(const RpMTEffect* effect) {
    return static_cast<uint32>(
               _rwStringStreamGetSize(effect->name)) +
           static_cast<uint32>(EffectRegEntries[effect->platformID]
                                   .streamGetSize(effect)) +
           0x28;
}
uint32 DictStreamSize(const RpMTEffectDict* dict) {
    uint32 size = 0x10;
    for (RwLLLink* link = dict->effectList.link.next;
         link != &dict->effectList.link; link = link->next)
        size += EffectStreamSize(EffectFromLink(link)) + 0xC;
    return size;
}

} // namespace

// ---- system / platform registration -------------------------

RwBool _rpMTEffectSystemInit() {
    std::memset(EffectRegEntries, 0, sizeof(EffectRegEntries));
    return 1;
}

RwBool _rpMTEffectRegisterPlatform(
    RwPlatformID platformID,
    rpMTEffectStreamReadCallBack streamRead,
    rpMTEffectStreamWriteCallBack streamWrite,
    rpMTEffectStreamGetSizeCallBack streamGetSize,
    rpMTEffectDestroyCallBack destroy) {
    // No bounds check (quirk).
    EffectRegEntry& entry = EffectRegEntries[platformID];
    entry.platformID = platformID;
    entry.destroy = destroy;
    entry.streamRead = streamRead;
    entry.streamWrite = streamWrite;
    entry.streamGetSize = streamGetSize;
    return 1;
}

RwBool _rpMTEffectOpen() {
    rpMTEffectGlobals* globals = Globals();
    globals->dictList.link.next = &globals->dictList.link;
    globals->dictList.link.prev = &globals->dictList.link;
    DummyDict = DictCreate();
    if (!DummyDict)
        return 0;
    globals->currentDict = DummyDict;
    char* path = static_cast<char*>(
        EngineFn<MallocFn>(0x248)(0x220));
    if (!path) {
        // Quirk: DummyDict static is left dangling.
        DictDestroy(DummyDict);
        AllocError(0x220);
        return 0;
    }
    std::memset(path, 0, 0x220);
    globals->path = path;
    globals->scratchMem = path + 0x100;
    globals->pathSize = 0x100;
    return 1;
}

RpMTEffectDict* RpMTEffectDictCreate() {
    return DictCreate();
}

void RpMTEffectDictDestroy(RpMTEffectDict* dict) {
    DictDestroy(dict);
}

RwBool _rpMTEffectClose() {
    rpMTEffectGlobals* globals = Globals();
    if (globals->path) {
        EngineFn<FreeFn>(0x250)(globals->path);
        globals->path = nullptr;
        globals->scratchMem = nullptr;
        globals->pathSize = 0;
    }
    // Only DummyDict is destroyed, and only if it is still
    // in dictList; other dicts stay linked (quirk).
    for (RwLLLink* link = globals->dictList.link.next;
         link != &globals->dictList.link; link = link->next) {
        if (DictFromLink(link) == DummyDict) {
            DictDestroy(DummyDict);
            DummyDict = nullptr;
            break;
        }
    }
    return 1;
}

RpMTEffect* _rpMTEffectInit(RpMTEffect* effect,
                            RwPlatformID platformID) {
    effect->platformID = platformID;
    effect->refCount = 1;
    std::memset(effect->name, 0, sizeof(effect->name));
    effect->dictLink.next = nullptr;
    effect->dictLink.prev = nullptr;
    if (platformID != 0 && Globals()->currentDict)
        AddEffect(Globals()->currentDict, effect);
    return effect;
}

RpMTEffectDict* RpMTEffectDictAddEffect(RpMTEffectDict* dict,
                                        RpMTEffect* effect) {
    AddEffect(dict, effect);
    return dict;
}

// ---- path ----------------------------------------------------

const char* RpMTEffectSetPath(const char* path) {
    rpMTEffectGlobals* globals = Globals();
    int32 length = static_cast<int32>(
        EngineFn<StrlenFn>(0x220)(path));
    if (globals->pathSize <= length) {
        int32 newSize = 2 * (length + 1) + 0x20;
        char* newPath = static_cast<char*>(
            EngineFn<ReallocFn>(0x258)(globals->path, newSize));
        if (!newPath) {
            AllocError(newSize);
            return nullptr;
        }
        globals->path = newPath;
        globals->scratchMem = newPath + length + 1;
        // Quirk: pathSize is len+1, not the allocated size.
        globals->pathSize = length + 1;
    }
    std::memcpy(globals->path, path, length + 1);
    return path;
}

char* RpMTEffectGetPath() {
    return Globals()->path;
}

// ---- stream size / write -------------------------------------

uint32 RpMTEffectDictStreamGetSize(const RpMTEffectDict* dict) {
    return DictStreamSize(dict);
}

uint32 RpMTEffectStreamGetSize(const RpMTEffect* effect) {
    return EffectStreamSize(effect);
}

const RpMTEffectDict* RpMTEffectDictStreamWrite(
    const RpMTEffectDict* dict, RwStream* stream) {
    uint32 size = DictStreamSize(dict);
    if (!size)
        return nullptr;
    if (!_rwStreamWriteVersionedChunkHeader(stream, 0x21, size,
                                            0x36003, 0xFFFF))
        return nullptr;
    if (!_rwStreamWriteVersionedChunkHeader(stream, 1, 4,
                                            0x36003, 0xFFFF))
        return nullptr;
    uint32 count = 0;
    for (RwLLLink* link = dict->effectList.link.next;
         link != &dict->effectList.link; link = link->next)
        count++;
    RwMemLittleEndian32(&count, 4);
    if (!RwStreamWrite(stream, &count, 4))
        return nullptr;
    for (RwLLLink* link = dict->effectList.link.next;
         link != &dict->effectList.link; link = link->next) {
        if (!RpMTEffectStreamWrite(EffectFromLink(link), stream))
            return nullptr;
    }
    return dict;
}

const RpMTEffect* RpMTEffectStreamWrite(const RpMTEffect* effect,
                                        RwStream* stream) {
    uint32 size = EffectStreamSize(effect);
    RwPlatformID platformID = effect->platformID;
    RwMemLittleEndian32(&platformID, 4);
    if (!_rwStreamWriteVersionedChunkHeader(stream, 0x20, size,
                                            0x36003, 0xFFFF))
        return nullptr;
    if (!_rwStreamWriteVersionedChunkHeader(stream, 1, 4,
                                            0x36003, 0xFFFF))
        return nullptr;
    if (!RwStreamWrite(stream, &platformID, 4))
        return nullptr;
    if (!_rwStringStreamWrite(effect->name, stream))
        return nullptr;
    // Callback not null-checked (quirk).
    return EffectRegEntries[effect->platformID].streamWrite(
        effect, stream);
}

// ---- stream read ---------------------------------------------

RpMTEffectDict* RpMTEffectDictStreamRead(RwStream* stream) {
    uint32 length, version;
    if (!RwStreamFindChunk(stream, 1, &length, &version))
        return nullptr;
    uint32 count;
    // Quirk: reads the chunk length into the 4-byte count.
    if (!RwStreamRead(stream, &count, length))
        return nullptr;
    RwMemNative32(&count, 4);
    RpMTEffectDict* dict = DictCreate();
    if (!dict)
        return nullptr;
    while (count-- != 0) {
        if (!RwStreamFindChunk(stream, 0x20, &length, &version))
            break;
        RpMTEffect* effect = RpMTEffectStreamRead(stream);
        if (!effect)
            break;
        AddEffect(dict, effect);
        if (effect->refCount == 0) {
            // Only reachable via the AddEffect wrap quirk.
            RpMTEffectDictRemoveEffect(effect);
            DestroyOrFree(effect);
        }
    }
    // Failure breaks with count not yet exhausted; the
    // original destroys the dict then. A completed loop
    // leaves count == UINT32_MAX (post-decrement).
    if (count != 0xFFFFFFFFu) {
        DictDestroy(dict);
        return nullptr;
    }
    return dict;
}

RpMTEffect* RpMTEffectStreamRead(RwStream* stream) {
    if (!RwStreamFindChunk(stream, 1, nullptr, nullptr))
        return nullptr;
    RwPlatformID platformID;
    if (!RwStreamRead(stream, &platformID, 4))
        return nullptr;
    RwMemNative32(&platformID, 4);
    // No bounds check (quirk).
    rpMTEffectStreamReadCallBack streamRead =
        EffectRegEntries[platformID].streamRead;
    if (!streamRead)
        return nullptr;
    char name[32];
    if (!_rwStringStreamFindAndRead(name, stream))
        return nullptr;
    uint32 length, version;
    if (!RwStreamFindChunk(stream, 3, &length, &version))
        return nullptr;
    RpMTEffect* effect =
        streamRead(stream, platformID, version, length);
    if (!effect)
        return nullptr;
    EngineFn<StrncpyFn>(0x1E8)(effect->name, name, 31);
    return effect;
}

// ---- destroy / remove / iterate ------------------------------

void RpMTEffectDestroy(RpMTEffect* effect) {
    if (--effect->refCount != 0)
        return;
    RpMTEffectDictRemoveEffect(effect);
    DestroyOrFree(effect);
}

RpMTEffect* RpMTEffectDictRemoveEffect(RpMTEffect* effect) {
    if (effect->dictLink.next) {
        RemoveLink(&effect->dictLink);
        if (--effect->refCount == 0) {
            // dictLink was not cleared, so the recursive
            // call unlinks again and wraps refCount.
            RpMTEffectDictRemoveEffect(effect);
            DestroyOrFree(effect);
        }
    }
    return effect;
}

RwBool RpMTEffectDictForAllDictionaries(
    RpMTEffectDict* (*callBack)(RpMTEffectDict* dict, void* data),
    void* data) {
    rpMTEffectGlobals* globals = Globals();
    RwLLLink* link = globals->dictList.link.next;
    while (link != &globals->dictList.link) {
        RwLLLink* next = link->next;
        if (!callBack(DictFromLink(link), data))
            break;
        link = next;
    }
    return 1;
}

const RpMTEffectDict* RpMTEffectDictForAllEffects(
    const RpMTEffectDict* dict,
    RpMTEffect* (*callBack)(RpMTEffect* effect, void* data),
    void* data) {
    RwLLLink* link = dict->effectList.link.next;
    while (link != &dict->effectList.link) {
        RwLLLink* next = link->next;
        if (!callBack(EffectFromLink(link), data))
            break;
        link = next;
    }
    return dict;
}

RpMTEffect* RpMTEffectAddRef(RpMTEffect* effect) {
    effect->refCount++;
    return effect;
}

RpMTEffect* RpMTEffectDictFindNamedEffect(
    const RpMTEffectDict* dict, const char* name) {
    for (RwLLLink* link = dict->effectList.link.next;
         link != &dict->effectList.link; link = link->next) {
        RpMTEffect* effect = EffectFromLink(link);
        if (!EngineFn<StrcmpFn>(0x210)(effect->name, name))
            return effect;
    }
    return nullptr;
}

// ---- current dict / dummy / name -----------------------------

RpMTEffectDict* RpMTEffectDictSetCurrent(RpMTEffectDict* dict) {
    Globals()->currentDict = dict;
    return dict;
}

RpMTEffectDict* RpMTEffectDictGetCurrent() {
    return Globals()->currentDict;
}

RpMTEffect* RpMTEffectCreateDummy() {
    RpMTEffect* effect = static_cast<RpMTEffect*>(
        EngineFn<MallocFn>(0x248)(sizeof(RpMTEffect)));
    if (!effect) {
        AllocError(sizeof(RpMTEffect));
        return nullptr;
    }
    // _rpMTEffectInit(effect, 0) inlined: never added to a
    // dict.
    effect->platformID = static_cast<RwPlatformID>(0);
    effect->refCount = 1;
    std::memset(effect->name, 0, sizeof(effect->name));
    effect->dictLink.next = nullptr;
    effect->dictLink.prev = nullptr;
    return effect;
}

RpMTEffect* RpMTEffectSetName(RpMTEffect* effect, char* name) {
    EngineFn<StrncpyFn>(0x1E8)(effect->name, name, 31);
    return effect;
}

RpMTEffect* RpMTEffectFind(char* name) {
    rpMTEffectGlobals* globals = Globals();
    RpMTEffect* effect = nullptr;
    if (globals->currentDict) {
        // Quirk: other dicts are not searched.
        effect = RpMTEffectDictFindNamedEffect(
            globals->currentDict, name);
    } else {
        for (RwLLLink* link = globals->dictList.link.next;
             link != &globals->dictList.link && !effect;
             link = link->next)
            effect = RpMTEffectDictFindNamedEffect(
                DictFromLink(link), name);
    }
    if (effect) {
        effect->refCount++;
        return effect;
    }
    EngineFn<StrcpyFn>(0x1E0)(globals->scratchMem, globals->path);
    EngineFn<StrncatFn>(0x1F8)(globals->scratchMem, name, 31);
    RwStream* stream = RwStreamOpen(rwSTREAMFILENAME,
                                    rwSTREAMREAD,
                                    globals->scratchMem);
    if (!stream)
        return nullptr;
    if (!RwStreamFindChunk(stream, 0x20, nullptr, nullptr)) {
        RwStreamClose(stream, nullptr);
        return nullptr;
    }
    effect = RpMTEffectStreamRead(stream);
    RwStreamClose(stream, nullptr);
    return effect;
}

const RpMTEffect* RpMTEffectWrite(const RpMTEffect* effect) {
    RwStream* stream = RwStreamOpen(rwSTREAMFILENAME,
                                    rwSTREAMWRITE, effect->name);
    if (!stream)
        return nullptr; // orig 0x259750 cbz -> epilogue, x0=0
    const RpMTEffect* result =
        RpMTEffectStreamWrite(effect, stream);
    RwStreamClose(stream, nullptr);
    return result;
}

char* RpMTEffectGetName(RpMTEffect* effect) {
    return effect->name;
}
