#pragma once

#include "../../core/Types.h"
#include "../Maths/Quaternion.h" // RwV3d, RwMatrixTag
#include "FxList.h"              // List_c, ListItem_c (canonical)

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"

// FxEmitter_c — original in Effects/fxEmitter.cpp (DWARF decl
// Effects/fxEmitter.h:173, size 0x20). All 8 ledger FxEmitter_c
// symbols are reimplemented in FxEmitter_c.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...af11, verified), 0x438D34..0x439B10. Status:
// reversed, NOT yet verified on device. Claims are TERAMATI
// (DWARF/disassembly of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI. DWARF bool8 is spelled uint8
// here (same ABI/mangling: ...h, not ...b).
//
// Layout (TERAMATI): FxEmitter_c adds one member,
// m_particleCount (float, 0x1C), reusing the tail padding of
// FxPrim_c (m_enabled bool8 at 0x18, size 0x20). That only
// reproduces if FxPrim_c has NO explicit pad array after
// m_enabled, so the FxPrim_c copy below omits it (verified:
// derived size 0x20, member at 0x1C; with pad[7] it would be
// 0x28/0x20). Ctor/dtor are implicit in the original (DWARF
// artificial, ctor inlined into FxEmitterBP_c::CreateInstance
// which placement-news a bare FxPrim_c and swaps the vtable);
// only the weak D0 exists in the binary, the vtable D1 slot
// points straight at FxPrim_c::~FxPrim_c (0x43EBF4, TERAMATI
// from vtable relocations). The implicit dtor here emits
// only the weak D0 under NDK clang arm64 (nm TERAMATI,
// matching the original); host g++ additionally emits weak
// D1/D2. Ledger 8/8 present either way.
//
// QUIRKS preserved (TERAMATI):
// - Init does not touch m_enabled; Reset only zeroes
//   m_particleCount.
// - Update gates on m_enabled and the system's
//   m_stopParticleCreation bit, then tail-calls
//   CreateParticles(currTime, deltaTime).
// - CreateParticles accumulates m_particleCount BEFORE the
//   wind/rain/count<1 early-outs, so a rejected frame keeps
//   the accumulated count for the next frame; only the
//   success path subtracts the integer part. The rain-max
//   check runs after the count<1 check. Rate is
//   m_rateMult_ui16/1000 scaled by MobileSettings quality
//   (settings[0].value: 0 -> x0.5, 1 -> x0.75, else x1) and
//   by the LOD falloff between the BP lodStart/lodEnd (/64)
//   against m_distToCam, times EmissionInfo_t::count (which
//   already carries deltaTime, INFERENSI). Particles are
//   created with a=1.2f, b=i*deltaTime/m_particleCount
//   (m_particleCount re-read every iteration), local flag =
//   m_createLocal bit, and a default FxPrtMult_c.
// - Both AddParticle overloads ignore m_enabled, wind and
//   rain, call ProcessEmissionInfo(0, 0, length, useConstTime)
//   and pass (a, c) to CreateParticle; b only overwrites
//   m_zRot with (uint8)(int)(b*0.5f) when b >= 0 and a
//   particle was created. The matrix overload first writes an
//   identity matrix and then overwrites it with the argument
//   (dead writes, kept), and calls TestMatrix twice; the
//   RwV3d overload calls it never.
// - CreateParticle: pool exhaustion retries once after
//   FreeUpParticle only when m_mustCreatePrts is set. Life is
//   mult.m_life * (life.x + life.y*randSigned), speed is
//   speed.x + speed.y*randSigned (randSigned in [-1,1) from
//   rand()%10000). m_zRot starts 0xFF. When m_localToSystem
//   is set, bp->GetRWMatrix overwrites the caller's matrix
//   before the position transform. Box emission when
//   fabs(radius) < 0.001f, else sphere: radius < 0 gives a
//   normalised shell direction (no extra rand), radius >= 0
//   scales by an extra rand01. The second emission angle is
//   deg2rad*(angle.x + rand01*(angle.x - angle.y)) as
//   written in the binary (not a min/max lerp). dir.x > 10
//   uses the particle position instead of dir as the
//   direction base. System m_velAdd is added last, then
//   bp->UpdateParticle(a, prt) runs (result ignored) BEFORE
//   the particle is added to bp->m_particleList.
//
// CONFLICTS / DEDUPE for the coordinator (do not include
// together): Fx/FxEmitter.h (FxEmitterBP_c) and Fx/FxSystem.h
// both define FxPrim_c WITH m_pad19[7], plus their own
// FxPrimBP_c/FxSystem_c/FxSystemBP_c/FxEmitterPrt_c/
// FxPrtMult_c/Particle_c/List_c copies; Fx/FxManager.h pulls
// in FxSystem.h. This header carries layout-true minimal
// stand-ins for the types it touches (FxPrim_c without the
// pad is the load-bearing difference) and reuses only
// Fx/FxList.h (canonical) and Maths/Quaternion.h. At
// integration, drop m_pad19 from the winning FxPrim_c and
// delete these stand-ins. FxManager_c below is methods-only;
// Fx/FxManager.h owns its layout.

struct RwV2d {
    float x, y;
};
VALIDATE_SIZE(RwV2d, 0x8);

// EmissionInfo_t — Effects/fxInfo.h:85, size 0x68 (DWARF).
struct EmissionInfo_t {
    float count;     // 0x00
    float radius;    // 0x04
    RwV3d sizeMin;   // 0x08
    RwV3d sizeMax;   // 0x14
    RwV2d speed;     // 0x20
    RwV3d dir;       // 0x28
    RwV2d angle;     // 0x34
    RwV2d life;      // 0x3C
    RwV3d pos;       // 0x44
    float rot[2];    // 0x50
    float weather[4]; // 0x58, wind min/max, rain min/max
                      // (order INFERENSI from the checks)
};
VALIDATE_SIZE(EmissionInfo_t, 0x68);
VALIDATE_OFFSET(EmissionInfo_t, radius, 0x4);
VALIDATE_OFFSET(EmissionInfo_t, sizeMin, 0x8);
VALIDATE_OFFSET(EmissionInfo_t, sizeMax, 0x14);
VALIDATE_OFFSET(EmissionInfo_t, speed, 0x20);
VALIDATE_OFFSET(EmissionInfo_t, dir, 0x28);
VALIDATE_OFFSET(EmissionInfo_t, angle, 0x34);
VALIDATE_OFFSET(EmissionInfo_t, life, 0x3C);
VALIDATE_OFFSET(EmissionInfo_t, pos, 0x44);
VALIDATE_OFFSET(EmissionInfo_t, rot, 0x50);
VALIDATE_OFFSET(EmissionInfo_t, weather, 0x58);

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
VALIDATE_OFFSET(FxPrtMult_c, m_life, 0x18);

// FxInfoManager_c — Effects/fxInfo.h:233, size 0x18 (DWARF).
// Only ProcessEmissionInfo is called here; external
// (fxInfo.cpp, not reversed). Ctor/dtor defaulted as in
// Fx/FxEmitter.h (no ctor symbol in the original).
class FxInfoManager_c {
public:
    int32 m_numFxInfos;      // 0x00
    uint8 m_pad04[0x4];
    void** m_fxInfoPtrs;     // 0x08, FxInfo_c**
    int8 m_movementOffset;   // 0x10
    int8 m_renderOffset;     // 0x11
    uint8 m_pad12[0x6];

    FxInfoManager_c() = default;
    ~FxInfoManager_c() = default;

    void ProcessEmissionInfo(float a, float b, float c,
                             uint8 d, EmissionInfo_t* info);
};
VALIDATE_SIZE(FxInfoManager_c, 0x18);
VALIDATE_OFFSET(FxInfoManager_c, m_fxInfoPtrs, 0x8);

// Particle_c (DWARF size 0x10: ListItem_c only).
class Particle_c : public ListItem_c {};
VALIDATE_SIZE(Particle_c, 0x10);

// FxEmitterPrt_c — Effects/fxEmitter.h:40, size 0x48 (DWARF).
// No ctor symbol exists; defaulted.
class FxEmitterPrt_c : public Particle_c {
public:
    float m_life;           // 0x10
    float m_currLife;       // 0x14
    RwV3d m_pos;            // 0x18
    RwV3d m_vel;            // 0x24
    class FxSystem_c* m_fxSysPtr; // 0x30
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
};
VALIDATE_SIZE(FxEmitterPrt_c, 0x48);
VALIDATE_OFFSET(FxEmitterPrt_c, m_life, 0x10);
VALIDATE_OFFSET(FxEmitterPrt_c, m_pos, 0x18);
VALIDATE_OFFSET(FxEmitterPrt_c, m_vel, 0x24);
VALIDATE_OFFSET(FxEmitterPrt_c, m_fxSysPtr, 0x30);
VALIDATE_OFFSET(FxEmitterPrt_c, m_multR, 0x38);
VALIDATE_OFFSET(FxEmitterPrt_c, m_randR, 0x3E);
VALIDATE_OFFSET(FxEmitterPrt_c, m_currRot, 0x44);

// FxSystemBP_c minimal stand-in (DWARF size 0x38); only
// m_length is read here. Fx/FxSystem.h owns the full layout.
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
// fields touched here, offsets/names from Fx/FxSystem.h
// (reversed). Bitfield byte 0x7A bit order TERAMATI there.
class FxSystem_c : public ListItem_c {
public:
    FxSystemBP_c* m_bpPtr;    // 0x10
    RwMatrixTag* m_parentMat; // 0x18
    uint8 m_pad20[0x8];       // 0x20 m_pEntity
    RwMatrixTag m_offsetMat;  // 0x28
    int8 m_playStatus;        // 0x68
    int8 m_killStatus;        // 0x69
    uint8 m_useConstTime;     // 0x6A (bool8)
    uint8 m_pad6B;
    float m_currTime;         // 0x6C
    float m_distToCam;        // 0x70
    uint16 m_constTime_ui16;  // 0x74, fixed point /256
    uint16 m_rateMult_ui16;   // 0x76, fixed point /1000
    uint16 m_timeMult_ui16;   // 0x78, fixed point /1000
    uint8 m_allocatedParentMat : 1;   // 0x7A bit 0
    uint8 m_createLocal : 1;          // bit 1
    uint8 m_useZTest : 1;             // bit 2
    uint8 m_stopParticleCreation : 1; // bit 3
    uint8 m_prevCulled : 1;           // bit 4
    uint8 m_mustCreatePrts : 1;       // bit 5
    uint8 m_pad7B;
    float m_loopInterval; // 0x7C
    RwV3d m_velAdd;       // 0x80
    uint8 m_pad8C[0xBC];

    FxSystem_c();  // external (reversed, Fx/FxSystem.cpp)
    ~FxSystem_c(); // external (reversed)
};
VALIDATE_SIZE(FxSystem_c, 0x148);
VALIDATE_OFFSET(FxSystem_c, m_bpPtr, 0x10);
VALIDATE_OFFSET(FxSystem_c, m_parentMat, 0x18);
VALIDATE_OFFSET(FxSystem_c, m_offsetMat, 0x28);
VALIDATE_OFFSET(FxSystem_c, m_useConstTime, 0x6A);
VALIDATE_OFFSET(FxSystem_c, m_distToCam, 0x70);
VALIDATE_OFFSET(FxSystem_c, m_rateMult_ui16, 0x76);
VALIDATE_OFFSET(FxSystem_c, m_velAdd, 0x80);

// FxPrimBP_c minimal stand-in (DWARF size 0x70); only
// m_particleList/m_fxInfoMan/GetRWMatrix are touched here.
// Methods external (fxPrim.cpp, not reversed). The full
// vtable (Load/LoadTextures/CreateInstance/Update/Render/
// FreePrtFromPrim) is owned by Fx/FxEmitter.h; this stand-in
// is never constructed, only pointed at.
class FxPrimBP_c {
public:
    uint8 m_pad08[0x38];        // 0x08..0x3F
    List_c m_particleList;      // 0x40
    FxInfoManager_c m_fxInfoMan; // 0x58

    FxPrimBP_c();          // 0x43E9C8, external
    virtual ~FxPrimBP_c(); // D1/D2 0x43EA08, external
    RwMatrixTag* GetRWMatrix(RwMatrixTag* matrix); // 0x43EA74
};
VALIDATE_SIZE(FxPrimBP_c, 0x70);
VALIDATE_OFFSET(FxPrimBP_c, m_particleList, 0x40);
VALIDATE_OFFSET(FxPrimBP_c, m_fxInfoMan, 0x58);

// FxEmitterBP_c minimal stand-in (DWARF size 0x78); only the
// LOD fields and UpdateParticle are touched here (reversed,
// Fx/FxEmitter.cpp). Never constructed here.
class FxEmitterBP_c : public FxPrimBP_c {
public:
    uint16 m_lodStart_ui16;    // 0x70, fixed point /64
    uint16 m_lodEnd_ui16;      // 0x72, fixed point /64
    uint8 m_hasFlatFxInfo;     // 0x74 (bool8)
    uint8 m_hasHeatHazeFxInfo; // 0x75 (bool8)
    uint8 m_pad76[0x2];

    uint8 UpdateParticle(float deltaTime,
                         FxEmitterPrt_c* particle); // 0x437274
};
VALIDATE_SIZE(FxEmitterBP_c, 0x78);
VALIDATE_OFFSET(FxEmitterBP_c, m_lodStart_ui16, 0x70);
VALIDATE_OFFSET(FxEmitterBP_c, m_lodEnd_ui16, 0x72);

// FxPrim_c — Effects/fxPrim.h, size 0x20 (DWARF). Vtable
// slots TERAMATI: 0/1 ~D1/~D0, 2 Init, 3 Update, 4 Reset,
// 5/6 AddParticle. NO pad array after m_enabled: the derived
// FxEmitter_c::m_particleCount reuses the tail padding at
// 0x1C (see header note). Methods external (fxPrim.cpp, not
// reversed); declared non-pure so the implicit FxEmitter_c
// ctor/dtor match the original.
class FxPrim_c {
public:
    FxPrimBP_c* m_bpPtr;    // 0x08
    FxSystem_c* m_fxSysPtr; // 0x10
    uint8 m_enabled;        // 0x18 (bool8)
    // 0x19..0x1F tail padding, reused by FxEmitter_c

    FxPrim_c();           // C2 0x43EBD4, external
    virtual ~FxPrim_c();  // D1/D2 0x43EBF4, external
    virtual uint8 Init(FxPrimBP_c* bp, FxSystem_c* system);
    virtual void Update(float currTime, float deltaTime);
    virtual void Reset();
    virtual void AddParticle(RwV3d* pos, RwV3d* vel, float a,
                             FxPrtMult_c* mult, float b,
                             float c, uint8 d);
    virtual void AddParticle(RwMatrixTag* matrix, RwV3d* vel,
                             float a, FxPrtMult_c* mult,
                             float b, float c, uint8 d);
};
VALIDATE_SIZE(FxPrim_c, 0x20);
VALIDATE_OFFSET(FxPrim_c, m_bpPtr, 0x8);
VALIDATE_OFFSET(FxPrim_c, m_fxSysPtr, 0x10);
VALIDATE_OFFSET(FxPrim_c, m_enabled, 0x18);

// FxManager_c methods-only stand-in (reversed,
// Fx/FxManager.cpp owns the layout). g_fxMan is the global
// at 0xA06380.
class FxManager_c {
public:
    RwMatrixTag* FxRwMatrixCreate();           // 0x43E844
    void FxRwMatrixDestroy(RwMatrixTag* matrix); // 0x43E860
    Particle_c* GetParticle(int8 unknown);     // 0x43E898
    void FreeUpParticle();                     // 0x43E8C8
};
extern FxManager_c g_fxMan;

class FxEmitter_c : public FxPrim_c {
public:
    float m_particleCount; // 0x1C, in FxPrim_c tail padding

    // Implicit ctor/dtor, as in the original (see header
    // note). D0 0x439AEC is FxPrim_c::~FxPrim_c + operator
    // delete.

    uint8 Init(FxPrimBP_c* bp, FxSystem_c* system) override;
    // 0x438D34
    void Update(float currTime, float deltaTime) override;
    // 0x438D48
    void Reset() override; // 0x439010
    void AddParticle(RwV3d* pos, RwV3d* vel, float a,
                     FxPrtMult_c* mult, float b, float c,
                     uint8 d) override; // 0x439018
    void AddParticle(RwMatrixTag* matrix, RwV3d* vel, float a,
                     FxPrtMult_c* mult, float b, float c,
                     uint8 d) override; // 0x4398DC

    void CreateParticles(float currTime, float deltaTime);
    // 0x438D64
    FxEmitterPrt_c* CreateParticle(EmissionInfo_t* info,
                                   RwMatrixTag* matrix,
                                   RwV3d* vel, float a,
                                   FxPrtMult_c* mult, float b,
                                   uint8 localToSystem);
    // 0x439210
};
VALIDATE_SIZE(FxEmitter_c, 0x20);
VALIDATE_OFFSET(FxEmitter_c, m_particleCount, 0x1C);
#pragma GCC diagnostic pop
