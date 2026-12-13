#pragma once

#include "../../core/Types.h"
#include "../Core/PathFind.h" // CNodeAddress, CPathFind, ThePaths
#include "../Core/Vector.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex (minimal
                                        // DWARF layout lives there)

// CTaskComplexWander — original in Task/TaskGoTo.cpp (DWARF decl
// Task/TaskGoTo.h:889, size 0x38, abstract). All 21 ledger
// symbols reimplemented in TaskComplexWander.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
// Claims are TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 912 (0x390). Subtask types created here: 225 observe
// traffic lights, 227 cross-road look, 421 scratch head, 704
// leave car, 719 car drive timed, 900 go to point; 244 (the
// sequence subtask) and 900 are handled in CreateNextSubTask.
// The deleting destructor D0 (0x636C64) is a bare `brk #1` trap
// in the original (abstract class); the compiler-generated D0
// here calls CTask::operator delete instead — deleting through
// this base is unreachable in the original either way.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h (the
//   identical copy in TaskManager.h must not be included in the
//   same TU). CTask/CTaskSimple come from TaskAttack.h via it.
// - Local stand-ins named CTaskComplexWander exist in
//   Core/GangWars.cpp, Vehicles/Heli.h, Peds/Population.cpp and
//   Scripts/TheScripts.cpp; replace them with this header at
//   dedupe. Note Heli.cpp/Population.cpp declare the ctor as C1;
//   the locked build only exports C2 (TERAMATI, nm), but the
//   definition here emits both aliases.
// - CPed/CEntity are forward-declared only; the .cpp reaches
//   their fields by raw offset (each offset noted) and other
//   externals via asm labels with the original mangled names.
//   The inline-constructed subtasks/subclasses get their vtable
//   pointers from weak extern references to the original vtable
//   symbols, so host tests link without stubbing them.

class CPed;
class CEntity;

class CTaskComplexWander : public CTaskComplex {
public:
    // DWARF TaskGoTo.h:898.
    enum eWanderType : int32 {
        WANDER_TYPE_STANDARD = 0,
        WANDER_TYPE_COP = 1,
        WANDER_TYPE_MEDIC = 2,
        WANDER_TYPE_CRIMINAL = 3,
        WANDER_TYPE_GANG = 4,
        WANDER_TYPE_SHOP = 5,
        WANDER_TYPE_FLEE = 6,
        WANDER_TYPE_PROSTITUTE = 7,
    };

    static const float ms_fTargetRadius;       // 0x760A48, 0.5
    static const int32 ms_iTrafficLightWaitTime; // 0x760A4C, 2000
    static const int32 ms_iCrossRoadLookTime;    // 0x760A50, 2000
    static const float ms_fBlockedNodeDistance;  // 0x760A54, 3

    // Ped type is read from ped+0x720 (TERAMATI; field name
    // BELUM TERBUKTI). Only 6 (cop), 18 (medic), 20 (criminal)
    // and 22 (prostitute) get their own subclass; every other
    // value, including the even 8..16 the original switch
    // enumerates, yields CTaskComplexWanderStandard. All are
    // built inline: move state 4, dir from rand(), target
    // radius 0.5, wander-sensibly set.
    static CTaskComplexWander*
    GetWanderTaskByPedType(const CPed& ped); // 0x6366B4
    static CTaskComplexWander*
    GetWanderTaskByPedType(int32 pedType); // 0x636950

    // Node indices and the high nibble of the flags byte are
    // left as whatever the allocation contained (quirk,
    // TERAMATI); only the node regions are set to 0xFFFF.
    CTaskComplexWander(int32 moveState, uint8 dir, bool sensibly,
                       float targetRadius); // 0x636BE8 (C2)
    ~CTaskComplexWander() override; // 0x63E150 / D0 0x636C64

    CTask* Clone() const override = 0;              // slot 2
    virtual int32 GetWanderType() const = 0;        // slot 13
    int32 GetTaskType() const override;             // 0x6250B0
    CTask* CreateNextSubTask(CPed* ped) override;   // 0x636FC4
    CTask* CreateFirstSubTask(CPed* ped) override;  // 0x636CF0
    CTask* ControlSubTask(CPed* ped) override;      // 0x637540

    // A dir argument whose low byte equals m_iDir but which is
    // not itself equal (e.g. 256 + dir) still sets m_bNewDir
    // (quirk, TERAMATI: full-int compare, byte store).
    void SetDir(int32 dir); // 0x636C68
    // Copies nodes + dir and sets m_bNewNodes only when the
    // nodes actually differ (TERAMATI).
    void ContinueFrom(const CTaskComplexWander& other); // 0x636C88
    virtual void ScanForStuff(CPed* ped) = 0;           // slot 14
    // Declared in DWARF (TaskGoTo.h:937) but inlined at every
    // call site in the locked build; body INFERENSI.
    void SetMoveState(int32 moveState) { m_iMoveState = moveState; }

public: // protected in the original (DWARF)
    int32 m_iMoveState;            // 0x18
    uint8 m_iDir;                  // 0x1C
    uint8 m_pad1D[3];              // 0x1D
    float m_targetRadius;          // 0x20
    CNodeAddress m_LastNode;       // 0x24
    CNodeAddress m_NextNode;       // 0x28
    int32 m_lastUpdateDirFrameCount; // 0x2C
    uint8 m_bWanderSensibly : 1;   // 0x30 bit0
    uint8 m_bNewDir : 1;           // bit1
    uint8 m_bNewNodes : 1;         // bit2
    uint8 m_bAllNodesBlocked : 1;  // bit3
    uint8 m_pad31[7];              // 0x31

    virtual void UpdateDir(const CPed* ped); // 0x637A68, slot 15
    virtual void UpdatePathNodes(const CPed* ped, uint8 dir,
                                 CNodeAddress& lastNode,
                                 CNodeAddress& nextNode,
                                 uint8& dirOut); // 0x637BBC, slot 16
    void ComputeTargetPos(const CPed* ped, CVector& target,
                          const CNodeAddress& node) const; // 0x63744C
    bool ValidNodes() const;        // 0x637494
    float ComputeTargetHeading(const CPed* ped) const; // 0x6374E4
    void ScanForBlockedNodes(CPed* ped);               // 0x6377A8
    bool ScanForBlockedNode(CPed* ped,
                            const CNodeAddress& node) const; // 0x63789C
    bool ScanForBlockedNode(const CVector& target,
                            const CEntity* entity) const; // 0x6379FC
    CTask* CreateSubTask(const CPed* ped, int32 type);    // 0x636D70
};
VALIDATE_SIZE(CTaskComplexWander, 0x38);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexWander, m_iMoveState, 0x18);
VALIDATE_OFFSET(CTaskComplexWander, m_iDir, 0x1C);
VALIDATE_OFFSET(CTaskComplexWander, m_targetRadius, 0x20);
VALIDATE_OFFSET(CTaskComplexWander, m_LastNode, 0x24);
VALIDATE_OFFSET(CTaskComplexWander, m_NextNode, 0x28);
VALIDATE_OFFSET(CTaskComplexWander, m_lastUpdateDirFrameCount, 0x2C);
#pragma GCC diagnostic pop
