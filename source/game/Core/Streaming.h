#pragma once

#include "../../core/Types.h"
#include "Entity.h" // CEntity, CLink<T> forward declaration
#include "Vector.h" // CVector

// CStreaming + CStreamingInfo + CStreamingFile + CLoadedCarGroup
// (declaration only) + CDirectory (declaration only) — originals
// in Renderer/streaming.cpp + Renderer/streaming.h (DWARF decl
// streaming.h:140/214/224), with the mobile overlay bodies in
// Core/FileLoader_overlay.cpp (Init/Init2/LoadCdDirectory),
// Core/Init_overlay.cpp (ReadIniFile) and
// SaveLoad/savegame_overlay.cpp (Save/Load). All 120 ledger
// CStreaming symbols are reimplemented in Streaming.cpp from the
// arm64 disassembly of the locked target build
// (0x391320..0x39C1A4, 0x553DB8, 0x5572F8, 0x55782C, 0x5578FC,
// 0x55EC48, 0x579470, 0x5794D8), plus the 12 CStreamingInfo
// symbols (0x391114..0x39131C) and the free SortRequests
// (0x396930) from the same TU. Status: reversed, NOT yet
// verified on device. Claims are TERAMATI (DWARF/disassembly of
// the locked build) unless marked INFERENSI / BELUM TERBUKTI.
//
// Mobile layout notes (TERAMATI, differs from PC):
// - CStreamingInfo is 0x14 bytes and its list links are int16
//   indices into ms_aInfoForModel (via ms_pArrayBase), not
//   pointers. m_status sits at +0x10, after m_cdPosn/m_cdSize.
// - ms_aInfoForModel has 26316 entries (DWARF type + nm size
//   0x807F0). Model-id ranges observed in the code: DFF
//   0..19999, then TXD/COL/IPL/DAT/IFP/RRR/SCM blocks and the
//   special models at the tail; exact block boundaries are
//   pinned where the disassembly compares against them (see
//   Streaming.cpp), not taken from PC.
// - ms_files has 8 slots of 0x30 (CStreamingFile); the first
//   two images are TEXDB\GTA3.IMG and TEXDB\GTA_INT.IMG
//   (InitImageList). ms_channel is StreamChannel[2] of 0x98.
// - CStreaming itself is static-only (DWARF byte_size 1).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Collision/Collision.h defines its own CLink<T>/CLinkList<T>
//   and a stub CStreaming (LoadAllRequestedModels only); it
//   cannot be included together with this header. The
//   CLink/CLinkList below are the same DWARF layout.
// - Core/Entity.cpp, Buildings/Building.cpp and
//   Animation/CutsceneMgr.cpp declare placeholder CStreaming
//   subsets / asm-labelled ms_aInfoForModel +
//   ms_disableStreaming; the real declarations below supersede
//   them (same mangled names).
// - tests/collision_stubs.cpp weak-stubs several CStreaming
//   methods and ms_aInfoForModel/ms_disableStreaming data; the
//   strong definitions in Streaming.cpp win at link time.
// - Core/World.h (CPtrList/CSector/CWorld) is not included
//   here: CPtrList is forward-declared for the signatures and
//   Streaming.cpp walks the lists by DWARF offset, so this
//   header does not depend on the World batch landing first.
// - ModelInfo/ModelInfo.h (CModelInfo::ms_modelInfoPtrs) is
//   likewise not included; Streaming.cpp redeclares the table
//   minimally, matching Entity.cpp's convention.

class CPtrList; // Core/PtrList.h (layout in World.h)

// CLink<T> / CLinkList<T> (Templates/LinkList.h; CLink size
// 0x18, CLinkList size 0x68, DWARF). Same layout as the copy in
// Collision/Collision.h; only the operations CStreaming inlines
// are reproduced here.
template <typename T>
class CLink {
public:
    T item;         // 0x00
    CLink* m_pPrev; // 0x08
    CLink* m_pNext; // 0x10
};

VALIDATE_SIZE(CLink<CEntity*>, 0x18);
VALIDATE_OFFSET(CLink<CEntity*>, item, 0x0);
VALIDATE_OFFSET(CLink<CEntity*>, m_pPrev, 0x8);
VALIDATE_OFFSET(CLink<CEntity*>, m_pNext, 0x10);

template <typename T>
class CLinkList {
public:
    CLink<T> m_firstLink;     // 0x00 sentinel, used list head
    CLink<T> m_lastLink;      // 0x18 sentinel, used list tail
    CLink<T> m_firstFreeLink; // 0x30 sentinel, free list head
    CLink<T> m_lastFreeLink;  // 0x48 sentinel, free list tail
    CLink<T>* m_pStore;       // 0x60

    // Unlink a node from whichever list it is in (inlined in
    // the original at every call site, TERAMATI).
    static void RemoveLink(CLink<T>* link) {
        link->m_pPrev->m_pNext = link->m_pNext;
        link->m_pNext->m_pPrev = link->m_pPrev;
    }
    // Insert at the head of the used / free list (TERAMATI).
    void InsertLink(CLink<T>* link) {
        link->m_pPrev = &m_firstLink;
        link->m_pNext = m_firstLink.m_pNext;
        m_firstLink.m_pNext->m_pPrev = link;
        m_firstLink.m_pNext = link;
    }
    void InsertFreeLink(CLink<T>* link) {
        link->m_pPrev = &m_firstFreeLink;
        link->m_pNext = m_firstFreeLink.m_pNext;
        m_firstFreeLink.m_pNext->m_pPrev = link;
        m_firstFreeLink.m_pNext = link;
    }
    // Take the first free link, or nullptr when the free list
    // is empty (TERAMATI in AddEntity: sentinel comparison).
    CLink<T>* GetFirstFreeLink() {
        CLink<T>* link = m_firstFreeLink.m_pNext;
        return link == &m_lastFreeLink ? nullptr : link;
    }
};

VALIDATE_SIZE(CLinkList<CEntity*>, 0x68);
VALIDATE_OFFSET(CLinkList<CEntity*>, m_firstLink, 0x0);
VALIDATE_OFFSET(CLinkList<CEntity*>, m_lastLink, 0x18);
VALIDATE_OFFSET(CLinkList<CEntity*>, m_firstFreeLink, 0x30);
VALIDATE_OFFSET(CLinkList<CEntity*>, m_lastFreeLink, 0x48);
VALIDATE_OFFSET(CLinkList<CEntity*>, m_pStore, 0x60);

// CStreamingInfo::m_status values. The numeric values are
// TERAMATI from every status test/store in the disassembly;
// the enumerator names are INFERENSI (no DWARF enum exists for
// them in this build).
enum eStreamingStatus : uint8 {
    STREAMING_STATUS_NOT_LOADED = 0,
    STREAMING_STATUS_LOADED = 1,
    STREAMING_STATUS_REQUESTED = 2,
    STREAMING_STATUS_READING = 3,
    STREAMING_STATUS_FINISHING = 4,
};

// CStreamingInfo::m_flags bits / RequestModel flags argument.
// Bit values TERAMATI from the disassembly; names INFERENSI
// from how each bit is used (mission/game-required bits are
// the ones SetMissionDoesntRequireModel clears, etc.).
enum eStreamingFlags : uint8 {
    STREAMING_KEEP_IN_MEMORY = 1,
    STREAMING_GAME_REQUIRED = 2,
    STREAMING_MISSION_REQUIRED = 4,
    STREAMING_PRIORITY_REQUEST = 8,
    STREAMING_DONT_REMOVE = 16,
    STREAMING_NOFADE = 32,
};

// CStreamingInfo (streaming.h:140, size 0x14, DWARF). List
// links are int16 indices relative to ms_pArrayBase; -1 means
// "no neighbour" (TERAMATI GetNext/GetPrev/AddToList).
class CStreamingInfo {
public:
    int16 m_nextIndex;    // 0x00
    int16 m_prevIndex;    // 0x02
    int16 m_nextModelOnCd; // 0x04
    uint8 m_flags;        // 0x06
    uint8 m_image;        // 0x07
    uint32 m_cdPosn;      // 0x08
    uint32 m_cdSize;      // 0x0C
    uint8 m_status;       // 0x10
    // 0x11..0x13 tail padding (never written, TERAMATI Init)

    static CStreamingInfo* ms_pArrayBase; // 0x8F2178

    void Init();                           // 0x391114
    void AddToList(CStreamingInfo* head);  // 0x391130
    void RemoveFromList();                 // 0x391184
    CStreamingInfo* GetNext();             // 0x3911C8
    CStreamingInfo* GetPrev();             // 0x3911F8
    void SetNext(CStreamingInfo* next);    // 0x391228
    void SetPrev(CStreamingInfo* prev);    // 0x391260
    bool InList();                         // 0x391298
    uint32 GetCdPosn();                    // 0x3912A8
    uint32 GetCdSize();                    // 0x3912CC
    bool GetCdPosnAndSize(uint32& posn, uint32& size); // 0x3912D4
    void SetCdPosnAndSize(uint32 posn, uint32 size);   // 0x391318

    // Inline-only in DWARF (no symbol; bodies TERAMATI from
    // the inlined sequences at the call sites).
    int32 GetStatus() { return m_status; }
    void SetStatus(int32 status) { m_status = static_cast<uint8>(status); }
    void ClearFlags() { m_flags = 0; }
    uint8 GetFlags() { return m_flags; }
    void ClearFlag(int32 flag) {
        m_flags = static_cast<uint8>(m_flags & ~flag);
    }
    void SetFlag(int32 flag) {
        m_flags = static_cast<uint8>(m_flags | flag);
    }
    uint8 IsFlagSet(int32 flag) { return m_flags & flag; }
    int16 GetNextModelOnCd() { return m_nextModelOnCd; }
    void SetNextModelOnCd(int16 next) { m_nextModelOnCd = next; }
    void SetCdImage(int32 image) { m_image = static_cast<uint8>(image); }
    uint8 GetCdImage() { return m_image; }
    static void SetArrayBase(CStreamingInfo* base) { ms_pArrayBase = base; }
};

VALIDATE_SIZE(CStreamingInfo, 0x14);
VALIDATE_OFFSET(CStreamingInfo, m_nextIndex, 0x0);
VALIDATE_OFFSET(CStreamingInfo, m_prevIndex, 0x2);
VALIDATE_OFFSET(CStreamingInfo, m_nextModelOnCd, 0x4);
VALIDATE_OFFSET(CStreamingInfo, m_flags, 0x6);
VALIDATE_OFFSET(CStreamingInfo, m_image, 0x7);
VALIDATE_OFFSET(CStreamingInfo, m_cdPosn, 0x8);
VALIDATE_OFFSET(CStreamingInfo, m_cdSize, 0xC);
VALIDATE_OFFSET(CStreamingInfo, m_status, 0x10);

// CStreamingFile (streaming.h:214, size 0x30, DWARF).
struct CStreamingFile {
    char m_name[40];   // 0x00
    bool m_bRegister;  // 0x28
    // 0x29..0x2B padding
    int32 m_lsn;       // 0x2C (CdStream handle, TERAMATI)
};

VALIDATE_SIZE(CStreamingFile, 0x30);
VALIDATE_OFFSET(CStreamingFile, m_name, 0x0);
VALIDATE_OFFSET(CStreamingFile, m_bRegister, 0x28);
VALIDATE_OFFSET(CStreamingFile, m_lsn, 0x2C);

// CLoadedCarGroup (Peds/Population.h:71, size 0x2E, DWARF).
// Declaration only: the bodies live in Population.cpp
// (0x5D0F6C..0x5D19B0), not yet reversed; the mangled names
// below match the binary so the calls link against the real
// implementations when that class lands.
class CLoadedCarGroup {
public:
    int16 aMembers[23]; // 0x00

    void Clear();                    // 0x5D1370
    void AddMember(int32 model);     // 0x5D1388
    void RemoveMember(int32 model);  // 0x5D14A4
    int32 GetMember(int32 index);    // 0x5D1344
    int32 CountMembers();            // 0x5D16DC
    int32 PickRandomCar(bool a, bool b); // 0x5D0F6C
    void SortBasedOnUsage();         // 0x5D1850
    int32 PickLeastUsedModel(int32 arg); // 0x5D18F0
};

VALIDATE_SIZE(CLoadedCarGroup, 0x2E);
VALIDATE_OFFSET(CLoadedCarGroup, aMembers, 0x0);

// CDirectory (Core/Directory.h:13, size 0x18, DWARF).
// Declaration only: bodies in Core/Directory.cpp
// (0x4CA0B8..0x4CA468), not yet reversed.
class CDirectory {
public:
    struct DirectoryInfo { // size 0x20, DWARF
        uint32 posn;       // 0x00
        uint16 size;       // 0x04
        uint16 realSize;   // 0x06
        char name[24];     // 0x08
    };

    DirectoryInfo* m_pDirInfo; // 0x00
    int32 m_size;              // 0x08
    int32 m_number;            // 0x0C
    bool m_bOwnBuffer;         // 0x10

    CDirectory();              // 0x4CA0B8
    CDirectory(int32 size);    // 0x4CA0C0
    ~CDirectory();             // 0x4CA108
    void Init(int32 size, void* buffer); // 0x4CA124
    void AddItem(const DirectoryInfo& item); // 0x4CA134
    void ReadDirFile(const char* name);      // 0x4CA174
    bool WriteDirFile(const char* name);     // 0x4CA278
    bool FindItem(const char* name);         // 0x4CA2D4
    bool FindItem(const char* name, uint32& posn, uint32& size); // 0x4CA334
    bool FindItem(uint32 hash, uint32& posn, uint32& size);      // 0x4CA3C8
    DirectoryInfo* FindItem(const char* name, int32& index);     // no symbol
    void Empty();              // no symbol (inlined/dead)
    bool IsEmpty();            // no symbol (inlined/dead)
};

VALIDATE_SIZE(CDirectory::DirectoryInfo, 0x20);
VALIDATE_OFFSET(CDirectory::DirectoryInfo, posn, 0x0);
VALIDATE_OFFSET(CDirectory::DirectoryInfo, size, 0x4);
VALIDATE_OFFSET(CDirectory::DirectoryInfo, realSize, 0x6);
VALIDATE_OFFSET(CDirectory::DirectoryInfo, name, 0x8);
VALIDATE_SIZE(CDirectory, 0x18);
VALIDATE_OFFSET(CDirectory, m_pDirInfo, 0x0);
VALIDATE_OFFSET(CDirectory, m_size, 0x8);
VALIDATE_OFFSET(CDirectory, m_number, 0xC);
VALIDATE_OFFSET(CDirectory, m_bOwnBuffer, 0x10);

// Free function from streaming.cpp (0x396930); sorts the
// request array in place. Declared here because
// LoadAllRequestedModels calls it.
void SortRequests(CStreamingInfo** start, CStreamingInfo** end);

class CStreaming {
public:
    // Status (streaming.h:229, DWARF enumerators TERAMATI).
    enum Status : int32 {
        STATUS_IDLE = 0,
        STATUS_LOADING = 1,
        STATUS_LOADING_LARGEFILE = 2,
        STATUS_ERROR = 3,
    };

    // StreamChannel (streaming.h:236, size 0x98, DWARF).
    struct StreamChannel {
        int32 currentLoading[16]; // 0x00
        int32 bufferOffset[16];   // 0x40
        Status status;            // 0x80
        int32 loadTime;           // 0x84
        int32 loadStart;          // 0x88
        int32 loadSize;           // 0x8C
        int32 attempts;           // 0x90
        int32 error;              // 0x94
    };

    // Static data (addresses TERAMATI via nm; types DWARF
    // streaming.h:414..537). Initial values where the binary
    // has them in .data are reproduced in Streaming.cpp.
    static uint32 ms_memoryAvailable;      // 0x85EBD8, init in .data
    static bool ms_disableStreaming;       // 0x8F2180
    static CStreamingInfo ms_aInfoForModel[26316]; // 0x8F2184
    static uint32 ms_imageOffsets[6];      // 0x972974
    static uint32 ms_imageSizes[6];        // 0x97298C
    static uint32 ms_interiorImageOffsets[2]; // 0x9729A4
    static uint32 ms_imageSize;            // 0x9729AC
    static uint32 ms_lastImageRead;        // 0x9729B0
    static CStreamingInfo* ms_pStartLoadedList;    // 0x9729B8
    static CStreamingInfo* ms_pEndLoadedList;      // 0x9729C0
    static CStreamingInfo* ms_pStartRequestedList; // 0x9729C8
    static CStreamingInfo* ms_pEndRequestedList;   // 0x9729D0
    static int32 ms_numModelsRequested;    // 0x9729D8
    static int32 ms_memoryUsed;            // 0x9729DC
    static bool ms_bEnableRequestListPurge; // 0x9729E0
    static CLoadedCarGroup ms_vehiclesLoaded; // 0x9729E2
    static int32 desiredNumVehiclesLoaded; // 0x85EBDC, init in .data
    static int32 ms_currentZoneType;       // 0x972A10
    static int32 ms_pedsLoaded[8];         // 0x972A14
    static int32 ms_NextPedToLoadFromGroup[18]; // 0x972A34
    static int32 ms_numPedsLoaded;         // 0x972A7C
    static int16 ms_loadedGangs;           // 0x972A80
    static int16 ms_loadedGangCars;        // 0x972A82
    static int32 ms_lastCullZone;          // 0x972A84
    static int32 ms_numPriorityRequests;   // 0x972A88
    static bool m_bStreamHarvesterModelsThisFrame; // 0x972A8C
    static bool m_bHarvesterModelsRequested;       // 0x972A8D
    static int32 ms_oldSectorX;            // 0x972A90
    static int32 ms_oldSectorY;            // 0x972A94
    static int32 ms_channelError;          // 0x972A98
    static int32 ms_bIsInitialised;        // 0x972A9C
    static StreamChannel ms_channel[2];    // 0x972AA0
    static char* ms_pStreamingBuffer[2];   // 0x972BD8
    static int32 ms_streamingBufferSize;   // 0x972BD0
    static bool ms_bLoadingBigModel;       // 0x972BE8
    static CStreamingFile ms_files[8];     // 0x972BEC
    static bool m_bBoatsNeeded;            // 0x972D6C
    static CDirectory* ms_pExtraObjectsDir; // 0x972D70
    static CLinkList<CEntity*> ms_rwObjectInstances; // 0x972D78

    // --- Ledger symbols (address = locked build) ---
    static void Init();                    // 0x553DB8 (b Init2)
    static void Init2();                   // 0x5572F8
    static void ReadIniFile();             // 0x55EC48
    static void ReInit();                  // 0x3916DC
    static void Update();                  // 0x392478
    static bool IsInitialised();           // 0x3913E0
    static void InitImageList();           // 0x3913F8
    static int32 AddImageToList(const char* name, bool bRegister); // 0x39155C
    static void UpdateForAnimViewer();     // 0x3941C4
    static void Shutdown();                // 0x391680
    static const char* GetModelCDName(int32 model); // 0x391320
    static bool IsObjectInCdImage(int32 model);     // 0x394F38
    static bool IsVeryBusy();              // 0x392DC4
    static void DeleteFarAwayRwObjects(const CVector& posn); // 0x3976DC (empty)
    static void DeleteAllRwObjects();      // 0x391C70
    static void DeleteRwObjectsAfterDeath(const CVector& posn); // 0x397760
    static void AddModelsToRequestList(const CVector& posn, uint32 flags); // 0x392874
    static void AddLodsToRequestList(const CVector& posn, uint32 flags);   // 0x392B6C
    static void InstanceLoadedModels(const CVector& posn); // 0x394CA0
    static void RequestModel(int32 model, int32 flags);    // 0x3949E0
    static void RemoveModel(int32 model);                  // 0x391FF0
    static void RemoveAllUnusedModels();                   // 0x391D90
    static void RemoveUnusedModelsInLoadedList();          // 0x397C6C (empty)
    static void LoadAllRequestedModels(bool bPriorityOnly); // 0x396B28
    static void LoadRequestedModels();                     // 0x394008
    static void RequestFilesInChannel(int32 channel);      // 0x396E70
    static void FlushChannels();                           // 0x396D1C
    static void FlushRequestList();                        // 0x391BA0
    static void LoadScene(const CVector& posn);            // 0x396EEC
    static void LoadSceneCollision(const CVector& posn);   // 0x39769C
    static void SetModelIsDeletable(int32 model);          // 0x399090
    static void SetModelTxdIsDeletable(int32 model);       // 0x399150 (empty)
    static void SetMissionDoesntRequireModel(int32 model); // 0x391ED0
    static void RequestSpecialModel(int32 model, const char* name, int32 flags); // 0x399154
    static void RequestPlayerSection(int32 model, const char* name, int32 flags); // 0x399494
    static void RequestFile(int32 model, int32 posn, int32 size, int32 image, int32 flags); // 0x399564
    static void MakeSpaceFor(int32 size);                  // 0x395D10
    static void ImGonnaUseStreamingMemory();               // 0x399088 (empty)
    static void IHaveUsedStreamingMemory();                // 0x39908C (empty)
    static void UpdateMemoryUsed();                        // 0x392474 (empty)
    static void RemoveBigBuildings();                      // 0x3978F0
    static void RequestBigBuildings(const CVector& posn);  // 0x397270
    static void RemoveBuildingsNotInArea(int32 area);      // 0x3979AC
    static void RequestAllModels();                        // 0x397B84
    static void RequestModelStream(int32 model);           // 0x3963D0
    static void PurgeRequestList();                        // 0x3940E8
    static int32 GetDefaultCopModel();                     // 0x399684
    static int32 GetDefaultCopCarModel(uint32 flags);      // 0x399718
    static void StreamCopModels(int32 flags);              // 0x397368
    static void DisableCopBikes(bool disable);             // 0x399810
    static int32 GetDefaultMedicModel();                   // 0x399820
    static int32 GetDefaultAmbulanceModel();               // 0x39983C
    static int32 GetDefaultFiremanModel();                 // 0x399858
    static int32 GetDefaultFireEngineModel();              // 0x399900
    static int32 GetDefaultCabDriverModel();               // 0x399874
    static bool StreamAmbulanceAndMedic(bool bForce);      // 0x39991C
    static bool StreamFireEngineAndFireman(bool bForce);   // 0x399DD0
    static void StreamZoneModels(const CVector& posn);     // 0x3938E4
    static void StreamZoneModels_Gangs(const CVector& posn); // 0x39A26C
    static void LoadInitialPeds();                         // 0x399634
    static void RemoveInappropriatePedModels();            // 0x39B074
    static void RequestSpecialChar(int32 model, const char* name, int32 flags); // 0x39B2A0
    static bool HasSpecialCharLoaded(int32 model);         // 0x39B2A8
    static void SetSpecialCharIsDeletable(int32 model);    // 0x39B2CC
    static void SetMissionDoesntRequireSpecialChar(int32 model); // 0x39B390
    static void ReclassifyLoadedCars();                    // 0x39A974
    static bool IsCarModelNeededInCurrentZone(int32 model); // 0x39AAA0
    static void RemoveCurrentZonesModels();                // 0x39AE2C
    static bool RemoveLoadedZoneModel();                   // 0x397F2C
    static void StreamPedsIntoRandomSlots(int32* slots);   // 0x39BDE8
    static void RemoveDodgyPedsFromRandomSlots();          // 0x39BFF0
    static void LoadInitialVehicles();                     // 0x39B4B4 (empty)
    static void LoadZoneVehicle(const CVector& posn);      // 0x39732C
    static bool CarIsCandateForRemoval(int32 model);       // 0x39C13C
    static bool RemoveLoadedVehicle();                     // 0x395B10
    static void RemoveCarModel(int32 model);               // 0x394F58
    static void SetLoadVehiclesInLoadScene(bool load);     // 0x396E60
    static void LoadInitialWeapons();                      // 0x399654
    static void RequestVehicleUpgrade(int32 model, int32 flags); // 0x395044
    static bool HasVehicleUpgradeLoaded(int32 model);      // 0x395098
    static CLink<CEntity*>* AddEntity(CEntity* entity);    // 0x398CE4
    static void RenderEntity(CLink<CEntity*>* link);       // 0x398DE0
    static void StartRenderEntities();                     // 0x398DCC
    static void RemoveEntity(CLink<CEntity*>* link);       // 0x398E24
    static bool DeleteLeastUsedEntityRwObject(bool bCanDelete, uint32 flags); // 0x39825C
    static bool Save();                                    // 0x579470
    static bool Load();                                    // 0x5794D8
    static int32 GetDiscInDrive();                         // 0x394648
    static void ForceLayerToRead(int32 layer);             // 0x3963C0
    static void PossiblyStreamCarOutAfterCreation(int32 model); // 0x39B6C4
    static bool WeAreTryingToPhaseVehicleOut(int32 model); // 0x39B7C4
    static void ClearSlots(int32 flags);                   // 0x39B81C
    static void StreamPedsForInterior(int32 interior);     // 0x39B948
    static int32 FindMIPedSlotForInterior(int32 interior); // 0x39BBD8
    static int32 GetGta3ImageIndex();                      // 0x39C198
    static void LoadCdDirectory();                         // 0x55782C
    static void LoadCdDirectory(const char* name, int32 image); // 0x5578FC
    static void DeleteRwObjectsInSectorList(CPtrList& list, int32 x, int32 y); // 0x3976E0
    static void ProcessEntitiesInSectorList(CPtrList& list, uint32 flags); // 0x3946DC
    static void ProcessEntitiesInSectorList(CPtrList& list, float centerX,
                                            float centerY, float left,
                                            float bottom, float right,
                                            float top, float radius,
                                            uint32 flags); // 0x394808
    static void InstanceLoadedModelsInSectorList(CPtrList& list); // 0x394ED4
    static bool RemoveLeastUsedModel(uint32 flags);        // 0x397C70
    static void DeleteRwObjectsBehindCamera(int32 flags);  // 0x3984F0
    static bool DeleteRwObjectsBehindCameraInSectorList(CPtrList& list, int32 flags); // 0x398E78
    static bool DeleteRwObjectsNotInFrustumInSectorList(CPtrList& list, int32 flags); // 0x398F7C
    static void RemoveModelsNotVisibleFromCullzone();      // 0x399080 (empty)
    static void RemoveModelsNotVisibleFromCullzoneInSectorList(CPtrList& list); // 0x399084 (empty)
    static int32 GetCdImageOffset(int32 model);            // 0x396018
    static int32 GetNextFileOnCd(int32 model, bool bPriority); // 0x395D7C
    static bool ProcessLoadingChannel(int32 channel);      // 0x394338
    static bool ConvertBufferToObject(char* buffer, int32 model, int32 flags); // 0x395114
    static bool FinishLoadingLargeFile(char* buffer, int32 model); // 0x395948
    static void RetryLoadFile(int32 channel);              // 0x394220
    static void StreamOneNewCar();                         // 0x39B4B8
    static bool PlayerIsFlyingFast();                      // 0x39B654
    static void StreamVehiclesAndPeds_Always(const CVector& posn); // 0x392CFC
    static void StreamVehiclesAndPeds();                   // 0x392DF4
    static bool AddToLoadedVehiclesList(int32 model);      // 0x3956BC
    static bool AreAnimsUsedByRequestedModels(int32 anim); // 0x3957E4
    static void ClearFlagForAll(uint32 flag);              // 0x397664

    // --- Inline-only in DWARF (streaming.h:260..482, no symbol
    // in the binary; bodies TERAMATI from inlined call sites
    // where noted, otherwise INFERENSI from the declaration) ---
    static void DisableStreaming() { ms_disableStreaming = true; }
    static void EnableStreaming() { ms_disableStreaming = false; }
    static bool IsStreamingDisabled() { return ms_disableStreaming; }
    static bool IsModelRequested(int32 model) {
        return ms_aInfoForModel[model].m_status ==
               STREAMING_STATUS_REQUESTED;
    }
    static bool HasModelLoaded(int32 model) {
        return ms_aInfoForModel[model].m_status ==
               STREAMING_STATUS_LOADED;
    }
    static uint32 GetModelFlags(int32 model) {
        return ms_aInfoForModel[model].m_flags;
    }
    static int32 GetModelSize(int32 model) {
        return static_cast<int32>(ms_aInfoForModel[model].m_cdSize);
    }
    static void SetModelFlag(int32 model, int32 flag) {
        ms_aInfoForModel[model].SetFlag(flag);
    }
    static int32 GetNumberModelsRequested() { return ms_numModelsRequested; }
    static int32 GetMemoryUsed() { return ms_memoryUsed; }
    static char* GetStreamingBuffer() { return ms_pStreamingBuffer[0]; }
    static int32 GetStreamingBufferSize() { return ms_streamingBufferSize; }
    static void EnableRequestListPurge() { ms_bEnableRequestListPurge = true; }
};

VALIDATE_SIZE(CStreaming, 0x1);
VALIDATE_SIZE(CStreaming::StreamChannel, 0x98);
VALIDATE_OFFSET(CStreaming::StreamChannel, currentLoading, 0x0);
VALIDATE_OFFSET(CStreaming::StreamChannel, bufferOffset, 0x40);
VALIDATE_OFFSET(CStreaming::StreamChannel, status, 0x80);
VALIDATE_OFFSET(CStreaming::StreamChannel, loadTime, 0x84);
VALIDATE_OFFSET(CStreaming::StreamChannel, loadStart, 0x88);
VALIDATE_OFFSET(CStreaming::StreamChannel, loadSize, 0x8C);
VALIDATE_OFFSET(CStreaming::StreamChannel, attempts, 0x90);
VALIDATE_OFFSET(CStreaming::StreamChannel, error, 0x94);
