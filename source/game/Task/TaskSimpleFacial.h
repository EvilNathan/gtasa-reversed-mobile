#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskTimer (+ TaskAttack.h: CTask, CTaskSimple)

// CTaskSimpleFacial — original in Task/TaskSecondary.cpp
// (DWARF decl Task/TaskSecondary.h:190, size 0x28). All 12
// ledger symbols reimplemented in TaskSimpleFacial.cpp from
// the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT yet
// verified on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 303. Plays one facial animation (GetAnimId table
// at 0x760F10: types 0..8 -> 154,155,156,157,156,157,-1,160,
// 161; any other value, negative included, -> -1) for
// m_duration ms. ProcessPed returns true when finished
// (INFERENSI naming, TERAMATI values): a talking association
// (anim 160 on the ped clump at +0x20, field name INFERENSI)
// finishes any non-talking facial, while the talking facial
// itself (type 7) keeps running and randomly (~40% of frames)
// re-rolls the association float at +0x3C to
// 0.5 + rand()*2^-31*2.5 (field name INFERENSI). Otherwise the
// first ProcessPed blends the animation in (group 0, blend
// 4.0) and starts m_timer; expiry is the unsigned comparison
// start+duration <= now, and a stopped timer is restarted
// from now before that check (quirks, TERAMATI).
//
// Serialize quirk (TERAMATI): it saves the task type, then
// checks it against 202 (the pause task type, not 303), so
// for a real CTaskSimpleFacial it always calls
// ClassSerializeError(202, 303) and never saves m_type /
// m_duration. CreateTask nevertheless loads two int32s —
// duration first, then type (TERAMATI order) — and constructs
// (type, duration).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h and CTaskTimer
//   from TaskComplexFollowNodeRoute.h; TaskComplexFacial.cpp
//   inline-constructs this class and references its vtable
//   through a weak extern — point it at this header when
//   integrating.
// - CPed/CEvent are forward-declared only; the .cpp reaches
//   the ped clump (+0x20) and association fields (+0x34 float,
//   +0x3C float, +0x46 uint16 flags) by raw offset, and other
//   externals via asm labels with the original mangled names.
// - GetFacialType is declared in DWARF (TaskSecondary.h:222)
//   but has no out-of-line symbol in the locked build (fully
//   inlined); that it returns m_type is INFERENSI / BELUM
//   TERBUKTI, so it is declared only, not defined.

class CPed;
class CEvent;

class CTaskSimpleFacial : public CTaskSimple {
public:
    // DWARF TaskSecondary.h:194 (unnamed enumeration).
    enum : int32 {
        FACIAL_SURPRISEPANIC = 0,
        FACIAL_SURPRISEMILD = 1,
        FACIAL_CURIOSITY = 2,
        FACIAL_ANGER = 3,
        FACIAL_HAPPINESS = 4,
        FACIAL_SADNESS = 5,
        MAX_NUM_EMOTIONS = 6,
        FACIAL_TALKING = 7,
        FACIAL_CHEWING = 8,
    };

    // Timer zeroed (start/duration/active/stopped and its pad
    // bytes); tail pad at +0x24 untouched (quirk, TERAMATI).
    CTaskSimpleFacial(int32 type, int32 duration);
    // 0x65DEB4 (C1/C2)
    ~CTaskSimpleFacial() override; // 0x65DF00 / D0 0x65DF04

    CTask* Clone() const override;      // 0x6618F0
    int32 GetTaskType() const override; // 0x661948, returns 303
    // Ignores priority/event (TERAMATI): sets the facial
    // association's float at +0x34 to -1.0 if present, always
    // returns true.
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x65DF28
    bool ProcessPed(CPed* ped) override; // 0x65DF94
    // Static in DWARF (no this parameter, TERAMATI).
    static AnimationId GetAnimId(int32 type); // 0x65DF74
    int32 GetFacialType(); // DWARF only, see above
    void Serialize() override; // 0x661950, see quirk above

    static CTask* CreateTask(); // 0x585A94

public: // m_timer public in DWARF; m_type/m_duration protected
    CTaskTimer m_timer; // 0x10
    int32 m_type;       // 0x1C
    int32 m_duration;   // 0x20
    uint8 m_pad24[4];   // 0x24
};
VALIDATE_SIZE(CTaskSimpleFacial, 0x28);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleFacial, m_timer, 0x10);
VALIDATE_OFFSET(CTaskSimpleFacial, m_type, 0x1C);
VALIDATE_OFFSET(CTaskSimpleFacial, m_duration, 0x20);
#pragma GCC diagnostic pop
