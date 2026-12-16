#pragma once

#include "../../core/Types.h"
#include "TaskComplexWanderStandard.h" // CTaskComplexWanderStandard,
                                       // CTaskComplexWander,
                                       // CTaskTimer (via
                                       // TaskComplexFollowNodeRoute.h)

// CTaskComplexWanderProstitute — original in Task/TaskGoTo.cpp
// (DWARF decl Task/TaskGoTo.h:1304, size 0x48). All 7 ledger
// rows (6 distinct symbols; ctor C1/C2 share 0x63AD08)
// reimplemented in TaskComplexWanderProstitute.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Wander type 7 (WANDER_TYPE_PROSTITUTE); task type stays 912
// from CTaskComplexWander. CreateFirstSubTask yields subtask
// type 704 (leave car) when the ped is in a vehicle, else
// updates dir/path nodes and yields 900 (go to point).
// ScanForStuff runs the WanderStandard gang/chat/sexy-car scan
// (without its early returns) and then, at most every
// ms_iPunterScanFreq ms, looks for a punter: any nearby cop
// (ped type 6) aborts the punter scan entirely; otherwise each
// nearby ped with player data and a vehicle whose value beats
// a random threshold and whose speed is low enough gets a
// CEventAcquaintancePedRespect (event type 1309) added to this
// ped's event group, gated by
// CTaskComplexProstituteSolicit::IsTaskValid. Quirks kept:
// Clone does not copy nodes, target radius (back to 0.5),
// timer or scan times (fresh ctor state); the ctor leaves node
// indices and the high flag nibble as whatever the allocation
// contained; the punter scan re-reads nearby entries 1..15
// from memory each iteration (entry 0 is cached).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - TaskComplexWanderStandard.h already uses an overlay tail
//   because TaskComplexWander.h declares an explicit
//   m_pad31[7]; m_iTimeToNextScanForPunters at 0x44 reuses the
//   WanderStandard tail padding, so it likewise cannot be a
//   real member here (it would land at 0x48). The overlay
//   layout below validates the DWARF offset; dedupe together
//   with the WanderStandard overlay.
// - TaskComplexWander.cpp constructs this class inline with a
//   weak extern reference to its vtable; replace that with
//   this header at dedupe.
// - The original has no out-of-line D1/D2 (only the weak D0 at
//   0x63E798, which calls CTaskComplex::~CTaskComplex
//   directly); the defaulted destructor here also emits weak
//   D1/D2, as with TaskComplexWanderStandard.
// - CPed is forward-declared only; the .cpp reaches its fields
//   by raw offset (each offset noted) and other externals via
//   asm labels with the original mangled names.

class CPed;

// Overlay of the own member (see conflict note above);
// validates the DWARF offset.
struct CTaskComplexWanderProstituteTail {
    uint8 m_pad00[0x44];
    uint32 m_iTimeToNextScanForPunters; // 0x44
};
VALIDATE_SIZE(CTaskComplexWanderProstituteTail, 0x48);
VALIDATE_OFFSET(CTaskComplexWanderProstituteTail,
                m_iTimeToNextScanForPunters, 0x44);

class CTaskComplexWanderProstitute
    : public CTaskComplexWanderStandard {
public:
    static const uint32 ms_iPunterScanFreq; // 0x760A98, 2000

    // WanderStandard base (sensibly passed through, radius
    // 0.5), then m_iTimeToNextScanForPunters zeroed.
    CTaskComplexWanderProstitute(int32 moveState, uint8 dir,
                                 bool sensibly); // 0x63AD08
    ~CTaskComplexWanderProstitute() override; // D0 0x63E798

    CTask* Clone() const override;             // 0x63E7BC
    int32 GetWanderType() const override;      // 0x63E84C, 7
    void ScanForStuff(CPed* ped) override;     // 0x63AE08
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x63AD88

    // uint32 m_iTimeToNextScanForPunters; // 0x44, overlay above
};
VALIDATE_SIZE(CTaskComplexWanderProstitute, 0x48);
