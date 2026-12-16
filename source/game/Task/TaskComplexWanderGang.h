#pragma once

#include "../../core/Types.h"
#include "TaskComplexWander.h" // CTaskComplexWander, CTaskTimer
                               // (via TaskComplexFollowNodeRoute.h)

// CTaskComplexWanderGang — original in Task/TaskGoTo.cpp
// (DWARF decl Task/TaskGoTo.h:1336, size 0x48). All 8 ledger
// symbols reimplemented in TaskComplexWanderGang.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Wander type 4 (WANDER_TYPE_GANG); task type stays 912 from
// CTaskComplexWander. The ctor starts m_timer immediately with
// duration = m_minWanderTime; CanJoinGang reports whether that
// timer has run out. Quirks kept: Clone does not copy the
// nodes or the target radius (back to the 0.5 literal) and
// restarts the timer; the ctor leaves the pad bytes at
// 0x3E..0x3F and 0x44..0x47 as whatever the allocation
// contained; ScanForStuff is empty; CanJoinGang resumes a
// stopped timer (restarting it at now) instead of just
// reporting; GetDistanceSqToNode checks only the node region
// (index unchecked) and returns 999999 when neither node is
// usable. The original D1 slot points at the empty
// CTaskComplexWander D2 (ICF, TERAMATI vtable); D0 calls
// CTaskComplex::~CTaskComplex directly, skipping the empty
// Wander dtor — the defaulted dtor here is equivalent.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - TaskComplexWander.h declares an explicit m_pad31[7], so
//   its non-virtual size is 0x38 and m_timer cannot be a real
//   member here without landing at 0x38 instead of the
//   original 0x34 (which reuses the base tail padding). The
//   own members are reached through the overlay layout below;
//   dedupe: drop m_pad31 from TaskComplexWander.h and declare
//   m_timer/m_minWanderTime normally (same fix as
//   TaskComplexWanderStandard).
// - Local stand-in named CTaskComplexWanderGang exists in
//   Core/GangWars.cpp (wrong base CTask there); TaskComplex-
//   GangLeader.cpp and TaskComplexGangFollower.cpp reach the
//   ctor/CanJoinGang/GetDistanceSqToNode via asm labels;
//   replace all with this header at dedupe.
//   tests/collision_stubs.cpp carries weak inert stubs for
//   the ctor/CanJoinGang/GetDistanceSqToNode; the real
//   definitions here must win at dedupe.
// - CPed is forward-declared only; the .cpp reaches its
//   fields by raw offset (each offset noted) and other
//   externals via asm labels with the original mangled names.

class CPed;

// Overlay of the own members (see conflict note above);
// validates the DWARF offsets.
struct CTaskComplexWanderGangTail {
    uint8 m_pad00[0x34];
    CTaskTimer m_timer;    // 0x34
    int32 m_minWanderTime; // 0x40
    uint8 m_pad44[4];      // 0x44
};
VALIDATE_SIZE(CTaskComplexWanderGangTail, 0x48);
VALIDATE_OFFSET(CTaskComplexWanderGangTail, m_timer, 0x34);
VALIDATE_OFFSET(CTaskComplexWanderGangTail, m_minWanderTime,
                0x40);

class CTaskComplexWanderGang : public CTaskComplexWander {
public:
    // Wander base, then m_minWanderTime stored and m_timer
    // started at now with that duration (pad bytes untouched,
    // quirk). Parameter names INFERENSI from the base ctor and
    // the member the third argument feeds.
    CTaskComplexWanderGang(int32 moveState, uint8 dir,
                           int32 minWanderTime, bool sensibly,
                           float targetRadius); // 0x637C08
    ~CTaskComplexWanderGang() override;         // D0 0x64095C

    CTask* Clone() const override;        // 0x640980
    int32 GetWanderType() const override; // 0x640A34, 4
    void ScanForStuff(CPed* ped) override; // 0x640A3C, empty

    // bool8 in DWARF, hence uint8. False while the timer is
    // inactive or not yet out of time; a stopped timer is
    // resumed (start reset to now) as a side effect.
    uint8 CanJoinGang(); // 0x637CB4
    // Smaller of the squared distances to the next and last
    // node, 999999 when neither node is usable.
    float GetDistanceSqToNode(CPed* ped); // 0x637D0C

    // CTaskTimer m_timer;    // 0x34, overlay above
    // int32 m_minWanderTime; // 0x40, overlay above
    uint8 m_pad38[0x10]; // 0x38..0x47 (timer tail + min time)
};
VALIDATE_SIZE(CTaskComplexWanderGang, 0x48);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexWanderGang, m_pad38, 0x38);
#pragma GCC diagnostic pop
