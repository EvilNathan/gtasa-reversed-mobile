#include "VehicleFree.h"

#include <cstddef>
#include <cstdint>

// VehicleFree — reimplemented from the arm64 disassembly of the
// locked target build (SHA-256 12527bfd...c6af11), functions at
// 0x6A9220, 0x6AC20C, 0x6AC258, 0x6ADB20 and
// 0x6B0CC8..0x6B0F7C. Status: reversed, NOT yet verified on
// device. Claims are TERAMATI unless marked INFERENSI / BELUM
// TERBUKTI. Quirks are kept as-is and noted where they look
// like original bugs.
//
// CVehicle / CEntity / CBaseModelInfo / RpAtomic / RwFrame /
// RpClump come from the canonical Vehicle.h chain. The partial
// CVisibilityPlugins in ModelInfo/ClumpModelInfo.h only declares
// GetFrameHierarchyId, so the other three visibility getters are
// reached through asm-labelled declarations (same practice as
// Vehicle.cpp); CGameLogic / CDarkel / CWorld are declared
// minimally with their original mangled names rather than
// including their headers next to Vehicle.h (dedupe is the
// coordinator's).

class CGameLogic {
public:
    static bool IsCoopGameGoingOn(); // 0x3CE920
};

class CDarkel {
public:
    static void RegisterKillByPlayer(const CPed* ped,
                                     eWeaponType weapon,
                                     bool headShot,
                                     int32 player); // 0x3C908C
};

class CWorld {
public:
    static void Remove(CEntity* entity); // 0x5073A0
};

int32 VisibilityGetAtomicId(RpAtomic* atomic)
    asm("_ZN18CVisibilityPlugins11GetAtomicIdEP8RpAtomic");
CBaseModelInfo* VisibilityGetModelInfo(RpAtomic* atomic)
    asm("_ZN18CVisibilityPlugins12GetModelInfoEP8RpAtomic");
int32 VisibilityGetModelInfoIndex(RpAtomic* atomic)
    asm("_ZN18CVisibilityPlugins17GetModelInfoIndexEP8RpAtomic");

namespace {

// DWARF RwObject (batype.h), size 0x10.
struct RwObjectView {
    uint8 type;         // 0x00
    uint8 subType;      // 0x01
    uint8 flags;        // 0x02
    uint8 privateFlags; // 0x03
    uint32 pad04;       // 0x04
    void* parent;       // 0x08 (the frame, for atomics)
};
VALIDATE_SIZE(RwObjectView, 0x10);
VALIDATE_OFFSET(RwObjectView, type, 0x00);
VALIDATE_OFFSET(RwObjectView, flags, 0x02);
VALIDATE_OFFSET(RwObjectView, parent, 0x08);

// DWARF RpAtomic (baclump.h), size 0xA8; only the object head
// and clump are touched here. Canonical RpAtomic (RpAnimBlend.h)
// is padding-only, hence this view.
struct RpAtomicView {
    RwObjectView object; // 0x00
    uint8 pad10[0x48];   // 0x10..0x57
    RpClump* clump;      // 0x58
};
VALIDATE_OFFSET(RpAtomicView, object, 0x00);
VALIDATE_OFFSET(RpAtomicView, clump, 0x58);

// DWARF RpMaterial (bamateri.h), size 0x28; only colour is
// touched here (alpha is colour's top byte, +0x0B).
struct RpMaterialView {
    void* texture; // 0x00
    RwRGBA color;  // 0x08
};
VALIDATE_OFFSET(RpMaterialView, color, 0x08);

template <typename T>
T& At(void* p, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<char*>(p) + off);
}

// The {upgrade, found} search record behind FindUpgradeCB /
// FindReplacementUpgradeCB (DWARF local pAssoc; the record type
// name is BELUM TERBUKTI, layout TERAMATI: int32 at +0x00,
// pointer at +0x08; same layout as Vehicle.cpp's CompSearch).
struct UpgradeAssoc {
    int32 upgrade; // 0x00
    void* found;   // 0x08
};
VALIDATE_SIZE(UpgradeAssoc, 0x10);
VALIDATE_OFFSET(UpgradeAssoc, upgrade, 0x00);
VALIDATE_OFFSET(UpgradeAssoc, found, 0x08);

// File-static in the original (_ZL14gpClumpToAddTo @ 0xCB3308).
// Set by CVehicle::RemoveReplacementUpgrade before it walks the
// model frame with CopyObjectsCB (TERAMATI store at 0x6B0C98;
// that store is missing from the canonical Vehicle.cpp —
// integration note for the coordinator, who must also share
// this static with the setter, e.g. by merging this TU).
} // namespace

// `used`: the setter lives in Vehicle.cpp's TU until the
// coordinator merges them, so -O2 would otherwise fold this
// to nullptr and drop the symbol.
static RpClump* gpClumpToAddTo __attribute__((used));

// 0x6A9220. Weapon 55 is TERAMATI (mov w1, #0x37); its enum
// name is BELUM TERBUKTI. The ped slot is reloaded for every
// use (TERAMATI), so a slot cleared by RegisterKillByPlayer
// would be dereferenced null by the virtual call — quirk kept.
// The passenger bound is m_nMaxPassengers (0x5EC), not
// m_nNumPassengers, and is only reloaded after a non-null
// passenger (TERAMATI 0x6A92AC); a bound above 8 reads past
// pPassengers — quirk kept. FlagToDestroyWhenNextProcessed is
// vtable slot 22 (+0xB0, TERAMATI; CPed overrides it, reached
// here through the canonical CEntity declaration since CPed is
// incomplete in Vehicle.h). The tail is the deleting
// destructor (vtable slot 1, +0x08), i.e. `delete`.
void DestroyVehicleAndDriverAndPassengers(CVehicle* pVehicle) {
    auto destroyPed = [](CPed** slot) {
        if (!CGameLogic::IsCoopGameGoingOn())
            CDarkel::RegisterKillByPlayer(
                *slot, static_cast<eWeaponType>(55), false, 0);
        reinterpret_cast<CEntity*>(*slot)
            ->FlagToDestroyWhenNextProcessed();
    };
    if (pVehicle->pDriver)
        destroyPed(&pVehicle->pDriver);
    uint8 maxPassengers = pVehicle->m_nMaxPassengers;
    for (int32 i = 0; i < maxPassengers; ++i) {
        if (pVehicle->pPassengers[i]) {
            destroyPed(&pVehicle->pPassengers[i]);
            maxPassengers = pVehicle->m_nMaxPassengers;
        }
    }
    CWorld::Remove(pVehicle);
    delete pVehicle;
}

// 0x6AC20C. GetAtomicId is called twice on the non-trivial
// path (TERAMATI, quirk kept); the whole flags byte is
// overwritten with 4 or 0, other flag bits are not preserved.
// `data` is compared as a full pointer value against the
// zero-extended low 2 bits of the id (TERAMATI cmp x8, x20).
RwObject* SetVehicleAtomicVisibilityCB(RwObject* pObject,
                                       void* data) {
    RpAtomic* pAtomic = reinterpret_cast<RpAtomic*>(pObject);
    if ((VisibilityGetAtomicId(pAtomic) & 0x3) == 0)
        return pObject;
    const int32 id = VisibilityGetAtomicId(pAtomic);
    At<RwObjectView>(pObject, 0).flags =
        static_cast<uintptr_t>(id & 0x3) ==
                reinterpret_cast<uintptr_t>(data)
            ? 4
            : 0;
    return pObject;
}

// 0x6AC258. Both walk results are discarded; the frame itself
// is returned (TERAMATI).
RwFrame* SetVehicleAtomicVisibilityCB(RwFrame* pFrame,
                                      void* data) {
    RwFrameForAllObjects(pFrame, &SetVehicleAtomicVisibilityCB,
                         data);
    RwFrameForAllChildren(pFrame, &SetVehicleAtomicVisibilityCB,
                          data);
    return pFrame;
}

// 0x6ADB20. Two instructions: colour alpha = low byte of the
// data pointer value; the material is returned unchanged.
RpMaterial* SetCompAlphaCB(RpMaterial* pMaterial, void* pData) {
    At<RpMaterialView>(pMaterial, 0).color.alpha =
        static_cast<uint8>(reinterpret_cast<uintptr_t>(pData));
    return pMaterial;
}

// 0x6B0CC8. Only atomics with id bit 0x800 are considered.
// The model-info flags (CBaseModelInfo::m_flags, +0x2C) are
// dereferenced with no null check on the first GetModelInfo
// (TERAMATI, quirk kept); bit 0x100 in those flags spares the
// atomic, bits 10..14 are the upgrade index compared against
// the full `data` pointer value. GetModelInfo is called a
// second time for the RemoveRef (TERAMATI, quirk kept), and
// that second result is null-checked. The destroyed atomic is
// still returned (TERAMATI).
RpAtomic* RemoveUpgradeCB(RpAtomic* pAtomic, void* data) {
    if (!(VisibilityGetAtomicId(pAtomic) & 0x800))
        return pAtomic;
    CBaseModelInfo* pUpgradeInfo =
        VisibilityGetModelInfo(pAtomic);
    const uint16 flags = pUpgradeInfo->m_flags;
    if (flags & 0x100)
        return pAtomic;
    if (static_cast<uintptr_t>((flags >> 10) & 0x1F) !=
        reinterpret_cast<uintptr_t>(data))
        return pAtomic;
    CBaseModelInfo* pModel = VisibilityGetModelInfo(pAtomic);
    RwFrame* pFrame =
        static_cast<RwFrame*>(At<RpAtomicView>(pAtomic, 0)
                                  .object.parent);
    RpClumpRemoveAtomic(At<RpAtomicView>(pAtomic, 0).clump,
                        pAtomic);
    RpAtomicDestroy(pAtomic);
    RwFrameDestroy(pFrame);
    if (pModel)
        pModel->RemoveRef();
    return pAtomic;
}

// 0x6B0D54. Unlike RemoveUpgradeCB there is no flags bit 0x100
// check here (TERAMATI); the upgrade index is
// (m_flags & 0x7C00) >> 10, again dereferenced with no null
// check on the model info (quirk kept).
RpAtomic* FindUpgradeCB(RpAtomic* pAtomic, void* data) {
    if (!(VisibilityGetAtomicId(pAtomic) & 0x800))
        return pAtomic;
    UpgradeAssoc* pAssoc = static_cast<UpgradeAssoc*>(data);
    CBaseModelInfo* pUpgradeInfo =
        VisibilityGetModelInfo(pAtomic);
    const int32 upgrade = (pUpgradeInfo->m_flags & 0x7C00) >> 10;
    if (pAssoc->upgrade == upgrade) {
        pAssoc->found = pAtomic;
        return nullptr;
    }
    return pAtomic;
}

// 0x6B0DA4. Only type-1 objects (atomics) are touched; the id
// is stored through pData even when bit 0x800 then spares the
// atomic (TERAMATI). The frame is destroyed only when its
// hierarchy id is 0. The destroyed object is still returned.
RwObject* RemoveObjectsCB(RwObject* pObject, void* pData) {
    if (At<RwObjectView>(pObject, 0).type != 1)
        return pObject;
    RpAtomic* pAtomic = reinterpret_cast<RpAtomic*>(pObject);
    const int32 id = VisibilityGetAtomicId(pAtomic);
    *static_cast<int32*>(pData) = id;
    if (id & 0x800)
        return pObject;
    CBaseModelInfo* pModel = VisibilityGetModelInfo(pAtomic);
    RwFrame* pFrame =
        static_cast<RwFrame*>(At<RpAtomicView>(pAtomic, 0)
                                  .object.parent);
    RpClumpRemoveAtomic(At<RpAtomicView>(pAtomic, 0).clump,
                        pAtomic);
    RpAtomicDestroy(pAtomic);
    if (!CVisibilityPlugins::GetFrameHierarchyId(pFrame))
        RwFrameDestroy(pFrame);
    if (pModel)
        pModel->RemoveRef();
    return pObject;
}

// 0x6B0E34. Both walk results are discarded; the frame itself
// is returned (TERAMATI).
RwFrame* RemoveObjectsCB(RwFrame* pFrame, void* pData) {
    RwFrameForAllObjects(pFrame, &RemoveObjectsCB, pData);
    RwFrameForAllChildren(pFrame, &RemoveObjectsCB, pData);
    return pFrame;
}

// 0x6B0E7C. Only type-1 objects are cloned; the clone goes to
// gpClumpToAddTo (whatever the caller last stored there, with
// no null check — quirk kept) and onto frame pData. The
// original object is returned.
RwObject* CopyObjectsCB(RwObject* pObject, void* pData) {
    if (At<RwObjectView>(pObject, 0).type != 1)
        return pObject;
    RpAtomic* pAtomic =
        RpAtomicClone(reinterpret_cast<RpAtomic*>(pObject));
    RpClumpAddAtomic(gpClumpToAddTo, pAtomic);
    RpAtomicSetFrame(pAtomic, static_cast<RwFrame*>(pData));
    return pObject;
}

// 0x6B0EE0. First type-1 object without id bit 0x800 whose
// model-info index is not -1 wins; the assoc's upgrade field
// is never read here (TERAMATI).
RwObject* FindReplacementUpgradeCB(RwObject* pObject,
                                   void* data) {
    if (At<RwObjectView>(pObject, 0).type != 1)
        return pObject;
    RpAtomic* pAtomic = reinterpret_cast<RpAtomic*>(pObject);
    if (VisibilityGetAtomicId(pAtomic) & 0x800)
        return pObject;
    if (VisibilityGetModelInfoIndex(pAtomic) == -1)
        return pObject;
    UpgradeAssoc* pAssoc = static_cast<UpgradeAssoc*>(data);
    pAssoc->found = pObject;
    return nullptr;
}

// 0x6B0F34. No id check at all here, and unlike
// RemoveUpgradeCB/RemoveObjectsCB the atomic's frame is NOT
// destroyed (TERAMATI, quirk kept). pData is ignored.
RpAtomic* RemoveAllUpgradesCB(RpAtomic* pAtomic, void* pData) {
    (void)pData;
    CBaseModelInfo* pModel = VisibilityGetModelInfo(pAtomic);
    if (pModel) {
        RpClumpRemoveAtomic(At<RpAtomicView>(pAtomic, 0).clump,
                            pAtomic);
        RpAtomicDestroy(pAtomic);
        pModel->RemoveRef();
    }
    return pAtomic;
}
