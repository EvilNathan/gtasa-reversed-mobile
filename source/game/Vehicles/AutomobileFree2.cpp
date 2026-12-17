// AutomobileFree2 — see AutomobileFree2.h for scope/status.
// Bodies follow the arm64 disassembly of the locked target.
// Status: reversed, NOT verified.
#include "AutomobileFree2.h"

// RpMatFXMaterialSetEffects (0x25AB9C, reversed in
// Renderer/RpMatFx.cpp). VehicleModelInfo.h declares it
// extern "C" with an int32 effects argument, which does not
// match the locked build's C++ symbol
// _Z25RpMatFXMaterialSetEffectsP10RpMaterial20RpMatFXMaterialFlags
// (TERAMATI via PLT/GOT relocation at DisableMatFx's call), so
// it is declared here with the original enum type instead.
enum RpMatFXMaterialFlags : int32;
RpMaterial* RpMatFXMaterialSetEffects(RpMaterial* material,
                                      RpMatFXMaterialFlags effects);

// 0x66E4F0: ldrb w8, [x0, #0x2]; tbz w8, #2, ret;
// str x0, [x1]; ret. RwObject stays incomplete (canonical
// headers only forward-declare it), so the flags byte is
// reached by raw offset, as in Automobile.cpp's call sites.
RwObject* GetCurrentAtomicObjectCB(RwObject* object, void* data) {
    if ((reinterpret_cast<const uint8*>(object)[2] & 0x04) != 0)
        *static_cast<RwObject**>(data) = object;
    return object;
}

// 0x673B6C: RpMatFXMaterialSetEffects(material, 0) with the
// result discarded; returns material. data is never read.
RpMaterial* DisableMatFx(RpMaterial* material, void* /*data*/) {
    RpMatFXMaterialSetEffects(
        material, static_cast<RpMatFXMaterialFlags>(0));
    return material;
}
