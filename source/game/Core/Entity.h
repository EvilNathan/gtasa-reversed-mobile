#pragma once

#include "../../core/Types.h"
#include "Placeable.h"
#include "Range.h" // CVector2D
#include "Vector.h"

// CEntity + CReference — originals in Core/Entity.cpp,
// Core/Entity.h and Core/references.cpp (DWARF decl Entity.h:68,
// size 0x60). All 63 ledger CEntity symbols are reimplemented in
// Entity.cpp from the arm64 disassembly of the locked target
// build (small virtuals 0x33AD14..0x33ADC8, main body
// 0x4CA668..0x4CEF04, references 0x4F3B58..0x4F3EB8, lighting
// 0x4F5954/0x4F59B4, ProcessLightsForEntity 0x6C7904,
// RemoveEscalatorsForEntity 0x6CA988, IsEntityOccluded
// 0x6D4B80). Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Vtable _ZTV7CEntity @ 0x82FED0 (size 0xC8, address point
// +0x10), 23 slots TERAMATI from relocations: 0 ~D1/D2, 1 ~D0,
// 2 Add(), 3 Add(const CRect&), 4 Remove(), 5 SetIsStatic,
// 6 SetModelIndex, 7 SetModelIndexNoCreate, 8 CreateRwObject,
// 9 DeleteRwObject, 10 GetBoundRect, 11 ProcessControl,
// 12 ProcessCollision, 13 ProcessShift, 14 TestCollision,
// 15 Teleport, 16 SpecialEntityPreCollisionStuff,
// 17 SpecialEntityCalcCollisionSteps, 18 PreRender, 19 Render,
// 20 SetupLighting, 21 RemoveLighting,
// 22 FlagToDestroyWhenNextProcessed. The declaration order
// below reproduces that slot order.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Collision/Collision.h defines a stub CEntity (plus empty
//   CVehicle/CPed derived from it) and its own CWorld/CCamera;
//   Collision/ColAccel.h defines a partial-layout CEntity,
//   CRect, CCamera/TheCamera. Replace those with this header.
// - Animation/CutsceneMgr.{h,cpp} forward-declares CEntity and
//   reaches RegisterReference/CleanUpOldReference/UpdateRpHAnim
//   through asm aliases; the real methods below supersede them.
// - tests/collision_stubs.cpp weak-stubs GetColModel,
//   RegisterReference, CleanUpOldReference,
//   DoesNotCollideWithFlyers and GetBoundCentre; the strong
//   definitions in Entity.cpp win at link time.
// - CRect below is the minimal DWARF layout (left/top/right/
//   bottom); ColAccel.h/ColStore.h carry their own copies.
//   Dedupe into a Maths/Rect.h when one lands.
// - CCamera/TheCamera come from BaseModelInfo.h (partial:
//   LODDistMultiplier only). Entity.cpp touches further camera
//   fields by offset; dedupe when CCamera is reversed.
// - C2dEffect/CModelInfo live in ModelInfo.h, but including it
//   here pulls VehicleModelInfo.h, whose void RwMatrixDestroy
//   declaration conflicts with Maths/Matrix.h (int32). This
//   header forward-declares C2dEffect/CColModel instead;
//   Entity.cpp includes BaseModelInfo/ClumpModelInfo directly
//   and redeclares CModelInfo/C2dEffect minimally. Dedupe once
//   the RwMatrixDestroy conflict is resolved.

class CPhysical; // Entities/Physical.h, not yet reversed
class CEntity;
class C2dEffect; // ModelInfo/ModelInfo.h
class CColModel; // Collision/ColModel.h
struct RwObject; // RenderWare

// CRect (Maths/Rect.h in the original, size 0x10, DWARF).
// top is the maximum y, bottom the minimum y (TERAMATI from
// GetBoundRect/Add). The default ctor values are the
// ColAccel.h copy's (INFERENSI); GetBoundRect overwrites all
// four fields anyway.
class CRect {
public:
    float left = 1e6f;    // 0x00
    float top = -1e6f;    // 0x04
    float right = -1e6f;  // 0x08
    float bottom = 1e6f;  // 0x0C

    CRect() = default;
    CRect(float l, float t, float r, float b)
        : left(l), top(t), right(r), bottom(b) {}
};

VALIDATE_SIZE(CRect, 0x10);
VALIDATE_OFFSET(CRect, left, 0x0);
VALIDATE_OFFSET(CRect, top, 0x4);
VALIDATE_OFFSET(CRect, right, 0x8);
VALIDATE_OFFSET(CRect, bottom, 0xC);

// CReference (Core/references.cpp, size 0x10, DWARF). Nodes
// live in CReferences::pEmptyList when free; ppReferenceAddress
// points at the owner's CEntity* slot.
class CReference {
public:
    CReference* pNext = nullptr;        // 0x00
    CEntity** ppReferenceAddress = nullptr; // 0x08
};

VALIDATE_SIZE(CReference, 0x10);
VALIDATE_OFFSET(CReference, pNext, 0x0);
VALIDATE_OFFSET(CReference, ppReferenceAddress, 0x8);

// CLink<T> is defined in Collision/Collision.h (item/prev/next,
// size 0x18 for pointer T); only the pointer is needed here.
template <typename T>
class CLink;

class CEntity : public CPlaceable {
public:
    // CFlags (Entity.h, size 0x08, DWARF): 32 bool bitfields in
    // the first uint32 (bit order TERAMATI, confirmed against
    // every flag test in the disassembly), then bdummy. The
    // original loads/stores the whole 64 bits at +0x28, so
    // bdummy is carried through untouched.
    struct CFlags {
        uint32 bUsesCollision : 1;             // bit 0
        uint32 bCollisionProcessed : 1;        // bit 1
        uint32 bIsStatic : 1;                  // bit 2
        uint32 bHasContacted : 1;              // bit 3
        uint32 bIsStuck : 1;                   // bit 4
        uint32 bIsInSafePosition : 1;          // bit 5
        uint32 bWasPostponed : 1;              // bit 6
        uint32 bIsVisible : 1;                 // bit 7
        uint32 bIsBIGBuilding : 1;             // bit 8
        uint32 bRenderDamaged : 1;             // bit 9
        uint32 bStreamingDontDelete : 1;       // bit 10
        uint32 bRemoveFromWorld : 1;           // bit 11
        uint32 bHasHitWall : 1;                // bit 12
        uint32 bImBeingRendered : 1;           // bit 13
        uint32 bDrawLast : 1;                  // bit 14
        uint32 bDistanceFade : 1;              // bit 15
        uint32 bDontCastShadowsOn : 1;         // bit 16
        uint32 bOffscreen : 1;                 // bit 17
        uint32 bIsStaticWaitingForCollision : 1; // bit 18
        uint32 bDontStream : 1;                // bit 19
        uint32 bUnderwater : 1;                // bit 20
        uint32 bHasPreRenderEffects : 1;       // bit 21
        uint32 bIsTempBuilding : 1;            // bit 22
        uint32 bDontUpdateHierarchy : 1;       // bit 23
        uint32 bHasRoadsignText : 1;           // bit 24
        uint32 bDisplayedSuperLowLOD : 1;      // bit 25
        uint32 bIsProcObject : 1;              // bit 26
        uint32 bBackfaceCulled : 1;            // bit 27
        uint32 bLightObject : 1;               // bit 28
        uint32 bUnimportantStream : 1;         // bit 29
        uint32 bTunnel : 1;                    // bit 30
        uint32 bTunnelTransition : 1;          // bit 31
        uint32 bdummy;                         // +0x04
    };

    // CEntityInfo (size 0x01, DWARF): nType in the low 3 bits,
    // nStatus in the high 5. Type values TERAMATI from use:
    // 1 building, 4 object, 5 dummy; 2 vehicle / 3 ped are
    // INFERENSI from the DWARF setter order. The ctor stores
    // 0x20 (type 0, status 4); the status name is BELUM
    // TERBUKTI from this binary.
    struct CEntityInfo {
        uint8 nType : 3;
        uint8 nStatus : 5;
    };

    RwObject* m_pRwObject;                 // 0x20
    CFlags m_nFlags;                       // 0x28
    uint16 RandomSeed;                     // 0x30
    int16 m_nModelIndex;                   // 0x32
    // 0x34..0x37 padding
    CReference* pReferences;               // 0x38
    CLink<CEntity*>* m_pLastRenderedLink;  // 0x40
    uint16 m_nScanCode;                    // 0x48
    uint8 m_iplIndex;                      // 0x4A
    uint8 m_areaCode;                      // 0x4B
    // 0x4C..0x4F padding
    CEntity* m_pLod;                       // 0x50
    uint8 numLodChildren;                  // 0x58
    int8 numLodChildrenRendered;           // 0x59
    CEntityInfo m_info;                    // 0x5A
    // 0x5B..0x5F tail padding

    CEntity();           // C1/C2 0x4CA668
    ~CEntity() override; // D1/D2 0x4CA6D0, D0 0x4CA72C

    // Virtuals in vtable slot order (see header note).
    virtual void Add();                    // 0x4CD574
    virtual void Add(const CRect& rect);   // 0x4CD5C0
    virtual void Remove();                 // 0x4CD888
    virtual void SetIsStatic(bool isStatic); // 0x33AD14
    virtual void SetModelIndex(uint32 index);        // 0x4CA790
    virtual void SetModelIndexNoCreate(uint32 index); // 0x4CA7C4
    virtual void CreateRwObject();         // 0x4CB298
    virtual void DeleteRwObject();         // 0x4CB698
    virtual CRect GetBoundRect() const;    // 0x4CB824
    virtual void ProcessControl();         // 0x33ADC0, empty
    virtual void ProcessCollision();       // 0x33ADC4, empty
    virtual void ProcessShift();           // 0x33AD3C, empty
    virtual bool TestCollision(bool applySpeed); // 0x33AD40, false
    // DWARF parameter type Bool8; uint8 has the same ABI and
    // matches the mangled name (h). Empty in the base.
    virtual void Teleport(CVector pos, uint8 resetRotation); // 0x33AD48
    virtual void SpecialEntityPreCollisionStuff(
        CPhysical* physical, bool applySpeed, bool& collided,
        bool& state1, bool& state2, bool& state3); // 0x33AD4C, empty
    virtual uint8 SpecialEntityCalcCollisionSteps(
        bool& isInWater, bool& isInWater2); // 0x33AD50, returns 1
    virtual void PreRender();              // 0x4CBDC0
    virtual void Render();                 // 0x4CCF24
    virtual bool SetupLighting();          // 0x4F5954
    virtual void RemoveLighting(bool reset); // 0x4F59B4
    virtual void FlagToDestroyWhenNextProcessed(); // 0x33AD58, empty

    bool HasPreRenderEffects();            // 0x4CA880
    void CreateEffects();                  // 0x4CAAF0
    void DestroyEffects();                 // 0x4CB0D0
    void AttachToRwObject(RwObject* object, bool updateMatrix); // 0x4CB494
    void DetachFromRwObject();             // 0x4CB5AC
    CVector GetBoundCentre() const;        // 0x4CB9F8
    void GetBoundCentre(CVector& out) const; // 0x4CBA6C
    void UpdateRwFrame();                  // 0x4CBAEC
    void UpdateRpHAnim();                  // 0x4CBB00
    void UpdateAnim();                     // 0x4CBB50
    bool GetIsOnScreen();                  // 0x4CBC98
    bool DoesNotCollideWithFlyers();       // 0x4CBD30
    void ModifyMatrixForTreeInWind();      // 0x4CC980
    void ModifyMatrixForCrane();           // 0x4CCB44
    void PreRenderForGlassWindow();        // 0x4CCBF0
    void BuildWindSockMatrix();            // 0x4CCC44
    void RenderEffects();                  // 0x4CCE98
    bool GetIsTouching(CEntity* other) const; // 0x4CD0B4
    bool GetIsTouching(const CVector& point, float radius) const; // 0x4CD1D4
    bool IsVisible();                      // 0x4CD2B0
    bool GetIsBoundingBoxOnScreen();       // 0x4CD360
    bool LivesInThisNonOverlapSector(int32 x, int32 y); // 0x4CDC14
    float GetDistanceFromCentreOfMassToBaseOfModel(); // 0x4CDC90
    CColModel& GetColModel();              // 0x4CDCDC
    void SetupBigBuilding();               // 0x4CDD20
    void ModifyMatrixForBannerInWind();    // 0x4CDD60
    void SetRwObjectAlpha(int32 alpha);    // 0x4CE054
    CVector FindTriggerPointCoors(int32 index); // 0x4CE134
    void CalculateBBProjection(CVector* a, CVector* b, CVector* c,
                               CVector* d); // 0x4CE1FC
    C2dEffect* GetRandom2dEffect(int32 type, uint8 checkEmpty); // 0x4CEDF8
    void RegisterReference(CEntity** ref);    // 0x4F3B58
    void PruneReferences();                   // 0x4F3DB4
    void CleanUpOldReference(CEntity** ref);  // 0x4F3E0C
    void ResolveReferences();                 // 0x4F3E58
    void ProcessLightsForEntity();            // 0x6C7904
    void RemoveEscalatorsForEntity();         // 0x6CA988
    bool IsEntityOccluded();                  // 0x6D4B80

    // Inline accessors: declared in DWARF Entity.h with no
    // symbol in the binary (inlined in the original). Bodies
    // INFERENSI from the declarations and the bit layout;
    // only the ones other reversed code needs are kept.
    void SetType(int32 type) { m_info.nType = type & 7; }
    int32 GetType() const { return m_info.nType; }
    void SetStatus(int32 status) { m_info.nStatus = status & 31; }
    int32 GetStatus() const { return m_info.nStatus; }
    bool GetIsTypeBuilding() const { return m_info.nType == 1; }
    bool GetIsTypeVehicle() const { return m_info.nType == 2; }
    bool GetIsTypePed() const { return m_info.nType == 3; }
    bool GetIsTypeObject() const { return m_info.nType == 4; }
    bool GetIsTypeDummy() const { return m_info.nType == 5; }
    // Physical = vehicle/ped/object (INFERENSI).
    bool GetIsPhysical() const {
        return m_info.nType >= 2 && m_info.nType <= 4;
    }
    uint32 GetModelIndex() const {
        return static_cast<uint16>(m_nModelIndex);
    }
    RwObject* GetRwObject() const { return m_pRwObject; }
    bool GetIsVisible() const { return m_nFlags.bIsVisible; }
    void SetIsVisible(bool visible) { m_nFlags.bIsVisible = visible; }
    bool GetIsStatic() const { return m_nFlags.bIsStatic; }
    bool GetUsesCollision() const { return m_nFlags.bUsesCollision; }
    void SetUsesCollision(bool uses) { m_nFlags.bUsesCollision = uses; }
    bool GetCollisionProcessed() const {
        return m_nFlags.bCollisionProcessed;
    }
    void SetCollisionProcessed(bool processed) {
        m_nFlags.bCollisionProcessed = processed;
    }
    uint16 GetScanCode() const { return m_nScanCode; }
    void SetScanCode(uint16 code) { m_nScanCode = code; }
    uint8 GetAreaCode() const { return m_areaCode; }
    void SetAreaCode(uint8 code) { m_areaCode = code; }
    uint8 GetIplIndex() { return m_iplIndex; }
    void SetIplIndex(uint8 index) { m_iplIndex = index; }
    CEntity* GetLod() { return m_pLod; }
    void SetLod(CEntity* lod) { m_pLod = lod; }
    // Position: matrix translation when allocated, else the
    // simple transform (TERAMATI pattern throughout).
    CVector GetPosition() const {
        return m_pMat ? CVector(m_pMat->tx, m_pMat->ty, m_pMat->tz)
                      : m_transform.m_translate;
    }
    // Allocate the pool matrix if needed and return it (the
    // original inlines this check at every GetMatrix() use).
    CMatrix& GetMatrix() {
        if (!m_pMat) {
            AllocateMatrix();
            m_transform.UpdateMatrix(m_pMat);
        }
        return *m_pMat;
    }
};

VALIDATE_SIZE(CEntity::CFlags, 0x8);
VALIDATE_SIZE(CEntity::CEntityInfo, 0x1);
VALIDATE_SIZE(CEntity, 0x60);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEntity, m_pRwObject, 0x20);
VALIDATE_OFFSET(CEntity, m_nFlags, 0x28);
VALIDATE_OFFSET(CEntity, RandomSeed, 0x30);
VALIDATE_OFFSET(CEntity, m_nModelIndex, 0x32);
VALIDATE_OFFSET(CEntity, pReferences, 0x38);
VALIDATE_OFFSET(CEntity, m_pLastRenderedLink, 0x40);
VALIDATE_OFFSET(CEntity, m_nScanCode, 0x48);
VALIDATE_OFFSET(CEntity, m_iplIndex, 0x4A);
VALIDATE_OFFSET(CEntity, m_areaCode, 0x4B);
VALIDATE_OFFSET(CEntity, m_pLod, 0x50);
VALIDATE_OFFSET(CEntity, numLodChildren, 0x58);
VALIDATE_OFFSET(CEntity, numLodChildrenRendered, 0x59);
VALIDATE_OFFSET(CEntity, m_info, 0x5A);
#pragma GCC diagnostic pop
