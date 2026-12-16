// Host tests for CCustomCarPlateMgr (reversed, NOT verified).
#include "../source/game/Renderer/CustomCarPlateMgr.h"
#include "../source/game/Core/FileLoader.h"
#include "../source/game/Core/FileMgr.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>

static int failures;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            failures++;                                                 \
        }                                                               \
    } while (0)

// ---- stub state ----
static int findTxdCount, pushTxdCount, setTxdCount, popTxdCount;
static int removeTxdCount;
static int32 findTxdResult, setTxdSlot, removeTxdSlot;
static const char* setTxdDbName;
static int textureReadCount, textureDestroyCount, textureCreateCount;
static int setNameCount, rasterCreateCount, rasterDestroyCount;
static int lockCount, unlockCount, setTextureCount, replaceMatCount;
static uint8 lastLockMip;
static int32 lastLockMode, lastRasterW, lastRasterH, lastRasterD;
static int32 lastRasterFlags;
static RwRaster* lastLockRaster;
static RpMaterial* lastSetMaterial;
static RwTexture* lastSetTexture;
static RpGeometry* lastReplaceGeometry;
static RpMaterial *lastReplaceOld, *lastReplaceNew;
static char callOrder[128];
static int callOrderLen;
static void Note(char c) { callOrder[callOrderLen++] = c; }

// Fake RW objects.
static RwRaster charsetRaster{};
static RwTexture charsetTexture{};
static RwRaster platebackRasters[3];
static RwTexture platebackTextures[3];
static RwRaster createdRaster{};
static RwTexture createdTexture{};
static uint8 charsetPixels[65536];
static uint8 createdPixels[16 * 256];
static bool textureReadFails, rasterCreateFails, lockFails;
static bool textureCreateFails;
static int textureReadIndex;

// ---- weak stubs for already-reversed symbols (the strong
// definitions in their own .cpp win when linked together) ----
__attribute__((weak)) int16 CWeather::WeatherRegion = 0;

int32 StubFindTxdSlot(const char* name)
    asm("_ZN9CTxdStore11FindTxdSlotEPKc");
__attribute__((weak)) int32 StubFindTxdSlot(const char* name) {
    findTxdCount++;
    CHECK(std::strcmp(name, "vehicle") == 0);
    Note('F');
    return findTxdResult;
}
void StubPushCurrentTxd() asm("_ZN9CTxdStore14PushCurrentTxdEv");
__attribute__((weak)) void StubPushCurrentTxd() {
    pushTxdCount++;
    Note('P');
}
void StubSetCurrentTxd(int32, const char*)
    asm("_ZN9CTxdStore13SetCurrentTxdEiPKc");
__attribute__((weak)) void StubSetCurrentTxd(int32 slot,
                                             const char* db) {
    setTxdCount++;
    setTxdSlot = slot;
    setTxdDbName = db;
    Note('S');
}
void StubPopCurrentTxd() asm("_ZN9CTxdStore13PopCurrentTxdEv");
__attribute__((weak)) void StubPopCurrentTxd() {
    popTxdCount++;
    Note('O');
}
void StubRemoveTxd(int32) asm("_ZN9CTxdStore9RemoveTxdEi");
__attribute__((weak)) void StubRemoveTxd(int32 slot) {
    removeTxdCount++;
    removeTxdSlot = slot;
    Note('X');
}

// CFileMgr / CFileLoader fakes: scripted lines for
// LoadPlatecharsetDat.
static const char* scriptLines[16];
static int scriptCount, scriptIndex;
static int setDirCount, openFileCount, closeFileCount;
static char lastSetDir[32], lastOpenName[64], lastOpenMode[8];
__attribute__((weak)) void CFileMgr::SetDir(const char* dir) {
    setDirCount++;
    std::strncpy(lastSetDir, dir, sizeof(lastSetDir) - 1);
}
__attribute__((weak)) unsigned long long
CFileMgr::OpenFile(const char* name, const char* mode) {
    openFileCount++;
    std::strncpy(lastOpenName, name, sizeof(lastOpenName) - 1);
    std::strncpy(lastOpenMode, mode, sizeof(lastOpenMode) - 1);
    return 42;
}
__attribute__((weak)) int32
CFileMgr::CloseFile(unsigned long long file) {
    closeFileCount++;
    CHECK(file == 42);
    return 0;
}
static char lineBuffer[256];
__attribute__((weak)) char*
CFileLoader::LoadLine(unsigned long long file) {
    CHECK(file == 42);
    if (scriptIndex >= scriptCount)
        return nullptr;
    std::strncpy(lineBuffer, scriptLines[scriptIndex++],
                 sizeof(lineBuffer) - 1);
    return lineBuffer;
}

// ---- strong stubs for not-yet-reversed RenderWare helpers ----
RwTexture* StubTextureRead(const char* name, const char* mask)
    asm("_Z13RwTextureReadPKcS0_");
RwTexture* StubTextureRead(const char* name, const char* mask) {
    textureReadCount++;
    CHECK(mask == nullptr);
    Note('R');
    if (textureReadFails)
        return nullptr;
    static const char* names[4] = {"platecharset", "plateback1",
                                   "plateback2", "plateback3"};
    CHECK(std::strcmp(name, names[textureReadIndex]) == 0);
    RwTexture* tex = textureReadIndex == 0
                         ? &charsetTexture
                         : &platebackTextures[textureReadIndex - 1];
    textureReadIndex++;
    return tex;
}
void StubTextureDestroy(RwTexture* tex)
    asm("_Z16RwTextureDestroyP9RwTexture");
void StubTextureDestroy(RwTexture* tex) {
    textureDestroyCount++;
    Note('D');
    (void)tex;
}
RwTexture* StubTextureCreate(RwRaster* raster)
    asm("_Z15RwTextureCreateP8RwRaster");
RwTexture* StubTextureCreate(RwRaster* raster) {
    textureCreateCount++;
    CHECK(raster == &createdRaster);
    if (textureCreateFails)
        return nullptr;
    createdTexture.raster = raster;
    return &createdTexture;
}
void StubTextureSetName(RwTexture* tex, const char* name)
    asm("_Z16RwTextureSetNameP9RwTexturePKc");
void StubTextureSetName(RwTexture* tex, const char* name) {
    setNameCount++;
    std::strncpy(tex->name, name, sizeof(tex->name) - 1);
}
RwRaster* StubRasterCreate(int32 w, int32 h, int32 d, int32 flags)
    asm("_Z14RwRasterCreateiiii");
RwRaster* StubRasterCreate(int32 w, int32 h, int32 d, int32 flags) {
    rasterCreateCount++;
    lastRasterW = w;
    lastRasterH = h;
    lastRasterD = d;
    lastRasterFlags = flags;
    if (rasterCreateFails)
        return nullptr;
    return &createdRaster;
}
void StubRasterDestroy(RwRaster* raster)
    asm("_Z15RwRasterDestroyP8RwRaster");
void StubRasterDestroy(RwRaster* raster) {
    rasterDestroyCount++;
    CHECK(raster == &createdRaster);
}
uint8* StubRasterLock(RwRaster* raster, uint8 mip, int32 mode)
    asm("_Z12RwRasterLockP8RwRasterhi");
uint8* StubRasterLock(RwRaster* raster, uint8 mip, int32 mode) {
    lockCount++;
    lastLockRaster = raster;
    lastLockMip = mip;
    lastLockMode = mode;
    Note('L');
    if (lockFails)
        return nullptr;
    return raster == &charsetRaster ? charsetPixels : createdPixels;
}
void StubRasterUnlock(RwRaster* raster)
    asm("_Z14RwRasterUnlockP8RwRaster");
void StubRasterUnlock(RwRaster* raster) {
    unlockCount++;
    Note('U');
    (void)raster;
}
RpMaterial* StubMaterialSetTexture(RpMaterial* mat, RwTexture* tex)
    asm("_Z20RpMaterialSetTextureP10RpMaterialP9RwTexture");
RpMaterial* StubMaterialSetTexture(RpMaterial* mat, RwTexture* tex) {
    setTextureCount++;
    lastSetMaterial = mat;
    lastSetTexture = tex;
    mat->texture = tex;
    return mat;
}
static RpAtomic* fakeAtomics[4];
static int fakeAtomicCount;
RpClump* StubClumpForAllAtomics(
    RpClump* clump, RpAtomic* (*cb)(RpAtomic*, void*), void* data)
    asm("_Z20RpClumpForAllAtomicsP7RpClumpPFP8RpAtomicS2_PvES3_");
RpClump* StubClumpForAllAtomics(
    RpClump* clump, RpAtomic* (*cb)(RpAtomic*, void*), void* data) {
    for (int i = 0; i < fakeAtomicCount; i++)
        CHECK(cb(fakeAtomics[i], data) == fakeAtomics[i]);
    return clump;
}
static RpMaterial* fakeMaterials[8];
static int fakeMaterialCount;
RpGeometry* StubGeometryForAllMaterials(
    RpGeometry* geo, RpMaterial* (*cb)(RpMaterial*, void*),
    void* data)
    asm("_Z25RpGeometryForAllMaterialsP10RpGeometryPFP10RpMaterialS2_PvES3_");
RpGeometry* StubGeometryForAllMaterials(
    RpGeometry* geo, RpMaterial* (*cb)(RpMaterial*, void*),
    void* data) {
    for (int i = 0; i < fakeMaterialCount; i++)
        CHECK(cb(fakeMaterials[i], data) == fakeMaterials[i]);
    return geo;
}
void StubReplaceMaterial(RpGeometry* geo, RpMaterial* oldMat,
                         RpMaterial* newMat)
    asm("_Z43RpGeometryReplaceOldMaterialWithNewMaterialP10RpGeometryP10RpMaterialS2_");
void StubReplaceMaterial(RpGeometry* geo, RpMaterial* oldMat,
                         RpMaterial* newMat) {
    replaceMatCount++;
    lastReplaceGeometry = geo;
    lastReplaceOld = oldMat;
    lastReplaceNew = newMat;
}

static void Reset() {
    findTxdCount = pushTxdCount = setTxdCount = popTxdCount = 0;
    removeTxdCount = 0;
    findTxdResult = 7;
    setTxdSlot = removeTxdSlot = -99;
    setTxdDbName = "x";
    textureReadCount = textureDestroyCount = textureCreateCount = 0;
    setNameCount = rasterCreateCount = rasterDestroyCount = 0;
    lockCount = unlockCount = setTextureCount = replaceMatCount = 0;
    textureReadIndex = 0;
    textureReadFails = rasterCreateFails = lockFails = false;
    textureCreateFails = false;
    callOrderLen = 0;
    callOrder[0] = '\0';
    charsetRaster = RwRaster{};
    charsetRaster.stride = 512;
    charsetTexture = RwTexture{};
    charsetTexture.raster = &charsetRaster;
    charsetTexture.filterAddressing = 0xAABBCCDD;
    for (int i = 0; i < 3; i++) {
        platebackRasters[i] = RwRaster{};
        platebackTextures[i] = RwTexture{};
        platebackTextures[i].raster = &platebackRasters[i];
        platebackTextures[i].filterAddressing = 0xAABBCCDD;
    }
    createdRaster = RwRaster{};
    createdRaster.stride = 256;
    createdTexture = RwTexture{};
    createdTexture.filterAddressing = 0xAABBCCDD;
    std::memset(createdPixels, 0, sizeof(createdPixels));
    for (int i = 0; i < 65536; i++)
        charsetPixels[i] = static_cast<uint8>((i >> 8) ^ i);
    CCustomCarPlateMgr::pCharsetTex = nullptr;
    for (int i = 0; i < 3; i++)
        CCustomCarPlateMgr::pPlatebackTexTab[i] = nullptr;
    fakeAtomicCount = fakeMaterialCount = 0;
    scriptCount = scriptIndex = 0;
    setDirCount = openFileCount = closeFileCount = 0;
    CWeather::WeatherRegion = 0;
}

int main() {
    // Initialise: order, names, filter halfwords, lock.
    Reset();
    CHECK(CCustomCarPlateMgr::Initialise() == 1);
    callOrder[callOrderLen] = '\0';
    CHECK(std::strcmp(callOrder, "FPSRRRROL") == 0);
    CHECK(setTxdSlot == 7 && setTxdDbName == nullptr);
    CHECK(CCustomCarPlateMgr::pCharsetTex == &charsetTexture);
    for (int i = 0; i < 3; i++)
        CHECK(CCustomCarPlateMgr::pPlatebackTexTab[i] ==
              &platebackTextures[i]);
    // 16-bit stores into the uint32 field (upper half kept).
    CHECK(charsetTexture.filterAddressing == 0xAABB3301);
    for (int i = 0; i < 3; i++)
        CHECK(platebackTextures[i].filterAddressing == 0xAABB3302);
    CHECK(lastLockRaster == &charsetRaster && lastLockMip == 0 &&
          lastLockMode == 2);

    // CreatePlateTexture: glyph copies (offsets TERAMATI:
    // 'A'->0, '0'->12352, '~' out of range -> 0x4800).
    Reset();
    CCustomCarPlateMgr::pCharsetTex = &charsetTexture;
    // Re-lock through Initialise so pLockedCharsetRaster is set.
    CHECK(CCustomCarPlateMgr::Initialise() == 1);
    lockCount = unlockCount = 0;
    char plate[16] = "A0~     ";
    RwTexture* tex = CCustomCarPlateMgr::CreatePlateTexture(plate, 2);
    CHECK(tex == &createdTexture);
    CHECK(lastRasterW == 64 && lastRasterH == 16 &&
          lastRasterD == 32 && lastRasterFlags == 0x1504);
    CHECK(lastLockMode == 5 && lockCount == 1 && unlockCount == 1);
    CHECK(createdRaster.privateFlags & 0x200);
    CHECK(std::strcmp(createdTexture.name, "A0~     ") == 0);
    // Byte store into filterAddressing (only low byte changed).
    CHECK(createdTexture.filterAddressing == 0xAABBCC01);
    const int offsets[3] = {0, 12352, 0x4800};
    for (int i = 0; i < 3; i++)
        for (int row = 0; row < 16; row++)
            CHECK(std::memcmp(createdPixels + row * 256 + i * 32,
                              charsetPixels + offsets[i] +
                                  row * 512,
                              32) == 0);

    // CreatePlateTexture failure paths.
    Reset();
    CCustomCarPlateMgr::pCharsetTex = &charsetTexture;
    CHECK(CCustomCarPlateMgr::Initialise() == 1);
    rasterCreateFails = true;
    CHECK(CCustomCarPlateMgr::CreatePlateTexture(plate, 0) ==
          nullptr);
    rasterCreateFails = false;
    lockFails = true;
    rasterDestroyCount = 0;
    CHECK(CCustomCarPlateMgr::CreatePlateTexture(plate, 0) ==
          nullptr);
    CHECK(rasterDestroyCount == 1);
    lockFails = false;
    textureCreateFails = true;
    rasterDestroyCount = 0;
    CHECK(CCustomCarPlateMgr::CreatePlateTexture(plate, 0) ==
          nullptr);
    CHECK(rasterDestroyCount == 0); // raster leaked (quirk)
    textureCreateFails = false;
    charsetRaster.stride = 0;
    rasterDestroyCount = unlockCount = 0;
    CHECK(CCustomCarPlateMgr::CreatePlateTexture(plate, 0) ==
          nullptr);
    CHECK(rasterDestroyCount == 1 && unlockCount == 0);

    // Shutdown: unlock + destroy + null + RemoveTxd.
    Reset();
    CHECK(CCustomCarPlateMgr::Initialise() == 1);
    callOrderLen = 0;
    textureDestroyCount = unlockCount = 0;
    CCustomCarPlateMgr::Shutdown();
    callOrder[callOrderLen] = '\0';
    CHECK(std::strcmp(callOrder, "UDDDDFX") == 0);
    CHECK(CCustomCarPlateMgr::pCharsetTex == nullptr);
    for (int i = 0; i < 3; i++)
        CHECK(CCustomCarPlateMgr::pPlatebackTexTab[i] == nullptr);
    CHECK(removeTxdSlot == 7);
    // Second Shutdown with slot gone: no RemoveTxd.
    Reset();
    findTxdResult = -1;
    CCustomCarPlateMgr::Shutdown();
    CHECK(removeTxdCount == 0 && textureDestroyCount == 0);

    // GeneratePlateText: deterministic via srand, formula
    // replicated from the disassembly (23 letters, 9 digits).
    {
        char buf[32];
        std::memset(buf, '#', sizeof(buf));
        CHECK(CCustomCarPlateMgr::GeneratePlateText(buf, 3) == 0);
        CHECK(buf[0] == '#');
        auto expected = [](int seed, char* out, int length) {
            std::srand(seed);
            auto letter = []() {
                return static_cast<char>(
                    'A' + static_cast<int>(
                              static_cast<float>(std::rand() &
                                                 0xFFFF) *
                              0.0000152587890625f * 23.0f));
            };
            auto digit = []() {
                return static_cast<char>(
                    '0' + static_cast<int>(
                              static_cast<float>(std::rand() &
                                                 0xFFFF) *
                              0.0000152587890625f * 9.0f));
            };
            out[0] = letter();
            out[1] = letter();
            out[2] = digit();
            out[3] = digit();
            if (length == 4)
                return;
            int i = 0;
            do {
                out[i + 4] = ' ';
                out[i + 5] = digit();
                out[i + 6] = letter();
                out[i + 7] = letter();
                i += 4;
            } while (i + 4 < length);
        };
        for (int length : {4, 8, 9, 12}) {
            char want[32], got[32];
            std::memset(want, '#', sizeof(want));
            std::memset(got, '#', sizeof(got));
            expected(12345, want, length);
            std::srand(12345);
            CHECK(CCustomCarPlateMgr::GeneratePlateText(got,
                                                        length) == 1);
            CHECK(std::memcmp(want, got, sizeof(want)) == 0);
            // Range quirks: letters A..W, digits 0..8.
            CHECK(got[0] >= 'A' && got[0] <= 'W');
            CHECK(got[2] >= '0' && got[2] <= '8');
        }
    }

    // GetMapRegionPlateDesign mapping.
    Reset();
    const struct {
        int16 region;
        uint8 design;
    } cases[] = {{0, 0}, {1, 2}, {2, 0}, {3, 1},
                 {4, 1}, {5, 0}, {-1, 0}, {100, 0}};
    for (auto c : cases) {
        CWeather::WeatherRegion = c.region;
        CHECK(CCustomCarPlateMgr::GetMapRegionPlateDesign() ==
              c.design);
    }

    // SetupMaterialPlatebackTexture: explicit + 0xFF region.
    Reset();
    for (int i = 0; i < 3; i++)
        CCustomCarPlateMgr::pPlatebackTexTab[i] =
            &platebackTextures[i];
    RpMaterial mat{};
    CHECK(CCustomCarPlateMgr::SetupMaterialPlatebackTexture(&mat,
                                                            1) ==
          &mat);
    CHECK(mat.texture == &platebackTextures[1]);
    CWeather::WeatherRegion = 1;
    CHECK(CCustomCarPlateMgr::SetupMaterialPlatebackTexture(
              &mat, 0xFF) == &mat);
    CHECK(mat.texture == &platebackTextures[2]);

    // SetupMaterialPlateTexture: null material / success.
    Reset();
    CCustomCarPlateMgr::pCharsetTex = &charsetTexture;
    CHECK(CCustomCarPlateMgr::Initialise() == 1);
    CHECK(CCustomCarPlateMgr::SetupMaterialPlateTexture(
              nullptr, plate, 0) == nullptr);
    RpMaterial mat2{};
    textureDestroyCount = 0;
    CHECK(CCustomCarPlateMgr::SetupMaterialPlateTexture(&mat2,
                                                        plate, 0) ==
          &mat2);
    CHECK(mat2.texture == &createdTexture);
    CHECK(textureDestroyCount == 1);

    // SetupClump walk: carplate replaced + remembered,
    // carpback gets plateback, others untouched.
    Reset();
    CHECK(CCustomCarPlateMgr::Initialise() == 1);
    RwTexture carplateTex{}, carpbackTex{}, otherTex{};
    std::strcpy(carplateTex.name, "CarPlate"); // strcasecmp
    std::strcpy(carpbackTex.name, "carpback");
    std::strcpy(otherTex.name, "wheel");
    RpMaterial mPlate{}, mBack{}, mOther{}, mNull{};
    mPlate.texture = &carplateTex;
    mBack.texture = &carpbackTex;
    mOther.texture = &otherTex;
    mNull.texture = nullptr;
    alignas(8) static uint8 geoStorage[64];
    RpGeometry* geoPtr = reinterpret_cast<RpGeometry*>(geoStorage);
    RpAtomic atomic{};
    atomic.geometry = geoPtr;
    fakeAtomics[0] = &atomic;
    fakeAtomicCount = 1;
    fakeMaterials[0] = &mPlate;
    fakeMaterials[1] = &mBack;
    fakeMaterials[2] = &mOther;
    fakeMaterials[3] = &mNull;
    fakeMaterialCount = 4;
    textureDestroyCount = 0;
    RpMaterial* found =
        CCustomCarPlateMgr::SetupClump(nullptr, plate, 1);
    CHECK(found == &mPlate);
    CHECK(mPlate.texture == &createdTexture);
    CHECK(textureDestroyCount == 1);
    CHECK(mBack.texture == &platebackTextures[1]);
    CHECK(mOther.texture == &otherTex);
    CHECK(mNull.texture == nullptr);

    // SetupClump with design 0xFF: carpback from region.
    Reset();
    CHECK(CCustomCarPlateMgr::Initialise() == 1);
    CWeather::WeatherRegion = 3; // design 1
    mBack.texture = &carpbackTex;
    fakeAtomics[0] = &atomic;
    fakeAtomicCount = 1;
    fakeMaterials[0] = &mBack;
    fakeMaterialCount = 1;
    CHECK(CCustomCarPlateMgr::SetupClump(nullptr, plate, 0xFF) ==
          nullptr);
    CHECK(mBack.texture == &platebackTextures[1]);

    // SetupClumpAfterVehicleUpgrade: null rejection + replace.
    Reset();
    CHECK(CCustomCarPlateMgr::Initialise() == 1);
    CHECK(CCustomCarPlateMgr::SetupClumpAfterVehicleUpgrade(
              nullptr, nullptr, 0) == 0);
    RpMaterial upgradeMat{};
    mPlate.texture = &carplateTex;
    mBack.texture = &carpbackTex;
    fakeAtomics[0] = &atomic;
    fakeAtomicCount = 1;
    fakeMaterials[0] = &mPlate;
    fakeMaterials[1] = &mBack;
    fakeMaterialCount = 2;
    CHECK(CCustomCarPlateMgr::SetupClumpAfterVehicleUpgrade(
              nullptr, &upgradeMat, 2) == 1);
    CHECK(replaceMatCount == 1);
    CHECK(lastReplaceGeometry == geoPtr);
    CHECK(lastReplaceOld == &mPlate);
    CHECK(lastReplaceNew == &upgradeMat);
    CHECK(mBack.texture == &platebackTextures[2]);

    // LoadPlatecharsetDat: comments, clamping, terminator.
    Reset();
    scriptLines[0] = "; comment";
    scriptLines[1] = "10 20 30";
    scriptLines[2] = "300\t-5 255 999"; // clamp + extra ignored
    scriptLines[3] = ";the end";
    scriptLines[4] = "1 2 3"; // never reached
    scriptCount = 5;
    uint8 buf[64] = {};
    CHECK(CCustomCarPlateMgr::LoadPlatecharsetDat("plate.dat", buf,
                                                  0, 0) == 1);
    CHECK(std::strcmp(lastOpenName, "plate.dat") == 0);
    CHECK(std::strcmp(lastOpenMode, "r") == 0);
    CHECK(setDirCount == 2 && closeFileCount == 1);
    CHECK(std::strcmp(lastSetDir, "") == 0);
    uint32 packed0, packed1;
    std::memcpy(&packed0, buf, 4);
    std::memcpy(&packed1, buf + 4, 4);
    CHECK(packed0 == (10u | (20u << 8) | (30u << 16) | 0x80000000u));
    CHECK(packed1 ==
          (255u | (255u << 8) | (255u << 16) | 0x80000000u));

    // Short line: returns 0, file left open (quirk).
    Reset();
    scriptLines[0] = "1 2";
    scriptCount = 1;
    CHECK(CCustomCarPlateMgr::LoadPlatecharsetDat("x.dat", buf, 0,
                                                  0) == 0);
    CHECK(closeFileCount == 0);

    // EOF without terminator still closes + returns 1.
    Reset();
    scriptLines[0] = "1 2 3";
    scriptCount = 1;
    CHECK(CCustomCarPlateMgr::LoadPlatecharsetDat("x.dat", buf, 0,
                                                  0) == 1);
    CHECK(closeFileCount == 1);

    if (failures == 0)
        std::printf("all custom car plate mgr tests passed\n");
    return failures ? 1 : 0;
}
