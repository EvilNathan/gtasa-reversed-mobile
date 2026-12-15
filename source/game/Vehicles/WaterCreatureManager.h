#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h" // CVector
#include "../Fx/FxList.h"   // List_c / ListItem_c (canonical owner)

// WaterCreatureManager_c (+ WaterCreature_c / WaterCreatureInfo_t
// layout) — original in Vehicles/WaterCreatures.cpp (DWARF decl
// Vehicles/WaterCreatures.h:56/89/153). All 11 ledger
// WaterCreatureManager_c rows (incl. C1/C2 and D1/D2 alias pairs)
// reimplemented in WaterCreatureManager.cpp from the arm64
// disassembly at 0x6B7D74..0x6B8688 of the locked target build
// (libGTASA.so SHA-256 12527bfd...af11, verified). Status:
// reversed, NOT verified on device. Claims are TERAMATI
// (DWARF/disassembly of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI. DWARF bool8 is spelled uint8 here
// (same ABI/mangling).
//
// WaterCreature_c's own 7 ledger rows (ctor/dtor/Init/Exit/Update)
// are a separate class/batch, NOT implemented here: Init/Exit/
// Update are declared external below. Its ctor (0x6B70B8) is
// exactly ListItem_c() + m_pObject = nullptr and its dtor
// (0x6B70DC) is exactly ~ListItem_c(), and the manager ctor/dtor
// inline precisely that per array element, so both are defaulted
// inline here; when WaterCreature_c is reversed, replace the
// defaults with declarations (behaviour identical, TERAMATI).
// One deviation: CVector's NSDMIs also zero m_offsetPos in the
// defaulted ctor, where the original leaves it uninitialised.
//
// QUIRKS preserved (TERAMATI):
// - Exit / TryToFreeUpWaterCreatures / Update's delete sweep walk
//   `this`'s m_waterCreatureList but RemoveItem/AddItem on the
//   GLOBAL g_waterCreatureMan lists. Only Exit's final
//   m_waterCreaturePool.RemoveAll() uses `this`.
// - TryToFreeUpWaterCreatures only frees creatures whose object
//   is bOffscreen (flags byte +0x2A bit 1) AND that have a
//   non-null m_pLeader; leaders themselves are never freed here.
//   It dereferences m_pObject unconditionally, and with num <= 0
//   it still frees the first match before checking the count.
// - CanAddWaterCreatureAtPos measures 2D (x/y) distance only,
//   against same-id group leaders (m_pLeader == nullptr) only,
//   and rejects strictly inside minSpacing (== spacing passes).
// - TryToExitGroup collects the group into a fixed 32-entry stack
//   array with no bounds check (a larger group overflows it in
//   the original), does nothing for a group of < 2, and marks
//   m_delete only when EVERY member is > 60.0f from TheCamera
//   (squared distance > 3600.0f; exactly 60 keeps the group).
// - Update spawns only while the player's m_waterCoverPerc >= 51
//   and at most once per > 1000 ms; m_lastUpdateTime is stamped
//   before the spawn attempt, so a failed attempt still waits.
//   The spawn group leader is the first creature taken from the
//   pool even if its Init failed (and a failed Init ends the
//   group). FindPlayerPed(0)->m_pPlayerData is dereferenced
//   unchecked.
// - Exit/delete sweep: CWorld::Remove(m_pObject) runs even when
//   m_pObject is nullptr; delete + CObject::nNoTempObjects--
//   follow unconditionally (the decrement even for nullptr).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Core/Game.cpp and Objects/Object.cpp declare this class's
//   Init/Exit/Update/TryToFreeUpWaterCreatures and
//   g_waterCreatureMan via asm aliases; replace with this header.
// - Objects/Object.h cannot be included with Core/Camera.h
//   (ModelInfo/BaseModelInfo.h stub CCamera) and Core/World.h
//   cannot be included with Core/PlayerInfo.h (duplicate
//   CPtrNode), so WaterCreatureManager.cpp declares minimal
//   CObject/CWorld shadows instead of including them.

class CObject;

// WaterCreatureInfo_t — DWARF WaterCreatures.h:56, size 0x30.
struct WaterCreatureInfo_t {
    uint16* pModelIndex;  // 0x00
    uint8 minNum;         // 0x08
    uint8 maxNum;         // 0x09
    // 0x0A..0x0B padding
    float minDepth;       // 0x0C
    float minSpacing;     // 0x10
    float minGrouping;    // 0x14
    float maxGrouping;    // 0x18
    float minSpeed;       // 0x1C
    float maxSpeed;       // 0x20
    float maxTurnAngle;   // 0x24
    float turnFreq;       // 0x28
    float collCheckDist;  // 0x2C
};
VALIDATE_SIZE(WaterCreatureInfo_t, 0x30);
VALIDATE_OFFSET(WaterCreatureInfo_t, pModelIndex, 0x0);
VALIDATE_OFFSET(WaterCreatureInfo_t, minNum, 0x8);
VALIDATE_OFFSET(WaterCreatureInfo_t, maxNum, 0x9);
VALIDATE_OFFSET(WaterCreatureInfo_t, minDepth, 0xC);
VALIDATE_OFFSET(WaterCreatureInfo_t, minSpacing, 0x10);
VALIDATE_OFFSET(WaterCreatureInfo_t, collCheckDist, 0x2C);

// WaterCreature_c — DWARF WaterCreatures.h:89, size 0x48.
// Members are private in the original (no DWARF accessibility);
// public here for VALIDATE_OFFSET and the manager/tests.
class WaterCreature_c : public ListItem_c {
public:
    CObject* m_pObject = nullptr;      // 0x10
    uint8 m_id;                        // 0x18
    uint8 m_delete;                    // 0x19, bool8
    int8 m_speedBurstMult;             // 0x1A
    // 0x1B padding
    uint16 m_speedBurstTime;           // 0x1C
    uint16 m_speedBurstLength;         // 0x1E
    float m_speed;                     // 0x20
    float m_speedBurst;                // 0x24
    WaterCreature_c* m_pLeader;        // 0x28
    CVector m_offsetPos;               // 0x30
    float m_targetHeading;             // 0x3C
    uint8 m_processingCollision;       // 0x40, bool8
    // 0x41..0x47 tail padding

    WaterCreature_c() = default;  // 0x6B70B8, see header note
    ~WaterCreature_c() = default; // 0x6B70DC, see header note

    // External (separate ledger class, not reversed yet):
    uint8 Init(int32 id, CVector* pos, WaterCreature_c* leader,
               float waterLevel, float depth); // 0x6B70E0, bool8;
               // parameter names INFERENSI from Update's call
    void Exit();            // 0x6B7470
    void Update(float dt);  // 0x6B74E8
};
VALIDATE_SIZE(WaterCreature_c, 0x48);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(WaterCreature_c, m_pObject, 0x10);
VALIDATE_OFFSET(WaterCreature_c, m_id, 0x18);
VALIDATE_OFFSET(WaterCreature_c, m_delete, 0x19);
VALIDATE_OFFSET(WaterCreature_c, m_speedBurstMult, 0x1A);
VALIDATE_OFFSET(WaterCreature_c, m_speedBurstTime, 0x1C);
VALIDATE_OFFSET(WaterCreature_c, m_speed, 0x20);
VALIDATE_OFFSET(WaterCreature_c, m_pLeader, 0x28);
VALIDATE_OFFSET(WaterCreature_c, m_offsetPos, 0x30);
VALIDATE_OFFSET(WaterCreature_c, m_targetHeading, 0x3C);
VALIDATE_OFFSET(WaterCreature_c, m_processingCollision, 0x40);
#pragma GCC diagnostic pop

// WaterCreatureManager_c — DWARF WaterCreatures.h:153, size
// 0x2438, no vtable. Members and the last three methods are
// private in the original; public here (see above).
class WaterCreatureManager_c {
public:
    static WaterCreatureInfo_t ms_waterCreatureInfos[7]; // 0x88DE20

    WaterCreature_c m_waterCreatureItems[128]; // 0x0000
    List_c m_waterCreaturePool;                // 0x2400, free list
    List_c m_waterCreatureList;                // 0x2418, active
    int32 m_lastUpdateTime;                    // 0x2430
    // 0x2434..0x2437 tail padding

    WaterCreatureManager_c();  // 0x6B7EE8 (C1/C2)
    ~WaterCreatureManager_c(); // 0x6B7F44 (D1/D2)

    uint8 Init();       // 0x6B7F98, bool8: pool all 128, return 1
    void Exit();        // 0x6B7FEC
    void Update(float dt); // 0x6B8098
    int32 TryToFreeUpWaterCreatures(int32 num); // 0x6B85B0

    // private in the original (DWARF):
    int32 GetRandomWaterCreatureId(); // 0x6B8480
    uint8 CanAddWaterCreatureAtPos(int32 id, CVector pos); // 0x6B851C
    void TryToExitGroup(WaterCreature_c* creature);        // 0x6B7D74
};
VALIDATE_SIZE(WaterCreatureManager_c, 0x2438);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(WaterCreatureManager_c, m_waterCreatureItems, 0x0);
VALIDATE_OFFSET(WaterCreatureManager_c, m_waterCreaturePool, 0x2400);
VALIDATE_OFFSET(WaterCreatureManager_c, m_waterCreatureList, 0x2418);
VALIDATE_OFFSET(WaterCreatureManager_c, m_lastUpdateTime, 0x2430);
#pragma GCC diagnostic pop

extern WaterCreatureManager_c g_waterCreatureMan; // 0xCB4540
