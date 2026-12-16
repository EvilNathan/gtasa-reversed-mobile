#pragma once

#include "../../core/Types.h"
#include "../Maths/Quaternion.h" // RwV3d (canonical)
#include "2dEffect.h"            // C2dEffect, CRoadsignAttrFlags

// Effect2dFree -- free functions of original
// Renderer/2dEffect.cpp: the 13 ledger symbols of that file
// not yet reversed (2 __cxx_global_array_dtor ret stubs,
// 5 SwapEndianness<T> ret stubs, 6 file-static RpGeometry
// plugin callbacks 0x6C0CE4..0x6C134C), reimplemented in
// Effect2dFree.cpp from the arm64 disassembly/DWARF of the
// locked target (libGTASA.so SHA-256 12527bfd...). Status:
// reversed, NOT verified on device. Claims are TERAMATI
// unless marked INFERENSI / BELUM TERBUKTI.
//
// C2dEffect::attr stays raw bytes in 2dEffect.h; the attr
// member types the callbacks touch are defined here (DWARF
// Renderer/2dEffect.h). CInteriorAttr (type 2) is never
// touched by these functions and is not defined
// (BELUM TERBUKTI layout work for whoever needs it).
//
// Integration conflicts (do not edit those files from here):
// - Peds/PedAttractor.h and Peds/PedAttractorManager.h each
//   define a competing CPedQueueAttr; dedupe to this one.
// - Renderer/2dEffect.cpp declares the six callbacks below
//   as externals with the same asm names (compatible) and
//   tests/test_2d_effect.cpp strong-stubs them; the strong
//   definitions here win when linked together.
// - ModelInfo/ClumpModelInfo.h also declares
//   g2dEffectPluginOffset (identical declaration).
// - The callbacks and __cxx_global_array_dtor(.3) are local
//   (t) symbols in the original; the callbacks are defined
//   with global asm labels here so tests/other TUs can link
//   them (same pattern as other _ZL definitions in tree).

struct RwStream;  // incomplete here (bastream.h)
struct RwTexture; // Sprite2d.h canonical, pointer only here
struct RpAtomic;  // RwClump.h canonical, pointer only here

// Plugin byte offset inside RpGeometry (0xCC0A00, BSS);
// written by C2dEffect::PluginAttach, read by the callbacks.
extern int32 g2dEffectPluginOffset;

// RwRGBA_Base (bacolor.h:69, size 0x04, DWARF). The DWARF
// union also aliases col[4] over the same bytes; only the
// named channels are spelled here (layout identical).
struct RwRGBA_Base {
    uint8 red;   // 0x00
    uint8 green; // 0x01
    uint8 blue;  // 0x02
    uint8 alpha; // 0x03
};
VALIDATE_SIZE(RwRGBA_Base, 0x4);
VALIDATE_OFFSET(RwRGBA_Base, alpha, 0x3);

// ---- C2dEffect attr member types (DWARF 2dEffect.h) --------
// CLightAttr (:123-ish, size 0x30), type 0.
struct CLightAttr {
    RwRGBA_Base m_colour;   // 0x00
    float m_lodDistance;    // 0x04
    float m_size;           // 0x08
    float m_coronaSize;     // 0x0C
    float m_shadowSize;     // 0x10
    uint16 m_flags;         // 0x14
    uint8 m_flashiness;     // 0x16
    uint8 m_reflectionType; // 0x17
    uint8 m_lensFlareType;  // 0x18
    uint8 m_shadowAlpha;    // 0x19
    uint8 m_shadowDepth;    // 0x1A
    int8 m_lightDirX;       // 0x1B
    int8 m_lightDirY;       // 0x1C
    int8 m_lightDirZ;       // 0x1D
    char m_pad1E[2];        // 0x1E
    RwTexture* m_pCoronaTex; // 0x20
    RwTexture* m_pShadowTex; // 0x28
};
VALIDATE_SIZE(CLightAttr, 0x30);
VALIDATE_OFFSET(CLightAttr, m_flags, 0x14);
VALIDATE_OFFSET(CLightAttr, m_pCoronaTex, 0x20);
VALIDATE_OFFSET(CLightAttr, m_pShadowTex, 0x28);

// CParticleAttr (size 0x18), type 1.
struct CParticleAttr {
    char m_name[24]; // 0x00
};
VALIDATE_SIZE(CParticleAttr, 0x18);

// CPedQueueAttr (2dEffect.h:218, size 0x30), type 3.
struct CPedQueueAttr {
    RwV3d m_queueDir;    // 0x00
    RwV3d m_useDir;      // 0x0C
    RwV3d m_forwardDir;  // 0x18
    uint8 m_type;        // 0x24
    uint8 m_interest;    // 0x25
    uint8 m_lookAt;      // 0x26
    uint8 m_flags;       // 0x27
    char m_scriptName[8]; // 0x28
};
VALIDATE_SIZE(CPedQueueAttr, 0x30);
VALIDATE_OFFSET(CPedQueueAttr, m_type, 0x24);
VALIDATE_OFFSET(CPedQueueAttr, m_scriptName, 0x28);

// CEntryExitAttr (2dEffect.h:285, size 0x2C), type 6.
struct CEntryExitAttr {
    float prot;      // 0x00
    float wx;        // 0x04
    float wy;        // 0x08
    float spawnx;    // 0x0C
    float spawny;    // 0x10
    float spawnz;    // 0x14
    float spawnrot;  // 0x18
    int16 areacode;  // 0x1C
    uint8 flags;     // 0x1E
    uint8 extracol;  // 0x1F
    char cTitle[8];  // 0x20
    uint8 openTime;  // 0x28
    uint8 shutTime;  // 0x29
    uint8 extraFlags; // 0x2A
    char m_pad2B;    // 0x2B
};
VALIDATE_SIZE(CEntryExitAttr, 0x2C);
VALIDATE_OFFSET(CEntryExitAttr, areacode, 0x1C);
VALIDATE_OFFSET(CEntryExitAttr, cTitle, 0x20);
VALIDATE_OFFSET(CEntryExitAttr, openTime, 0x28);

// CRoadsignAttr (2dEffect.h:350, size 0x28), type 7.
struct CRoadsignAttr {
    float width;  // 0x00
    float height; // 0x04
    float rotX;   // 0x08
    float rotY;   // 0x0C
    float rotZ;   // 0x10
    union {       // 0x14
        uint16 flags;
        CRoadsignAttrFlags rsFlags;
    };
    char m_pad16[2];      // 0x16
    char* textTabPtr;     // 0x18
    RpAtomic* m_rsAtomic; // 0x20
};
VALIDATE_SIZE(CRoadsignAttr, 0x28);
VALIDATE_OFFSET(CRoadsignAttr, flags, 0x14);
VALIDATE_OFFSET(CRoadsignAttr, textTabPtr, 0x18);
VALIDATE_OFFSET(CRoadsignAttr, m_rsAtomic, 0x20);

// CTriggerPointAttr (2dEffect.h:384, size 0x04), type 8.
struct CTriggerPointAttr {
    int32 Index; // 0x00
};
VALIDATE_SIZE(CTriggerPointAttr, 0x4);

// CCoverPointAttr (2dEffect.h:397, size 0x0C), type 9.
struct CCoverPointAttr {
    float DirOfCoverX; // 0x00
    float DirOfCoverY; // 0x04
    int8 Usage;        // 0x08
    char m_pad09[3];   // 0x09
};
VALIDATE_SIZE(CCoverPointAttr, 0xC);
VALIDATE_OFFSET(CCoverPointAttr, Usage, 0x8);

// CEscalatorAttr (2dEffect.h:416, size 0x28), type 10.
struct CEscalatorAttr {
    float Coors1X; // 0x00
    float Coors1Y; // 0x04
    float Coors1Z; // 0x08
    float Coors2X; // 0x0C
    float Coors2Y; // 0x10
    float Coors2Z; // 0x14
    float Coors3X; // 0x18
    float Coors3Y; // 0x1C
    float Coors3Z; // 0x20
    bool bGoingUp; // 0x24
    char m_pad25[3]; // 0x25
};
VALIDATE_SIZE(CEscalatorAttr, 0x28);
VALIDATE_OFFSET(CEscalatorAttr, bGoingUp, 0x24);

// ---- on-disk file structures (DWARF 2dEffect.cpp) ----------
// OldLightAttrFileStructure (:180, size 0x4C).
struct OldLightAttrFileStructure {
    RwRGBA_Base m_colour;   // 0x00
    float m_lodDistance;    // 0x04
    float m_size;           // 0x08
    float m_coronaSize;     // 0x0C
    float m_shadowSize;     // 0x10
    uint8 m_flashiness;     // 0x14
    uint8 m_reflectionType; // 0x15
    uint8 m_lensFlareType;  // 0x16
    uint8 m_shadowAlpha;    // 0x17
    uint8 m_flags;          // 0x18
    char m_coronaTex[24];   // 0x19
    char m_shadowTex[24];   // 0x31
    uint8 m_shadowDepth;    // 0x49
    uint8 m_extraFlags;     // 0x4A
    char m_pad4B;           // 0x4B
};
VALIDATE_SIZE(OldLightAttrFileStructure, 0x4C);
VALIDATE_OFFSET(OldLightAttrFileStructure, m_coronaTex, 0x19);
VALIDATE_OFFSET(OldLightAttrFileStructure, m_shadowTex, 0x31);
VALIDATE_OFFSET(OldLightAttrFileStructure, m_shadowDepth, 0x49);

// LightAttrFileStructure (:197, size 0x50): old layout plus
// light direction bytes at 0x4B..0x4D.
struct LightAttrFileStructure {
    RwRGBA_Base m_colour;   // 0x00
    float m_lodDistance;    // 0x04
    float m_size;           // 0x08
    float m_coronaSize;     // 0x0C
    float m_shadowSize;     // 0x10
    uint8 m_flashiness;     // 0x14
    uint8 m_reflectionType; // 0x15
    uint8 m_lensFlareType;  // 0x16
    uint8 m_shadowAlpha;    // 0x17
    uint8 m_flags;          // 0x18
    char m_coronaTex[24];   // 0x19
    char m_shadowTex[24];   // 0x31
    uint8 m_shadowDepth;    // 0x49
    uint8 m_extraFlags;     // 0x4A
    int8 m_lightDirX;       // 0x4B
    int8 m_lightDirY;       // 0x4C
    int8 m_lightDirZ;       // 0x4D
    char m_pad4E[2];        // 0x4E
};
VALIDATE_SIZE(LightAttrFileStructure, 0x50);
VALIDATE_OFFSET(LightAttrFileStructure, m_lightDirX, 0x4B);

// ParticleAttrFileStructure (:218, size 0x18).
struct ParticleAttrFileStructure {
    char m_name[24]; // 0x00
};
VALIDATE_SIZE(ParticleAttrFileStructure, 0x18);

// PedQueueAttrFileStructure (:224, size 0x38).
struct PedQueueAttrFileStructure {
    int32 type;         // 0x00
    float dx, dy, dz;   // 0x04
    float dx2, dy2, dz2; // 0x10
    float dx3, dy3, dz3; // 0x1C
    char cScriptName[8]; // 0x28
    int32 interest;     // 0x30
    int16 lookAt;       // 0x34
    int16 flags;        // 0x36
};
VALIDATE_SIZE(PedQueueAttrFileStructure, 0x38);
VALIDATE_OFFSET(PedQueueAttrFileStructure, cScriptName, 0x28);
VALIDATE_OFFSET(PedQueueAttrFileStructure, interest, 0x30);
VALIDATE_OFFSET(PedQueueAttrFileStructure, lookAt, 0x34);

// RoadsignAttrFileStructure (:240, size 0x58).
struct RoadsignAttrFileStructure {
    float width;       // 0x00
    float height;      // 0x04
    float rotX;        // 0x08
    float rotY;        // 0x0C
    float rotZ;        // 0x10
    uint16 flags;      // 0x14
    char textTabPtr[64]; // 0x16
    char m_pad56[2];   // 0x56
};
VALIDATE_SIZE(RoadsignAttrFileStructure, 0x58);
VALIDATE_OFFSET(RoadsignAttrFileStructure, flags, 0x14);
VALIDATE_OFFSET(RoadsignAttrFileStructure, textTabPtr, 0x16);

// SwapEndianness<T> primary template lives elsewhere
// (BELUM TERBUKTI which header); only these five
// instantiations exist in this TU and each is a bare ret
// on this little-endian build (TERAMATI 0x6C0C54..0x6C0C64:
// argument untouched, nullptr fine).
template <typename T>
void SwapEndianness(T* p);
template <>
void SwapEndianness<LightAttrFileStructure>(
    LightAttrFileStructure* p); // 0x6C0C54
template <>
void SwapEndianness<OldLightAttrFileStructure>(
    OldLightAttrFileStructure* p); // 0x6C0C58
template <>
void SwapEndianness<ParticleAttrFileStructure>(
    ParticleAttrFileStructure* p); // 0x6C0C5C
template <>
void SwapEndianness<RoadsignAttrFileStructure>(
    RoadsignAttrFileStructure* p); // 0x6C0C60
template <>
void SwapEndianness<PedQueueAttrFileStructure>(
    PedQueueAttrFileStructure* p); // 0x6C0C64

// ---- RpGeometry 2d-effect plugin callbacks -----------------
// Registered by C2dEffect::PluginAttach (plugin size 8).
// The plugin slot at (char*)geometry + g2dEffectPluginOffset
// holds { uint32 num; C2dEffect effects[num]; } or nullptr.

// 0x6C0CE4. Slot = nullptr, returns geometry. offset/size
// arguments ignored.
void* RpGeometry2dEffectConstructor(void* geometry, int32 offset,
                                    int32 size)
    asm("_ZL29RpGeometry2dEffectConstructorPvii");
// 0x6C0CF8. Frees per-effect resources (type 0 light:
// corona/shadow textures destroyed and nulled; type 7
// roadsign: textTabPtr freed and nulled, m_rsAtomic's frame
// detached+destroyed then atomic destroyed, nulled), then
// frees the plugin block. Quirks: count and block pointer
// are re-read every iteration; the plugin slot itself is
// NOT nulled; returns geometry.
void* RpGeometry2dEffectDestructor(void* geometry, int32 offset,
                                   int32 size)
    asm("_ZL28RpGeometry2dEffectDestructorPvii");
// 0x6C0E04. Slot = nullptr, returns geometry; the source
// is not copied at all (quirk).
void* RpGeometry2dEffectCopy(void* geometry, const void* src,
                             int32 offset, int32 size)
    asm("_ZL22RpGeometry2dEffectCopyPvPKvii");
// 0x6C0E18. Reads num, allocates {num, effects[num]}, then
// per effect reads position, type and a type-sized payload
// (see Effect2dFree.cpp for the per-type quirks: types
// 2/4/5 and >10 consume no payload, a size mismatch skips
// the payload and drops the effect). num == 0 allocates
// nothing and leaves the slot untouched. Always returns
// the stream; len/offset/size ignored.
RwStream* RpGeometry2dEffectStreamRead(RwStream* stream,
                                       int32 len, void* geometry,
                                       int32 offset, int32 size)
    asm("_ZL28RpGeometry2dEffectStreamReadP8RwStreamiPvii");
// 0x6C1348. Writes nothing, returns the stream.
RwStream* RpGeometry2dEffectStreamWrite(RwStream* stream,
                                        int32 len,
                                        const void* geometry,
                                        int32 offset, int32 size)
    asm("_ZL29RpGeometry2dEffectStreamWriteP8RwStreamiPKvii");
// 0x6C134C. Always -1.
int32 RpGeometry2dEffectStreamGetSize(const void* geometry,
                                      int32 offset, int32 size)
    asm("_ZL31RpGeometry2dEffectStreamGetSizePKvii");
