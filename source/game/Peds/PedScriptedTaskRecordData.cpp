#include "PedScriptedTaskRecordData.h"

#include "Ped.h" // canonical CPed -> CPhysical -> CEntity

// Bodies from the arm64 disassembly (see header). Status:
// reversed, NOT yet verified on device.

namespace {

// Shared Set prologue, inlined in all four Set variants in the
// original (TERAMATI): unregister the old ped, reset to the
// vacant state, store and register the new ped. There is no
// null check on the new ped before RegisterReference (quirk
// kept); the old ped is checked.
void SetPed(CPedScriptedTaskRecordData& record, CPed* ped) {
    if (record.m_pPed)
        record.m_pPed->CleanUpOldReference(
            reinterpret_cast<CEntity**>(&record.m_pPed));
    record.m_pEvent = nullptr;
    record.m_pTask = nullptr;
    record.m_iStatus = 3;
    record.m_iScriptCommand = -1;
    record.m_pPed = ped;
    ped->RegisterReference(reinterpret_cast<CEntity**>(&record.m_pPed));
}

void SetTask(CPedScriptedTaskRecordData& record, CPed* ped,
             int32 scriptCommand, const CTask* task, int32 status) {
    SetPed(record, ped);
    record.m_iScriptCommand = scriptCommand;
    record.m_pEvent = nullptr;
    record.m_pTask = const_cast<CTask*>(task);
    record.m_iStatus = status;
}

} // namespace

// 0x5BFD58. Padding at 0x04/0x24 is left untouched (quirk).
CPedScriptedTaskRecordData::CPedScriptedTaskRecordData()
    : m_iScriptCommand(-1), m_pEvent(nullptr), m_pTask(nullptr),
      m_pPed(nullptr), m_iStatus(3) {}

// 0x5BFD74. The event/task are dropped without being deleted
// (quirk TERAMATI; ownership stays with the caller).
void CPedScriptedTaskRecordData::Flush() {
    if (m_pPed)
        m_pPed->CleanUpOldReference(reinterpret_cast<CEntity**>(&m_pPed));
    m_pTask = nullptr;
    m_pPed = nullptr;
    m_pEvent = nullptr;
    m_iStatus = 3;
    m_iScriptCommand = -1;
}

// 0x5BFDB8
void CPedScriptedTaskRecordData::Set(CPed* ped, int32 scriptCommand,
                                     const CEventScriptCommand* event) {
    SetPed(*this, ped);
    m_iScriptCommand = scriptCommand;
    m_pEvent = const_cast<CEventScriptCommand*>(event);
    m_pTask = nullptr;
    m_iStatus = 0;
}

// 0x5BFE34
void CPedScriptedTaskRecordData::Set(CPed* ped, int32 scriptCommand,
                                     const CTask* task) {
    SetTask(*this, ped, scriptCommand, task, 1);
}

// 0x5BFEB4
void CPedScriptedTaskRecordData::SetAsAttractorScriptTask(
    CPed* ped, int32 scriptCommand, const CTask* task) {
    SetTask(*this, ped, scriptCommand, task, 5);
}

// 0x5BFF34
void CPedScriptedTaskRecordData::SetAsGroupTask(CPed* ped,
                                                int32 scriptCommand,
                                                const CTask* task) {
    SetTask(*this, ped, scriptCommand, task, 4);
}

// 0x5BFFB4. m_pTask is NOT cleared here (quirk TERAMATI,
// unlike AssociateWithTask which clears m_pEvent).
void CPedScriptedTaskRecordData::AssociateWithEvent(
    CEventScriptCommand* event) {
    m_pEvent = event;
    m_iStatus = 0;
}

// 0x5BFFC0
void CPedScriptedTaskRecordData::AssociateWithTask(CTask* task) {
    m_pEvent = nullptr;
    m_pTask = task;
    m_iStatus = 1;
}
