#pragma once

#include "../Maths/Quaternion.h" // RwV3d
#include "FxList.h"              // ListItem_c (canonical owner)

// FxSystemBP_c — original decl Effects/fxSystem.h:192 (DWARF
// size 0x38), bodies Effects/fxSystem.cpp + Effects/fxLoad.cpp.
// All 12 ledger FxSystemBP_c symbols (ctor/dtor C1/C2/D1/D2
// aliases counted separately) are reimplemented in
// FxSystemBP.cpp from the arm64 disassembly of the locked
// target build (libGTASA.so SHA-256 12527bfd...af11, verified),
// 0x43EDC8..0x43EFE4 and 0x559940..0x559D58.
// Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI. DWARF bool8 is
// spelled uint8 here (same ABI/mangling).
//
// QUIRKS preserved (TERAMATI):
// - Ctor only runs the ListItem_c base ctor and nulls
//   m_boundingSphere; every other field is uninitialised.
//   Dtor only runs the base dtor: prim BPs, the prim pointer
//   array and the bounding sphere all leak. Unload() is empty.
// - operator new allocates from the GLOBAL g_fxMan memory pool
//   (+0x100) with align 4 and the size truncated to int32.
// - Update() and Load() always return 0. Load() ignores its
//   name argument and every ReadLine/sscanf result.
// - SetBoundingSphere() only acts when radius > 0 AND no
//   sphere exists yet; later calls never update it.
// - Load(): a prim whose header line is not
//   "FX_PRIM_EMITTER_DATA:" leaves its m_fxPrimBPPtrs slot
//   untouched (uninitialised pool memory), yet the
//   LoadTextures loop still dereferences every slot. The
//   per-prim texture-name array is a fixed 8 x 0x80 stack
//   buffer (INFERENSI from frame layout), so >8 prims
//   overflow it in the original; the bounding-sphere centre
//   is sscanf'd into the first name slot. For version < 104
//   m_boundingSphere is not reset by Load().
// - Loop bounds re-read the signed m_numFxPrimBPs byte on
//   every iteration (Update/Render/FreePrtFromSystem/Load).
//
// CONFLICTS / DEDUPE for the coordinator (do not include
// together): Fx/FxSystem.h and Fx/FxEmitter.h carry FxSystemBP_c
// stand-ins (fields only / m_length only), Fx/FxSystem.h also
// defines FxPrimBP_c/FxSphere_c, and Fx/FxManager.h includes
// FxSystem.h — none of those can be included with this header
// until the stand-ins are replaced by it. This header is the
// canonical owner of FxSystemBP_c; FxPrimBP_c/FxSphere_c below
// are the minimal layouts this class touches (full FxPrimBP_c
// layout in Fx/FxEmitter.h). Fx/Fx.h duplicates List_c/ListItem_c
// (FxList.h is canonical) and cannot be included either.

class FxPrim_c;
class FxSystem_c;
struct RwCamera;

// FxName32_t — Effects/fxSystem.h:75. DWARF only forward-
// declares it; the 0x20 stride in Load/LoadTextures is
// TERAMATI, the char[32] spelling INFERENSI.
struct FxName32_t {
    char m_name[32];
};
VALIDATE_SIZE(FxName32_t, 0x20);

// FxSphere_c — Effects/fxSphere.h (DWARF size 0x14). Its ctor
// is a bare ret in the original (0x43EC18); SetBoundingSphere
// allocates raw pool memory and writes the fields directly.
class FxSphere_c {
public:
    RwV3d m_center;            // 0x00
    float m_radius;            // 0x0C
    int32 m_lastPlaneRejected; // 0x10
};
VALIDATE_SIZE(FxSphere_c, 0x14);
VALIDATE_OFFSET(FxSphere_c, m_center, 0x0);
VALIDATE_OFFSET(FxSphere_c, m_radius, 0xC);
VALIDATE_OFFSET(FxSphere_c, m_lastPlaneRejected, 0x10);

// FxPrimBP_c (DWARF size 0x70, abstract). Vtable slot order
// TERAMATI from the call sites here and in FxEmitter.h:
// 0/1 ~D1/~D0, 2 Load, 3 LoadTextures, 4 CreateInstance,
// 5 Update, 6 Render, 7 FreePrtFromPrim. Only the layout and
// the slots this class calls are spelled out; ctor/dtor and
// the rest are external (fxPrim.cpp, not reversed).
class FxPrimBP_c {
public:
    int8 m_type;        // 0x08
    int8 m_srcBlendId;  // 0x09
    int8 m_dstBlendId;  // 0x0A
    uint8 m_alphaOn;    // 0x0B (bool8)
    uint8 m_pad0C[0x4];
    int16* m_matVals_i16;     // 0x10
    void* m_texturePtr;       // 0x18, RwTexture*
    void* m_texturePtr2;      // 0x20
    void* m_texturePtr3;      // 0x28
    void* m_texturePtr4;      // 0x30
    int32 m_txdIndex;         // 0x38
    uint8 m_pad3C[0x4];
    List_c m_particleList;    // 0x40
    uint8 m_fxInfoMan[0x18];  // 0x58, FxInfoManager_c

    FxPrimBP_c(); // external
    virtual ~FxPrimBP_c() = 0;
    virtual uint8 Load(unsigned long long file, int32 version,
                       FxName32_t* names) = 0;
    virtual uint8 LoadTextures(FxName32_t* names,
                               int32 version) = 0;
    virtual FxPrim_c* CreateInstance() = 0;
    virtual int32 Update(float deltaTime) = 0;
    virtual void Render(RwCamera* camera, uint32 unknown,
                        float alpha, uint8 heatHaze) = 0;
    virtual uint8 FreePrtFromPrim(FxSystem_c* system) = 0;
};
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_SIZE(FxPrimBP_c, 0x70);
VALIDATE_OFFSET(FxPrimBP_c, m_type, 0x8);
VALIDATE_OFFSET(FxPrimBP_c, m_matVals_i16, 0x10);
VALIDATE_OFFSET(FxPrimBP_c, m_particleList, 0x40);
VALIDATE_OFFSET(FxPrimBP_c, m_fxInfoMan, 0x58);
#pragma GCC diagnostic pop

class FxSystemBP_c : public ListItem_c {
public:
    uint32 m_hashName;            // 0x10
    float m_length;               // 0x14
    float m_loopIntervalMin;      // 0x18
    float m_loopIntervalMax;      // 0x1C
    uint16 m_cullDist_ui16;       // 0x20, fixed point /256
    int8 m_playMode;              // 0x22
    int8 m_numFxPrimBPs;          // 0x23
    uint8 m_pad24[0x4];
    FxPrimBP_c** m_fxPrimBPPtrs;  // 0x28
    FxSphere_c* m_boundingSphere; // 0x30

    FxSystemBP_c();  // 0x43EDC8 (C1/C2)
    ~FxSystemBP_c(); // 0x43EDEC (D1/D2), base dtor only
    static void* operator new(unsigned long size); // 0x43EDF0
    // Placement form (inline, no symbol): the pool operator
    // new above would otherwise hide it at call sites.
    static void* operator new(unsigned long, void* ptr) {
        return ptr;
    }

    void Unload(); // 0x43EE10, empty
    // Forwards deltaTime to every prim BP; always returns 0.
    uint8 Update(float deltaTime); // 0x43EE14
    // prim->Render(camera, 0, alpha, heatHaze) for every prim.
    void Render(RwCamera* camera, float alpha,
                uint8 heatHaze); // 0x43EE78
    // Returns 1 as soon as one prim reports freeing particles
    // from `system`, else 0.
    uint8 FreePrtFromSystem(FxSystem_c* system); // 0x43EEF4
    FxSphere_c* GetBoundingSphere();             // 0x43EF68
    // Allocates the sphere only if radius > 0 and none exists.
    void SetBoundingSphere(RwV3d* center, float radius); // 0x43EF70
    // name is ignored (TERAMATI); file is the open .fxp handle.
    // Always returns 0.
    uint8 Load(char* name, unsigned long long file,
               int32 version); // 0x559940
};
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_SIZE(FxSystemBP_c, 0x38);
VALIDATE_OFFSET(FxSystemBP_c, m_hashName, 0x10);
VALIDATE_OFFSET(FxSystemBP_c, m_length, 0x14);
VALIDATE_OFFSET(FxSystemBP_c, m_loopIntervalMin, 0x18);
VALIDATE_OFFSET(FxSystemBP_c, m_loopIntervalMax, 0x1C);
VALIDATE_OFFSET(FxSystemBP_c, m_cullDist_ui16, 0x20);
VALIDATE_OFFSET(FxSystemBP_c, m_playMode, 0x22);
VALIDATE_OFFSET(FxSystemBP_c, m_numFxPrimBPs, 0x23);
VALIDATE_OFFSET(FxSystemBP_c, m_fxPrimBPPtrs, 0x28);
VALIDATE_OFFSET(FxSystemBP_c, m_boundingSphere, 0x30);
#pragma GCC diagnostic pop
