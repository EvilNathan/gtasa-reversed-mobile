// CLoadedCarGroup -- reversed from arm64 disassembly of the
// locked libGTASA.so (SHA-256 12527bfd...), 8 ledger symbols
// (Peds/Population.cpp in the original). Status: reversed,
// NOT verified on device. TERAMATI unless marked otherwise.
#include "LoadedCarGroup.h"

#include "../ModelInfo/ModelInfo.h" // CModelInfo, CVehicleModelInfo
#include "../Scripts/TheScripts.h"  // CTheScripts

#include <cstdlib> // rand

namespace {
// No null/bounds check in the original (TERAMATI): the
// member id indexes ms_modelInfoPtrs directly and the
// entry is read as a CVehicleModelInfo.
CVehicleModelInfo* VehicleInfo(int32 model) {
    return static_cast<CVehicleModelInfo*>(
        CModelInfo::ms_modelInfoPtrs[model]);
}
} // namespace

// 0x5D1344: bare aMembers[index], no bounds check (quirk).
int32 CLoadedCarGroup::GetMember(int32 index) {
    return aMembers[index];
}

// 0x5D1370: all 23 slots = -1.
void CLoadedCarGroup::Clear() {
    for (int32 i = 0; i < 23; i++)
        aMembers[i] = -1;
}

// 0x5D1388: store into the first negative slot (any
// negative value counts as empty, TERAMATI sign-bit test),
// truncating model to int16; full group is a no-op. No
// duplicate check (quirk).
void CLoadedCarGroup::AddMember(int32 model) {
    for (int32 i = 0; i < 23; i++) {
        if (aMembers[i] < 0) {
            aMembers[i] = static_cast<int16>(model);
            return;
        }
    }
}

// 0x5D14A4: remove the first slot equal to model, shifting
// the tail left and setting aMembers[22] = -1. The compare
// is sign-extended int16 vs the full int32 model (TERAMATI),
// so a model outside int16 range never matches, while
// model == -1 matches (and shifts from) an empty slot.
// Absent model is a no-op; later duplicates stay (quirk).
void CLoadedCarGroup::RemoveMember(int32 model) {
    for (int32 i = 0; i < 23; i++) {
        if (aMembers[i] == model) {
            for (int32 j = i; j < 22; j++)
                aMembers[j] = aMembers[j + 1];
            aMembers[22] = -1;
            return;
        }
    }
}

// 0x5D16DC: index of the first negative slot, else 23.
// Members after a negative slot are invisible (quirk).
int32 CLoadedCarGroup::CountMembers() {
    for (int32 i = 0; i < 23; i++) {
        if (aMembers[i] < 0)
            return i;
    }
    return 23;
}

// 0x5D1850: bubble sort the counted prefix by descending
// m_NumTimesUsed (int8 +0x80), swapping only on strict <
// (stable for equal usage, TERAMATI). Count 0/1: no-op.
void CLoadedCarGroup::SortBasedOnUsage() {
    const int32 limit = CountMembers() - 1;
    bool swapped;
    do {
        swapped = false;
        for (int32 i = 0; i < limit; i++) {
            if (VehicleInfo(aMembers[i])->m_NumTimesUsed <
                VehicleInfo(aMembers[i + 1])->m_NumTimesUsed) {
                const int16 tmp = aMembers[i];
                aMembers[i] = aMembers[i + 1];
                aMembers[i + 1] = tmp;
                swapped = true;
            }
        }
    } while (swapped);
}

// 0x5D18F0: least-used member of the counted prefix,
// minimising m_numRefs (int16 +0x22) first and
// m_NumTimesUsed (int8 +0x80) second; first member wins
// ties (TERAMATI). Both best values start at 999, so a
// member with m_numRefs > 999 can never be picked and an
// all-such group yields -1 (quirk). Returns the pick only
// when its m_NumTimesUsed <= arg, else -1; empty group
// also returns -1 (best usage stays 999).
int32 CLoadedCarGroup::PickLeastUsedModel(int32 arg) {
    const int32 count = CountMembers();
    int32 best = -1;
    int32 bestUsage = 999;
    int32 bestRefs = 999;
    for (int32 i = 0; i < count; i++) {
        CVehicleModelInfo* info = VehicleInfo(aMembers[i]);
        if (bestRefs > info->m_numRefs ||
            (bestRefs == info->m_numRefs &&
             bestUsage > info->m_NumTimesUsed)) {
            bestUsage = info->m_NumTimesUsed;
            best = aMembers[i];
            bestRefs = info->m_numRefs;
        }
    }
    return bestUsage <= arg ? best : -1;
}

// 0x5D0F6C: weighted-random pick over the counted prefix,
// weight = m_freq (int16 +0x82). Parameter names are
// INFERENSI from use; the roles below are TERAMATI.
// - second (const bool): first filter into a local group
//   (Clear()ed, so its tail stays -1) keeping only members
//   whose m_inList (int8 +0x7D) is 0, 1, 2 or 8 -- the
//   binary tests (1 << m_inList) & 0x107 for m_inList in
//   0..8 and rejects everything else, negatives included.
// - Total weight 0 (or empty group) returns -1. A negative
//   total is not rejected (quirk, cbz only).
// - Up to 10 attempts: threshold =
//   (int32)((float)(rand() & 0xFFFF) * (1.0f / 65536.0f) *
//   (float)total) (float arithmetic, truncating convert),
//   then walk subtracting each m_freq until threshold <=
//   m_freq (<=, not <, quirk). The walk has no bounds
//   check (TERAMATI): weights that never satisfy it read
//   past the group.
// - A pick is rejected (next attempt) when
//   HasCarModelBeenSuppressed, or
//   HasVehicleModelBeenBlockedByScript, or
//   WeAreTryingToPhaseVehicleOut, or -- only when first
//   is true -- its m_numRefs >= 3. After 10 rejected
//   attempts returns -1.
int32 CLoadedCarGroup::PickRandomCar(bool first,
                                     const bool second) {
    const int32 count = CountMembers();
    if (count == 0)
        return -1;

    CLoadedCarGroup filtered;
    const CLoadedCarGroup* group = this;
    int32 total = 0;
    if (second) {
        filtered.Clear();
        int32 kept = 0;
        for (int32 i = 0; i < count; i++) {
            CVehicleModelInfo* info = VehicleInfo(aMembers[i]);
            const int32 inList = info->m_inList;
            if (inList >= 0 && inList <= 8 &&
                ((1 << inList) & 0x107) != 0) {
                filtered.aMembers[kept++] = aMembers[i];
                total += info->m_freq;
            }
        }
        group = &filtered;
    } else {
        for (int32 i = 0; i < count; i++)
            total += VehicleInfo(aMembers[i])->m_freq;
    }
    if (total == 0)
        return -1;

    for (int32 attempt = 0; attempt < 10; attempt++) {
        int32 threshold = static_cast<int32>(
            static_cast<float>(rand() & 0xFFFF) *
            (1.0f / 65536.0f) * static_cast<float>(total));
        const int16* member = group->aMembers;
        int32 model = *member;
        while (threshold >
               VehicleInfo(model)->m_freq) {
            threshold -= VehicleInfo(model)->m_freq;
            model = *++member;
        }
        if (CTheScripts::HasCarModelBeenSuppressed(model) ||
            CTheScripts::HasVehicleModelBeenBlockedByScript(
                model) ||
            CStreaming::WeAreTryingToPhaseVehicleOut(model) ||
            (first && VehicleInfo(model)->m_numRefs >= 3))
            continue;
        return model;
    }
    return -1;
}
