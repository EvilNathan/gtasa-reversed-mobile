#pragma once

#include "../Audio/OALSource.h" // canonical OSArray<T>
#include "RpGeometryStreamBuilder.h" // RQVertexAttributeType/
                                     // Format, builder (canonical)
#include "RpSkin.h" // canonical RpGeometry/RpSkin layouts

// NativePipe — original RWMBR/SDK/world/pipe/p2/mbr/native.cpp.
// The 12 free functions of that TU not already reversed
// elsewhere (0x2C9978..0x2CB4C4) are reimplemented in
// NativePipe.cpp from the arm64 disassembly of the locked
// target (libGTASA.so SHA-256 12527bfd...). The 13th ledger
// symbol of the TU, _rpGeometryStreamBuilder::WriteStreamInfo,
// lives in RpGeometryStreamBuilder.cpp. Status: reversed,
// NOT verified on device. Claims are TERAMATI (DWARF/
// disassembly of the locked build) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// TU globals (TERAMATI, adjacent in .bss): streams
// (OSArray<_rpGeometryStreamBuilder>, 0x89B288, native.cpp:69
// DWARF), modelNightBoost (bool, 0x89B298) and
// modelForceColorAlpha (bool, 0x89B299), defined in
// NativePipe.cpp. Streaming.cpp already externs the two
// bools via asm labels; tests/collision_stubs.cpp weak-stubs
// them, so the strong definitions here win.
//
// Quirks preserved (TERAMATI, details in NativePipe.cpp):
// - RegisterStream leaves desc.enabled and desc.offset zero;
//   Write fills desc.offset/desc.stride in afterwards.
// - Write registers only texCoords[0] however many sets the
//   geometry claims, but Size charges for every set; Size
//   also never charges for the Color2 stream Write emits.
// - Write brightens preLitLum and the extra colours in place
//   (+18 clamped to 255) when both colour flags are set,
//   mutating the const geometry; Read's night boost adds
//   +12/+12/+16 with uint8 wrap, and suppresses the
//   force-alpha pass when it ran.
// - Read ignores every RwStreamReadInt32 result, builds
//   three OSArray<int> locals it never reads, and takes the
//   vertex stride from the last stream header (uninitialised
//   in the original when there are none; 0 here).
// - Sector Write/Size call RpWorldSectorGetWorld and ignore
//   the result; sector Read returns the sector untouched.
//
// CONFLICTS / DEDUPE for the coordinator: RpWorldSector is
// only forward-declared here because RwWorldObj.h (its
// canonical layout) and RpSkin.h both define RwBool/
// RwModuleInfo and cannot be included together. RwStreamRead/
// RwStreamWrite/RwStreamReadInt32/GetExtraColorPtr are
// declared below instead of including RwBinary.h/
// CustomBuildingDNPipeline.h for the same RwBool reason;
// signatures match those headers. tests/collision_stubs.cpp
// weak-stubs the six _rpGeometryNative*/_rpWorldSectorNative*
// symbols; the strong definitions here win.

struct RpWorld;       // incomplete here (RwWorldObj.h)
struct RpWorldSector; // incomplete here (RwWorldObj.h)

extern OSArray<_rpGeometryStreamBuilder> streams; // 0x89B288
extern bool modelNightBoost;                      // 0x89B298
extern bool modelForceColorAlpha;                 // 0x89B299

// Externals (addresses TERAMATI via PLT relocations).
uint8* GetExtraColorPtr(RpGeometry* geometry); // 0x38C3C0
uint32 RwStreamRead(RwStream* stream, void* data,
                    uint32 length); // 0x28091C
RwStream* RwStreamWrite(RwStream* stream, const void* data,
                        uint32 length); // 0x280A84
RwStream* RwStreamReadInt32(RwStream* stream, int32* ints,
                            uint32 length); // 0x27CCBC
RpWorld* RpWorldSectorGetWorld(
    const RpWorldSector* sector); // 0x2C5FD4

// ---- the 12 native.cpp free functions ----------------------
// Parameter names INFERENSI from use; mangling TERAMATI.

void RegisterStream(RQVertexAttributeType type, uint32 count,
                    RQVertexAttributeFormat format,
                    bool normalized, uint32 stride,
                    void* buffer, bool ownsBuffer); // 0x2C9978
// Spelling "Precide" is the original's (TERAMATI mangling).
bool _rpGeometryNeedsPrecideUVs(const RpGeometry* geometry,
                                int32 texCoordSet); // 0x2C9AC0
bool _rpGeometryNeedsPreciseSkin(const RpGeometry* geometry,
                                 RpSkin* skin); // 0x2C9B24
int8 _rpGeometryNativeCompressNormal(float value); // 0x2C9BFC
int16 _rpGeometryNativeCompressTexCoord(float value); // 0x2C9C4C
RwStream* _rpGeometryNativeWrite(
    RwStream* stream, const RpGeometry* geometry); // 0x2C9C54
GLenum VertexAttrFormatToGL(
    RQVertexAttributeFormat format); // 0x2CAB2C
RpGeometry* _rpGeometryNativeRead(RwStream* stream,
                                  RpGeometry* geometry); // 0x2CAB4C
int32 _rpGeometryNativeSize(const RpGeometry* geometry); // 0x2CB2BC
RwStream* _rpWorldSectorNativeWrite(
    RwStream* stream, const RpWorldSector* sector); // 0x2CB47C
RpWorldSector* _rpWorldSectorNativeRead(
    RwStream* stream, RpWorldSector* sector); // 0x2CB4A4
int32 _rpWorldSectorNativeSize(
    const RpWorldSector* sector); // 0x2CB4AC
