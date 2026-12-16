// CEscalators — reimplemented from the arm64 disassembly of
// the locked target (Init 0x6C9D6C, Shutdown 0x6CA028,
// Update 0x6CA494, AddOne 0x6CB278). Reversed, NOT verified.
// Quirks and integration conflicts are documented in
// Escalators.h; layout is canonical in Renderer/
// MovingThings.h.

#include "Escalators.h"

#include "../Core/World.h" // CWorld::Remove (reversed, 0x5073A0)

// ---- statics (addresses in MovingThings.h) ------------------------
// Also defined in Renderer/MovingThings.cpp until integration
// dedupes them (see Escalators.h conflict note).
CEscalator CEscalators::aArray[32]; // 0xCC7F18
bool deletingEscalator;             // 0xCCC31C

// 0x6CA028 — active entries delete their steps (bound =
// normal + bigger1 + bigger2, re-read only after an actual
// delete; null slots keep the stale bound), bActive cleared
// only where it was set, bUsed cleared on every entry.
void CEscalators::Shutdown() {
    for (auto& escalator : aArray) {
        if (escalator.bActive) {
            int32 normal = escalator.NumNormalStepsNeeded;
            int32 bigger1 = escalator.NumBiggerStepsNeeded1;
            int32 bigger2 = escalator.NumBiggerStepsNeeded2;
            if (bigger1 + normal + bigger2 >= 1) {
                for (int32 i = 0; i < bigger1 + normal + bigger2;
                     i++) {
                    CObject* step = escalator.pSteps[i];
                    if (!step)
                        continue; // counts stay stale (quirk)
                    // CObject derives from CEntity (full
                    // layout in Objects/Object.h).
                    CWorld::Remove(
                        reinterpret_cast<CEntity*>(step));
                    step = escalator.pSteps[i]; // reloaded
                    deletingEscalator = true;
                    if (step) {
                        // Virtual deleting destructor,
                        // vtable slot 1 (Itanium D0;
                        // INFERENSI, the call itself is
                        // TERAMATI).
                        using DeletingDtor = void (*)(CObject*);
                        auto* vtable =
                            *reinterpret_cast<DeletingDtor**>(
                                step);
                        vtable[1](step);
                    }
                    escalator.pSteps[i] = nullptr;
                    normal = escalator.NumNormalStepsNeeded;
                    bigger1 = escalator.NumBiggerStepsNeeded1;
                    bigger2 = escalator.NumBiggerStepsNeeded2;
                    deletingEscalator = false;
                }
            }
            escalator.bActive = false;
        }
        escalator.bUsed = false;
    }
}

// 0x6C9D6C — two passes (TERAMATI): Shutdown, then a
// SwitchOff pass over all 32 entries that does not clear
// bUsed again. Source form INFERENSI (see Escalators.h).
void CEscalators::Init() {
    Shutdown();
    for (auto& escalator : aArray)
        escalator.SwitchOff(); // 0x6CA8DC, not yet reversed
}

// 0x6CA494 — gated on bUsed, not bActive (TERAMATI).
void CEscalators::Update() {
    for (auto& escalator : aArray)
        if (escalator.bUsed)
            escalator.Update(); // 0x6CAAB4, not yet reversed
}

// 0x6CB278 — first unused entry gets AddThisOne (tail call
// in the original); all 32 used = silent no-op (TERAMATI).
void CEscalators::AddOne(const CVector& point1,
                         const CVector& point2,
                         const CVector& point3,
                         const CVector& point4, bool goingDown,
                         CEntity* owner) {
    for (auto& escalator : aArray) {
        if (!escalator.bUsed) {
            escalator.AddThisOne(point1, point2, point3,
                                 point4, goingDown,
                                 owner); // 0x6CB2D0
            return;
        }
    }
}
