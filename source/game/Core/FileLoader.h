#pragma once

#include "../../core/Types.h"

// CFileLoader + its two file-format structs — Core/FileLoader.cpp
// in the original (DWARF decl FileLoader.h:130, byte_size 0x01:
// empty class, all members static; CFileObjectInstance
// FileLoader.h:35 size 0x28, CFileCarGenerator FileLoader.h:72
// size 0x30). All 52 ledger symbols reimplemented in
// FileLoader.cpp from the arm64 disassembly of the locked target
// (libGTASA.so SHA-256 12527bfd...), 0x4D007C..0x4D25F0 and
// 0x551CEC..0x5572BC. Status: reversed, NOT yet verified on
// device (see ledger).
//
// Layouts below are DWARF byte_size/member offsets of the locked
// build (TERAMATI), not the PC gta-reversed ones. Member names
// are INFERENSI from use where DWARF only gave offsets.
//
// Notable quirks kept as-is (TERAMATI, details in the .cpp):
//  - LoadLine(file) turns ',' into ' ', LoadLine(buffer) doesn't.
//  - LoadClumpFile(stream) returns true when no clump chunk is
//    found; StartLoadClumpFile likewise returns the failed
//    RwStreamFindChunk result (false) without setting it.
//  - LoadCollisionFile(name) dereferences a null CColModel when
//    the model had none (the freshly created one is discarded).
//  - LoadScene stops parsing the whole file at a "path" section
//    header; ReloadObjectTypes is an empty stub.

class CEntity;
class CColModel;
class CBoundingBox;
struct RpAtomic;
struct RpClump;
struct RwStream;
struct RwTexDictionary;

// One "inst" line of an IPL file (size 0x28, DWARF).
class CFileObjectInstance {
public:
    float posx; // 0x00
    float posy; // 0x04
    float posz; // 0x08
    float quatx; // 0x0C
    float quaty; // 0x10
    float quatz; // 0x14
    float quatw; // 0x18
    int32 instanceIndex; // 0x1C
    union {              // 0x20
        int32 areaCodeAndFlags;
        struct {
            uint32 areacode : 8;
            uint32 flags : 24;
        };
    };
    int32 lodIndex; // 0x24
};

VALIDATE_SIZE(CFileObjectInstance, 0x28);
VALIDATE_OFFSET(CFileObjectInstance, posx, 0x0);
VALIDATE_OFFSET(CFileObjectInstance, quatx, 0xC);
VALIDATE_OFFSET(CFileObjectInstance, instanceIndex, 0x1C);
VALIDATE_OFFSET(CFileObjectInstance, areaCodeAndFlags, 0x20);
VALIDATE_OFFSET(CFileObjectInstance, lodIndex, 0x24);

// One "cars" line of an IPL file (size 0x30, DWARF).
class CFileCarGenerator {
public:
    float m_x;          // 0x00
    float m_y;          // 0x04
    float m_z;          // 0x08
    float m_r;          // 0x0C, radians in the file
    int32 m_modelID;    // 0x10
    int32 m_col1;       // 0x14
    int32 m_col2;       // 0x18
    int32 m_flagVal;    // 0x1C
    int32 m_alarmChance;  // 0x20
    int32 m_lockedChance; // 0x24
    int32 m_minDelay;     // 0x28
    int32 m_maxDelay;     // 0x2C
};

VALIDATE_SIZE(CFileCarGenerator, 0x30);
VALIDATE_OFFSET(CFileCarGenerator, m_modelID, 0x10);
VALIDATE_OFFSET(CFileCarGenerator, m_maxDelay, 0x2C);

class CFileLoader {
public:
    static char ms_line[512]; // 0xBC0FC4

    static char* LoadLine(unsigned long long file); // 0x4D007C
    static char* LoadLine(uint8** buffer,
                          int32& size); // 0x4D0108
    static RpClump* LoadAtomicFile2Return(const char* name); // 0x4D01C4
    static RpAtomic* SetRelatedModelInfoCB(RpAtomic* atomic,
                                           void* data); // 0x4D0364
    static bool LoadAtomicFile(RwStream* stream,
                               uint32 modelId); // 0x4D046C
    static bool LoadClumpFile(RwStream* stream,
                              uint32 modelId); // 0x4D054C
    static bool StartLoadClumpFile(RwStream* stream,
                                   uint32 modelId); // 0x4D071C
    static bool FinishLoadClumpFile(RwStream* stream,
                                    uint32 modelId); // 0x4D07A4
    static bool LoadCollisionFile(uint8* buffer, uint32 size,
                                  uint8 area); // 0x4D0840
    static void LoadCollisionModel(uint8* buffer, CColModel& model,
                                   const char* name); // 0x4D0AA0
    static void LoadCollisionModelVer2(uint8* buffer, uint32 size,
                                       CColModel& model,
                                       const char* name); // 0x4D0E74
    static void LoadCollisionModelVer3(uint8* buffer, uint32 size,
                                       CColModel& model,
                                       const char* name); // 0x4D1294
    static void LoadCollisionModelVer4(uint8* buffer, uint32 size,
                                       CColModel& model,
                                       const char* name); // 0x4D1928
    static void LoadBoundingBox(uint8* buffer,
                                CBoundingBox& box); // 0x4D1E98
    static CEntity* LoadObjectInstance(const char* line); // 0x4D206C
    static CEntity*
    LoadObjectInstance(CFileObjectInstance* instance,
                       const char* name); // 0x4D20FC
    static void LoadCarGenerator(CFileCarGenerator* generator,
                                 int32 area); // 0x4D25F0

    static void LoadLevel(const char* name); // 0x551CEC
    static RwTexDictionary*
    LoadTexDictionary(const char* name); // 0x55223C
    static void AddTexDictionaries(RwTexDictionary* dst,
                                   RwTexDictionary* src); // 0x5522C0
    static void LoadCollisionFile(const char* name,
                                  uint8 area); // 0x5522DC
    static void LoadAtomicFile(const char* name); // 0x5524A0
    static void LoadClumpFile(const char* name);  // 0x552518
    static void LoadObjectTypes(const char* name); // 0x5525AC
    static void LoadScene(const char* name);       // 0x553DBC
    static void SaveTexDictionary(RwTexDictionary* dict,
                                  const char* name); // 0x554644
    static RpAtomic* FindRelatedModelInfoCB(RpAtomic* atomic,
                                            void* data); // 0x5546C8
    static int32 LoadObject(const char* line);           // 0x5547BC
    static int32 LoadTimeObject(const char* line);       // 0x554970
    static int32 LoadWeaponObject(const char* line);     // 0x554B80
    static int32 LoadClumpObject(const char* line);      // 0x554C54
    static int32 LoadAnimatedClumpObject(const char* line); // 0x554D14
    static int32 LoadVehicleObject(const char* line);    // 0x554EA4
    static int32 LoadPedObject(const char* line);        // 0x5553E4
    static int32 LoadPathHeader(const char* line,
                                int32& group); // 0x55565C
    static void LoadPedPathNode(const char* line, int32 group,
                                int32 node); // 0x555694
    static void LoadCarPathNode(const char* line, int32 group,
                                int32 node, bool boat); // 0x5557F8
    static void Load2dEffect(const char* line);         // 0x55598C
    static void LoadTXDParent(const char* line);        // 0x556280
    static void ReloadObjectTypes(const char* name);    // 0x556340
    static void ReloadPaths(const char* name);          // 0x556344
    static void LoadZone(const char* line);             // 0x556794
    static void LoadCullZone(const char* line);         // 0x556840
    static void LoadOcclusionVolume(const char* line,
                                    const char* filename); // 0x55696C
    static void LoadAudioZone(const char* line);           // 0x556A84
    static void LoadEntryExit(const char* line);           // 0x556B80
    static void LoadGarage(const char* line);              // 0x556D64
    static void LoadPickup(const char* line);              // 0x556E14
    static void LoadCarGenerator(const char* line,
                                 int32 area); // 0x556EA8
    static void LoadStuntJump(const char* line);        // 0x556F2C
    static void LoadTimeCyclesModifier(const char* line); // 0x557000
    static bool LoadCollisionFileFirstTime(uint8* buffer,
                                           uint32 size,
                                           uint8 area); // 0x5570C0
};

VALIDATE_SIZE(CFileLoader, 0x1);
