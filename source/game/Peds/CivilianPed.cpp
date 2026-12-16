// CCivilianPed reimplementation from the arm64 disassembly of
// the locked target build. Status: reversed, NOT verified on
// device. Claims TERAMATI unless marked INFERENSI / BELUM
// TERBUKTI. Externals with no declaration in Ped.h are asm-label
// free functions carrying the original mangled name (original
// address in the trailing comment), the same pattern as
// EmergencyPed.cpp / CopPed.cpp.

#include "CivilianPed.h"

#define EXT(ret, name, mangled, args) \
    extern ret name args __asm__(mangled)

// CAEPedSpeechAudioEntity::Initialise(CEntity*) 0x4785F8
EXT(void, ExtSpeechInitialise,
    "_ZN23CAEPedSpeechAudioEntity10InitialiseEP7CEntity",
    (void*, CEntity*));
// CWeapon::Update(CPed*) 0x707730
EXT(void, ExtWeaponUpdate, "_ZN7CWeapon6UpdateEP4CPed",
    (CWeapon*, CPed*));

// 0x593F54 (C1/C2). The speech entity at +0x340 is
// re-initialised here even though CPed's ctor already did so
// (TERAMATI; same quirk as CCopPed / CEmergencyPed).
CCivilianPed::CCivilianPed(ePedType PedType, uint32 PedModelIndex)
    : CPed(static_cast<uint32>(PedType)) {
    SetModelIndex(PedModelIndex);
    ExtSpeechInitialise(&m_PedSpeechAudioEntity, this);
}

// 0x593F9C (D1/D2): a bare tail call to CPed::~CPed; the
// deleting form D0 @ 0x593FA0 then calls the inherited
// CPed::operator delete (0x59571C). Both compiler-generated
// from this empty body (TERAMATI).
CCivilianPed::~CCivilianPed() {}

// 0x593FC4. Quirks (TERAMATI):
// - CharCreatedBy (+0x548) == 3 returns before even
//   CPed::ProcessControl runs; the meaning of value 3 is
//   BELUM TERBUKTI (2 is mission-created, see Ped.cpp). The
//   byte is read once, before the base call, so the base
//   changing it to 3 does not suppress the weapon update.
// - bWasPostponed (m_nFlags bit 6, +0x28) and the ped state
//   are read after CPed::ProcessControl, so the base setting
//   either suppresses the weapon update.
// - Exactly one weapon update, and only when the state is not
//   PED_DEAD (55); PED_DIE (54) still gets it. Unlike
//   CEmergencyPed there is no second update, and Update
//   receives `this`, not a null ped pointer.
// - The weapon slot index m_nCurrentWeapon (int8, +0x8DC) is
//   sign-extended and used unchecked (GetWeapon() inlined in
//   the original, DWARF CivilianPed.cpp:63).
void CCivilianPed::ProcessControl() {
    if (CharCreatedBy == 3)
        return;
    CPed::ProcessControl();
    if (m_nFlags.bWasPostponed)
        return;
    if (GetPedState() == PED_DEAD)
        return;
    ExtWeaponUpdate(GetWeapon(), this);
}
