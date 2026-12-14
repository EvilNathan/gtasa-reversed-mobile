// CDecisionMakerTypes bodies — see DecisionMakerTypes.h.
// Addresses are the locked arm64 build (SHA-256
// 12527bfd...c6af11); status reversed, not verified. TERAMATI
// unless marked INFERENSI / BELUM TERBUKTI.
//
// CPed fields are reached by DWARF offset (cf. Peds/Ped.h,
// Peds/PedIntelligence.h) so this TU stays free of that layout:
//   CPed +0x538 m_pPedIntelligence, +0x548 CharCreatedBy,
//   +0x728 m_pPedStats (m_iDefaultDecisionMaker int8 at +0x32).
//   CPedIntelligence +0x160 m_iDecisionMakerType, +0x164
//   m_iDecisionMakerTypeInGroup, +0x170 m_iMaxNumFriendsToInform,
//   +0x174 m_fMaxInformFriendDistance.
// Ped pool storage stride is 0x9C8 (sizeof CCopPed, TERAMATI
// from the RemoveDecisionMaker loop arithmetic).

#include "DecisionMakerTypes.h"

#include "../Core/FileMgr.h"
#include "../Core/GenericGameStorage.h"
#include "../Core/Pools.h"
#include "../Scripts/TheScripts.h"
#include "PedGroups.h"

#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>

// Externals of the still-unmapped CDecisionMakerTypesFileLoader
// and CMissionCleanup classes, asm-labelled with the original
// mangled names (no canonical header defines them yet).
void DecisionMakerTypesFileLoader_GetPedDMName(int32, char*)
    asm("_ZN29CDecisionMakerTypesFileLoader12GetPedDMNameEiPc");
int32 DecisionMakerTypesFileLoader_LoadDecisionMaker(
    const char*, uint8, uint8, int32)
    asm("_ZN29CDecisionMakerTypesFileLoader17LoadDecisionMakerEPKchhi");
void MissionCleanup_AddEntityToList(void*, int32, uint8)
    asm("_ZN15CMissionCleanup15AddEntityToListEih");

bool CDecisionMakerTypes::m_bIsActive[20];
uint16 CDecisionMakerTypes::ScriptReferenceIndex[20];
uint8 CDecisionMakerTypes::m_types[20];
CDecisionMakerTypes* CDecisionMakerTypes::m_pPedDecisionTypes;

namespace {

template <typename T>
T& At(void* base, std::ptrdiff_t offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
template <typename T>
const T& At(const void* base, std::ptrdiff_t offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}

// Maker for a ped decision type: -2 player default, -1 mission
// default when CharCreatedBy == 2 else random default, anything
// else indexes m_decisionMakers unchecked (quirk TERAMATI).
const CDecisionMaker& PedMaker(const CDecisionMakerTypes& types,
                               const CPed& ped, int32 type) {
    if (type == CDecisionMakerTypes::PLAYER_DECISION_MAKER)
        return types.m_defaultPlayerPedDecisionMaker;
    if (type == CDecisionMakerTypes::DEFAULT_DECISION_MAKER) {
        return At<uint8>(&ped, 0x548) == 2
                   ? types.m_defaultMissionPedDecisionMaker
                   : types.m_defaultRandomPedDecisionMaker;
    }
    return types.m_decisionMakers[type];
}

// Slot range by the Bool8 flag: false -> 0..14, true -> 15..19
// (TERAMATI; which range is "mission" is INFERENSI).
void SlotRange(uint8 flag, int32& first, int32& last) {
    first = flag ? 15 : 0;
    last = flag ? 20 : 15;
}

// Copy all 41 decisions one by one through
// CDecision::operator=, exactly as the original loop does.
void CopyMaker(CDecisionMaker& dst, const CDecisionMaker& src) {
    for (int32 i = 0; i < 41; ++i)
        dst.m_decisions[i] = src.m_decisions[i];
}

} // namespace

// 0x3F850C — count zeroed first, then the 20 makers and the 5
// defaults are constructed (member order), m_eventIndices is
// left untouched, and only then the statics are reset:
// m_bIsActive/m_types cleared, ScriptReferenceIndex all 1.
CDecisionMakerTypes::CDecisionMakerTypes()
    : m_iNoOfDecisionMakers(0) {
    std::memset(m_bIsActive, 0, sizeof(m_bIsActive));
    std::memset(m_types, 0, sizeof(m_types));
    for (int32 i = 0; i < 20; ++i)
        ScriptReferenceIndex[i] = 1;
}

// 0x560BA4 — `this` is unused; indices are zeroed (0x180 bytes)
// and filled from the event file: each non-empty line
// "%s %d" maps event id -> running counter. No bounds check on
// the id and the sscanf result is ignored (quirks TERAMATI).
void CDecisionMakerTypes::LoadEventIndices(int32* indices,
                                           const char* fileName) {
    std::memset(indices, 0, 0x180);
    CFileMgr::SetDir("");
    CFileMgr::SetDir("data\\decision\\");
    const unsigned long long file =
        CFileMgr::OpenFile(fileName, "r");
    CFileMgr::SetDir("");

    char line[256];
    int32 index = 0;
    while (CFileMgr::ReadLine(file, line, 256)) {
        if (line[0] != '\n' && line[0] != '\0') {
            char name[256];
            int32 eventId;
            std::sscanf(line, "%s %d", name, &eventId);
            indices[eventId] = index++;
        }
    }
    CFileMgr::CloseFile(file);
}

// 0x57B45C — `this` is unused; everything goes through the
// statics and m_pPedDecisionTypes. ScriptReferenceIndex and
// the whole object are heap-copied before writing (quirk
// TERAMATI, malloc/free pairs). Return values ignored.
void CDecisionMakerTypes::Save() {
    CGenericGameStorage::_SaveDataToWorkBuffer(m_bIsActive, 20);

    void* scriptRefs = std::malloc(0x28);
    std::memcpy(scriptRefs, ScriptReferenceIndex, 0x28);
    CGenericGameStorage::_SaveDataToWorkBuffer(scriptRefs, 0x28);
    std::free(scriptRefs);

    CGenericGameStorage::_SaveDataToWorkBuffer(m_types, 20);

    void* object = std::malloc(0xF1C0);
    std::memcpy(object, m_pPedDecisionTypes, 0xF1C0);
    CGenericGameStorage::_SaveDataToWorkBuffer(object, 0xF1C0);
    std::free(object);
}

// 0x57C3AC — mirror of Save, then every active slot >= 15 is
// reloaded from its ped decision file and registered with the
// mission cleanup (TERAMATI; GetPedDMName even for group-typed
// slots, load result ignored).
void CDecisionMakerTypes::Load() {
    CGenericGameStorage::_LoadDataFromWorkBuffer(m_bIsActive, 20);
    CGenericGameStorage::_LoadDataFromWorkBuffer(
        ScriptReferenceIndex, 0x28);
    CGenericGameStorage::_LoadDataFromWorkBuffer(m_types, 20);
    CGenericGameStorage::_LoadDataFromWorkBuffer(
        m_pPedDecisionTypes, 0xF1C0);

    for (int32 i = 0; i < 20; ++i) {
        if (i >= 15 && m_bIsActive[i]) {
            const int32 index =
                CTheScripts::GetUniqueScriptThingIndex(i, 7);
            char name[256];
            DecisionMakerTypesFileLoader_GetPedDMName(i - 15, name);
            DecisionMakerTypesFileLoader_LoadDecisionMaker(
                name, m_types[i], 1, i);
            MissionCleanup_AddEntityToList(
                CTheScripts::MissionCleanUp, index, 9);
        }
    }
}

// 0x5B8524 — true when any listed event's decision has a task
// other than 200 (CDecision::HasResponse inlined). The maker
// is the ped's m_iDecisionMakerType (never the in-group one).
bool CDecisionMakerTypes::HasResponse(const CPed& ped,
                                      const int32* events,
                                      int32 count) const {
    if (count < 1)
        return false;
    const void* intelligence = At<void* const>(&ped, 0x538);
    const int32 type = At<int32>(intelligence, 0x160);
    const CDecisionMaker& maker = PedMaker(*this, ped, type);
    for (int32 i = 0; i < count; ++i) {
        const CDecision& decision =
            maker.m_decisions[m_eventIndices[events[i]]];
        for (int32 j = 0; j < 6; ++j) {
            if (decision.m_tasks[j] != 200)
                return true;
        }
    }
    return false;
}

// 0x5B9E74
void CDecisionMakerTypes::LoadEventIndices() {
    LoadEventIndices(m_eventIndices, "PedEvent.txt");
}

// 0x5B9E88 — outputs preset to 200/-1, then the selected
// decision decides. The trailing bool picks the in-group
// decision maker type over the normal one (TERAMATI).
void CDecisionMakerTypes::MakeDecision(
    const CPed& ped, int32 eventType, int32 sourceType,
    bool inVehicle, int32 a, int32 b, int32 c, int32 d,
    bool inGroup, int16& taskType, int16& facialTaskType) const {
    const void* intelligence = At<void* const>(&ped, 0x538);
    const int32 type =
        At<int32>(intelligence, inGroup ? 0x164 : 0x160);
    taskType = 200;
    facialTaskType = -1;
    const CDecisionMaker& maker = PedMaker(*this, ped, type);
    maker.m_decisions[m_eventIndices[eventType]].MakeDecision(
        sourceType, inVehicle, a, b, c, d, taskType,
        facialTaskType);
}

// 0x5B9F54 — group variant: -1 picks the mission group
// default when m_iGroupCreatedBy == 1 (ped variant compares
// CharCreatedBy == 2; quirk TERAMATI), any other value indexes
// m_decisionMakers unchecked, including -2. Returns the task
// type sign-extended from int16.
int32 CDecisionMakerTypes::MakeDecision(
    const CPedGroup& group, int32 eventType, int32 sourceType,
    bool inVehicle, int32 a, int32 b, int32 c, int32 d) const {
    const int32 type = group.m_intelligence.m_iDecisionMaker;
    int16 taskType = 200;
    int16 facialTaskType = -1;
    const CDecisionMaker* maker;
    if (type == DEFAULT_DECISION_MAKER) {
        maker = group.m_iGroupCreatedBy == 1
                    ? &m_defaultMissionPedGroupDecisionMaker
                    : &m_defaultRandomPedGroupDecisionMaker;
    } else {
        maker = &m_decisionMakers[type];
    }
    maker->m_decisions[m_eventIndices[eventType]].MakeDecision(
        sourceType, inVehicle, a, b, c, d, taskType,
        facialTaskType);
    return taskType;
}

// 0x5BA00C — first slot in range that is inactive (when the
// last argument is -1) or exactly the requested slot (when it
// is > 0, even if already active: overwrite, count still
// incremented; quirk TERAMATI). 0 or < -1 never matches.
int32 CDecisionMakerTypes::AddDecisionMaker(
    const CDecisionMaker& maker, uint8 type, uint8 flag,
    int32 slot) {
    int32 first, last;
    SlotRange(flag, first, last);
    for (int32 i = first; i < last; ++i) {
        if ((slot == -1 && !m_bIsActive[i]) ||
            (slot > 0 && slot == i)) {
            m_bIsActive[i] = true;
            m_types[i] = type;
            CopyMaker(m_decisionMakers[i], maker);
            ++m_iNoOfDecisionMakers;
            return i;
        }
    }
    return -1;
}

// 0x5BA100 — inactive slot (unchecked index) is a no-op.
// Group-typed slots reset every active group using them to -1;
// ped-typed slots walk the ped pool backwards and restore
// each ped still using the slot to its stats default, with the
// same friend-inform side effect for default 7 as
// CPedIntelligence::SetPedDecisionMakerType (TERAMATI).
// ScriptReferenceIndex is not touched.
void CDecisionMakerTypes::RemoveDecisionMaker(int32 slot) {
    if (!m_bIsActive[slot])
        return;

    if (m_types[slot] != 0) {
        for (int32 i = 0; i < 8; ++i) {
            CPedGroup& group = CPedGroups::ms_groups[i];
            if (CPedGroups::ms_activeGroups[i] &&
                group.m_intelligence.m_iDecisionMaker == slot)
                group.m_intelligence.SetGroupDecisionMakerType(-1);
        }
    } else {
        CPedPool* pool = CPools::ms_pPedPool;
        for (int32 i = pool->m_nSize - 1; i >= 0; --i) {
            if (static_cast<int8>(pool->m_aFlags[i]) < 0)
                continue; // free slot
            char* ped = reinterpret_cast<char*>(pool->m_aStorage) +
                        static_cast<std::ptrdiff_t>(i) * 0x9C8;
            if (!ped)
                continue;
            void* intelligence = At<void*>(ped, 0x538);
            if (At<int32>(intelligence, 0x160) != slot)
                continue;
            const void* stats = At<void* const>(ped, 0x728);
            const int8 defaultType = At<int8>(stats, 0x32);
            if (slot == 0) {
                At<int32>(intelligence, 0x164) = defaultType;
            } else if (defaultType == 0) {
                At<int32>(intelligence, 0x164) = slot;
                At<int32>(intelligence, 0x160) = 0;
            } else {
                At<int32>(intelligence, 0x160) = defaultType;
                if (defaultType == 7) {
                    At<int32>(intelligence, 0x170) = 15;
                    At<float>(intelligence, 0x174) = 5.0f;
                }
            }
        }
    }

    m_bIsActive[slot] = false;
    m_types[slot] = 0;
    --m_iNoOfDecisionMakers;
}

// 0x5BA374 — source -1 copies a mission default (group when
// the type argument is non-zero, ped otherwise); any other
// source indexes m_decisionMakers unchecked. Destination is
// the first inactive slot in the flag's range.
int32 CDecisionMakerTypes::CopyDecisionMaker(int32 source,
                                             int32 type,
                                             uint8 flag) {
    const CDecisionMaker* maker;
    if (source == DEFAULT_DECISION_MAKER) {
        maker = type ? &m_defaultMissionPedGroupDecisionMaker
                     : &m_defaultMissionPedDecisionMaker;
    } else {
        maker = &m_decisionMakers[source];
    }

    int32 first, last;
    SlotRange(flag, first, last);
    for (int32 i = first; i < last; ++i) {
        if (!m_bIsActive[i]) {
            m_bIsActive[i] = true;
            m_types[i] = static_cast<uint8>(type);
            CopyMaker(m_decisionMakers[i], *maker);
            ++m_iNoOfDecisionMakers;
            return i;
        }
    }
    return -1;
}

// 0x5BA460 — CDecision::SetDefault inlined: tasks -1, probs
// and bools zero. Indices unchecked.
void CDecisionMakerTypes::FlushDecisionMakerEventResponse(
    int32 slot, int32 eventType) {
    CDecision& decision =
        m_decisionMakers[slot].m_decisions[m_eventIndices[eventType]];
    for (int32 i = 0; i < 6; ++i)
        decision.m_tasks[i] = -1;
    std::memset(decision.m_probs, 0,
                sizeof(decision.m_probs) + sizeof(decision.m_bools));
}

// 0x5BA4A8 — tail into CDecision::Add on the selected
// decision. Indices unchecked.
void CDecisionMakerTypes::AddEventResponse(int32 slot,
                                           int32 eventType,
                                           int32 taskType,
                                           float* probs,
                                           int32* bools) {
    m_decisionMakers[slot]
        .m_decisions[m_eventIndices[eventType]]
        .Add(taskType, probs, bools);
}
