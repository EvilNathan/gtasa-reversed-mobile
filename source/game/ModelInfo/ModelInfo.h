#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h" // CVector (C2dEffect::m_posn)
#include "BaseModelInfo.h"  // CBaseModelInfo, CAtomicModelInfo,
                            // CDamageAtomicModelInfo,
                            // CLodAtomicModelInfo, CTimeInfo
#include "ClumpModelInfo.h" // CClumpModelInfo

// CModelInfo + CModelInfoAccelerator — originals in
// ModelInfo/ModelInfo.cpp and ModelInfo/ModelInfoAccel.cpp
// (DWARF decl ModelInfo.h:44, byte_size 0x01: static-only;
// ModelInfoAccel.h:30, byte_size 0x20). All 31 ledger CModelInfo
// symbols and all 14 ledger CModelInfoAccelerator symbols
// (C1/C2 and D1/D2 alias) are reimplemented in ModelInfo.cpp
// from the arm64 disassembly at 0x45BF80..0x45D514 of the locked
// target build. Status: reversed, NOT yet verified on device.
// Claims below are TERAMATI (read from the binary/DWARF) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// The model stores are file-static CStore<T, N> objects in the
// original (local symbols ms_atomicModelStore @ 0xA06668,
// ms_damageAtomicModelStore @ 0xAFC7F0, ms_lodModelStore
// @ 0xAFDDD8, ms_timeModelStore @ 0xAFDE30, ms_lodTimeModelStore
// @ 0xB01308, ms_weaponModelStore @ 0xB01360, ms_clumpModelStore
// @ 0xB024F0, ms_vehicleModelStore @ 0xB041B8, ms_pedModelStore
// @ 0xB5CB80, ms_2dEffectStore @ 0xB64DD8). Their elements are
// constructed once at static-init time; Add*Model only takes the
// next element, calls its virtual Init() and registers it in
// ms_modelInfoPtrs — no construction, no bounds check (TERAMATI).
// Capacities from the CStore<T, N> destructor symbols at
// 0x45D124..0x45D144 and the store sizes: atomic 14000, damage
// 70, lod 1, time 169, lod-time 1, weapon 51, clump 92, vehicle
// 212, ped 278, 2d-effect 100.
//
// Integration conflicts with the pre-existing stubs (do not edit
// those files from here; dedupe when integrating):
// - Collision/Collision.h declares ms_modelInfoPtrs as void**,
//   Collision/ColAccel.h as CBaseModelInfo**, and
//   ModelInfo/BaseModelInfo.cpp has a local CModelInfo with
//   CBaseModelInfo** + void* Get2dEffectStore(). DWARF says
//   CBaseModelInfo *[20000] (ModelInfo.h:105) and
//   CStore<C2dEffect, 100> & (ModelInfo.h:79). The mangled names
//   are identical, so this links, but indexing through the **
//   declarations dereferences ms_modelInfoPtrs[0] first — those
//   declarations must be replaced by this header.
// - Collision/ColStore.h has its own partial CBaseModelInfo /
//   CClumpModelInfo; same deal.

// Bool8 in the original (DWARF return type of the Is*Model
// functions); a plain uint8, values 0/1 (TERAMATI).
using Bool8 = uint8;

// CStore<T, N> (Templates/Store.h in the original; layout
// TERAMATI from every Add*Model/ShutDown loop: int32 count at
// +0x00, elements at +0x08). Only the layout is reproduced; the
// original's inline helpers are not needed here.
template <typename T, int N>
class CStore {
public:
    int32 m_count; // 0x00
    T m_items[N];  // 0x08
};

using CAtomicModelStore = CStore<CAtomicModelInfo, 14000>;
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CAtomicModelStore, m_count, 0x0);
VALIDATE_OFFSET(CAtomicModelStore, m_items, 0x8);
VALIDATE_SIZE(CAtomicModelStore, 0xF6188);
#pragma GCC diagnostic pop

// C2dEffect (Renderer/2DEffect.h, size 0x40, DWARF). Only the
// fields CModelInfo::ShutDown touches are named; the attr union
// (DWARF: CLightAttr/CParticleAttr/... at +0x10, size 0x30) is
// kept raw because its member names are BELUM TERBUKTI here.
// ShutDown reads m_type (+0x0C) and, per type, the pointers at
// attr+0x18 (+0x28), attr+0x20 (+0x30) and attr+0x28 (+0x38)
// (TERAMATI 0x45C5F0..0x45C664). No ctor symbol in the binary.
class C2dEffect {
public:
    CVector m_posn;   // 0x00
    uint8 m_type;     // 0x0C
    char m_pad0D[3];
    uint8 attr[0x30]; // 0x10
};

VALIDATE_SIZE(C2dEffect, 0x40);
VALIDATE_OFFSET(C2dEffect, m_posn, 0x0);
VALIDATE_OFFSET(C2dEffect, m_type, 0xC);
VALIDATE_OFFSET(C2dEffect, attr, 0x10);

// CTimeModelInfo (TimeModelInfo.h:43, size 0x50) and
// CLodTimeModelInfo (TimeModelInfo.h:57, size 0x50). Their only
// symbols are the weak GetModelType (returns 3) / GetTimeInfo /
// D0 at 0x45D1A0..0x45D1C4, reproduced inline here; dedupe if a
// TimeModelInfo.h lands. Init is inherited (atomic / lod-atomic).
class CTimeModelInfo : public CAtomicModelInfo {
public:
    CTimeInfo m_time; // 0x48

    CTimeModelInfo() = default;
    ~CTimeModelInfo() override = default; // D0 0x45D1A0 (weak)
    uint8 GetModelType() override { return 3; } // 0x45D1A4
    CTimeInfo* GetTimeInfo() override { return &m_time; } // 0x45D1AC
};

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_SIZE(CTimeModelInfo, 0x50);
VALIDATE_OFFSET(CTimeModelInfo, m_time, 0x48);
#pragma GCC diagnostic pop

class CLodTimeModelInfo : public CLodAtomicModelInfo {
public:
    CTimeInfo m_time; // 0x4C

    CLodTimeModelInfo() = default;
    ~CLodTimeModelInfo() override = default; // D0 0x45D1B4 (weak)
    uint8 GetModelType() override { return 3; } // 0x45D1B8
    CTimeInfo* GetTimeInfo() override { return &m_time; } // 0x45D1C0
};

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_SIZE(CLodTimeModelInfo, 0x50);
VALIDATE_OFFSET(CLodTimeModelInfo, m_time, 0x4C);
#pragma GCC diagnostic pop

// ---- Derived classes not yet reversed in this repo -------------
// Minimal declarations so the stores have complete element types
// with the DWARF sizes; bodies/vtables stay external (addresses
// TERAMATI). Replace with the real headers when those classes
// are reversed (dedupe then). NOTE: a parallel worker's
// PedWeaponTimeModelInfo.h now also defines CTimeModelInfo,
// CLodTimeModelInfo, CWeaponModelInfo and CPedModelInfo (fuller
// versions, same sizes/offsets) — at integration, drop the
// minimal definitions below and include that header instead;
// CVehicleModelInfo is not covered there yet. Only the virtuals that differ from
// CClumpModelInfo and matter to CModelInfo (Init / GetModelType)
// plus the key-function virtuals are declared; the remaining
// vtable slots are inherited, which matches the original slot
// order but not every original override (BELUM TERBUKTI beyond
// the slots CModelInfo calls: GetModelType slot 5, Init slot 7,
// Shutdown slot 8).

// CWeaponModelInfo (WeaponModelInfo.h, size 0x58, DWARF:
// m_weaponInfo int32 at +0x50).
class CWeaponModelInfo : public CClumpModelInfo {
public:
    int32 m_weaponInfo; // 0x50

    CWeaponModelInfo() = default; // no ctor symbol (inlined)
    ~CWeaponModelInfo() override; // D0 0x460C1C (weak)
    void Init() override;         // 0x460B7C, clump Init + m_weaponInfo = 0
    uint8 GetModelType() override; // 0x460C20, returns 4
    void SetClump(RpClump* clump) override; // 0x460BA0
};

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_SIZE(CWeaponModelInfo, 0x58);
VALIDATE_OFFSET(CWeaponModelInfo, m_weaponInfo, 0x50);
#pragma GCC diagnostic pop

// CVehicleModelInfo (VehicleModelInfo.h, size 0x6B0, DWARF).
// Only m_vehicleType (+0x6C, read by every Is*Model) is named;
// the rest is padding until the class is reversed.
class CVehicleModelInfo : public CClumpModelInfo {
public:
    char m_pad50[0x6C - 0x50];
    int32 m_vehicleType; // 0x6C (VehicleType enum in DWARF)
    char m_pad70[0x6B0 - 0x70];

    CVehicleModelInfo();          // C1/C2 0x45DF50
    ~CVehicleModelInfo() override; // D0 0x460B2C (weak)
    void Init() override;         // 0x460B38, clump Init + m_vehicleType = -1
    uint8 GetModelType() override; // 0x460B30, returns 6
    void SetClump(RpClump* clump) override; // 0x45E07C
    void DeleteRwObject() override;         // 0x45F218
};

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_SIZE(CVehicleModelInfo, 0x6B0);
VALIDATE_OFFSET(CVehicleModelInfo, m_vehicleType, 0x6C);
#pragma GCC diagnostic pop

// CPedModelInfo (PedModelInfo.h:67, size 0x78, DWARF). Members
// not named yet; padding only.
class CPedModelInfo : public CClumpModelInfo {
public:
    char m_pad50[0x78 - 0x50];

    CPedModelInfo() = default; // no ctor symbol (inlined)
    ~CPedModelInfo() override; // D2 0x45DC9C / D0 0x45DCE4
    uint8 GetModelType() override; // 0x45DD2C, returns 7
    void SetClump(RpClump* clump) override; // 0x45D514
    void DeleteRwObject() override;         // 0x45D744
};

VALIDATE_SIZE(CPedModelInfo, 0x78);

class CModelInfoAccelerator;

class CModelInfo {
public:
    // CBaseModelInfo *[20000] (DWARF ModelInfo.h:105),
    // _ZN10CModelInfo16ms_modelInfoPtrsE @ 0xB666E0.
    static CBaseModelInfo* ms_modelInfoPtrs[20000];
    // int32 (DWARF ModelInfo.h:106),
    // _ZN10CModelInfo23ms_lastPositionSearchedE @ 0xB8D7E0.
    // Search cursor for GetModelInfo(name, id); only ever set to
    // a found index, never reset by Initialise/ShutDown
    // (TERAMATI).
    static int32 ms_lastPositionSearched;

    static void Initialise();       // 0x45BF80
    static void ReInit2dEffects();  // 0x45C30C
    static void ShutDown();         // 0x45C350
    // Empty in the original (bare ret, TERAMATI 0x45C308).
    static void PrintModelInfoStoreUsage();

    // Declared in DWARF (ModelInfo.h:52/59/75/82/83/102/103) but
    // no symbol in the binary (inlined/dead/other TU): declared
    // only, NOT implemented.
    static CBaseModelInfo* GetModelInfo(int32 modelId);
    static void ResetModelInfoSearch();
    static void ConstructMloClumps();
    static CColModel& GetColModel(int32 modelId);
    static CBoundingBox& GetBoundingBox(int32 modelId);
    static void SetModelInfo(int32 modelId, CBaseModelInfo* info);
    static void RemoveModelInfo(int32 modelId);

    // Name lookups hash with CKeyGen::GetUppercaseKey and compare
    // against m_hashKey (+0x08). GetModelInfo(name, id) scans
    // from ms_lastPositionSearched to the end, then from there
    // back down to 0 (the cursor slot is checked twice); on a
    // hit it stores the index in *id (when id != nullptr) and in
    // ms_lastPositionSearched. On a miss *id and the cursor are
    // left untouched (TERAMATI 0x45C6CC). The UInt16 variant is
    // identical except a miss writes 0 to *id (TERAMATI
    // 0x45C7E0). Neither bounds-checks the cursor.
    static CBaseModelInfo* GetModelInfo(const char* name,
                                        int32* id); // 0x45C6CC
    static CBaseModelInfo* GetModelInfoUInt16(const char* name,
                                              uint16* id); // 0x45C7E0
    // Scans [start, end] inclusive; no cursor update. Returns
    // nullptr when start > end (TERAMATI 0x45C8B4).
    static CBaseModelInfo* GetModelInfo(const char* name,
                                        int32 start,
                                        int32 end); // 0x45C8B4
    static CBaseModelInfo* GetModelInfoFromHashKey(
        uint32 hashKey, int32* id); // 0x45C794
    // Takes the next id from the accelerator; 0xFFFF, an empty
    // slot or a hash mismatch all return nullptr with *id
    // untouched (TERAMATI 0x45C918).
    static CBaseModelInfo* GetModelInfoFast(
        CModelInfoAccelerator* accelerator, const char* name,
        int32* id); // 0x45C918

    // Each takes the next store element (count++ with no bounds
    // check), calls its virtual Init(), registers it at
    // ms_modelInfoPtrs[modelId] and returns it (TERAMATI).
    static CAtomicModelInfo* AddAtomicModel(int32 modelId); // 0x45C2AC
    static CDamageAtomicModelInfo* AddDamageAtomicModel(
        int32 modelId); // 0x45C994
    static CLodAtomicModelInfo* AddLodAtomicModel(
        int32 modelId); // 0x45C9F0
    static CTimeModelInfo* AddTimeModel(int32 modelId); // 0x45CA4C
    static CLodTimeModelInfo* AddLodTimeModel(
        int32 modelId); // 0x45CAA8
    static CWeaponModelInfo* AddWeaponModel(int32 modelId); // 0x45CB04
    static CClumpModelInfo* AddClumpModel(int32 modelId);   // 0x45CB60
    static CVehicleModelInfo* AddVehicleModel(
        int32 modelId); // 0x45CBBC
    static CPedModelInfo* AddPedModel(int32 modelId); // 0x45CC18

    static CStore<C2dEffect, 100>& Get2dEffectStore(); // 0x45CC74

    // All of these return 0 for an empty slot or a model whose
    // GetModelType() != 6 (vehicle), else compare m_vehicleType
    // (+0x6C) with the value noted (TERAMATI). No bounds check
    // on modelId except in IsVehicleModelType.
    static Bool8 IsBoatModel(int32 modelId);        // 0x45CC80, type 5
    static Bool8 IsCarModel(int32 modelId);         // 0x45CCE4, type 0
    static Bool8 IsTrainModel(int32 modelId);       // 0x45CD44, type 6
    static Bool8 IsHeliModel(int32 modelId);        // 0x45CDA8, type 3
    static Bool8 IsPlaneModel(int32 modelId);       // 0x45CE0C, type 4
    static Bool8 IsBikeModel(int32 modelId);        // 0x45CE70, type 9
    static Bool8 IsFakePlaneModel(int32 modelId);   // 0x45CED4, type 8
    static Bool8 IsMonsterTruckModel(int32 modelId); // 0x45CF38, type 1
    static Bool8 IsQuadBikeModel(int32 modelId);    // 0x45CF9C, type 2
    static Bool8 IsBmxModel(int32 modelId);         // 0x45D000, type 10
    static Bool8 IsTrailerModel(int32 modelId);     // 0x45D064, type 11
    // m_vehicleType, or -1 when modelId > 19999, the slot is
    // empty or the model is not a vehicle. Negative ids are not
    // rejected (TERAMATI 0x45D0C8).
    static int32 IsVehicleModelType(int32 modelId); // 0x45D0C8
};

VALIDATE_SIZE(CModelInfo, 0x1);

// CModelInfoAccelerator (ModelInfoAccel.h:30, size 0x20, DWARF).
// Caches the model id of every GetEntry lookup in a flat uint16
// array (0xA08C bytes = 20542 entries, TERAMATI) persisted to
// m_FileName, so a later run can resolve names by position
// instead of scanning. m_nModelInfosAdded is the shared cursor
// for both recording (file not found) and replay (file found);
// neither Begin nor GetModelInfoIdFile resets it (TERAMATI).
class CModelInfoAccelerator {
public:
    uint16* m_pArrayModelInfoIds; // 0x00
    uint16 m_nModelInfosAdded;    // 0x08
    char m_FileName[20];          // 0x0A
    bool m_bHasRun;               // 0x1E
    bool m_bFileFound;            // 0x1F

    // Zeroes the cursor, both flags, the array pointer and
    // m_FileName[0] only; the rest of m_FileName is left
    // uninitialised (TERAMATI 0x45D1C8).
    CModelInfoAccelerator(); // C1/C2 0x45D1C8
    ~CModelInfoAccelerator(); // D1/D2 0x45D1F0, empty: the id
                              // array is NOT freed (TERAMATI)
    void Init();              // 0x45D1DC, same body as the ctor

    // Opens m_FileName ("rb"), allocates + zeroes the id array
    // either way, reads the file into it when present and
    // returns m_bFileFound (TERAMATI 0x45D1F4). Leaks any
    // previous array.
    bool GetModelInfoIdFile(); // 0x45D1F4
    void AllocModelInfoIds();  // 0x45D27C, alloc + zero only
    // When the file was not found, writes the recorded ids back
    // to m_FileName; then frees the array and nulls the pointer
    // (TERAMATI 0x45D2AC).
    void EndOfLoadPhase();     // 0x45D2AC
    void FreeModelInfoIds();   // 0x45D308
    // m_pArrayModelInfoIds[cursor++] = id, unchecked
    // (TERAMATI 0x45D334).
    void AddModelInfoId(uint16 id); // 0x45D334
    // Returns m_pArrayModelInfoIds[cursor++], unchecked
    // (TERAMATI 0x45D350).
    uint16 GetNextModelInfoId();    // 0x45D350
    // File found: *info = CModelInfo::GetModelInfoFast(this,
    // name, id). Not found: *info = CModelInfo::GetModelInfo(
    // name, id) and the id (or 0xFFFF on a miss, leaving *id
    // untouched) is recorded at the cursor (TERAMATI 0x45D36C).
    void GetEntry(CBaseModelInfo** info, int32* id,
                  char* name); // 0x45D36C
    // strcpy(m_FileName, name) first — even when m_bHasRun —
    // then, unless m_bHasRun, the GetModelInfoIdFile body
    // (TERAMATI 0x45D3FC).
    void Begin(char* name); // 0x45D3FC
    // Unless m_bHasRun: EndOfLoadPhase on the GLOBAL
    // gModelInfoAccelerator (not on this — TERAMATI 0x45D498),
    // then m_bHasRun = true on this. The name argument is
    // ignored.
    void End(char* name); // 0x45D498
};

VALIDATE_SIZE(CModelInfoAccelerator, 0x20);
VALIDATE_OFFSET(CModelInfoAccelerator, m_pArrayModelInfoIds, 0x0);
VALIDATE_OFFSET(CModelInfoAccelerator, m_nModelInfosAdded, 0x8);
VALIDATE_OFFSET(CModelInfoAccelerator, m_FileName, 0xA);
VALIDATE_OFFSET(CModelInfoAccelerator, m_bHasRun, 0x1E);
VALIDATE_OFFSET(CModelInfoAccelerator, m_bFileFound, 0x1F);

// The one global instance, @ 0xB8D7E8 (TERAMATI GOT in End).
extern CModelInfoAccelerator gModelInfoAccelerator;

// ---- External dependencies, not yet reversed in this repo -------
// Declared only so ModelInfo.cpp links; move to their own
// headers when those classes are reversed (dedupe then).
// Addresses are the locked target's (TERAMATI from PLT/GOT).

// CTempColModels dummy collision models handed to the eight
// car-component atomic models (ids 374..381) in Initialise.
class CTempColModels {
public:
    static CColModel ms_colModelDoor1;     // 0x9765D0
    static CColModel ms_colModelBumper1;   // 0x976608
    static CColModel ms_colModelPanel1;    // 0x976640
    static CColModel ms_colModelBonnet1;   // 0x976678
    static CColModel ms_colModelBoot1;     // 0x9766B0
    static CColModel ms_colModelWheel1;    // 0x9766E8
    static CColModel ms_colModelBodyPart1; // 0x976720
    static CColModel ms_colModelBodyPart2; // 0x976758
};

class CFileMgr {
public:
    // Handle is an opaque unsigned long long (0 = failure,
    // TERAMATI; the y in the mangled names, not uint64_t which
    // is unsigned long on LP64).
    static unsigned long long OpenFile(const char* name,
                                       const char* mode); // 0x4D2B74
    static unsigned long long
    OpenFileForWriting(const char* name); // 0x4D2C4C
    static void CloseFile(unsigned long long file); // 0x4D2F4C
    static void Write(unsigned long long file, char* data,
                      int32 size); // 0x4D2CB4
};

// _Z11OS_FileReadPvS_i @ 0x31C190. Return value ignored by the
// caller (TERAMATI).
int32 OS_FileRead(void* file, void* data, int32 size);

// RenderWare, incomplete here (RpAtomic/RpClump/RwFrame are
// declared in ClumpModelInfo.h / RpAnimBlend.h).
struct RwTexture;
void RwTextureDestroy(RwTexture* texture);   // 0x273E2C
void RpAtomicDestroy(RpAtomic* atomic);      // 0x2BA534
void RpAtomicSetFrame(RpAtomic* atomic,
                      RwFrame* frame);       // 0x2BA5C8
void RwFrameDestroy(RwFrame* frame);         // 0x26FD08
