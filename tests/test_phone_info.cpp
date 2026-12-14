// Host tests for CPhoneInfo (reversed, NOT verified on device).
// Externals stubbed here; stubs for symbols already reversed in
// other repo files are weak (attribute in front of the
// out-of-line definition), the rest are strong test doubles.
// rand is the real libc rand, as in the original.
#include "../source/game/Control/PhoneInfo.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            failures++;                                                 \
        }                                                               \
    } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 1e-4f)

#define WEAK __attribute__((weak))

template <typename T>
static T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(base) + off);
}

// ---- fake objects ----
alignas(16) static char pedBuf[0x800];
alignas(16) static char vehicleBuf[0x800];
alignas(16) static char entityBuf[0x100];
alignas(16) static char matrixBuf[0x100];
alignas(16) static char assocBuf[0x100];
alignas(16) static char blendBuf[0x100];
alignas(16) static char padBuf[0x200];
alignas(16) static char clumpBuf[0x40];
alignas(16) static char rwObjectBuf[0x40];
alignas(16) static char rwMatrixBuf[0x80];
static CPhoneInfo info;

// ---- recording state ----
static int findPedCount, findPedLast;
static int findVehicleCount;
static void* playerVehicle;
static int makeSafeCount;
static void* makeSafeThis;
static bool makeSafeArg;
static float makeSafeFloat;
static int wideOffCount, wideOnCount;
static void* rpAssocResult;
static int rpAssocCount;
static uint32 rpAssocAnim;
static int blendCount, blendGroup, blendAnim;
static float blendFloat;
static void* blendClump;
static int callbackCount;
static void* callbackFn;
static void* callbackData;
static int getPadCount;
static int setPedStateCount, setPedStateLast;
static bool pedInControl;
static int isInControlCount;
static int allocateCount;
static void* allocateMatrixResult;
static int transformUpdateCount;
static float atanResult, atanArgX, atanArgY;
static int rotateZCount;
static float rotateZArg;
static int matrixRwCount, transformRwCount;
static void* rwDst;
static int updateRwFrameCount;

// ---- external variables (weak = already defined elsewhere) ----
WEAK char ext_Players[2 * 0x1D8] __asm__("_ZN6CWorld7PlayersE");
WEAK uint8 ext_PlayerInFocus __asm__("_ZN6CWorld13PlayerInFocusE");
WEAK uint32 ext_Time __asm__("_ZN6CTimer22m_snTimeInMillisecondsE");
WEAK uint32 ext_Frame __asm__("_ZN6CTimer14m_FrameCounterE");
WEAK char ext_TheCamera[0x100] __asm__("TheCamera");
void* ext_BuildingPool __asm__("_ZN6CPools16ms_pBuildingPoolE");
uint16 ext_MI __asm__("MI_PHONEBOOTH1");
CPhoneInfo gPhoneInfo __asm__("gPhoneInfo");

// File statics of PhoneInfo.cpp, reached by their _ZL labels.
extern uint32 PhoneEnableControlsTimer
    __asm__("_ZL24PhoneEnableControlsTimer");
extern bool bDisplayingPhoneMessage
    __asm__("_ZL23bDisplayingPhoneMessage");
extern CPhone* pPhoneDisplayingMessages
    __asm__("_ZL24pPhoneDisplayingMessages");
extern bool bPickingUpPhone __asm__("_ZL15bPickingUpPhone");
extern void* pCallBackPed __asm__("_ZL12pCallBackPed");

// ---- external functions ----
#define STUB(weak, ret, name, mangled, args)                            \
    extern "C" weak ret name args __asm__(mangled);                     \
    extern "C" weak ret name args

STUB(, void*, stub_FindPlayerPed, "_Z13FindPlayerPedi", (int32 id)) {
    findPedCount++;
    findPedLast = id;
    return pedBuf;
}
STUB(, void*, stub_FindPlayerVehicle, "_Z17FindPlayerVehicleib",
     (int32, bool)) {
    findVehicleCount++;
    return playerVehicle;
}
STUB(WEAK, void, stub_MakePlayerSafe,
     "_ZN11CPlayerInfo14MakePlayerSafeEbf",
     (void* self, bool safe, float time)) {
    makeSafeCount++;
    makeSafeThis = self;
    makeSafeArg = safe;
    makeSafeFloat = time;
}
STUB(WEAK, void, stub_SetWideScreenOff,
     "_ZN7CCamera16SetWideScreenOffEv", (void*)) {
    wideOffCount++;
}
STUB(WEAK, void, stub_SetWideScreenOn,
     "_ZN7CCamera15SetWideScreenOnEv", (void*)) {
    wideOnCount++;
}
STUB(WEAK, void*, stub_RpAssoc,
     "_Z30RpAnimBlendClumpGetAssociationP7RpClumpj",
     (void*, uint32 anim)) {
    rpAssocCount++;
    rpAssocAnim = anim;
    return rpAssocResult;
}
STUB(WEAK, void*, stub_BlendAnimation,
     "_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId"
     "11AnimationIdf",
     (void* clump, int32 group, int32 anim, float blend)) {
    blendCount++;
    blendClump = clump;
    blendGroup = group;
    blendAnim = anim;
    blendFloat = blend;
    At<uint16>(blendBuf, 0x46) = 0xFFFF;
    return blendBuf;
}
STUB(WEAK, void, stub_SetFinishCallback,
     "_ZN21CAnimBlendAssociation17SetFinishCallbackEPFvPS_PvES1_",
     (void*, void* fn, void* data)) {
    callbackCount++;
    callbackFn = fn;
    callbackData = data;
}
STUB(WEAK, void*, stub_GetPad, "_ZN4CPad6GetPadEi", (int32)) {
    getPadCount++;
    return padBuf;
}
STUB(WEAK, void, stub_SetPedState, "_ZN4CPed11SetPedStateE9ePedState",
     (void*, int32 state)) {
    setPedStateCount++;
    setPedStateLast = state;
}
STUB(WEAK, bool, stub_IsPedInControl, "_ZN4CPed14IsPedInControlEv",
     (void*)) {
    isInControlCount++;
    return pedInControl;
}
STUB(WEAK, void, stub_AllocateMatrix,
     "_ZN10CPlaceable14AllocateMatrixEv", (void* entity)) {
    allocateCount++;
    At<void*>(entity, 0x18) = allocateMatrixResult;
}
STUB(WEAK, void, stub_TransformUpdateMatrix,
     "_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix",
     (const void*, void*)) {
    transformUpdateCount++;
}
STUB(WEAK, float, stub_GetATanOfXY, "_ZN8CGeneral11GetATanOfXYEff",
     (float x, float y)) {
    atanArgX = x;
    atanArgY = y;
    return atanResult;
}
STUB(WEAK, void, stub_SetRotateZOnly, "_ZN7CMatrix14SetRotateZOnlyEf",
     (void*, float angle)) {
    rotateZCount++;
    rotateZArg = angle;
}
STUB(WEAK, void, stub_MatrixUpdateRwMatrix,
     "_ZNK7CMatrix14UpdateRwMatrixEP11RwMatrixTag",
     (const void*, void* dst)) {
    matrixRwCount++;
    rwDst = dst;
}
STUB(WEAK, void, stub_TransformUpdateRwMatrix,
     "_ZNK16CSimpleTransform14UpdateRwMatrixEP11RwMatrixTag",
     (const void*, void* dst)) {
    transformRwCount++;
    rwDst = dst;
}
STUB(WEAK, void, stub_UpdateRwFrame, "_ZN7CEntity13UpdateRwFrameEv",
     (void*)) {
    updateRwFrameCount++;
}
STUB(, void, stub_PhonePickUpCB,
     "_Z13PhonePickUpCBP21CAnimBlendAssociationPv", (void*, void*)) {}
STUB(, void, stub_PhonePutDownCB,
     "_Z14PhonePutDownCBP21CAnimBlendAssociationPv", (void*, void*)) {}

static void SetPos(void* placeable, float x, float y, float z) {
    At<float>(placeable, 0x08) = x;
    At<float>(placeable, 0x0C) = y;
    At<float>(placeable, 0x10) = z;
}

static void ResetAll() {
    // CPhoneInfo's ctor leaves fields uninitialised (original),
    // so fixtures start from a zeroed object.
    std::memset(static_cast<void*>(&info), 0, sizeof(info));
    std::memset(static_cast<void*>(&gPhoneInfo), 0,
                sizeof(gPhoneInfo));
    std::memset(pedBuf, 0, sizeof(pedBuf));
    std::memset(vehicleBuf, 0, sizeof(vehicleBuf));
    std::memset(entityBuf, 0, sizeof(entityBuf));
    std::memset(matrixBuf, 0, sizeof(matrixBuf));
    std::memset(assocBuf, 0, sizeof(assocBuf));
    std::memset(blendBuf, 0, sizeof(blendBuf));
    std::memset(padBuf, 0, sizeof(padBuf));
    std::memset(ext_TheCamera, 0, sizeof(ext_TheCamera));
    std::memset(rwObjectBuf, 0, sizeof(rwObjectBuf));
    PhoneEnableControlsTimer = 0;
    bDisplayingPhoneMessage = false;
    pPhoneDisplayingMessages = nullptr;
    bPickingUpPhone = false;
    pCallBackPed = nullptr;
    ext_Time = 0;
    ext_Frame = 0;
    ext_PlayerInFocus = 0;
    ext_BuildingPool = nullptr;
    ext_MI = 777;
    findPedCount = findVehicleCount = makeSafeCount = 0;
    wideOffCount = wideOnCount = rpAssocCount = blendCount = 0;
    callbackCount = getPadCount = setPedStateCount = 0;
    isInControlCount = allocateCount = transformUpdateCount = 0;
    rotateZCount = matrixRwCount = transformRwCount = 0;
    updateRwFrameCount = 0;
    playerVehicle = nullptr;
    rpAssocResult = nullptr;
    pedInControl = true;
    allocateMatrixResult = matrixBuf;
    atanResult = 0.0f;
    At<void*>(pedBuf, 0x20) = clumpBuf;
    At<uint16>(padBuf, 0x110) = 0xFFFF;
}

int main() {
    // ---- Initialise: reverse pool order, skips, quirks ----
    {
        ResetAll();
        alignas(16) static char objects[4 * 0x60];
        static int8 flags[4];
        alignas(16) static char pool[0x20];
        alignas(16) static char boothMatrix[0x100];
        std::memset(objects, 0, sizeof(objects));
        std::memset(pool, 0, sizeof(pool));
        std::memset(boothMatrix, 0, sizeof(boothMatrix));
        flags[0] = 0; flags[1] = -1; flags[2] = 0; flags[3] = 0;
        At<void*>(pool, 0x00) = objects;
        At<void*>(pool, 0x08) = flags;
        At<int32>(pool, 0x10) = 4;
        ext_BuildingPool = pool;
        char* e0 = objects;
        char* e1 = objects + 0x60;
        char* e2 = objects + 2 * 0x60;
        char* e3 = objects + 3 * 0x60;
        At<int16>(e0, 0x32) = 777;
        SetPos(e0, 1, 2, 3);
        At<int16>(e1, 0x32) = 777; // flagged out
        At<int16>(e2, 0x32) = 123; // wrong model
        At<int16>(e3, 0x32) = 777;
        At<void*>(e3, 0x18) = boothMatrix;
        At<float>(boothMatrix, 0x30) = 10;
        At<float>(boothMatrix, 0x34) = 20;
        At<float>(boothMatrix, 0x38) = 30;
        bDisplayingPhoneMessage = true;
        bPickingUpPhone = true;
        pPhoneDisplayingMessages = &info.ms_aPhone[0];
        pCallBackPed = pedBuf;
        info.ms_aPhone[0].bNearBy = true; // not cleared (quirk)
        info.Initialise();
        CHECK(info.nNumPhones == 2);
        CHECK(info.nNumScriptPhones == 0);
        CHECK(info.ms_aPhone[0].pEntity ==
              reinterpret_cast<CEntity*>(e3));
        CHECK_F(info.ms_aPhone[0].vecPosition.x, 10);
        CHECK_F(info.ms_aPhone[0].vecPosition.z, 30);
        CHECK(info.ms_aPhone[0].nState == VACANT);
        CHECK(info.ms_aPhone[0].bNearBy); // quirk kept
        CHECK(info.ms_aPhone[1].pEntity ==
              reinterpret_cast<CEntity*>(e0));
        CHECK_F(info.ms_aPhone[1].vecPosition.y, 2);
        CHECK(!bDisplayingPhoneMessage && !bPickingUpPhone);
        CHECK(pPhoneDisplayingMessages == nullptr);
        CHECK(pCallBackPed == nullptr);
        info.Shutdown();
        CHECK(info.nNumPhones == 0 && info.nNumScriptPhones == 0);
        CHECK(info.ms_aPhone[0].pEntity != nullptr); // untouched
    }

    // ---- FindNearestFreePhone: gPhoneInfo states, 2D, <60 ----
    {
        ResetAll();
        info.nNumPhones = 3;
        info.ms_aPhone[0].vecPosition = {3, 4, 0};
        info.ms_aPhone[1].vecPosition = {30, 40, 0};
        info.ms_aPhone[2].vecPosition = {100, 0, 0};
        gPhoneInfo.ms_aPhone[0].nState = OCCUPIED; // nearest, skipped
        gPhoneInfo.ms_aPhone[1].nState = VACANT;
        info.ms_aPhone[1].nState = OCCUPIED; // this-> state ignored
        CVector pos{0, 0, 999};              // z ignored
        CHECK(info.FindNearestFreePhone(&pos) == 1);
        gPhoneInfo.ms_aPhone[1].nState = OCCUPIED;
        CHECK(info.FindNearestFreePhone(&pos) == -1); // 100 >= 60
        info.nNumPhones = 0;
        CHECK(info.FindNearestFreePhone(&pos) == -1);
    }

    // ---- PhoneAtThisPosition: exact x/y, z ignored ----
    {
        ResetAll();
        info.nNumPhones = 2;
        info.ms_aPhone[0].vecPosition = {1, 2, 3};
        info.ms_aPhone[1].vecPosition = {4, 5, 6};
        CHECK(info.PhoneAtThisPosition({4, 5, -100}));
        CHECK(!info.PhoneAtThisPosition({4, 5.5f, 6}));
        CHECK(!info.PhoneAtThisPosition({0, 0, 0}));
    }

    // ---- GrabPhone: swap into script slot, 0x4D copy ----
    {
        ResetAll();
        info.nNumPhones = 4;
        info.nNumScriptPhones = 1;
        info.ms_aPhone[1].vecPosition = {50, 0, 0};
        info.ms_aPhone[1].bNearBy = true;
        info.ms_aPhone[2].vecPosition = {3, 4, 0}; // dist 5, nearest
        info.ms_aPhone[2].nState = VACANT;
        info.ms_aPhone[3].vecPosition = {6, 8, 0};
        CHECK(info.GrabPhone(0, 0) == 1);
        CHECK(info.nNumScriptPhones == 2);
        CHECK_F(info.ms_aPhone[1].vecPosition.x, 3);
        CHECK(info.ms_aPhone[1].nState == SCRIPT_DISABLED);
        CHECK(!info.ms_aPhone[1].bNearBy); // 0x4D copy includes 0x4C
        CHECK_F(info.ms_aPhone[2].vecPosition.x, 50);
        CHECK(info.ms_aPhone[2].bNearBy); // swapped along
    }

    // ---- SetPhoneMessage_* / Has / Is ----
    {
        ResetAll();
        GxtChar m[6][2] = {{1, 0}, {2, 0}, {3, 0}, {4, 0}, {5, 0}, {6, 0}};
        info.SetPhoneMessage_Repeatedly(2, m[0], m[1], m[2], m[3], m[4],
                                        m[5]);
        CHECK(info.ms_aPhone[2].nState ==
              SCRIPT_RINGING_MESSAGEREPEATEDLY);
        CHECK(info.ms_aPhone[2].apMessages[5] == m[5]);
        info.SetPhoneMessage_JustOnce(2, m[0], nullptr, nullptr, nullptr,
                                      nullptr, nullptr);
        CHECK(info.ms_aPhone[2].nState == SCRIPT_RINGING_MESSAGEONCE);
        CHECK(info.ms_aPhone[2].apMessages[1] == nullptr);
        info.SetPhoneMessage_Repeatedly(2, nullptr, m[1], m[2], m[3],
                                        m[4], m[5]);
        CHECK(info.ms_aPhone[2].nState == SCRIPT_DISABLED);
        CHECK(info.ms_aPhone[2].apMessages[0] == m[0]); // untouched
        for (int s = 0; s <= 9; s++) {
            info.ms_aPhone[0].nState = static_cast<ePhoneState>(s);
            CHECK(info.HasMessageBeenDisplayed(0) == (s >= 6 && s <= 8));
        }
        bDisplayingPhoneMessage = true;
        info.ms_aPhone[0].nState = SCRIPT_QUIET_MESSAGEONCE;
        CHECK(!info.HasMessageBeenDisplayed(0));
        pPhoneDisplayingMessages = &info.ms_aPhone[1];
        CHECK(info.IsMessageBeingDisplayed(1));
        CHECK(!info.IsMessageBeingDisplayed(0));
    }

    // ---- Update: message timeout, put-down anim path ----
    {
        ResetAll();
        ext_PlayerInFocus = 1;
        bDisplayingPhoneMessage = true;
        PhoneEnableControlsTimer = 1000;
        ext_Time = 1000; // not yet (strict >)
        info.Update();
        CHECK(makeSafeCount == 0 && bDisplayingPhoneMessage);
        ext_Time = 2000;
        rpAssocResult = assocBuf;
        At<float>(assocBuf, 0x30) = 0.6f;
        info.Update();
        CHECK(makeSafeCount == 1 && !makeSafeArg);
        CHECK_F(makeSafeFloat, 10000.0f);
        CHECK(makeSafeThis == ext_Players + 0x1D8);
        CHECK(wideOffCount == 1);
        CHECK(!bDisplayingPhoneMessage);
        CHECK(pPhoneDisplayingMessages == nullptr);
        CHECK(rpAssocAnim == 0x93);
        CHECK(blendCount == 1 && blendAnim == 0x92 && blendGroup == 0);
        CHECK_F(blendFloat, 8.0f);
        CHECK((At<uint16>(blendBuf, 0x46) & 4) == 0);
        CHECK(callbackCount == 1 && callbackData == pedBuf);
        CHECK(callbackFn ==
              reinterpret_cast<void*>(&stub_PhonePutDownCB));
        CHECK(findPedCount == 2 && findPedLast == -1);
    }

    // ---- Update: message timeout, no assoc path ----
    {
        ResetAll();
        bDisplayingPhoneMessage = true;
        PhoneEnableControlsTimer = 0;
        ext_Time = 1;
        rpAssocResult = nullptr;
        At<int32>(pedBuf, 0x54C) = 0x13;
        info.Update();
        CHECK(blendCount == 0);
        CHECK((At<uint16>(padBuf, 0x110) & 0x40) == 0);
        CHECK(setPedStateCount == 1 && setPedStateLast == 1);
    }

    // ---- Update: bNearBy proximity gate ----
    {
        ResetAll();
        info.nNumScriptPhones = 1;
        info.ms_aPhone[0].vecPosition = {0, 0, 0};
        info.ms_aPhone[0].pEntity =
            reinterpret_cast<CEntity*>(entityBuf);
        At<uint16>(entityBuf, 0x30) = 3; // seed
        SetPos(ext_TheCamera, 10, 0, 0); // within 80
        ext_Frame = 0;                   // (0+3)%16 != 0
        info.Update();
        CHECK(!info.ms_aPhone[0].bNearBy);
        ext_Frame = 13; // (13+3)%16 == 0
        info.Update();
        CHECK(info.ms_aPhone[0].bNearBy);
        // Nearby tail: camera beyond 100 clears it (state VACANT).
        SetPos(ext_TheCamera, 200, 0, 0);
        info.Update();
        CHECK(!info.ms_aPhone[0].bNearBy);
    }

    // ---- Update: ringing pickup ----
    {
        ResetAll();
        info.nNumScriptPhones = 1;
        CPhone& phone = info.ms_aPhone[0];
        phone.vecPosition = {0, 0, 0};
        phone.nState = SCRIPT_RINGING_MESSAGEREPEATEDLY;
        phone.bNearBy = true;
        phone.pEntity = reinterpret_cast<CEntity*>(entityBuf);
        // Entity matrix allocated on demand; up vector (0,-1,0),
        // translation at phone position.
        At<float>(matrixBuf, 0x10) = 0;
        At<float>(matrixBuf, 0x14) = -1;
        At<float>(matrixBuf, 0x30) = 0;
        At<float>(matrixBuf, 0x34) = 0;
        SetPos(pedBuf, 0, 0.5f, 0);
        SetPos(ext_TheCamera, 0, 0, 0);
        atanResult = 0.25f;
        info.Update();
        CHECK(allocateCount == 1 && transformUpdateCount == 1);
        CHECK_F(At<float>(matrixBuf, 0x28), 1.0f); // time 0: no pulse
        CHECK(updateRwFrameCount == 1 && matrixRwCount == 0);
        CHECK(setPedStateCount == 1 && setPedStateLast == 0x13);
        CHECK((At<uint16>(padBuf, 0x110) & 0x40) != 0);
        CHECK(wideOnCount == 1);
        CHECK(makeSafeCount == 1 && makeSafeArg);
        CHECK(blendCount == 1 && blendAnim == 0x91);
        CHECK_F(blendFloat, 4.0f);
        CHECK(callbackData == &phone);
        CHECK(callbackFn ==
              reinterpret_cast<void*>(&stub_PhonePickUpCB));
        CHECK(bPickingUpPhone && pCallBackPed == pedBuf);
        float heading = 0.25f + 1.5707964f;
        CHECK_F(At<float>(pedBuf, 0x6C4), heading);
        CHECK_F(At<float>(pedBuf, 0x6C8), heading);
        CHECK_F(At<float>(pedBuf, 0x14), heading); // no ped matrix
        CHECK_F(atanArgX, 0);
        CHECK_F(atanArgY, 0.5f);
    }

    // ---- Update: no pickup in vehicle / not facing ----
    {
        ResetAll();
        info.nNumScriptPhones = 1;
        CPhone& phone = info.ms_aPhone[0];
        phone.vecPosition = {0, 0, 0};
        phone.nState = SCRIPT_RINGING_MESSAGEONCE;
        phone.bNearBy = true;
        phone.pEntity = reinterpret_cast<CEntity*>(entityBuf);
        At<void*>(entityBuf, 0x18) = matrixBuf;
        At<float>(matrixBuf, 0x14) = -1;
        playerVehicle = vehicleBuf;
        SetPos(vehicleBuf, 0, 0.5f, 0);
        SetPos(ext_TheCamera, 0, 0, 0);
        info.Update();
        CHECK(findVehicleCount == 3); // original calls it 3x
        CHECK(isInControlCount == 0 && blendCount == 0);
        CHECK(!bPickingUpPhone);
        // On foot but facing away (dot >= -0.85): no pickup.
        ResetAll();
        info.nNumScriptPhones = 1;
        phone.vecPosition = {0, 0, 0};
        phone.nState = SCRIPT_RINGING_MESSAGEONCE;
        phone.bNearBy = true;
        phone.pEntity = reinterpret_cast<CEntity*>(entityBuf);
        At<void*>(entityBuf, 0x18) = matrixBuf;
        At<float>(matrixBuf, 0x14) = 1; // dot/len = +1
        SetPos(pedBuf, 0, 0.5f, 0);
        SetPos(ext_TheCamera, 0, 0, 0);
        info.Update();
        CHECK(blendCount == 0 && !bPickingUpPhone);
    }

    // ---- Update: quiet-repeatedly re-ring timing ----
    {
        ResetAll();
        info.nNumScriptPhones = 1;
        CPhone& phone = info.ms_aPhone[0];
        phone.nState = SCRIPT_QUIET_MESSAGEREPEATEDLY;
        phone.bNearBy = true;
        phone.TimeStuffHappened = 1000;
        SetPos(ext_TheCamera, 0, 0, 0);
        ext_Time = 1000 + 60000;
        info.Update();
        CHECK(phone.nState == SCRIPT_QUIET_MESSAGEREPEATEDLY);
        ext_Time = 1000 + 60001;
        info.Update();
        CHECK(phone.nState ==
              SCRIPT_RINGING_MESSAGEREPEATEDLY_ALREADY);
    }

    // ---- Update: ringing-no-message pulse with rand ----
    {
        ResetAll();
        info.nNumScriptPhones = 1;
        CPhone& phone = info.ms_aPhone[0];
        phone.nState = SCRIPT_RINGING_NOMESSAGE;
        phone.bNearBy = true;
        phone.pEntity = reinterpret_cast<CEntity*>(entityBuf);
        At<void*>(entityBuf, 0x18) = matrixBuf;
        At<void*>(entityBuf, 0x20) = rwObjectBuf;
        At<void*>(rwObjectBuf, 0x08) = rwMatrixBuf;
        SetPos(ext_TheCamera, 0, 0, 0);
        ext_Time = 30080; // gate bit set (see RingScale)
        std::srand(42);
        int expectedRand = std::rand();
        std::srand(42);
        info.Update();
        CHECK_F(At<float>(matrixBuf, 0x28),
                1.0f + (expectedRand & 0x3FF) / 16000.0f);
        CHECK(matrixRwCount == 1);
        CHECK(rwDst == rwMatrixBuf + 0x20);
        CHECK(updateRwFrameCount == 1);
        CHECK(blendCount == 0); // no pickup in this branch
    }

    if (failures == 0)
        std::printf("test_phone_info: all checks passed\n");
    return failures ? 1 : 0;
}
