// The 4 free functions of Core/Entity.cpp, reimplemented from
// the arm64 disassembly at 0x4CBD70, 0x4CE0A4, 0x4CE0E4 and
// 0x4CEF04 of the locked target build (see EntityFree.h).
// Status: reversed, NOT yet verified on device.
#include "EntityFree.h"

#include "Timer.h" // CTimer::ms_fTimeStep

// External dependencies, declared minimally with their
// original mangled names/addresses (TERAMATI via PLT) for
// dedupe when their headers are included here instead.
// RpMaterialUVAnim* signatures match Animation/RpUvAnim.h
// (RwBool is int32 there); Is*PointerValid return bool
// (DWARF TERAMATI for all five).
using RwBool = int32;
RwBool RpMaterialUVAnimExists(const RpMaterial* material); // 0x25F9B8
RpMaterial* RpMaterialUVAnimAddAnimTime(RpMaterial* material,
                                        float deltaTime); // 0x25F840
RpMaterial* RpMaterialUVAnimApplyUpdate(RpMaterial* material); // 0x25F2FC

struct RpGeometry; // RenderWare, incomplete here (size 0xA8)
RpGeometry* RpGeometryForAllMaterials(
    RpGeometry* geometry, RpMaterial* (*cb)(RpMaterial*, void*),
    void* data); // 0x2BCE78

class CBuilding;
class CVehicle;
class CPed;
class CObject;
class CDummy;
bool IsBuildingPointerValid(CBuilding* building); // 0x33AC18
bool IsVehiclePointerValid(CVehicle* vehicle);    // 0x6A92E4
bool IsPedPointerValid(CPed* ped);                // 0x59DE5C
bool IsObjectPointerValid(CObject* object);       // 0x53F4B4
bool IsDummyPointerValid(CDummy* dummy);          // 0x4CA5E0

namespace {
// Offset views for the RenderWare layouts touched here
// (TERAMATI; canonical definitions in Peds/ClothesBuilder.h,
// not included to avoid its RpAtomic/RpMaterial definitions
// colliding with the incomplete declarations above).
struct RpMaterialAlphaView {
    uint8 pad00[0x0B];
    uint8 alpha; // 0x0B (color.a)
};
VALIDATE_OFFSET(RpMaterialAlphaView, alpha, 0x0B);

struct RpGeometryFlagsView {
    uint8 pad00[0x10];
    uint32 flags; // 0x10
};
VALIDATE_OFFSET(RpGeometryFlagsView, flags, 0x10);

struct RpAtomicGeometryView {
    uint8 pad00[0x30];
    RpGeometry* geometry; // 0x30
};
VALIDATE_OFFSET(RpAtomicGeometryView, geometry, 0x30);
} // namespace

// 0x4CBD70. `data` unused; callee results discarded.
RpMaterial* MaterialUpdateUVAnimCB(RpMaterial* material, void*) {
    if (RpMaterialUVAnimExists(material)) {
        RpMaterialUVAnimAddAnimTime(material,
                                    CTimer::ms_fTimeStep / 50.0f);
        RpMaterialUVAnimApplyUpdate(material);
    }
    return material;
}

// 0x4CEF04, file-static in the original; asm label keeps the
// _ZL mangling with global binding (see header note).
RpMaterial* SetCompAlphaCB(RpMaterial* material, void* data)
    asm("_ZL14SetCompAlphaCBP10RpMaterialPv");
RpMaterial* SetCompAlphaCB(RpMaterial* material, void* data) {
    reinterpret_cast<RpMaterialAlphaView*>(material)->alpha =
        static_cast<uint8>(reinterpret_cast<intptr_t>(data));
    return material;
}

// 0x4CE0A4, file-static in the original; asm label as above.
// The int32 truncation + sign extension of `data` is the
// original's sxtw, kept verbatim.
RpAtomic* SetAtomicAlpha(RpAtomic* atomic, void* data)
    asm("_ZL14SetAtomicAlphaP8RpAtomicPv");
RpAtomic* SetAtomicAlpha(RpAtomic* atomic, void* data) {
    RpGeometry* geometry =
        reinterpret_cast<RpAtomicGeometryView*>(atomic)->geometry;
    reinterpret_cast<RpGeometryFlagsView*>(geometry)->flags |= 0x40;
    RpGeometryForAllMaterials(
        geometry, SetCompAlphaCB,
        reinterpret_cast<void*>(static_cast<intptr_t>(
            static_cast<int32>(reinterpret_cast<intptr_t>(data)))));
    return atomic;
}

// 0x4CE0E4. Switch on the type bits only; type 6 is valid
// unchecked, 0/7 and nullptr are not (see header note).
bool IsEntityPointerValid(CEntity* entity) {
    if (!entity)
        return false;
    switch (entity->m_info.nType) {
    case 1:
        return IsBuildingPointerValid(
            reinterpret_cast<CBuilding*>(entity));
    case 2:
        return IsVehiclePointerValid(
            reinterpret_cast<CVehicle*>(entity));
    case 3:
        return IsPedPointerValid(reinterpret_cast<CPed*>(entity));
    case 4:
        return IsObjectPointerValid(
            reinterpret_cast<CObject*>(entity));
    case 5:
        return IsDummyPointerValid(reinterpret_cast<CDummy*>(entity));
    case 6:
        return true;
    default:
        return false;
    }
}
