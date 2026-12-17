// Host tests for the Core/Entity.cpp free functions
// (EntityFree, reversed, not device-verified). Weak
// out-of-line stubs for the external callees
// (RpMaterialUVAnim*, RpGeometryForAllMaterials, the five
// Is*PointerValid helpers); storage defined here for
// CTimer::ms_fTimeStep. The two file-static functions are
// externed through their _ZL asm labels. No libc/libm/std::
// stubs. CEntity/RpMaterial/RpAtomic/RpGeometry instances are
// raw zeroed buffers at the TERAMATI layouts (m_info +0x5A,
// color.a +0x0B, geometry +0x30, flags +0x10); no ctor runs.

#undef NDEBUG
#include "../source/game/Core/EntityFree.h"

#include <cstdint>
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

// ---- file-static functions under test (asm labels) ----
RpMaterial* SetCompAlphaCB(RpMaterial* material, void* data)
    asm("_ZL14SetCompAlphaCBP10RpMaterialPv");
RpAtomic* SetAtomicAlpha(RpAtomic* atomic, void* data)
    asm("_ZL14SetAtomicAlphaP8RpAtomicPv");

// ---- external storage (data symbol, defined here) ----
float stubTimeStep asm("_ZN6CTimer12ms_fTimeStepE") = 0.0f;

// ---- weak stubs: external callees ----
static std::vector<std::string> log_;
static int32 stubUvExists;
static float stubDelta;
static RpMaterial* stubApplyReturn;
static void* stubForAllGeometry;
static RpMaterial* (*stubForAllCb)(RpMaterial*, void*);
static void* stubForAllData;
static uint32 stubFlagsAtCall;
static RpMaterial* stubCbMaterials[2];
static bool stubValidReturn;
static void* stubValidPtr;

__attribute__((weak)) int32 RpMaterialUVAnimExists(const RpMaterial*) {
    log_.push_back("exists");
    return stubUvExists;
}
__attribute__((weak)) RpMaterial* RpMaterialUVAnimAddAnimTime(
    RpMaterial* material, float deltaTime) {
    log_.push_back("add");
    stubDelta = deltaTime;
    return material;
}
__attribute__((weak)) RpMaterial* RpMaterialUVAnimApplyUpdate(
    RpMaterial*) {
    log_.push_back("apply");
    return stubApplyReturn;
}

struct RpGeometry;
__attribute__((weak)) RpGeometry* RpGeometryForAllMaterials(
    RpGeometry* geometry, RpMaterial* (*cb)(RpMaterial*, void*),
    void* data) {
    log_.push_back("forall");
    stubForAllGeometry = geometry;
    stubForAllCb = cb;
    stubForAllData = data;
    // Flags must already carry 0x40 when the callback runs.
    std::memcpy(&stubFlagsAtCall,
                reinterpret_cast<char*>(geometry) + 0x10, 4);
    for (RpMaterial* material : stubCbMaterials)
        if (material)
            cb(material, data);
    return nullptr; // result must be ignored by the caller
}

class CBuilding;
class CVehicle;
class CPed;
class CObject;
class CDummy;
#define VALID_STUB(Name, Type)                                     \
    __attribute__((weak)) bool Name(Type* p) {                     \
        log_.push_back(#Name);                                     \
        stubValidPtr = p;                                          \
        return stubValidReturn;                                    \
    }
VALID_STUB(IsBuildingPointerValid, CBuilding)
VALID_STUB(IsVehiclePointerValid, CVehicle)
VALID_STUB(IsPedPointerValid, CPed)
VALID_STUB(IsObjectPointerValid, CObject)
VALID_STUB(IsDummyPointerValid, CDummy)
#undef VALID_STUB

static void Reset() {
    log_.clear();
    stubUvExists = 0;
    stubDelta = -1.0f;
    stubApplyReturn = nullptr;
    stubForAllGeometry = nullptr;
    stubForAllCb = nullptr;
    stubForAllData = nullptr;
    stubFlagsAtCall = 0;
    stubCbMaterials[0] = stubCbMaterials[1] = nullptr;
    stubValidReturn = false;
    stubValidPtr = nullptr;
    stubTimeStep = 0.0f;
}

int main() {
    alignas(8) unsigned char matBuf[0x28];
    alignas(8) unsigned char matBuf2[0x28];
    alignas(8) unsigned char atomicBuf[0xA8];
    alignas(8) unsigned char geoBuf[0xA8];
    alignas(8) unsigned char entityBuf[0x60];
    auto* material = reinterpret_cast<RpMaterial*>(matBuf);
    auto* material2 = reinterpret_cast<RpMaterial*>(matBuf2);
    auto* atomic = reinterpret_cast<RpAtomic*>(atomicBuf);
    auto* entity = reinterpret_cast<CEntity*>(entityBuf);
    auto SetEntityInfo = [&](uint8 type, uint8 status) {
        std::memset(entityBuf, 0, sizeof(entityBuf));
        entityBuf[0x5A] = static_cast<uint8>(type | (status << 3));
    };

    // MaterialUpdateUVAnimCB: no UV anim -> nothing else runs,
    // material returned, data ignored.
    Reset();
    std::memset(matBuf, 0xEE, sizeof(matBuf));
    CHECK(MaterialUpdateUVAnimCB(material, reinterpret_cast<void*>(
                                              uintptr_t{0x1234})) ==
          material);
    CHECK(log_.size() == 1 && log_[0] == "exists");

    // Exists (any nonzero RwBool): add ms_fTimeStep/50 then
    // apply, in order; apply's return value is discarded.
    Reset();
    stubUvExists = 2;
    stubTimeStep = 100.0f;
    stubApplyReturn = material2;
    CHECK(MaterialUpdateUVAnimCB(material, nullptr) == material);
    CHECK(log_.size() == 3 && log_[0] == "exists" &&
          log_[1] == "add" && log_[2] == "apply");
    CHECK(stubDelta == 2.0f);
    Reset();
    stubUvExists = -1;
    stubTimeStep = 25.0f;
    CHECK(MaterialUpdateUVAnimCB(material, nullptr) == material);
    CHECK(stubDelta == 0.5f);

    // SetCompAlphaCB: low byte of data into +0x0B only.
    std::memset(matBuf, 0xEE, sizeof(matBuf));
    CHECK(SetCompAlphaCB(material, reinterpret_cast<void*>(
                                       uintptr_t{0x1AB})) == material);
    CHECK(matBuf[0x0B] == 0xAB);
    CHECK(matBuf[0x0A] == 0xEE && matBuf[0x0C] == 0xEE);
    CHECK(SetCompAlphaCB(material, nullptr) == material);
    CHECK(matBuf[0x0B] == 0);
    SetCompAlphaCB(material, reinterpret_cast<void*>(intptr_t{-1}));
    CHECK(matBuf[0x0B] == 0xFF);

    // SetAtomicAlpha: flag 0x40 set before the callback walk,
    // callback is SetCompAlphaCB, data truncated to int32 and
    // sign-extended, atomic returned despite ForAll returning
    // nullptr.
    Reset();
    std::memset(atomicBuf, 0, sizeof(atomicBuf));
    std::memset(geoBuf, 0, sizeof(geoBuf));
    std::memset(matBuf, 0xEE, sizeof(matBuf));
    std::memset(matBuf2, 0xEE, sizeof(matBuf2));
    void* geoPtr = geoBuf;
    std::memcpy(atomicBuf + 0x30, &geoPtr, sizeof(geoPtr));
    uint32 flags = 0x01;
    std::memcpy(geoBuf + 0x10, &flags, 4);
    stubCbMaterials[0] = material;
    stubCbMaterials[1] = material2;
    void* data = reinterpret_cast<void*>(
        static_cast<uintptr_t>(0x12345678FFFFFF80ull));
    CHECK(SetAtomicAlpha(atomic, data) == atomic);
    std::memcpy(&flags, geoBuf + 0x10, 4);
    CHECK(flags == 0x41);
    CHECK(stubFlagsAtCall == 0x41);
    CHECK(stubForAllGeometry == geoBuf);
    CHECK(stubForAllCb == &SetCompAlphaCB);
    CHECK(stubForAllData ==
          reinterpret_cast<void*>(intptr_t{-128}));
    CHECK(matBuf[0x0B] == 0x80 && matBuf2[0x0B] == 0x80);
    // Positive low word: no sign extension.
    Reset();
    stubCbMaterials[0] = material;
    SetAtomicAlpha(atomic, reinterpret_cast<void*>(
                               static_cast<uintptr_t>(
                                   0xFFFFFFFF00000080ull)));
    CHECK(stubForAllData ==
          reinterpret_cast<void*>(uintptr_t{0x80}));
    CHECK(matBuf[0x0B] == 0x80);

    // IsEntityPointerValid: nullptr, type 0 and type 7 are
    // false with no dispatch.
    Reset();
    CHECK(!IsEntityPointerValid(nullptr));
    CHECK(log_.empty());
    SetEntityInfo(0, 0);
    CHECK(!IsEntityPointerValid(entity));
    SetEntityInfo(7, 31);
    CHECK(!IsEntityPointerValid(entity));
    CHECK(log_.empty());

    // Types 1..5 dispatch to the matching helper with the
    // same pointer and pass its result through; status bits
    // are ignored.
    const char* names[6] = {"", "IsBuildingPointerValid",
                            "IsVehiclePointerValid",
                            "IsPedPointerValid",
                            "IsObjectPointerValid",
                            "IsDummyPointerValid"};
    for (uint8 type = 1; type <= 5; ++type) {
        Reset();
        stubValidReturn = true;
        SetEntityInfo(type, 31);
        CHECK(IsEntityPointerValid(entity));
        CHECK(log_.size() == 1 && log_[0] == names[type]);
        CHECK(stubValidPtr == entity);
        Reset();
        stubValidReturn = false;
        SetEntityInfo(type, 0);
        CHECK(!IsEntityPointerValid(entity));
        CHECK(log_.size() == 1 && log_[0] == names[type]);
    }

    // Type 6 quirk: true, unchecked.
    Reset();
    SetEntityInfo(6, 0);
    CHECK(IsEntityPointerValid(entity));
    CHECK(log_.empty());

    if (failures)
        std::printf("%d failures\n", failures);
    else
        std::printf("all entity_free tests passed\n");
    return failures != 0;
}
