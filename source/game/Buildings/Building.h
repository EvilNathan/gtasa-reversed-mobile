#pragma once

#include <cstddef>

#include "../Animation/RpAnimBlend.h" // RwFrame, RpClump, RpAtomic
#include "../Core/Entity.h"           // CEntity

// CBuilding + CAnimatedBuilding (Buildings/Building.cpp,
// Building.h:15/:29) + CDummyObject (Objects/DummyObject.cpp,
// DummyObject.h:12) + CCutsceneObject (Objects/
// CutsceneObject.cpp, CutsceneObject.h:25; SetupLighting/
// RemoveLighting bodies live in Core/Renderer.cpp in the
// original). All 29 ledger rows for the four classes (incl.
// C1/C2, D1/D2 aliases) reimplemented in Building.cpp from the
// arm64 disassembly of the locked target build: Building
// 0x33AAB4..0x33AD90, DummyObject 0x53B1EC..0x53B414,
// CutsceneObject 0x550B34..0x5511BC + lighting
// 0x4F5D04..0x4F5DFC. Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (DWARF/disassembly/relocations of
// the locked build) unless marked INFERENSI / BELUM TERBUKTI.
//
// None of CBuilding/CAnimatedBuilding/CDummyObject adds members
// (all size 0x60 = CEntity, DWARF); CCutsceneObject is 0x220
// over CObject (0x1F8). Vtables TERAMATI from relocations:
// CBuilding _ZTV @0x824EA0 and CAnimatedBuilding @0x824F68 are
// plain CEntity vtables except D0 (and Animated's
// ProcessControl/ProcessCollision/PreRender slots 11/12/18);
// CDummyObject @0x830208 likewise; CCutsceneObject @0x830F00
// carries the CPhysical/CObject overrides plus slot 23
// CPhysical::ProcessEntityCollision.
//
// Integration conflicts (do not edit those files from here;
// dedupe when the real classes land):
// - CDummy/CPhysical/CObject below are minimal layout-correct
//   bases (only the fields/virtuals these four classes touch),
//   declared here because Core/Dummy.h, Core/Physical.h and
//   Objects/Object.h are not reversed yet. Entity.h only
//   forward-declares CPhysical; Entity.cpp and CutsceneMgr.h
//   carry their own stub CPhysical/CObject declarations with
//   different layouts — replace all of them with the real
//   headers when reversed. CPhysical::m_fPrevDistFromCam sits
//   at 0x5C in CEntity's tail padding (DWARF); the compiler
//   reproduces that placement here (TERAMATI static_assert).
// - Objects/Object.h (landed while this batch was written)
//   defines its own CPhysical/CObject plus a minimal
//   CDummyObject stand-in derived straight from CEntity.
//   DWARF says CDummyObject derives from CDummy (below);
//   dedupe to one definition of each class when integrating,
//   keeping the bodies in Building.cpp for these four classes.
// - Animation/CutsceneMgr.cpp reaches CCutsceneObject's ctor
//   through an asm alias; the real ctor below supersedes it.
// - tests/collision_stubs.cpp weak-stubs the CCutsceneObject
//   ctor; the strong definition in Building.cpp wins.

class CColPoint;
class CRealTimeShadow;

// CDummy (Core/Dummy.h:12, size 0x60, DWARF): CEntity with no
// extra members; only ctor/dtor/pool operators exist. Bodies
// not yet reversed — declared with their original mangled
// names (ctor 0x4CA468, D1/D2 0x4CA4AC, D0 0x4CA4B0,
// operator new 0x4CA55C, operator delete 0x4CA514).
class CDummy : public CEntity {
public:
    CDummy();
    ~CDummy() override;
    static void* operator new(std::size_t size);
    static void operator delete(void* ptr);
};

VALIDATE_SIZE(CDummy, 0x60);

// CPhysical (Core/Physical.h:37, size 0x198, DWARF). Only the
// fields the classes in this header touch are named; the rest
// is padding at the DWARF offsets. m_nPhysicalFlags is the raw
// uint32 at 0x64; bit 29 is bRenderScorched (bit order
// TERAMATI from the DWARF flag list, confirmed by the scorched
// branch in CCutsceneObject::SetupLighting), bits 5/13 are
// bDoorPhysics/bCoorsFrozenByScript (tested together in
// CCutsceneObject::ProcessControl).
class CPhysical : public CEntity {
public:
    float m_fPrevDistFromCam;     // 0x5C, in CEntity tail padding
    uint32 m_LastCollisionTime;   // 0x60
    uint32 m_nPhysicalFlags;      // 0x64
    CVector m_vecMoveSpeed;       // 0x68
    char m_pad74[0x188 - 0x74];
    float m_lightingFromCollision;   // 0x188
    float m_lightingFromPointLights; // 0x18C
    CRealTimeShadow* m_pRealTimeShadow; // 0x190

    CPhysical();           // C1/C2 0x4E044C, not yet reversed
    ~CPhysical() override; // D1/D2 0x4E051C, D0 0x4E0568

    // Overrides TERAMATI from the CPhysical vtable @0x82FFB8;
    // bodies not yet reversed.
    void Add() override;
    void Remove() override;
    CRect GetBoundRect() const override;
    void ProcessControl() override;   // 0x4E2494
    void ProcessCollision() override;
    void ProcessShift() override;
    bool TestCollision(bool applySpeed) override;
    // Slot 23, the one virtual CPhysical adds. Return type
    // INFERENSI (bool); mangling does not encode it.
    virtual bool ProcessEntityCollision(CEntity* entity,
                                        CColPoint* colPoint);
    float GetLightingFromCol(bool generate) const; // 0x4EB144
};

VALIDATE_SIZE(CPhysical, 0x198);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CPhysical, m_fPrevDistFromCam, 0x5C);
VALIDATE_OFFSET(CPhysical, m_LastCollisionTime, 0x60);
VALIDATE_OFFSET(CPhysical, m_nPhysicalFlags, 0x64);
VALIDATE_OFFSET(CPhysical, m_vecMoveSpeed, 0x68);
VALIDATE_OFFSET(CPhysical, m_lightingFromCollision, 0x188);
VALIDATE_OFFSET(CPhysical, m_lightingFromPointLights, 0x18C);
VALIDATE_OFFSET(CPhysical, m_pRealTimeShadow, 0x190);
#pragma GCC diagnostic pop

// CObject (Objects/Object.h:93, size 0x1F8, DWARF). Only
// ObjectCreatedBy (written by the CCutsceneObject ctor) is
// named. Bodies not yet reversed; addresses TERAMATI.
class CDummyObject;
class CObject : public CPhysical {
public:
    char m_pad198[0x1A0 - 0x198];
    uint8 ObjectCreatedBy; // 0x1A0
    char m_pad1A1[0x1F8 - 0x1A1];

    CObject();           // C1/C2 0x53B828
    ~CObject() override; // D1/D2 0x53BDA0, D0 0x53C014
    static void* operator new(std::size_t size); // 0x53C0C0
    static void operator delete(void* ptr);      // 0x53C078
    // Static in the original: the only argument is the dummy
    // (TERAMATI 0x53B2D0 call site).
    static CObject* Create(CDummyObject* dummy); // 0x53C4E4

    // Overrides TERAMATI from the CObject vtable @0x8303A0.
    void SetIsStatic(bool isStatic) override; // 0x53E8A8
    void CreateRwObject() override;
    void ProcessControl() override;
    void Teleport(CVector pos, uint8 resetRotation) override;
    void SpecialEntityPreCollisionStuff(
        CPhysical* physical, bool applySpeed, bool& collided,
        bool& state1, bool& state2, bool& state3) override;
    uint8 SpecialEntityCalcCollisionSteps(
        bool& isInWater, bool& isInWater2) override;
    void PreRender() override;
    void Render() override;
    bool SetupLighting() override;
    void RemoveLighting(bool reset) override;
};

VALIDATE_SIZE(CObject, 0x1F8);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CObject, ObjectCreatedBy, 0x1A0);
#pragma GCC diagnostic pop

// CBuilding (Building.h:15, size 0x60): a plain CEntity of
// type 1 (building) that uses collision. Pool-allocated from
// CPools::ms_pBuildingPool.
class CBuilding : public CEntity {
public:
    CBuilding();           // C1/C2 0x33AAB4
    ~CBuilding() override; // D1/D2 = ~CEntity (vtable slot 0),
                           // D0 0x33AD5C
    static void* operator new(std::size_t size) noexcept; // 0x33AB00
    static void operator delete(void* ptr);      // 0x33AB84
    // DeleteRwObject, drop the old model from streaming if its
    // ref count is already 0, then just store the new index —
    // no CreateRwObject, the caller recreates (0x33ABCC).
    void ReplaceWithNewModel(int32 modelIndex);
};

VALIDATE_SIZE(CBuilding, 0x60);

// CAnimatedBuilding (Building.h:29, size 0x60): building whose
// RwObject is animated. The ctor has no symbol in the binary
// (inlined at call sites, DWARF); it adds nothing over
// CBuilding's.
class CAnimatedBuilding : public CBuilding {
public:
    CAnimatedBuilding() = default;
    ~CAnimatedBuilding() override; // D0 0x33ACB0
    void ProcessControl() override;   // 0x33AD28, empty
    // Only marks bIsInSafePosition (0x33AD2C) — animated
    // buildings never collide-process, TERAMATI quirk.
    void ProcessCollision() override;
    // If it has an RwObject: CEntity::PreRender +
    // UpdateRwFrame + UpdateRpHAnim (0x33AC6C).
    void PreRender() override;
};

VALIDATE_SIZE(CAnimatedBuilding, 0x60);

// CDummyObject (DummyObject.h:12, size 0x60): placeholder for
// a streamed-out object; converts to/from CObject.
class CDummyObject : public CDummy {
public:
    CDummyObject();                  // C1/C2 0x53B1EC
    explicit CDummyObject(CObject* object); // C1/C2 0x53B21C
    ~CDummyObject() override; // D1/D2 0x53B28C, D0 0x53B290
    // Spawn the real object (CObject::Create), hand it the
    // LOD pointer and clear own collision/visibility
    // (0x53B2B4). Returns nullptr if Create failed.
    CObject* CreateObject();
    // Take over the object's RwObject/LOD (0x53B32C).
    void UpdateFromObject(CObject* object);
};

VALIDATE_SIZE(CDummyObject, 0x60);

// CCutsceneObject (CutsceneObject.h:25, size 0x220). The
// attach union at 0x1F8 holds either a bone index into m_pObj
// or a raw RwFrame; m_pObj null means frame-attached, both
// null means free. AttachToFrame/AttachToBone/
// IsAttachedToMatrix/SetInitialPos are declared in DWARF
// (CutsceneObject.h:36-44) but have no symbols in the binary
// (inlined), so they are not declared here.
class CCutsceneObject : public CObject {
public:
    union {                    // 0x1F8
        int32 m_boneIndex;
        RwFrame* m_pFrame;
    };
    CCutsceneObject* m_pObj;   // 0x200
    CVector m_vecInitialPos;   // 0x208
    CVector m_vecAddPos;       // 0x214

    CCutsceneObject();           // C1/C2 0x550B34
    ~CCutsceneObject() override; // D1/D2 0x550BD0, D0 0x550BE4
    void SetModelIndex(uint32 index) override; // 0x550C18
    void ProcessControl() override;            // 0x550DB0
    void PreRender() override;                 // 0x550F44
    bool SetupLighting() override;             // 0x4F5D04
    // The bool argument is ignored in the original (0x4F5DDC).
    void RemoveLighting(bool reset) override;
};

VALIDATE_SIZE(CCutsceneObject, 0x220);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CCutsceneObject, m_boneIndex, 0x1F8);
VALIDATE_OFFSET(CCutsceneObject, m_pFrame, 0x1F8);
VALIDATE_OFFSET(CCutsceneObject, m_pObj, 0x200);
VALIDATE_OFFSET(CCutsceneObject, m_vecInitialPos, 0x208);
VALIDATE_OFFSET(CCutsceneObject, m_vecAddPos, 0x214);
#pragma GCC diagnostic pop
