#include "PlayerRelationshipRecorder.h"

#include <cstddef>

// See header. All offsets/addresses/constants TERAMATI from
// the arm64 disassembly unless marked otherwise. Foreign
// field offsets: CPed m_pPedIntelligence +0x538 (Peds/Ped.h);
// CPedIntelligence m_taskManager +0x08 (Peds/PedIntelligence.h,
// CTaskManager by value), so GetActiveTask runs on
// intelligence+8 exactly as in the original.

// Already reversed elsewhere (ledger status reversed).
void* ExtGetActiveTask(const void* taskManager)
    asm("_ZNK12CTaskManager13GetActiveTaskEv");

// Not yet reversed (ledger status unmapped). bool& mangles
// Rb; only the second bool is read by the caller (TERAMATI).
void ExtIsKillPedTask(const void* task, bool& first, bool& second)
    asm("_ZN15CTaskCategories13IsKillPedTaskEPK5CTaskRbS3_");
void ExtIsFollowPedTask(const void* task, bool& first, bool& second)
    asm("_ZN15CTaskCategories15IsFollowPedTaskEPK5CTaskRbS3_");

CPlayerRelationshipRecorder* GetPlayerRelationshipRecorder() { // 0x5D6BB4
    static CPlayerRelationshipRecorder* pRecorder = nullptr;
    if (!pRecorder)
        pRecorder = new CPlayerRelationshipRecorder();
    return pRecorder;
}

CPlayerRelationshipRecorder::CPlayerRelationshipRecorder() { // 0x5D6C64
    Flush();
}

void CPlayerRelationshipRecorder::Flush() { // 0x5D6CE8
    for (CPlayerRelationshipRecord& record : m_records) {
        record.m_pPed = nullptr;
        record.m_iType = 0;
    }
}

CPlayerRelationshipRecorder::~CPlayerRelationshipRecorder() { // 0x5D6D6C
    Flush();
}

void CPlayerRelationshipRecorder::ClearRelationshipWithPlayer(
    const CPed* ped) { // 0x5D6DF0
    for (CPlayerRelationshipRecord& record : m_records) {
        if (record.m_pPed == ped) {
            record.m_pPed = nullptr;
            record.m_iType = 0;
            return;
        }
    }
}

void CPlayerRelationshipRecorder::AddRelationship(
    const CPed* ped, const int type) { // 0x5D6F7C
    // Quirk TERAMATI: writes slot 0 only, and only when it is
    // already occupied; an empty slot 0 means no write at all.
    if (m_records[0].m_pPed) {
        m_records[0].m_pPed = ped;
        m_records[0].m_iType = static_cast<uint8>(type);
    }
}

uint8 CPlayerRelationshipRecorder::GetRelationshipWithPlayer(
    const CPed* ped) const { // 0x5D6F90
    for (const CPlayerRelationshipRecord& record : m_records) {
        if (record.m_pPed == ped)
            return record.m_iType;
    }
    return 0;
}

void CPlayerRelationshipRecorder::RecordRelationshipWithPlayer(
    const CPed* ped) { // 0x5D70E0
    ClearRelationshipWithPlayer(ped);

    // No null check on ped/intelligence in the original.
    const uint8* intelligence = *reinterpret_cast<uint8* const*>(
        reinterpret_cast<const uint8*>(ped) + 0x538);
    const void* task = ExtGetActiveTask(intelligence + 0x8);
    if (!task)
        return;

    bool first = false, second = false;
    ExtIsKillPedTask(task, first, second);
    if (second) {
        AddRelationship(ped, 3);
        return;
    }
    first = false;
    second = false;
    ExtIsFollowPedTask(task, first, second);
    if (second) {
        AddRelationship(ped, 3);
        return;
    }
    first = false;
    second = false;
    ExtIsKillPedTask(task, first, second);
    if (second)
        AddRelationship(ped, 7);
}
