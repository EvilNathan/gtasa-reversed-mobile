#pragma once

#include "../../core/Types.h"
#include "../Audio/AEVehicleAudioEntity.h" // CAEAudioEntity, CAESound, CVector
#include "../Maths/Quaternion.h"           // RwV3d, RwMatrixTag

// FxSystem_c — original in Effects/fxSystem.cpp (DWARF decl
// Effects/fxSystem.h:287, size 0x148). All 38 ledger FxSystem_c
// symbols (ctor/dtor C1/C2/D1/D2 aliases counted separately) are
// reimplemented in FxSystem.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256 12527bfd...),
// 0x43EFE4..0x440728. Status: reversed, NOT yet verified on
// device (see ledger). Claims are TERAMATI (DWARF/disassembly of
// the locked build) unless marked INFERENSI / BELUM TERBUKTI.
// DWARF bool8 is spelled uint8 here (same ABI/mangling).
//
// QUIRKS preserved (TERAMATI):
// - Play() from playStatus 2 skips the currTime reset and the
//   prim Reset loop, but still re-rolls m_loopInterval and
//   clears m_stopParticleCreation/m_prevCulled. Pause() toggles
//   0<->2 and leaves 1 (stopped) alone.
// - The matrix AddParticle overload does NOT check m_enabled,
//   the RwV3d overload does. Both share the FxQuality rand gate
//   (GetFxQuality is called twice on the passing path).
// - Init() leaks any previous m_boundingSphere (overwrites the
//   pointer with nullptr first); Exit() does not null
//   m_fxPrimPtrs after delete[].
// - Update() destroys the composite matrix back to the FxManager
//   pool BEFORE reading its position for the camera distance
//   and again for DoFxAudio (pool memory, still intact).
// - ForAllParticles only calls back for prim BPs with m_type==0,
//   so the callback's int argument is always 0 in practice.
// - DoFxAudio recomputes all 13 name hashes with
//   CKeyGen::GetUppercaseKey on every call and re-reads
//   m_bpPtr->m_hashName before every comparison.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - ListItem_c/List_c below duplicate the minimal copies in
//   Fx/Fx.h (parallel Fx_c work) and Core/Interior.h; one shared
//   Effects/fxList.h definition must win. FxPrtMult_c is only
//   forward-declared here (full copy in Fx/Fx.h).
// - Fx_c/FxManager_c are reached through minimal local
//   declarations in FxSystem.cpp (asm-mangled names match);
//   Fx/Fx.h owns Fx_c, FxManager_c is not reversed yet.
// - CAEFireAudioEntity below is layout-true but its methods are
//   external (Audio/AEFireAudioEntity.cpp, not reversed); its
//   ctor/dtor were inlined in the original, so they are
//   defaulted here and FxSystem_c's ctor/dtor reproduce the
//   observed field writes / base-dtor call. CAEAudioEntity and
//   CAESound come from Audio/AEVehicleAudioEntity.h.
// - CEntity/RwCamera/RwTexture/FxName32_t are forward-declared;
//   the .cpp reaches CEntity::m_pRwObject (+0x20) and the camera
//   frame position by raw offset.

class CEntity;
class FxPrtMult_c;
class FxSystem_c;
struct RwCamera;
struct RwTexture;
struct FxName32_t;

// ListItem_c / List_c — Effects/fxList.h:70 / :102 (DWARF sizes
// 0x10 / 0x18). Methods external (fxList.cpp, not reversed).
class ListItem_c {
public:
    ListItem_c* m_prev; // 0x00
    ListItem_c* m_next; // 0x08

    ListItem_c();  // 0x43D7B8
    ~ListItem_c(); // 0x43D7C0 (D1/D2)
};
VALIDATE_SIZE(ListItem_c, 0x10);
VALIDATE_OFFSET(ListItem_c, m_prev, 0x0);
VALIDATE_OFFSET(ListItem_c, m_next, 0x8);

class List_c {
public:
    ListItem_c* m_head; // 0x00
    ListItem_c* m_tail; // 0x08
    int32 m_numItems;   // 0x10
    // 0x14..0x17 tail padding

    List_c();  // 0x43D7C4
    ~List_c(); // 0x43D7D0 (D1/D2)
    int32 AddItem(ListItem_c* item);    // 0x43D7D4
    int32 RemoveItem(ListItem_c* item); // 0x43D804
    ListItem_c* RemoveHead();           // 0x43D840
    int32 RemoveAll();                  // 0x43D884
    int32 GetNumItems();                // 0x43D894
};
VALIDATE_SIZE(List_c, 0x18);
VALIDATE_OFFSET(List_c, m_head, 0x0);
VALIDATE_OFFSET(List_c, m_tail, 0x8);
VALIDATE_OFFSET(List_c, m_numItems, 0x10);

// FxSphere_c — Effects/fxSphere.h (DWARF size 0x14). Ctor is a
// single ret in the original (0x43EC18); allocation goes through
// CMemoryMgr::Malloc(0x14) at every site here, never operator new.
class FxSphere_c {
public:
    RwV3d m_center;            // 0x00
    float m_radius;            // 0x0C
    int32 m_lastPlaneRejected; // 0x10

    FxSphere_c() = default; // 0x43EC18 is a bare ret in the
                            // original; defaulted inline here
};
VALIDATE_SIZE(FxSphere_c, 0x14);
VALIDATE_OFFSET(FxSphere_c, m_center, 0x0);
VALIDATE_OFFSET(FxSphere_c, m_radius, 0xC);
VALIDATE_OFFSET(FxSphere_c, m_lastPlaneRejected, 0x10);

// FxBox_c (DWARF size 0x18, fxSystem.h). No methods.
class FxBox_c {
public:
    float minX; // 0x00
    float maxX; // 0x04
    float minY; // 0x08
    float maxY; // 0x0C
    float minZ; // 0x10
    float maxZ; // 0x14
};
VALIDATE_SIZE(FxBox_c, 0x18);
VALIDATE_OFFSET(FxBox_c, minX, 0x0);
VALIDATE_OFFSET(FxBox_c, maxZ, 0x14);

// Particle_c (DWARF size 0x10: ListItem_c only). Concrete
// particles derive from it; FxSystem.cpp reads the position at
// +0x18 and the owning FxSystem_c* at +0x30 by raw offset
// (offsets TERAMATI, field names BELUM TERBUKTI).
class Particle_c : public ListItem_c {};
VALIDATE_SIZE(Particle_c, 0x10);

// FxFrustumInfo_c (DWARF size 0x54): bounding sphere + 4 planes
// of 0x10 each. IsCollision external (0x43ECBC, not reversed).
class FxFrustumInfo_c {
public:
    FxSphere_c m_boundingSphere; // 0x00
    uint8 m_planes[0x40];        // 0x14, FxPlane_c[4]

    // Defaulted: no out-of-line ctor symbol in the original
    // (see FxFrustumInfo.h).  Declaring it external left the
    // rev FxManager_c ctor calling an undefined stub (r5
    // ctor_20/21 SIGSEGV).
    FxFrustumInfo_c() = default;
    int32 IsCollision(FxSphere_c* sphere); // 0x43ECBC
};
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_SIZE(FxFrustumInfo_c, 0x54);
VALIDATE_OFFSET(FxFrustumInfo_c, m_boundingSphere, 0x0);
VALIDATE_OFFSET(FxFrustumInfo_c, m_planes, 0x14);

class FxPrim_c;

// FxPrimBP_c (DWARF size 0x70, abstract). Vtable slot order
// TERAMATI from DWARF vtable_elem_location: 0/1 ~D1/~D0, 2 Load,
// 3 LoadTextures, 4 CreateInstance, 5 Update, 6 Render,
// 7 FreePrtFromPrim. Only CreateInstance is called here.
class FxPrimBP_c {
public:
    int8 m_type;        // 0x08
    int8 m_srcBlendId;  // 0x09
    int8 m_dstBlendId;  // 0x0A
    uint8 m_alphaOn;    // 0x0B (bool8)
    uint8 m_pad0C[0x4];
    int16* m_matVals_i16;    // 0x10
    RwTexture* m_texturePtr;  // 0x18
    RwTexture* m_texturePtr2; // 0x20
    RwTexture* m_texturePtr3; // 0x28
    RwTexture* m_texturePtr4; // 0x30
    int32 m_txdIndex;         // 0x38
    uint8 m_pad3C[0x4];
    List_c m_particleList;    // 0x40
    uint8 m_fxInfoMan[0x18];  // 0x58, FxInfoManager_c

    FxPrimBP_c(); // external
    virtual ~FxPrimBP_c() = 0;
    virtual uint8 Load(unsigned long long file, int32 a,
                       FxName32_t* name) = 0;
    virtual uint8 LoadTextures(FxName32_t* name, int32 a) = 0;
    virtual FxPrim_c* CreateInstance() = 0;
    virtual int32 Update(float deltaTime) = 0;
    virtual void Render(RwCamera* camera, uint32 a, float b,
                        uint8 c) = 0;
    virtual uint8 FreePrtFromPrim(FxSystem_c* system) = 0;
};
VALIDATE_SIZE(FxPrimBP_c, 0x70);
VALIDATE_OFFSET(FxPrimBP_c, m_type, 0x8);
VALIDATE_OFFSET(FxPrimBP_c, m_matVals_i16, 0x10);
VALIDATE_OFFSET(FxPrimBP_c, m_particleList, 0x40);
VALIDATE_OFFSET(FxPrimBP_c, m_fxInfoMan, 0x58);

// FxPrim_c (DWARF size 0x20, abstract). Vtable slots TERAMATI:
// 0/1 ~D1/~D0, 2 Init, 3 Update, 4 Reset, 5/6 AddParticle.
// Enable is non-virtual (0x43EC10).
class FxPrim_c {
public:
    FxPrimBP_c* m_bpPtr;     // 0x08
    FxSystem_c* m_fxSysPtr;  // 0x10
    uint8 m_enabled;         // 0x18 (bool8)
    uint8 m_pad19[0x7];

    FxPrim_c(); // 0x43EBD4, external
    virtual ~FxPrim_c() = 0; // D1/D2 0x43EBF4, D0 0x43EC0C
    virtual uint8 Init(FxPrimBP_c* bp, FxSystem_c* system) = 0;
    virtual void Update(float currTime, float deltaTime) = 0;
    virtual void Reset() = 0;
    virtual void AddParticle(RwV3d* pos, RwV3d* vel, float a,
                             FxPrtMult_c* mult, float b, float c,
                             uint8 d) = 0;
    virtual void AddParticle(RwMatrixTag* matrix, RwV3d* vel,
                             float a, FxPrtMult_c* mult, float b,
                             float c, uint8 d) = 0;
    void Enable(uint8 enable); // 0x43EC10, external
};
VALIDATE_SIZE(FxPrim_c, 0x20);
VALIDATE_OFFSET(FxPrim_c, m_bpPtr, 0x8);
VALIDATE_OFFSET(FxPrim_c, m_fxSysPtr, 0x10);
VALIDATE_OFFSET(FxPrim_c, m_enabled, 0x18);

// FxSystemBP_c (DWARF size 0x38). Methods external
// (Effects/fxSystemBP.cpp, not reversed); only fields are read
// here. m_playMode values TERAMATI from Update/PlayAndKill:
// 0 stop+kill, 1 clamp at length, 2 loop with interval,
// 3 stop, and culling only applies when m_playMode != 0.
class FxSystemBP_c : public ListItem_c {
public:
    uint32 m_hashName;       // 0x10
    float m_length;          // 0x14
    float m_loopIntervalMin; // 0x18
    float m_loopIntervalMax; // 0x1C
    uint16 m_cullDist_ui16;  // 0x20, fixed point /256
    int8 m_playMode;         // 0x22
    int8 m_numFxPrimBPs;     // 0x23
    uint8 m_pad24[0x4];
    FxPrimBP_c** m_fxPrimBPPtrs; // 0x28
    FxSphere_c* m_boundingSphere; // 0x30

    FxSystemBP_c();  // 0x43EDC8, external
    ~FxSystemBP_c(); // 0x43EDEC, external
};
VALIDATE_SIZE(FxSystemBP_c, 0x38);
VALIDATE_OFFSET(FxSystemBP_c, m_hashName, 0x10);
VALIDATE_OFFSET(FxSystemBP_c, m_length, 0x14);
VALIDATE_OFFSET(FxSystemBP_c, m_cullDist_ui16, 0x20);
VALIDATE_OFFSET(FxSystemBP_c, m_playMode, 0x22);
VALIDATE_OFFSET(FxSystemBP_c, m_fxPrimBPPtrs, 0x28);
VALIDATE_OFFSET(FxSystemBP_c, m_boundingSphere, 0x30);

// CAEFireAudioEntity (Audio/AEFireAudioEntity.h:41, DWARF size
// 0xA8). Embedded in FxSystem_c; methods external, not reversed.
// No out-of-line ctor/dtor symbol exists in the original (both
// inlined into FxSystem_c's), so they are defaulted here.
class CAEFireAudioEntity : public CAEAudioEntity {
public:
    CAESound* m_pFireSound;              // 0x90
    CAESound* m_pFireSound2;             // 0x98
    FxSystem_c* m_pParentEffectSystem;   // 0xA0

    static int8 m_snLastFireFrequencyIndex; // 0xBAAF98

    CAEFireAudioEntity() = default;
    ~CAEFireAudioEntity() = default;

    static void StaticInitialise(); // 0x559530
    void Initialise(FxSystem_c* parentEffectSystem); // 0x470B70
    void Terminate();                                // 0x470B7C
    void AddAudioEvent(int32 event, CVector& position); // 0x470BB0
    void UpdateParameters(CAESound* sound,
                          int16 playPosition) override; // 0x470ECC
    void PlayFireSounds(int32 event, CVector& position);  // 0x470D38
    void PlayWaterSounds(int32 event, CVector& position); // 0x470BFC
};
VALIDATE_SIZE(CAEFireAudioEntity, 0xA8);
VALIDATE_OFFSET(CAEFireAudioEntity, m_pFireSound, 0x90);
VALIDATE_OFFSET(CAEFireAudioEntity, m_pParentEffectSystem, 0xA0);

class FxSystem_c : public ListItem_c {
public:
    FxSystemBP_c* m_bpPtr;    // 0x10
    RwMatrixTag* m_parentMat; // 0x18
    CEntity* m_pEntity;       // 0x20
    // Anonymous union: no default init, matching the original
    // ctor leaving m_offsetMat untouched (r5 ctor_23 diff @40;
    // RwV3d NSDMI zeroed it in rev).
    union { RwMatrixTag m_offsetMat; };  // 0x28
    int8 m_playStatus;        // 0x68, 0 playing, 1 stopped, 2 paused
    int8 m_killStatus;        // 0x69, 0 alive, 1 kill at end,
                              // 2 kill now, 3 dead (Update returns 1)
    uint8 m_useConstTime;     // 0x6A (bool8)
    uint8 m_pad6B;
    float m_currTime;         // 0x6C
    float m_distToCam;        // 0x70
    uint16 m_constTime_ui16;  // 0x74, fixed point /256
    uint16 m_rateMult_ui16;   // 0x76, fixed point /1000
    uint16 m_timeMult_ui16;   // 0x78, fixed point /1000
    // Bitfield byte 0x7A, bit order TERAMATI from the masks in
    // the disassembly (allocated=bit0 .. mustCreatePrts=bit5).
    uint8 m_allocatedParentMat : 1;    // bit 0
    uint8 m_createLocal : 1;           // bit 1
    uint8 m_useZTest : 1;              // bit 2
    uint8 m_stopParticleCreation : 1;  // bit 3
    uint8 m_prevCulled : 1;            // bit 4
    uint8 m_mustCreatePrts : 1;        // bit 5
    uint8 m_pad7B;
    float m_loopInterval;          // 0x7C
    union { RwV3d m_velAdd; };     // 0x80, untouched by ctor
    uint8 m_pad8C[0x4];
    FxSphere_c* m_boundingSphere;  // 0x90
    FxPrim_c** m_fxPrimPtrs;       // 0x98
    CAEFireAudioEntity m_FireAudioEntity; // 0xA0

    FxSystem_c();  // 0x43EFE4
    ~FxSystem_c(); // 0x43F034

    void Play();        // 0x43F08C
    void Pause();       // 0x43F174
    void Stop();        // 0x43F194
    void PlayAndKill(); // 0x43F1F8
    void Kill();        // 0x43F2F0
    // m_parentMat = bone matrix of entity's clump hierarchy;
    // does not touch m_allocatedParentMat (quirk).
    void AttachToBone(CEntity* entity, int32 boneId); // 0x43F35C
    // The last float pair collapses to one value for the prim:
    // c < d ? 1 - d + c : 1 (TERAMATI). Parameter names beyond
    // pos/vel/mult are BELUM TERBUKTI.
    void AddParticle(RwV3d* pos, RwV3d* vel, float a,
                     FxPrtMult_c* mult, float b, float c, float d,
                     uint8 e); // 0x43F3C0
    void AddParticle(RwMatrixTag* matrix, RwV3d* vel, float a,
                     FxPrtMult_c* mult, float b, float c, float d,
                     uint8 e); // 0x43F4EC
    void EnablePrim(int32 primId, uint8 enable); // 0x43F610
    // Allocated parent matrix: copies into it; otherwise just
    // repoints m_parentMat at the argument.
    void SetMatrix(RwMatrixTag* matrix); // 0x43F620
    void SetOffsetPos(RwV3d* pos);       // 0x43F67C
    void AddOffsetPos(RwV3d* pos);       // 0x43F6A0
    void SetConstTime(uint8 useConstTime, float time); // 0x43F6D8
    void SetRateMult(float rateMult);   // 0x43F6E8
    void SetTimeMult(float timeMult);   // 0x43F700
    void SetVelAdd(RwV3d* velAdd);      // 0x43F718
    void CopyParentMatrix();            // 0x440268
    void GetCompositeMatrix(RwMatrixTag* matrix); // 0x43FEE4
    int32 GetPlayStatus();              // 0x4402BC
    void SetLocalParticles(uint8 createLocal); // 0x4402C4
    // Returns the number of particles visited.
    int32 ForAllParticles(void (*callback)(Particle_c*, int32,
                                           void**),
                          void* data); // 0x4402D4
    static void UpdateBoundingBoxCB(Particle_c* particle,
                                    int32 type,
                                    void** data); // 0x440388
    void GetBoundingBox(FxBox_c* box);            // 0x440420
    uint8 GetBoundingSphereWld(FxSphere_c* sphere); // 0x43F94C
    uint8 GetBoundingSphereLcl(FxSphere_c* sphere); // 0x44061C
    void SetBoundingSphere(FxSphere_c* sphere);     // 0x440644
    void ResetBoundingSphere();                     // 0x4406A0
    void SetZTestEnable(uint8 enable);              // 0x440708
    void SetMustCreatePrts(uint8 mustCreate);       // 0x440718
    // Declared in DWARF (fxSystem.h) but no symbols exist
    // (inlined at call sites); not implemented:
    // CEntity* GetBoneEntity();
    // void ClearParentMat();

    uint8 Init(FxSystemBP_c* bp, RwMatrixTag* offsetMat,
               RwMatrixTag* parentMat); // 0x43F72C, returns 1
    void Exit();                        // 0x43F894
    // Returns 1 only when killStatus reached 3 on a previous
    // call (system dead, safe to destroy); 0 otherwise.
    uint8 Update(RwCamera* camera, float deltaTime); // 0x43FA20
    uint8 IsVisible();  // 0x43F904
    void DoFxAudio(CVector position); // 0x43FF5C
};
VALIDATE_SIZE(FxSystem_c, 0x148);
VALIDATE_OFFSET(FxSystem_c, m_bpPtr, 0x10);
VALIDATE_OFFSET(FxSystem_c, m_parentMat, 0x18);
VALIDATE_OFFSET(FxSystem_c, m_pEntity, 0x20);
VALIDATE_OFFSET(FxSystem_c, m_offsetMat, 0x28);
VALIDATE_OFFSET(FxSystem_c, m_playStatus, 0x68);
VALIDATE_OFFSET(FxSystem_c, m_killStatus, 0x69);
VALIDATE_OFFSET(FxSystem_c, m_currTime, 0x6C);
VALIDATE_OFFSET(FxSystem_c, m_distToCam, 0x70);
VALIDATE_OFFSET(FxSystem_c, m_constTime_ui16, 0x74);
VALIDATE_OFFSET(FxSystem_c, m_loopInterval, 0x7C);
VALIDATE_OFFSET(FxSystem_c, m_velAdd, 0x80);
VALIDATE_OFFSET(FxSystem_c, m_boundingSphere, 0x90);
VALIDATE_OFFSET(FxSystem_c, m_fxPrimPtrs, 0x98);
VALIDATE_OFFSET(FxSystem_c, m_FireAudioEntity, 0xA0);
#pragma GCC diagnostic pop
