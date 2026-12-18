#pragma once

#include <cstring>

#include "../../core/Types.h"
#include "../Collision/ColModel.h" // CColModel, CBoundingBox
#include "../Core/KeyGen.h"        // CKeyGen (SetModelName)
#include "../Maths/Quaternion.h"   // RwMatrixTag

// CBaseModelInfo + CAtomicModelInfo + CDamageAtomicModelInfo +
// CLodAtomicModelInfo + CTimeInfo — originals in
// ModelInfo/BaseModelInfo.cpp, AtomicModelInfo.cpp and
// LodAtomicModelInfo.cpp (DWARF decl BaseModelInfo.h:67,
// AtomicModelInfo.h:58/126, LodAtomicModelInfo.h:31,
// TimeModelInfo.h:21). Layouts/vtables from DWARF + binary of the
// locked target; bodies in BaseModelInfo.cpp from the arm64
// disassembly at 0x45AA6C..0x45B71C and 0x45BF6C..0x45BF80
// (46 ledger symbols). Status: reversed, NOT yet verified on
// device (see ledger).
//
// RpAtomic/RwFrame stay incomplete here; the .cpp touches them at
// their DWARF offsets (frame +0x08, geometry +0x30).
//
// Vtables (TERAMATI relocations, address point = vtable + 0x10):
//   CBaseModelInfo          _ZTV @ 0x82F008, 16 slots
//   CAtomicModelInfo        _ZTV @ 0x82EED8, 17 slots
//   CDamageAtomicModelInfo  _ZTV @ 0x82EF70, 17 slots
//   CLodAtomicModelInfo     _ZTV @ 0x82F138, 17 slots
// Slots: 0 ~D1 (aliases CBaseModelInfo::~D2 0x45B370 in all four,
// ICF-folded), 1 ~D0, 2 AsAtomicModelInfoPtr,
// 3 AsDamageAtomicModelInfoPtr, 4 AsLodAtomicModelInfoPtr,
// 5 GetModelType, 6 GetTimeInfo, 7 Init, 8 Shutdown,
// 9 DeleteRwObject, 10 GetRwModelType, 11 CreateInstance(),
// 12 CreateInstance(RwMatrixTag*), 13 SetAnimFile,
// 14 ConvertAnimFileIndex, 15 GetAnimFileIndex,
// 16 SetAtomic (atomic and below only). Pure in the base:
// GetModelType, DeleteRwObject, GetRwModelType, both
// CreateInstance (vtable slots = __cxa_pure_virtual, TERAMATI).
// The base ~D0 0x45B710 is a bare `brk #1` trap (abstract class);
// the inline default destructor here generates a normal deleting
// destructor instead — unreachable either way, noted as a quirk
// not reproduced.
//
// m_flags (0x2C, uint16) packing, TERAMATI from the disassembly
// of these classes plus SetBaseModelInfoFlags 0x5564C0 /
// SetAtomicModelInfoFlags 0x556530 / CPlantMgr 0x390D00 and
// field-compare call sites (CGarages 0x3DAB58, CTagManager
// 0x430D58, CEntity::PreRender 0x4CBDC0, CObject::
// CanBeUsedToTakeCoverBehind 0x53F308):
//   bits 0..7  base bools: 0 hasBeenPreRendered (set by
//     SetAtomic), 1 drawLast, 2 drawAdditive, 3 dontWriteZBuffer,
//     4 dontCastShadowsOn, 5 isLod, 6 isBackFaceCulled,
//     7 ownsColModel. Init sets 0xC0 (bits 6+7).
//   bit 8 wetRoadReflection, bit 9 isPlantFriendly,
//     bit 10 dontCollideWithFlyer (atomic bools).
//   bits 11..14 atomic type enum, one value at a time:
//     1 tree, 2 palmTree, 4 codeGlass, 5 artistGlass, 6 tag,
//     7 garageDoor, 9 crane, 10 displayInWetOnly,
//     11 doesNotProvideCover (3 and 8 unused as far as observed).
//   bit 15 isUpgrade marker (SetupVehicleUpgradeFlags early-out
//     tests it). For upgrades bits 10..14 hold the upgrade id
//     (bfi at bit 10) and bit 8 marks a replacement upgrade, so
//     the wet/dontCollide/type accessors read upgrade bits on
//     upgrade models — the original packing, kept as-is.
// Members are protected in the original (DWARF); public here,
// same as the rest of this repo (layout/mangling unaffected).

struct RwObject;  // RenderWare, incomplete here
struct RpAtomic;  // RenderWare, incomplete here
struct RpClump;   // RenderWare, incomplete here
class C2dEffect;  // Renderer/2DEffect.h, size 0x40 (DWARF)

// u_native in the original (arch64define.h:25).
using u_native = unsigned long long;

// Only LODDistMultiplier is touched by name (GetLodDistance /
// GetAtomicFromDistance, TERAMATI TheCamera + 0xF4); other TUs
// including this header overlay fields up to +0xB80. Padded to
// the canonical size (Core/Camera.h VALIDATE_SIZE 0xDB0,
// TERAMATI) so those overlays stay in bounds; extern-only here,
// the definition is Camera.cpp's. Same partial declaration as
// Collision/ColAccel.h.
class CCamera {
public:
    char m_pad0[0xF4];
    float LODDistMultiplier; // 0xF4
    char m_padF8[0xDB0 - 0xF8];
};
VALIDATE_SIZE(CCamera, 0xDB0);
VALIDATE_OFFSET(CCamera, LODDistMultiplier, 0xF4);
extern CCamera TheCamera; // 0xBBA8D0

// CTimeInfo (TimeModelInfo.h:21, size 0x04). Embedded in
// CTimeModelInfo/CLodTimeModelInfo (separate classes); only
// FindOtherTimeModel has a symbol, the rest is inline INFERENSI
// from the DWARF declarations. No ctor symbol: members are not
// initialised by construction (TERAMATI, no C1/C2 in binary).
class CTimeInfo {
public:
    uint8 m_on;          // 0x00
    uint8 m_off;         // 0x01
    // -1 sentinel: orig static time/lod-time stores carry it
    // before Add*Model (r6 AddTimeModel diff @0x4A orig ff
    // rev 00); Add*Model only calls Init(), which never
    // touches m_time, so construction must seed it.
    int16 m_otherModel = -1;  // 0x02

    CTimeInfo() = default;

    void SetTimes(uint8 on, uint8 off) {
        m_on = on;
        m_off = off;
    }
    int32 GetTimeOn() { return m_on; }
    int32 GetTimeOff() { return m_off; }
    // Swaps the _nt/_dy suffix of `name`, hashes it and scans
    // CModelInfo::ms_modelInfoPtrs[0..19999] for a model with a
    // time info and a matching hash key; on a hit stores its
    // index in m_otherModel and returns its CTimeInfo*. On a
    // miss (or no _nt/_dy suffix) returns nullptr and leaves
    // m_otherModel unchanged (TERAMATI 0x45B030).
    CTimeInfo* FindOtherTimeModel(const char* name);
    void SetOtherTimeModel(int32 model) {
        m_otherModel = static_cast<int16>(model);
    }
    int32 GetOtherTimeModel() { return m_otherModel; }
};

VALIDATE_SIZE(CTimeInfo, 0x4);
VALIDATE_OFFSET(CTimeInfo, m_on, 0x0);
VALIDATE_OFFSET(CTimeInfo, m_off, 0x1);
VALIDATE_OFFSET(CTimeInfo, m_otherModel, 0x2);

class CAtomicModelInfo;
class CDamageAtomicModelInfo;
class CLodAtomicModelInfo;

// CBaseModelInfo (BaseModelInfo.h:67, size 0x48).
class CBaseModelInfo {
public:
    uint32 m_hashKey;        // 0x08
    char m_modelName[21];    // 0x0C
    int16 m_numRefs;         // 0x22
    int16 m_txdIndex;        // 0x24
    uint8 m_alpha;           // 0x26
    uint8 m_num2dEffects;    // 0x27
    int16 m_n2dEffects;      // 0x28
    int16 m_dynamicIndex;    // 0x2A
    uint16 m_flags;          // 0x2C
    CColModel* m_pColModel;  // 0x30
    float m_lodDistance;     // 0x38
    RwObject* m_pRwObject;   // 0x40

    // 0x45B3BC: only m_numRefs = 0 and m_txdIndex = -1 are set;
    // every other member is left uninitialised (TERAMATI).
    CBaseModelInfo();
    virtual ~CBaseModelInfo() = default; // D2 0x45B370 / D0 trap

    virtual CAtomicModelInfo* AsAtomicModelInfoPtr(); // 0x45B714
    virtual CDamageAtomicModelInfo*
    AsDamageAtomicModelInfoPtr();                       // 0x45B37C
    virtual CLodAtomicModelInfo* AsLodAtomicModelInfoPtr(); // 0x45B384
    virtual uint8 GetModelType() = 0;
    virtual CTimeInfo* GetTimeInfo();   // 0x45B394, nullptr
    virtual void Init();                // 0x45B3D8
    virtual void Shutdown();            // 0x45B408
    virtual void DeleteRwObject() = 0;
    virtual int32 GetRwModelType() = 0;
    virtual RwObject* CreateInstance() = 0;
    virtual RwObject* CreateInstance(RwMatrixTag* matrix) = 0;
    virtual void SetAnimFile(const char* name); // 0x45B3A4, no-op
    virtual void ConvertAnimFileIndex();        // 0x45B3A8, no-op
    virtual u_native GetAnimFileIndex();        // 0x45B3AC, -1

    // Inline in the original (no symbols); bodies INFERENSI from
    // the DWARF declarations and call-site codegen, except where
    // noted TERAMATI.
    void SetModelName(const char* name) {
        // TERAMATI call sites (e.g. 0x554908): hash first, then
        // an unchecked strcpy into the 21-byte buffer.
        m_hashKey = CKeyGen::GetUppercaseKey(name);
        std::strcpy(m_modelName, name);
    }
    uint32 GetHashKey() { return m_hashKey; }
    const char* GetModelName() { return m_modelName; }
    float GetLodDistance() {
        return m_lodDistance * TheCamera.LODDistMultiplier;
    }
    float GetLodDistanceUnscaled() { return m_lodDistance; }
    void SetLodDistance(float distance) { m_lodDistance = distance; }
    bool IsVisibleFromDistance(float distance) {
        return GetLodDistance() > distance;
    }
    void SetAlpha(uint8 alpha) { m_alpha = alpha; }
    uint8 GetAlpha() { return m_alpha; }
    void IncreaseAlpha() {
        // TERAMATI 0x4CBE5C: +16, saturating at 0xFF.
        m_alpha = m_alpha <= 0xEF
                      ? static_cast<uint8>(m_alpha + 16)
                      : static_cast<uint8>(0xFF);
    }
    uint16 GetFlags() { return m_flags; }
    uint32 GetHasBeenPreRendered() { return GetFlagBit(0); }
    void SetHasBeenPreRendered(uint32 value) { SetFlagBit(0, value); }
    uint32 GetDrawLast() { return GetFlagBit(1); }
    void SetDrawLast(uint32 value) { SetFlagBit(1, value); }
    uint32 GetDrawAdditive() { return GetFlagBit(2); }
    void SetDrawAdditive(uint32 value) { SetFlagBit(2, value); }
    uint32 GetDontWriteZBuffer() { return GetFlagBit(3); }
    void SetDontWriteZBuffer(uint32 value) { SetFlagBit(3, value); }
    uint32 GetDontCastShadowsOn() { return GetFlagBit(4); }
    void SetDontCastShadowsOn(uint32 value) { SetFlagBit(4, value); }
    uint32 GetIsLod() { return GetFlagBit(5); }
    void SetIsLod(uint32 value) { SetFlagBit(5, value); }
    uint32 GetIsBackFaceCulled() { return GetFlagBit(6); }
    void SetIsBackFaceCulled(uint32 value) { SetFlagBit(6, value); }
    uint32 GetOwnsColModel() { return GetFlagBit(7); }
    void SetOwnsColModel(uint32 value) { SetFlagBit(7, value); }
    bool HasColModel() { return m_pColModel != nullptr; }
    bool DoesItOwnTheColModel() { return GetOwnsColModel() != 0; }
    CColModel& GetColModel() { return *m_pColModel; }
    // No null check (TERAMATI in CClumpModelInfo's override).
    CBoundingBox& GetBoundingBox() { return *m_pColModel; }
    bool IsDynamic() { return m_dynamicIndex != -1; }
    int32 GetDynamicIndex() { return m_dynamicIndex; }
    void SetDynamicIndex(int32 index) {
        m_dynamicIndex = static_cast<int16>(index);
    }
    int32 GetNum2dEffects() { return m_num2dEffects; }
    int32 GetNumRefs() { return m_numRefs; }
    int32 GetTexDictionary() { return m_txdIndex; }
    RwObject* GetRwObject() { return m_pRwObject; }

    void SetColModel(CColModel* colModel, bool owns); // 0x45B550
    void DeleteCollisionModel();                      // 0x45B474
    C2dEffect* Get2dEffect(int32 index);              // 0x45B5DC
    void Add2dEffect(C2dEffect* effect);              // 0x45B6BC
    void Init2dEffects();                             // 0x45B5CC
    void AddRef();                                    // 0x45B528
    void RemoveRef();                                 // 0x45B53C
    void SetTexDictionary(const char* name,
                          const char* dbName); // 0x45B4B4
    void ClearTexDictionary();                 // 0x45B50C
    void AddTexDictionaryRef();                // 0x45B518
    void RemoveTexDictionaryRef();             // 0x45B520

protected:
    uint32 GetFlagBit(int bit) const {
        return (m_flags >> bit) & 1u;
    }
    void SetFlagBit(int bit, uint32 value) {
        m_flags = static_cast<uint16>(
            value ? (m_flags | (1u << bit))
                  : (m_flags & ~(1u << bit)));
    }
    uint32 GetFlagType() const { return (m_flags >> 11) & 0xFu; }
    // Type setters only write on a true value; a false value
    // leaves the field alone (INFERENSI from the codegen of
    // SetAtomicModelInfoFlags 0x556530, where every field write
    // is conditional on the IDE flag bit).
    void SetFlagType(uint32 type, uint32 value) {
        if (value)
            m_flags = static_cast<uint16>(
                (m_flags & ~0x7800u) | (type << 11));
    }
};

VALIDATE_SIZE(CBaseModelInfo, 0x48);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CBaseModelInfo, m_hashKey, 0x8);
VALIDATE_OFFSET(CBaseModelInfo, m_modelName, 0xC);
VALIDATE_OFFSET(CBaseModelInfo, m_numRefs, 0x22);
VALIDATE_OFFSET(CBaseModelInfo, m_txdIndex, 0x24);
VALIDATE_OFFSET(CBaseModelInfo, m_alpha, 0x26);
VALIDATE_OFFSET(CBaseModelInfo, m_num2dEffects, 0x27);
VALIDATE_OFFSET(CBaseModelInfo, m_n2dEffects, 0x28);
VALIDATE_OFFSET(CBaseModelInfo, m_dynamicIndex, 0x2A);
VALIDATE_OFFSET(CBaseModelInfo, m_flags, 0x2C);
VALIDATE_OFFSET(CBaseModelInfo, m_pColModel, 0x30);
VALIDATE_OFFSET(CBaseModelInfo, m_lodDistance, 0x38);
VALIDATE_OFFSET(CBaseModelInfo, m_pRwObject, 0x40);
#pragma GCC diagnostic pop

// CAtomicModelInfo (AtomicModelInfo.h:58, size 0x48: no members
// of its own, the atomic lives in m_pRwObject).
class CAtomicModelInfo : public CBaseModelInfo {
public:
    // No ctor symbol: base ctor + vtable store only (TERAMATI).
    CAtomicModelInfo() = default;
    ~CAtomicModelInfo() override = default; // D0 0x45B374

    CAtomicModelInfo* AsAtomicModelInfoPtr() override; // 0x45B378
    void Init() override;          // 0x45AB74, tail base Init
    RwObject* CreateInstance() override;              // 0x45ACCC
    RwObject* CreateInstance(RwMatrixTag* matrix) override; // 0x45AC40
    void DeleteRwObject() override;                   // 0x45AB78
    uint8 GetModelType() override;                    // 0x45B38C, 1
    int32 GetRwModelType() override;                  // 0x45B39C, 1
    virtual void SetAtomic(RpAtomic* atomic);         // 0x45AA6C

    // Inline in the original; INFERENSI except where noted.
    RpAtomic* GetAtomic() {
        return reinterpret_cast<RpAtomic*>(m_pRwObject);
    }
    // Atomic when scaled LOD distance exceeds `distance`, else
    // nullptr (TERAMATI 0x45AC14; has an out-of-line copy).
    RpAtomic* GetAtomicFromDistance(float distance);
    uint32 GetWetRoadReflection() const { return GetFlagBit(8); }
    void SetWetRoadReflection(uint32 value) { SetFlagBit(8, value); }
    uint32 GetIsCodeGlass() const { return GetFlagType() == 4; }
    void SetIsCodeGlass(uint32 value) { SetFlagType(4, value); }
    uint32 GetIsArtistGlass() const { return GetFlagType() == 5; }
    void SetIsArtistGlass(uint32 value) { SetFlagType(5, value); }
    uint32 GetIsPlantFriendly() const { return GetFlagBit(9); }
    void SetIsPlantFriendly(uint32 value) { SetFlagBit(9, value); }
    uint32 GetIsTag() const { return GetFlagType() == 6; }
    void SetIsTag(uint32 value) { SetFlagType(6, value); }
    uint32 GetIsGarageDoor() const { return GetFlagType() == 7; }
    void SetIsGarageDoor(uint32 value) { SetFlagType(7, value); }
    uint32 GetIsTree() const { return GetFlagType() == 1; }
    void SetIsTree(uint32 value) { SetFlagType(1, value); }
    uint32 GetIsPalmTree() const { return GetFlagType() == 2; }
    void SetIsPalmTree(uint32 value) { SetFlagType(2, value); }
    uint32 GetDontCollideWithFlyer() const {
        return GetFlagBit(10);
    }
    void SetDontCollideWithFlyer(uint32 value) {
        SetFlagBit(10, value);
    }
    uint32 GetIsAnyTree() const {
        return GetIsTree() || GetIsPalmTree();
    }
    uint32 GetIsCrane() const { return GetFlagType() == 9; }
    void SetIsCrane(uint32 value) { SetFlagType(9, value); }
    uint32 GetIsDisplayInWetOnly() const {
        return GetFlagType() == 10;
    }
    void SetIsDisplayInWetOnly(uint32 value) {
        SetFlagType(10, value);
    }
    uint32 GetDoesNotProvideCover() const {
        return GetFlagType() == 11;
    }
    void SetDoesNotProvideCover(uint32 value) {
        SetFlagType(11, value);
    }
    uint32 GetIsUpgrade() const { return GetFlagBit(15); }
    uint32 GetIsReplacementUpgrade() const {
        return GetFlagBit(8);
    }
    uint32 GetUpgradeId() const { return (m_flags >> 10) & 0x1Fu; }
    void SetupVehicleUpgradeFlags(const char* name); // 0x45AD28
};

VALIDATE_SIZE(CAtomicModelInfo, 0x48);

// CDamageAtomicModelInfo (AtomicModelInfo.h:126, size 0x50).
class CDamageAtomicModelInfo : public CAtomicModelInfo {
public:
    RpAtomic* m_pDamageAtomic; // 0x48
    // Static in the original (DWARF external declaration),
    // _ZN22CDamageAtomicModelInfo23m_bCreateDamagedVersionE
    // @ 0xA06660.
    static bool m_bCreateDamagedVersion;

    CDamageAtomicModelInfo() = default;
    ~CDamageAtomicModelInfo() override = default; // D0 0x45B3B4

    CDamageAtomicModelInfo* AsDamageAtomicModelInfoPtr() override;
    // 0x45B3B8
    void Init() override; // 0x45B140
    void SetDamagedAtomic(RpAtomic* atomic); // 0x45B164
    RpAtomic* GetDamagedAtomic() { return m_pDamageAtomic; }
    RwObject* CreateInstance() override;              // 0x45B2A4
    RwObject* CreateInstance(RwMatrixTag* matrix) override; // 0x45B1C0
    void DeleteRwObject() override;                   // 0x45B334
    static void SetCreateDamagedVersion(bool create) {
        m_bCreateDamagedVersion = create;
    }
};

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_SIZE(CDamageAtomicModelInfo, 0x50);
VALIDATE_OFFSET(CDamageAtomicModelInfo, m_pDamageAtomic, 0x48);
#pragma GCC diagnostic pop

// CLodAtomicModelInfo (LodAtomicModelInfo.h:31, size 0x50).
class CLodAtomicModelInfo : public CAtomicModelInfo {
public:
    int16 numChildren;          // 0x48
    int16 numChildrenRendered;  // 0x4A

    CLodAtomicModelInfo() = default;
    ~CLodAtomicModelInfo() override = default; // D0 0x45BF70

    uint8 GetModelType() override; // 0x45BF78, 8
    CLodAtomicModelInfo* AsLodAtomicModelInfoPtr() override;
    // 0x45BF74
    // 0x45BF6C: tail CAtomicModelInfo::Init; the child counters
    // are NOT reset (TERAMATI).
    void Init() override;

    // Inline in the original; INFERENSI from the DWARF
    // declarations (HasLodChildBeenRendered semantics BELUM
    // TERBUKTI: != 0 chosen over == numChildren).
    void AddLodChild() { numChildren++; }
    int32 GetNumLodChildren() { return numChildren; }
    void AddLodChildRendered() { numChildrenRendered++; }
    void ResetLodRenderedCounter() { numChildrenRendered = 0; }
    bool HasLodChildBeenRendered() {
        return numChildrenRendered != 0;
    }
};

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_SIZE(CLodAtomicModelInfo, 0x50);
VALIDATE_OFFSET(CLodAtomicModelInfo, numChildren, 0x48);
VALIDATE_OFFSET(CLodAtomicModelInfo, numChildrenRendered, 0x4A);
#pragma GCC diagnostic pop
