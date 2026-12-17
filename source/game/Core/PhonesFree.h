#pragma once

// PhonesFree — the 2 free functions of the original
// Control/phones.cpp not yet reversed (ledger
// source_file_dwarf='Control/phones.cpp', status != reversed;
// the _GLOBAL__sub_I_phones.cpp row is Library/CRT, not game
// code): PhonePickUpCB and PhonePutDownCB, the animation
// finish callbacks CPhoneInfo::Update registers (see
// Control/PhoneInfo.cpp). Reimplemented in PhonesFree.cpp from
// the arm64 disassembly of the locked target (libGTASA.so
// SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11,
// verified before starting). Status: reversed, NOT verified on
// device (verified only after Farhan's real-device test).
// Claims are TERAMATI (DWARF/disassembly/relocations of the
// locked build) unless marked INFERENSI / BELUM TERBUKTI.
// DWARF gives decl lines phones.cpp:28 / :68 and no
// formal-parameter DIEs, so parameter names are INFERENSI from
// use; types are from the mangled names. The void* data is a
// CPhone* in PhonePickUpCB and a CPed* in PhonePutDownCB
// (TERAMATI field offsets + the registration sites in
// PhoneInfo.cpp).
//
// The phones.cpp file statics (PhoneEnableControlsTimer
// 0x990AE0, bDisplayingPhoneMessage 0x990AE4,
// pPhoneDisplayingMessages 0x990AE8, bPickingUpPhone 0x990AF0,
// pCallBackPed 0x990AF8) are defined in Control/PhoneInfo.cpp;
// PhonesFree.cpp only externs them under their _ZL asm labels.

class CAnimBlendAssociation;

// 0x3E34D0, size 464, decl phones.cpp:28. Queues each non-null
// apMessages[i] of the CPhone in data as
// CMessages::AddMessage("", msg, 3000, 0, true) in index
// order, then marks the phone as displaying:
// bDisplayingPhoneMessage = true, pPhoneDisplayingMessages =
// phone, PhoneEnableControlsTimer = CTimer::
// m_snTimeInMilliseconds + (uint16)(3000 per queued message),
// bPickingUpPhone = false. State SCRIPT_RINGING_MESSAGEONCE
// becomes SCRIPT_QUIET_MESSAGEONCE; every other state becomes
// SCRIPT_QUIET_MESSAGEREPEATEDLY and stamps TimeStuffHappened
// with the same timer read (quirks kept). Then
// pCallBackPed->SetMoveState(PEDMOVE_STILL) and
// CAnimManager::BlendAnimation(ped clump, ped
// m_motionAnimGroup, ANIM_STD_IDLE, 8.0f); if the association
// m_fBlendAmount > 0.5f (NaN counts as not greater) and
// pCallBackPed is still non-null on re-read, also
// BlendAnimation(clump, ANIM_STD_PED, ANIM_STD_PHONE_TALK,
// 8.0f). Finally pCallBackPed = nullptr. No null check on
// data, assoc or pCallBackPed before the first dereferences
// (TERAMATI).
void PhonePickUpCB(CAnimBlendAssociation* assoc, void* data);

// 0x3E36A0, size 140, decl phones.cpp:68. Sets the
// association delete flag (m_bitsFlag |= 4) and
// m_fBlendDelta = -1000.0f, clears bit 0x40 of
// CPad::GetPad(0)->DisablePlayerControls, and, if
// m_fBlendAmount > 0.5f, sets CPedFlags bit 14
// (bUpdateAnimHeading) on the CPed in data via a 64-bit
// read-modify-write at +0x584. If that ped is
// PED_MAKE_PHONECALL it is SetPedState(PED_IDLE) (tail call
// in the original). No null checks (TERAMATI).
void PhonePutDownCB(CAnimBlendAssociation* assoc, void* data);
