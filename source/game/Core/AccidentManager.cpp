#include "AccidentManager.h"

#include <cfloat>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw ped field offsets:
// +0x08 simple-transform position, +0x18 matrix ptr (position
// at matrix+0x30), +0x64 physical flags word (bit 8 =
// bIsInWater), +0x548 CharCreatedBy byte, +0x584 ped flags word
// (bit 15 = bRemoveHead, bit 31 = bAllowMedicsToReviveMe);
// flag/field names from Core/Physical.h and Peds/Ped.h.

namespace {

// CEntity::RegisterReference(CEntity**) — already reversed in
// Core/Entity.cpp; reached by asm label so this TU does not
// pull in Entity.h/Ped.h (house pattern).
extern "C" void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");

template <typename T>
T PedField(const CPed* ped, int offset) {
    return *reinterpret_cast<const T*>(
        reinterpret_cast<const char*>(ped) + offset);
}

bool PedInWater(const CPed* ped) {
    return (PedField<uint32>(ped, 0x64) >> 8) & 1u;
}

// Position exactly as the original reads it: matrix translation
// when a matrix is allocated, else the simple transform.
CVector PedPosition(const CPed* ped) {
    const char* base = reinterpret_cast<const char*>(ped);
    const char* matrix = PedField<const char*>(ped, 0x18);
    const char* pos = matrix ? matrix + 0x30 : base + 0x8;
    return *reinterpret_cast<const CVector*>(pos);
}

CAccident* NearestFree(CAccidentManager* manager,
                       const CVector& pos, CAccident* except,
                       bool bSkipRemoveHead) {
    CAccident* nearest = nullptr;
    // FLT_MAX literal at 0x7442C4 in the original (TERAMATI);
    // only a strictly smaller squared distance replaces the
    // best, so ties keep the earlier slot and NaN never wins.
    float nearestDist = FLT_MAX;
    for (auto& accident : manager->m_accidents) {
        if (!accident.IsFree() || &accident == except)
            continue;
        if (bSkipRemoveHead &&
            (PedField<uint32>(accident.m_pInjuredPed, 0x584) >>
             15) & 1u)
            continue;
        const CVector pedPos = PedPosition(accident.m_pInjuredPed);
        const float dx = pos.x - pedPos.x;
        const float dy = pos.y - pedPos.y;
        const float dz = pos.z - pedPos.z;
        const float dist = dx * dx + dy * dy + dz * dz;
        if (dist < nearestDist) {
            nearestDist = dist;
            nearest = &accident;
        }
    }
    return nearest;
}

} // namespace

bool CAccident::IsFree() const {
    if (!m_pInjuredPed || m_bBeingDealtWith || m_bHealed)
        return false;
    return !PedInWater(m_pInjuredPed);
}

CAccidentManager::CAccidentManager() {
    for (auto& accident : m_accidents) {
        accident.m_pInjuredPed = nullptr;
        accident.m_bBeingDealtWith = false;
        accident.m_bHealed = false;
    }
}

CAccidentManager::~CAccidentManager() = default;

void CAccidentManager::ReportAccident(CPed* ped) {
    if (PedField<uint8>(ped, 0x548) == 2)
        return;
    if (!(PedField<uint32>(ped, 0x584) & 0x80000000u))
        return;
    // The duplicate check spans all 16 slots even when an empty
    // slot was already seen (TERAMATI); the first empty slot
    // wins. A null ped can never be reported in practice: the
    // field reads above would fault first, as in the original.
    CAccident* empty = nullptr;
    for (auto& accident : m_accidents) {
        if (accident.m_pInjuredPed == ped)
            return;
        if (!empty && !accident.m_pInjuredPed)
            empty = &accident;
    }
    if (!empty)
        return;
    empty->m_pInjuredPed = ped;
    empty->m_bBeingDealtWith = false;
    empty->m_bHealed = false;
    ExtRegisterReference(
        ped, reinterpret_cast<void**>(&empty->m_pInjuredPed));
}

int32 CAccidentManager::ComputeNoOfFreeAccidents() const {
    int32 count = 0;
    for (const auto& accident : m_accidents)
        if (accident.IsFree())
            ++count;
    return count;
}

CAccident* CAccidentManager::GetNearestFreeAccident(
    const CVector& pos, bool bSkipRemoveHead) {
    return NearestFree(this, pos, nullptr, bSkipRemoveHead);
}

CAccident* CAccidentManager::GetNearestFreeAccidentExceptThisOne(
    const CVector& pos, CAccident* accident,
    bool bSkipRemoveHead) {
    return NearestFree(this, pos, accident, bSkipRemoveHead);
}

CAccidentManager* GetAccidentManager() {
    // Function-local static pointer in the original
    // (GetAccidentManager::spAccidentManager, DWARF), allocated
    // on first call and never freed (TERAMATI).
    static CAccidentManager* spAccidentManager = nullptr;
    if (!spAccidentManager)
        spAccidentManager = new CAccidentManager();
    return spAccidentManager;
}
