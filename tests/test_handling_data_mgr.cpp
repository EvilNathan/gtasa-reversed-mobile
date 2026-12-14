// Host tests for HandlingDataMgr.cpp (cHandlingDataMgr,
// 12 ledger rows). Stubs: CFileMgr/CFileLoader are reversed
// classes, so their functional stubs are weak (real TUs win
// when linked); cTransmission (unmapped) and the data
// symbols are strong. No libc/libm/std/new/delete or
// vtable/typeinfo stubs. Reversed, NOT verified.
#include <cmath>
#include <cstdio>
#include <cstring>
#include <new>

#include "../source/game/Core/FileLoader.h"
#include "../source/game/Core/FileMgr.h"
#include "../source/game/Vehicles/HandlingDataMgr.h"

#define WEAK __attribute__((weak))

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            failures++;                                                 \
        }                                                               \
    } while (0)
#define CHECKF(a, b) CHECK(std::fabs((a) - (b)) < 1e-5f)

// --- Strong stubs / data (not yet reversed) ---
char VehicleNames[210][14] = {};
CVehicleAnimGroup CVehicleAnimGroupData::m_vehicleAnimGroups[64];

static int transmissionCtorCount = 0;
static int initGearRatiosCount = 0;
void stub_transmission_ctor(void*) asm("_ZN13cTransmissionC1Ev");
void stub_transmission_ctor(void*) { transmissionCtorCount++; }
void cTransmission::InitGearRatios() { initGearRatiosCount++; }

// --- Weak functional stubs (reversed classes) ---
static char setDirLog[4][16];
static int setDirCount = 0;
static int closeCount = 0;
WEAK void CFileMgr::SetDir(const char* dir) {
    std::strncpy(setDirLog[setDirCount++ & 3], dir, 15);
}
WEAK unsigned long long CFileMgr::OpenFile(const char* name,
                                           const char* mode) {
    CHECK(std::strcmp(name, "HANDLING.CFG") == 0);
    CHECK(std::strcmp(mode, "rb") == 0);
    return 42;
}
WEAK int32 CFileMgr::CloseFile(unsigned long long file) {
    CHECK(file == 42);
    closeCount++;
    return 0;
}

static char lineQueue[16][512];
static int lineCount = 0;
static int linePos = 0;
WEAK char* CFileLoader::LoadLine(unsigned long long file) {
    CHECK(file == 42);
    if (linePos >= lineCount)
        return nullptr;
    return lineQueue[linePos++];
}
static void queueLine(const char* s) {
    std::strncpy(lineQueue[lineCount++], s, 511);
}

static cHandlingDataMgr mgr;

int main() {
    // Every entry filled: an empty entry has strlen 0 and
    // FindExactWord matches anything against it (quirk).
    for (int i = 0; i < 210; i++)
        std::snprintf(VehicleNames[i], 14, "V%03d", i);
    std::strcpy(VehicleNames[0], "LANDSTAL");
    std::strcpy(VehicleNames[1], "BRAVURA");
    std::strcpy(VehicleNames[162], "BIKEONE");
    std::strcpy(VehicleNames[175], "BOATONE");
    std::strcpy(VehicleNames[186], "FLYONE");
    std::strcpy(VehicleNames[209], "LASTONE");

    CHECK(sizeof(cHandlingDataMgr) == 0xC624);
    CHECK(sizeof(tHandlingData) == 0xE0);
    CHECK(sizeof(tBikeHandlingData) == 0x40);
    CHECK(sizeof(tFlyingHandlingData) == 0x58);
    CHECK(sizeof(tBoatHandlingData) == 0x3C);

    // Ctor: 210 transmission ctors, then memset zero (quirk).
    mgr.m_fWheelFriction = 7.0f;
    mgr.m_aHandlingData[5].fMass = 7.0f;
    transmissionCtorCount = 0;
    new (&mgr) cHandlingDataMgr();
    CHECK(transmissionCtorCount == 210);
    CHECK(mgr.m_fWheelFriction == 0.0f);
    CHECK(mgr.m_aHandlingData[5].fMass == 0.0f);

    // FindExactWord, incl. prefix-match and do-while quirks.
    char word1[] = "BRAVURA";
    char word2[] = "NOPE";
    char word3[] = "BRAVURAX";
    CHECK(mgr.FindExactWord(word1, &VehicleNames[0][0], 14, 210) == 1);
    CHECK(mgr.FindExactWord(word2, &VehicleNames[0][0], 14, 210) == 210);
    CHECK(mgr.FindExactWord(word3, &VehicleNames[0][0], 14, 210) == 1);
    char word0[] = "LANDSTAL";
    CHECK(mgr.FindExactWord(word0, &VehicleNames[0][0], 14, 0) == 0);
    CHECK(mgr.FindExactWord(word2, &VehicleNames[0][0], 14, 0) == 0);

    // GetHandlingId.
    CHECK(mgr.GetHandlingId("LANDSTAL") == 0);
    CHECK(mgr.GetHandlingId("FLYONE") == 186);
    CHECK(mgr.GetHandlingId("LASTONE") == 209);
    CHECK(mgr.GetHandlingId("NOPE") == 210);
    CHECK(mgr.GetHandlingId("LANDSTALX") == 210);

    // Pointers, incl. element-0 quirk out of range.
    CHECK(mgr.GetPointer(3) == &mgr.m_aHandlingData[3]);
    CHECK(mgr.GetBikePointer(162) == &mgr.m_aBikeHandlingData[0]);
    CHECK(mgr.GetBikePointer(174) == &mgr.m_aBikeHandlingData[12]);
    CHECK(mgr.GetFlyingPointer(186) == &mgr.m_aFlyingHandlingData[0]);
    CHECK(mgr.GetFlyingPointer(209) == &mgr.m_aFlyingHandlingData[23]);
    CHECK(mgr.GetFlyingPointer(185) == &mgr.m_aFlyingHandlingData[0]);
    CHECK(mgr.GetFlyingPointer(210) == &mgr.m_aFlyingHandlingData[0]);
    CHECK(mgr.GetBoatPointer(175) == &mgr.m_aBoatHandlingData[0]);
    CHECK(mgr.GetBoatPointer(186) == &mgr.m_aBoatHandlingData[11]);
    CHECK(mgr.GetBoatPointer(174) == &mgr.m_aBoatHandlingData[0]);
    CHECK(mgr.GetBoatPointer(187) == &mgr.m_aBoatHandlingData[0]);

    // ConvertDataToGameUnits, drag < 0.01 path: flat velocity
    // drops exactly one 0.01 step (sign quirk in the loop).
    tHandlingData hand = {};
    hand.nVehicleID = 0;
    hand.fMass = 1000.0f;
    hand.fDragCoeff = 0.0f;
    hand.nPercentSubmerged = 50;
    hand.fCollisionDamageMultiplier = 2.0f;
    hand.fBrakeDeceleration = 10.0f;
    hand.Transmission.m_nDriveType = 'R';
    hand.Transmission.m_fMaxVelocity = 180.0f;
    hand.Transmission.m_fEngineAcceleration = 10.0f;
    initGearRatiosCount = 0;
    mgr.ConvertDataToGameUnits(&hand);
    CHECK(initGearRatiosCount == 1);
    CHECKF(hand.fOneOverMass, 0.001f);
    CHECKF(hand.fBuoyancyConstant, 16.0f);
    CHECKF(hand.fCollisionDamageMultiplier, 4.0f);
    CHECKF(hand.fBrakeDeceleration, 0.004f);
    CHECKF(hand.Transmission.m_fMaxFlatVelocity, 0.99f);
    CHECKF(hand.Transmission.m_fMaxVelocity, 0.99f * 1.2f);
    CHECKF(hand.Transmission.m_fMaxReverseVelocity, -0.297f);
    CHECKF(hand.Transmission.m_fEngineAcceleration, 0.002f);

    // ConvertDataToWorldUnits inverse, drive '4' factor.
    hand.Transmission.m_nDriveType = '4';
    mgr.ConvertDataToWorldUnits(&hand);
    CHECKF(hand.fCollisionDamageMultiplier, 2.0f);
    CHECKF(hand.fBrakeDeceleration, 10.0f);
    CHECKF(hand.Transmission.m_fEngineAcceleration,
           0.002f / 0.0004f / 0.25f);

    // id 0x26 and hFlags branches.
    tHandlingData hand2 = {};
    hand2.nVehicleID = 0x26;
    hand2.fMass = 100.0f;
    hand2.nPercentSubmerged = 100;
    hand2.Transmission.m_fMaxVelocity = 180.0f;
    mgr.ConvertDataToGameUnits(&hand2);
    CHECKF(hand2.Transmission.m_fMaxFlatVelocity, 1.0f);
    CHECKF(hand2.Transmission.m_fMaxReverseVelocity, -1.0f);
    hand2.nVehicleID = 7;
    hand2.hFlags = 0x01000000;
    hand2.Transmission.m_fMaxVelocity = 180.0f;
    mgr.ConvertDataToGameUnits(&hand2);
    CHECKF(hand2.Transmission.m_fMaxFlatVelocity, 1.0f / 1.2f);
    CHECKF(hand2.Transmission.m_fMaxReverseVelocity, -0.25f / 1.2f);
    // Bike-range id: reverse is fixed -0.05.
    hand2.hFlags = 0;
    hand2.nVehicleID = 165;
    hand2.fDragCoeff = 0.0f;
    hand2.Transmission.m_fMaxVelocity = 180.0f;
    hand2.Transmission.m_fEngineAcceleration = 10.0f;
    mgr.ConvertDataToGameUnits(&hand2);
    CHECKF(hand2.Transmission.m_fMaxReverseVelocity, -0.05f);

    // Bike angle conversions.
    tBikeHandlingData bike = {};
    bike.fMaxBankAngle = 30.0f;
    bike.fFullAnimAngle = 30.0f;
    bike.fWheelieBalancePoint = 30.0f;
    bike.fStoppieBalancePoint = 0.0f;
    mgr.ConvertBikeDataToGameUnits(&bike);
    CHECKF(bike.fMaxBankAngle, 0.5f);
    CHECKF(bike.fFullAnimAngle, 0.5235988f);
    CHECKF(bike.fWheelieBalancePoint, 0.5f);
    mgr.ConvertBikeDataToWorldUnits(&bike);
    CHECKF(bike.fMaxBankAngle, 30.0f);
    CHECKF(bike.fFullAnimAngle, 30.0f);
    CHECKF(bike.fWheelieBalancePoint, 30.0f);

    // LoadHandlingData over stubbed lines.
    queueLine("; a comment");
    queueLine("LANDSTAL 1700 3000 2.0 0 0 -0.1 85 0.7 0.8 0.5 5 "
              "180 30 50 R P 10 0.5 1 30 1.2 0.1 0 0.28 -0.15 "
              "0.5 0.3 0.25 0.5 35000 1000 0 1 1 0");
    queueLine("! BIKEONE 0.5 0.6 0.7 0.8 30 30 0.1 0.2 0.3 0.4 "
              "30 0 0.9 1.0 1.1");
    queueLine("$ FLYONE 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 "
              "16 17 18 19 20 21");
    queueLine("% BOATONE 1 2 3 4 5 6 7 8 9 10 11 12 13 14");
    queueLine("^ 2 1 3 1 0 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1 "
              "0.1 0.2 0.3 0.4 0.5 1 10 2 20 3 30 4 40 7");
    queueLine(";the end");
    queueLine("BRAVURA 9999 1 1 0 0 0 50 1 1 1 5 100 10 10 R P "
              "1 1 0 10 1 1 1 1 1 1 1 1 1 100 0 0 1 1 0");
    setDirCount = 0;
    closeCount = 0;
    mgr.LoadHandlingData();
    CHECK(setDirCount == 2);
    CHECK(std::strcmp(setDirLog[0], "DATA") == 0);
    CHECK(std::strcmp(setDirLog[1], "") == 0);
    CHECK(closeCount == 1);

    tHandlingData& loaded = mgr.m_aHandlingData[0];
    CHECK(loaded.nVehicleID == 0);
    CHECKF(loaded.fMass, 1700.0f);
    CHECKF(loaded.fTurnMass, 3000.0f);
    CHECK(loaded.nPercentSubmerged == 85);
    CHECK(loaded.Transmission.m_nNumberOfGears == 5);
    CHECK(loaded.Transmission.m_nDriveType == 'R');
    CHECK(loaded.Transmission.m_nEngineType == 'P');
    CHECK(loaded.bABS);
    CHECK(loaded.mFlags == 0x1000);
    CHECK(loaded.hFlags == 0);
    CHECK(loaded.Transmission.m_nFlags == 0);
    CHECK(loaded.nMonetaryValue == 35000);
    CHECK(loaded.HeadLightType == 1 && loaded.AnimGroup == 0);
    // Converted to game units after the line.
    CHECK(loaded.Transmission.m_fMaxFlatVelocity < 1.0f);
    CHECK(loaded.Transmission.m_fMaxFlatVelocity > 0.8f);
    CHECKF(loaded.Transmission.m_fEngineAcceleration,
           30.0f * 0.4f * 0.0004f * 0.5f);
    // Line after ';the end' not loaded.
    CHECK(mgr.m_aHandlingData[1].fMass == 0.0f);

    tBikeHandlingData& loadedBike = mgr.m_aBikeHandlingData[0];
    CHECK(loadedBike.nVehicleID == 162);
    CHECKF(loadedBike.fLeanFwdCOMMult, 0.5f);
    CHECKF(loadedBike.fMaxBankAngle, 0.5f); // sin(30 deg)
    CHECKF(loadedBike.fFullAnimAngle, 0.5235988f);
    CHECKF(loadedBike.fFrontBalanceMult, 1.1f);

    tFlyingHandlingData& loadedFly = mgr.m_aFlyingHandlingData[0];
    CHECK(loadedFly.nVehicleID == 186);
    CHECKF(loadedFly.fThrust, 1.0f);
    CHECKF(loadedFly.vecTurnRes.x, 16.0f);
    CHECKF(loadedFly.vecSpeedRes.z, 21.0f);

    tBoatHandlingData& loadedBoat = mgr.m_aBoatHandlingData[0];
    CHECK(loadedBoat.nVehicleID == 175);
    CHECKF(loadedBoat.fThrustOffsetY, 1.0f);
    CHECKF(loadedBoat.vecMoveResistance.x, 8.0f);
    CHECKF(loadedBoat.vecTurnResistance.z, 13.0f);
    CHECKF(loadedBoat.Look_L_R_CamHeight, 14.0f);

    CVehicleAnimGroup& group =
        CVehicleAnimGroupData::m_vehicleAnimGroups[2];
    CHECK(group.m_firstGroup == 1 + 0x58);
    CHECK(group.m_secondGroup == 3 + 0x58);
    // bit0 from nonzero token, bit1 from zero token (inverted).
    CHECK(group.m_flags == 3);
    CHECK(group.m_specialFlags == 7);
    CHECKF(group.m_criticalBlendTimes[0], 0.1f);
    CHECKF(group.m_criticalBlendTimes[4], 0.5f);
    CHECKF(group.m_processDoorStartTimes[0], 1.0f);
    CHECKF(group.m_processDoorStartTimes[3], 4.0f);
    CHECKF(group.m_processDoorStopTimes[0], 10.0f);
    CHECKF(group.m_processDoorStopTimes[3], 40.0f);

    // Initialise: empty file, coefficients set afterwards.
    lineCount = 0;
    linePos = 0;
    mgr.Initialise();
    CHECKF(mgr.m_fCoefficientOfRestitution, 0.1f);
    CHECKF(mgr.m_fWheelFriction, 0.9f);
    CHECKF(mgr.m_aResistanceTable[0], 1.0f);
    CHECKF(mgr.m_aResistanceTable[1], 0.8f);
    CHECKF(mgr.m_aResistanceTable[2], 0.98f);

    if (failures == 0)
        std::printf("test_handling_data_mgr: all checks passed\n");
    return failures != 0;
}
