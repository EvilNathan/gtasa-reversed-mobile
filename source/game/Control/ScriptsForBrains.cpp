// CScriptsForBrains reimplementation from the arm64 disassembly
// of the locked target build (0x3F91C8..0x3F9D20, Control/
// script10.cpp). Status: reversed, NOT verified on device.
// Claims TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
// Quirks of the original are kept and noted inline.
//
// Externals are asm-labelled declarations carrying the original
// mangled name, so placeholder classes in other repo headers
// cannot collide. CEntity/CPed/CObject fields are reached by
// raw offset (offsets TERAMATI in this disassembly, matching
// Core/Entity.h, Peds/Ped.h, Objects/Object.h).

#include "ScriptsForBrains.h"

#include <cmath>
#include <cstdlib>
#include <cstring>
#include <strings.h>

#define EXT(ret, name, mangled, args) \
    extern ret name args __asm__(mangled)
#define EXTV(type, name, mangled) extern type name __asm__(mangled)

// ---- externals (original mangled names) ----
// CTheScripts::StreamedScripts (0x9F6DC0, 3288 bytes; entries of
// 0x28 with a refcount byte at +0x08, TERAMATI here).
EXTV(uint8, StreamedScriptsRaw[], "_ZN11CTheScripts15StreamedScriptsE");
// CTheScripts::EntitiesWaitingForScriptBrain (0x9F7A98, 150
// entries of 0x10: entity +0x00, brainIndex int16 +0x08).
EXTV(uint8, WaitingRaw[],
     "_ZN11CTheScripts29EntitiesWaitingForScriptBrainE");
// CStreaming::ms_aInfoForModel (0x8F2184, entries of 0x14,
// m_status byte at +0x10; streamed-script model ids start at
// 26230 = 0x6676).
EXTV(uint8, InfoForModel[], "_ZN10CStreaming16ms_aInfoForModelE");
EXTV(void*, PedPool, "_ZN6CPools11ms_pPedPoolE");
EXTV(void*, ObjectPool, "_ZN6CPools14ms_pObjectPoolE");
EXTV(uint8, IsMissionLoad, "IsMissionLoad");
EXT(void, RequestModel, "_ZN10CStreaming12RequestModelEii",
    (int32 model, int32 flags));
EXT(void, RegisterReference, "_ZN7CEntity17RegisterReferenceEPPS_",
    (CEntity* entity, CEntity** ref));
EXT(void, CleanUpOldReference, "_ZN7CEntity19CleanUpOldReferenceEPPS_",
    (CEntity* entity, CEntity** ref));
// CStreamedScripts::StartNewStreamedScript(int) -> CRunningScript*
// (class not yet reversed; only the returned fields at +0x6C,
// +0x70 and +0x119 are touched here).
EXT(uint8*, StartNewStreamedScript,
    "_ZN16CStreamedScripts22StartNewStreamedScriptEi",
    (void* self, int32 index));

namespace {

// Raw field access by byte offset.
template <typename T>
T& At(const void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(
        reinterpret_cast<std::uintptr_t>(base) + offset);
}

// Entity offsets (TERAMATI in this disassembly).
constexpr std::size_t kEntityPos = 0x08;      // CVector (no matrix)
constexpr std::size_t kEntityMatrix = 0x18;   // CMatrix*, pos at +0x30
constexpr std::size_t kEntityModelIndex = 0x32; // int16
constexpr std::size_t kObjectFlags = 0x1A4;   // uint32, ScriptBrainStatus
                                               // in bits 20..21
constexpr std::size_t kObjectBrainToLoad = 0x1D4; // int16
constexpr std::size_t kPedFlagsHi = 0x58C;    // uint64 half of CPedFlags:
                                               // bit23 bHasAScriptBrain,
                                               // bit24 bWaitingForScriptBrain
constexpr std::size_t kPedBrainToLoad = 0x97C; // int16

constexpr int32 kStreamedScriptModelBase = 26230; // 0x6676
constexpr int32 kPedStride = 0x9C8;    // sizeof(CCopPed), Pools.cpp
constexpr int32 kObjectStride = 0x220; // sizeof(CCutsceneObject)

struct WaitingEntry {
    CEntity* entity;   // 0x00
    int16 brainIndex;  // 0x08
    uint16 _padA;
    uint32 _padC;
};
VALIDATE_SIZE(WaitingEntry, 0x10);

WaitingEntry* Waiting() {
    return reinterpret_cast<WaitingEntry*>(WaitingRaw);
}

// CTheScripts::AddToWaitingForScriptBrainArray inlined at both
// call sites here (standalone body 0x3F96A4, reversed in
// Scripts/TheScripts.cpp). quirk: remembers the LAST empty
// slot, not the first; an already-listed entity is skipped.
void AddToWaiting(CEntity* entity, int16 brainIndex) {
    int32 slot = -1;
    for (int32 i = 0; i < 150; ++i) {
        if (Waiting()[i].entity == entity)
            return;
        if (!Waiting()[i].entity)
            slot = i;
    }
    if (slot < 0)
        return;
    Waiting()[slot].entity = entity;
    RegisterReference(entity, &Waiting()[slot].entity);
    Waiting()[slot].brainIndex = brainIndex;
}

// CPool<T,U>::GetRef inlined (storage +0x00, flag bytes +0x08):
// handle = (index << 8) | flag byte. No bounds check (quirk).
int32 PoolHandle(void* pool, int32 stride, const void* object) {
    const uint8* storage = At<const uint8*>(pool, 0x00);
    const uint8* flags = At<const uint8*>(pool, 0x08);
    int32 index = static_cast<int32>(
        (static_cast<const uint8*>(object) - storage) / stride);
    return (index << 8) | flags[index];
}

uint8 StreamingStatus(int16 streamedScriptIndex) {
    return InfoForModel[(streamedScriptIndex +
                         kStreamedScriptModelBase) *
                            0x14 +
                        0x10];
}

} // namespace

CScriptsForBrains::CScriptsForBrains() { // 0x3F91C8, body == Init
    Init();
}

void CScriptsForBrains::Init() { // 0x3F9200
    for (auto& brain : ScriptBrainArray) {
        brain.StreamedScriptIndex = -1;
        brain.TypeOfBrain = -1;
        brain.ObjectGroupingID = -1;
        brain.bBrainActive = 1;
        // quirk: _pad5[3] is never written, here or anywhere.
        brain.ObjectBrainActivationRange = 5.0f;
        brain.RandomPedData.PedModelOrPedGeneratorIndex = 0;
        brain.RandomPedData.PercentageChance = 0;
        brain.RandomPedData.Pad = 0;
    }
}

void CScriptsForBrains::SwitchAllObjectBrainsWithThisID(
    int8 id, bool on) { // 0x3F9238
    if (id < 0)
        return;
    for (auto& brain : ScriptBrainArray) {
        if (static_cast<uint8>(brain.ObjectGroupingID) ==
            static_cast<uint8>(id))
            brain.bBrainActive = on ? 1 : 0;
    }
}

void CScriptsForBrains::AddNewScriptBrain(
    int16 streamedScriptIndex, int16 pedModelOrGeneratorIndex,
    uint16 percentageChance, int8 typeOfBrain, int8 objectGroupingID,
    float activationRange) { // 0x3F926C
    for (auto& brain : ScriptBrainArray) {
        if (brain.StreamedScriptIndex != -1)
            continue;
        brain.StreamedScriptIndex = streamedScriptIndex;
        brain.RandomPedData.PedModelOrPedGeneratorIndex =
            pedModelOrGeneratorIndex;
        brain.RandomPedData.PercentageChance = percentageChance;
        brain.TypeOfBrain = typeOfBrain;
        brain.ObjectGroupingID = objectGroupingID;
        brain.bBrainActive = 1;
        // fcmp/fcsel le: also catches NaN, hence !(x > 0).
        brain.ObjectBrainActivationRange =
            activationRange > 0.0f ? activationRange : 5.0f;
        return;
    }
    // quirk: full array silently drops the brain.
}

void CScriptsForBrains::AddNewStreamedScriptBrainForCodeUse(
    int16 streamedScriptIndex, char* scriptName,
    int8 typeOfBrain) { // 0x3F92EC
    for (auto& brain : ScriptBrainArray) {
        if (brain.StreamedScriptIndex != -1)
            continue;
        brain.StreamedScriptIndex = streamedScriptIndex;
        // quirk: unbounded strcpy into ScriptName[8].
        std::strcpy(brain.ScriptName, scriptName);
        brain.TypeOfBrain = typeOfBrain;
        brain.ObjectGroupingID = -1;
        brain.bBrainActive = 1;
        brain.ObjectBrainActivationRange = 5.0f;
        return;
    }
}

void CScriptsForBrains::CheckIfNewEntityNeedsScript(
    CEntity* entity, int8 typeOfBrain,
    CPedGenerator* pedGenerator) { // 0x3F9378
    (void)pedGenerator; // quirk: parameter never read
    if (typeOfBrain != 0) {
        // Object already has / waits for a brain (status != 0).
        if (At<uint8>(entity, kObjectFlags + 2) & 0x30)
            return;
    } else {
        // Ped bHasAScriptBrain | bWaitingForScriptBrainToLoad.
        if (At<uint16>(entity, 0x58E) & 0x180)
            return;
    }
    for (int32 i = 0; i < 70; ++i) {
        const auto& brain = ScriptBrainArray[i];
        // quirk: no StreamedScriptIndex/bBrainActive check, so
        // empty (-1) slots can match type -1 / model 0.
        if (static_cast<uint8>(brain.TypeOfBrain) !=
                static_cast<uint8>(typeOfBrain) ||
            static_cast<uint16>(
                brain.RandomPedData.PedModelOrPedGeneratorIndex) !=
                At<uint16>(entity, kEntityModelIndex))
            continue;
        // (rand() & 0xFFFF) * (1/65536) * 100, truncated.
        int32 percent = static_cast<int32>(
            static_cast<float>(std::rand() & 0xFFFF) *
            1.52587890625e-05f * 100.0f);
        if (percent < brain.RandomPedData.PercentageChance) {
            StartOrRequestNewStreamedScriptBrain(
                static_cast<uint8>(i), entity, typeOfBrain, 1);
            return;
        }
    }
}

void CScriptsForBrains::StartOrRequestNewStreamedScriptBrain(
    uint8 index, CEntity* entity, int8 typeOfBrain,
    Bool8 flag) { // 0x3F946C
    if (flag) {
        if (!ScriptBrainArray[index].bBrainActive)
            return;
        switch (typeOfBrain) {
        case PED_STREAMED:
        case CODE_PED:
            if (At<uint16>(entity, 0x58E) & 0x180)
                return;
            break;
        case OBJECT_STREAMED:
        case CODE_OBJECT:
            if (At<uint8>(entity, kObjectFlags + 2) & 0x30)
                return;
            break;
        default: // PED_GENERATOR_STREAMED, CODE_ATTRACTOR_PED, other
            break;
        }
    }
    if (typeOfBrain == OBJECT_STREAMED) {
        uint32& flags = At<uint32>(entity, kObjectFlags);
        if (flag) {
            // ScriptBrainStatus = 1 (not loaded).
            flags = (flags & ~0x300000u) | 0x100000u;
            At<int16>(entity, kObjectBrainToLoad) = index;
            AddToWaiting(entity, index);
        } else {
            // ScriptBrainStatus = 2 (waiting to load).
            flags = (flags & ~0x300000u) | 0x200000u;
        }
    }
    int16 streamedScriptIndex =
        ScriptBrainArray[index].StreamedScriptIndex;
    if (StreamingStatus(streamedScriptIndex) == 1) {
        StartNewStreamedScriptBrain(index, entity, 0);
        return;
    }
    RequestModel(streamedScriptIndex + kStreamedScriptModelBase, 4);
    // quirk TERAMATI: mask 0x19 covers types 0, 3 and 4, so a
    // CODE_OBJECT brain also takes the ped waiting path below;
    // type 5 (attractor) and out-of-range types never wait.
    if (static_cast<uint32>(typeOfBrain) <= 4 &&
        ((1u << typeOfBrain) & 0x19u) && flag) {
        At<int16>(entity, kPedBrainToLoad) = index;
        At<uint64>(entity, kPedFlagsHi) |= uint64(1) << 24;
        AddToWaiting(entity, index);
    }
}

void CScriptsForBrains::StartNewStreamedScriptBrain(
    uint8 index, CEntity* entity, Bool8 flag) { // 0x3F9718
    const auto& brain = ScriptBrainArray[index];
    uint8* script = StartNewStreamedScript(
        StreamedScriptsRaw, brain.StreamedScriptIndex);
    // CRunningScript fields: streamed brain type at +0x119,
    // entity pool handle at +0x6C, attractor flag at +0x70.
    At<uint8>(script, 0x119) = static_cast<uint8>(brain.TypeOfBrain);
    int8 type = brain.TypeOfBrain;
    if (static_cast<uint32>(type) > 5)
        return;
    if ((1u << type) & 0x29u) { // PED_STREAMED/CODE_PED/CODE_ATTRACTOR_PED
        At<int32>(script, 0x6C) =
            PoolHandle(PedPool, kPedStride, entity);
        At<uint64>(entity, kPedFlagsHi) |= uint64(1) << 23;
        if (type == CODE_ATTRACTOR_PED)
            At<int32>(script, 0x70) = flag;
        At<uint64>(entity, kPedFlagsHi) &= ~(uint64(1) << 24);
        // RemoveFromWaitingForScriptBrainArray inlined
        // (standalone body 0x3F98B8): brainIndex compared as
        // uint16 against the ped's, unless IsMissionLoad.
        uint16 brainToLoad = At<uint16>(entity, kPedBrainToLoad);
        for (int32 i = 0; i < 150; ++i) {
            WaitingEntry& entry = Waiting()[i];
            if (entry.entity != entity)
                continue;
            if (!IsMissionLoad &&
                static_cast<uint16>(entry.brainIndex) != brainToLoad)
                continue;
            CleanUpOldReference(entity, &entry.entity);
            entry.entity = nullptr;
            entry.brainIndex = -1;
        }
        At<int16>(entity, kPedBrainToLoad) = -1;
    } else if ((1u << type) & 0x12u) { // OBJECT_STREAMED/CODE_OBJECT
        At<int32>(script, 0x6C) =
            PoolHandle(ObjectPool, kObjectStride, entity);
        // ScriptBrainStatus = 3 (running); OR, not clear+set
        // (quirk: bits outside 20..21 are untouched either way).
        At<uint32>(entity, kObjectFlags) |= 0x300000u;
    }
    // quirk: PED_GENERATOR_STREAMED starts the script and does
    // nothing else.
}

int16 CScriptsForBrains::GetIndexOfScriptBrainWithThisName(
    const char* name, int8 typeOfBrain) { // 0x3F994C
    for (int32 i = 0; i < 70; ++i) {
        const auto& brain = ScriptBrainArray[i];
        // strcasecmp, not strcmp (PLT TERAMATI): name match is
        // case-insensitive. quirk: an 8-char ScriptName has no
        // NUL inside the union, so the compare reads past it.
        if (static_cast<uint8>(brain.TypeOfBrain) ==
                static_cast<uint8>(typeOfBrain) &&
            strcasecmp(brain.ScriptName, name) == 0)
            return static_cast<int16>(i);
    }
    return -1;
}

void CScriptsForBrains::
    StartOrRequestNewStreamedScriptBrainWithThisName(
        const char* name, CEntity* entity,
        int8 typeOfBrain) { // 0x3F99B0
    // GetIndexOfScriptBrainWithThisName inlined.
    int16 index = GetIndexOfScriptBrainWithThisName(name, typeOfBrain);
    if (index >= 0)
        StartOrRequestNewStreamedScriptBrain(
            static_cast<uint8>(index), entity, typeOfBrain, 1);
}

void CScriptsForBrains::RequestAttractorScriptBrainWithThisName(
    const char* name) { // 0x3F9A44
    int16 index =
        GetIndexOfScriptBrainWithThisName(name, CODE_ATTRACTOR_PED);
    if (index < 0)
        return;
    int16 streamedScriptIndex =
        ScriptBrainArray[index].StreamedScriptIndex;
    if (StreamingStatus(streamedScriptIndex) != 1)
        RequestModel(streamedScriptIndex + kStreamedScriptModelBase,
                     16);
    // Refcount is bumped whether it was loaded or just requested.
    StreamedScriptsRaw[streamedScriptIndex * 0x28 + 0x08]++;
}

void CScriptsForBrains::
    MarkAttractorScriptBrainWithThisNameAsNoLongerNeeded(
        const char* name) { // 0x3F9AFC
    int16 index =
        GetIndexOfScriptBrainWithThisName(name, CODE_ATTRACTOR_PED);
    if (index < 0)
        return;
    uint8& refCount = StreamedScriptsRaw[
        ScriptBrainArray[index].StreamedScriptIndex * 0x28 + 0x08];
    if (refCount)
        refCount--;
}

Bool8 CScriptsForBrains::HasAttractorScriptBrainWithThisNameLoaded(
    const char* name) { // 0x3F9B7C
    int16 index =
        GetIndexOfScriptBrainWithThisName(name, CODE_ATTRACTOR_PED);
    if (index < 0)
        return 0;
    // The disassembly folds the model base into the offset
    // (index*0x14 + 0x80148 == (26230+index)*0x14 + 0x10), the
    // same m_status byte as everywhere else here.
    return StreamingStatus(
               ScriptBrainArray[index].StreamedScriptIndex) == 1
               ? 1
               : 0;
}

void CScriptsForBrains::StartAttractorScriptBrainWithThisName(
    const char* name, CEntity* entity, Bool8 flag) { // 0x3F9C08
    if (At<uint16>(entity, 0x58E) & 0x180)
        return;
    int16 index =
        GetIndexOfScriptBrainWithThisName(name, CODE_ATTRACTOR_PED);
    if (index >= 0)
        StartNewStreamedScriptBrain(static_cast<uint8>(index), entity,
                                    flag);
}

Bool8 CScriptsForBrains::IsObjectWithinBrainActivationRange(
    CObject* object, const CVector& pos) { // 0x3F9CA4
    // quirk: no bounds check on the brain index, no
    // bBrainActive check.
    const auto& brain =
        ScriptBrainArray[At<int16>(object, kObjectBrainToLoad)];
    if (brain.TypeOfBrain != OBJECT_STREAMED)
        return 0;
    const void* matrix = At<const void*>(object, kEntityMatrix);
    const CVector& objectPos =
        matrix ? At<const CVector>(matrix, 0x30)
               : At<const CVector>(object, kEntityPos);
    float dx = pos.x - objectPos.x;
    float dy = pos.y - objectPos.y;
    float dz = pos.z - objectPos.z;
    float dist = std::sqrt(dx * dx + dy * dy + dz * dz);
    return dist < brain.ObjectBrainActivationRange ? 1 : 0;
}
