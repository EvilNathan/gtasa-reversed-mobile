#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h" // CVector

// CAudioZones — original Audio/audiozones.cpp (DWARF decl
// Audio/audiozones.h:58, size 0x01: empty, all-static class, no
// vtable, no instance members). All 5 ledger symbols are
// reimplemented in AudioZones.cpp from the arm64 disassembly of
// the locked target build (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11),
// 0x49BBDC..0x49C06C. Status: reversed, NOT verified on device.
// Claims are TERAMATI (DWARF/disassembly/relocations of the
// locked build) unless marked INFERENSI / BELUM TERBUKTI.
// gta-reversed PC was not used.
//
// Layout (TERAMATI, DWARF audiozones.h:18-78):
//   CAudioZoneData (0x0C): m_Name char[8] @0x00, m_Sound Int16
//     @0x08, m_bActive Int16 1-bit bitfield @0x0A (DW_AT_bit_size
//     1, DW_AT_byte_size 2). The other 15 bits are never written
//     by these functions except preserved on m_bActive stores
//     (bfxil / and+orr on the low byte, TERAMATI).
//   CAudioSphere (0x1C): + m_Coors CVector @0x0C, m_Range float
//     @0x18.
//   CAudioBox (0x18): + Int16 m_iMinX/Y/Z @0x0C/0x0E/0x10,
//     m_iMaxX/Y/Z @0x12/0x14/0x16. Coordinates are fixed-point
//     with 3 fractional bits: RegisterAudioBox stores
//     trunc(value * 8) (fcvtzs #3), the Get* accessors and
//     Update read value = stored * 0.125f (TERAMATI).
//   CAudioBox::GetMinX/Y/Z, GetMaxX/Y/Z are declared at
//     audiozones.h:39-44 (DWARF) but have no out-of-line symbol
//     in the locked build (inlined at call sites, TERAMATI);
//     spelled inline below. Their exact original spelling
//     (multiply vs divide by 8) is BELUM TERBUKTI; the inlined
//     code multiplies by 0.125f.
//   CAudioZones statics (addresses TERAMATI, nm/relocations):
//     m_aSpheres[3] @0xBB9550, m_aBoxes[158] @0xBB95A4,
//     m_NumSpheres @0xBBA474, m_NumBoxes @0xBBA478,
//     m_NumActiveSpheres @0xBBA47C, m_NumActiveBoxes @0xBBA480,
//     m_aActiveSpheres[10] @0xBBA484, m_aActiveBoxes[10]
//     @0xBBA4AC, m_bRenderAudioZones bool @0xBBA4D4.
//   LastUpdateCoors (CVector @0xBBA4D8, external symbol, no
//     class) is defined in AudioZones.cpp; whether the original
//     declares it in the header or the .cpp is BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Audio/AEAmbienceTrackManager.cpp and
//   Audio/AEAudioEnvironment.cpp each declare local partial
//   CAudioZoneData/CAudioSphere/CAudioBox/CAudioZones copies.
//   Their m_bActive is a plain int16, not the DWARF 1-bit
//   bitfield (same size/offsets, different value semantics:
//   assigning bool there stores 1, here -1). Replace with this
//   header.
// - Core/GameLogic.cpp declares a local CAudioZones::Update;
//   Core/Game.cpp and Control/EntryExit.cpp asm-label
//   Init/Update; Core/FileLoader.cpp asm-labels
//   RegisterAudioBox/RegisterAudioSphere. Signatures agree
//   with this header; replace with it.
// - tests/collision_stubs.cpp weak-stubs all 5 functions and
//   the 6 statics it references; tests/test_game.cpp,
//   test_game_logic.cpp and test_entry_exit.cpp stub
//   Init/Update, test_ae_ambience_track_manager.cpp and
//   test_ae_audio_environment.cpp define the statics strong.
//   The strong definitions in AudioZones.cpp must replace
//   those.

class CAudioZoneData {
public:
    char m_Name[8];        // 0x00
    int16 m_Sound;         // 0x08
    int16 m_bActive : 1;   // 0x0A (1 bit of the Int16 container)
};
VALIDATE_SIZE(CAudioZoneData, 0xC);
VALIDATE_OFFSET(CAudioZoneData, m_Name, 0x00);
VALIDATE_OFFSET(CAudioZoneData, m_Sound, 0x08);
// m_bActive is a bitfield: no offsetof; DWARF places its
// container at 0x0A (TERAMATI).

class CAudioSphere : public CAudioZoneData {
public:
    CVector m_Coors; // 0x0C
    float m_Range;   // 0x18
};
VALIDATE_SIZE(CAudioSphere, 0x1C);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CAudioSphere, m_Coors, 0x0C);
VALIDATE_OFFSET(CAudioSphere, m_Range, 0x18);
#pragma GCC diagnostic pop

class CAudioBox : public CAudioZoneData {
public:
    int16 m_iMinX; // 0x0C
    int16 m_iMinY; // 0x0E
    int16 m_iMinZ; // 0x10
    int16 m_iMaxX; // 0x12
    int16 m_iMaxY; // 0x14
    int16 m_iMaxZ; // 0x16

    // Declared audiozones.h:39-44, no out-of-line symbol;
    // inlined form multiplies by 0.125f (TERAMATI).
    float GetMinX() { return m_iMinX * 0.125f; }
    float GetMinY() { return m_iMinY * 0.125f; }
    float GetMinZ() { return m_iMinZ * 0.125f; }
    float GetMaxX() { return m_iMaxX * 0.125f; }
    float GetMaxY() { return m_iMaxY * 0.125f; }
    float GetMaxZ() { return m_iMaxZ * 0.125f; }
};
VALIDATE_SIZE(CAudioBox, 0x18);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CAudioBox, m_iMinX, 0x0C);
VALIDATE_OFFSET(CAudioBox, m_iMinY, 0x0E);
VALIDATE_OFFSET(CAudioBox, m_iMinZ, 0x10);
VALIDATE_OFFSET(CAudioBox, m_iMaxX, 0x12);
VALIDATE_OFFSET(CAudioBox, m_iMaxY, 0x14);
VALIDATE_OFFSET(CAudioBox, m_iMaxZ, 0x16);
#pragma GCC diagnostic pop

class CAudioZones {
public:
    static CAudioSphere m_aSpheres[3];   // 0xBB9550
    static CAudioBox m_aBoxes[158];      // 0xBB95A4
    static int32 m_NumSpheres;           // 0xBBA474
    static int32 m_NumBoxes;             // 0xBBA478
    static int32 m_NumActiveSpheres;     // 0xBBA47C
    static int32 m_NumActiveBoxes;       // 0xBBA480
    static int32 m_aActiveSpheres[10];   // 0xBBA484
    static int32 m_aActiveBoxes[10];     // 0xBBA4AC
    static bool m_bRenderAudioZones;     // 0xBBA4D4

    // 0x49BBDC. Zeroes m_NumSpheres, m_NumBoxes,
    // m_NumActiveSpheres, m_NumActiveBoxes only (TERAMATI);
    // LastUpdateCoors and m_bRenderAudioZones are untouched.
    static void Init();

    // 0x49BC10. Recomputes the active sphere/box lists for
    // coors. Unless forceUpdate is set, the recompute is
    // skipped when (CTimer::m_FrameCounter & 0xF) != 6 and
    // coors moved < 20.0f from LastUpdateCoors (TERAMATI).
    // Parameter names INFERENSI.
    static void Update(bool forceUpdate, CVector coors);

    // 0x49BE08. Appends a sphere at m_aSpheres[m_NumSpheres++]
    // with strcpy into the 8-byte m_Name and no bounds check on
    // the 3-entry array (quirks, TERAMATI). Parameter names
    // INFERENSI; destinations TERAMATI.
    static void RegisterAudioSphere(char* name, int32 sound,
                                    bool active, float x, float y,
                                    float z, float range);

    // 0x49BEAC. Appends a box at m_aBoxes[m_NumBoxes++] with
    // strcpy into the 8-byte m_Name, coordinates stored as
    // trunc(value * 8) Int16, and no bounds check on the
    // 158-entry array (quirks, TERAMATI). Parameter names
    // INFERENSI; destinations TERAMATI.
    static void RegisterAudioBox(char* name, int32 sound,
                                 bool active, float minX,
                                 float minY, float minZ, float maxX,
                                 float maxY, float maxZ);

    // 0x49BF88. Sets m_bActive = active on every sphere and box
    // whose m_Name strcasecmp-matches name (case-insensitive,
    // no early exit; TERAMATI).
    static void SwitchAudioZone(char* name, bool active);
};
VALIDATE_SIZE(CAudioZones, 0x1);
