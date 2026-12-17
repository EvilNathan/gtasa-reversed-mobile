// P2RenderState — RWMBR/SDK/src/pipe/p2/p2renderstate.cpp,
// see P2RenderState.h for layouts and quirks. Status:
// reversed, NOT verified on device.
#include "P2RenderState.h"

#include <cstring>
#include <new>

// External RenderWare calls (not reversed in this TU;
// signatures TERAMATI from mangling/DWARF).
int32 _rwerror(int32 code, ...);   // _Z8_rwerroriz 0x27D308
void RwErrorSet(RwError* error);   // _Z10RwErrorSetP7RwError
RwBool RwRenderStateGet(RwRenderState state,
                        void* value); // 0x27D6B8

namespace {

RwGlobals* Engine() {
    return static_cast<RwGlobals*>(RwEngineInstance);
}

// rwPipeGlobals.defaultRenderState (bapipe.h +0x08); the
// struct itself is defined in P2Core.h (see header note).
RxRenderStateVector* DefaultVector() {
    return reinterpret_cast<RxRenderStateVector*>(
        static_cast<char*>(RwEngineInstance) +
        _rxPipelineGlobalsOffset + 0x08);
}

bool EngineStarted() {
    return Engine()->engineStatus == 3;
}

void SetError(int32 code) {
    RwError error;
    error.pluginID = 0;
    error.errorCode = _rwerror(code);
    RwErrorSet(&error);
}

} // namespace

// 0x27BF1C (p2renderstate.cpp:52).
RxRenderStateVector* RxRenderStateVectorSetDefaultRenderStateVector(
    RxRenderStateVector* rsvp) {
    if (!rsvp) {
        SetError(static_cast<int32>(0x80000016u));
        return nullptr;
    }
    if (EngineStarted()) {
        *rsvp = *DefaultVector();
        return rsvp;
    }
    // Before engine start only the default vector itself
    // may be (re)initialised; anything else is an error
    // and left untouched (TERAMATI).
    if (rsvp != DefaultVector()) {
        SetError(static_cast<int32>(0x80000018u));
        return nullptr;
    }
    // CRGBA OpaqueWhite(255, 255, 255, 255) in the original
    // (DWARF local, ctor 0x6C5998); placement form because
    // the original dtor is inlined empty — no dtor call.
    alignas(CRGBA) unsigned char whiteBuf[sizeof(CRGBA)];
    CRGBA* OpaqueWhite =
        new (whiteBuf) CRGBA(255, 255, 255, 255);
    uint32 white;
    std::memcpy(&white, OpaqueWhite, sizeof(white));
    // .rodata qword block at 0x713620: 7, 2, 5, 6 (TERAMATI).
    rsvp->Flags = rxRENDERSTATEFLAG_TEXTUREPERSPECTIVE |
                  rxRENDERSTATEFLAG_ZTESTENABLE |
                  rxRENDERSTATEFLAG_ZWRITEENABLE;
    rsvp->ShadeMode = rwSHADEMODEGOURAUD;
    rsvp->SrcBlend = rwBLENDSRCALPHA;
    rsvp->DestBlend = rwBLENDINVSRCALPHA;
    rsvp->TextureRaster = nullptr;
    rsvp->AddressModeU = rwTEXTUREADDRESSWRAP;
    rsvp->AddressModeV = rwTEXTUREADDRESSWRAP;
    rsvp->FilterMode = rwFILTERLINEAR;
    std::memcpy(&rsvp->BorderColor, &white, sizeof(white));
    rsvp->FogType = rwFOGTYPENAFOGTYPE;
    std::memcpy(&rsvp->FogColor, &white, sizeof(white));
    return rsvp;
}

// 0x27C014 (p2renderstate.cpp:120).
const RxRenderStateVector*
RxRenderStateVectorGetDefaultRenderStateVector() {
    if (EngineStarted())
        return DefaultVector();
    SetError(static_cast<int32>(0x80000018u));
    return nullptr;
}

// 0x27C07C (p2renderstate.cpp:153).
RxRenderStateVector* RxRenderStateVectorCreate(RwBool current) {
    if (!EngineStarted()) {
        SetError(static_cast<int32>(0x80000018u));
        return nullptr;
    }
    RxRenderStateVector* NewVector =
        static_cast<RxRenderStateVector*>(
            Engine()->memoryFuncs.rwmalloc(
                sizeof(RxRenderStateVector)));
    if (!NewVector) {
        RwError error;
        error.pluginID = 0;
        error.errorCode = _rwerror(
            static_cast<int32>(0x80000013u),
            static_cast<uint64>(sizeof(RxRenderStateVector)));
        RwErrorSet(&error);
        return nullptr;
    }
    if (current) {
        if (!RxRenderStateVectorLoadDriverState(NewVector)) {
            // Inlined Destroy (call line 170); quirk: the
            // freed pointer is still returned (TERAMATI).
            RxRenderStateVectorDestroy(NewVector);
        }
    } else {
        *NewVector = *DefaultVector();
    }
    return NewVector;
}

// 0x27C16C (p2renderstate.cpp:231).
RxRenderStateVector* RxRenderStateVectorLoadDriverState(
    RxRenderStateVector* rsvp) {
    if (!rsvp) {
        SetError(static_cast<int32>(0x80000016u));
        return nullptr;
    }
    RwBool flag;
    rsvp->Flags = 0;
    RwRenderStateGet(rwRENDERSTATETEXTUREPERSPECTIVE, &flag);
    if (flag)
        rsvp->Flags |= rxRENDERSTATEFLAG_TEXTUREPERSPECTIVE;
    RwRenderStateGet(rwRENDERSTATEZTESTENABLE, &flag);
    if (flag)
        rsvp->Flags |= rxRENDERSTATEFLAG_ZTESTENABLE;
    RwRenderStateGet(rwRENDERSTATEZWRITEENABLE, &flag);
    if (flag)
        rsvp->Flags |= rxRENDERSTATEFLAG_ZWRITEENABLE;
    RwRenderStateGet(rwRENDERSTATEVERTEXALPHAENABLE, &flag);
    if (flag)
        rsvp->Flags |= rxRENDERSTATEFLAG_VERTEXALPHAENABLE;
    // Quirk: rwRENDERSTATEFOGENABLE is never queried, so
    // rxRENDERSTATEFLAG_FOGENABLE stays clear (TERAMATI).
    RwRenderStateGet(rwRENDERSTATESHADEMODE, &rsvp->ShadeMode);
    RwRenderStateGet(rwRENDERSTATESRCBLEND, &rsvp->SrcBlend);
    RwRenderStateGet(rwRENDERSTATEDESTBLEND, &rsvp->DestBlend);
    RwRenderStateGet(rwRENDERSTATETEXTURERASTER,
                     &rsvp->TextureRaster);
    // AddressModeV only follows U when this Get succeeds.
    if (RwRenderStateGet(rwRENDERSTATETEXTUREADDRESS,
                         &rsvp->AddressModeU))
        rsvp->AddressModeV = rsvp->AddressModeU;
    RwRenderStateGet(rwRENDERSTATETEXTUREFILTER,
                     &rsvp->FilterMode);
    RwRenderStateGet(rwRENDERSTATEBORDERCOLOR,
                     &rsvp->BorderColor);
    RwRenderStateGet(rwRENDERSTATEFOGTYPE, &rsvp->FogType);
    RwRenderStateGet(rwRENDERSTATEFOGCOLOR, &rsvp->FogColor);
    return rsvp;
}

// 0x27C2B4 (p2renderstate.cpp:200).
void RxRenderStateVectorDestroy(RxRenderStateVector* rsvp) {
    if (rsvp) {
        Engine()->memoryFuncs.rwfree(rsvp);
        return;
    }
    SetError(static_cast<int32>(0x80000016u));
}
