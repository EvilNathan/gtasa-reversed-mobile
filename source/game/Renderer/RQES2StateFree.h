#pragma once

#include "../../core/Types.h"

// RQES2StateFree — free functions whose ledger
// source_file_dwarf is RWMBR/SDK/rq/es2/RQES2State.cpp
// (6 symbols, 0x264CB0..0x264F9C), reimplemented in
// RQES2StateFree.cpp from the arm64 disassembly of the
// locked target (SHA-256 12527bfd...). Status: reversed,
// NOT yet verified on device (verified only by Farhan
// after a real-device test). Claims are TERAMATI
// (DWARF/disassembly/relocations of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// CONFLICTS / DEDUPE for the coordinator:
// - RenderQueueFree.h forward-declares RQCullMode and
//   declares curMode/cullDisabled/es2SetCull extern; the
//   definitions live here (original TU). Including both
//   headers is fine (fixed-underlying-type enum), but
//   tests/test_render_queue_free.cpp stubs those three
//   strong and must go weak if linked with this TU.
// - GLenum alias also exists in ArrayState.h etc.;
//   identical alias redeclaration is allowed, so
//   including those headers together is fine.

using GLenum = uint32; // DWARF return type of converters

// RQEnums.h enumerators (DWARF, TERAMATI).
enum RQBlendFactor : int32 { // RQEnums.h:8
    RBF_Zero = 0,
    RBF_One = 1,
    RBF_SrcColor = 2,
    RBF_InvSrcColor = 3,
    RBF_SrcAlpha = 4,
    RBF_InvSrcAlpha = 5,
    RBF_DstAlpha = 6,
    RBF_InvDstAlpha = 7,
    RBF_DstColor = 8,
    RBF_InvDstColor = 9,
};
enum RQDepthFunc : int32 { // RQEnums.h:21
    RDF_Never = 0,
    RDF_Less = 1,
    RDF_Equal = 2,
    RDF_LEqual = 3,
    RDF_Greater = 4,
    RDF_NEqual = 5,
    RDF_GEqual = 6,
    RDF_Always = 7,
};
enum RQCullMode : int32 { // RQEnums.h:32
    RCM_None = 0,
    RCM_Front = 1,
    RCM_Back = 2,
    RCM_All = 3,
};
enum RQWindingOrder : int32 { // RQEnums.h:99
    WO_CCW = 0,
    WO_CW = 1,
};
VALIDATE_SIZE(RQBlendFactor, 0x4);
VALIDATE_SIZE(RQDepthFunc, 0x4);
VALIDATE_SIZE(RQCullMode, 0x4);
VALIDATE_SIZE(RQWindingOrder, 0x4);

// Globals defined in RQES2StateFree.cpp (original TU).
extern bool cullEnabled;     // 0x89A1A0
extern RQCullMode curMode;   // 0x89A1A4
extern bool cullDisabled;    // 0x89A1A8

// 0x264CB0 (RQES2State.cpp:10). Table {0, 1, 0x300..
// 0x307} for 0..9; out of range (unsigned > 9, incl.
// negative) returns 0 = GL_ZERO (quirk).
GLenum GLFactorFromRQFactor(RQBlendFactor factor);
// 0x264CD0 (RQES2State.cpp:28). 0..7 -> 0x200 + v
// (GL_NEVER..GL_ALWAYS); out of range -> 0x207
// GL_ALWAYS (quirk).
GLenum GLDepthFuncFromRQ(RQDepthFunc func);
// 0x264CE8 (RQES2State.cpp:44). Only WO_CW (1) ->
// 0x900 GL_CW; everything else -> 0x901 GL_CCW (quirk).
GLenum GLWOFromRQ(RQWindingOrder order);

// Command handlers: each consumes its payload from p
// (char*& cursor) and advances p past it. No null or
// bounds checks (quirks).

// 0x264DA4 (RQES2State.cpp:93). {int32 src, int32 dst}:
// glBlendFunc(GLFactor(src), GLFactor(dst)), except
// dst == RBF_InvSrcColor with src factor 0 (RBF_Zero or
// out-of-range src) calls glBlendFuncSeparate(0, 0x301,
// 1, 1) instead (quirk).
void RQ_Command_rqBlendFunc(char*& p);
// 0x264E80 (RQES2State.cpp:115). want = mode != RCM_None
// && !cullDisabled; toggles GL_CULL_FACE (0xB44) only
// when want != cullEnabled, then if cullEnabled sets
// glCullFace FRONT/BACK/FRONT_AND_BACK for mode 1/2/3
// (other nonzero modes enable culling but set no face:
// quirk). curMode = mode always.
void es2SetCull(RQCullMode mode);
// 0x264F9C (RQES2State.cpp:160). {int32 func, float ref}:
// func mapped like GLDepthFuncFromRQ (out of range ->
// GL_ALWAYS). Lazily resolves glAlphaFuncQCOM via
// eglGetProcAddress (cached static; a null result is
// cached too and called anyway: quirk). Cached
// curFunc/curVal start at GL_NEVER/-1.0f; unchanged
// func+ref (or GL_NEVER again) is a no-op. GL_NEVER
// disables GL_ALPHA_TEST_QCOM (0xBC0) and caches ref
// as -1.0f; otherwise enables it and calls
// glAlphaFuncQCOM(func, ref).
void RQ_Command_rqSetAlphaTest(char*& p);
