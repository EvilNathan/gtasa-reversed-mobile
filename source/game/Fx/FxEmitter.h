#pragma once

#include "../../core/Types.h"
#include "../Maths/Quaternion.h" // RwV3d, RwMatrixTag
#include "FxList.h"              // List_c, ListItem_c (canonical)

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"

// FxEmitterBP_c — original in Effects/fxEmitter.cpp + fxLoad.cpp
// (DWARF decl Effects/fxEmitter.h:105, size 0x78). All 15 ledger
// FxEmitterBP_c symbols (ctor/dtor C1/C2/D1/D2 aliases counted
// separately) are reimplemented in FxEmitter.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...af11, verified), 0x4370E0..0x438D34 and
// 0x559D58..0x559FB8. Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (DWARF/disassembly of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI. DWARF bool8
// is spelled uint8 here (same ABI/mangling).
//
// QUIRKS preserved (TERAMATI):
// - Ctor only sets m_type=0 on top of the FxPrimBP_c base ctor
//   (which constructs m_particleList and nulls the 4 textures);
//   lod/heat/flat fields and m_fxInfoMan are left uninitialised.
// - operator new allocates from g_fxMan's FxMemoryPool_c
//   (+0x100) with align 4 and the size truncated to int32.
// - CreateInstance allocates a bare FxPrim_c (0x20) and swaps
//   in the FxEmitter_c vtable; no FxEmitter_c ctor runs.
// - Update returns the particle count from BEFORE the loop,
//   skips paused systems (playStatus 2), and un-kills systems
//   with killStatus 3 back to 2. Freed particles go to the
//   GLOBAL g_fxMan pool.
// - Render: a heat-haze FxInfo (type 0x4008) suppresses normal
//   rendering and only sets g_fxMan.m_foundHeatHazeInfo; the
//   alpha argument is overwritten by the brightness factor of
//   the first non-self-lit particle and reused for the rest;
//   spriteRect.x/y are only refreshed for trail particles
//   (stale values otherwise; uninitialised on the first such
//   particle in the original, zero-initialised here);
//   the borrowed matrix is returned to the pool BEFORE its
//   pos is read for the LOD distance; smoke particles spawn
//   into g_fx.m_fxSysSmokeHuge at the LOCAL particle pos.
// - LoadTextures only loads textures 2-4 for version >= 102
//   and leaves a slot untouched when its name is "NULL".
// - Load ignores the base-class result and both sscanf
//   results; lod values are (int16)(value * 64).
//
// CONFLICTS / DEDUPE for the coordinator (do not include
// together): Fx/FxSystem.h defines FxPrimBP_c/FxPrim_c/
// Particle_c/List_c stand-ins (m_fxInfoMan as uint8[0x18]);
// Fx/FxManager.h defines FxEmitterPrt_c (tail padding instead
// of the real fields at 0x3E..0x47); Fx/Fx.h defines
// RwRGBA/FxPrtMult_c/List_c. This header carries the DWARF
// layouts for FxPrimBP_c, FxEmitterPrt_c, FxInfoManager_c,
// MovementInfo_t and RenderInfo_t; dedupe at integration.
// FxSystem_c/FxSystemBP_c below are minimal stand-ins (only
// the fields/methods touched here); FxSystem.h owns them.

class FxSystem_c;
class FxPrim_c;
class FxPrimBP_c;
struct RwCamera;
struct RwTexture;
struct RwRaster;

// FxName32_t — Effects/fxSystem.h:75. DWARF only forward-
// declares the struct; the 0x20 stride between the four names
// in LoadTextures is TERAMATI, the char[32] spelling INFERENSI.
struct FxName32_t {
    char m_name[32];
};
VALIDATE_SIZE(FxName32_t, 0x20);

struct RwRGBA { // DWARF size 0x4
    uint8 r, g, b, a;
};
VALIDATE_SIZE(RwRGBA, 0x4);

struct RwV2d {
    float x, y;
};
VALIDATE_SIZE(RwV2d, 0x8);

struct RwV4d {
    float x, y, z, w;
};
VALIDATE_SIZE(RwV4d, 0x10);

// FxPrtMult_c — Effects/fxUtils.h:119, size 0x1C (DWARF).
// Ctors external (fxUtils.cpp, not reversed).
class FxPrtMult_c {
public:
    float m_red;   // 0x00
    float m_green; // 0x04
    float m_blue;  // 0x08
    float m_alpha; // 0x0C
    float m_size;  // 0x10
    float m_rot;   // 0x14
    float m_life;  // 0x18

    FxPrtMult_c();
    FxPrtMult_c(float red, float green, float blue, float alpha,
                float size, float rot, float life);
};
VALIDATE_SIZE(FxPrtMult_c, 0x1C);
VALIDATE_OFFSET(FxPrtMult_c, m_size, 0x10);
VALIDATE_OFFSET(FxPrtMult_c, m_life, 0x18);

// MovementInfo_t — Effects/fxInfo.h:111, size 0x2C (DWARF).
struct MovementInfo_t {
    RwV3d pos;              // 0x00
    RwV3d vel;              // 0x0C
    float rot[4];           // 0x18
    uint8 hasFloatInfo;     // 0x28 (bool8)
    uint8 hasUnderwaterInfo; // 0x29 (bool8)
    uint8 m_pad2A[0x2];
};
VALIDATE_SIZE(MovementInfo_t, 0x2C);
VALIDATE_OFFSET(MovementInfo_t, vel, 0xC);
VALIDATE_OFFSET(MovementInfo_t, rot, 0x18);
VALIDATE_OFFSET(MovementInfo_t, hasFloatInfo, 0x28);

// RenderInfo_t — Effects/fxInfo.h:127, size 0xA4 (DWARF).
struct RenderInfo_t {
    RwRGBA colour;        // 0x00
    RwRGBA colour2;       // 0x04
    int32 colId;          // 0x08
    RwV2d size;           // 0x0C
    RwV2d sizeBias;       // 0x14
    RwV4d spriteRect;     // 0x1C
    int32 trailId;        // 0x2C
    float trailTime;      // 0x30
    uint8 hasAnimTextures; // 0x34 (bool8)
    int8 currTexId;       // 0x35
    uint8 hasHeatHaze;    // 0x36 (bool8)
    uint8 isSelfLit;      // 0x37 (bool8)
    RwMatrixTag flatMat;  // 0x38
    uint8 isFlat;         // 0x78 (bool8)
    uint8 hasDir;         // 0x79 (bool8)
    uint8 useVel;         // 0x7A (bool8)
    int8 smokeType;       // 0x7B
    RwV3d dirVec;         // 0x7C
    float smokeRed;       // 0x88
    float smokeGreen;     // 0x8C
    float smokeBlue;      // 0x90
    float smokeAlpha;     // 0x94
    float smokeBright;    // 0x98
    float smokeSize;      // 0x9C
    float smokeTime;      // 0xA0
};
VALIDATE_SIZE(RenderInfo_t, 0xA4);
VALIDATE_OFFSET(RenderInfo_t, colId, 0x8);
VALIDATE_OFFSET(RenderInfo_t, size, 0xC);
VALIDATE_OFFSET(RenderInfo_t, spriteRect, 0x1C);
VALIDATE_OFFSET(RenderInfo_t, trailId, 0x2C);
VALIDATE_OFFSET(RenderInfo_t, flatMat, 0x38);
VALIDATE_OFFSET(RenderInfo_t, isFlat, 0x78);
VALIDATE_OFFSET(RenderInfo_t, dirVec, 0x7C);
VALIDATE_OFFSET(RenderInfo_t, smokeRed, 0x88);

// FxInfo_c — Effects/fxInfo.h:188, size 0x10 (DWARF). Only
// m_type is read here; methods external (not reversed).
class FxInfo_c {
public:
    uint16 m_type;            // 0x08
    uint8 m_timeModeParticle; // 0x0A (bool8)
    uint8 m_pad0B[0x5];

    virtual ~FxInfo_c(); // external
    virtual uint8 Load(unsigned long long file, int32 version);
    virtual void GetValue(float a, float b, float c, float d,
                          uint8 e, void* out);
};
VALIDATE_SIZE(FxInfo_c, 0x10);
VALIDATE_OFFSET(FxInfo_c, m_type, 0x8);

// FxInfoManager_c — Effects/fxInfo.h:233, size 0x18 (DWARF).
// Methods external (fxInfo.cpp, not reversed). No ctor symbol
// exists in the original (members left uninitialised by the
// FxPrimBP_c ctor), so the ctor is defaulted; the dtor is
// defaulted here because the FxPrimBP_c base dtor already
// calls the real one (0x43E9BA8) — a declared member dtor
// would run it twice.
class FxInfoManager_c {
public:
    int32 m_numFxInfos;    // 0x00
    uint8 m_pad04[0x4];
    FxInfo_c** m_fxInfoPtrs; // 0x08
    int8 m_movementOffset;   // 0x10
    int8 m_renderOffset;     // 0x11
    uint8 m_pad12[0x6];

    FxInfoManager_c() = default;
    ~FxInfoManager_c() = default;

    uint8 Load(unsigned long long file, int32 version);
    FxInfo_c* AddFxInfo(int32 type);
    void ProcessEmissionInfo(float a, float b, float c,
                             uint8 d, void* info);
    void ProcessMovementInfo(float currTime, float lifeRatio,
                             float deltaTime, float length,
                             uint8 unknown, MovementInfo_t* info);
    void ProcessRenderInfo(float currTime, float lifeRatio,
                           float deltaTime, float length,
                           uint8 unknown, RenderInfo_t* info);
};
VALIDATE_SIZE(FxInfoManager_c, 0x18);
VALIDATE_OFFSET(FxInfoManager_c, m_fxInfoPtrs, 0x8);
VALIDATE_OFFSET(FxInfoManager_c, m_movementOffset, 0x10);

// Particle_c (DWARF size 0x10: ListItem_c only).
class Particle_c : public ListItem_c {};
VALIDATE_SIZE(Particle_c, 0x10);

// FxEmitterPrt_c — Effects/fxEmitter.h:40, size 0x48 (DWARF).
// No ctor symbol exists (the pool array only runs the
// ListItem_c base ctor per element), so it is defaulted.
class FxEmitterPrt_c : public Particle_c {
public:
    float m_life;           // 0x10
    float m_currLife;       // 0x14
    RwV3d m_pos;            // 0x18
    RwV3d m_vel;            // 0x24
    FxSystem_c* m_fxSysPtr; // 0x30
    uint8 m_multR;          // 0x38
    uint8 m_multG;          // 0x39
    uint8 m_multB;          // 0x3A
    uint8 m_multA;          // 0x3B
    uint8 m_multSize;       // 0x3C
    uint8 m_multRot;        // 0x3D
    uint8 m_randR;          // 0x3E
    uint8 m_randG;          // 0x3F
    uint8 m_randB;          // 0x40
    uint8 m_brightness;     // 0x41
    uint8 m_zRot;           // 0x42
    uint8 m_localToSystem;  // 0x43 (bool8)
    float m_currRot;        // 0x44

    FxEmitterPrt_c() = default;
    static void* operator new[](unsigned long size); // 0x4370C0,
    // separate ledger class, external
};
VALIDATE_SIZE(FxEmitterPrt_c, 0x48);
VALIDATE_OFFSET(FxEmitterPrt_c, m_life, 0x10);
VALIDATE_OFFSET(FxEmitterPrt_c, m_pos, 0x18);
VALIDATE_OFFSET(FxEmitterPrt_c, m_vel, 0x24);
VALIDATE_OFFSET(FxEmitterPrt_c, m_fxSysPtr, 0x30);
VALIDATE_OFFSET(FxEmitterPrt_c, m_multR, 0x38);
VALIDATE_OFFSET(FxEmitterPrt_c, m_randR, 0x3E);
VALIDATE_OFFSET(FxEmitterPrt_c, m_currRot, 0x44);
#pragma GCC diagnostic pop
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"

// FxSystemBP_c minimal stand-in (DWARF size 0x38); only
// m_length is read here. FxSystem.h owns the full layout.
class FxSystemBP_c : public ListItem_c {
public:
    uint32 m_hashName; // 0x10
    float m_length;    // 0x14
    uint8 m_pad18[0x20];

    FxSystemBP_c();  // external
    ~FxSystemBP_c(); // external
};
VALIDATE_SIZE(FxSystemBP_c, 0x38);
VALIDATE_OFFSET(FxSystemBP_c, m_length, 0x14);

// FxSystem_c minimal stand-in (DWARF size 0x148); only the
// fields/methods touched here. FxSystem.h owns the layout.
class FxSystem_c : public ListItem_c {
public:
    FxSystemBP_c* m_bpPtr; // 0x10
    uint8 m_pad18[0x50];
    int8 m_playStatus;     // 0x68
    int8 m_killStatus;     // 0x69
    uint8 m_pad6A[0x2];
    float m_currTime;      // 0x6C
    uint8 m_pad70[0x8];
    uint16 m_timeMult_ui16; // 0x78, fixed point /1000
    uint8 m_pad7A[0xCE];

    FxSystem_c();  // external (reversed, Fx/FxSystem.cpp)
    ~FxSystem_c(); // external (reversed)
    void GetCompositeMatrix(RwMatrixTag* matrix);
    void AddParticle(RwV3d* pos, RwV3d* vel, float a,
                     FxPrtMult_c* mult, float b, float c,
                     float d, uint8 e);
};
VALIDATE_SIZE(FxSystem_c, 0x148);
VALIDATE_OFFSET(FxSystem_c, m_bpPtr, 0x10);
VALIDATE_OFFSET(FxSystem_c, m_playStatus, 0x68);
VALIDATE_OFFSET(FxSystem_c, m_currTime, 0x6C);
VALIDATE_OFFSET(FxSystem_c, m_timeMult_ui16, 0x78);

// FxPrim_c — Effects/fxPrim.h, size 0x20 (DWARF). Vtable
// slots TERAMATI: 0/1 ~D1/~D0, 2 Init, 3 Update, 4 Reset,
// 5/6 AddParticle. Methods external (not reversed); declared
// non-pure so CreateInstance can placement-new it exactly as
// the original does before swapping the vtable.
class FxPrim_c {
public:
    FxPrimBP_c* m_bpPtr;    // 0x08
    FxSystem_c* m_fxSysPtr; // 0x10
    uint8 m_enabled;        // 0x18 (bool8)
    uint8 m_pad19[0x7];

    FxPrim_c(); // 0x43EBD4, external
    virtual ~FxPrim_c(); // D1/D2 0x43EBF4, external
    virtual uint8 Init(FxPrimBP_c* bp, FxSystem_c* system);
    virtual void Update(float currTime, float deltaTime);
    virtual void Reset();
    virtual void AddParticle(RwV3d* pos, RwV3d* vel, float a,
                             FxPrtMult_c* mult, float b,
                             float c, uint8 d);
    virtual void AddParticle(RwMatrixTag* matrix, RwV3d* vel,
                             float a, FxPrtMult_c* mult,
                             float b, float c, uint8 d);
    void Enable(uint8 enable); // 0x43EC10, external
};
VALIDATE_SIZE(FxPrim_c, 0x20);
VALIDATE_OFFSET(FxPrim_c, m_bpPtr, 0x8);
VALIDATE_OFFSET(FxPrim_c, m_enabled, 0x18);

// FxPrimBP_c — Effects/fxPrim.h:64, size 0x70 (DWARF).
// Vtable slots TERAMATI: 0/1 ~D1/~D0, 2 Load, 3 LoadTextures,
// 4 CreateInstance, 5 Update, 6 Render, 7 FreePrtFromPrim.
// All 8 slots are __cxa_pure_virtual in the _ZTV10FxPrimBP_c
// relocations of libGTASA.so ab39a4ce (TERAMATI), so every
// virtual below is pure; the dtor/Load pure bodies still live
// in FxPrimBP.cpp and D0 0x43EA70 is a brk #1 trap. The
// base ctor constructs m_particleList and nulls m_texturePtr
// ..m_texturePtr4; the base dtor destroys textures 1-3 only
// (not 4), then m_fxInfoMan and m_particleList (TERAMATI).
class FxPrimBP_c {
public:
    int8 m_type;        // 0x08
    int8 m_srcBlendId;  // 0x09
    int8 m_dstBlendId;  // 0x0A
    uint8 m_alphaOn;    // 0x0B (bool8)
    uint8 m_pad0C[0x4];
    int16* m_matVals_i16;     // 0x10
    RwTexture* m_texturePtr;  // 0x18
    RwTexture* m_texturePtr2; // 0x20
    RwTexture* m_texturePtr3; // 0x28
    RwTexture* m_texturePtr4; // 0x30
    int32 m_txdIndex;         // 0x38
    uint8 m_pad3C[0x4];
    List_c m_particleList;    // 0x40
    FxInfoManager_c m_fxInfoMan; // 0x58

    FxPrimBP_c(); // 0x43E9C8 (C2 only)
    virtual ~FxPrimBP_c() = 0; // D1/D2 0x43EA08, D0 trap
    virtual uint8 Load(unsigned long long file, int32 version,
                       FxName32_t* names) = 0;
    virtual uint8 LoadTextures(FxName32_t* names,
                               int32 version) = 0;
    virtual FxPrim_c* CreateInstance() = 0;
    virtual int32 Update(float deltaTime) = 0;
    virtual void Render(RwCamera* camera, uint32 unknown,
                        float alpha, uint8 heatHaze) = 0;
    virtual uint8 FreePrtFromPrim(FxSystem_c* system) = 0;
    RwMatrixTag* GetRWMatrix(RwMatrixTag* matrix); // 0x43EA74
};
VALIDATE_SIZE(FxPrimBP_c, 0x70);
VALIDATE_OFFSET(FxPrimBP_c, m_type, 0x8);
VALIDATE_OFFSET(FxPrimBP_c, m_matVals_i16, 0x10);
VALIDATE_OFFSET(FxPrimBP_c, m_texturePtr, 0x18);
VALIDATE_OFFSET(FxPrimBP_c, m_txdIndex, 0x38);
VALIDATE_OFFSET(FxPrimBP_c, m_particleList, 0x40);
VALIDATE_OFFSET(FxPrimBP_c, m_fxInfoMan, 0x58);

class FxEmitterBP_c : public FxPrimBP_c {
public:
    uint16 m_lodStart_ui16;   // 0x70, fixed point /64
    uint16 m_lodEnd_ui16;     // 0x72, fixed point /64
    uint8 m_hasFlatFxInfo;    // 0x74 (bool8)
    uint8 m_hasHeatHazeFxInfo; // 0x75 (bool8)
    uint8 m_pad76[0x2];

    FxEmitterBP_c();  // 0x4370E0 (C1/C2)
    ~FxEmitterBP_c() override; // 0x437114 (D1/D2), D0 0x437118
    static void* operator new(unsigned long size); // 0x43713C

    uint8 Load(unsigned long long file, int32 version,
               FxName32_t* names) override; // 0x559EEC
    uint8 LoadTextures(FxName32_t* names,
                       int32 version) override; // 0x559D58
    FxPrim_c* CreateInstance() override;        // 0x43715C
    int32 Update(float deltaTime) override;     // 0x437198
    void Render(RwCamera* camera, uint32 unknown, float alpha,
                uint8 heatHaze) override; // 0x437530
    uint8 FreePrtFromPrim(FxSystem_c* system) override; // 0x438CD8

    void RenderHeatHaze(RwCamera* camera, uint32 unknown,
                        float alpha); // 0x4383EC, non-virtual
    // Returns 1 when the particle died (life over or
    // underwater), 0 when it survives.
    uint8 UpdateParticle(float deltaTime,
                         FxEmitterPrt_c* particle); // 0x437274
    uint8 IsFxInfoPresent(int32 type);              // 0x4383A4
};
VALIDATE_SIZE(FxEmitterBP_c, 0x78);
VALIDATE_OFFSET(FxEmitterBP_c, m_lodStart_ui16, 0x70);
VALIDATE_OFFSET(FxEmitterBP_c, m_lodEnd_ui16, 0x72);
VALIDATE_OFFSET(FxEmitterBP_c, m_hasFlatFxInfo, 0x74);
VALIDATE_OFFSET(FxEmitterBP_c, m_hasHeatHazeFxInfo, 0x75);
#pragma GCC diagnostic pop
