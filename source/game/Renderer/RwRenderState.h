#pragma once

#include "BaIntoGl.h" // RQTexture / RenderQueue / RwDevice /
                      // RwBool / RwRGBA / RwRaster /
                      // _rwGlRasterExt / dgGGlobals /
                      // RasterExtOffset (canonical)

// RwRenderState free functions — original in
// RWMBR/SDK/driver/mbr/barstate.cpp. All 17 ledger symbols of
// that TU (0x2403B4..0x241DF8) are reimplemented in
// RwRenderState.cpp from the arm64 disassembly / DWARF of the
// locked target (libGTASA.so SHA-256 12527bfd...c6af11,
// verified before starting). Status: reversed, NOT yet
// verified on device (verified only by Farhan after a
// real-device test). Claims are TERAMATI (DWARF/disassembly/
// nm/.rodata of the locked build) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// RwRaster/RwRGBA/RQTexture/RenderQueue/_rwGlRasterExt are
// reused from the canonical headers above; do not redefine
// them. RwRaster fields past Sprite2d.h's pad are reached by
// byte offset in the .cpp: cFormat +0x2E, dbEntry +0x38,
// privateFlags +0x40 (TERAMATI DWARF members).
//
// Integration conflicts (do not edit those files from here):
// - Renderer/PostEffects.h and Renderer/RpMatFx.h define
//   their own RwRenderState (and RpMatFx.h RwBlendFunction);
//   including either next to this header is a redefinition
//   until deduped (same DWARF values). Sprite2d.h only
//   forward-declares RwRenderState, completed below.
// - OpenGLPipe.h / CustomBuilding*Pipeline.cpp declare
//   _rwOpenGLSetRenderState(NoExtras) locally with matching
//   mangling; the strong definitions here win.
// - EmuRenderTarget.cpp declares ResetBlend locally and its
//   test stubs it; EmuShader.cpp declares rwIsDepthWriteOn
//   via asm label. Matching mangling throughout.
//
// Quirks preserved verbatim (TERAMATI, details in the .cpp):
// - _rwOpenGLSetActiveTextureUnit ignores its argument and
//   always selects unit 0; texture Select always uses stage
//   0 as well.
// - SetRenderState: shade mode (7) and alpha-test states
//   (29/30) return 1 without doing anything; texture
//   address U/V (3/4), border colour (13), fog type/density
//   (16/17) and stencil states (21..28) return 0; fog
//   colour (15) is only stored, applied on fog enable with
//   the red/blue bytes swapped; cull mode indexes its table
//   with no bounds check.
// - _rwGLHandleBlend dereferences raster->cFormat even when
//   raster is null (the dbEntry-null path), and
//   HandleTextureEnhancements dereferences dbEntry unchecked
//   on the detail-texture path.
// - ResetBlend only resets src/dest blend fields; it queues
//   nothing. HandleTextureEnhancements(nullptr) does not
//   clear the detail texture or call HandleForceZOff.
//
// BELUM TERBUKTI: return-type spellings where the mangling
// does not encode them (bool vs RwBool), the RwCamera field
// names at +0xAC/+0xB0 read for fog setup, and the original
// source names of the .rodata mapping tables (values are
// TERAMATI).

// baimmedi.h:48 (DWARF values TERAMATI; 18/19 do not exist).
enum RwRenderState : int32 {
    rwRENDERSTATENARENDERSTATE = 0,
    rwRENDERSTATETEXTURERASTER = 1,
    rwRENDERSTATETEXTUREADDRESS = 2,
    rwRENDERSTATETEXTUREADDRESSU = 3,
    rwRENDERSTATETEXTUREADDRESSV = 4,
    rwRENDERSTATETEXTUREPERSPECTIVE = 5,
    rwRENDERSTATEZTESTENABLE = 6,
    rwRENDERSTATESHADEMODE = 7,
    rwRENDERSTATEZWRITEENABLE = 8,
    rwRENDERSTATETEXTUREFILTER = 9,
    rwRENDERSTATESRCBLEND = 10,
    rwRENDERSTATEDESTBLEND = 11,
    rwRENDERSTATEVERTEXALPHAENABLE = 12,
    rwRENDERSTATEBORDERCOLOR = 13,
    rwRENDERSTATEFOGENABLE = 14,
    rwRENDERSTATEFOGCOLOR = 15,
    rwRENDERSTATEFOGTYPE = 16,
    rwRENDERSTATEFOGDENSITY = 17,
    rwRENDERSTATECULLMODE = 20,
    rwRENDERSTATESTENCILENABLE = 21,
    rwRENDERSTATESTENCILFAIL = 22,
    rwRENDERSTATESTENCILZFAIL = 23,
    rwRENDERSTATESTENCILPASS = 24,
    rwRENDERSTATESTENCILFUNCTION = 25,
    rwRENDERSTATESTENCILFUNCTIONREF = 26,
    rwRENDERSTATESTENCILFUNCTIONMASK = 27,
    rwRENDERSTATESTENCILFUNCTIONWRITEMASK = 28,
    rwRENDERSTATEALPHATESTFUNCTION = 29,
    rwRENDERSTATEALPHATESTFUNCTIONREF = 30,
    rwRENDERSTATEFORCEENUMSIZEINT = 2147483647,
};

// baimmedi.h (DWARF values TERAMATI).
enum RwShadeMode : int32 {
    rwSHADEMODENASHADEMODE = 0,
    rwSHADEMODEFLAT = 1,
    rwSHADEMODEGOURAUD = 2,
    rwSHADEMODEFORCEENUMSIZEINT = 2147483647,
};
enum RwTextureFilterMode : int32 {
    rwFILTERNAFILTERMODE = 0,
    rwFILTERNEAREST = 1,
    rwFILTERLINEAR = 2,
    rwFILTERMIPNEAREST = 3,
    rwFILTERMIPLINEAR = 4,
    rwFILTERLINEARMIPNEAREST = 5,
    rwFILTERLINEARMIPLINEAR = 6,
    rwTEXTUREFILTERMODEFORCEENUMSIZEINT = 2147483647,
};
enum RwBlendFunction : int32 {
    rwBLENDNABLEND = 0,
    rwBLENDZERO = 1,
    rwBLENDONE = 2,
    rwBLENDSRCCOLOR = 3,
    rwBLENDINVSRCCOLOR = 4,
    rwBLENDSRCALPHA = 5,
    rwBLENDINVSRCALPHA = 6,
    rwBLENDDESTALPHA = 7,
    rwBLENDINVDESTALPHA = 8,
    rwBLENDDESTCOLOR = 9,
    rwBLENDINVDESTCOLOR = 10,
    rwBLENDSRCALPHASAT = 11,
    rwBLENDFUNCTIONFORCEENUMSIZEINT = 2147483647,
};
enum RwFogType : int32 {
    rwFOGTYPENAFOGTYPE = 0,
    rwFOGTYPELINEAR = 1,
    rwFOGTYPEEXPONENTIAL = 2,
    rwFOGTYPEEXPONENTIAL2 = 3,
    rwFOGTYPEFORCEENUMSIZEINT = 2147483647,
};
enum RwStencilFunction : int32 {
    rwSTENCILFUNCTIONNASTENCILFUNCTION = 0,
    rwSTENCILFUNCTIONNEVER = 1,
    rwSTENCILFUNCTIONLESS = 2,
    rwSTENCILFUNCTIONEQUAL = 3,
    rwSTENCILFUNCTIONLESSEQUAL = 4,
    rwSTENCILFUNCTIONGREATER = 5,
    rwSTENCILFUNCTIONNOTEQUAL = 6,
    rwSTENCILFUNCTIONGREATEREQUAL = 7,
    rwSTENCILFUNCTIONALWAYS = 8,
    rwSTENCILFUNCTIONFORCEENUMSIZEINT = 2147483647,
};
enum RwStencilOperation : int32 {
    rwSTENCILOPERATIONNASTENCILOPERATION = 0,
    rwSTENCILOPERATIONKEEP = 1,
    rwSTENCILOPERATIONZERO = 2,
    rwSTENCILOPERATIONREPLACE = 3,
    rwSTENCILOPERATIONINCRSAT = 4,
    rwSTENCILOPERATIONDECRSAT = 5,
    rwSTENCILOPERATIONINVERT = 6,
    rwSTENCILOPERATIONINCR = 7,
    rwSTENCILOPERATIONDECR = 8,
    rwSTENCILOPERATIONFORCEENUMSIZEINT = 2147483647,
};
enum RwCullMode : int32 {
    rwCULLMODENACULLMODE = 0,
    rwCULLMODECULLNONE = 1,
    rwCULLMODECULLBACK = 2,
    rwCULLMODECULLFRONT = 3,
    rwCULLMODEFORCEENUMSIZEINT = 2147483647,
};

// rwOGlRenderState (barstate.cpp:45, size 0x80, DWARF
// members). The single instance is the file-static
// RenderState at 0x890120 (_ZL11RenderState).
struct rwOGlRenderState {
    RwShadeMode shadeMode;                // 0x00
    uint8 activeTexUnit;                  // 0x04 RwUInt8
    uint8 pad05[3];
    RwRaster** texRaster;                 // 0x08
    RwTextureFilterMode* texFilterMode;   // 0x10
    RwTextureAddressMode* texAddressModeU; // 0x18
    RwTextureAddressMode* texAddressModeV; // 0x20
    RwBool lastTextureHadAlpha;           // 0x28
    RwBool depthTestOn;                   // 0x2C
    RwBool depthWriteOn;                  // 0x30
    RwBlendFunction srcBlend;             // 0x34
    RwBlendFunction destBlend;            // 0x38
    RwBool alphaBlendingOn;               // 0x3C
    RwBool fogOn;                         // 0x40
    RwRGBA fogColor;                      // 0x44
    RwFogType fogType;                    // 0x48
    float fogDensity;                     // 0x4C RwReal
    float fogStart;                       // 0x50
    float fogEnd;                         // 0x54
    RwBool stencilOn;                     // 0x58
    RwStencilFunction stencilFunction;    // 0x5C
    int32 stencilReference;               // 0x60 RwInt32
    uint32 stencilMask;                   // 0x64 RwUInt32
    uint32 stencilWriteMask;              // 0x68
    RwStencilOperation stencilFail;       // 0x6C
    RwStencilOperation stencilZFail;      // 0x70
    RwStencilOperation stencilZPass;      // 0x74
    uint32 stencilClearVal;               // 0x78
    RwCullMode cullMode;                  // 0x7C
};
VALIDATE_SIZE(rwOGlRenderState, 0x80);
VALIDATE_OFFSET(rwOGlRenderState, activeTexUnit, 0x04);
VALIDATE_OFFSET(rwOGlRenderState, texRaster, 0x08);
VALIDATE_OFFSET(rwOGlRenderState, texFilterMode, 0x10);
VALIDATE_OFFSET(rwOGlRenderState, texAddressModeU, 0x18);
VALIDATE_OFFSET(rwOGlRenderState, texAddressModeV, 0x20);
VALIDATE_OFFSET(rwOGlRenderState, lastTextureHadAlpha, 0x28);
VALIDATE_OFFSET(rwOGlRenderState, depthTestOn, 0x2C);
VALIDATE_OFFSET(rwOGlRenderState, depthWriteOn, 0x30);
VALIDATE_OFFSET(rwOGlRenderState, srcBlend, 0x34);
VALIDATE_OFFSET(rwOGlRenderState, destBlend, 0x38);
VALIDATE_OFFSET(rwOGlRenderState, alphaBlendingOn, 0x3C);
VALIDATE_OFFSET(rwOGlRenderState, fogOn, 0x40);
VALIDATE_OFFSET(rwOGlRenderState, fogColor, 0x44);
VALIDATE_OFFSET(rwOGlRenderState, fogType, 0x48);
VALIDATE_OFFSET(rwOGlRenderState, fogDensity, 0x4C);
VALIDATE_OFFSET(rwOGlRenderState, fogStart, 0x50);
VALIDATE_OFFSET(rwOGlRenderState, fogEnd, 0x54);
VALIDATE_OFFSET(rwOGlRenderState, stencilOn, 0x58);
VALIDATE_OFFSET(rwOGlRenderState, stencilFunction, 0x5C);
VALIDATE_OFFSET(rwOGlRenderState, stencilReference, 0x60);
VALIDATE_OFFSET(rwOGlRenderState, stencilMask, 0x64);
VALIDATE_OFFSET(rwOGlRenderState, stencilWriteMask, 0x68);
VALIDATE_OFFSET(rwOGlRenderState, stencilFail, 0x6C);
VALIDATE_OFFSET(rwOGlRenderState, stencilZFail, 0x70);
VALIDATE_OFFSET(rwOGlRenderState, stencilZPass, 0x74);
VALIDATE_OFFSET(rwOGlRenderState, stencilClearVal, 0x78);
VALIDATE_OFFSET(rwOGlRenderState, cullMode, 0x7C);

// TU globals (barstate.cpp:128..133, plain int symbols
// TERAMATI via nm/DWARF).
extern int32 textureEnhanced;      // 0x8901A0
extern int32 textureDetail;        // 0x8901A4
extern int32 textureCameraNormals; // 0x8901A8
extern int32 textureForceZOff;     // 0x8901AC
extern int32 textureDecalZ;        // 0x8901B0
extern int32 gNoDetailTextures;    // 0x8901B4

// ---- barstate.cpp API (addresses TERAMATI) -------------------
bool rwIsDepthWriteOn();  // 0x2403B4, depthWriteOn != 0
bool rwIsAlphaBlendOn();  // 0x2403CC, alphaBlendingOn != 0
// Frees the four per-unit arrays via dgGGlobals.memFuncs->
// rwfree and nulls them; other state is left alone.
void _rwOpenGLRenderStateClose(); // 0x2403E4
// texRaster[activeTexUnit] = nullptr, no null check.
void _rwOpenGLInvalidateRStateCachedTexture(); // 0x240484
// Quirk: argument ignored, activeTexUnit = 0 always.
void _rwOpenGLSetActiveTextureUnit(uint8 unit); // 0x24049C
uint8 _rwOpenGLGetActiveTextureUnit();          // 0x2404B0
// Alpha-test/blend handling for a newly bound raster; see
// the .cpp for the exact dbEntry-alphaFormat / cFormat
// decision table.
void _rwGLHandleBlend(RwRaster* raster); // 0x2404C0
// Only rwRENDERSTATETEXTURERASTER is handled (identical to
// the same case in _rwOpenGLSetRenderState); every other
// state returns 1 untouched.
RwBool _rwOpenGLSetRenderStateNoExtras(RwRenderState state,
                                       void* value); // 0x2405B8
void ResetBlend(); // 0x2406E8, srcBlend = destBlend = 1 only
RwBool _rwOpenGLSetRenderState(RwRenderState state,
                               void* value); // 0x2406FC
RwBool _rwOpenGLGetRenderState(RwRenderState state,
                               void* value); // 0x240E68
void _rwOpenGLSetInitialRenderState();       // 0x240F98
// No-op when unchanged, else store + emu_glClearStencil.
void RwOpenGLSetStencilClear(uint32 value);  // 0x241658
uint32 RwOpenGLGetStencilClear();            // 0x241678
void HandleTextureEnhancements(RwRaster* raster); // 0x241688
// privateFlags bit 0x10 / 0x200 respectively; queue
// rqEnableDepthWrite / rqSetZBias+rqSetCull on transitions.
void HandleForceZOff(uint16 flags); // 0x24191C
void HandleDecalZ(uint16 flags);    // 0x241AE0
