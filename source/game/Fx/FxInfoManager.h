#pragma once

#include "../../core/Types.h"
#include "../Maths/Quaternion.h" // RwV3d, RwMatrixTag
#include "FxInterpInfo255.h"
#include "FxInterpInfo32.h"
#include "FxInterpInfoFloat.h" // FxInterpInfo_c base + Float
#include "FxInterpInfoU255.h"
#include "FxList.h" // List_c canonical owner (reused, not redefined)

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"

// FxInfoManager_c — original in Effects/fxInfo.cpp + fxLoad.cpp
// (DWARF decl Effects/fxInfo.h:233, size 0x18). All 7 ledger
// FxInfoManager_c rows (dtor D1/D2 aliases counted separately)
// are reimplemented in FxInfoManager.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...af11, verified), 0x439BA8..0x43A804 and
// 0x55A3C8..0x55AD7C. Status: reversed, NOT verified on device.
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI. DWARF bool8 is
// spelled uint8 here (same ABI/mangling: ...h, not ...b);
// u_native is spelled unsigned long long (mangling `y`).
//
// Layout (TERAMATI, DWARF): no vtable, size 0x18.
// m_numFxInfos 0x00 (int32), m_fxInfoPtrs 0x08 (FxInfo_c**),
// m_movementOffset 0x10 (int8), m_renderOffset 0x11 (int8).
// No ctor symbol exists in the original; members are left
// uninitialised until Load (INFERENSI: embedded in FxPrimBP_c).
// The dtor (0x439BA8) is a bare `ret`: the pointer array and
// the FxInfo objects (pool memory) are not freed.
//
// QUIRKS preserved (TERAMATI):
// - AddFxInfo is a pure factory: it never touches `this`, does
//   not append to m_fxInfoPtrs and returns nullptr for an
//   unknown type. Each known type pool-allocates 0x30 bytes
//   from g_fxMan's FxMemoryPool_c (+0x100) at align 4 and
//   constructs the subclass there (the subclass ctor, inlined
//   in the original, sets m_type, m_interpInfo.m_numAttribs
//   and, unless numAttribs is 0, allocates m_interpInfo.m_keys
//   as numAttribs pointers from the same pool; m_timeModeParticle
//   is left uninitialised by the ctor).
// - Load returns void (no DWARF return type; w0 is never set),
//   ignores every ReadLine/sscanf result and uses unbounded
//   "%s". It reads two lines, sscanf "%s %d" into a name buffer
//   and m_numFxInfos, sets both offsets to -1 and allocates
//   m_numFxInfos pointers (size wraps in int32) BEFORE checking
//   the count. Per entry it reads a name line; the first ten
//   emission names take no extra line, every later known name
//   reads a "%s %d" time-mode line only when version >= 1
//   (default 1). An unknown name creates nothing: the slot
//   keeps whatever the pool held and is then dereferenced to
//   store m_timeModeParticle and read m_type. After each entry,
//   m_movementOffset/m_renderOffset latch the first index whose
//   type has bit 0x2000 / bits 0xC000 (bit 0x1000 latches
//   neither, and wins over the others). At the end a still -1
//   render offset becomes m_numFxInfos and a still -1 movement
//   offset becomes the render offset (both truncated to int8).
// - ProcessEmissionInfo defaults: count = b * 10, radius /
//   sizeMin / sizeMax / speed / dir.x / dir.y / angle / life.y /
//   pos / rot zero, dir.z = 1, life.x = 1, weather = {0,2,0,2}.
//   It then calls GetValue(a, 0, b, c, flag, info) on entries
//   [0, m_movementOffset) whose type has bit 0x1000.
// - ProcessMovementInfo defaults only rot[4] = 0 and
//   hasFloatInfo/hasUnderwaterInfo = 0; pos/vel are left as the
//   caller had them. Entries [m_movementOffset, m_renderOffset)
//   with type bit 0x2000 get GetValue(a, b, c, d, flag, info).
// - ProcessRenderInfo defaults: colour = 0xFFFFFFFF, colId = 0,
//   size = {0.1, 0.1}, sizeBias = {0, 0}, spriteRect =
//   {0.5, -0.5, 0.5, -0.5}, trailId = 0, hasAnimTextures = 0,
//   hasHeatHaze = isSelfLit = 0, isFlat = hasDir = useVel = 0,
//   smokeType = -1. colour2, currTexId, trailTime, flatMat,
//   dirVec and the smoke floats are left untouched. Entries
//   [m_renderOffset, m_numFxInfos) with m_type >= 0x4000
//   (unsigned compare, not a bit test) get GetValue(a..d).
// - All three Process loops re-read their bound member after
//   every GetValue call, so a callee mutating the offsets or
//   m_numFxInfos changes the iteration (TERAMATI).
//
// CONFLICTS / DEDUPE for the coordinator (do not include
// together): Fx/FxEmitter.h and Fx/FxEmitter_c.h each define
// their own FxInfoManager_c (and FxEmitter.h its FxInfo_c /
// MovementInfo_t / RenderInfo_t, FxEmitter_c.h its
// EmissionInfo_t / RwV2d); FxEmitter.h also declares
// FxInfoManager_c::Load and FxInfo_c::Load as returning uint8,
// which the disassembly/DWARF contradict (void). This header
// is the canonical owner of FxInfo_c, the three *Info_t structs
// and FxInfoManager_c; delete those copies at integration.
// Fx/FxSystem.h and Fx/FxSystemBP.h carry m_fxInfoMan as
// uint8[0x18] stand-ins. The 32 FxInfo*_c subclasses below are
// separate ledger classes, declared here only with their
// DWARF layout (base 0x10 + m_interpInfo 0x10, size 0x30);
// their ctor/Load/GetValue bodies are external (not reversed
// in this TU). Access specifiers are BELUM TERBUKTI (DWARF
// marks the FxInfo_c virtuals protected, yet the manager
// calls them through FxInfo_c*); public here, ABI identical.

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

// EmissionInfo_t — Effects/fxInfo.h:85, size 0x68 (DWARF).
struct EmissionInfo_t {
    float count;      // 0x00
    float radius;     // 0x04
    RwV3d sizeMin;    // 0x08
    RwV3d sizeMax;    // 0x14
    RwV2d speed;      // 0x20
    RwV3d dir;        // 0x28
    RwV2d angle;      // 0x34
    RwV2d life;       // 0x3C
    RwV3d pos;        // 0x44
    float rot[2];     // 0x50
    float weather[4]; // 0x58 (wind/rain min/max order INFERENSI)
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

// MovementInfo_t — Effects/fxInfo.h:111, size 0x2C (DWARF).
struct MovementInfo_t {
    RwV3d pos;               // 0x00
    RwV3d vel;               // 0x0C
    float rot[4];            // 0x18
    uint8 hasFloatInfo;      // 0x28 (bool8)
    uint8 hasUnderwaterInfo; // 0x29 (bool8)
    uint8 m_pad2A[0x2];
};
VALIDATE_SIZE(MovementInfo_t, 0x2C);
VALIDATE_OFFSET(MovementInfo_t, vel, 0xC);
VALIDATE_OFFSET(MovementInfo_t, rot, 0x18);
VALIDATE_OFFSET(MovementInfo_t, hasFloatInfo, 0x28);

// RenderInfo_t — Effects/fxInfo.h:127, size 0xA4 (DWARF).
struct RenderInfo_t {
    RwRGBA colour;         // 0x00
    RwRGBA colour2;        // 0x04
    int32 colId;           // 0x08
    RwV2d size;            // 0x0C
    RwV2d sizeBias;        // 0x14
    RwV4d spriteRect;      // 0x1C
    int32 trailId;         // 0x2C
    float trailTime;       // 0x30
    uint8 hasAnimTextures; // 0x34 (bool8)
    int8 currTexId;        // 0x35
    uint8 hasHeatHaze;     // 0x36 (bool8)
    uint8 isSelfLit;       // 0x37 (bool8)
    RwMatrixTag flatMat;   // 0x38
    uint8 isFlat;          // 0x78 (bool8)
    uint8 hasDir;          // 0x79 (bool8)
    uint8 useVel;          // 0x7A (bool8)
    int8 smokeType;        // 0x7B
    RwV3d dirVec;          // 0x7C
    float smokeRed;        // 0x88
    float smokeGreen;      // 0x8C
    float smokeBlue;       // 0x90
    float smokeAlpha;      // 0x94
    float smokeBright;     // 0x98
    float smokeSize;       // 0x9C
    float smokeTime;       // 0xA0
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

// FxInfo_c — Effects/fxInfo.h:188, size 0x10 (DWARF).
// Abstract: pure virtual dtor (vtable slot 0/1), Load (slot 2)
// and GetValue (slot 3), all TERAMATI from DWARF
// vtable_elem_location. No ctor symbol; m_type and
// m_timeModeParticle are set by the subclass ctor / Load.
class FxInfo_c {
public:
    uint16 m_type;            // 0x08
    uint8 m_timeModeParticle; // 0x0A (bool8)
    uint8 m_pad0B[0x5];

    virtual ~FxInfo_c() = 0;
    virtual void Load(unsigned long long file, int32 version) = 0;
    virtual void GetValue(float a, float b, float c, float d,
                          uint8 flag, void* out) = 0;
};
VALIDATE_SIZE(FxInfo_c, 0x10);
VALIDATE_OFFSET(FxInfo_c, m_type, 0x8);
VALIDATE_OFFSET(FxInfo_c, m_timeModeParticle, 0xA);

// The 32 concrete FxInfo subclasses AddFxInfo can create.
// Type value, interp class and m_numAttribs are TERAMATI from
// the inlined ctor bodies in AddFxInfo (0x439BAC..0x43A590);
// ctor/Load/GetValue/dtor bodies are external.
#define FX_INFO_CLASS(name, interp)                                    \
    class name : public FxInfo_c {                                     \
    public:                                                            \
        interp m_interpInfo; /* 0x10 */                                \
        name();                                                        \
        ~name() override;                                              \
        void Load(unsigned long long file, int32 version) override;    \
        void GetValue(float a, float b, float c, float d, uint8 flag,  \
                      void* out) override;                             \
    };                                                                 \
    VALIDATE_SIZE(name, 0x30);                                         \
    VALIDATE_OFFSET(name, m_interpInfo, 0x10)

FX_INFO_CLASS(FxInfoEmRate_c, FxInterpInfoFloat_c);       // 0x1001, attribs 1
FX_INFO_CLASS(FxInfoEmSize_c, FxInterpInfo32_c);          // 0x1004, attribs 7
FX_INFO_CLASS(FxInfoEmSpeed_c, FxInterpInfo32_c);         // 0x1008, attribs 2
FX_INFO_CLASS(FxInfoEmDir_c, FxInterpInfo32_c);           // 0x1010, attribs 3
FX_INFO_CLASS(FxInfoEmAngle_c, FxInterpInfoFloat_c);      // 0x1020, attribs 2
FX_INFO_CLASS(FxInfoEmLife_c, FxInterpInfoU255_c);        // 0x1040, attribs 2
FX_INFO_CLASS(FxInfoEmPos_c, FxInterpInfoFloat_c);        // 0x1080, attribs 3
FX_INFO_CLASS(FxInfoEmWeather_c, FxInterpInfoFloat_c);    // 0x1100, attribs 4
FX_INFO_CLASS(FxInfoEmRotation_c, FxInterpInfoFloat_c);   // 0x1200, attribs 2
FX_INFO_CLASS(FxInfoNoise_c, FxInterpInfo32_c);           // 0x2001, attribs 1
FX_INFO_CLASS(FxInfoForce_c, FxInterpInfo32_c);           // 0x2002, attribs 3
FX_INFO_CLASS(FxInfoFriction_c, FxInterpInfo32_c);        // 0x2004, attribs 1
FX_INFO_CLASS(FxInfoAttractPt_c, FxInterpInfo32_c);       // 0x2008, attribs 4
FX_INFO_CLASS(FxInfoAttractLine_c, FxInterpInfo32_c);     // 0x2010, attribs 7
FX_INFO_CLASS(FxInfoGroundCollide_c, FxInterpInfo32_c);   // 0x2020, attribs 3
FX_INFO_CLASS(FxInfoWind_c, FxInterpInfo32_c);            // 0x2040, attribs 1
FX_INFO_CLASS(FxInfoJitter_c, FxInterpInfo32_c);          // 0x2080, attribs 1
FX_INFO_CLASS(FxInfoRotSpeed_c, FxInterpInfoFloat_c);     // 0x2100, attribs 4
FX_INFO_CLASS(FxInfoFloat_c, FxInterpInfoFloat_c);        // 0x2200, attribs 0
FX_INFO_CLASS(FxInfoUnderwater_c, FxInterpInfoU255_c);    // 0x2400, attribs 0
FX_INFO_CLASS(FxInfoColour_c, FxInterpInfoU255_c);        // 0x4001, attribs 4
FX_INFO_CLASS(FxInfoSize_c, FxInterpInfo32_c);            // 0x4002, attribs 4
FX_INFO_CLASS(FxInfoSpriteRect_c, FxInterpInfo255_c);     // 0x4004, attribs 4
FX_INFO_CLASS(FxInfoHeatHaze_c, FxInterpInfo255_c);       // 0x4008, attribs 0
FX_INFO_CLASS(FxInfoTrail_c, FxInterpInfoU255_c);         // 0x4010, attribs 2
FX_INFO_CLASS(FxInfoFlat_c, FxInterpInfoFloat_c);         // 0x4020, attribs 9
FX_INFO_CLASS(FxInfoDir_c, FxInterpInfoFloat_c);          // 0x4040, attribs 3
FX_INFO_CLASS(FxInfoAnimTexture_c, FxInterpInfo32_c);     // 0x4080, attribs 1
FX_INFO_CLASS(FxInfoColourRange_c, FxInterpInfoU255_c);   // 0x4100, attribs 7
FX_INFO_CLASS(FxInfoSelfLit_c, FxInterpInfoU255_c);       // 0x4200, attribs 0
FX_INFO_CLASS(FxInfoColourBright_c, FxInterpInfoU255_c);  // 0x4400, attribs 5
FX_INFO_CLASS(FxInfoSmoke_c, FxInterpInfoU255_c);         // 0x8001, attribs 8

#undef FX_INFO_CLASS

class FxInfoManager_c {
public:
    int32 m_numFxInfos;      // 0x00
    uint8 m_pad04[0x4];
    FxInfo_c** m_fxInfoPtrs; // 0x08
    int8 m_movementOffset;   // 0x10
    int8 m_renderOffset;     // 0x11
    uint8 m_pad12[0x6];

    FxInfoManager_c() = default; // no ctor symbol in original
    ~FxInfoManager_c();          // 0x439BA8 (D1/D2), empty

    void Load(unsigned long long file, int32 version); // 0x55A3C8
    FxInfo_c* AddFxInfo(int32 type);                   // 0x439BAC
    void ProcessEmissionInfo(float a, float b, float c, uint8 flag,
                             EmissionInfo_t* info);    // 0x43A590
    void ProcessMovementInfo(float a, float b, float c, float d,
                             uint8 flag,
                             MovementInfo_t* info);    // 0x43A670
    void ProcessRenderInfo(float a, float b, float c, float d,
                           uint8 flag,
                           RenderInfo_t* info);        // 0x43A71C
};
VALIDATE_SIZE(FxInfoManager_c, 0x18);
VALIDATE_OFFSET(FxInfoManager_c, m_numFxInfos, 0x0);
VALIDATE_OFFSET(FxInfoManager_c, m_fxInfoPtrs, 0x8);
VALIDATE_OFFSET(FxInfoManager_c, m_movementOffset, 0x10);
VALIDATE_OFFSET(FxInfoManager_c, m_renderOffset, 0x11);

#pragma GCC diagnostic pop
