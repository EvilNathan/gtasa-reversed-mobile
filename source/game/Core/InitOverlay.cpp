#include "InitOverlay.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "FileLoader.h" // CFileLoader::LoadLine
#include "FileMgr.h"    // CFileMgr::OpenFile/Seek/ReadBytes/CloseFile
#include "Game.h"       // CGame::InitialiseRenderWare
#include "Skeleton.h"   // RsRwInitialize/RsTimer
#include "Streaming.h"  // CStreaming::LoadScene
#include "World.h"      // CWorld::Players (CPlayerInfo::pPed)

// InitOverlay implementation reversed from the locked arm64
// libGTASA.so (SHA-256 12527bfd...c6af11, verified),
// disassembly 0x55B648..0x55B668, 0x55B838..0x55B978,
// 0x55B978..0x55BA30, 0x55BDCC..0x55BFEC, 0x55C2BC..0x55C2C4,
// 0x55E6D0..0x55EC48 and 0x55F48C..0x55F544. Status: reversed,
// NOT verified on device. PLT callees resolved via .rela.plt
// GOT entries (TERAMATI): RsRwInitialize 0x5D4ACC, RsTimer
// 0x5D4830, srand, CFileMgr::OpenFile 0x4D2B74, Seek 0x4D2CDC,
// ReadBytes 0x4D2C8C, CloseFile 0x4D2F4C, strncmp/strncpy/
// sscanf, LoadingScreen 0x4D85AC, RwCameraCreate 0x26D454,
// RwFrameCreate 0x26F9E0, _rwObjectHasFrameSetFrame 0x275CF0,
// RwRasterCreate 0x272E34, CameraDestroy 0x6F80C0,
// RpLightCreate 0x2BE078, RpLightSetColor 0x2BD930,
// RpLightSetRadius 0x2BD900, RwFrameRotate 0x270204,
// RpWorldAddLight 0x2C8588, CFileLoader::LoadLine 0x4D007C,
// CStreaming::LoadScene 0x396EEC. Strings TERAMATI:
// "models\coll\peds.col" 0x7599C0, "rb" 0x73E378,
// "grandtheftauto3" 0x7599B0, "Invalid version" 0x7599D5,
// "playercoords.txt" 0x7599F9, "r" 0x745FD1, "%f%f%f"
// 0x759A0A, rotate angle 160.0f at 0x7390A4. Globals via GOT
// relocations: version_name 0xBC278A (size 0x40), pAmbient
// 0xD282B0, pDirect 0xD282B8, pExtraDirectionals 0xD282C0,
// CWorld::Players 0xBDC738, and the 116 MI_* below.

struct RwFrame;  // baframe.h, size 0xC8
struct RwRaster; // baraster.h, size 0x48
struct RpLight;  // balight.h, size 0x68 (RwWorldObj.h)

// RwRGBAReal (bacolor.h, size 0x10, DWARF). Minimal local copy:
// the canonical one in Renderer/PostEffects.h cannot be
// included next to the Core headers above (duplicate RwRGBA /
// RwRaster; dedupe at integration). Mangling is identical.
struct RwRGBAReal {
    float red;   // 0x00
    float green; // 0x04
    float blue;  // 0x08
    float alpha; // 0x0C
};
VALIDATE_SIZE(RwRGBAReal, 0x10);
VALIDATE_OFFSET(RwRGBAReal, alpha, 0xC);

// RwV3d (batypes.h, size 0x0C) — same dedupe note as above;
// Maths/Quaternion.h (via Streaming.h) already defines it, so
// RwFrameRotate below takes that canonical type.
enum RwOpCombineType : int32; // bamatrix.h; value 1 used here

// External dependencies (mangled names/addresses TERAMATI).
void LoadingScreen(const char* title, const char* text,
                   const char* unused); // 0x4D85AC
extern char version_name[0x40];         // 0xBC278A
RwCamera* RwCameraCreate();             // 0x26D454
RwFrame* RwFrameCreate();               // 0x26F9E0
void _rwObjectHasFrameSetFrame(void* object,
                               RwFrame* frame); // 0x275CF0
RwRaster* RwRasterCreate(int32 width, int32 height, int32 depth,
                         int32 flags);          // 0x272E34
void CameraDestroy(RwCamera* camera);           // 0x6F80C0
RpLight* RpLightCreate(int32 type);             // 0x2BE078
RpLight* RpLightSetColor(RpLight* light,
                         const RwRGBAReal* colour); // 0x2BD930
RpLight* RpLightSetRadius(RpLight* light,
                          float radius);            // 0x2BD900
RwFrame* RwFrameRotate(RwFrame* frame, const RwV3d* axis,
                       float angle,
                       RwOpCombineType combine); // 0x270204
RpWorld* RpWorldAddLight(RpWorld* world,
                         RpLight* light); // 0x2C8588
extern RpLight* pAmbient;                 // 0xD282B0
extern RpLight* pDirect;                  // 0xD282B8
extern RpLight* pExtraDirectionals[3];    // 0xD282C0

namespace {

// Byte-offset field access (canonical layouts in
// Renderer/RwWorldObj.h; see header note).
template <typename T>
T& At(void* base, int32 offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) +
                                 offset);
}

} // namespace

// 0x55B648
int32 Initialise3D(void* param) {
    if (!RsRwInitialize(param))
        return 0;
    return CGame::InitialiseRenderWare() ? 1 : 0;
}

// 0x55B838. Initialise3D(nullptr) is inlined in the original.
void GameInit() {
    Initialise3D(nullptr);
    std::srand(RsTimer());
}

// 0x55B85C
void ValidateVersion() {
    unsigned long long file =
        CFileMgr::OpenFile("models\\coll\\peds.col", "rb");
    if (file) {
        char text[128];
        CFileMgr::Seek(file, 100, 0);
        for (int32 i = 0; i < 128; i++) {
            CFileMgr::ReadBytes(file, &text[i], 1);
            uint8 raw = static_cast<uint8>(text[i]);
            text[i] = static_cast<char>(raw - 0x17);
            if (raw == 0x17)
                break;
            // Seek runs even after the 128th byte (TERAMATI).
            CFileMgr::Seek(file, 99, 1);
        }
        if (std::strncmp(text, "grandtheftauto3", 15) == 0) {
            std::strncpy(version_name, text + 15, 0x40);
            CFileMgr::CloseFile(file);
            return;
        }
    }
    LoadingScreen("Invalid version", nullptr, nullptr);
    for (;;) {
    }
}

// 0x55B978
RwCamera* CameraCreate(int32 width, int32 height,
                       int32 createZBuffer) {
    RwCamera* camera = RwCameraCreate();
    if (camera) {
        _rwObjectHasFrameSetFrame(camera, RwFrameCreate());
        At<RwRaster*>(camera, 0x80) =
            RwRasterCreate(width, height, 0, 2);
        if (createZBuffer)
            At<RwRaster*>(camera, 0x88) =
                RwRasterCreate(width, height, 0, 1);
        RwRaster* frameBuffer = At<RwRaster*>(camera, 0x80);
        if (At<RwFrame*>(camera, 0x08) && frameBuffer &&
            At<void*>(frameBuffer, 0x00) &&
            (!createZBuffer ||
             (At<RwRaster*>(camera, 0x88) &&
              At<void*>(At<RwRaster*>(camera, 0x88), 0x00))))
            return camera;
    }
    // Also reached with camera == nullptr (TERAMATI quirk).
    CameraDestroy(camera);
    return nullptr;
}

namespace {

// Shared head of the five LightsCreate lights. The colour
// alpha is deliberately left uninitialised, as in the
// original stack frame (TERAMATI).
RpLight* CreateLight(int32 type, uint8 flags, float red,
                     float green, float blue) {
    RpLight* light = RpLightCreate(type);
    At<uint8>(light, 0x02) = flags; // object.object.flags
    RwRGBAReal colour;
    colour.red = red;
    colour.green = green;
    colour.blue = blue;
    RpLightSetColor(light, &colour);
    return light;
}

void FrameLight(RpLight* light) {
    RpLightSetRadius(light, 2.0f);
    _rwObjectHasFrameSetFrame(light, RwFrameCreate());
}

} // namespace

// 0x55BDCC
RpWorld* LightsCreate(RpWorld* world) {
    if (!world)
        return world;
    pAmbient = CreateLight(2, 1, 0.25f, 0.25f, 0.2f);
    pDirect = CreateLight(1, 1, 1.0f, 0.85f, 0.45f);
    RpLightSetRadius(pDirect, 2.0f);
    RwFrame* frame = RwFrameCreate();
    _rwObjectHasFrameSetFrame(pDirect, frame);
    RwV3d axis = {1.0f, 1.0f, 0.0f};
    RwFrameRotate(frame, &axis, 160.0f,
                  static_cast<RwOpCombineType>(1));
    RpWorldAddLight(world, pAmbient);
    RpWorldAddLight(world, pDirect);
    for (int32 i = 0; i < 3; i++) {
        pExtraDirectionals[i] =
            CreateLight(1, 0, 1.0f, 0.5f, 0.0f);
        FrameLight(pExtraDirectionals[i]);
        RpWorldAddLight(world, pExtraDirectionals[i]);
    }
    return world;
}

// 0x55C2BC
bool DoHaspChecks() {
    return true;
}

// MI_*/MODELID_* model-index globals (uint16, size 2 each;
// defined by their owning TU, extern here exactly as in
// FileLoaderOverlay.cpp).
extern uint16 MI_TRAFFICLIGHTS, MI_TRAFFICLIGHTS_VERTICAL, MI_TRAFFICLIGHTS_MIAMI, MI_TRAFFICLIGHTS_VEGAS;
extern uint16 MI_TRAFFICLIGHTS_TWOVERTICAL, MI_SINGLESTREETLIGHTS1, MI_SINGLESTREETLIGHTS2, MI_SINGLESTREETLIGHTS3;
extern uint16 MI_DOUBLESTREETLIGHTS, MI_STREETLAMP1, MI_STREETLAMP2, MODELID_CRANE_1;
extern uint16 MODELID_CRANE_2, MODELID_CRANE_3, MODELID_CRANE_4, MODELID_CRANE_5;
extern uint16 MODELID_CRANE_6, MI_PARKINGMETER, MI_PARKINGMETER2, MI_MALLFAN;
extern uint16 MI_HOTELFAN_NIGHT, MI_HOTELFAN_DAY, MI_HOTROOMFAN, MI_PHONEBOOTH1;
extern uint16 MI_WASTEBIN, MI_BIN, MI_POSTBOX1, MI_NEWSSTAND;
extern uint16 MI_TRAFFICCONE, MI_DUMP1, MI_ROADWORKBARRIER1, MI_ROADBLOCKFUCKEDCAR1;
extern uint16 MI_ROADBLOCKFUCKEDCAR2, MI_BUSSIGN1, MI_NOPARKINGSIGN1, MI_PHONESIGN;
extern uint16 MI_FIRE_HYDRANT, MI_COLLECTABLE1, MI_MONEY, MI_CARMINE;
extern uint16 MI_NAUTICALMINE, MI_TELLY, MI_BRIEFCASE, MI_GLASS1;
extern uint16 MI_GLASS8, MI_EXPLODINGBARREL, MI_PICKUP_ADRENALINE, MI_PICKUP_BODYARMOUR;
extern uint16 MI_PICKUP_INFO, MI_PICKUP_HEALTH, MI_PICKUP_PROPERTY, MI_PICKUP_PROPERTY_FORSALE;
extern uint16 MI_PICKUP_BONUS, MI_PICKUP_BRIBE, MI_PICKUP_KILLFRENZY, MI_PICKUP_CAMERA;
extern uint16 MI_PICKUP_PARACHUTE, MI_PICKUP_REVENUE, MI_PICKUP_SAVEGAME, MI_PICKUP_CLOTHES;
extern uint16 MI_PICKUP_2P_KILLFRENZY, MI_PICKUP_2P_COOP, MI_BOLLARDLIGHT, MI_PARACHUTE_BACKPACK;
extern uint16 MI_OYSTER, MI_HORSESHOE, MI_LAMPPOST1, MI_MLAMPPOST;
extern uint16 MI_BARRIER1, MI_LITTLEHA_POLICE, MI_TELPOLE02, MI_TRAFFICLIGHT01;
extern uint16 MI_PARKBENCH, MI_LIGHTBEAM, MI_AIRPORTRADAR, MI_RCBOMB;
extern uint16 MI_BEACHBALL, MI_SANDCASTLE1, MI_SANDCASTLE2, MI_JELLYFISH;
extern uint16 MI_JELLYFISH01, MI_FISH1SINGLE, MI_FISH1S, MI_FISH2SINGLE;
extern uint16 MI_FISH2S, MI_FISH3SINGLE, MI_FISH3S, MI_TURTLE;
extern uint16 MI_DOLPHIN, MI_SHARK, MI_SUBMARINE, MI_ESCALATORSTEP;
extern uint16 MI_ESCALATORSTEP8, MI_LOUNGE_WOOD_UP, MI_LOUNGE_TOWEL_UP, MI_LOUNGE_WOOD_DN;
extern uint16 MI_LOTION, MI_BEACHTOWEL01, MI_BEACHTOWEL02, MI_BEACHTOWEL03;
extern uint16 MI_BEACHTOWEL04, MI_BLIMP_NIGHT, MI_BLIMP_DAY, MI_YT_MAIN_BODY;
extern uint16 MI_YT_MAIN_BODY2, MI_TRAFFICLIGHTS_3, MI_TRAFFICLIGHTS_4, MI_TRAFFICLIGHTS_5;
extern uint16 MI_TRAFFICLIGHTS_GAY, MI_IMY_SHASH_WALL, MI_HYDRAULICS, MI_STEREO_UPGRADE;
extern uint16 MI_BASKETBALL, MI_POOL_CUE_BALL, MI_PUNCHBAG, MI_IMY_GRAY_CRATE;

// Definisi storage TU ini (audit adapter dua-sisi):
// sebelumnya hanya extern di semua TU, sehingga referensi
// rev mengikat objek libGTASA.so asli dan rev_<nama>
// adapter tidak ada. Ukuran/alamat/init symtab+.data asli
// persis (TERAMATI); .bss nol.
// MI_* 164 sisa (167 symtab - MI_ESCALATORSTEP{,8} yang
// sudah terdefinisi di Escalator.cpp - MI_RHYMESBOOK yang
// tidak direferensi source/adapter, orig-only) +
// MODELID_CRANE_1..6 blok .data int16 yang sama: init
// 0xFFFF persis byte .data asli untuk semuanya (TERAMATI).
uint16 MODELID_CRANE_1 asm("MODELID_CRANE_1") = 0xFFFF; // 0x8861de
uint16 MODELID_CRANE_2 asm("MODELID_CRANE_2") = 0xFFFF; // 0x8861e0
uint16 MODELID_CRANE_3 asm("MODELID_CRANE_3") = 0xFFFF; // 0x8861e2
uint16 MODELID_CRANE_4 asm("MODELID_CRANE_4") = 0xFFFF; // 0x8861e4
uint16 MODELID_CRANE_5 asm("MODELID_CRANE_5") = 0xFFFF; // 0x8861e6
uint16 MODELID_CRANE_6 asm("MODELID_CRANE_6") = 0xFFFF; // 0x8861e8
uint16 MI_TRAFFICLIGHTS asm("MI_TRAFFICLIGHTS") = 0xFFFF; // 0x8861c0
uint16 MI_TRAFFICLIGHTS_VERTICAL asm("MI_TRAFFICLIGHTS_VERTICAL") = 0xFFFF; // 0x8861c2
uint16 MI_TRAFFICLIGHTS_MIAMI asm("MI_TRAFFICLIGHTS_MIAMI") = 0xFFFF; // 0x8861c4
uint16 MI_TRAFFICLIGHTS_VEGAS asm("MI_TRAFFICLIGHTS_VEGAS") = 0xFFFF; // 0x8861c6
uint16 MI_TRAFFICLIGHTS_TWOVERTICAL asm("MI_TRAFFICLIGHTS_TWOVERTICAL") = 0xFFFF; // 0x8861c8
uint16 MI_TRAFFICLIGHTS_3 asm("MI_TRAFFICLIGHTS_3") = 0xFFFF; // 0x8861ca
uint16 MI_TRAFFICLIGHTS_4 asm("MI_TRAFFICLIGHTS_4") = 0xFFFF; // 0x8861cc
uint16 MI_TRAFFICLIGHTS_5 asm("MI_TRAFFICLIGHTS_5") = 0xFFFF; // 0x8861ce
uint16 MI_TRAFFICLIGHTS_GAY asm("MI_TRAFFICLIGHTS_GAY") = 0xFFFF; // 0x8861d0
uint16 MI_SINGLESTREETLIGHTS1 asm("MI_SINGLESTREETLIGHTS1") = 0xFFFF; // 0x8861d2
uint16 MI_SINGLESTREETLIGHTS2 asm("MI_SINGLESTREETLIGHTS2") = 0xFFFF; // 0x8861d4
uint16 MI_SINGLESTREETLIGHTS3 asm("MI_SINGLESTREETLIGHTS3") = 0xFFFF; // 0x8861d6
uint16 MI_DOUBLESTREETLIGHTS asm("MI_DOUBLESTREETLIGHTS") = 0xFFFF; // 0x8861d8
uint16 MI_STREETLAMP1 asm("MI_STREETLAMP1") = 0xFFFF; // 0x8861da
uint16 MI_STREETLAMP2 asm("MI_STREETLAMP2") = 0xFFFF; // 0x8861dc
uint16 MI_PARKINGMETER asm("MI_PARKINGMETER") = 0xFFFF; // 0x8861ea
uint16 MI_PARKINGMETER2 asm("MI_PARKINGMETER2") = 0xFFFF; // 0x8861ec
uint16 MI_MALLFAN asm("MI_MALLFAN") = 0xFFFF; // 0x8861ee
uint16 MI_HOTELFAN_NIGHT asm("MI_HOTELFAN_NIGHT") = 0xFFFF; // 0x8861f0
uint16 MI_HOTELFAN_DAY asm("MI_HOTELFAN_DAY") = 0xFFFF; // 0x8861f2
uint16 MI_HOTROOMFAN asm("MI_HOTROOMFAN") = 0xFFFF; // 0x8861f4
uint16 MI_PHONEBOOTH1 asm("MI_PHONEBOOTH1") = 0xFFFF; // 0x8861f6
uint16 MI_WASTEBIN asm("MI_WASTEBIN") = 0xFFFF; // 0x8861f8
uint16 MI_BIN asm("MI_BIN") = 0xFFFF; // 0x8861fa
uint16 MI_POSTBOX1 asm("MI_POSTBOX1") = 0xFFFF; // 0x8861fc
uint16 MI_NEWSSTAND asm("MI_NEWSSTAND") = 0xFFFF; // 0x8861fe
uint16 MI_TRAFFICCONE asm("MI_TRAFFICCONE") = 0xFFFF; // 0x886200
uint16 MI_DUMP1 asm("MI_DUMP1") = 0xFFFF; // 0x886202
uint16 MI_ROADWORKBARRIER1 asm("MI_ROADWORKBARRIER1") = 0xFFFF; // 0x886204
uint16 MI_ROADBLOCKFUCKEDCAR1 asm("MI_ROADBLOCKFUCKEDCAR1") = 0xFFFF; // 0x886206
uint16 MI_ROADBLOCKFUCKEDCAR2 asm("MI_ROADBLOCKFUCKEDCAR2") = 0xFFFF; // 0x886208
uint16 MI_BUSSIGN1 asm("MI_BUSSIGN1") = 0xFFFF; // 0x88620a
uint16 MI_NOPARKINGSIGN1 asm("MI_NOPARKINGSIGN1") = 0xFFFF; // 0x88620c
uint16 MI_PHONESIGN asm("MI_PHONESIGN") = 0xFFFF; // 0x88620e
uint16 MI_FIRE_HYDRANT asm("MI_FIRE_HYDRANT") = 0xFFFF; // 0x886210
uint16 MI_COLLECTABLE1 asm("MI_COLLECTABLE1") = 0xFFFF; // 0x886212
uint16 MI_MONEY asm("MI_MONEY") = 0xFFFF; // 0x886214
uint16 MI_CARMINE asm("MI_CARMINE") = 0xFFFF; // 0x886216
uint16 MI_NAUTICALMINE asm("MI_NAUTICALMINE") = 0xFFFF; // 0x886218
uint16 MI_TELLY asm("MI_TELLY") = 0xFFFF; // 0x88621a
uint16 MI_BRIEFCASE asm("MI_BRIEFCASE") = 0xFFFF; // 0x88621c
uint16 MI_GLASS1 asm("MI_GLASS1") = 0xFFFF; // 0x88621e
uint16 MI_GLASS8 asm("MI_GLASS8") = 0xFFFF; // 0x886220
uint16 MI_EXPLODINGBARREL asm("MI_EXPLODINGBARREL") = 0xFFFF; // 0x886222
uint16 MI_PICKUP_ADRENALINE asm("MI_PICKUP_ADRENALINE") = 0xFFFF; // 0x886224
uint16 MI_PICKUP_BODYARMOUR asm("MI_PICKUP_BODYARMOUR") = 0xFFFF; // 0x886226
uint16 MI_PICKUP_INFO asm("MI_PICKUP_INFO") = 0xFFFF; // 0x886228
uint16 MI_PICKUP_HEALTH asm("MI_PICKUP_HEALTH") = 0xFFFF; // 0x88622a
uint16 MI_PICKUP_BONUS asm("MI_PICKUP_BONUS") = 0xFFFF; // 0x88622c
uint16 MI_PICKUP_BRIBE asm("MI_PICKUP_BRIBE") = 0xFFFF; // 0x88622e
uint16 MI_PICKUP_KILLFRENZY asm("MI_PICKUP_KILLFRENZY") = 0xFFFF; // 0x886230
uint16 MI_PICKUP_CAMERA asm("MI_PICKUP_CAMERA") = 0xFFFF; // 0x886232
uint16 MI_PICKUP_PARACHUTE asm("MI_PICKUP_PARACHUTE") = 0xFFFF; // 0x886234
uint16 MI_PICKUP_REVENUE asm("MI_PICKUP_REVENUE") = 0xFFFF; // 0x886236
uint16 MI_PICKUP_SAVEGAME asm("MI_PICKUP_SAVEGAME") = 0xFFFF; // 0x886238
uint16 MI_PICKUP_PROPERTY asm("MI_PICKUP_PROPERTY") = 0xFFFF; // 0x88623a
uint16 MI_PICKUP_PROPERTY_FORSALE asm("MI_PICKUP_PROPERTY_FORSALE") = 0xFFFF; // 0x88623c
uint16 MI_PICKUP_CLOTHES asm("MI_PICKUP_CLOTHES") = 0xFFFF; // 0x88623e
uint16 MI_PICKUP_2P_KILLFRENZY asm("MI_PICKUP_2P_KILLFRENZY") = 0xFFFF; // 0x886240
uint16 MI_PICKUP_2P_COOP asm("MI_PICKUP_2P_COOP") = 0xFFFF; // 0x886242
uint16 MI_BOLLARDLIGHT asm("MI_BOLLARDLIGHT") = 0xFFFF; // 0x886244
uint16 MI_FENCE asm("MI_FENCE") = 0xFFFF; // 0x886246
uint16 MI_FENCE2 asm("MI_FENCE2") = 0xFFFF; // 0x886248
uint16 MI_BUOY asm("MI_BUOY") = 0xFFFF; // 0x88624a
uint16 MI_PARKTABLE asm("MI_PARKTABLE") = 0xFFFF; // 0x88624c
uint16 MI_LAMPPOST1 asm("MI_LAMPPOST1") = 0xFFFF; // 0x88624e
uint16 MI_VEG_PALM01 asm("MI_VEG_PALM01") = 0xFFFF; // 0x886250
uint16 MI_VEG_PALM02 asm("MI_VEG_PALM02") = 0xFFFF; // 0x886252
uint16 MI_VEG_PALM03 asm("MI_VEG_PALM03") = 0xFFFF; // 0x886254
uint16 MI_VEG_PALM04 asm("MI_VEG_PALM04") = 0xFFFF; // 0x886256
uint16 MI_VEG_PALM05 asm("MI_VEG_PALM05") = 0xFFFF; // 0x886258
uint16 MI_VEG_PALM06 asm("MI_VEG_PALM06") = 0xFFFF; // 0x88625a
uint16 MI_VEG_PALM07 asm("MI_VEG_PALM07") = 0xFFFF; // 0x88625c
uint16 MI_VEG_PALM08 asm("MI_VEG_PALM08") = 0xFFFF; // 0x88625e
uint16 MI_MLAMPPOST asm("MI_MLAMPPOST") = 0xFFFF; // 0x886260
uint16 MI_BARRIER1 asm("MI_BARRIER1") = 0xFFFF; // 0x886262
uint16 MI_LITTLEHA_POLICE asm("MI_LITTLEHA_POLICE") = 0xFFFF; // 0x886264
uint16 MI_TELPOLE02 asm("MI_TELPOLE02") = 0xFFFF; // 0x886266
uint16 MI_TRAFFICLIGHT01 asm("MI_TRAFFICLIGHT01") = 0xFFFF; // 0x886268
uint16 MI_PARKBENCH asm("MI_PARKBENCH") = 0xFFFF; // 0x88626a
uint16 MI_LIGHTBEAM asm("MI_LIGHTBEAM") = 0xFFFF; // 0x88626c
uint16 MI_AIRPORTRADAR asm("MI_AIRPORTRADAR") = 0xFFFF; // 0x88626e
uint16 MI_RCBOMB asm("MI_RCBOMB") = 0xFFFF; // 0x886270
uint16 MI_BEACHBALL asm("MI_BEACHBALL") = 0xFFFF; // 0x886272
uint16 MI_SANDCASTLE1 asm("MI_SANDCASTLE1") = 0xFFFF; // 0x886274
uint16 MI_SANDCASTLE2 asm("MI_SANDCASTLE2") = 0xFFFF; // 0x886276
uint16 MI_JELLYFISH asm("MI_JELLYFISH") = 0xFFFF; // 0x886278
uint16 MI_JELLYFISH01 asm("MI_JELLYFISH01") = 0xFFFF; // 0x88627a
uint16 MI_FISH1SINGLE asm("MI_FISH1SINGLE") = 0xFFFF; // 0x88627c
uint16 MI_FISH1S asm("MI_FISH1S") = 0xFFFF; // 0x88627e
uint16 MI_FISH2SINGLE asm("MI_FISH2SINGLE") = 0xFFFF; // 0x886280
uint16 MI_FISH2S asm("MI_FISH2S") = 0xFFFF; // 0x886282
uint16 MI_FISH3SINGLE asm("MI_FISH3SINGLE") = 0xFFFF; // 0x886284
uint16 MI_FISH3S asm("MI_FISH3S") = 0xFFFF; // 0x886286
uint16 MI_TURTLE asm("MI_TURTLE") = 0xFFFF; // 0x886288
uint16 MI_DOLPHIN asm("MI_DOLPHIN") = 0xFFFF; // 0x88628a
uint16 MI_SHARK asm("MI_SHARK") = 0xFFFF; // 0x88628c
uint16 MI_SUBMARINE asm("MI_SUBMARINE") = 0xFFFF; // 0x88628e
uint16 MI_LOUNGE_WOOD_UP asm("MI_LOUNGE_WOOD_UP") = 0xFFFF; // 0x886294
uint16 MI_LOUNGE_TOWEL_UP asm("MI_LOUNGE_TOWEL_UP") = 0xFFFF; // 0x886296
uint16 MI_LOUNGE_WOOD_DN asm("MI_LOUNGE_WOOD_DN") = 0xFFFF; // 0x886298
uint16 MI_LOTION asm("MI_LOTION") = 0xFFFF; // 0x88629a
uint16 MI_BEACHTOWEL01 asm("MI_BEACHTOWEL01") = 0xFFFF; // 0x88629c
uint16 MI_BEACHTOWEL02 asm("MI_BEACHTOWEL02") = 0xFFFF; // 0x88629e
uint16 MI_BEACHTOWEL03 asm("MI_BEACHTOWEL03") = 0xFFFF; // 0x8862a0
uint16 MI_BEACHTOWEL04 asm("MI_BEACHTOWEL04") = 0xFFFF; // 0x8862a2
uint16 MI_BLIMP_NIGHT asm("MI_BLIMP_NIGHT") = 0xFFFF; // 0x8862a4
uint16 MI_BLIMP_DAY asm("MI_BLIMP_DAY") = 0xFFFF; // 0x8862a6
uint16 MI_YT_MAIN_BODY asm("MI_YT_MAIN_BODY") = 0xFFFF; // 0x8862a8
uint16 MI_YT_MAIN_BODY2 asm("MI_YT_MAIN_BODY2") = 0xFFFF; // 0x8862aa
uint16 MI_SAMSITE asm("MI_SAMSITE") = 0xFFFF; // 0x8862ac
uint16 MI_SAMSITE2 asm("MI_SAMSITE2") = 0xFFFF; // 0x8862ae
uint16 MI_TRAINCROSSING asm("MI_TRAINCROSSING") = 0xFFFF; // 0x8862b0
uint16 MI_TRAINCROSSING1 asm("MI_TRAINCROSSING1") = 0xFFFF; // 0x8862b2
uint16 MI_MAGNOCRANE asm("MI_MAGNOCRANE") = 0xFFFF; // 0x8862b4
uint16 MI_CRANETROLLEY asm("MI_CRANETROLLEY") = 0xFFFF; // 0x8862b6
uint16 MI_QUARRYCRANE_ARM asm("MI_QUARRYCRANE_ARM") = 0xFFFF; // 0x8862b8
uint16 MI_OBJECTFORMAGNOCRANE1 asm("MI_OBJECTFORMAGNOCRANE1") = 0xFFFF; // 0x8862ba
uint16 MI_OBJECTFORMAGNOCRANE2 asm("MI_OBJECTFORMAGNOCRANE2") = 0xFFFF; // 0x8862bc
uint16 MI_OBJECTFORMAGNOCRANE3 asm("MI_OBJECTFORMAGNOCRANE3") = 0xFFFF; // 0x8862be
uint16 MI_OBJECTFORMAGNOCRANE4 asm("MI_OBJECTFORMAGNOCRANE4") = 0xFFFF; // 0x8862c0
uint16 MI_OBJECTFORMAGNOCRANE5 asm("MI_OBJECTFORMAGNOCRANE5") = 0xFFFF; // 0x8862c2
uint16 MI_OBJECTFORBUILDINGSITECRANE1 asm("MI_OBJECTFORBUILDINGSITECRANE1") = 0xFFFF; // 0x8862c4
uint16 MI_MAGNOCRANE_HOOK asm("MI_MAGNOCRANE_HOOK") = 0xFFFF; // 0x8862c6
uint16 MI_HARVESTERBODYPART1 asm("MI_HARVESTERBODYPART1") = 0xFFFF; // 0x8862c8
uint16 MI_HARVESTERBODYPART2 asm("MI_HARVESTERBODYPART2") = 0xFFFF; // 0x8862ca
uint16 MI_HARVESTERBODYPART3 asm("MI_HARVESTERBODYPART3") = 0xFFFF; // 0x8862cc
uint16 MI_HARVESTERBODYPART4 asm("MI_HARVESTERBODYPART4") = 0xFFFF; // 0x8862ce
uint16 MI_GRASSHOUSE asm("MI_GRASSHOUSE") = 0xFFFF; // 0x8862d0
uint16 MI_GASSTATION asm("MI_GASSTATION") = 0xFFFF; // 0x8862d2
uint16 MI_GRASSPLANT asm("MI_GRASSPLANT") = 0xFFFF; // 0x8862d4
uint16 MI_CRANE_HARNESS asm("MI_CRANE_HARNESS") = 0xFFFF; // 0x8862d6
uint16 MI_CRANE_MAGNET asm("MI_CRANE_MAGNET") = 0xFFFF; // 0x8862d8
uint16 MI_QUARY_ROCK1 asm("MI_QUARY_ROCK1") = 0xFFFF; // 0x8862da
uint16 MI_QUARY_ROCK2 asm("MI_QUARY_ROCK2") = 0xFFFF; // 0x8862dc
uint16 MI_QUARY_ROCK3 asm("MI_QUARY_ROCK3") = 0xFFFF; // 0x8862de
uint16 MI_ATM asm("MI_ATM") = 0xFFFF; // 0x8862e0
uint16 MI_DEAD_TIED_COP asm("MI_DEAD_TIED_COP") = 0xFFFF; // 0x8862e2
uint16 MI_WINDSOCK asm("MI_WINDSOCK") = 0xFFFF; // 0x8862e4
uint16 MI_WRECKING_BALL asm("MI_WRECKING_BALL") = 0xFFFF; // 0x8862e6
uint16 MI_FREEFALL_BOMB asm("MI_FREEFALL_BOMB") = 0xFFFF; // 0x8862e8
uint16 MI_WONG_DISH asm("MI_WONG_DISH") = 0xFFFF; // 0x8862ea
uint16 MI_GANG_DRINK asm("MI_GANG_DRINK") = 0xFFFF; // 0x8862ec
uint16 MI_GANG_SMOKE asm("MI_GANG_SMOKE") = 0xFFFF; // 0x8862ee
uint16 MI_KMB_ROCK asm("MI_KMB_ROCK") = 0xFFFF; // 0x8862f2
uint16 MI_KMB_PLANK asm("MI_KMB_PLANK") = 0xFFFF; // 0x8862f4
uint16 MI_KMB_BOMB asm("MI_KMB_BOMB") = 0xFFFF; // 0x8862f6
uint16 MI_MINI_MAGNET asm("MI_MINI_MAGNET") = 0xFFFF; // 0x8862f8
uint16 MI_HANGING_CARCASS asm("MI_HANGING_CARCASS") = 0xFFFF; // 0x8862fa
uint16 MI_IMY_SHASH_WALL asm("MI_IMY_SHASH_WALL") = 0xFFFF; // 0x8862fc
uint16 MI_PARACHUTE_BACKPACK asm("MI_PARACHUTE_BACKPACK") = 0xFFFF; // 0x8862fe
uint16 MI_OYSTER asm("MI_OYSTER") = 0xFFFF; // 0x886300
uint16 MI_HORSESHOE asm("MI_HORSESHOE") = 0xFFFF; // 0x886302
uint16 MI_OFFROAD_WHEEL asm("MI_OFFROAD_WHEEL") = 0xFFFF; // 0x886304
uint16 MI_FLARE asm("MI_FLARE") = 0xFFFF; // 0x886306
uint16 MI_NITRO_BOTTLE_SMALL asm("MI_NITRO_BOTTLE_SMALL") = 0xFFFF; // 0x886308
uint16 MI_NITRO_BOTTLE_LARGE asm("MI_NITRO_BOTTLE_LARGE") = 0xFFFF; // 0x88630a
uint16 MI_NITRO_BOTTLE_DOUBLE asm("MI_NITRO_BOTTLE_DOUBLE") = 0xFFFF; // 0x88630c
uint16 MI_HYDRAULICS asm("MI_HYDRAULICS") = 0xFFFF; // 0x88630e
uint16 MI_STEREO_UPGRADE asm("MI_STEREO_UPGRADE") = 0xFFFF; // 0x886310
uint16 MI_BASKETBALL asm("MI_BASKETBALL") = 0xFFFF; // 0x886312
uint16 MI_POOL_CUE_BALL asm("MI_POOL_CUE_BALL") = 0xFFFF; // 0x886314
uint16 MI_PUNCHBAG asm("MI_PUNCHBAG") = 0xFFFF; // 0x886316
uint16 MI_IMY_GRAY_CRATE asm("MI_IMY_GRAY_CRATE") = 0xFFFF; // 0x886318

// 0x55E6D0. The original is 116 unrolled GOT stores of
// 0xFFFF; the table keeps the exact order (TERAMATI).
void InitModelIndices() {
    static uint16* const kIndices[] = {
        &MI_TRAFFICLIGHTS, &MI_TRAFFICLIGHTS_VERTICAL, &MI_TRAFFICLIGHTS_MIAMI, &MI_TRAFFICLIGHTS_VEGAS,
        &MI_TRAFFICLIGHTS_TWOVERTICAL, &MI_SINGLESTREETLIGHTS1, &MI_SINGLESTREETLIGHTS2, &MI_SINGLESTREETLIGHTS3,
        &MI_DOUBLESTREETLIGHTS, &MI_STREETLAMP1, &MI_STREETLAMP2, &MODELID_CRANE_1,
        &MODELID_CRANE_2, &MODELID_CRANE_3, &MODELID_CRANE_4, &MODELID_CRANE_5,
        &MODELID_CRANE_6, &MI_PARKINGMETER, &MI_PARKINGMETER2, &MI_MALLFAN,
        &MI_HOTELFAN_NIGHT, &MI_HOTELFAN_DAY, &MI_HOTROOMFAN, &MI_PHONEBOOTH1,
        &MI_WASTEBIN, &MI_BIN, &MI_POSTBOX1, &MI_NEWSSTAND,
        &MI_TRAFFICCONE, &MI_DUMP1, &MI_ROADWORKBARRIER1, &MI_ROADBLOCKFUCKEDCAR1,
        &MI_ROADBLOCKFUCKEDCAR2, &MI_BUSSIGN1, &MI_NOPARKINGSIGN1, &MI_PHONESIGN,
        &MI_FIRE_HYDRANT, &MI_COLLECTABLE1, &MI_MONEY, &MI_CARMINE,
        &MI_NAUTICALMINE, &MI_TELLY, &MI_BRIEFCASE, &MI_GLASS1,
        &MI_GLASS8, &MI_EXPLODINGBARREL, &MI_PICKUP_ADRENALINE, &MI_PICKUP_BODYARMOUR,
        &MI_PICKUP_INFO, &MI_PICKUP_HEALTH, &MI_PICKUP_PROPERTY, &MI_PICKUP_PROPERTY_FORSALE,
        &MI_PICKUP_BONUS, &MI_PICKUP_BRIBE, &MI_PICKUP_KILLFRENZY, &MI_PICKUP_CAMERA,
        &MI_PICKUP_PARACHUTE, &MI_PICKUP_REVENUE, &MI_PICKUP_SAVEGAME, &MI_PICKUP_CLOTHES,
        &MI_PICKUP_2P_KILLFRENZY, &MI_PICKUP_2P_COOP, &MI_BOLLARDLIGHT, &MI_PARACHUTE_BACKPACK,
        &MI_OYSTER, &MI_HORSESHOE, &MI_LAMPPOST1, &MI_MLAMPPOST,
        &MI_BARRIER1, &MI_LITTLEHA_POLICE, &MI_TELPOLE02, &MI_TRAFFICLIGHT01,
        &MI_PARKBENCH, &MI_LIGHTBEAM, &MI_AIRPORTRADAR, &MI_RCBOMB,
        &MI_BEACHBALL, &MI_SANDCASTLE1, &MI_SANDCASTLE2, &MI_JELLYFISH,
        &MI_JELLYFISH01, &MI_FISH1SINGLE, &MI_FISH1S, &MI_FISH2SINGLE,
        &MI_FISH2S, &MI_FISH3SINGLE, &MI_FISH3S, &MI_TURTLE,
        &MI_DOLPHIN, &MI_SHARK, &MI_SUBMARINE, &MI_ESCALATORSTEP,
        &MI_ESCALATORSTEP8, &MI_LOUNGE_WOOD_UP, &MI_LOUNGE_TOWEL_UP, &MI_LOUNGE_WOOD_DN,
        &MI_LOTION, &MI_BEACHTOWEL01, &MI_BEACHTOWEL02, &MI_BEACHTOWEL03,
        &MI_BEACHTOWEL04, &MI_BLIMP_NIGHT, &MI_BLIMP_DAY, &MI_YT_MAIN_BODY,
        &MI_YT_MAIN_BODY2, &MI_TRAFFICLIGHTS_3, &MI_TRAFFICLIGHTS_4, &MI_TRAFFICLIGHTS_5,
        &MI_TRAFFICLIGHTS_GAY, &MI_IMY_SHASH_WALL, &MI_HYDRAULICS, &MI_STEREO_UPGRADE,
        &MI_BASKETBALL, &MI_POOL_CUE_BALL, &MI_PUNCHBAG, &MI_IMY_GRAY_CRATE,
    };
    for (uint16* index : kIndices)
        *index = 0xFFFF;
}

// 0x55F48C
void ReadPlayerCoordsFile() {
    unsigned long long file =
        CFileMgr::OpenFile("playercoords.txt", "r");
    if (!file)
        return;
    CVector coords;
    if (std::sscanf(CFileLoader::LoadLine(file), "%f%f%f",
                    &coords.x, &coords.y, &coords.z) == 3 &&
        CWorld::Players[0].pPed) {
        CStreaming::LoadScene(coords);
        // CPlaceable::SetPosn inlined: matrix pos (m_pMat at
        // ped +0x18, pos at matrix +0x30) or simple transform
        // pos (ped +0x08). Offsets TERAMATI; canonical layout
        // in Core/Placeable.h / Maths/Matrix.h.
        char* ped =
            reinterpret_cast<char*>(CWorld::Players[0].pPed);
        char* matrix = At<char*>(ped, 0x18);
        float* pos = matrix
                         ? reinterpret_cast<float*>(matrix + 0x30)
                         : reinterpret_cast<float*>(ped + 0x08);
        pos[0] = coords.x;
        pos[1] = coords.y;
        pos[2] = coords.z;
    }
    CFileMgr::CloseFile(file);
}
