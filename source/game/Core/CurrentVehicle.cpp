#include "CurrentVehicle.h"

#include "../ModelInfo/ModelInfo.h" // CModelInfo::ms_modelInfoPtrs,
                                    // CVehicleModelInfo::m_gameName
#include "PlayerInfo.h"             // CPlayerInfo (canonical, 0x1D8)
#include "Text.h"                   // CText / TheText

// Bodies for CCurrentVehicle; see CurrentVehicle.h for the
// symbol map. External dependencies (all already reversed):
// CWorld::Players / CWorld::PlayerInFocus (World.cpp),
// CModelInfo::ms_modelInfoPtrs (ModelInfo.cpp), TheText /
// CText::Get (Text.cpp) and CHud::SetVehicleName (Hud.cpp).
//
// Header conflicts (TERAMATI, do not edit those files from
// here; dedupe when integrating): Core/World.h and HUD/Hud.h
// cannot be included together with the headers above
// (CVector2D/CRect redefined via Renderer/Sprite2d.h vs
// Core/Entity.h), and Peds/Ped.h / Vehicles/Vehicle.h
// redefine CPtrNode/CPhysical/CStoredCollPoly against them.
// So the two CWorld statics and CHud::SetVehicleName are
// reached through asm-labelled aliases with their original
// mangled names (same pattern as PlayerInfo.cpp), and the
// CPed/CVehicle fields are read by documented raw offset
// (same pattern as World.cpp). The offsets/names below are
// from the canonical Ped.h / Entity.h layouts, which pin
// them with VALIDATE_OFFSET there.

// CWorld::Players @ 0xBDC738, CWorld::PlayerInFocus @
// 0xBDCAE8 (TERAMATI, GOT relocations in Process). PlayerInFocus
// is uint8 in the canonical World.h (bool8 in DWARF, same ABI).
extern CPlayerInfo ext_Players[2] asm("_ZN6CWorld7PlayersE");
extern uint8 ext_PlayerInFocus asm("_ZN6CWorld13PlayerInFocusE");

// CHud::SetVehicleName(uint16*) @ 0x51C518 (TERAMATI, PLT
// relocation; canonical decl HUD/Hud.h, GxtChar* = uint16*).
extern void ext_SetVehicleName(uint16* name)
    asm("_ZN4CHud14SetVehicleNameEPt");

namespace {

// CPed field offsets (canonical Peds/Ped.h): m_nPedFlags at
// +0x584, whose bInVehicle is bit 8 of the first uint32 word,
// i.e. bit 0 of the byte at +0x585 — exactly the
// ldrb/tbnz #0 the original Process emits (TERAMATI).
// m_pMyVehicle (CVehicle*) at +0x708 (TERAMATI).
constexpr std::size_t kPedFlagsByte = 0x585;
constexpr std::size_t kPedMyVehicle = 0x708;

// CEntity::m_nModelIndex (int16) at +0x32 (canonical
// Core/Entity.h, TERAMATI ldrsh in Process/Display).
constexpr std::size_t kEntityModelIndex = 0x32;

template <typename T>
T ReadField(const void* base, std::size_t offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}

// Shared tail of Process/Display (TERAMATI, identical code in
// both): no vehicle -> SetVehicleName(nullptr); otherwise
// look the model info up by the vehicle's model index with
// no bounds/null check (quirk TERAMATI — a null model-info
// slot or a negative index would fault, exactly as in the
// original) and push TheText.Get(m_gameName). m_gameName is
// char[8] at CVehicleModelInfo+0x62 (canonical
// ModelInfo/VehicleModelInfo.h, TERAMATI add #0x62); it is
// passed as a plain C string, so an unterminated 8-char name
// reads past the field, as in the original (quirk TERAMATI).
void PushVehicleName(CVehicle* vehicle) {
    if (vehicle == nullptr) {
        ext_SetVehicleName(nullptr);
        return;
    }
    const int16 modelIndex =
        ReadField<int16>(vehicle, kEntityModelIndex);
    auto* modelInfo = static_cast<CVehicleModelInfo*>(
        CModelInfo::ms_modelInfoPtrs[modelIndex]);
    ext_SetVehicleName(TheText.Get(modelInfo->m_gameName));
}

} // namespace

// 0x504BBC: DWARF shows the ctor inlining Init() at
// user.cpp:216 (TERAMATI); the body is a single
// pCurrentVehicle = nullptr store.
CCurrentVehicle::CCurrentVehicle() { Init(); }

// 0x504BC4: pCurrentVehicle = nullptr, nothing else.
void CCurrentVehicle::Init() { pCurrentVehicle = nullptr; }

// 0x504BCC: ped = Players[PlayerInFocus].pPed (stride 0x1D8,
// TERAMATI; pPed at CPlayerInfo+0x00). If the ped's
// bInVehicle flag is clear, pCurrentVehicle is reset to
// nullptr; if set, it becomes ped->m_pMyVehicle — which may
// itself be nullptr, and is stored as-is (quirk TERAMATI: no
// consistency check between flag and pointer). Either way the
// resulting name (or nullptr) is pushed to the HUD. Quirks
// TERAMATI: PlayerInFocus is not bounds-checked, and a null
// pPed would fault on the flag read, exactly as in the
// original — callers must guarantee a live focused ped
// (INFERENSI: CUserDisplay::Process only runs in-game).
void CCurrentVehicle::Process() {
    const CPlayerPed* ped = ext_Players[ext_PlayerInFocus].pPed;
    const uint8 flagsByte = ReadField<uint8>(ped, kPedFlagsByte);
    if ((flagsByte & 0x01) == 0) // !bInVehicle
        pCurrentVehicle = nullptr;
    else
        pCurrentVehicle =
            ReadField<CVehicle*>(ped, kPedMyVehicle);
    PushVehicleName(pCurrentVehicle);
}

// 0x504C40: re-push the stored vehicle's name (or nullptr)
// without re-reading the player ped (TERAMATI) — so a stale
// vehicle pointer keeps displaying until the next Process().
void CCurrentVehicle::Display() {
    PushVehicleName(pCurrentVehicle);
}
