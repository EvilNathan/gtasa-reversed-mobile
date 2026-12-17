#include "PedFightFree.h"

#include <cstdint> // uintptr_t (low-32-bit data test)

// Bodies from the arm64 disassembly of the locked target
// (0x5A5EB8..0x5A5FE4). Reversed, NOT verified. Quirks kept
// and marked in the header.

// pNastyClump (0xC89C10, RpClump*): no header owns it yet.
extern RpClump* ext_pNastyClump asm("pNastyClump");

// CVisibilityPlugins::SetAtomicRenderCallback (0x6FB5A4):
// VisibilityPlugins.h cannot be included here (it pulls in
// Animation/RpAnimBlend.h, whose RwFrame/RpAtomic/RpClump
// definitions conflict with the canonical ones), so the
// symbol is reached by asm label. The callback type is
// RpAtomic* (*)(RpAtomic*) (VisibilityPlugins.h).
using RpAtomicCallBackRender = RpAtomic* (*)(RpAtomic*);
extern void ext_SetAtomicRenderCallback(
    RpAtomic* atomic, RpAtomicCallBackRender callback)
    asm("_ZN18CVisibilityPlugins23SetAtomicRenderCallback"
        "EP8RpAtomicPFS1_S1_E");

// RwFrame::modelling at +0x20 (TERAMATI, RwFrame.h layout
// note); the canonical RwFrame is opaque padding, so the
// matrix is reached by byte offset.
static const RwMatrixTag* ModellingOf(const RwFrame* frame) {
    return reinterpret_cast<const RwMatrixTag*>(
        reinterpret_cast<const uint8*>(frame) + 0x20);
}

RwObject* SetPedAtomicVisibilityCB(RwObject* object,
                                   void* data) {
    // cbz w1: only the low 32 bits of data are tested.
    if (static_cast<uint32>(
            reinterpret_cast<uintptr_t>(data)) == 0)
        object->flags = 0;
    return object;
}

RwFrame* RecurseFrameChildrenVisibilityCB(RwFrame* frame,
                                          void* data) {
    RwFrameForAllObjects(frame, SetPedAtomicVisibilityCB,
                         data);
    // data deliberately not propagated (TERAMATI quirk).
    RwFrameForAllChildren(
        frame, RecurseFrameChildrenVisibilityCB, nullptr);
    return frame;
}

RwObject* CloneAtomicToFrameCB(RwObject* object, void* data) {
    RpAtomic* clone =
        RpAtomicClone(reinterpret_cast<RpAtomic*>(object));
    RpAtomicSetFrame(clone,
                     reinterpret_cast<RwFrame*>(data));
    // pNastyClump loaded after RpAtomicSetFrame (TERAMATI).
    RpClumpAddAtomic(ext_pNastyClump, clone);
    ext_SetAtomicRenderCallback(clone, nullptr);
    return object;
}

RwFrame* RecurseFrameChildrenToCloneCB(RwFrame* frame,
                                       void* data) {
    RwFrame* newFrame = RwFrameCreate();
    RwFrameAddChild(reinterpret_cast<RwFrame*>(data),
                    newFrame);
    RwFrameTransform(newFrame, ModellingOf(frame),
                     rwCOMBINEREPLACE);
    RwFrameForAllObjects(frame, CloneAtomicToFrameCB,
                         newFrame);
    RwFrameForAllChildren(frame,
                          RecurseFrameChildrenToCloneCB,
                          newFrame);
    return newFrame;
}
