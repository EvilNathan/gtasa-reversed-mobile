#pragma once

#include "../../core/Types.h"
#include "../Control/CarGenerator.h"

// CTheCarGenerators — original in Vehicles/cargen.cpp +
// SaveLoad/savegame_overlay.cpp (DWARF decl Vehicles/cargen.h:159,
// byte_size 0x01: empty class, all members static). All 6 ledger
// symbols reimplemented in TheCarGenerators.cpp from the arm64
// disassembly of the locked target build (SHA-256
// 12527bfd...c6af11): Save 0x580004, Load 0x58016C,
// Process 0x690560, CreateCarGenerator 0x6905FC,
// RemoveCarGenerators 0x690764, Init 0x6907A8.
// Status: reversed, NOT verified on device.
// Claims are TERAMATI unless marked otherwise.
//
// CCarGenerator (element type) is reversed separately in
// Control/CarGenerator.h and reused here. Inline-only DWARF
// declarations with no ledger symbol (GetCarGenerator,
// AddSpecialPlate) are not declared; their bodies are
// BELUM TERBUKTI from this binary.
//
// Statics (TERAMATI addresses/sizes):
//   CarGeneratorArray 0xCA27B0 CCarGenerator[500] (0x3E80)
//   NumOfCarGenerators 0xCA6630 int32
//   ProcessCounter 0xCA6634 uint8
//   GenerateEvenIfPlayerIsCloseCounter 0xCA6635 uint8
//   m_SpecialPlateHandler 0xCA6638 CSpecialPlateHandler (0xF4)

// TSpecialPlate — DWARF cargen.h:31 typedef of an anonymous
// struct, 0x10 bytes (15 of them fill CSpecialPlateHandler up to
// m_nSpecialPlates at 0xF0). Field split TERAMATI from Init
// (int32 = -1 at +0x00, byte = 0 at +0x04); field names
// INFERENSI.
struct TSpecialPlate {
    int32 generatorIndex; // 0x00, -1 = empty (INFERENSI name)
    char plateText[12];   // 0x04 (INFERENSI name)
};

VALIDATE_SIZE(TSpecialPlate, 0x10);
VALIDATE_OFFSET(TSpecialPlate, generatorIndex, 0x00);
VALIDATE_OFFSET(TSpecialPlate, plateText, 0x04);

// CSpecialPlateHandler — DWARF cargen.h:39, byte_size 0xF4.
// Only the data layout is defined here; its 4 ledger methods
// (Init/Add/Find/Remove, cargen.cpp) are a separate class and
// are NOT reversed in this file — declared only so callers can
// bind. Integrator: dedupe if a dedicated header appears.
class CSpecialPlateHandler {
public:
    TSpecialPlate m_aSpecialPlates[15]; // 0x00
    int32 m_nSpecialPlates;             // 0xF0

    void Init();                    // 0x68F268, not reversed here
    void Add(int32 index, char* plate);   // 0x68F490, ditto
    int32 Find(int32 index, char* out);   // 0x68F2EC, ditto
    void Remove(int32 index);       // 0x68F4E0, ditto
};

VALIDATE_SIZE(CSpecialPlateHandler, 0xF4);
VALIDATE_OFFSET(CSpecialPlateHandler, m_aSpecialPlates, 0x00);
VALIDATE_OFFSET(CSpecialPlateHandler, m_nSpecialPlates, 0xF0);

class CTheCarGenerators {
public:
    static CCarGenerator CarGeneratorArray[500];
    static int32 NumOfCarGenerators;
    static uint8 ProcessCounter;
    static uint8 GenerateEvenIfPlayerIsCloseCounter;
    static CSpecialPlateHandler m_SpecialPlateHandler;

    static void Init();    // 0x6907A8
    // Parameter names INFERENSI from the CCarGenerator fields
    // they fill (same order as CCarGenerator::Setup); types and
    // const-ness TERAMATI from DWARF. Bool8 params are uint8
    // (mangling h, not bool b). Returns slot index or -1.
    static int32 CreateCarGenerator(
        const float x, const float y, const float z,
        const float heading, const int32 model,
        const int16 remap1, const int16 remap2,
        const uint8 highPriority, const uint8 chanceOfAlarm,
        const uint8 chanceOfLocked, const uint16 minDelay,
        const uint16 maxDelay, const uint8 level,
        const uint8 ignorePopulationLimit); // 0x6905FC
    static void RemoveCarGenerators(uint8 level); // 0x690764
    static void Process();                        // 0x690560
    static bool Save();                           // 0x580004
    static bool Load();                           // 0x58016C
};

VALIDATE_SIZE(CTheCarGenerators, 0x01);
