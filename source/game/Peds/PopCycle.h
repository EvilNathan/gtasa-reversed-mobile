#pragma once

#include "../../core/Types.h"

// CPopCycle -- Peds/PopCycle.cpp in the original (Initialise in
// Core/Init_overlay.cpp). All 23 ledger rows reimplemented in
// PopCycle.cpp from the arm64 disassembly of the locked target
// build (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Static-only class: DWARF byte_size 1 (TERAMATI, PopCycle.h:67).
// Table dimensions uint8[12][2][20] / uint8[12][2][20][18] are
// DWARF TERAMATI: [timeIndex][timeOfWeek][zoneType]([group]).

class CZone;
class CZoneInfo;
enum ePedType : int32;

class CPopCycle {
public:
    // ---- statics (addresses/sizes TERAMATI via llvm-nm -S) ----
    static uint8 m_nMaxNumPeds[12][2][20];    // 0xC8DCF8
    static uint8 m_nMaxNumCars[12][2][20];    // 0xC8DED8
    static uint8 m_nPercDealers[12][2][20];   // 0xC8E0B8
    static uint8 m_nPercGang[12][2][20];      // 0xC8E298
    static uint8 m_nPercCops[12][2][20];      // 0xC8E478
    static uint8 m_nPercOther[12][2][20];     // 0xC8E658
    static uint8 m_nPercTypeGroup[12][2][20][18]; // 0xC8E838
    static int32 m_nCurrentTimeIndex;         // 0xC909F8
    static int32 m_nCurrentTimeOfWeek;        // 0xC909FC
    static int32 m_nCurrentZoneType;          // 0xC90A00
    static CZoneInfo* m_pCurrZoneInfo;        // 0xC90A08
    static CZone* m_pCurrZone;                // 0xC90A10
    static float m_fCurrentZoneDodgyness;     // 0xC90A18
    static bool m_bCurrentZoneIsGangArea;     // 0xC90A1C
    static float m_fPercDealers;              // 0xC90A20
    static float m_fPercGangs;                // 0xC90A24
    static float m_fPercCops;                 // 0xC90A28
    static float m_fPercOther;                // 0xC90A2C
    static float m_NumDealers_Peds;           // 0xC90A30
    static float m_NumGangs_Peds;             // 0xC90A34
    static float m_NumCops_Peds;              // 0xC90A38
    static float m_NumOther_Peds;             // 0xC90A3C
    static float m_NumDealers_Cars;           // 0xC90A40
    static float m_NumGangs_Cars;             // 0xC90A44
    static float m_NumCops_Cars;              // 0xC90A48
    static float m_NumOther_Cars;             // 0xC90A4C

    // ---- 23 ledger functions ----
    static void Initialise();                 // 0x55DD5C
    static void Update();                     // 0x5C9C1C
    static void UpdatePercentages();          // 0x5C9E60
    static void UpdateDealerStrengths();      // 0x5CA2F4
    static void UpdateAreaDodgyness();        // 0x5CA40C
    static void UpdateIsGangArea();           // 0x5CA4D8
    static void Display();                    // 0x5CA524 (empty)
    static int32 PickGangToCreateMembersOf(); // 0x5CA528
    // arg names INFERENSI: true suppresses gang / cop creation.
    static bool FindNewPedType(ePedType* type, int32* model,
                               bool noGang, bool noCop); // 0x5CA75C
    static int32 GetCurrentPercDealers();     // 0x5CAC04
    static int32 GetCurrentPercGangs();       // 0x5CAC48
    static int32 GetCurrentPercCops();        // 0x5CAC8C
    static int32 GetCurrentPercOther_Cars();  // 0x5CACD0
    static int32 GetCurrentPercOther_Peds();  // 0x5CAD14
    static int32 GetCurrentMaxNumPeds();      // 0x5CADF0
    static int32 GetCurrentMaxNumCars();      // 0x5CAE34
    static int32 PickPedMIToStreamInForCurrentZone(); // 0x5CAE78
    static bool IsPedAppropriateForCurrentZone(int32 model); // 0x5CB0B4
    static bool IsPedInGroup(int32 model, int32 group);      // 0x5CB1C8
    static int32 GetCurrentPercTypeGroup(int32 group);       // 0x5CB2C0
    static int32 PickARandomGroupOfOtherPeds();              // 0x5CB30C
    static void PlayerKilledADealer();        // 0x5CB3DC
    static bool PedIsAcceptableInCurrentZone(int32 model);   // 0x5CB400
};

VALIDATE_SIZE(CPopCycle, 1);
