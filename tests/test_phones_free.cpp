// Host tests for the Control/phones.cpp free functions
// (PhonesFree, reversed, not device-verified). Weak stubs for
// the already-reversed externals (CMessages::AddMessage,
// CAnimManager::BlendAnimation, CPed::SetMoveState/SetPedState,
// CPad::GetPad); storage for the phones.cpp file statics and
// CTimer::m_snTimeInMilliseconds is defined here. No
// libc/libm/std::/new/delete/vtable/typeinfo stubs. Assoc /
// phone / ped / pad are raw buffers reached through the
// canonical headers, so no constructor or vptr is involved.

#undef NDEBUG
#include "../source/game/Core/PhonesFree.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "../source/game/Animation/AnimManager.h"
#include "../source/game/Core/Pad.h"
#include "../source/game/Core/Phone.h"
#include "../source/game/Core/Timer.h"
#include "../source/game/HUD/Messages.h"
#include "../source/game/Peds/Ped.h"

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

template <typename T>
static T& At(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) +
                                 offset);
}

// ---- external storage (data symbols, defined here) ----
uint32 PhoneEnableControlsTimer
    asm("_ZL24PhoneEnableControlsTimer");
bool bDisplayingPhoneMessage asm("_ZL23bDisplayingPhoneMessage");
CPhone* pPhoneDisplayingMessages
    asm("_ZL24pPhoneDisplayingMessages");
bool bPickingUpPhone asm("_ZL15bPickingUpPhone");
CPed* pCallBackPed asm("_ZL12pCallBackPed");
uint32 CTimer::m_snTimeInMilliseconds;

// ---- raw object buffers ----
alignas(16) static char assocBuf[0x60];
alignas(16) static char phoneBuf[0x50];
alignas(16) static char pedBuf[0x988];
alignas(16) static char padBuf[0x158];
alignas(16) static char clumpBuf[16];
static uint16 msgBuf[6][4];

static CAnimBlendAssociation* Assoc() {
    return reinterpret_cast<CAnimBlendAssociation*>(assocBuf);
}
static CPhone* Phone() {
    return reinterpret_cast<CPhone*>(phoneBuf);
}
static CPed* Ped() { return reinterpret_cast<CPed*>(pedBuf); }

// ---- weak stubs: reversed externals, call log in order ----
static char callLog[256];
static void Log(char c) {
    std::size_t n = std::strlen(callLog);
    callLog[n] = c;
    callLog[n + 1] = '\0';
}

static int32 addMsgCalls;
static const char* seenLabel[6];
static uint16* seenMsg[6];
__attribute__((weak)) void CMessages::AddMessage(
    char const* textLabel, uint16* message, uint32 duration,
    uint16 colour, bool addToPreviousBriefs) {
    Log('M');
    CHECK(textLabel && textLabel[0] == '\0');
    CHECK(duration == 3000);
    CHECK(colour == 0);
    CHECK(addToPreviousBriefs);
    if (addMsgCalls < 6) {
        seenLabel[addMsgCalls] = textLabel;
        seenMsg[addMsgCalls] = message;
    }
    addMsgCalls++;
}

static int32 blendCalls;
static void* seenClump[2];
static int32 seenGroup[2], seenAnim[2];
static bool ctlClearPedOnBlend;
__attribute__((weak)) CAnimBlendAssociation*
CAnimManager::BlendAnimation(RpClump* clump, AssocGroupId group,
                             AnimationId anim, float blendDelta) {
    Log('B');
    CHECK(blendDelta == 8.0f);
    if (blendCalls < 2) {
        seenClump[blendCalls] = clump;
        seenGroup[blendCalls] = group;
        seenAnim[blendCalls] = anim;
    }
    blendCalls++;
    if (ctlClearPedOnBlend)
        pCallBackPed = nullptr;
    return nullptr; // return value is discarded by the caller
}

static int32 moveCalls;
static void* seenMoveSelf;
static int32 seenMoveState;
__attribute__((weak)) void CPed::SetMoveState(eMoveState state) {
    Log('S');
    seenMoveSelf = this;
    seenMoveState = state;
    moveCalls++;
}

static int32 pedStateCalls;
static void* seenPedStateSelf;
static int32 seenPedState;
__attribute__((weak)) void CPed::SetPedState(ePedState state) {
    Log('P');
    seenPedStateSelf = this;
    seenPedState = state;
    pedStateCalls++;
}

static int32 getPadCalls;
__attribute__((weak)) CPad* CPad::GetPad(int32 pad) {
    Log('G');
    CHECK(pad == 0);
    getPadCalls++;
    return reinterpret_cast<CPad*>(padBuf);
}

static void Reset() {
    std::memset(assocBuf, 0, sizeof(assocBuf));
    std::memset(phoneBuf, 0, sizeof(phoneBuf));
    std::memset(pedBuf, 0, sizeof(pedBuf));
    std::memset(padBuf, 0, sizeof(padBuf));
    callLog[0] = '\0';
    addMsgCalls = blendCalls = moveCalls = pedStateCalls =
        getPadCalls = 0;
    ctlClearPedOnBlend = false;
    PhoneEnableControlsTimer = 0;
    bDisplayingPhoneMessage = false;
    pPhoneDisplayingMessages = nullptr;
    bPickingUpPhone = true;
    pCallBackPed = Ped();
    CTimer::m_snTimeInMilliseconds = 100000;
    // CPed fields by canonical header / TERAMATI offset.
    Ped()->m_pRwObject =
        reinterpret_cast<RwObject*>(clumpBuf);
    Ped()->m_motionAnimGroup = static_cast<AssocGroupId>(7);
}

int main() {
    // ---- PickUp: all 6 messages, ringing-once, blend > 0.5
    Reset();
    for (int i = 0; i < 6; i++)
        Phone()->apMessages[i] = msgBuf[i];
    Phone()->nState = SCRIPT_RINGING_MESSAGEONCE;
    Phone()->TimeStuffHappened = 4242;
    Assoc()->m_fBlendAmount = 0.75f;
    PhonePickUpCB(Assoc(), Phone());
    CHECK(std::strcmp(callLog, "MMMMMMSBB") == 0);
    for (int i = 0; i < 6; i++)
        CHECK(seenMsg[i] == msgBuf[i]);
    CHECK(PhoneEnableControlsTimer == 100000 + 18000);
    CHECK(bDisplayingPhoneMessage);
    CHECK(pPhoneDisplayingMessages == Phone());
    CHECK(!bPickingUpPhone);
    CHECK(Phone()->nState == SCRIPT_QUIET_MESSAGEONCE);
    CHECK(Phone()->TimeStuffHappened == 4242); // not re-stamped
    CHECK(moveCalls == 1 && seenMoveSelf == Ped() &&
          seenMoveState == PEDMOVE_STILL);
    CHECK(blendCalls == 2);
    CHECK(seenClump[0] == clumpBuf && seenGroup[0] == 7 &&
          seenAnim[0] == ANIM_STD_IDLE);
    CHECK(seenClump[1] == clumpBuf && seenGroup[1] == 0 &&
          seenAnim[1] == ANIM_STD_PHONE_TALK);
    CHECK(pCallBackPed == nullptr);

    // ---- PickUp: sparse messages, other state, blend == 0.5
    Reset();
    Phone()->apMessages[1] = msgBuf[1];
    Phone()->apMessages[5] = msgBuf[5];
    Phone()->nState = SCRIPT_RINGING_MESSAGEREPEATEDLY;
    Assoc()->m_fBlendAmount = 0.5f; // not > 0.5: no talk blend
    PhonePickUpCB(Assoc(), Phone());
    CHECK(std::strcmp(callLog, "MMSB") == 0);
    CHECK(seenMsg[0] == msgBuf[1] && seenMsg[1] == msgBuf[5]);
    CHECK(PhoneEnableControlsTimer == 100000 + 6000);
    CHECK(Phone()->nState == SCRIPT_QUIET_MESSAGEREPEATEDLY);
    CHECK(Phone()->TimeStuffHappened == 100000);
    CHECK(blendCalls == 1 && pCallBackPed == nullptr);

    // ---- PickUp: no messages, VACANT quirk, NaN blend
    Reset();
    Phone()->nState = VACANT;
    Assoc()->m_fBlendAmount = std::nanf("");
    PhonePickUpCB(Assoc(), Phone());
    CHECK(std::strcmp(callLog, "SB") == 0);
    CHECK(PhoneEnableControlsTimer == 100000);
    CHECK(Phone()->nState == SCRIPT_QUIET_MESSAGEREPEATEDLY);
    CHECK(Phone()->TimeStuffHappened == 100000);
    CHECK(bDisplayingPhoneMessage &&
          pPhoneDisplayingMessages == Phone());

    // ---- PickUp: pCallBackPed cleared mid-callback: the
    // second blend's null check skips it (re-read, TERAMATI).
    Reset();
    Phone()->nState = SCRIPT_RINGING_MESSAGEONCE;
    Assoc()->m_fBlendAmount = 1.0f;
    ctlClearPedOnBlend = true;
    PhonePickUpCB(Assoc(), Phone());
    CHECK(blendCalls == 1);
    CHECK(pCallBackPed == nullptr);

    // ---- PutDown: blend > 0.5, PED_MAKE_PHONECALL
    Reset();
    Assoc()->m_bitsFlag = 0x8001;
    Assoc()->m_fBlendDelta = 3.0f;
    Assoc()->m_fBlendAmount = 0.75f;
    At<uint16>(padBuf, 0x110) = 0xFFFF;
    At<uint64>(pedBuf, 0x584) = 0xDEADBEEF00000001ull;
    Ped()->m_nPedState = PED_MAKE_PHONECALL;
    PhonePutDownCB(Assoc(), Ped());
    CHECK(std::strcmp(callLog, "GP") == 0);
    CHECK(Assoc()->m_bitsFlag == 0x8005);
    CHECK(Assoc()->m_fBlendDelta == -1000.0f);
    CHECK(At<uint16>(padBuf, 0x110) == 0xFFBF);
    CHECK(At<uint64>(pedBuf, 0x584) ==
          (0xDEADBEEF00000001ull | 0x4000ull));
    CHECK(pedStateCalls == 1 && seenPedStateSelf == Ped() &&
          seenPedState == PED_IDLE);

    // ---- PutDown: blend == 0.5, not making a call
    Reset();
    Assoc()->m_bitsFlag = 0;
    Assoc()->m_fBlendAmount = 0.5f;
    At<uint16>(padBuf, 0x110) = 0x0040;
    At<uint64>(pedBuf, 0x584) = 0x1234;
    Ped()->m_nPedState = PED_FACE_PHONE;
    PhonePutDownCB(Assoc(), Ped());
    CHECK(std::strcmp(callLog, "G") == 0);
    CHECK(Assoc()->m_bitsFlag == 4);
    CHECK(Assoc()->m_fBlendDelta == -1000.0f);
    CHECK(At<uint16>(padBuf, 0x110) == 0);
    CHECK(At<uint64>(pedBuf, 0x584) == 0x1234); // untouched
    CHECK(pedStateCalls == 0);

    // ---- PutDown: NaN blend still ends the call state
    Reset();
    Assoc()->m_fBlendAmount = std::nanf("");
    At<uint64>(pedBuf, 0x584) = 0;
    Ped()->m_nPedState = PED_MAKE_PHONECALL;
    PhonePutDownCB(Assoc(), Ped());
    CHECK(At<uint64>(pedBuf, 0x584) == 0);
    CHECK(pedStateCalls == 1 && seenPedState == PED_IDLE);

    if (failures == 0)
        std::printf("test_phones_free: all checks passed\n");
    return failures ? 1 : 0;
}
