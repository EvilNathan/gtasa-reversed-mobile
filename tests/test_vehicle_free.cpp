// Host tests for the Vehicles/Vehicle.cpp free functions
// (VehicleFree, reversed, not device-verified). Weak stubs for
// already-reversed externals, strong inert stubs for the
// not-yet-reversed ones (RwFrameForAllObjects/RwFrameDestroy
// wrapper-known, RwFrameForAllChildren unmapped in the ledger
// at writing). No libc/libm/std::/new/delete/vtable/typeinfo
// stubs: the vehicle/ped vtables are faked by hand below.

#undef NDEBUG
#include "../source/game/Vehicles/VehicleFree.h"

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

static std::vector<std::string> log_;
static void Log(const char* name, const void* a = nullptr,
                long b = 0) {
    char buf[128];
    std::snprintf(buf, sizeof(buf), "%s(%p,%ld)", name, a, b);
    log_.emplace_back(buf);
}
static bool LogEq(std::vector<std::string> want) {
    if (log_ == want)
        return true;
    std::printf("log mismatch:\n got:");
    for (auto& s : log_)
        std::printf(" %s", s.c_str());
    std::printf("\n want:");
    for (auto& s : want)
        std::printf(" %s", s.c_str());
    std::printf("\n");
    return false;
}
static std::string S(const char* name, const void* a,
                     long b = 0) {
    char buf[128];
    std::snprintf(buf, sizeof(buf), "%s(%p,%ld)", name, a, b);
    return buf;
}

// Controllable stub state.
static bool ctlCoop = false;
static int32 ctlAtomicId = 0;
static int32 ctlAtomicId2 = -1; // second GetAtomicId, if >= 0
static int ctlAtomicIdCalls = 0;
static void* ctlModelInfo = nullptr;
static int32 ctlModelInfoIndex = -1;
static unsigned long long ctlHierarchyId = 0;
static void* ctlClone = nullptr;
static void (*ctlOnFlag)(void*) = nullptr;

// ---- weak stubs: reversed externals ----
__attribute__((weak)) bool stubIsCoop()
    asm("_ZN10CGameLogic17IsCoopGameGoingOnEv");
__attribute__((weak)) bool stubIsCoop() {
    Log("IsCoop");
    return ctlCoop;
}
__attribute__((weak)) void stubRegisterKill(const void* ped,
                                            int32 weapon,
                                            bool headShot,
                                            int32 player)
    asm("_ZN7CDarkel20RegisterKillByPlayerEPK4CPed11eWeaponTypebi");
__attribute__((weak)) void stubRegisterKill(const void* ped,
                                            int32 weapon,
                                            bool headShot,
                                            int32 player) {
    CHECK(!headShot);
    CHECK(player == 0);
    Log("RegisterKill", ped, weapon);
}
__attribute__((weak)) void stubWorldRemove(void* entity)
    asm("_ZN6CWorld6RemoveEP7CEntity");
__attribute__((weak)) void stubWorldRemove(void* entity) {
    Log("WorldRemove", entity);
}
__attribute__((weak)) int32 stubGetAtomicId(void* atomic)
    asm("_ZN18CVisibilityPlugins11GetAtomicIdEP8RpAtomic");
__attribute__((weak)) int32 stubGetAtomicId(void* atomic) {
    Log("GetAtomicId", atomic);
    ctlAtomicIdCalls++;
    if (ctlAtomicIdCalls == 2 && ctlAtomicId2 >= 0)
        return ctlAtomicId2;
    return ctlAtomicId;
}
__attribute__((weak)) void* stubGetModelInfo(void* atomic)
    asm("_ZN18CVisibilityPlugins12GetModelInfoEP8RpAtomic");
__attribute__((weak)) void* stubGetModelInfo(void* atomic) {
    Log("GetModelInfo", atomic);
    return ctlModelInfo;
}
__attribute__((weak)) int32 stubGetModelInfoIndex(void* atomic)
    asm("_ZN18CVisibilityPlugins17GetModelInfoIndexEP8RpAtomic");
__attribute__((weak)) int32 stubGetModelInfoIndex(void* atomic) {
    Log("GetModelInfoIndex", atomic);
    return ctlModelInfoIndex;
}
__attribute__((weak)) unsigned long long
stubGetFrameHierarchyId(void* frame)
    asm("_ZN18CVisibilityPlugins19GetFrameHierarchyIdEP7RwFrame");
__attribute__((weak)) unsigned long long
stubGetFrameHierarchyId(void* frame) {
    Log("GetFrameHierarchyId", frame);
    return ctlHierarchyId;
}
__attribute__((weak)) void* stubClumpRemoveAtomic(void* clump,
                                                  void* atomic)
    asm("_Z19RpClumpRemoveAtomicP7RpClumpP8RpAtomic");
__attribute__((weak)) void* stubClumpRemoveAtomic(void* clump,
                                                  void* atomic) {
    Log("ClumpRemoveAtomic", clump);
    Log("ClumpRemoveAtomicArg", atomic);
    return clump;
}
__attribute__((weak)) void stubAtomicDestroy(void* atomic)
    asm("_Z15RpAtomicDestroyP8RpAtomic");
__attribute__((weak)) void stubAtomicDestroy(void* atomic) {
    Log("AtomicDestroy", atomic);
}
__attribute__((weak)) void stubRemoveRef(void* self)
    asm("_ZN14CBaseModelInfo9RemoveRefEv");
__attribute__((weak)) void stubRemoveRef(void* self) {
    Log("RemoveRef", self);
}
__attribute__((weak)) void* stubAtomicClone(void* atomic)
    asm("_Z13RpAtomicCloneP8RpAtomic");
__attribute__((weak)) void* stubAtomicClone(void* atomic) {
    Log("AtomicClone", atomic);
    return ctlClone;
}
__attribute__((weak)) void* stubClumpAddAtomic(void* clump,
                                               void* atomic)
    asm("_Z16RpClumpAddAtomicP7RpClumpP8RpAtomic");
__attribute__((weak)) void* stubClumpAddAtomic(void* clump,
                                               void* atomic) {
    Log("ClumpAddAtomic", clump);
    Log("ClumpAddAtomicArg", atomic);
    return clump;
}
__attribute__((weak)) void* stubAtomicSetFrame(void* atomic,
                                               void* frame)
    asm("_Z16RpAtomicSetFrameP8RpAtomicP7RwFrame");
__attribute__((weak)) void* stubAtomicSetFrame(void* atomic,
                                               void* frame) {
    Log("AtomicSetFrame", atomic);
    Log("AtomicSetFrameArg", frame);
    return atomic;
}

// ---- strong inert stubs: not-yet-reversed externals ----
void* stubForAllObjects(void* frame, void* cb, void* data)
    asm("_Z20RwFrameForAllObjectsP7RwFramePFP8RwObjectS2_PvES3_");
void* stubForAllObjects(void* frame, void* cb, void* data) {
    Log("ForAllObjects", frame);
    Log("ForAllObjectsCb", cb);
    Log("ForAllObjectsData", data);
    return frame;
}
void* stubForAllChildren(void* frame, void* cb, void* data)
    asm("_Z21RwFrameForAllChildrenP7RwFramePFS0_S0_PvES1_");
void* stubForAllChildren(void* frame, void* cb, void* data) {
    Log("ForAllChildren", frame);
    Log("ForAllChildrenCb", cb);
    Log("ForAllChildrenData", data);
    return frame;
}
void stubFrameDestroy(void* frame) asm("_Z14RwFrameDestroyP7RwFrame");
void stubFrameDestroy(void* frame) { Log("FrameDestroy", frame); }

// ---- fakes ----
static void PedFlag(void* self) {
    Log("FlagDestroy", self);
    if (ctlOnFlag)
        ctlOnFlag(self);
}
static void* pedVtable[23] = {};
alignas(16) static char pedBuf[3][64];
static CPed* MakePed(int i) {
    std::memset(pedBuf[i], 0, sizeof(pedBuf[i]));
    *reinterpret_cast<void**>(pedBuf[i]) = pedVtable;
    return reinterpret_cast<CPed*>(pedBuf[i]);
}
static void VehicleDeletingDtor(void* self) {
    Log("VehicleDelete", self);
}
static void* vehicleVtable[2] = {};
alignas(16) static char vehicleBuf[sizeof(CVehicle)];
static CVehicle* MakeVehicle() {
    std::memset(vehicleBuf, 0, sizeof(vehicleBuf));
    *reinterpret_cast<void**>(vehicleBuf) = vehicleVtable;
    return reinterpret_cast<CVehicle*>(vehicleBuf);
}

alignas(16) static char atomicBuf[0xA8];
alignas(16) static char frameBuf[0xC8];
alignas(16) static char clumpBuf[0x60];
alignas(16) static char modelInfoBuf[0x50];
static RpAtomic* MakeAtomic(uint8 type) {
    std::memset(atomicBuf, 0, sizeof(atomicBuf));
    atomicBuf[0] = static_cast<char>(type);
    *reinterpret_cast<void**>(atomicBuf + 8) = frameBuf;
    *reinterpret_cast<void**>(atomicBuf + 0x58) = clumpBuf;
    return reinterpret_cast<RpAtomic*>(atomicBuf);
}
static void SetModelFlags(uint16 flags) {
    std::memset(modelInfoBuf, 0, sizeof(modelInfoBuf));
    *reinterpret_cast<uint16*>(modelInfoBuf + 0x2C) = flags;
    ctlModelInfo = modelInfoBuf;
}
static void ResetCtl() {
    log_.clear();
    ctlCoop = false;
    ctlAtomicId = 0;
    ctlAtomicId2 = -1;
    ctlAtomicIdCalls = 0;
    ctlModelInfo = nullptr;
    ctlModelInfoIndex = -1;
    ctlHierarchyId = 0;
    ctlClone = nullptr;
    ctlOnFlag = nullptr;
}

int main() {
    pedVtable[22] = reinterpret_cast<void*>(&PedFlag);
    vehicleVtable[1] =
        reinterpret_cast<void*>(&VehicleDeletingDtor);

    // DestroyVehicleAndDriverAndPassengers: driver + 2
    // passengers, max=3 with a null third slot.
    {
        ResetCtl();
        CVehicle* v = MakeVehicle();
        v->pDriver = MakePed(0);
        v->pPassengers[0] = MakePed(1);
        v->pPassengers[1] = MakePed(2);
        v->m_nNumPassengers = 1; // bound must ignore this
        v->m_nMaxPassengers = 3;
        DestroyVehicleAndDriverAndPassengers(v);
        CHECK(LogEq({S("IsCoop", nullptr),
                     S("RegisterKill", pedBuf[0], 55),
                     S("FlagDestroy", pedBuf[0]),
                     S("IsCoop", nullptr),
                     S("RegisterKill", pedBuf[1], 55),
                     S("FlagDestroy", pedBuf[1]),
                     S("IsCoop", nullptr),
                     S("RegisterKill", pedBuf[2], 55),
                     S("FlagDestroy", pedBuf[2]),
                     S("WorldRemove", vehicleBuf),
                     S("VehicleDelete", vehicleBuf)}));
    }
    // Coop: no kill registration, still flagged. No driver,
    // max=0: only world-remove + delete.
    {
        ResetCtl();
        ctlCoop = true;
        CVehicle* v = MakeVehicle();
        v->pPassengers[0] = MakePed(0);
        v->m_nMaxPassengers = 1;
        DestroyVehicleAndDriverAndPassengers(v);
        CHECK(LogEq({S("IsCoop", nullptr),
                     S("FlagDestroy", pedBuf[0]),
                     S("WorldRemove", vehicleBuf),
                     S("VehicleDelete", vehicleBuf)}));
        ResetCtl();
        v = MakeVehicle();
        DestroyVehicleAndDriverAndPassengers(v);
        CHECK(LogEq({S("WorldRemove", vehicleBuf),
                     S("VehicleDelete", vehicleBuf)}));
    }
    // Bound reloaded after a non-null passenger: raising max
    // from 1 to 2 inside the first passenger's Flag call makes
    // the loop reach the second passenger.
    {
        ResetCtl();
        CVehicle* v = MakeVehicle();
        v->pPassengers[0] = MakePed(0);
        v->pPassengers[1] = MakePed(1);
        v->m_nMaxPassengers = 1;
        ctlOnFlag = [](void*) {
            reinterpret_cast<CVehicle*>(vehicleBuf)
                ->m_nMaxPassengers = 2;
        };
        DestroyVehicleAndDriverAndPassengers(v);
        CHECK(LogEq({S("IsCoop", nullptr),
                     S("RegisterKill", pedBuf[0], 55),
                     S("FlagDestroy", pedBuf[0]),
                     S("IsCoop", nullptr),
                     S("RegisterKill", pedBuf[1], 55),
                     S("FlagDestroy", pedBuf[1]),
                     S("WorldRemove", vehicleBuf),
                     S("VehicleDelete", vehicleBuf)}));
    }

    // SetVehicleAtomicVisibilityCB (object).
    {
        ResetCtl();
        RpAtomic* a = MakeAtomic(1);
        atomicBuf[2] = 0x7F;
        ctlAtomicId = 0x800; // low 2 bits zero: untouched
        CHECK(SetVehicleAtomicVisibilityCB(
                  reinterpret_cast<RwObject*>(a),
                  reinterpret_cast<void*>(1)) ==
              reinterpret_cast<RwObject*>(a));
        CHECK(static_cast<uint8>(atomicBuf[2]) == 0x7F);
        CHECK(ctlAtomicIdCalls == 1);

        ResetCtl();
        a = MakeAtomic(1);
        atomicBuf[2] = 0x7F;
        ctlAtomicId = 0x801;
        ctlAtomicId2 = 0x802; // second call decides (quirk)
        SetVehicleAtomicVisibilityCB(
            reinterpret_cast<RwObject*>(a),
            reinterpret_cast<void*>(2));
        CHECK(static_cast<uint8>(atomicBuf[2]) == 4);
        CHECK(ctlAtomicIdCalls == 2);

        ResetCtl();
        a = MakeAtomic(1);
        atomicBuf[2] = 0x7F;
        ctlAtomicId = 0x801;
        SetVehicleAtomicVisibilityCB(
            reinterpret_cast<RwObject*>(a),
            reinterpret_cast<void*>(2));
        CHECK(static_cast<uint8>(atomicBuf[2]) == 0);
    }
    // SetVehicleAtomicVisibilityCB (frame): objects then
    // children, frame returned.
    {
        ResetCtl();
        RwFrame* f = reinterpret_cast<RwFrame*>(frameBuf);
        void* data = reinterpret_cast<void*>(2);
        CHECK(SetVehicleAtomicVisibilityCB(f, data) == f);
        CHECK(LogEq(
            {S("ForAllObjects", frameBuf),
             S("ForAllObjectsCb",
               reinterpret_cast<void*>(
                   static_cast<RwObject* (*)(RwObject*, void*)>(
                       &SetVehicleAtomicVisibilityCB))),
             S("ForAllObjectsData", data),
             S("ForAllChildren", frameBuf),
             S("ForAllChildrenCb",
               reinterpret_cast<void*>(
                   static_cast<RwFrame* (*)(RwFrame*, void*)>(
                       &SetVehicleAtomicVisibilityCB))),
             S("ForAllChildrenData", data)}));
    }

    // SetCompAlphaCB: alpha byte only, low byte of data.
    {
        alignas(16) char mat[0x28];
        std::memset(mat, 0xAA, sizeof(mat));
        CHECK(SetCompAlphaCB(reinterpret_cast<RpMaterial*>(mat),
                             reinterpret_cast<void*>(0x1C8)) ==
              reinterpret_cast<RpMaterial*>(mat));
        CHECK(static_cast<uint8>(mat[0x0B]) == 0xC8);
        CHECK(static_cast<uint8>(mat[0x08]) == 0xAA);
        CHECK(static_cast<uint8>(mat[0x0A]) == 0xAA);
    }

    // RemoveUpgradeCB.
    {
        ResetCtl();
        RpAtomic* a = MakeAtomic(1);
        ctlAtomicId = 0x001; // no 0x800: spared, no model lookup
        CHECK(RemoveUpgradeCB(a, reinterpret_cast<void*>(3)) == a);
        CHECK(LogEq({S("GetAtomicId", atomicBuf)}));

        ResetCtl();
        a = MakeAtomic(1);
        ctlAtomicId = 0x800;
        SetModelFlags(0x100 | (3 << 10)); // bit 0x100 spares it
        CHECK(RemoveUpgradeCB(a, reinterpret_cast<void*>(3)) == a);
        CHECK(LogEq({S("GetAtomicId", atomicBuf),
                     S("GetModelInfo", atomicBuf)}));

        ResetCtl();
        a = MakeAtomic(1);
        ctlAtomicId = 0x800;
        SetModelFlags(4 << 10); // upgrade 4 != data 3
        CHECK(RemoveUpgradeCB(a, reinterpret_cast<void*>(3)) == a);
        CHECK(LogEq({S("GetAtomicId", atomicBuf),
                     S("GetModelInfo", atomicBuf)}));

        ResetCtl();
        a = MakeAtomic(1);
        ctlAtomicId = 0x800;
        SetModelFlags(3 << 10);
        CHECK(RemoveUpgradeCB(a, reinterpret_cast<void*>(3)) == a);
        CHECK(LogEq({S("GetAtomicId", atomicBuf),
                     S("GetModelInfo", atomicBuf),
                     S("GetModelInfo", atomicBuf),
                     S("ClumpRemoveAtomic", clumpBuf),
                     S("ClumpRemoveAtomicArg", atomicBuf),
                     S("AtomicDestroy", atomicBuf),
                     S("FrameDestroy", frameBuf),
                     S("RemoveRef", modelInfoBuf)}));
    }

    // FindUpgradeCB.
    {
        struct Assoc {
            int32 upgrade;
            void* found;
        };
        ResetCtl();
        RpAtomic* a = MakeAtomic(1);
        ctlAtomicId = 0x001;
        Assoc assoc{3, nullptr};
        CHECK(FindUpgradeCB(a, &assoc) == a);
        CHECK(assoc.found == nullptr);

        ResetCtl();
        a = MakeAtomic(1);
        ctlAtomicId = 0x800;
        SetModelFlags(0x100 | (3 << 10)); // no 0x100 check here
        assoc = {3, nullptr};
        CHECK(FindUpgradeCB(a, &assoc) == nullptr);
        CHECK(assoc.found == atomicBuf);

        ResetCtl();
        a = MakeAtomic(1);
        ctlAtomicId = 0x800;
        SetModelFlags(4 << 10);
        assoc = {3, nullptr};
        CHECK(FindUpgradeCB(a, &assoc) == a);
        CHECK(assoc.found == nullptr);
    }

    // RemoveObjectsCB (object).
    {
        ResetCtl();
        RpAtomic* a = MakeAtomic(2); // not an atomic: untouched
        int32 stored = -7;
        CHECK(RemoveObjectsCB(reinterpret_cast<RwObject*>(a),
                              &stored) ==
              reinterpret_cast<RwObject*>(a));
        CHECK(stored == -7);
        CHECK(log_.empty());

        ResetCtl();
        a = MakeAtomic(1);
        ctlAtomicId = 0x801; // upgrade atomic: id stored, spared
        stored = -7;
        RemoveObjectsCB(reinterpret_cast<RwObject*>(a), &stored);
        CHECK(stored == 0x801);
        CHECK(LogEq({S("GetAtomicId", atomicBuf)}));

        ResetCtl();
        a = MakeAtomic(1);
        ctlAtomicId = 0x001;
        SetModelFlags(0);
        ctlHierarchyId = 5; // frame kept
        stored = -7;
        CHECK(RemoveObjectsCB(reinterpret_cast<RwObject*>(a),
                              &stored) ==
              reinterpret_cast<RwObject*>(a));
        CHECK(stored == 0x001);
        CHECK(LogEq({S("GetAtomicId", atomicBuf),
                     S("GetModelInfo", atomicBuf),
                     S("ClumpRemoveAtomic", clumpBuf),
                     S("ClumpRemoveAtomicArg", atomicBuf),
                     S("AtomicDestroy", atomicBuf),
                     S("GetFrameHierarchyId", frameBuf),
                     S("RemoveRef", modelInfoBuf)}));

        ResetCtl();
        a = MakeAtomic(1);
        ctlAtomicId = 0x001;
        ctlModelInfo = nullptr; // no RemoveRef
        ctlHierarchyId = 0;     // frame destroyed
        RemoveObjectsCB(reinterpret_cast<RwObject*>(a), &stored);
        CHECK(LogEq({S("GetAtomicId", atomicBuf),
                     S("GetModelInfo", atomicBuf),
                     S("ClumpRemoveAtomic", clumpBuf),
                     S("ClumpRemoveAtomicArg", atomicBuf),
                     S("AtomicDestroy", atomicBuf),
                     S("GetFrameHierarchyId", frameBuf),
                     S("FrameDestroy", frameBuf)}));
    }
    // RemoveObjectsCB (frame).
    {
        ResetCtl();
        RwFrame* f = reinterpret_cast<RwFrame*>(frameBuf);
        int32 stored = 0;
        CHECK(RemoveObjectsCB(f, &stored) == f);
        CHECK(LogEq(
            {S("ForAllObjects", frameBuf),
             S("ForAllObjectsCb",
               reinterpret_cast<void*>(
                   static_cast<RwObject* (*)(RwObject*, void*)>(
                       &RemoveObjectsCB))),
             S("ForAllObjectsData", &stored),
             S("ForAllChildren", frameBuf),
             S("ForAllChildrenCb",
               reinterpret_cast<void*>(
                   static_cast<RwFrame* (*)(RwFrame*, void*)>(
                       &RemoveObjectsCB))),
             S("ForAllChildrenData", &stored)}));
    }

    // CopyObjectsCB. gpClumpToAddTo is file-static and its
    // setter is in Vehicle.cpp's TU, so here it is still the
    // initial nullptr (integration note in VehicleFree.cpp).
    {
        ResetCtl();
        RpAtomic* a = MakeAtomic(2);
        CHECK(CopyObjectsCB(reinterpret_cast<RwObject*>(a),
                            frameBuf) ==
              reinterpret_cast<RwObject*>(a));
        CHECK(log_.empty());

        ResetCtl();
        a = MakeAtomic(1);
        alignas(16) static char cloneBuf[0xA8];
        ctlClone = cloneBuf;
        CHECK(CopyObjectsCB(reinterpret_cast<RwObject*>(a),
                            frameBuf) ==
              reinterpret_cast<RwObject*>(a));
        CHECK(LogEq({S("AtomicClone", atomicBuf),
                     S("ClumpAddAtomic", nullptr),
                     S("ClumpAddAtomicArg", cloneBuf),
                     S("AtomicSetFrame", cloneBuf),
                     S("AtomicSetFrameArg", frameBuf)}));
    }

    // FindReplacementUpgradeCB.
    {
        struct Assoc {
            int32 upgrade;
            void* found;
        };
        ResetCtl();
        RpAtomic* a = MakeAtomic(2);
        Assoc assoc{9, nullptr};
        CHECK(FindReplacementUpgradeCB(
                  reinterpret_cast<RwObject*>(a), &assoc) ==
              reinterpret_cast<RwObject*>(a));
        CHECK(log_.empty());

        ResetCtl();
        a = MakeAtomic(1);
        ctlAtomicId = 0x800; // upgrade atomic: skipped
        assoc = {9, nullptr};
        CHECK(FindReplacementUpgradeCB(
                  reinterpret_cast<RwObject*>(a), &assoc) ==
              reinterpret_cast<RwObject*>(a));
        CHECK(assoc.found == nullptr);
        CHECK(LogEq({S("GetAtomicId", atomicBuf)}));

        ResetCtl();
        a = MakeAtomic(1);
        ctlAtomicId = 0x001;
        ctlModelInfoIndex = -1;
        assoc = {9, nullptr};
        CHECK(FindReplacementUpgradeCB(
                  reinterpret_cast<RwObject*>(a), &assoc) ==
              reinterpret_cast<RwObject*>(a));
        CHECK(assoc.found == nullptr);

        ResetCtl();
        a = MakeAtomic(1);
        ctlAtomicId = 0x001;
        ctlModelInfoIndex = 411;
        assoc = {9, nullptr};
        CHECK(FindReplacementUpgradeCB(
                  reinterpret_cast<RwObject*>(a), &assoc) ==
              nullptr);
        CHECK(assoc.found == atomicBuf);
    }

    // RemoveAllUpgradesCB: no frame destroy (quirk).
    {
        ResetCtl();
        RpAtomic* a = MakeAtomic(1);
        ctlModelInfo = nullptr;
        CHECK(RemoveAllUpgradesCB(a, nullptr) == a);
        CHECK(LogEq({S("GetModelInfo", atomicBuf)}));

        ResetCtl();
        a = MakeAtomic(1);
        SetModelFlags(0);
        CHECK(RemoveAllUpgradesCB(a, nullptr) == a);
        CHECK(LogEq({S("GetModelInfo", atomicBuf),
                     S("ClumpRemoveAtomic", clumpBuf),
                     S("ClumpRemoveAtomicArg", atomicBuf),
                     S("AtomicDestroy", atomicBuf),
                     S("RemoveRef", modelInfoBuf)}));
    }

    if (failures)
        std::printf("%d failures\n", failures);
    else
        std::printf("all vehicle_free tests passed\n");
    return failures != 0;
}
