#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex

// CTaskComplexFacial — original in Task/TaskSecondary.cpp
// (DWARF decl Task/TaskSecondary.h:249, size 0x30). All 14
// ledger symbols reimplemented in TaskComplexFacial.cpp from
// the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT yet
// verified on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 305. Secondary task (slot 3, INFERENSI from call
// sites) driving facial-expression subtasks: CTaskSimplePause
// (type 202, 5000 ms) and CTaskSimpleFacial (type 303, inline-
// constructed here; m_timer +0x10, m_type +0x1C, m_duration
// +0x20 per DWARF). SetRequest stores two (type, time) request
// pairs; ControlSubTask services m_request, CreateNextSubTask
// services m_request2, and a talking ped (anim associations 12
// present / 160 absent on the ped clump at +0x20, INFERENSI
// field name) gets facial type 7 with duration 0. Chewing
// (facial type 8, 5000 ms) happens when m_chews rolled true in
// the ctor (~30%: (rand()&0xFFFF)*2^-16*100 truncated > 70).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h (the
//   identical copy in TaskManager.h must not be included in
//   the same TU).
// - AEPedSpeechAudioEntity.cpp and EventHandler.cpp declare
//   this class / SetRequest locally as externals; point them
//   at this header when integrating.
// - CPed is forward-declared only; the .cpp reaches its clump
//   by raw offset (+0x20) and other externals via asm labels
//   with the original mangled names. The inline-constructed
//   subtasks get their vtable pointers from weak extern
//   references to the original vtable symbols, so host tests
//   link without stubbing them.
// - CreateTask/CreateSubTask are declared in DWARF
//   (TaskSecondary.h:278/285) but have no out-of-line symbol
//   in the locked build (fully inlined); their exact argument
//   semantics are BELUM TERBUKTI, so only the inlined logic
//   at the call sites is reproduced and they are not defined.

class CPed;
class CEvent;

class CTaskComplexFacial : public CTaskComplex {
public:
    // m_request/m_request2 start at -1 and m_talkingLastFrame/
    // m_stopAll at 0, but m_requestTime/m_request2Time are
    // left as whatever the allocation contained (quirk,
    // TERAMATI). Clone() goes through this ctor, so it copies
    // nothing and re-rolls m_chews (quirk, TERAMATI).
    CTaskComplexFacial(); // 0x65E12C (C1/C2)
    ~CTaskComplexFacial() override; // 0x65E1A0 / D0 0x65E1A4

    CTask* Clone() const override;      // 0x661A54
    int32 GetTaskType() const override; // 0x661AD4, returns 305
    // Only priority 2 is forwarded to the subtask (no null
    // check, quirk TERAMATI); anything else returns false.
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x65E1C8
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x65E1E8
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x65E308
    CTask* ControlSubTask(CPed* ped) override;     // 0x65E368
    // Stores both request pairs verbatim (TERAMATI).
    void SetRequest(int32 request, int32 requestTime,
                    int32 request2, int32 request2Time); // 0x65E554
    // Sets m_stopAll only when the subtask is a simple facial
    // (type 303); otherwise a no-op (TERAMATI). No null check
    // on the subtask (quirk, TERAMATI).
    void StopAll(); // 0x65E560
    // Saves only the task type (TERAMATI).
    void Serialize() override; // 0x661ADC

    static CTask* CreateTask(); // DWARF only, see above

public: // protected in the original (DWARF)
    uint8 m_chews;            // 0x18 bool8
    uint8 m_talkingLastFrame; // 0x19 bool8
    uint8 m_stopAll;          // 0x1A bool8
    uint8 m_pad1B;            // 0x1B
    int32 m_request;          // 0x1C
    int32 m_requestTime;      // 0x20
    int32 m_request2;         // 0x24
    int32 m_request2Time;     // 0x28
    uint8 m_pad2C[4];         // 0x2C

protected:
    CTask* CreateSubTask(int32 type) const; // DWARF only
};
VALIDATE_SIZE(CTaskComplexFacial, 0x30);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexFacial, m_chews, 0x18);
VALIDATE_OFFSET(CTaskComplexFacial, m_talkingLastFrame, 0x19);
VALIDATE_OFFSET(CTaskComplexFacial, m_stopAll, 0x1A);
VALIDATE_OFFSET(CTaskComplexFacial, m_request, 0x1C);
VALIDATE_OFFSET(CTaskComplexFacial, m_requestTime, 0x20);
VALIDATE_OFFSET(CTaskComplexFacial, m_request2, 0x24);
VALIDATE_OFFSET(CTaskComplexFacial, m_request2Time, 0x28);
#pragma GCC diagnostic pop
