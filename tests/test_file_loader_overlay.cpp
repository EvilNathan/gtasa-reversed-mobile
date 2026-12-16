// Host tests for the Core/FileLoader_overlay.cpp free functions
// (FileLoaderOverlay, reversed, not device-verified). Weak
// out-of-line stubs for already-reversed externals
// (CModelInfo::GetModelInfoUInt16, RwTexDictionaryAddTexture,
// RwImageCreate/Destroy, RwTextureCreate, CMemoryMgr::Malloc/
// Free); strong recording stubs for the not-yet-reversed ones
// reached (LoadingScreen, RwImageFindRasterFormat,
// RwRasterCreate, RwRasterSetFromImage). No
// libc/libm/std::/new/delete/vtable/typeinfo stubs: strrchr,
// sprintf and malloc/free are the real ones. gString and the
// MI_* globals are storage owned by other TUs in the real
// build, defined here.

#undef NDEBUG
#include "../source/game/Core/FileLoaderOverlay.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "../source/game/Core/MemoryMgr.h"
// Minimal CModelInfo declaration (canonical ModelInfo.h
// conflicts with RwTexture.h, see FileLoaderOverlay.cpp).
class CModelInfo {
public:
    static CBaseModelInfo* GetModelInfoUInt16(const char* name,
                                              uint16* id);
};
#include "../source/game/Renderer/RwImage.h"
#include "../source/game/Renderer/RwRaster.h"

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

// ---- globals owned by other TUs ----
char gString[0x160];
uint16 MI_FIRE_HYDRANT, MI_PHONESIGN, MI_NOPARKINGSIGN1, MI_BUSSIGN1;
uint16 MI_ROADWORKBARRIER1, MI_ROADBLOCKFUCKEDCAR1, MI_ROADBLOCKFUCKEDCAR2, MI_DUMP1;
uint16 MI_TRAFFICCONE, MI_NEWSSTAND, MI_POSTBOX1, MI_BIN;
uint16 MI_WASTEBIN, MI_PHONEBOOTH1, MI_PARKINGMETER, MI_PARKINGMETER2;
uint16 MI_MALLFAN, MI_HOTELFAN_NIGHT, MI_HOTELFAN_DAY, MI_HOTROOMFAN;
uint16 MI_TRAFFICLIGHTS, MI_TRAFFICLIGHTS_VERTICAL, MI_TRAFFICLIGHTS_MIAMI, MI_TRAFFICLIGHTS_VEGAS;
uint16 MI_TRAFFICLIGHTS_TWOVERTICAL, MI_SINGLESTREETLIGHTS1, MI_SINGLESTREETLIGHTS2, MI_SINGLESTREETLIGHTS3;
uint16 MI_DOUBLESTREETLIGHTS, MI_STREETLAMP1, MI_STREETLAMP2, MODELID_CRANE_1;
uint16 MODELID_CRANE_2, MODELID_CRANE_3, MODELID_CRANE_4, MODELID_CRANE_5;
uint16 MODELID_CRANE_6, MI_COLLECTABLE1, MI_MONEY, MI_CARMINE;
uint16 MI_NAUTICALMINE, MI_TELLY, MI_BRIEFCASE, MI_GLASS1;
uint16 MI_GLASS8, MI_PICKUP_ADRENALINE, MI_PICKUP_BODYARMOUR, MI_PICKUP_INFO;
uint16 MI_PICKUP_HEALTH, MI_PICKUP_BONUS, MI_PICKUP_BRIBE, MI_PICKUP_KILLFRENZY;
uint16 MI_PICKUP_CAMERA, MI_PICKUP_PARACHUTE, MI_PARACHUTE_BACKPACK, MI_PICKUP_REVENUE;
uint16 MI_PICKUP_SAVEGAME, MI_PICKUP_PROPERTY, MI_PICKUP_PROPERTY_FORSALE, MI_PICKUP_CLOTHES;
uint16 MI_PICKUP_2P_KILLFRENZY, MI_PICKUP_2P_COOP, MI_BOLLARDLIGHT, MI_FENCE;
uint16 MI_FENCE2, MI_BUOY, MI_PARKTABLE, MI_OYSTER;
uint16 MI_HORSESHOE, MI_OFFROAD_WHEEL, MI_NITRO_BOTTLE_SMALL, MI_NITRO_BOTTLE_LARGE;
uint16 MI_NITRO_BOTTLE_DOUBLE, MI_LAMPPOST1, MI_VEG_PALM01, MI_VEG_PALM02;
uint16 MI_VEG_PALM03, MI_VEG_PALM04, MI_VEG_PALM05, MI_VEG_PALM06;
uint16 MI_VEG_PALM07, MI_VEG_PALM08, MI_MLAMPPOST, MI_BARRIER1;
uint16 MI_LITTLEHA_POLICE, MI_TELPOLE02, MI_TRAFFICLIGHT01, MI_PARKBENCH;
uint16 MI_LIGHTBEAM, MI_AIRPORTRADAR, MI_RCBOMB, MI_BEACHBALL;
uint16 MI_SANDCASTLE1, MI_SANDCASTLE2, MI_JELLYFISH, MI_JELLYFISH01;
uint16 MI_FISH1SINGLE, MI_FISH1S, MI_FISH2SINGLE, MI_FISH2S;
uint16 MI_FISH3SINGLE, MI_FISH3S, MI_TURTLE, MI_DOLPHIN;
uint16 MI_SHARK, MI_SUBMARINE, MI_ESCALATORSTEP, MI_ESCALATORSTEP8;
uint16 MI_LOUNGE_WOOD_UP, MI_LOUNGE_TOWEL_UP, MI_LOUNGE_WOOD_DN, MI_LOTION;
uint16 MI_BEACHTOWEL01, MI_BEACHTOWEL02, MI_BEACHTOWEL03, MI_BEACHTOWEL04;
uint16 MI_BLIMP_NIGHT, MI_BLIMP_DAY, MI_YT_MAIN_BODY, MI_YT_MAIN_BODY2;
uint16 MI_SAMSITE, MI_SAMSITE2, MI_TRAINCROSSING, MI_TRAINCROSSING1;
uint16 MI_MAGNOCRANE, MI_CRANETROLLEY, MI_QUARRYCRANE_ARM, MI_OBJECTFORMAGNOCRANE1;
uint16 MI_OBJECTFORMAGNOCRANE2, MI_OBJECTFORMAGNOCRANE3, MI_OBJECTFORMAGNOCRANE4, MI_OBJECTFORMAGNOCRANE5;
uint16 MI_OBJECTFORBUILDINGSITECRANE1, MI_MAGNOCRANE_HOOK, MI_HARVESTERBODYPART1, MI_HARVESTERBODYPART2;
uint16 MI_HARVESTERBODYPART3, MI_HARVESTERBODYPART4, MI_GRASSHOUSE, MI_GASSTATION;
uint16 MI_GRASSPLANT, MI_CRANE_MAGNET, MI_CRANE_HARNESS, MI_QUARY_ROCK1;
uint16 MI_QUARY_ROCK2, MI_QUARY_ROCK3, MI_ATM, MI_DEAD_TIED_COP;
uint16 MI_WINDSOCK, MI_WRECKING_BALL, MI_FREEFALL_BOMB, MI_MINI_MAGNET;
uint16 MI_HANGING_CARCASS, MI_WONG_DISH, MI_GANG_DRINK, MI_GANG_SMOKE;
uint16 MI_TRAFFICLIGHTS_3, MI_TRAFFICLIGHTS_4, MI_TRAFFICLIGHTS_5, MI_TRAFFICLIGHTS_GAY;
uint16 MI_IMY_SHASH_WALL, MI_FLARE, MI_HYDRAULICS, MI_STEREO_UPGRADE;
uint16 MI_BASKETBALL, MI_POOL_CUE_BALL, MI_PUNCHBAG, MI_IMY_GRAY_CRATE;

// MoveTexturesCB is file-static in the original; the asm label
// in FileLoaderOverlay.cpp gives it global binding (repo
// convention) so it can be externed here.
extern RwTexture* MoveTexturesCB(RwTexture* texture, void* data)
    asm("_ZL14MoveTexturesCBP9RwTexturePv");

// ---- LoadingScreen (strong, not yet reversed) ----
static std::string loadingTitle, loadingText;
static const void* loadingUnused;
static int loadingCalls;
void LoadingScreen(const char* title, const char* text,
                   const char* unused) {
    loadingTitle = title;
    loadingText = text;
    loadingUnused = unused;
    loadingCalls++;
}

// ---- CModelInfo::GetModelInfoUInt16 (weak, reversed) ----
static std::vector<std::string> matchedNames;
static std::vector<uint16*> matchedIds;
__attribute__((weak)) CBaseModelInfo*
CModelInfo::GetModelInfoUInt16(const char* name, uint16* id) {
    matchedNames.emplace_back(name);
    matchedIds.push_back(id);
    *id = static_cast<uint16>(matchedNames.size());
    return nullptr;
}

// ---- RwTexDictionaryAddTexture (weak, reversed) ----
static RwTexDictionary* addedDict;
static RwTexture* addedTexture;
__attribute__((weak)) RwTexture*
RwTexDictionaryAddTexture(RwTexDictionary* dict,
                          RwTexture* texture) {
    addedDict = dict;
    addedTexture = texture;
    return texture;
}

// ---- CreateCarColourTexture externals ----
static RwImage fakeImage;
static int imageCreateArgs[3];
static RwImage* destroyedImage;
__attribute__((weak)) RwImage* RwImageCreate(int32 width,
                                              int32 height,
                                              int32 depth) {
    imageCreateArgs[0] = width;
    imageCreateArgs[1] = height;
    imageCreateArgs[2] = depth;
    std::memset(&fakeImage, 0, sizeof(fakeImage));
    return &fakeImage;
}
__attribute__((weak)) RwBool RwImageDestroy(RwImage* image) {
    destroyedImage = image;
    return 1;
}
static std::size_t mallocSize;
static void* freedPtr;
__attribute__((weak)) void* CMemoryMgr::Malloc(unsigned long size) {
    mallocSize = size;
    return std::malloc(size);
}
__attribute__((weak)) void CMemoryMgr::Free(void* ptr) {
    freedPtr = ptr;
    std::free(ptr);
}
// Strong: not yet reversed in the ledger.
static int findFormatType;
static uint8 pixelsSeen[16];
static int32 strideSeen;
int32 RwImageFindRasterFormat(RwImage* image, int32 type,
                              int32* width, int32* height,
                              int32* depth, int32* flags) {
    findFormatType = type;
    std::memcpy(pixelsSeen, image->cpPixels, 16);
    strideSeen = image->stride;
    *width = 2;
    *height = 2;
    *depth = 32;
    *flags = 0x104;
    return 1;
}
static RwRaster fakeRaster;
static int rasterCreateArgs[4];
RwRaster* RwRasterCreate(int32 width, int32 height, int32 depth,
                         int32 flags) {
    rasterCreateArgs[0] = width;
    rasterCreateArgs[1] = height;
    rasterCreateArgs[2] = depth;
    rasterCreateArgs[3] = flags;
    return &fakeRaster;
}
static RwRaster* setFromRaster;
static RwImage* setFromImage;
RwRaster* RwRasterSetFromImage(RwRaster* raster, RwImage* image) {
    setFromRaster = raster;
    setFromImage = image;
    return raster;
}
static RwTexture fakeTexture;
static RwRaster* textureRaster;
__attribute__((weak)) RwTexture* RwTextureCreate(RwRaster* raster) {
    textureRaster = raster;
    return &fakeTexture;
}

int main() {
    // GetFilename: basename after last backslash; the no-
    // backslash quirk drops the first character.
    CHECK(std::strcmp(GetFilename("DATA\\MODELS\\CAR.DFF"),
                      "CAR.DFF") == 0);
    CHECK(std::strcmp(GetFilename("\\X"), "X") == 0);
    CHECK(std::strcmp(GetFilename("ABC\\"), "") == 0);
    CHECK(std::strcmp(GetFilename("CAR.DFF"), "AR.DFF") == 0);
    CHECK(std::strcmp(GetFilename("A/B"), "/B") == 0);
    // GetFilename("") would return path + 1, past the NUL:
    // not exercised (original UB, TERAMATI csinc).

    // LoadingScreenLoadingFile: gString + LoadingScreen args.
    loadingCalls = 0;
    LoadingScreenLoadingFile("MODELS\\GTA3.IMG");
    CHECK(loadingCalls == 1);
    CHECK(loadingTitle == "Loading the Game");
    CHECK(loadingText == "Loading GTA3.IMG");
    CHECK(std::strcmp(gString, "Loading GTA3.IMG") == 0);
    CHECK(loadingUnused == nullptr);
    LoadingScreenLoadingFile("OBJECT.DAT");
    CHECK(loadingText == "Loading BJECT.DAT"); // path+1 quirk

    // Empty stubs: no crash, MatchModelStringUint16 writes
    // nothing.
    PrintGapsInModelInfoArray();
    char name[] = "whatever";
    uint16 id = 0xBEEF;
    MatchModelStringUint16(name, &id);
    CHECK(id == 0xBEEF);
    MatchModelStringUint16(nullptr, nullptr);

    // MoveTexturesCB: adds to the dict in data, returns the
    // texture itself.
    auto* dict = reinterpret_cast<RwTexDictionary*>(uintptr_t(0x10));
    auto* texture = reinterpret_cast<RwTexture*>(uintptr_t(0x20));
    CHECK(MoveTexturesCB(texture, dict) == texture);
    CHECK(addedDict == dict && addedTexture == texture);

    // SetBaseModelInfoFlags on raw storage (no ctor/vtable).
    alignas(16) static char baseStorage[sizeof(CBaseModelInfo)];
    auto* base = reinterpret_cast<CBaseModelInfo*>(baseStorage);
    auto setBase = [&](uint16 initial, uint32 flags) {
        base->m_flags = initial;
        SetBaseModelInfoFlags(base, flags);
        return base->m_flags;
    };
    // No IDE flags: bits 1-4 cleared, inverted bit6 set, the
    // rest preserved.
    CHECK(setBase(0xFFFF, 0) == 0xFFE1);
    CHECK(setBase(0, 0) == 0x40);
    CHECK(setBase(0, 0xC) == 0x46);       // 0x8 also sets bit2
    CHECK(setBase(0, 0x4) == 0x42);
    CHECK(setBase(0, 0x8) == 0x46);       // bits 1 and 2
    CHECK(setBase(0, 0x40) == 0x48);
    CHECK(setBase(0, 0x80) == 0x50);
    CHECK(setBase(0, 0x200000) == 0x00);  // inverted bit6 off
    CHECK(setBase(0xFFFF, 0xFFFFFFFFu) == 0xFFBF);

    // SetClumpModelInfoFlags: base + bit10 from flags&0x20.
    alignas(16) static char clumpStorage[sizeof(CClumpModelInfo)];
    auto* clump =
        reinterpret_cast<CClumpModelInfo*>(clumpStorage);
    clump->m_flags = 0;
    SetClumpModelInfoFlags(clump, 0x20);
    CHECK(clump->m_flags == 0x440);
    clump->m_flags = 0xFFFF;
    SetClumpModelInfoFlags(clump, 0);
    CHECK(clump->m_flags == ((0xFFFF & ~0x400 & ~0x1E) | 0x40));

    // SetAtomicModelInfoFlags.
    alignas(16) static char atomicStorage[sizeof(CAtomicModelInfo)];
    auto* atomic =
        reinterpret_cast<CAtomicModelInfo*>(atomicStorage);
    auto setAtomic = [&](uint16 initial, uint32 flags) {
        atomic->m_flags = initial;
        SetAtomicModelInfoFlags(atomic, flags);
        return atomic->m_flags;
    };
    CHECK(setAtomic(0, 0) == 0x40);            // type untouched
    CHECK(setAtomic(0x7800, 0) == 0x7840);     // type preserved
    CHECK(setAtomic(0, 0x1) == 0x140);         // wet bit8
    CHECK(setAtomic(0, 0x8000) == 0x440);      // dontCollide bit10
    // Type field, one flag at a time.
    CHECK(setAtomic(0, 0x200) == 0x2040);      // type 4
    CHECK(setAtomic(0, 0x400) == 0x2840);      // type 5
    CHECK(setAtomic(0, 0x800) == 0x3840);      // type 7
    CHECK(setAtomic(0, 0x2000) == 0x840);      // type 1
    CHECK(setAtomic(0, 0x4000) == 0x1040);     // type 2
    CHECK(setAtomic(0, 0x100000) == 0x3040);   // type 6
    CHECK(setAtomic(0, 0x400000) == 0x5840);   // type 11
    CHECK(setAtomic(0, 0x80000) == 0x5040);    // type 10
    // Last-writer-wins priority within and across groups.
    CHECK(setAtomic(0, 0x200 | 0x400) == 0x2840);
    CHECK(setAtomic(0, 0x200 | 0x400 | 0x800 | 0x2000 | 0x4000) ==
          0x1040);
    CHECK(setAtomic(0, 0x800 | 0x2000) == 0x840);
    CHECK(setAtomic(0, 0x100000 | 0x400000) == 0x5840);
    CHECK(setAtomic(0, 0x100000 | 0x400000 | 0x80000) == 0x5040);
    CHECK(setAtomic(0, 0x4000 | 0x100000) == 0x3040);
    // Everything set: base bits, wet, dontCollide, type 10,
    // inverted bit6 off.
    CHECK(setAtomic(0xFFFF, 0xFFFFFFFFu) == 0xD7BF);

    // MatchAllModelStrings: 169 calls in order, duplicates and
    // shared names resolving into distinct globals kept.
    MatchAllModelStrings();
    CHECK(matchedNames.size() == 169);
    CHECK(matchedIds.size() == 169);
    CHECK(matchedNames.front() == "fire_hydrant");
    CHECK(matchedIds.front() == &MI_FIRE_HYDRANT);
    CHECK(matchedNames.back() == "imy_bbox");
    CHECK(matchedIds.back() == &MI_IMY_GRAY_CRATE);
    int moneyCalls = 0, trafficCalls = 0, lampCalls = 0;
    for (std::size_t i = 0; i < matchedNames.size(); i++) {
        if (matchedNames[i] == "Money") {
            moneyCalls++;
            CHECK(matchedIds[i] == &MI_MONEY);
        }
        if (matchedNames[i] == "trafficlight1")
            trafficCalls++;
        if (matchedNames[i] == "lamppost1")
            lampCalls++;
    }
    CHECK(moneyCalls == 2);
    CHECK(trafficCalls == 2);
    CHECK(lampCalls == 2);
    CHECK(MI_FIRE_HYDRANT == 1);   // stub wrote call index
    CHECK(MI_IMY_GRAY_CRATE == 169);

    // CreateCarColourTexture: full call chain and pixel block.
    RwTexture* created = CreateCarColourTexture(10, 20, 30);
    CHECK(created == &fakeTexture);
    CHECK(imageCreateArgs[0] == 2 && imageCreateArgs[1] == 2 &&
          imageCreateArgs[2] == 32);
    CHECK(mallocSize == 16);
    CHECK(findFormatType == 4);
    CHECK(strideSeen == 8);
    for (int i = 0; i < 4; i++) {
        CHECK(pixelsSeen[i * 4 + 0] == 10);
        CHECK(pixelsSeen[i * 4 + 1] == 20);
        CHECK(pixelsSeen[i * 4 + 2] == 30);
        CHECK(pixelsSeen[i * 4 + 3] == 0xFF);
    }
    CHECK(rasterCreateArgs[0] == 2 && rasterCreateArgs[1] == 2 &&
          rasterCreateArgs[2] == 32 &&
          rasterCreateArgs[3] == 0x104);
    CHECK(setFromRaster == &fakeRaster);
    CHECK(setFromImage == &fakeImage);
    CHECK(destroyedImage == &fakeImage);
    CHECK(freedPtr != nullptr);
    CHECK(textureRaster == &fakeRaster);
    // Colour bytes are uint8-truncated by the signature.
    CreateCarColourTexture(0xFF, 0, 0x80);
    CHECK(pixelsSeen[0] == 0xFF && pixelsSeen[1] == 0 &&
          pixelsSeen[2] == 0x80 && pixelsSeen[3] == 0xFF);

    if (failures == 0)
        std::printf("test_file_loader_overlay: all checks "
                    "passed\n");
    return failures ? 1 : 0;
}
