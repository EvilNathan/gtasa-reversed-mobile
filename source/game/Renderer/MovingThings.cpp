// CMovingThings — reimplemented from the arm64 disassembly of
// the locked target (0x6C9D0C..0x6CA5D4). Reversed, NOT
// verified. All offsets/constants TERAMATI unless marked
// otherwise. Sibling bodies inlined here (CPlaneTrails::Init,
// CEscalators::{Update,Shutdown}) match the standalone
// symbols at 0x6C9D44 / 0x6CA494 / 0x6CA028 instruction for
// instruction in effect (TERAMATI).

#include "MovingThings.h"

#include "../Core/World.h" // CWorld::Remove, CEntity (canonical)

// ---- statics (addresses in MovingThings.h) ------------------------
// Owned by the sibling classes; defined here until their own
// batches land (see header conflict note).
// CPlaneTrails::aArray defined in PlaneTrails.cpp (Wave AB).
// CEscalators::aArray defined in Escalators.cpp (Wave AB).
// deletingEscalator defined in Escalators.cpp (Wave AB).

// ---- externals (asm-label = original mangled name) ----------------
// PointLights.h cannot be included with Matrix.h/World.h
// (see header conflict note).
void ext_pointLightsInit() asm("_ZN12CPointLights4InitEv");

// 0x6C9D0C — inlined CPlaneTrails::Init (zeroes aTimeWhenAdded
// only, aPoints left stale), then CPointLights::Init, then
// tail CEscalators::Init.
void CMovingThings::Init() {
    for (auto& trail : CPlaneTrails::aArray)
        for (auto& time : trail.aTimeWhenAdded)
            time = 0;
    ext_pointLightsInit();
    CEscalators::Init();
}

// 0x6C9F20 — inlined CEscalators::Shutdown. No plane-trail or
// point-light shutdown. bUsed is cleared on every entry;
// bActive only on entries that were active.
void CMovingThings::Shutdown() {
    for (auto& escalator : CEscalators::aArray) {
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
                    // CObject derives from CEntity (INFERENSI
                    // from this call; full layout in
                    // Objects/Object.h).
                    CWorld::Remove(
                        reinterpret_cast<CEntity*>(step));
                    step = escalator.pSteps[i]; // reloaded
                    deletingEscalator = true;
                    if (step) {
                        // Virtual deleting destructor, vtable
                        // slot 1 (Itanium D0; INFERENSI, the
                        // call itself is TERAMATI).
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

// 0x6CA130 — CPlaneTrails::Update, then inlined
// CEscalators::Update (gated on bUsed, not bActive).
void CMovingThings::Update() {
    CPlaneTrails::Update();
    for (auto& escalator : CEscalators::aArray)
        if (escalator.bUsed)
            escalator.Update();
}

// 0x6CA4D4 — tail CPlaneTrails::Render.
void CMovingThings::Render_BeforeClouds() {
    CPlaneTrails::Render();
}

// 0x6CA5D0 — empty ret in the original.
void CMovingThings::Render() {}
