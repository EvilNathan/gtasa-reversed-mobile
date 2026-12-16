// CWaterCannons — reimplemented from the arm64 disassembly of
// the locked target (0x6F01F8..0x6F05A8). Reversed, NOT
// verified. All offsets/constants TERAMATI unless marked
// otherwise. See WaterCannons.h for quirks/conflicts.

#include "WaterCannons.h"

// 0xD20880, size 0xBE8 (TERAMATI symbol size).
CWaterCannon CWaterCannons::aCannons[3];

// Audio/AEWaterCannonAudioEntity.h cannot be included with
// WaterCannon.h (see WaterCannons.h), so Service is reached
// through an asm-label external on the opaque storage at
// CWaterCannon+0x330, exactly as in WaterCannon.cpp.
void ext_audioService(void* entity)
    asm("_ZN25CAEWaterCannonAudioEntity7ServiceEv");

// 0x6F01F8 — the original unrolls three inlined
// CWaterCannon::Init bodies; see the header quirk note.
void CWaterCannons::Init() {
    for (CWaterCannon& cannon : aCannons)
        cannon.Init();
}

// 0x6F032C
void CWaterCannons::UpdateOne(uint32 id, CVector* pos,
                              CVector* speed) {
    // Match search first, all three cannons (quirk: id == 0
    // matches the first free cannon, no Init).
    for (CWaterCannon& cannon : aCannons) {
        if (cannon.ID == id) {
            cannon.Update_NewInput(pos, speed);
            return;
        }
    }
    // Then the first free slot; Init before ID = id (quirk).
    for (CWaterCannon& cannon : aCannons) {
        if (cannon.ID == 0) {
            cannon.Init();
            cannon.ID = id;
            cannon.Update_NewInput(pos, speed);
            return;
        }
    }
    // No match and no free slot: input dropped (quirk).
}

// 0x6F04CC — Service() unconditional, interleaved per cannon.
void CWaterCannons::Update() {
    for (int32 i = 0; i < 3; i++) {
        ext_audioService(aCannons[i].m_AEWaterCannonAudioEntity);
        if (aCannons[i].ID != 0)
            aCannons[i].Update_OncePerFrame(static_cast<int16>(i));
    }
}

// 0x6F054C
void CWaterCannons::Render() {
    for (CWaterCannon& cannon : aCannons) {
        if (cannon.ID != 0)
            cannon.Render();
    }
}
