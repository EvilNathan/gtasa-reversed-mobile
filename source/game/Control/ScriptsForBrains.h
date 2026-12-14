#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"

// CScriptsForBrains — script "brains" attached to peds/objects.
// Original in Control/script10.cpp, declared Control/script.h:260
// (DWARF byte_size 0x578 = 70 x script_brain_struct[0x14]).
// All 16 ledger CScriptsForBrains rows (C1+C2 alias at 0x3F91C8
// plus 14 methods, 0x3F91C8..0x3F9D20) are reimplemented in
// ScriptsForBrains.cpp from the arm64 disassembly/DWARF of the
// locked target build (libGTASA.so SHA-256 12527bfd...c6af11).
// Status: reversed, NOT yet verified on device (verified only
// after Farhan's real-device test). Claims are TERAMATI
// (DWARF/disassembly of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI. Quirks of the original are kept
// and noted in ScriptsForBrains.cpp.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Scripts/TheScripts.h stores this object as
//   `static uint8 ScriptsForBrains[1400]` and TheScripts.cpp
//   declares a local CScriptsForBrains whose
//   StartNewStreamedScriptBrain takes int32 as third parameter
//   (mangles differently from the original uint8/Bool8); the
//   real type is this header.
// - ScriptsForBrains.cpp reaches CEntity/CPed/CObject fields by
//   raw offset and every external through asm-labelled
//   declarations, so no other repo header is included there.

class CEntity;
class CObject;
class CPedGenerator;

using Bool8 = uint8; // DWARF Bool8; same ABI/mangling as uint8

// script_brain_struct (script.h:222, DWARF size 0x14).
struct script_brain_struct {
    int16 StreamedScriptIndex;  // 0x00, -1 = empty slot
    int8 TypeOfBrain;           // 0x02, eBrainType below
    int8 ObjectGroupingID;      // 0x03
    Bool8 bBrainActive;         // 0x04
    uint8 _pad5[3];             // 0x05..0x07, never written (quirk)
    float ObjectBrainActivationRange; // 0x08
    union {                     // 0x0C, size 0x08
        struct {
            int16 PedModelOrPedGeneratorIndex; // +0x00
            uint16 PercentageChance;           // +0x02
            uint32 Pad;                        // +0x04
        } RandomPedData;
        char ScriptName[8];
    };
};

VALIDATE_SIZE(script_brain_struct, 0x14);
VALIDATE_OFFSET(script_brain_struct, StreamedScriptIndex, 0x00);
VALIDATE_OFFSET(script_brain_struct, TypeOfBrain, 0x02);
VALIDATE_OFFSET(script_brain_struct, ObjectGroupingID, 0x03);
VALIDATE_OFFSET(script_brain_struct, bBrainActive, 0x04);
VALIDATE_OFFSET(script_brain_struct, ObjectBrainActivationRange, 0x08);
VALIDATE_OFFSET(script_brain_struct, RandomPedData, 0x0C);
VALIDATE_OFFSET(script_brain_struct, ScriptName, 0x0C);

class CScriptsForBrains {
public:
    // Unnamed enum in DWARF (script.h:264); enumerator names and
    // values TERAMATI, the enum type name is INFERENSI.
    enum eBrainType : int32 {
        PED_STREAMED = 0,
        OBJECT_STREAMED = 1,
        PED_GENERATOR_STREAMED = 2,
        CODE_PED = 3,
        CODE_OBJECT = 4,
        CODE_ATTRACTOR_PED = 5,
    };

    script_brain_struct ScriptBrainArray[70]; // 0x00

    CScriptsForBrains(); // 0x3F91C8 (C1/C2)
    void Init();         // 0x3F9200
    void SwitchAllObjectBrainsWithThisID(int8 id, bool on); // 0x3F9238
    void AddNewScriptBrain(int16 streamedScriptIndex,
                           int16 pedModelOrGeneratorIndex,
                           uint16 percentageChance, int8 typeOfBrain,
                           int8 objectGroupingID,
                           float activationRange); // 0x3F926C
    void AddNewStreamedScriptBrainForCodeUse(
        int16 streamedScriptIndex, char* scriptName,
        int8 typeOfBrain); // 0x3F92EC
    void CheckIfNewEntityNeedsScript(CEntity* entity, int8 typeOfBrain,
                                     CPedGenerator* pedGenerator); // 0x3F9378
    void StartOrRequestNewStreamedScriptBrain(uint8 index,
                                              CEntity* entity,
                                              int8 typeOfBrain,
                                              Bool8 flag); // 0x3F946C
    void StartNewStreamedScriptBrain(uint8 index, CEntity* entity,
                                     Bool8 flag); // 0x3F9718
    int16 GetIndexOfScriptBrainWithThisName(const char* name,
                                            int8 typeOfBrain); // 0x3F994C
    void StartOrRequestNewStreamedScriptBrainWithThisName(
        const char* name, CEntity* entity, int8 typeOfBrain); // 0x3F99B0
    void RequestAttractorScriptBrainWithThisName(
        const char* name); // 0x3F9A44
    void MarkAttractorScriptBrainWithThisNameAsNoLongerNeeded(
        const char* name); // 0x3F9AFC
    Bool8 HasAttractorScriptBrainWithThisNameLoaded(
        const char* name); // 0x3F9B7C
    void StartAttractorScriptBrainWithThisName(const char* name,
                                               CEntity* entity,
                                               Bool8 flag); // 0x3F9C08
    Bool8 IsObjectWithinBrainActivationRange(
        CObject* object, const CVector& pos); // 0x3F9CA4
};

VALIDATE_SIZE(CScriptsForBrains, 0x578);
VALIDATE_OFFSET(CScriptsForBrains, ScriptBrainArray, 0x00);
