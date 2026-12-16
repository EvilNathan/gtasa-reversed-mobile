#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskTimer (via TaskAttack.h: CTask)

// CTaskAllocatorAttack — original in
// Task/TaskAllocator/taskallocator.cpp (DWARF decl
// taskallocator.h:188, size 0x30). All 9 ledger
// CTaskAllocatorAttack symbols are reimplemented in
// TaskAllocatorAttack.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (read from the binary/DWARF) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// GetType returns 1. AllocateTasks and ProcessGroup both build a
// stack CTaskAllocatorKillOnFoot(m_pTarget, m_GroupTargetID) and
// run its AllocateTasks; ProcessGroup only does so when the
// 3000 ms m_NextUpdateTimer is inactive or expired (unsigned
// compare, quirk TERAMATI) and always returns this.
// TargetIsArmed returns Bool (uint32, DWARF): true when the
// target (or any of the 8 group members) holds a non-melee
// weapon.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskAllocator has no header of its own yet; the minimal
//   DWARF layout below (size 0x08, vtable slots 0..6) is defined
//   here. Pools.h / PedGroupIntelligence.h / GroupEventHandler.h
//   only forward-declare it, which stays compatible.
// - CTaskTimer comes from TaskComplexFollowNodeRoute.h (which
//   also pulls the TaskAttack.h CTask); do not include Task.h's
//   CTask in the same TU.
// - CPed/CPedGroupIntelligence are forward-declared only; the
//   .cpp reaches ped/group fields by raw offset and externals
//   via asm labels with the original mangled names. The stack
//   KillOnFoot vtable comes from a weak extern reference to the
//   original vtable symbol, so host tests link without stubbing
//   it. Base IsFinished/Abort/operator new/delete and the pure
//   base destructor body are NOT reversed here (declared only).

class CPed;
class CPedGroupIntelligence;

// CTaskAllocator (DWARF taskallocator.h:39, size 0x08). Virtual
// order TERAMATI: ~dtor 0/1, AllocateTasks 2, ProcessGroup 3,
// IsFinished 4, Abort 5, GetType 6. The base D0 is a bare
// `brk #1` trap (0x66AD1C) and AllocateTasks/GetType have no
// base body, so those three are pure virtual (INFERENSI from
// the trap/missing bodies, same pattern as CTask). IsFinished
// (0x6696F0), ProcessGroup (0x66AD20, returns nullptr) and
// Abort (0x66AD28, empty) have real base bodies, not reversed
// here.
class CTaskAllocator {
public:
    CTaskAllocator() = default; // inlined in the locked build
    virtual ~CTaskAllocator() = 0; // D2 0x66AD14, D0 trap 0x66AD1C

    // Pool allocation from CPools::ms_pTaskAllocatorPool
    // (declared only; bodies 0x668C08/0x668C8C not reversed here).
    static void* operator new(std::size_t size); // 0x668C08
    static void operator delete(void* ptr);      // 0x668C8C
    // Placement form (host tests / stack construction only).
    static void* operator new(std::size_t, void* ptr) noexcept {
        return ptr;
    }

    // slot 2, pure
    virtual void AllocateTasks(CPedGroupIntelligence* intel) = 0;
    // slot 3, 0x66AD20
    virtual CTaskAllocator* ProcessGroup(CPedGroupIntelligence* intel);
    virtual bool IsFinished(CPedGroupIntelligence* intel); // slot 4, 0x6696F0
    virtual void Abort();                                  // slot 5, 0x66AD28
    virtual int32 GetType() const = 0;                     // slot 6, pure
};
VALIDATE_SIZE(CTaskAllocator, 0x8);

class CTaskAllocatorAttack : public CTaskAllocator {
public:
    // Registers a reference on each non-null ped (target first,
    // then originator; the originator pointer is reloaded after
    // the first registration, quirk TERAMATI). The timer is
    // zeroed; its tail padding (0x2A..0x2F) is left untouched.
    CTaskAllocatorAttack(CPed* pAttacked, int32 groupID,
                         CPed* pOriginator); // 0x669278 (C1/C2)
    // Cleans up both references. D0 additionally frees the pool
    // slot via CTaskAllocator::operator delete (inlined in the
    // locked build, TERAMATI).
    ~CTaskAllocatorAttack() override; // 0x66ACA0 / D0 0x6692E8

    void AllocateTasks(CPedGroupIntelligence* intel) override; // 0x669654
    // 0x669564
    CTaskAllocator* ProcessGroup(CPedGroupIntelligence* intel) override;
    int32 GetType() const override; // 0x66AEF8, returns 1

    // Declared in DWARF (taskallocator.h:205) but no out-of-line
    // symbol in the locked build; body INFERENSI.
    CPed* GetTarget() { return m_pTarget; }

    // Bool is uint32 (DWARF dma.h:163). With a group id, scans
    // members 0..7 (GetMember called twice per non-null member,
    // quirk TERAMATI) and returns 1 at the first non-melee
    // weapon, else 0; with group id -1 returns
    // !m_pTarget's weapon IsTypeMelee (no null check, quirk).
    uint32 TargetIsArmed(); // 0x669378

public: // protected in the original (DWARF)
    CPed* m_pTarget;            // 0x08
    int32 m_GroupTargetID;      // 0x10
    // 0x14..0x17 padding (untouched by the ctor, quirk TERAMATI)
    CPed* m_pOriginator;        // 0x18
    CTaskTimer m_NextUpdateTimer; // 0x20
};
VALIDATE_SIZE(CTaskAllocatorAttack, 0x30);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskAllocatorAttack, m_pTarget, 0x8);
VALIDATE_OFFSET(CTaskAllocatorAttack, m_GroupTargetID, 0x10);
VALIDATE_OFFSET(CTaskAllocatorAttack, m_pOriginator, 0x18);
VALIDATE_OFFSET(CTaskAllocatorAttack, m_NextUpdateTimer, 0x20);
#pragma GCC diagnostic pop
