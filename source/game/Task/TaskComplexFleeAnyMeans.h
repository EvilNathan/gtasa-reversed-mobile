#pragma once

#include "../../core/Types.h"
#include "TaskComplexSmartFleeEntity.h" // base class (reversed)

// CTaskComplexFleeAnyMeans — original in Task/TaskFlee.cpp
// (DWARF decl Task/TaskFlee.h:324, size 0x68, public base
// CTaskComplexSmartFleeEntity). All 13 ledger symbols
// reimplemented in TaskComplexFleeAnyMeans.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI. Member names are
// DWARF (TERAMATI); members are private in the original,
// public here like the sibling flee tasks so host tests can
// drive them.
//
// Task type 927 (0x39f). Subtask types created here: 702 steal
// car, 724 car drive mission, 901 go to point shooting, 912
// wander flee, 928 flee shooting (built inline). Quirks kept
// (all TERAMATI): the base is constructed with scream=false
// (the bool ctor arg is m_bAttackWhileFleeing, not scream);
// the flee entity is RegisterReference()d twice in the ctor
// (once by the inlined base, once by this class) and
// CleanUpOldReference()d twice in the dtor, while
// m_pStealVehicle is never cleaned up; Clone resets the move
// state to 7 and drops m_pStealVehicle; Serialize writes the
// entity type/ref (0 for a null entity) and then keeps going
// with the remaining fields; CreateTask loads the bool but
// then constructs with every argument shifted by one slot
// (attack = safeDistance != 0, safeDistance = (float)fleeTime,
// fleeTime = shootTime, shootTime = shootRecoverTime,
// shootRecoverTime = (int)stealCarDist, stealCarDist =
// (float)entityPosCheckPeriod, entityPosCheckPeriod =
// (int)entityPosChangeThreshold, threshold = the SmartFlee
// ms_ default) — the loaded bool is overwritten unused.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Base CTaskComplexSmartFleeEntity comes from its reversed
//   header (which pulls CTaskComplex/CTaskTimer from
//   TaskComplexFollowNodeRoute.h; the identical CTaskComplex
//   copy in TaskManager.h must not be included in the same TU).
// - Local asm-label references to this class exist in
//   Events/EventHandler.cpp (ctor + ms_iShootTime /
//   ms_iShootRecoverTime / ms_fStealCarDist; it also
//   allocates 0x70 bytes where the real size is 0x68);
//   replace them with this header at dedupe. Weak inert stubs
//   for the ctor/statics also sit in tests/collision_stubs.cpp.
// - CPed/CEntity/CVehicle are forward-declared only; the .cpp
//   reaches their fields by raw offset (each offset noted)
//   and other externals via asm labels with the original
//   mangled names. The inline 928/912 subtasks and the
//   vehicle-damage event get their vtable pointers from weak
//   extern references to the original vtable symbols, so host
//   tests link without stubbing them.

class CTaskComplexFleeAnyMeans
    : public CTaskComplexSmartFleeEntity {
public:
    static const int32 ms_iShootTime;        // 0x760700, 4000
    static const int32 ms_iShootRecoverTime; // 0x760704, 4000
    static const float ms_fStealCarDist;     // 0x760708, 20

    // Base scream is forced false; m_iMoveState starts at 7
    // and the timer inactive (from the base). A non-null
    // entity is registered twice against &m_pFleeEntity
    // (quirk, TERAMATI).
    CTaskComplexFleeAnyMeans(CEntity* fleeEntity,
                             bool attackWhileFleeing,
                             float safeDistance, int32 fleeTime,
                             int32 shootTime,
                             int32 shootRecoverTime,
                             float stealCarDist,
                             int32 entityPosCheckPeriod,
                             float entityPosChangeThreshold);
    // 0x6273C4 (C1/C2)
    ~CTaskComplexFleeAnyMeans() override; // 0x6274D0 / D0 0x627548

    CTask* Clone() const override;      // 0x6281DC
    int32 GetTaskType() const override; // 0x6282D0, returns 927
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x6277E4
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x627914
    CTask* ControlSubTask(CPed* ped) override;     // 0x627950
    void Serialize() override;                     // 0x6282D8

    static CTask* CreateTask(); // 0x58A338

    // Const in the original; the 901/702 paths dereference
    // m_pStealVehicle unchecked (quirk, TERAMATI). Access
    // level INFERENSI (protected like the sibling flee tasks).
    CTask* CreateSubTask(int32 type, CPed* ped) const; // 0x6275C8

public: // private in the original (DWARF)
    bool m_bAttackWhileFleeing; // 0x50
    uint8 m_pad51[3];           // 0x51, untouched by ctor
    int32 m_iShootTime;         // 0x54
    int32 m_iShootRecoverTime;  // 0x58
    float m_fStealCarDist;      // 0x5C
    CVehicle* m_pStealVehicle;  // 0x60
};
VALIDATE_SIZE(CTaskComplexFleeAnyMeans, 0x68);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexFleeAnyMeans, m_bAttackWhileFleeing,
                0x50);
VALIDATE_OFFSET(CTaskComplexFleeAnyMeans, m_iShootTime, 0x54);
VALIDATE_OFFSET(CTaskComplexFleeAnyMeans, m_iShootRecoverTime,
                0x58);
VALIDATE_OFFSET(CTaskComplexFleeAnyMeans, m_fStealCarDist, 0x5C);
VALIDATE_OFFSET(CTaskComplexFleeAnyMeans, m_pStealVehicle, 0x60);
#pragma GCC diagnostic pop
