#include "SaveGameOverlay.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

// SaveGameOverlay implementation reversed from the locked arm64
// libGTASA.so (SHA-256 12527bfd...), disassembly 0x575BA4..
// 0x575D44, 0x57A940..0x57A9F8, 0x57D850..0x57D88C and
// 0x582370..0x582958. Status: reversed, NOT verified on device.
//
// Quirks preserved (TERAMATI):
//  - AddDataFence writes a fence unconditionally (callers gate on
//    UseDataFence); it suppresses UseDataFence around its own
//    write and restores the previous value afterwards. The fence
//    value is (uint16)(currentSaveFenceCount + DataFence) using
//    the count BEFORE incrementing it.
//  - ReadDataFence reads and discards 2 bytes; it does NOT
//    increment currentLoadFenceCount and never validates the
//    fence value. Only ResetFenceCount touches the load counter.
//  - ClassSerializeError sprintfs into a dead 128-byte stack
//    buffer and returns; nothing is printed or logged. The two
//    arguments are swapped relative to the format string: the
//    second argument fills the first %d.
//  - SaveSomeStaticSettings/LoadSomeStaticSettings write/read no
//    data fences at all, even when UseDataFence is set (unlike
//    SaveBriefs/LoadBriefs, which fence before every value).
//  - SaveBriefs: an entry with pMessage set but an empty
//    TextLabel saves only the zero length; its six numbers are
//    skipped, desyncing a reader that expects them. LoadBriefs
//    mirrors this (length < 1 clears label + pMessage only).
//    pShortMessage is neither saved nor loaded.
//  - LoadBriefs zeroes the 8-byte TextLabel, then loads `length`
//    bytes over it; a length above 8 overruns into pMessage and
//    beyond, exactly as the original (kept literal).
//  - Copy{From,To}SerializedScript copy only ScriptName (8 bytes)
//    and the 0xC8-byte tail starting at StackDepth; the fakePtr
//    fields (pNext/pPrevious/Base/PC/PCStack) are not copied.

bool UseDataFence;           // 0xC88608
int32 currentLoadFenceCount; // 0xC8860C
int32 currentSaveFenceCount; // 0xC88610
int16 DataFence = 0x4000;    // 0x88BDBE, init value TERAMATI

namespace {

// SaveValue pattern inlined throughout the original (TERAMATI):
// copy the value through malloc/free around the work-buffer
// write. The fence, when wanted, is emitted by the caller.
template <typename T>
void SaveValue(T value) {
    T* copy = static_cast<T*>(std::malloc(sizeof(T)));
    *copy = value;
    CGenericGameStorage::_SaveDataToWorkBuffer(
        copy, static_cast<int32>(sizeof(T)));
    std::free(copy);
}

void SaveFenceIfEnabled() {
    if (UseDataFence)
        AddDataFence();
}

void ReadFenceIfEnabled() {
    if (UseDataFence)
        ReadDataFence();
}

} // namespace

void ResetFenceCount() { // 0x575BA4
    currentLoadFenceCount = 0;
    currentSaveFenceCount = 0;
}

void AddDataFence() { // 0x575BC0
    bool useFence = UseDataFence;
    UseDataFence = false;
    uint16 value = static_cast<uint16>(currentSaveFenceCount + DataFence);
    currentSaveFenceCount += 1;
    uint16* copy = static_cast<uint16*>(std::malloc(2));
    *copy = value;
    CGenericGameStorage::_SaveDataToWorkBuffer(copy, 2);
    std::free(copy);
    UseDataFence = useFence;
}

void ReadDataFence() { // 0x575C38
    bool useFence = UseDataFence;
    UseDataFence = false;
    uint16 value;
    CGenericGameStorage::_LoadDataFromWorkBuffer(&value, 2);
    UseDataFence = useFence;
}

void ClassSerializeError(int32 expected, int32 actual) { // 0x575C78
    char buffer[128];
    std::sprintf(buffer,
                 "ERROR - class %d is not type %d serialize is not "
                 "this class expected",
                 actual, expected);
}

int32 GettPoolVehicleRef(CVehicle* vehicle) { // 0x575CD8
    return vehicle ? CPools::GetVehicleRef(vehicle) : -1;
}

CVehicle* GetPoolVehicle(int32 ref) { // 0x575CE8
    return ref == -1 ? nullptr : CPools::GetVehicle(ref);
}

int32 GettPoolPedRef(CPed* ped) { // 0x575CFC
    return ped ? CPools::GetPedRef(ped) : -1;
}

CPed* GetPoolPed(int32 ref) { // 0x575D0C
    return ref == -1 ? nullptr : CPools::GetPed(ref);
}

int32 GettPoolObjRef(CObject* object) { // 0x575D20
    return object ? CPools::GetObjectRef(object) : -1;
}

CObject* GetPoolObj(int32 ref) { // 0x575D30
    return ref == -1 ? nullptr : CPools::GetObject(ref);
}

void SaveSomeStaticSettings() { // 0x57A940
    SaveValue(CCarCtrl::CarDensityMultiplier);
    CGenericGameStorage::_SaveDataToWorkBuffer(
        &CCarCtrl::bAllowEmergencyServicesToBeCreated, 1);
    SaveValue(CPopulation::PedDensityMultiplier);
}

void LoadSomeStaticSettings() { // 0x57A9BC
    CGenericGameStorage::_LoadDataFromWorkBuffer(
        &CCarCtrl::CarDensityMultiplier, 4);
    CGenericGameStorage::_LoadDataFromWorkBuffer(
        &CCarCtrl::bAllowEmergencyServicesToBeCreated, 1);
    CGenericGameStorage::_LoadDataFromWorkBuffer(
        &CPopulation::PedDensityMultiplier, 4);
}

void CopyFromSerializedScript(CRunningScript* script, // 0x57D850
                              CRunningScriptSerialize& serialized) {
    std::memcpy(script->ScriptName, serialized.ScriptName, 8);
    std::memcpy(&script->StackDepth, &serialized.StackDepth, 0xC8);
}

void CopyToSerializedScript(CRunningScript* script, // 0x57D86C
                            CRunningScriptSerialize& serialized) {
    std::memcpy(serialized.ScriptName, script->ScriptName, 8);
    std::memcpy(&serialized.StackDepth, &script->StackDepth, 0xC8);
}

void SaveBriefs() { // 0x582370
    for (CPreviousMessage& brief : CMessages::PreviousBriefs) {
        if (!brief.pMessage) {
            SaveFenceIfEnabled();
            SaveValue<int32>(0);
            continue;
        }
        int32 length = static_cast<int32>(std::strlen(brief.TextLabel));
        SaveFenceIfEnabled();
        SaveValue(length);
        if (length == 0)
            continue;
        SaveFenceIfEnabled();
        CGenericGameStorage::_SaveDataToWorkBuffer(brief.TextLabel, length);
        SaveFenceIfEnabled();
        SaveValue(brief.NumberToInsert);
        SaveFenceIfEnabled();
        SaveValue(brief.NumberToInsert2);
        SaveFenceIfEnabled();
        SaveValue(brief.NumberToInsert3);
        SaveFenceIfEnabled();
        SaveValue(brief.NumberToInsert4);
        SaveFenceIfEnabled();
        SaveValue(brief.NumberToInsert5);
        SaveFenceIfEnabled();
        SaveValue(brief.NumberToInsert6);
    }
}

void LoadBriefs() { // 0x582780
    for (CPreviousMessage& brief : CMessages::PreviousBriefs) {
        ReadFenceIfEnabled();
        int32 length;
        CGenericGameStorage::_LoadDataFromWorkBuffer(&length, 4);
        if (length < 1) {
            brief.TextLabel[0] = '\0';
            brief.pMessage = nullptr;
            continue;
        }
        std::memset(brief.TextLabel, 0, 8);
        ReadFenceIfEnabled();
        CGenericGameStorage::_LoadDataFromWorkBuffer(brief.TextLabel, length);
        brief.pMessage = TheText.Get(brief.TextLabel);
        ReadFenceIfEnabled();
        CGenericGameStorage::_LoadDataFromWorkBuffer(&brief.NumberToInsert, 4);
        ReadFenceIfEnabled();
        CGenericGameStorage::_LoadDataFromWorkBuffer(&brief.NumberToInsert2, 4);
        ReadFenceIfEnabled();
        CGenericGameStorage::_LoadDataFromWorkBuffer(&brief.NumberToInsert3, 4);
        ReadFenceIfEnabled();
        CGenericGameStorage::_LoadDataFromWorkBuffer(&brief.NumberToInsert4, 4);
        ReadFenceIfEnabled();
        CGenericGameStorage::_LoadDataFromWorkBuffer(&brief.NumberToInsert5, 4);
        ReadFenceIfEnabled();
        CGenericGameStorage::_LoadDataFromWorkBuffer(&brief.NumberToInsert6, 4);
    }
}
