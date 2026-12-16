// CScriptResourceManager — reversed from libGTASA.so arm64
// disassembly (locked build, SHA-256 12527bfd...).
// Status: reversed, NOT verified on device. Quirks of the original
// are preserved and marked "quirk". External classes are declared
// minimally below with their original mangled names (same convention
// as StreamedScripts.cpp; TheScripts.h cannot be included here
// because its placeholder CRunningScript conflicts with the
// canonical RunningScript.h). Coordinator dedupes these against
// TheScripts.h / Core/Streaming.h / Core/GenericGameStorage.h /
// ModelInfo/ModelInfo.h.
#include "ScriptResourceManager.h"

#include <cstdlib>
#include <cstring>

class CTheScripts {
public:
    static CRunningScript ScriptsArray[96]; // 0x99AE28
    static int32 GetScriptIndexFromPointer(CRunningScript* script);
};

class CStreaming {
public:
    static void RequestModel(int32 model, int32 flags);       // 0x3949E0
    static void RequestSpecialChar(int32 model, const char* name,
                                   int32 flags);              // 0x39B2A0
    static void LoadAllRequestedModels(bool bPriorityOnly);   // 0x396B28
};

class CGenericGameStorage {
public:
    static bool _SaveDataToWorkBuffer(void* data, int32 size); // 0x575490
    static bool _LoadDataFromWorkBuffer(void* data, int32 size); // 0x575588
};

class CModelInfo {
public:
    // CBaseModelInfo*[20000] @ 0xB666E0; model name char[21] at +0x0C
    // (ModelInfo/BaseModelInfo.h m_modelName, TERAMATI).
    static void* ms_modelInfoPtrs[20000];
};

// Unmangled global @ 0xC885F6; byte, tested for != 0 (TERAMATI).
extern uint8 SaveStreamedScripts;

namespace {

// Original Save writes every scalar through malloc+copy+save+free
// (TERAMATI); the special-char name bytes are saved in place.
template <typename T>
void SaveValue(T value) {
    void* buf = std::malloc(sizeof(T));
    *static_cast<T*>(buf) = value;
    CGenericGameStorage::_SaveDataToWorkBuffer(
        buf, static_cast<int32>(sizeof(T)));
    std::free(buf);
}

template <typename T>
T LoadValue() {
    T value;
    CGenericGameStorage::_LoadDataFromWorkBuffer(
        &value, static_cast<int32>(sizeof(T)));
    return value;
}

// Save predicate (TERAMATI): entry used, and either the owning
// script is not a streamed script or streamed scripts are being
// saved. "Streamed" matches CTheScripts::Save's IsStreamedScript:
// bIsThisAStreamedScript (+0x117) set, or ScriptBrainType (+0x119)
// != 0xFF. A null script pointer with a non-zero type dereferences
// null, as in the original.
bool ShouldSave(const CScriptResourceManager::tScriptResource& r,
                uint8 saveStreamedScripts) {
    if (r.m_nType == 0)
        return false;
    const CRunningScript* s = r.m_pRunningScript;
    const bool streamed =
        s->bIsThisAStreamedScript != 0 ||
        static_cast<uint8>(s->ScriptBrainType) != 0xFF;
    return !streamed || saveStreamedScripts != 0;
}

} // namespace

// 0x3FF5AC
void CScriptResourceManager::Initialise() {
    for (auto& r : m_resources) {
        r.m_nModelId = -1;
        r.m_nType = 0;
        r.m_pRunningScript = nullptr;
    }
}

// 0x3FF5D4
void CScriptResourceManager::AddToResourceManager(int32 modelId,
                                                  uint32 type,
                                                  CRunningScript* script) {
    int32 freeSlot = -1;
    for (int32 i = 0; i < 75; ++i) {
        const auto& r = m_resources[i];
        // Type compared as full uint32 against the zero-extended
        // uint16 field: type > 0xFFFF never matches a duplicate
        // (TERAMATI), and is truncated on store below.
        if (r.m_nModelId == modelId && r.m_nType == type &&
            r.m_pRunningScript == script)
            return; // already registered
        if (r.m_nType == 0)
            freeSlot = i; // quirk: LAST free slot wins, not first
    }
    if (freeSlot == -1)
        return; // table full: silently dropped
    auto& r = m_resources[freeSlot];
    r.m_nModelId = modelId;
    r.m_nType = static_cast<uint16>(type);
    r.m_pRunningScript = script;
}

// 0x3FF63C
bool CScriptResourceManager::RemoveFromResourceManager(
    int32 modelId, uint32 type, CRunningScript* script) {
    int32 found = -1;
    int32 others = 0;
    for (int32 i = 0; i < 75; ++i) {
        const auto& r = m_resources[i];
        if (r.m_nModelId != modelId || r.m_nType != type)
            continue;
        if (r.m_pRunningScript == script)
            found = i; // quirk: only the LAST exact duplicate clears
        else
            ++others;
    }
    if (found != -1) {
        auto& r = m_resources[found];
        r.m_nModelId = -1;
        r.m_nType = 0;
        r.m_pRunningScript = nullptr;
    }
    // quirk: true even when nothing matched, as long as no other
    // script holds the same model+type (i.e. resource now unused).
    return others == 0;
}

// 0x3FF6B0
bool CScriptResourceManager::HasResourceBeenRequested(int32 modelId,
                                                      uint32 type) {
    for (const auto& r : m_resources) {
        if (r.m_nModelId == modelId && r.m_nType == type)
            return true;
    }
    return false;
}

// 0x57D4F0
void CScriptResourceManager::Save() {
    // quirk: SaveStreamedScripts is sampled once for the count pass
    // but re-read per entry in the write pass (TERAMATI).
    const uint8 saveStreamed = SaveStreamedScripts;
    int32 count = 0;
    for (const auto& r : m_resources) {
        if (ShouldSave(r, saveStreamed))
            ++count;
    }
    SaveValue<uint16>(static_cast<uint16>(count));
    if (static_cast<uint16>(count) == 0)
        return;
    for (int32 i = 0; i < 75; ++i) {
        const auto& r = m_resources[i];
        if (!ShouldSave(r, SaveStreamedScripts))
            continue;
        SaveValue<uint16>(static_cast<uint16>(i));
        SaveValue<uint16>(static_cast<uint16>(
            CTheScripts::GetScriptIndexFromPointer(r.m_pRunningScript)));
        SaveValue<int32>(r.m_nModelId);
        SaveValue<uint16>(r.m_nType);
        // Special characters (type 2, models 290..299) also store
        // the model name so Load can re-request them by name.
        if (r.m_nType == 2 &&
            static_cast<uint32>(r.m_nModelId - 290) <= 9) {
            const char* name =
                static_cast<const char*>(
                    CModelInfo::ms_modelInfoPtrs[r.m_nModelId]) +
                0xC;
            const int32 len =
                static_cast<int32>(std::strlen(name)) + 1;
            SaveValue<int32>(len);
            CGenericGameStorage::_SaveDataToWorkBuffer(
                const_cast<char*>(name), len);
        }
    }
}

// 0x57D6D0
void CScriptResourceManager::Load() {
    // quirk: no Initialise() first — slots absent from the save
    // keep whatever they held (TERAMATI). Slot/script indices from
    // the file are used unchecked.
    const uint16 count = LoadValue<uint16>();
    for (uint16 i = 0; i < count; ++i) {
        const uint16 slot = LoadValue<uint16>();
        const uint16 scriptIndex = LoadValue<uint16>();
        auto& r = m_resources[slot];
        r.m_pRunningScript = &CTheScripts::ScriptsArray[scriptIndex];
        CGenericGameStorage::_LoadDataFromWorkBuffer(&r.m_nModelId, 4);
        CGenericGameStorage::_LoadDataFromWorkBuffer(&r.m_nType, 2);
        if (r.m_nType == 2) {
            if (static_cast<uint32>(r.m_nModelId - 290) <= 9) {
                char name[64] = {};
                const int32 len = LoadValue<int32>();
                // quirk: len unchecked against the 64-byte buffer.
                CGenericGameStorage::_LoadDataFromWorkBuffer(name, len);
                CStreaming::RequestSpecialChar(r.m_nModelId - 290, name,
                                              12);
            } else {
                CStreaming::RequestModel(r.m_nModelId, 12);
            }
        } else if (r.m_nType == 1) {
            // INFERENSI: type 1 = TXD, requested at model+25575.
            CStreaming::RequestModel(r.m_nModelId + 25575, 4);
        }
    }
    CStreaming::LoadAllRequestedModels(false);
}
