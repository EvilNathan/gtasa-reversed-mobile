#include "FileLoaderOverlay.h"

#include <cstdio>
#include <cstring>

#include "../Renderer/RwImage.h"    // RwImage + Create/Destroy
#include "../Renderer/RwRaster.h"   // RwRasterCreate
#include "MemoryMgr.h"              // CMemoryMgr::Malloc/Free

// FileLoaderOverlay implementation reversed from the locked
// arm64 libGTASA.so (SHA-256 12527bfd...c6af11), disassembly
// 0x551C68..0x551CEC, 0x55295C..0x5536AC, 0x55469C..0x5546C8,
// 0x5564C0..0x5566E0, 0x5572F4..0x5572F8 and 0x5585FC..0x5586F4.
// Status: reversed, NOT verified on device. PLT callees
// resolved via .rela.plt GOT entries (TERAMATI): strrchr,
// sprintf, LoadingScreen 0x4D85AC, RwTexDictionaryAddTexture
// 0x274120, CModelInfo::GetModelInfoUInt16 0x45C7E0,
// RwImageCreate 0x2709D8, CMemoryMgr::Malloc 0x6F7A68,
// RwImageFindRasterFormat 0x2725E0, RwRasterCreate 0x272E34,
// RwRasterSetFromImage 0x2725A4, RwImageDestroy 0x270A50,
// CMemoryMgr::Free 0x6F7A64, RwTextureCreate 0x273F74.
// Strings TERAMATI at 0x757A00 ("Loading %s") and 0x750261
// ("Loading the Game"); gString via GOT 0x8506F0 (0xBC0CE8).

// CModelInfo::GetModelInfoUInt16 is declared minimally here:
// the canonical ModelInfo.h cannot be included next to
// RwTexture.h (both define RwRGBA / declare RwEngineInstance
// with different linkage; integration conflict, dedupe then).
// Mangling is identical either way.
class CModelInfo {
public:
    static CBaseModelInfo* GetModelInfoUInt16(const char* name,
                                              uint16* id); // 0x45C7E0
};

// External dependencies (mangled names/addresses TERAMATI).
void LoadingScreen(const char* title, const char* text,
                   const char* unused); // _Z13LoadingScreenPKcS0_S0_ @ 0x4D85AC
extern char gString[0x160];             // 0xBC0CE8
int32 RwImageFindRasterFormat(RwImage* image, int32 type,
                              int32* width, int32* height,
                              int32* depth,
                              int32* flags); // _Z23RwImageFindRasterFormatP7RwImageiPiS1_S1_S1_ @ 0x2725E0
RwRaster* RwRasterSetFromImage(RwRaster* raster,
                               RwImage* image); // _Z20RwRasterSetFromImageP8RwRasterP7RwImage @ 0x2725A4

VALIDATE_SIZE(RwImage, 0x28);
VALIDATE_OFFSET(RwImage, stride, 0x10);
VALIDATE_OFFSET(RwImage, cpPixels, 0x18);

// 0x551C68. csinc quirk: no backslash -> path + 1.
const char* GetFilename(const char* path) {
    const char* slash = std::strrchr(path, '\\');
    return slash ? slash + 1 : path + 1;
}

// 0x551C94
void LoadingScreenLoadingFile(const char* path) {
    std::sprintf(gString, "Loading %s", GetFilename(path));
    LoadingScreen("Loading the Game", gString, nullptr);
}

// 0x551CE8: empty in the original.
void PrintGapsInModelInfoArray() {}

// MI_* model-index globals (uint16, addresses in the
// 0x8861xx..0x8863xx block; defined by their owning TU,
// extern here exactly as in FileLoader.cpp/World.cpp).
extern uint16 MI_FIRE_HYDRANT, MI_PHONESIGN, MI_NOPARKINGSIGN1, MI_BUSSIGN1;
extern uint16 MI_ROADWORKBARRIER1, MI_ROADBLOCKFUCKEDCAR1, MI_ROADBLOCKFUCKEDCAR2, MI_DUMP1;
extern uint16 MI_TRAFFICCONE, MI_NEWSSTAND, MI_POSTBOX1, MI_BIN;
extern uint16 MI_WASTEBIN, MI_PHONEBOOTH1, MI_PARKINGMETER, MI_PARKINGMETER2;
extern uint16 MI_MALLFAN, MI_HOTELFAN_NIGHT, MI_HOTELFAN_DAY, MI_HOTROOMFAN;
extern uint16 MI_TRAFFICLIGHTS, MI_TRAFFICLIGHTS_VERTICAL, MI_TRAFFICLIGHTS_MIAMI, MI_TRAFFICLIGHTS_VEGAS;
extern uint16 MI_TRAFFICLIGHTS_TWOVERTICAL, MI_SINGLESTREETLIGHTS1, MI_SINGLESTREETLIGHTS2, MI_SINGLESTREETLIGHTS3;
extern uint16 MI_DOUBLESTREETLIGHTS, MI_STREETLAMP1, MI_STREETLAMP2, MODELID_CRANE_1;
extern uint16 MODELID_CRANE_2, MODELID_CRANE_3, MODELID_CRANE_4, MODELID_CRANE_5;
extern uint16 MODELID_CRANE_6, MI_COLLECTABLE1, MI_MONEY, MI_CARMINE;
extern uint16 MI_NAUTICALMINE, MI_TELLY, MI_BRIEFCASE, MI_GLASS1;
extern uint16 MI_GLASS8, MI_PICKUP_ADRENALINE, MI_PICKUP_BODYARMOUR, MI_PICKUP_INFO;
extern uint16 MI_PICKUP_HEALTH, MI_PICKUP_BONUS, MI_PICKUP_BRIBE, MI_PICKUP_KILLFRENZY;
extern uint16 MI_PICKUP_CAMERA, MI_PICKUP_PARACHUTE, MI_PARACHUTE_BACKPACK, MI_PICKUP_REVENUE;
extern uint16 MI_PICKUP_SAVEGAME, MI_PICKUP_PROPERTY, MI_PICKUP_PROPERTY_FORSALE, MI_PICKUP_CLOTHES;
extern uint16 MI_PICKUP_2P_KILLFRENZY, MI_PICKUP_2P_COOP, MI_BOLLARDLIGHT, MI_FENCE;
extern uint16 MI_FENCE2, MI_BUOY, MI_PARKTABLE, MI_OYSTER;
extern uint16 MI_HORSESHOE, MI_OFFROAD_WHEEL, MI_NITRO_BOTTLE_SMALL, MI_NITRO_BOTTLE_LARGE;
extern uint16 MI_NITRO_BOTTLE_DOUBLE, MI_LAMPPOST1, MI_VEG_PALM01, MI_VEG_PALM02;
extern uint16 MI_VEG_PALM03, MI_VEG_PALM04, MI_VEG_PALM05, MI_VEG_PALM06;
extern uint16 MI_VEG_PALM07, MI_VEG_PALM08, MI_MLAMPPOST, MI_BARRIER1;
extern uint16 MI_LITTLEHA_POLICE, MI_TELPOLE02, MI_TRAFFICLIGHT01, MI_PARKBENCH;
extern uint16 MI_LIGHTBEAM, MI_AIRPORTRADAR, MI_RCBOMB, MI_BEACHBALL;
extern uint16 MI_SANDCASTLE1, MI_SANDCASTLE2, MI_JELLYFISH, MI_JELLYFISH01;
extern uint16 MI_FISH1SINGLE, MI_FISH1S, MI_FISH2SINGLE, MI_FISH2S;
extern uint16 MI_FISH3SINGLE, MI_FISH3S, MI_TURTLE, MI_DOLPHIN;
extern uint16 MI_SHARK, MI_SUBMARINE, MI_ESCALATORSTEP, MI_ESCALATORSTEP8;
extern uint16 MI_LOUNGE_WOOD_UP, MI_LOUNGE_TOWEL_UP, MI_LOUNGE_WOOD_DN, MI_LOTION;
extern uint16 MI_BEACHTOWEL01, MI_BEACHTOWEL02, MI_BEACHTOWEL03, MI_BEACHTOWEL04;
extern uint16 MI_BLIMP_NIGHT, MI_BLIMP_DAY, MI_YT_MAIN_BODY, MI_YT_MAIN_BODY2;
extern uint16 MI_SAMSITE, MI_SAMSITE2, MI_TRAINCROSSING, MI_TRAINCROSSING1;
extern uint16 MI_MAGNOCRANE, MI_CRANETROLLEY, MI_QUARRYCRANE_ARM, MI_OBJECTFORMAGNOCRANE1;
extern uint16 MI_OBJECTFORMAGNOCRANE2, MI_OBJECTFORMAGNOCRANE3, MI_OBJECTFORMAGNOCRANE4, MI_OBJECTFORMAGNOCRANE5;
extern uint16 MI_OBJECTFORBUILDINGSITECRANE1, MI_MAGNOCRANE_HOOK, MI_HARVESTERBODYPART1, MI_HARVESTERBODYPART2;
extern uint16 MI_HARVESTERBODYPART3, MI_HARVESTERBODYPART4, MI_GRASSHOUSE, MI_GASSTATION;
extern uint16 MI_GRASSPLANT, MI_CRANE_MAGNET, MI_CRANE_HARNESS, MI_QUARY_ROCK1;
extern uint16 MI_QUARY_ROCK2, MI_QUARY_ROCK3, MI_ATM, MI_DEAD_TIED_COP;
extern uint16 MI_WINDSOCK, MI_WRECKING_BALL, MI_FREEFALL_BOMB, MI_MINI_MAGNET;
extern uint16 MI_HANGING_CARCASS, MI_WONG_DISH, MI_GANG_DRINK, MI_GANG_SMOKE;
extern uint16 MI_TRAFFICLIGHTS_3, MI_TRAFFICLIGHTS_4, MI_TRAFFICLIGHTS_5, MI_TRAFFICLIGHTS_GAY;
extern uint16 MI_IMY_SHASH_WALL, MI_FLARE, MI_HYDRAULICS, MI_STEREO_UPGRADE;
extern uint16 MI_BASKETBALL, MI_POOL_CUE_BALL, MI_PUNCHBAG, MI_IMY_GRAY_CRATE;

// 0x55295C. The original is 169 unrolled calls; the table
// keeps the exact name/global order (duplicates included).
void MatchAllModelStrings() {
    static const struct {
        const char* name;
        uint16* id;
    } kMatches[] = {
        {"fire_hydrant", &MI_FIRE_HYDRANT},
        {"phonesign", &MI_PHONESIGN},
        {"noparkingsign1", &MI_NOPARKINGSIGN1},
        {"bussign1", &MI_BUSSIGN1},
        {"DYN_ROADBARRIER_6", &MI_ROADWORKBARRIER1},
        {"la_fuckcar1", &MI_ROADBLOCKFUCKEDCAR1},
        {"la_fuckcar2", &MI_ROADBLOCKFUCKEDCAR2},
        {"dump1", &MI_DUMP1},
        {"trafficcone", &MI_TRAFFICCONE},
        {"newsstand1", &MI_NEWSSTAND},
        {"postbox1", &MI_POSTBOX1},
        {"bin1", &MI_BIN},
        {"wastebin", &MI_WASTEBIN},
        {"phonebooth1", &MI_PHONEBOOTH1},
        {"parkingmeter", &MI_PARKINGMETER},
        {"parkingmeterg", &MI_PARKINGMETER2},
        {"mall_fans", &MI_MALLFAN},
        {"htl_fan_rotate_nt", &MI_HOTELFAN_NIGHT},
        {"htl_fan_rotate_dy", &MI_HOTELFAN_DAY},
        {"hotroomfan", &MI_HOTROOMFAN},
        {"trafficlight1", &MI_TRAFFICLIGHTS},
        {"MTraffic4", &MI_TRAFFICLIGHTS_VERTICAL},
        {"MTraffic1", &MI_TRAFFICLIGHTS_MIAMI},
        {"vgsstriptlights1", &MI_TRAFFICLIGHTS_VEGAS},
        {"MTraffic2", &MI_TRAFFICLIGHTS_TWOVERTICAL},
        {"lamppost1", &MI_SINGLESTREETLIGHTS1},
        {"lamppost2", &MI_SINGLESTREETLIGHTS2},
        {"lamppost3", &MI_SINGLESTREETLIGHTS3},
        {"doublestreetlght1", &MI_DOUBLESTREETLIGHTS},
        {"Streetlamp1", &MI_STREETLAMP1},
        {"Streetlamp2", &MI_STREETLAMP2},
        {"doc_crane_cab0", &MODELID_CRANE_1},
        {"doc_crane_cab01", &MODELID_CRANE_2},
        {"doc_crane_cab02", &MODELID_CRANE_3},
        {"doc_crane_cab03", &MODELID_CRANE_4},
        {"boatcranelg0", &MODELID_CRANE_5},
        {"LODnetopa0", &MODELID_CRANE_6},
        {"package1", &MI_COLLECTABLE1},
        {"Money", &MI_MONEY},
        {"barrel1", &MI_CARMINE},
        {"barrel2", &MI_NAUTICALMINE},
        {"DYN_TV_2", &MI_TELLY},
        {"briefcase", &MI_BRIEFCASE},
        {"wglasssmash", &MI_GLASS1},
        {"glassfx_composh", &MI_GLASS8},
        {"adrenaline", &MI_PICKUP_ADRENALINE},
        {"bodyarmour", &MI_PICKUP_BODYARMOUR},
        {"info", &MI_PICKUP_INFO},
        {"health", &MI_PICKUP_HEALTH},
        {"bonus", &MI_PICKUP_BONUS},
        {"bribe", &MI_PICKUP_BRIBE},
        {"killfrenzy", &MI_PICKUP_KILLFRENZY},
        {"camerapickup", &MI_PICKUP_CAMERA},
        {"gun_para", &MI_PICKUP_PARACHUTE},
        {"para_pack", &MI_PARACHUTE_BACKPACK},
        {"bigdollar", &MI_PICKUP_REVENUE},
        {"pickupsave", &MI_PICKUP_SAVEGAME},
        {"property_locked", &MI_PICKUP_PROPERTY},
        {"property_fsale", &MI_PICKUP_PROPERTY_FORSALE},
        {"clothesp", &MI_PICKUP_CLOTHES},
        {"killfrenzy2plyr", &MI_PICKUP_2P_KILLFRENZY},
        {"2player", &MI_PICKUP_2P_COOP},
        {"bollardlight", &MI_BOLLARDLIGHT},
        {"bar_barrier10", &MI_FENCE},
        {"bar_barrier12", &MI_FENCE2},
        {"bouy", &MI_BUOY},
        {"parktable1", &MI_PARKTABLE},
        {"CJ_OYSTER", &MI_OYSTER},
        {"cj_horse_Shoe", &MI_HORSESHOE},
        {"wheel_or1", &MI_OFFROAD_WHEEL},
        {"nto_b_s", &MI_NITRO_BOTTLE_SMALL},
        {"nto_b_l", &MI_NITRO_BOTTLE_LARGE},
        {"nto_b_tw", &MI_NITRO_BOTTLE_DOUBLE},
        {"lamppost1", &MI_LAMPPOST1},
        {"veg_palm04", &MI_VEG_PALM01},
        {"veg_palwee02", &MI_VEG_PALM02},
        {"veg_palmkbb11", &MI_VEG_PALM03},
        {"veg_palmkb4", &MI_VEG_PALM04},
        {"veg_palm02", &MI_VEG_PALM05},
        {"veg_palmkb3", &MI_VEG_PALM06},
        {"veg_palmbig14", &MI_VEG_PALM07},
        {"veg_palm01", &MI_VEG_PALM08},
        {"mlamppost", &MI_MLAMPPOST},
        {"roadworkbarrier1", &MI_BARRIER1},
        {"littleha_police", &MI_LITTLEHA_POLICE},
        {"telgrphpole02", &MI_TELPOLE02},
        {"trafficlight1", &MI_TRAFFICLIGHT01},
        {"parkbench1", &MI_PARKBENCH},
        {"Money", &MI_MONEY},
        {"od_lightbeam", &MI_LIGHTBEAM},
        {"ap_radar1_01", &MI_AIRPORTRADAR},
        {"rcbomb", &MI_RCBOMB},
        {"beachball", &MI_BEACHBALL},
        {"sandcastle1", &MI_SANDCASTLE1},
        {"sandcastle2", &MI_SANDCASTLE2},
        {"jellyfish", &MI_JELLYFISH},
        {"jellyfish01", &MI_JELLYFISH01},
        {"fish1single", &MI_FISH1SINGLE},
        {"fish1s", &MI_FISH1S},
        {"fish2single", &MI_FISH2SINGLE},
        {"fish2s", &MI_FISH2S},
        {"fish3single", &MI_FISH3SINGLE},
        {"fish3s", &MI_FISH3S},
        {"turtle", &MI_TURTLE},
        {"dolphin", &MI_DOLPHIN},
        {"shark", &MI_SHARK},
        {"submarine", &MI_SUBMARINE},
        {"Esc_step", &MI_ESCALATORSTEP},
        {"Esc_step8", &MI_ESCALATORSTEP8},
        {"lounge_wood_up", &MI_LOUNGE_WOOD_UP},
        {"lounge_towel_up", &MI_LOUNGE_TOWEL_UP},
        {"lounge_wood_dn", &MI_LOUNGE_WOOD_DN},
        {"lotion", &MI_LOTION},
        {"beachtowel01", &MI_BEACHTOWEL01},
        {"beachtowel02", &MI_BEACHTOWEL02},
        {"beachtowel03", &MI_BEACHTOWEL03},
        {"beachtowel04", &MI_BEACHTOWEL04},
        {"blimp_night", &MI_BLIMP_NIGHT},
        {"blimp_day", &MI_BLIMP_DAY},
        {"yt_main_body", &MI_YT_MAIN_BODY},
        {"yt_main_body2", &MI_YT_MAIN_BODY2},
        {"mil_samsite", &MI_SAMSITE},
        {"samsite_SFXRF", &MI_SAMSITE2},
        {"traincross2", &MI_TRAINCROSSING},
        {"traincross1", &MI_TRAINCROSSING1},
        {"MagnoCrane_03", &MI_MAGNOCRANE},
        {"TwrCrane_M_02", &MI_CRANETROLLEY},
        {"quarry_cranearm", &MI_QUARRYCRANE_ARM},
        {"kmb_container_red", &MI_OBJECTFORMAGNOCRANE1},
        {"kmb_container_yel", &MI_OBJECTFORMAGNOCRANE2},
        {"kmb_container_blue", &MI_OBJECTFORMAGNOCRANE3},
        {"barrel4", &MI_OBJECTFORMAGNOCRANE4},
        {"kmb_container_open", &MI_OBJECTFORMAGNOCRANE5},
        {"blockpallet", &MI_OBJECTFORBUILDINGSITECRANE1},
        {"magnocrane5_SFS", &MI_MAGNOCRANE_HOOK},
        {"kmb_deadarm", &MI_HARVESTERBODYPART1},
        {"kmb_deadleg", &MI_HARVESTERBODYPART2},
        {"kmb_deadhead", &MI_HARVESTERBODYPART3},
        {"kmb_deadtorso", &MI_HARVESTERBODYPART4},
        {"grasshouse", &MI_GRASSHOUSE},
        {"sw_gas01", &MI_GASSTATION},
        {"grassplant", &MI_GRASSPLANT},
        {"INDUS_MAGNET", &MI_CRANE_MAGNET},
        {"CJ_PLAYER_HARNESS", &MI_CRANE_HARNESS},
        {"dyn_quarryrock01", &MI_QUARY_ROCK1},
        {"dyn_quarryrock02", &MI_QUARY_ROCK2},
        {"dyn_quarryrock03", &MI_QUARY_ROCK3},
        {"KMB_ATM3", &MI_ATM},
        {"dead_tied_cop", &MI_DEAD_TIED_COP},
        {"bonyrd_windsock", &MI_WINDSOCK},
        {"DYN_WREKING_BALL", &MI_WRECKING_BALL},
        {"bomb", &MI_FREEFALL_BOMB},
        {"mini_magnet", &MI_MINI_MAGNET},
        {"ab_carcass", &MI_HANGING_CARCASS},
        {"wong_dish", &MI_WONG_DISH},
        {"CJ_BEAR_BOTTLE", &MI_GANG_DRINK},
        {"CJ_CIGGY", &MI_GANG_SMOKE},
        {"CJ_TRAFFIC_LIGHT3", &MI_TRAFFICLIGHTS_3},
        {"CJ_TRAFFIC_LIGHT4", &MI_TRAFFICLIGHTS_4},
        {"CJ_TRAFFIC_LIGHT5", &MI_TRAFFICLIGHTS_5},
        {"GAY_TRAFFIC_LIGHT", &MI_TRAFFICLIGHTS_GAY},
        {"imy_shash_wall", &MI_IMY_SHASH_WALL},
        {"flare", &MI_FLARE},
        {"hydralics", &MI_HYDRAULICS},
        {"stereo", &MI_STEREO_UPGRADE},
        {"BBALL_COL", &MI_BASKETBALL},
        {"k_poolballcue", &MI_POOL_CUE_BALL},
        {"punchbagnu", &MI_PUNCHBAG},
        {"imy_bbox", &MI_IMY_GRAY_CRATE},
    };
    for (const auto& match : kMatches)
        CModelInfo::GetModelInfoUInt16(match.name, match.id);
}

// 0x55469C, file-static in the original; asm label keeps the
// _ZL mangling with global binding (see header note).
RwTexture* MoveTexturesCB(RwTexture* texture, void* data)
    asm("_ZL14MoveTexturesCBP9RwTexturePv");
RwTexture* MoveTexturesCB(RwTexture* texture, void* data) {
    RwTexDictionaryAddTexture(
        static_cast<RwTexDictionary*>(data), texture);
    return texture;
}

namespace {

void SetFlagBit(uint16& flags, uint16 mask, bool on) {
    flags = static_cast<uint16>(on ? (flags | mask)
                                   : (flags & ~mask));
}

// Shared head of all three Set*ModelInfoFlags (TERAMATI,
// inlined in each; bit6 is the inverted one).
void SetBaseFlags(CBaseModelInfo* modelInfo, uint32 flags) {
    uint16& mFlags = modelInfo->m_flags;
    SetFlagBit(mFlags, 0x2, (flags & 0xC) != 0);
    SetFlagBit(mFlags, 0x4, (flags & 0x8) != 0);
    SetFlagBit(mFlags, 0x8, (flags & 0x40) != 0);
    SetFlagBit(mFlags, 0x10, (flags & 0x80) != 0);
    SetFlagBit(mFlags, 0x40, (flags & 0x200000) == 0);
}

void SetTypeField(uint16& mFlags, uint32 type) {
    mFlags = static_cast<uint16>((mFlags & ~0x7800u) |
                                 (type << 11));
}

} // namespace

// 0x5564C0
void SetBaseModelInfoFlags(CBaseModelInfo* modelInfo,
                           uint32 flags) {
    SetBaseFlags(modelInfo, flags);
}

// 0x556530. Type-field priority is last-writer-wins in the
// original's csel chain (TERAMATI, see header).
void SetAtomicModelInfoFlags(CAtomicModelInfo* modelInfo,
                             uint32 flags) {
    SetBaseFlags(modelInfo, flags);
    uint16& mFlags = modelInfo->m_flags;
    SetFlagBit(mFlags, 0x100, (flags & 0x1) != 0);
    if (flags & 0x4000)
        SetTypeField(mFlags, 2);
    else if (flags & 0x2000)
        SetTypeField(mFlags, 1);
    else if (flags & 0x800)
        SetTypeField(mFlags, 7);
    else if (flags & 0x400)
        SetTypeField(mFlags, 5);
    else if (flags & 0x200)
        SetTypeField(mFlags, 4);
    SetFlagBit(mFlags, 0x400, (flags & 0x8000) != 0);
    if (flags & 0x80000)
        SetTypeField(mFlags, 10);
    else if (flags & 0x400000)
        SetTypeField(mFlags, 11);
    else if (flags & 0x100000)
        SetTypeField(mFlags, 6);
}

// 0x55665C
void SetClumpModelInfoFlags(CClumpModelInfo* modelInfo,
                            uint32 flags) {
    SetBaseFlags(modelInfo, flags);
    SetFlagBit(modelInfo->m_flags, 0x400, (flags & 0x20) != 0);
}

// 0x5572F4: empty in the original, *id untouched.
void MatchModelStringUint16(char*, uint16*) {}

// 0x5585FC
RwTexture* CreateCarColourTexture(uint8 r, uint8 g, uint8 b) {
    RwImage* image = RwImageCreate(2, 2, 32);
    uint8* pixels =
        static_cast<uint8*>(CMemoryMgr::Malloc(16));
    for (int32 i = 0; i < 4; i++) {
        pixels[i * 4 + 0] = r;
        pixels[i * 4 + 1] = g;
        pixels[i * 4 + 2] = b;
        pixels[i * 4 + 3] = 0xFF;
    }
    image->cpPixels = pixels;
    image->stride = 8;
    int32 width, height, depth, flags;
    RwImageFindRasterFormat(image, 4, &width, &height, &depth,
                            &flags);
    RwRaster* raster =
        RwRasterCreate(width, height, depth, flags);
    RwRasterSetFromImage(raster, image);
    RwImageDestroy(image);
    CMemoryMgr::Free(pixels);
    return RwTextureCreate(raster);
}
