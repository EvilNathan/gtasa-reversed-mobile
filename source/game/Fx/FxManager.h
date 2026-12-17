#pragma once

#include "FxSystem.h" // List_c, FxSystem_c, FxSystemBP_c,
                      // FxFrustumInfo_c, Particle_c, RwV3d,
                      // RwMatrixTag

// FxManager_c — original in Effects/fxManager.cpp + fxLoad.cpp
// (DWARF decl Effects/fxManager.h:79, size 0x118). All 27 ledger
// FxManager_c symbols (ctor/dtor C1/C2/D1/D2 aliases counted
// separately) are reimplemented in FxManager.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...), 0x43DBA4..0x43E928 and 0x559658..0x559940.
// Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI. DWARF bool8 is
// spelled uint8 here (same ABI/mangling).
//
// QUIRKS preserved (TERAMATI):
// - DestroyFxSystem returns freed particles to the GLOBAL
//   g_fxMan.m_emitterParticleList, not to `this`'s list.
// - CreateFxSystem(BP, RwV3d*, ...) and ShouldCreate borrow
//   their temp matrix from the GLOBAL g_fxMan pool (advancing
//   g_fxMan.m_currTempMatrix), while FxRwMatrixCreate/Destroy
//   use `this`. ShouldCreate reads the frustum from `this`.
// - Exit/UnloadFxProject leak the emitter particle array and
//   the BP objects (only list links are dropped).
// - LoadFxProject does not pop the TXD / remove the slot when
//   OpenFile fails; it returns the null file handle as 0.
// - LoadFxSystemBP ignores its name argument; the original
//   passes a garbage register as FxSystemBP_c::Load's first
//   argument (INFERENSI: callee ignores it). Here the name is
//   passed through instead.
// - GetParticle(nonzero) returns nullptr; only 0 pops the pool.
// - FreeUpParticle divides rand() by the system count with no
//   zero check and retries until a system frees a particle.
// - CreateFxSystem calls g_fx.GetFxQuality() up to three times
//   to pick the rate multiplier (0.5 / 0.75 / 1.0).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Fx/Fx.h forward-declares FxManager_c and declares
//   `extern FxManager_c g_fxMan` (compatible), but Fx.h and
//   FxSystem.h both define List_c/ListItem_c, so Fx.h and this
//   header cannot be included together until that is deduped.
// - Minimal local FxManager_c declarations exist in
//   Fx/FxSystem.cpp, Vehicles/Automobile.h, Vehicles/Vehicle.cpp
//   and Vehicles/Bike.h; replace with this header.
// - FxEmitterPrt_c / FxMemoryPool_c are defined here (their own
//   classes are not reversed yet); only the members/methods
//   FxManager_c touches are declared.

// FxEmitterPrt_c — Effects/fxEmitter.h:40, size 0x48 (DWARF).
// Only the pool linkage and m_fxSysPtr are touched here; the
// rest of the layout is recorded for size/offset validation.
// The original array allocation calls only the ListItem_c base
// ctor per element, so the default ctor is defaulted inline.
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
    uint8 m_pad3E[0xA];     // 0x3E, rest BELUM TERBUKTI

    FxEmitterPrt_c() = default;
};
VALIDATE_SIZE(FxEmitterPrt_c, 0x48);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(FxEmitterPrt_c, m_pos, 0x18);
VALIDATE_OFFSET(FxEmitterPrt_c, m_fxSysPtr, 0x30);
#pragma GCC diagnostic pop

// FxMemoryPool_c — Effects/fxMem.h:39, size 0x10 (DWARF).
// Methods external (fxMem.cpp, not reversed).
class FxMemoryPool_c {
public:
    uint8* m_pMem;    // 0x00
    uint32 m_size;    // 0x08
    uint32 m_currByte; // 0x0C

    FxMemoryPool_c();  // 0x43E928
    ~FxMemoryPool_c(); // 0x43E92C
    uint8 Init();      // 0x43E930
    void Exit();       // 0x43E974
    uint8* GetMem(int32 size, int32 align); // external
    void Optimise();   // 0x43E9C4
    void Reset();      // 0x43E984
};
VALIDATE_SIZE(FxMemoryPool_c, 0x10);
VALIDATE_OFFSET(FxMemoryPool_c, m_size, 0x8);
VALIDATE_OFFSET(FxMemoryPool_c, m_currByte, 0xC);

class FxManager_c {
public:
    List_c m_fxSystemBPList;        // 0x00
    List_c m_fxSystemList;          // 0x18
    FxEmitterPrt_c* m_emitterParticles; // 0x30
    List_c m_emitterParticleList;   // 0x38
    int32 m_txdIndex;               // 0x50
    uint8 m_pad54[0x4];
    RwV3d* m_windDir;               // 0x58
    float* m_windStrength;          // 0x60
    // Anonymous union: no default init, matching the original
    // ctor leaving the frustum sphere centre untouched (r6
    // fx_w5_ctor_20/21 diff @104; RwV3d NSDMI zeroed it in rev).
    union { FxFrustumInfo_c m_frustumInfo; }; // 0x68
    int32 m_currTempMatrix;         // 0xBC
    RwMatrixTag* m_pFxMatrices[8];  // 0xC0
    FxMemoryPool_c m_fxMemPool;     // 0x100
    uint8 m_foundHeatHazeInfo;      // 0x110 (bool8)
    uint8 m_pad111[0x7];

    // Ctor only constructs the three lists, frustum info and
    // mem pool and nulls m_emitterParticles; every other member
    // is left uninitialised (TERAMATI, 0x43DBA4).
    FxManager_c();
    ~FxManager_c();

    uint8 Init(); // 0x43DC20, always returns 1
    void Exit();  // 0x43DD00
    void Update(RwCamera* camera, float deltaTime); // 0x43DF04
    void Render(RwCamera* camera, uint8 renderStage); // 0x43E16C
    uint8 LoadFxProject(char* name); // 0x559658
    void UnloadFxProject();          // 0x43E228
    // The uint8 flag forces creation (skips the frustum test in
    // ShouldCreate); name INFERENSI.
    FxSystem_c* CreateFxSystem(char* name, RwMatrixTag* offsetMat,
                               RwMatrixTag* parentMat,
                               uint8 forceCreate); // 0x43E2F4
    FxSystem_c* CreateFxSystem(char* name, RwV3d* pos,
                               RwMatrixTag* parentMat,
                               uint8 forceCreate); // 0x43E520
    FxSystem_c* CreateFxSystem(FxSystemBP_c* bp,
                               RwMatrixTag* offsetMat,
                               RwMatrixTag* parentMat,
                               uint8 forceCreate); // 0x43E3A8
    FxSystem_c* CreateFxSystem(FxSystemBP_c* bp, RwV3d* pos,
                               RwMatrixTag* parentMat,
                               uint8 forceCreate); // 0x43E5D4
    void DestroyFxSystem(FxSystem_c* system); // 0x43E090
    void DestroyAllFxSystems();               // 0x43DD98
    FxSystemBP_c* FindFxSystemBP(char* name); // 0x43E490
    void SetWindData(RwV3d* windDir, float* windStrength); // 0x43E8C0
    FxFrustumInfo_c* GetFrustumInfo(); // 0x43DDD0
    RwMatrixTag* FxRwMatrixCreate();   // 0x43E844, pool pop
    void FxRwMatrixDestroy(RwMatrixTag* matrix); // 0x43E860, pool push
    uint8 ShouldCreate(FxSystemBP_c* bp, RwMatrixTag* offsetMat,
                       RwMatrixTag* parentMat,
                       uint8 forceCreate); // 0x43E75C
    // name is ignored (TERAMATI); file is the open .fxp handle.
    FxSystemBP_c* LoadFxSystemBP(char* name,
                                 unsigned long long file); // 0x559890
    Particle_c* GetParticle(int8 unknown); // 0x43E898
    void ReturnParticle(FxEmitterPrt_c* particle); // 0x43E890
    void CalcFrustumInfo(RwCamera* camera);        // 0x43DDD8
    void FreeUpParticle();                         // 0x43E8C8
};
VALIDATE_SIZE(FxManager_c, 0x118);
VALIDATE_OFFSET(FxManager_c, m_fxSystemList, 0x18);
VALIDATE_OFFSET(FxManager_c, m_emitterParticles, 0x30);
VALIDATE_OFFSET(FxManager_c, m_emitterParticleList, 0x38);
VALIDATE_OFFSET(FxManager_c, m_txdIndex, 0x50);
VALIDATE_OFFSET(FxManager_c, m_windDir, 0x58);
VALIDATE_OFFSET(FxManager_c, m_frustumInfo, 0x68);
VALIDATE_OFFSET(FxManager_c, m_currTempMatrix, 0xBC);
VALIDATE_OFFSET(FxManager_c, m_pFxMatrices, 0xC0);
VALIDATE_OFFSET(FxManager_c, m_fxMemPool, 0x100);
VALIDATE_OFFSET(FxManager_c, m_foundHeatHazeInfo, 0x110);

extern FxManager_c g_fxMan; // 0xA06380, defined in FxManager.cpp
