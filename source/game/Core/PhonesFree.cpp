// PhonesFree — see PhonesFree.h for scope/status. Bodies
// follow the arm64 disassembly of the locked target build
// function by function; addresses in comments are the
// original entry points. Status: reversed, NOT verified.
#include "PhonesFree.h"

#include <cstring> // memcpy (flags RMW below)

#include "../Animation/AnimManager.h" // CAnimManager, AssocGroupId,
                                      // AnimationId, RpClump,
                                      // CAnimBlendAssociation
#include "../HUD/Messages.h"          // CMessages::AddMessage
#include "../Peds/Ped.h"              // CPed, ePedState, eMoveState
#include "Pad.h"                      // CPad::GetPad
#include "Phone.h"                    // CPhone, ePhoneState
#include "Timer.h"                    // CTimer::m_snTimeInMilliseconds

// phones.cpp file statics, defined in Control/PhoneInfo.cpp
// (TERAMATI symbols 0x990AE0..0x990AF8; extern only here).
extern uint32 PhoneEnableControlsTimer
    asm("_ZL24PhoneEnableControlsTimer"); // 0x990AE0
extern bool bDisplayingPhoneMessage
    asm("_ZL23bDisplayingPhoneMessage"); // 0x990AE4
extern CPhone* pPhoneDisplayingMessages
    asm("_ZL24pPhoneDisplayingMessages"); // 0x990AE8
extern bool bPickingUpPhone
    asm("_ZL15bPickingUpPhone"); // 0x990AF0
extern CPed* pCallBackPed
    asm("_ZL12pCallBackPed"); // 0x990AF8

// 0x3E34D0. The original unrolls the six apMessages slots
// (unaligned ldur at +0x0C..+0x34, packed member in Phone.h).
// Duration accumulation quirk kept: slots 0-1 add 3000 to the
// full 32-bit total, slots 2-5 first mask it to 16 bits
// (and w8, w21, #0xffff); the final timer add also truncates
// the total to uint16 (uxth). With at most 6 messages the
// masks never bite, but the arithmetic is spelled as read.
void PhonePickUpCB(CAnimBlendAssociation* assoc, void* data) {
    CPhone* phone = static_cast<CPhone*>(data);
    uint32 total = 0;
    for (int32 i = 0; i < 6; i++) {
        GxtChar* message = phone->apMessages[i];
        if (!message)
            continue;
        // "" is the empty string at 0x756FFD (TERAMATI).
        CMessages::AddMessage("", message, 3000, 0, true);
        total = (i < 2 ? total : (total & 0xFFFFu)) + 3000u;
    }

    // One timer read feeds both stores below (TERAMATI);
    // store order as in the original.
    const uint32 now = CTimer::m_snTimeInMilliseconds;
    bDisplayingPhoneMessage = true;
    pPhoneDisplayingMessages = phone;
    PhoneEnableControlsTimer = now + (total & 0xFFFFu);
    bPickingUpPhone = false;

    if (phone->nState == SCRIPT_RINGING_MESSAGEONCE) {
        phone->nState = SCRIPT_QUIET_MESSAGEONCE;
    } else {
        // Any other state, including VACANT/OCCUPIED, lands
        // here and re-stamps TimeStuffHappened (quirk).
        phone->nState = SCRIPT_QUIET_MESSAGEREPEATEDLY;
        phone->TimeStuffHappened = now;
    }

    // No null check on pCallBackPed here (TERAMATI); it is
    // re-read for the clump/group and again for the optional
    // second blend, whose null check is the only one.
    pCallBackPed->SetMoveState(PEDMOVE_STILL);
    CAnimManager::BlendAnimation(
        reinterpret_cast<RpClump*>(pCallBackPed->m_pRwObject),
        pCallBackPed->m_motionAnimGroup, ANIM_STD_IDLE, 8.0f);
    if (assoc->m_fBlendAmount > 0.5f && pCallBackPed) {
        CAnimManager::BlendAnimation(
            reinterpret_cast<RpClump*>(pCallBackPed->m_pRwObject),
            ANIM_STD_PED, ANIM_STD_PHONE_TALK, 8.0f);
    }
    pCallBackPed = nullptr;
}

// 0x3E36A0.
void PhonePutDownCB(CAnimBlendAssociation* assoc, void* data) {
    assoc->m_bitsFlag =
        static_cast<uint16>(assoc->m_bitsFlag | 4);
    assoc->m_fBlendDelta = -1000.0f; // bits 0xC47A0000
    CPad* pad = CPad::GetPad(0);
    pad->DisablePlayerControls = static_cast<uint16>(
        pad->DisablePlayerControls & ~0x40u);

    CPed* ped = static_cast<CPed*>(data);
    if (assoc->m_fBlendAmount > 0.5f) {
        // 64-bit RMW at +0x584 in the original (ldr/orr/str
        // x9, #0x4000): CPedFlags bit 14, bUpdateAnimHeading.
        // Spelled raw so the access width matches.
        uint64 flags;
        std::memcpy(&flags, &ped->m_nPedFlags, sizeof(flags));
        flags |= 0x4000u;
        std::memcpy(&ped->m_nPedFlags, &flags, sizeof(flags));
    }
    if (ped->m_nPedState == PED_MAKE_PHONECALL)
        ped->SetPedState(PED_IDLE);
}
