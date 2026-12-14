// CPedType — see PedType.h. All 13 ledger symbols from the
// arm64 disassembly of the locked build; status reversed, NOT
// verified on device. Quirks are kept and marked TERAMATI.

#include "PedType.h"

#include "../Core/FileLoader.h"
#include "../Core/FileMgr.h"
#include "../Core/GenericGameStorage.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

// 0x88C2B8, contents TERAMATI (see header note).
char* aPedTypeNames[PEDTYPE_LAST_PEDTYPE] = {
    const_cast<char*>("PLAYER1"),
    const_cast<char*>("PLAYER2"),
    const_cast<char*>("PLAYER_NETWORK"),
    const_cast<char*>("PLAYER_UNUSED"),
    const_cast<char*>("CIVMALE"),
    const_cast<char*>("CIVFEMALE"),
    const_cast<char*>("COP"),
    const_cast<char*>("GANG1"),
    const_cast<char*>("GANG2"),
    const_cast<char*>("GANG3"),
    const_cast<char*>("GANG4"),
    const_cast<char*>("GANG5"),
    const_cast<char*>("GANG6"),
    const_cast<char*>("GANG7"),
    const_cast<char*>("GANG8"),
    const_cast<char*>("GANG9"),
    const_cast<char*>("GANG10"),
    const_cast<char*>("DEALER"),
    const_cast<char*>("MEDIC"),
    const_cast<char*>("FIREMAN"),
    const_cast<char*>("CRIMINAL"),
    const_cast<char*>("BUM"),
    const_cast<char*>("PROSTITUTE"),
    const_cast<char*>("SPECIAL"),
    const_cast<char*>("MISSION1"),
    const_cast<char*>("MISSION2"),
    const_cast<char*>("MISSION3"),
    const_cast<char*>("MISSION4"),
    const_cast<char*>("MISSION5"),
    const_cast<char*>("MISSION6"),
    const_cast<char*>("MISSION7"),
    const_cast<char*>("MISSION8"),
};

CPedType* CPedType::ms_apPedTypes = nullptr; // 0xC8DCD8

// 0x5809E0. Per type and acquaintance slot: heap-copy the
// 4-byte mask, hand it to the work buffer, free it (the
// malloc/free pair per slot is TERAMATI; a failed malloc is
// dereferenced unchecked). The _SaveDataToWorkBuffer result
// is ignored and true is always returned.
bool CPedType::Save() {
    for (int32 type = 0; type < PEDTYPE_LAST_PEDTYPE; ++type) {
        for (int32 slot = 0; slot < 5; ++slot) {
            uint32 value = ms_apPedTypes[type]
                               .m_acquaintances.GetAcquaintances(slot);
            void* buffer = std::malloc(4);
            *static_cast<uint32*>(buffer) = value;
            CGenericGameStorage::_SaveDataToWorkBuffer(buffer, 4);
            std::free(buffer);
        }
    }
    return true;
}

// 0x580B20. Mirror of Save; the load result is ignored and
// the (possibly untouched) stack value is stored regardless.
bool CPedType::Load() {
    for (int32 type = 0; type < PEDTYPE_LAST_PEDTYPE; ++type) {
        for (int32 slot = 0; slot < 5; ++slot) {
            uint32 value;
            CGenericGameStorage::_LoadDataFromWorkBuffer(&value, 4);
            ms_apPedTypes[type].m_acquaintances.SetAcquaintances(
                slot, value);
        }
    }
    return true;
}

// 0x5C0294. operator new[] of 0x288 bytes (8-byte cookie +
// 32 * 0x14), zero-filled, then LoadPedData tail-called.
void CPedType::Initialise() {
    ms_apPedTypes = new CPedType[PEDTYPE_LAST_PEDTYPE]();
    LoadPedData();
}

// 0x5C02CC. Parses DATA\PED.DAT: a bare ped-type name selects
// the current type, a Hate/Dislike/Like/Respect line lists the
// types held in that regard as comma/space/tab separated
// names. FindPedType and GetPedFlag are inlined per token in
// the original (TERAMATI); calling them here is equivalent.
void CPedType::LoadPedData() {
    unsigned long long file =
        CFileMgr::OpenFile("DATA\\PED.DAT", "r");
    // Quirk (TERAMATI): starts at PEDTYPE_LAST_PEDTYPE, so an
    // acquaintance line before any valid type name (or after an
    // unknown name) writes one element past the array.
    int32 pedType = PEDTYPE_LAST_PEDTYPE;
    char* line = CFileLoader::LoadLine(file);
    while (line) {
        if (line[0] != '\0' && line[0] != '#') {
            // 32-byte stack buffer, unbounded %s (TERAMATI).
            char name[32];
            std::sscanf(line, "%s", name);
            int32 slot;
            if (std::strcmp(name, "Hate") == 0)
                slot = 4;
            else if (std::strcmp(name, "Dislike") == 0)
                slot = 3;
            else if (std::strcmp(name, "Like") == 0)
                slot = 1;
            else if (std::strcmp(name, "Respect") == 0)
                slot = 0;
            else {
                pedType = FindPedType(name);
                line = CFileLoader::LoadLine(file);
                continue;
            }
            uint32 flags = 0;
            // First token is the regard word itself, discarded.
            char* token = std::strtok(line, " ,\t");
            token = std::strtok(nullptr, " ,\t");
            while (token) {
                flags |= GetPedFlag(FindPedType(token));
                token = std::strtok(nullptr, " ,\t");
            }
            ms_apPedTypes[pedType]
                .m_acquaintances.m_nAcquaintances[slot] = flags;
        }
        line = CFileLoader::LoadLine(file);
    }
    CFileMgr::CloseFile(file);
}

// 0x5C076C. delete[] only; ms_apPedTypes is NOT nulled
// (TERAMATI), so a second Shutdown double-frees.
void CPedType::Shutdown() {
    delete[] ms_apPedTypes;
}

// 0x5C0790. Linear search of aPedTypeNames; the
// PLAYER_NETWORK/PLAYER_UNUSED fallbacks are dead code in
// this build (both names are in the table at 2 and 3) but
// are kept as compiled (TERAMATI). Unknown names return
// PEDTYPE_LAST_PEDTYPE.
ePedType CPedType::FindPedType(char* name) {
    for (int32 i = 0; i < PEDTYPE_LAST_PEDTYPE; ++i) {
        if (std::strcmp(name, aPedTypeNames[i]) == 0)
            return static_cast<ePedType>(i);
    }
    if (std::strcmp(name, "PLAYER_NETWORK") == 0)
        return PEDTYPE_PLAYER_NETWORK;
    if (std::strcmp(name, "PLAYER_UNUSED") == 0)
        return PEDTYPE_PLAYER_UNUSED;
    return PEDTYPE_LAST_PEDTYPE;
}

// 0x5C081C. Signed compare against 32 only: a negative type
// passes and the shift count is taken modulo 32 by the
// hardware (TERAMATI); the mask below reproduces that
// instead of invoking UB.
uint32 CPedType::GetPedFlag(int32 type) {
    return type < PEDTYPE_LAST_PEDTYPE ? 1u << (type & 31) : 0;
}

// 0x5C0A14. No bounds check (TERAMATI).
const CAcquaintance& CPedType::GetPedTypeAcquaintances(int32 type) {
    return ms_apPedTypes[type].m_acquaintances;
}

// 0x5C0A30. First argument is the slot, second the type.
uint32 CPedType::GetPedTypeAcquaintances(int32 acquaintance,
                                         int32 type) {
    return ms_apPedTypes[type]
        .m_acquaintances.m_nAcquaintances[acquaintance];
}

// 0x5C0A50. CAcquaintance::SetAsAcquaintance inlined
// (TERAMATI): if any bit of flag is already in the target
// slot the whole call is a no-op; otherwise the bits are set
// there and cleared from every other slot.
void CPedType::SetPedTypeAsAcquaintance(int32 acquaintance,
                                        int32 type, uint32 flag) {
    uint32* slots =
        ms_apPedTypes[type].m_acquaintances.m_nAcquaintances;
    if (slots[acquaintance] & flag)
        return;
    slots[acquaintance] |= flag;
    for (int32 i = 0; i < 5; ++i) {
        if (i != acquaintance && (slots[i] & flag))
            slots[i] &= ~flag;
    }
}

// 0x5C0B3C. CAcquaintance::ClearAsAcquaintance inlined.
void CPedType::ClearPedTypeAsAcquaintance(int32 acquaintance,
                                          int32 type, uint32 flag) {
    uint32& slot = ms_apPedTypes[type]
                       .m_acquaintances.m_nAcquaintances[acquaintance];
    if (slot & flag)
        slot &= ~flag;
}

// 0x5C0B70. CAcquaintance::ClearAcquaintances inlined.
void CPedType::ClearPedTypeAcquaintances(int32 acquaintance,
                                         int32 type) {
    ms_apPedTypes[type]
        .m_acquaintances.m_nAcquaintances[acquaintance] = 0;
}

// 0x5C0B90. True for PEDTYPE_GANG1..PEDTYPE_DEALER (7..17)
// and PEDTYPE_CRIMINAL (20) (TERAMATI).
bool CPedType::PoliceDontCareAboutCrimesAgainstPedType(int32 type) {
    return type == PEDTYPE_CRIMINAL ||
           static_cast<uint32>(type - PEDTYPE_GANG1) <=
               static_cast<uint32>(PEDTYPE_DEALER - PEDTYPE_GANG1);
}
