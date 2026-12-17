// Host tests for CustomCarPlateMgrFree (the 4 file-static
// callbacks of Renderer/CustomCarPlateMgr.cpp). Reversed,
// NOT verified on device. Stub standard: weak fakes for
// already-reversed symbols (strong definitions win at
// integration), strong fake for the unmapped
// RpMaterialSetTexture.
#include "../source/game/Renderer/CustomCarPlateMgrFree.h"

#include <cstdio>
#include <cstring>

static int failures;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            failures++;                                                 \
        }                                                               \
    } while (0)
#define WEAK __attribute__((weak))

// ---- recording state ----
static int forAllCount, setTextureCount, destroyCount;
static int replaceCount, createCount;
static RpGeometry* lastForAllGeometry;
static RpMaterial* (*lastForAllCb)(RpMaterial*, void*);
static void* lastForAllData;
static RpMaterial* lastSetMaterial;
static RwTexture* lastSetTexture;
static RwTexture* lastDestroyed;
static RpGeometry* lastReplaceGeometry;
static RpMaterial *lastReplaceOld, *lastReplaceNew;
static char* lastCreateText;
static uint8 lastCreateDesign;
static RwTexture createdTexture{};
static bool createFails;
static char callOrder[64];
static int callOrderLen;
static void Note(char c) { callOrder[callOrderLen++] = c; }

// ---- weak fakes: reversed elsewhere ----
WEAK int16 CWeather::WeatherRegion = 0;
WEAK RwTexture* CCustomCarPlateMgr::pPlatebackTexTab[3];
WEAK RwTexture* CCustomCarPlateMgr::CreatePlateTexture(char* text,
                                                       uint8 design) {
    createCount++;
    Note('C');
    lastCreateText = text;
    lastCreateDesign = design;
    // pPlateMaterial must already be stored (quirk order).
    CHECK(pPlateMaterial != nullptr);
    return createFails ? nullptr : &createdTexture;
}
WEAK RpGeometry* StubForAllMaterials(
    RpGeometry* geo, RpMaterial* (*cb)(RpMaterial*, void*),
    void* data)
    asm("_Z25RpGeometryForAllMaterialsP10RpGeometryPFP10RpMaterialS2_PvES3_");
WEAK RpGeometry* StubForAllMaterials(
    RpGeometry* geo, RpMaterial* (*cb)(RpMaterial*, void*),
    void* data) {
    forAllCount++;
    lastForAllGeometry = geo;
    lastForAllCb = cb;
    lastForAllData = data;
    return geo;
}
WEAK void StubTextureDestroy(RwTexture* tex)
    asm("_Z16RwTextureDestroyP9RwTexture");
WEAK void StubTextureDestroy(RwTexture* tex) {
    destroyCount++;
    Note('D');
    lastDestroyed = tex;
}
WEAK void StubReplaceMaterial(RpGeometry* geo, RpMaterial* oldMat,
                              RpMaterial* newMat)
    asm("_Z43RpGeometryReplaceOldMaterialWithNewMaterialP10RpGeometryP10RpMaterialS2_");
WEAK void StubReplaceMaterial(RpGeometry* geo, RpMaterial* oldMat,
                              RpMaterial* newMat) {
    replaceCount++;
    lastReplaceGeometry = geo;
    lastReplaceOld = oldMat;
    lastReplaceNew = newMat;
}

// ---- strong fake: unmapped ----
RpMaterial* StubMaterialSetTexture(RpMaterial* mat, RwTexture* tex)
    asm("_Z20RpMaterialSetTextureP10RpMaterialP9RwTexture");
RpMaterial* StubMaterialSetTexture(RpMaterial* mat, RwTexture* tex) {
    setTextureCount++;
    Note('S');
    lastSetMaterial = mat;
    lastSetTexture = tex;
    mat->texture = tex;
    return mat;
}

static RwTexture platebackTextures[3];
static void Reset() {
    forAllCount = setTextureCount = destroyCount = 0;
    replaceCount = createCount = 0;
    lastForAllGeometry = nullptr;
    lastForAllCb = nullptr;
    lastForAllData = nullptr;
    lastSetMaterial = nullptr;
    lastSetTexture = nullptr;
    lastDestroyed = nullptr;
    lastReplaceGeometry = nullptr;
    lastReplaceOld = lastReplaceNew = nullptr;
    lastCreateText = nullptr;
    lastCreateDesign = 0xEE;
    createFails = false;
    callOrderLen = 0;
    callOrder[0] = '\0';
    currentCarPlateDesign = 0;
    pPlateMaterial = nullptr;
    CWeather::WeatherRegion = 0;
    for (int i = 0; i < 3; i++) {
        platebackTextures[i] = RwTexture{};
        CCustomCarPlateMgr::pPlatebackTexTab[i] =
            &platebackTextures[i];
    }
    createdTexture = RwTexture{};
}

static RpMaterial MaterialWith(RwTexture& tex, const char* name) {
    tex = RwTexture{};
    std::strncpy(tex.name, name, sizeof(tex.name) - 1);
    RpMaterial mat{};
    mat.texture = &tex;
    return mat;
}

int main() {
    alignas(8) static uint8 geoStorage[64];
    RpGeometry* geo = reinterpret_cast<RpGeometry*>(geoStorage);
    RpAtomic atomic{};
    atomic.geometry = geo;
    char plateText[] = "AB12 CD34";

    // SetCustomCarPlateCB: geometry + SetCarPlateMatCB +
    // data forwarded untouched, returns atomic.
    Reset();
    CHECK(SetCustomCarPlateCB(&atomic, plateText) == &atomic);
    CHECK(forAllCount == 1 && lastForAllGeometry == geo);
    CHECK(lastForAllCb == &SetCarPlateMatCB);
    CHECK(lastForAllData == plateText);

    // SetCustomCarPlateAfterUpgradeCB: data ignored,
    // geometry itself is the callback data.
    Reset();
    CHECK(SetCustomCarPlateAfterUpgradeCB(&atomic, plateText) ==
          &atomic);
    CHECK(forAllCount == 1 && lastForAllGeometry == geo);
    CHECK(lastForAllCb == &SetCarPlateMatAfterUpgradeCB);
    CHECK(lastForAllData == geo);

    // SetCarPlateMatCB "carplate" (strcasecmp): remembers
    // material first, create(text, design), set, destroy.
    Reset();
    currentCarPlateDesign = 2;
    RwTexture tex;
    RpMaterial mat = MaterialWith(tex, "CarPlate");
    CHECK(SetCarPlateMatCB(&mat, plateText) == &mat);
    CHECK(pPlateMaterial == &mat);
    CHECK(createCount == 1 && lastCreateText == plateText);
    CHECK(lastCreateDesign == 2);
    CHECK(setTextureCount == 1 && lastSetMaterial == &mat);
    CHECK(lastSetTexture == &createdTexture);
    CHECK(mat.texture == &createdTexture);
    CHECK(destroyCount == 1 && lastDestroyed == &createdTexture);
    callOrder[callOrderLen] = '\0';
    CHECK(std::strcmp(callOrder, "CSD") == 0);

    // Create failure: pPlateMaterial kept, no set/destroy.
    Reset();
    createFails = true;
    mat = MaterialWith(tex, "carplate");
    CHECK(SetCarPlateMatCB(&mat, plateText) == &mat);
    CHECK(pPlateMaterial == &mat);
    CHECK(createCount == 1 && setTextureCount == 0);
    CHECK(destroyCount == 0 && mat.texture == &tex);

    // "carpback": explicit design indexes the tab.
    for (uint8 design = 0; design < 3; design++) {
        Reset();
        currentCarPlateDesign = design;
        mat = MaterialWith(tex, "CARPBACK");
        CHECK(SetCarPlateMatCB(&mat, plateText) == &mat);
        CHECK(createCount == 0 && pPlateMaterial == nullptr);
        CHECK(setTextureCount == 1);
        CHECK(mat.texture == &platebackTextures[design]);
    }

    // "carpback" design 0xFF: inlined region mapping
    // 1->2, 2->0, 3->1, 4->1, else 0.
    const struct {
        int16 region;
        int design;
    } cases[] = {{0, 0}, {1, 2}, {2, 0}, {3, 1},
                 {4, 1}, {5, 0}, {-1, 0}, {100, 0}};
    for (auto c : cases) {
        Reset();
        currentCarPlateDesign = 0xFF;
        CWeather::WeatherRegion = c.region;
        mat = MaterialWith(tex, "carpback");
        CHECK(SetCarPlateMatCB(&mat, plateText) == &mat);
        CHECK(mat.texture == &platebackTextures[c.design]);
    }

    // Null texture / other names: untouched, returns mat.
    Reset();
    RpMaterial nullMat{};
    nullMat.texture = nullptr;
    CHECK(SetCarPlateMatCB(&nullMat, plateText) == &nullMat);
    mat = MaterialWith(tex, "wheel");
    CHECK(SetCarPlateMatCB(&mat, plateText) == &mat);
    mat = MaterialWith(tex, "carplate2"); // exact match only
    CHECK(SetCarPlateMatCB(&mat, plateText) == &mat);
    CHECK(createCount == 0 && setTextureCount == 0);
    CHECK(destroyCount == 0 && pPlateMaterial == nullptr);

    // SetCarPlateMatAfterUpgradeCB "carplate": replace with
    // pPlateMaterial in the geometry passed as data.
    Reset();
    RpMaterial upgradeMat{};
    pPlateMaterial = &upgradeMat;
    mat = MaterialWith(tex, "carplate");
    CHECK(SetCarPlateMatAfterUpgradeCB(&mat, geo) == &mat);
    CHECK(replaceCount == 1 && lastReplaceGeometry == geo);
    CHECK(lastReplaceOld == &mat && lastReplaceNew == &upgradeMat);
    CHECK(setTextureCount == 0 && createCount == 0);

    // Upgrade "carpback": explicit + 0xFF region designs.
    Reset();
    currentCarPlateDesign = 1;
    mat = MaterialWith(tex, "carpback");
    CHECK(SetCarPlateMatAfterUpgradeCB(&mat, geo) == &mat);
    CHECK(mat.texture == &platebackTextures[1]);
    CHECK(replaceCount == 0);
    Reset();
    currentCarPlateDesign = 0xFF;
    CWeather::WeatherRegion = 1; // design 2
    mat = MaterialWith(tex, "carpback");
    CHECK(SetCarPlateMatAfterUpgradeCB(&mat, geo) == &mat);
    CHECK(mat.texture == &platebackTextures[2]);

    // Upgrade null texture / other names: untouched.
    Reset();
    CHECK(SetCarPlateMatAfterUpgradeCB(&nullMat, geo) == &nullMat);
    mat = MaterialWith(tex, "wheel");
    CHECK(SetCarPlateMatAfterUpgradeCB(&mat, geo) == &mat);
    CHECK(replaceCount == 0 && setTextureCount == 0);

    if (failures == 0)
        std::printf("test_custom_car_plate_mgr_free: all checks "
                    "passed\n");
    return failures ? 1 : 0;
}
