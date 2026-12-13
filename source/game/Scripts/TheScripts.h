#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"

// CTheScripts — reversed from libGTASA.so arm64 disassembly
// (85 ledger symbols, 0x3F0994..0x57EF94; DWARF: Control/script.h:1002,
// byte_size 1, all members static). Status: reversed, NOT verified on
// device. Field names are INFERENSI from the PC gta-reversed reference;
// every offset/size below is TERAMATI in the target disassembly/symtab.
//
// Coordinator notes (placeholder conflicts to dedupe):
//  - Core/Entity.cpp:149, Buildings/Building.cpp:141 declare a local
//    CTheScripts with ScriptsForBrains; Core/Cheat.cpp:272 declares
//    ClearSpaceForMissionEntity + IsPlayerOnAMission (uint8 there, bool
//    here — same mangling, return type is not encoded);
//    Vehicles/CarCtrl.cpp:434 ForceRandomCarModel;
//    Vehicles/Vehicle.cpp:1451 pActiveScripts as void*;
//    tests/test_building.cpp:227 similar placeholder.

class CEntity;
class CBuilding;
class CObject;
class CPed;
class CVehicle;
class FxSystem_c;
struct RwStream;

// CRunningScript layout placeholder (its own batch reverses the class):
// size 0x130 TERAMATI (ScriptsArray 96 * 0x130, DWARF script.h:409).
// Offsets used by CTheScripts: next +0x00, prev +0x08, name[8] +0x10,
// baseIp +0x18, ip +0x20, stack ptrs +0x28..+0x60, timers +0x10C/+0x110,
// active +0x114, mission +0x116, streamed +0x117, streamedIndex +0x119.
struct CRunningScript {
    char _raw[0x130];
};
VALIDATE_SIZE(CRunningScript, 0x130);

class CTheScripts {
public:
    // ---- nested record types (sizes TERAMATI) ----
    struct tScriptSphere {          // 24 bytes, array of 16
        uint8 used;                 // +0x00
        uint8 _pad1;
        uint16 id;                  // +0x02 generation
        uint32 uniqueId;            // +0x04 id + index
        CVector pos;                // +0x08
        float radius;               // +0x14
    };
    struct tScriptEffectSystem {    // 16 bytes, array of 32
        uint8 used;
        uint8 _pad1;
        uint16 id;
        uint32 _pad4;
        FxSystem_c* fx;             // +0x08
    };
    struct tScriptCheckpoint {      // 16 bytes, array of 20
        uint8 used;
        uint8 _pad1;
        uint16 id;
        uint32 _pad4;
        void* checkpoint;           // +0x08 CCheckpoint*
    };
    struct tScriptSequence {        // 4 bytes, array of 64
        uint8 used;
        uint8 _pad1;
        uint16 id;
    };
    struct tScriptSearchlight {     // 0x98 bytes, array of 8
        uint8 used;                 // +0x00
        uint8 clip;                 // +0x01
        uint8 shadow;               // +0x02 (default 1)
        uint8 state;                // +0x03 0x80 idle, 0x81..0x84 moving
        uint16 id;                  // +0x04 generation
        uint16 _pad6;
        CVector origin;             // +0x08
        CVector target;             // +0x14
        float targetRadius;         // +0x20
        float baseRadius;           // +0x24
        CVector path1;              // +0x28
        CVector path2;              // +0x34
        float pathSpeed;            // +0x40
        uint32 _pad44;
        CEntity* attached;          // +0x48
        CEntity* following;         // +0x50
        CObject* tower;             // +0x58
        CObject* housing;           // +0x60
        CObject* bulb;              // +0x68
        CVector targetSpot;         // +0x70 (written by SearchLightCone)
        CVector axis1;              // +0x7C
        CVector axis2;              // +0x88
        float _f94;                 // +0x94
    };
    struct tBuildingSwap {          // 16 bytes, array of 25
        CBuilding* building;        // +0x00
        int32 newModel;             // +0x08
        int32 oldModel;             // +0x0C
    };
    struct tScriptAttachedAnimGroup { // 20 bytes, array of 8
        int32 model;                // +0x00
        char name[16];              // +0x04
    };
    struct tConnectLod {            // 8 bytes, array of 10
        int32 handleA;
        int32 handleB;
    };
    struct tSwitchCase {            // 8 bytes, array of 75
        int32 value;
        int32 label;
    };
    struct tWaitingBrain {          // 16 bytes, array of 150
        CEntity* entity;            // +0x00
        int16 brainIndex;           // +0x08
        uint16 _padA;
        uint32 _padC;
    };
    struct tUsedObject {            // 28 bytes, array of 395
        char name[24];              // +0x00
        int32 modelIndex;           // +0x18
    };
    struct tScriptRectangle {       // 0x3C bytes, array of 128
        int32 type;                 // +0x00 1..5
        uint8 drawBeforeFade;       // +0x04
        uint8 _pad5;
        int16 textureId;            // +0x06
        float cornerA[2];           // +0x08
        float cornerB[2];           // +0x10
        float angle;                // +0x18
        uint8 color[4];             // +0x1C
        char gxt1[8];               // +0x20
        int16 number1;              // +0x28
        char gxt2[8];               // +0x2A
        int16 number2;              // +0x32
        int32 alignment;            // +0x34
        int32 textboxStyle;         // +0x38
    };
    struct __attribute__((packed)) tScriptText { // 0x44, array of 96;
        float scale[2];             // +0x00 original (unaligned fields)
        uint8 color[4];             // +0x08
        int32 flags;                // +0x0C
        float wrapX;                // +0x10
        float centreSize;           // +0x14
        uint8 bgColor[4];           // +0x18
        uint8 proportional;         // +0x1C
        uint8 dropShadowColor[4];   // +0x1D unaligned in original
        int16 dropShadow;           // +0x21 unaligned
        uint8 _b23;
        uint8 _b24;
        uint8 _pad25[3];
        int32 fontStyle;            // +0x28
        float pos[2];               // +0x2C
        char gxt[8];                // +0x34
        int32 number1;              // +0x3C
        int32 number2;              // +0x40
    };

    // ---- statics (original addresses in comments) ----
    static uint8 DbgFlag;                                   // 0x7414F0
    static uint8 m_nMenuIndex;                              // 0x85F89C
    static CRunningScript ScriptsArray[96];                 // 0x99AE28
    static CRunningScript* pActiveScripts;                  // 0x9A2028
    static CRunningScript* pIdleScripts;                    // 0x9A2030
    static uint8 ScriptSpace[339000];                       // 0x9A2038
    static uint8 LocalVariablesForCurrentMission[4096];     // 0x9F4C70
    static uint8 MissionCleanUp[604];                       // 0x9F5C70
    static uint8 UpsideDownCars[48];                        // 0x9F5ECC
    static uint8 StuckCars[576];                            // 0x9F5EFC
    static uint8 ScriptsForBrains[1400];                    // 0x9F613C
    static uint8 ScriptResourceManager[1800];               // 0x9F66B8
    static uint8 StreamedScripts[3288];                     // 0x9F6DC0
    static tWaitingBrain EntitiesWaitingForScriptBrain[150]; // 0x9F7A98
    static int32 OnAMissionFlag;                            // 0x9F83F8
    static int32 LastMissionPassedTime;                     // 0x9F83FC
    static int32 LastRandomPedId;                           // 0x9F8400
    static tUsedObject UsedObjectArray[395];                // 0x9F8404
    static uint16 NumberOfUsedObjects;                      // 0x9FAF38
    static tScriptSphere ScriptSphereArray[16];             // 0x9FAF3C
    static tScriptText IntroTextLines[96];                  // 0x9FB0BC
    static uint16 NumberOfIntroTextLinesThisFrame;          // 0x9FCA3C
    static uint8 UseTextCommands;                           // 0x9FCA3E
    static uint8 bUseMessageFormatting;                     // 0x9FCA3F
    static uint16 MessageCentre;                            // 0x9FCA40
    static uint16 MessageWidth;                             // 0x9FCA42
    static tScriptRectangle IntroRectangles[128];           // 0x9FCA44
    static uint16 NumberOfIntroRectanglesThisFrame;         // 0x9FE844
    static uint8 ScriptSprites[1024];                       // 0x9FE848 128 CSprite2d
    static tBuildingSwap BuildingSwapArray[25];             // 0x9FEC48
    static CEntity* InvisibilitySettingArray[20];           // 0x9FEDD8
    static int32 SuppressedVehicleModels[40];               // 0x9FEE78
    static int32 VehicleModelsBlockedByScript[20];          // 0x9FEF18
    static tScriptAttachedAnimGroup ScriptAttachedAnimGroups[8]; // 0x9FEF68
    static tConnectLod ScriptConnectLodsObjects[10];        // 0x9FF008
    static uint16 ScriptsUpdated;                           // 0x9FF058
    static uint16 CommandsExecuted;                         // 0x9FF05A
    static uint8 StoreVehicleWasRandom;                     // 0x9FF05C
    static int32 StoreVehicleIndex;                         // 0x9FF060
    static uint8 bUsingAMultiScriptFile;                    // 0x9FF064
    static int32 MultiScriptArray[200];                     // 0x9FF068
    static int32 MainScriptSize;                            // 0x9FF388
    static int32 LargestMissionScriptSize;                  // 0x9FF38C
    static uint16 NumberOfMissionScripts;                   // 0x9FF390
    static uint16 NumberOfExclusiveMissionScripts;          // 0x9FF392
    static int32 LargestNumberOfMissionScriptLocalVariables; // 0x9FF394
    static uint8 bAlreadyRunningAMissionScript;             // 0x9FF398
    static uint8 FailCurrentMission;                        // 0x9FF399
    static int32 ScriptPickupCycleIndex;                    // 0x9FF39C
    static uint8 bMiniGameInProgress;                       // 0x9FF3A0
    static uint8 bDisplayNonMiniGameHelpMessages;           // 0x9FF3A1
    static uint8 bPlayerHasMetDebbieHarry;                  // 0x9FF3A2
    static uint8 RiotIntensity;                             // 0x9FF3A3
    static uint8 bPlayerIsOffTheMap;                        // 0x9FF3A4
    static uint8 RadarZoomValue;                            // 0x9FF3A5
    static uint8 RadarShowBlipOnAllLevels;                  // 0x9FF3A6
    static uint8 HideAllFrontEndMapBlips;                   // 0x9FF3A7
    static uint8 bDisplayHud;                               // 0x9FF3A8
    static float fCameraHeadingWhenPlayerIsAttached;        // 0x9FF3AC
    static float fCameraHeadingStepWhenPlayerIsAttached;    // 0x9FF3B0
    static uint8 bEnableCraneRaise;                         // 0x9FF3B4
    static uint8 bEnableCraneLower;                         // 0x9FF3B5
    static uint8 bEnableCraneRelease;                       // 0x9FF3B6
    static int32 bDrawCrossHair;                            // 0x9FF3B8
    static int32 ForceRandomCarModel;                       // 0x9FF3BC
    static uint8 bAddNextMessageToPreviousBriefs;           // 0x9FF3C0
    static uint8 bScriptHasFadedOut;                        // 0x9FF3C1
    static uint8 bDrawOddJobTitleBeforeFade;                // 0x9FF3C2
    static uint8 bDrawSubtitlesBeforeFade;                  // 0x9FF3C3
    static uint8 CardStack[624];                            // 0x9FF3C4
    static uint16 CardStackPosition;                        // 0x9FF634
    static tScriptEffectSystem ScriptEffectSystemArray[32]; // 0x9FF638
    static tScriptSearchlight ScriptSearchLightArray[8];    // 0x9FF838
    static uint16 NumberOfScriptSearchLights;               // 0x9FFCF8
    static tScriptCheckpoint ScriptCheckpointArray[20];     // 0x9FFD00
    static uint16 NumberOfScriptCheckpoints;                // 0x9FFE40
    static tScriptSequence ScriptSequenceTaskArray[64];     // 0x9FFE42
    static uint16 NumberOfEntriesStillToReadForSwitch;      // 0x9FFF42
    static int32 ValueToCheckInSwitchStatement;             // 0x9FFF44
    static uint8 SwitchDefaultExists;                       // 0x9FFF48
    static int32 SwitchDefaultAddress;                      // 0x9FFF4C
    static uint16 NumberOfEntriesInSwitchTable;             // 0x9FFF50
    static tSwitchCase SwitchJumpTable[75];                 // 0x9FFF54

    // ---- functions (ledger address per function) ----
    static void RemoveScriptTextureDictionary();            // 0x3F0994
    static void PrintListSizes();                           // 0x3F25A0
    static void DrawScriptSpritesAndRectangles(uint8 beforeFade); // 0x3F2898
    static void Init();                                     // 0x3F2AB0
    static void WipeLocalVariableMemoryForMissionScript();  // 0x3F36EC
    static bool CheckScriptVersion(unsigned long long, char*);          // 0x3F372C
    static CRunningScript* StartNewScript(uint8* ip);       // 0x3F38D8
    static CRunningScript* StartNewScript(uint8* ip, uint16 index); // 0x3F39B4
    static int32 GetScriptIndexFromPointer(CRunningScript*); // 0x3F3AB8
    static void Process();                                  // 0x3F3AD8
    static void StartTestScript();                          // 0x3F407C
    static bool IsPlayerOnAMission();                       // 0x3F4158
    static bool CheckStreamedScriptVersion(RwStream*, char*); // 0x3F748C
    static char* CurrentMissionName();                      // 0x3F7494
    static void ClearAllSuppressedCarModels();              // 0x3F8CB0
    static void AddToSuppressedCarModelArray(int32 model);  // 0x3F8CD4
    static bool HasCarModelBeenSuppressed(int32 model);     // 0x3F8D2C
    static void RemoveFromSuppressedCarModelArray(int32 model); // 0x3F8D68
    static void ClearAllVehicleModelsBlockedByScript();     // 0x3F8DB0
    static void AddToVehicleModelsBlockedByScript(int32 model); // 0x3F8DD4
    static bool HasVehicleModelBeenBlockedByScript(int32 model); // 0x3F8F08
    static void RemoveFromVehicleModelsBlockedByScript(int32 model); // 0x3F902C
    static void AddToWaitingForScriptBrainArray(CEntity*, int16); // 0x3F96A4
    static void RemoveFromWaitingForScriptBrainArray(CEntity*, int16); // 0x3F98B8
    static void ProcessWaitingForScriptBrainArray();        // 0x3F9D20
    static void ReinitialiseSwitchStatementData();          // 0x3FF450
    static void AddToSwitchJumpTable(int32 value, int32 label); // 0x3FF490
    static void UseSwitchJumpTable(int32* outLabel);        // 0x3FF4B8
    static void InitialiseConnectLodObjects(uint16 index);  // 0x3FFB48
    static void InitialiseAllConnectLodObjects();           // 0x3FFB60
    static void AddToListOfConnectedLodObjects(CObject*, CObject*); // 0x3FFB84
    static bool ScriptConnectLodsFunction(int32, int32);    // 0x3FFD40
    static void InitialiseSpecialAnimGroup(uint16 index);   // 0x404844
    static void InitialiseSpecialAnimGroupsAttachedToCharModels(); // 0x404868
    static void AddToListOfSpecialAnimGroupsAttachedToCharModels(int32, char*); // 0x4048B8
    static bool ScriptAttachAnimGroupToCharModel(int32, char*); // 0x404A6C
    static void AddToInvisibilitySwapArray(CEntity*, bool visible); // 0x413E6C
    static void AddToBuildingSwapArray(CBuilding*, int32 oldModel, int32 newModel); // 0x415DE0
    static int32 GetActualScriptThingIndex(int32 ref, uint8 type); // 0x415E9C
    static uint32 AddScriptSphere(uint32 id, CVector pos, float radius); // 0x41606C
    static void RemoveScriptSphere(int32 ref);              // 0x4160CC
    static int32 GetUniqueScriptThingIndex(int32 index, uint8 type); // 0x41611C
    static int32 GetNewUniqueScriptThingIndex(int32 index, uint8 type); // 0x4161A0
    static void DrawScriptSpheres();                        // 0x416348
    static void UndoBuildingSwaps();                        // 0x4163DC
    static void UndoEntityInvisibilitySettings();           // 0x416430
    static bool IsPedStopped(CPed*);                        // 0x416974
    static void HighlightImportantArea(unsigned long long id, float, float, float, float, float); // 0x416A58
    static void DrawDebugCube(float, float, float, float, float, float); // 0x416B04
    static void DrawDebugSquare(float, float, float, float); // 0x416B08
    static bool IsVehicleStopped(CVehicle*);                // 0x417B5C
    static void HighlightImportantAngledArea(unsigned long long id, float, float, float, float,
                                            float, float, float, float, float); // 0x418300
    static void DrawDebugAngledCube(float, float, float, float, float,
                                    float, float, float, float, float); // 0x4184A4
    static void DrawDebugAngledSquare(float, float, float, float,
                                      float, float, float, float); // 0x4184A8
    static void ScriptDebugLine3D(float, float, float, float, float, float,
                                  uint32, uint32);          // 0x4199E0
    static void ScriptDebugCircle2D(float, float, float, float, int32 rgba); // 0x4199E4
    static void RenderTheScriptDebugLines();                // 0x419BDC
    static void ClearSpaceForMissionEntity(const CVector& pos, CEntity*); // 0x419BE0
    static void RemoveThisPed(CPed*);                       // 0x419EB8
    static void CleanUpThisPed(CPed*);                      // 0x419FCC
    static void CleanUpThisVehicle(CVehicle*);              // 0x41A2B0
    static void CleanUpThisObject(CObject*);                // 0x41A320
    static void ReadObjectNamesFromScript();                // 0x41A384
    static void UpdateObjectIndices();                      // 0x41A4A8
    static void ReadMultiScriptFileOffsetsFromScript();     // 0x41A520
    static uint32 AddScriptEffectSystem(FxSystem_c*);       // 0x4252EC
    static void RemoveScriptEffectSystem(int32 ref);        // 0x425324
    static uint32 AddScriptSearchLight(float, float, float, CEntity*,
                                       float, float, float, float, float); // 0x425358
    static void RemoveScriptSearchLight(int32 ref);         // 0x425464
    static bool IsPointWithinSearchLight(CVector& point, int32 index); // 0x425574
    static bool IsEntityWithinSearchLight(int32 ref, CEntity*); // 0x425648
    static bool IsEntityWithinAnySearchLight(CEntity*, int32* outRef); // 0x425750
    static void MoveSearchLightBetweenTwoPoints(int32 ref, float, float, float,
                                                float, float, float, float); // 0x42587C
    static void MoveSearchLightToEntity(int32 ref, CEntity*, float speed); // 0x425948
    static void MoveSearchLightToPointAndStop(int32 ref, float, float, float, float); // 0x4259CC
    static void AttachSearchlightToSearchlightObject(int32 ref, CObject*, CObject*,
                                                     CObject*, float, float, float); // 0x425A50
    static void ProcessAllSearchLights();                   // 0x425B80
    static void RenderAllSearchLights();                    // 0x425F78
    static uint32 AddScriptCheckpoint(float, float, float, float, float, float,
                                      float radius, int32 type); // 0x4260D4
    static void RemoveScriptCheckpoint(int32 ref);          // 0x426214
    static void SaveAfter();                                // 0x57BADC
    static void LoadAfter();                                // 0x57C7BC
    static void Save();                                     // 0x57D88C
    static void Load();                                     // 0x57E500
    static void DoScriptSetupAfterPoolsHaveLoaded();        // 0x57EF94
};

VALIDATE_SIZE(CTheScripts::tScriptSphere, 24);
VALIDATE_SIZE(CTheScripts::tScriptEffectSystem, 16);
VALIDATE_SIZE(CTheScripts::tScriptCheckpoint, 16);
VALIDATE_SIZE(CTheScripts::tScriptSequence, 4);
VALIDATE_SIZE(CTheScripts::tScriptSearchlight, 0x98);
VALIDATE_OFFSET(CTheScripts::tScriptSearchlight, targetSpot, 0x70);
VALIDATE_SIZE(CTheScripts::tBuildingSwap, 16);
VALIDATE_SIZE(CTheScripts::tScriptAttachedAnimGroup, 20);
VALIDATE_SIZE(CTheScripts::tConnectLod, 8);
VALIDATE_SIZE(CTheScripts::tSwitchCase, 8);
VALIDATE_SIZE(CTheScripts::tWaitingBrain, 16);
VALIDATE_SIZE(CTheScripts::tUsedObject, 28);
VALIDATE_SIZE(CTheScripts::tScriptRectangle, 0x3C);
VALIDATE_SIZE(CTheScripts::tScriptText, 0x44);
VALIDATE_OFFSET(CTheScripts::tScriptText, fontStyle, 0x28);
