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

// ---- audit storage rev tak terdefinisi (undefined-only arsip rev,
// 636 objek global symtab asli; sisa sesudah wave32/33) ----
// Definisi storage 317 simbol yang sebelumnya hanya extern di
// semua TU: referensi rev mengikat objek libGTASA.so asli dan
// rev_<nama> adapter tidak ada. Ukuran/alamat/init persis
// symtab+.data/.rodata asli (TERAMATI dari ELF target); .bss
// nol. Objek .data berrelokasi pointer diisi string literal /
// alamat callback yang sama dengan target relokasi aslinya.
// Storage byte (bukan tipe canonical) agar layout header tidak
// berubah; alignas(16) >= alignment alamat asli mana pun.
// ARM_IK_AIM_BLEND_TIME 0x88cd84 D 4 B (source-only)
alignas(16) char revstor_0_ARM_IK_AIM_BLEND_TIME[4] asm("ARM_IK_AIM_BLEND_TIME") =
    "\372";
// ARM_IK_AIM_RATE 0x88cd80 D 4 B (source-only)
alignas(16) unsigned char revstor_1_ARM_IK_AIM_RATE[4] asm("ARM_IK_AIM_RATE") = {
    0,0,0,63,
};
// AllowMissionReplay 0xd2d608 B 4 B (adapter)
alignas(16) unsigned char revstor_2_AllowMissionReplay[4] asm("AllowMissionReplay");
// AmmoForWeapon_OnStreet 0x85f83e D 94 B (source-only)
alignas(16) char revstor_3_AmmoForWeapon_OnStreet[94] asm("AmmoForWeapon_OnStreet") =
    "\000\000\001\000\001\000\001\000\001\000\001\000\001\000\001\000\001\000\001\000\001\000\001\000\001\000\001\000\001\000\001\000\010\000\010\000\010\000\010\000\004\000\004\000\036\000\012\000"
    "\012\000\017\000\012\000\012\000<\000<\000P\000P\000<\000\024\000\012\000\004\000\003\000d\000\364\001\005\000\001\000\364\001\364\001$\000\000\000\000\000\001";
// AnisoAvailable 0xd2855c B 1 B (adapter)
alignas(16) unsigned char revstor_4_AnisoAvailable[1] asm("AnisoAvailable");
// BMX_PUSHOFF_FORCE_MULT 0x88cdcc D 4 B (source-only)
alignas(16) unsigned char revstor_5_BMX_PUSHOFF_FORCE_MULT[4] asm("BMX_PUSHOFF_FORCE_MULT") = {
    10,215,35,60,
};
// BMX_PUSHOFF_START_FRAME 0x88cdd0 D 4 B (source-only)
alignas(16) unsigned char revstor_6_BMX_PUSHOFF_START_FRAME[4] asm("BMX_PUSHOFF_START_FRAME") = {
    0,0,32,65,
};
// BannerWindTabel 0x885d18 D 128 B (adapter)
alignas(16) unsigned char revstor_7_BannerWindTabel[128] asm("BannerWindTabel") = {
    0,0,0,0,154,153,153,62,154,153,25,63,154,153,89,63,
    164,112,125,63,236,81,120,63,102,102,38,63,154,153,25,62,
    205,204,204,189,0,0,0,0,51,51,179,62,133,235,17,63,
    205,204,12,63,51,51,179,62,102,102,230,62,31,133,43,63,
    72,225,58,63,102,102,230,62,0,0,128,62,51,51,179,62,
    51,51,179,62,174,71,225,61,184,30,5,62,61,10,87,62,
    41,92,143,62,41,92,143,62,174,71,97,62,205,204,204,61,
    0,0,0,0,205,204,204,189,123,20,46,190,143,194,245,189,
};
// CAR_BALANCE_MULT 0x88cf04 D 4 B (source-only)
alignas(16) unsigned char revstor_8_CAR_BALANCE_MULT[4] asm("CAR_BALANCE_MULT") = {
    10,215,163,61,
};
// CBArray 0x889cd8 D 360 B (adapter)
extern "C" void revstor_cb_9_1() asm("_Z14PhonePutDownCBP21CAnimBlendAssociationPv");
extern "C" void revstor_cb_9_2() asm("_Z13PhonePickUpCBP21CAnimBlendAssociationPv");
extern "C" void revstor_cb_9_3() asm("_ZN4CPed12FinishJumpCBEP21CAnimBlendAssociationPv");
extern "C" void revstor_cb_9_4() asm("_ZN4CPed20RestoreHeadingRateCBEP21CAnimBlendAssociationPv");
extern "C" void revstor_cb_9_5() asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv");
extern "C" void revstor_cb_9_6() asm("_ZN15CTaskSimpleAnim15FinishRunAnimCBEP21CAnimBlendAssociationPv");
extern "C" void revstor_cb_9_7() asm("_ZN26CTaskSimpleThrowProjectile27FinishAnimThrowProjectileCBEP21CAnimBlendAssociationPv");
extern "C" void revstor_cb_9_8() asm("_ZN27CTaskSimpleBeKickedOnGround28FinishAnimBeKickedOnGroundCBEP21CAnimBlendAssociationPv");
extern "C" void revstor_cb_9_9() asm("_ZN27CTaskSimpleBeHitWhileMoving28FinishAnimBeHitWhileMovingCBEP21CAnimBlendAssociationPv");
extern "C" void revstor_cb_9_10() asm("_ZN16CTaskSimpleBeHit17FinishAnimBeHitCBEP21CAnimBlendAssociationPv");
extern "C" void revstor_cb_9_11() asm("_ZN16CTaskSimpleGetUp17FinishAnimGetUpCBEP21CAnimBlendAssociationPv");
extern "C" void revstor_cb_9_12() asm("_ZN15CTaskSimpleFall16FinishAnimFallCBEP21CAnimBlendAssociationPv");
extern "C" void revstor_cb_9_13() asm("_ZN15CTaskSimpleJump18FinishAnimLaunchCBEP21CAnimBlendAssociationPv");
extern "C" void revstor_cb_9_14() asm("_ZN14CTaskSimpleDie15FinishAnimDieCBEP21CAnimBlendAssociationPv");
extern "C" void revstor_cb_9_15() asm("_ZN18CTaskSimpleSitDown19FinishAnimSitDownCBEP21CAnimBlendAssociationPv");
extern "C" void revstor_cb_9_16() asm("_ZN18CTaskSimpleStandUp19FinishAnimStandUpCBEP21CAnimBlendAssociationPv");
extern "C" void revstor_cb_9_17() asm("_ZN18CTaskSimpleTurn18019FinishAnimTurn180CBEP21CAnimBlendAssociationPv");
extern "C" void revstor_cb_9_18() asm("_ZN19CTaskSimpleCarDrive28FinishAnimCloseDoorRollingCBEP21CAnimBlendAssociationPv");
extern "C" void revstor_cb_9_19() asm("_ZN19CTaskSimpleCarAlign20FinishAnimCarAlignCBEP21CAnimBlendAssociationPv");
extern "C" void revstor_cb_9_20() asm("_ZN33CTaskSimpleCarOpenDoorFromOutside34FinishAnimCarOpenDoorFromOutsideCBEP21CAnimBlendAssociationPv");
extern "C" void revstor_cb_9_21() asm("_ZN39CTaskSimpleCarOpenLockedDoorFromOutside40FinishAnimCarOpenLockedDoorFromOutsideCBEP21CAnimBlendAssociationPv");
extern "C" void revstor_cb_9_22() asm("_ZN21CTaskSimplePickUpBike22FinishAnimPickUpBikeCBEP21CAnimBlendAssociationPv");
extern "C" void revstor_cb_9_23() asm("_ZN33CTaskSimpleCarCloseDoorFromInside34FinishAnimCarCloseDoorFromInsideCBEP21CAnimBlendAssociationPv");
extern "C" void revstor_cb_9_24() asm("_ZN34CTaskSimpleCarCloseDoorFromOutside35FinishAnimCarCloseDoorFromOutsideCBEP21CAnimBlendAssociationPv");
extern "C" void revstor_cb_9_25() asm("_ZN19CTaskSimpleCarGetIn20FinishAnimCarGetInCBEP21CAnimBlendAssociationPv");
extern "C" void revstor_cb_9_26() asm("_ZN21CTaskSimpleCarShuffle22FinishAnimCarShuffleCBEP21CAnimBlendAssociationPv");
extern "C" void revstor_cb_9_27() asm("_ZN20CTaskSimpleCarGetOut21FinishAnimCarGetOutCBEP21CAnimBlendAssociationPv");
extern "C" void revstor_cb_9_28() asm("_ZN21CTaskSimpleCarJumpOut22FinishAnimCarJumpOutCBEP21CAnimBlendAssociationPv");
extern "C" void revstor_cb_9_29() asm("_ZN28CTaskSimpleCarSlowDragPedOut29FinishAnimCarSlowDragPedOutCBEP21CAnimBlendAssociationPv");
extern "C" void revstor_cb_9_30() asm("_ZN30CTaskSimpleCarSlowBeDraggedOut31FinishAnimCarSlowBeDraggedOutCBEP21CAnimBlendAssociationPv");
extern "C" void revstor_cb_9_31() asm("_ZN21CTaskSimpleBikeJacked19FinishAnimBikeHitCBEP21CAnimBlendAssociationPv");
extern "C" void revstor_cb_9_32() asm("_ZN18CTaskSimpleHitHead19FinishAnimHitHeadCBEP21CAnimBlendAssociationPv");
extern "C" void revstor_cb_9_33() asm("_ZN22CTaskSimpleEvasiveStep23FinishAnimEvasiveStepCBEP21CAnimBlendAssociationPv");
extern "C" void revstor_cb_9_34() asm("_ZN22CTaskSimpleEvasiveDive23FinishAnimEvasiveDiveCBEP21CAnimBlendAssociationPv");
extern "C" void revstor_cb_9_35() asm("_ZN18CTaskSimpleGiveCPR19FinishGiveCPRAnimCBEP21CAnimBlendAssociationPv");
extern "C" void revstor_cb_9_36() asm("_ZN20CTaskSimpleArrestPed21FinishAnimArrestPedCBEP21CAnimBlendAssociationPv");
extern "C" void revstor_cb_9_37() asm("_ZN20CTaskSimpleShakeFist21FinishAnimShakeFistCBEP21CAnimBlendAssociationPv");
extern "C" void revstor_cb_9_38() asm("_ZN16CTaskSimpleInAir17DeleteInAirAnimCBEP21CAnimBlendAssociationPv");
extern "C" void revstor_cb_9_39() asm("_ZN15CTaskSimpleLand16FinishAnimLandCBEP21CAnimBlendAssociationPv");
extern "C" void revstor_cb_9_40() asm("_ZN16CTaskSimpleFight17FinishMeleeAnimCBEP21CAnimBlendAssociationPv");
extern "C" void revstor_cb_9_41() asm("_ZN21CTaskSimpleHoldEntity22FinishAnimHoldEntityCBEP21CAnimBlendAssociationPv");
extern "C" void revstor_cb_9_42() asm("_ZN17CTaskSimpleUseGun15FinishGunAnimCBEP21CAnimBlendAssociationPv");
alignas(16) unsigned long long revstor_9_CBArray[45] asm("CBArray") = {
    0x0ULL, reinterpret_cast<unsigned long long>(&revstor_cb_9_1), reinterpret_cast<unsigned long long>(&revstor_cb_9_2), reinterpret_cast<unsigned long long>(&revstor_cb_9_3),
    reinterpret_cast<unsigned long long>(&revstor_cb_9_4), reinterpret_cast<unsigned long long>(&revstor_cb_9_5), reinterpret_cast<unsigned long long>(&revstor_cb_9_6), reinterpret_cast<unsigned long long>(&revstor_cb_9_7),
    reinterpret_cast<unsigned long long>(&revstor_cb_9_8), reinterpret_cast<unsigned long long>(&revstor_cb_9_9), reinterpret_cast<unsigned long long>(&revstor_cb_9_10), reinterpret_cast<unsigned long long>(&revstor_cb_9_11),
    reinterpret_cast<unsigned long long>(&revstor_cb_9_12), reinterpret_cast<unsigned long long>(&revstor_cb_9_13), reinterpret_cast<unsigned long long>(&revstor_cb_9_14), reinterpret_cast<unsigned long long>(&revstor_cb_9_15),
    reinterpret_cast<unsigned long long>(&revstor_cb_9_16), reinterpret_cast<unsigned long long>(&revstor_cb_9_17), reinterpret_cast<unsigned long long>(&revstor_cb_9_18), reinterpret_cast<unsigned long long>(&revstor_cb_9_19),
    reinterpret_cast<unsigned long long>(&revstor_cb_9_20), reinterpret_cast<unsigned long long>(&revstor_cb_9_21), reinterpret_cast<unsigned long long>(&revstor_cb_9_22), reinterpret_cast<unsigned long long>(&revstor_cb_9_23),
    reinterpret_cast<unsigned long long>(&revstor_cb_9_24), reinterpret_cast<unsigned long long>(&revstor_cb_9_25), reinterpret_cast<unsigned long long>(&revstor_cb_9_26), reinterpret_cast<unsigned long long>(&revstor_cb_9_27),
    reinterpret_cast<unsigned long long>(&revstor_cb_9_28), reinterpret_cast<unsigned long long>(&revstor_cb_9_29), reinterpret_cast<unsigned long long>(&revstor_cb_9_30), reinterpret_cast<unsigned long long>(&revstor_cb_9_31),
    reinterpret_cast<unsigned long long>(&revstor_cb_9_32), reinterpret_cast<unsigned long long>(&revstor_cb_9_33), reinterpret_cast<unsigned long long>(&revstor_cb_9_34), reinterpret_cast<unsigned long long>(&revstor_cb_9_35),
    reinterpret_cast<unsigned long long>(&revstor_cb_9_36), reinterpret_cast<unsigned long long>(&revstor_cb_9_37), reinterpret_cast<unsigned long long>(&revstor_cb_9_38), reinterpret_cast<unsigned long long>(&revstor_cb_9_39),
    reinterpret_cast<unsigned long long>(&revstor_cb_9_40), reinterpret_cast<unsigned long long>(&revstor_cb_9_41), reinterpret_cast<unsigned long long>(&revstor_cb_9_42), 0x0ULL,
    0x0ULL,
};
// CHAIN_COUNT_LIMIT 0x88cd58 D 4 B (source-only)
alignas(16) char revstor_10_CHAIN_COUNT_LIMIT[4] asm("CHAIN_COUNT_LIMIT") =
    "\002";
// CINCAM 0x885410 D 8 B (source-only)
alignas(16) unsigned long long revstor_11_CINCAM[1] asm("CINCAM") = {
    reinterpret_cast<unsigned long long>("CINCAMT"),
};
// CPIndex 0xd2d61c B 4 B (source-only)
alignas(16) unsigned char revstor_12_CPIndex[4] asm("CPIndex");
// ClumpOffset 0xba962c B 4 B (adapter)
alignas(16) unsigned char revstor_14_ClumpOffset[4] asm("ClumpOffset");
// CollectPickupBuffer 0x9974dc B 4 B (source-only)
alignas(16) unsigned char revstor_15_CollectPickupBuffer[4] asm("CollectPickupBuffer");
// CurrentScriptName 0xc88600 B 8 B (source-only)
alignas(16) unsigned char revstor_17_CurrentScriptName[8] asm("CurrentScriptName");
// DAMAGE_THESHOLD 0x761ab0 R 4 B (source-only)
alignas(16) unsigned char revstor_18_DAMAGE_THESHOLD[4] asm("DAMAGE_THESHOLD") = {
    0,0,22,67,
};
// DAMPING_LIMIT_IN_FRAME 0x886338 D 4 B (source-only)
alignas(16) unsigned char revstor_19_DAMPING_LIMIT_IN_FRAME[4] asm("DAMPING_LIMIT_IN_FRAME") = {
    0,0,128,62,
};
// DAMPING_LIMIT_OF_SPRING_FORCE 0x88633c D 4 B (source-only)
alignas(16) unsigned char revstor_20_DAMPING_LIMIT_OF_SPRING_FORCE[4] asm("DAMPING_LIMIT_OF_SPRING_FORCE") = {
    119,190,127,63,
};
// DEFAULT_COLLISION_EXTENDLIMIT 0x88cf0c D 2 B (source-only)
alignas(16) unsigned char revstor_21_DEFAULT_COLLISION_EXTENDLIMIT[2] asm("DEFAULT_COLLISION_EXTENDLIMIT") = {
    196,9,
};
// DoLowMemoryCleanup 0xd2d635 B 1 B (adapter)
alignas(16) unsigned char revstor_24_DoLowMemoryCleanup[1] asm("DoLowMemoryCleanup");
// DoMissionCleanup 0x976973 B 1 B (source-only)
alignas(16) unsigned char revstor_25_DoMissionCleanup[1] asm("DoMissionCleanup");
// DoMissionSkip 0xa00268 B 1 B (source-only)
alignas(16) unsigned char revstor_26_DoMissionSkip[1] asm("DoMissionSkip");
// DoingCheckpointLoad 0xc885d8 B 1 B (adapter)
alignas(16) unsigned char revstor_27_DoingCheckpointLoad[1] asm("DoingCheckpointLoad");
// FIGHTING_MAX_HEADING_DIFF 0x88cd70 D 4 B (source-only)
alignas(16) unsigned char revstor_29_FIGHTING_MAX_HEADING_DIFF[4] asm("FIGHTING_MAX_HEADING_DIFF") = {
    146,10,134,62,
};
// FIGHT_CONTROL_BLOCK_CHANCE 0x88cd64 D 4 B (source-only)
alignas(16) unsigned char revstor_30_FIGHT_CONTROL_BLOCK_CHANCE[4] asm("FIGHT_CONTROL_BLOCK_CHANCE") = {
    0,0,0,64,
};
// FIGHT_CONTROL_BLOCK_MAXTIME 0x88cd6c D 4 B (source-only)
alignas(16) char revstor_31_FIGHT_CONTROL_BLOCK_MAXTIME[4] asm("FIGHT_CONTROL_BLOCK_MAXTIME") =
    "\320\007";
// FIGHT_CONTROL_BLOCK_MINTIME 0x88cd68 D 4 B (source-only)
alignas(16) char revstor_32_FIGHT_CONTROL_BLOCK_MINTIME[4] asm("FIGHT_CONTROL_BLOCK_MINTIME") =
    "\364\001";
// FIGHT_CONTROL_TIME_TO_IDLE 0x88cd60 D 4 B (source-only)
alignas(16) unsigned char revstor_33_FIGHT_CONTROL_TIME_TO_IDLE[4] asm("FIGHT_CONTROL_TIME_TO_IDLE") = {
    0,96,106,71,
};
// FX_SPEED_VARS 0x88ec50 D 112 B (adapter)
alignas(16) char revstor_34_FX_SPEED_VARS[112] asm("FX_SPEED_VARS") =
    "\232\231\031?\001\000\000\000\004\000\000\000\000\000\000\000333?\002\000\000\000\004\000\000\000\000\000\000\000\315\314L?\003\000\000\000\004\000\000\000\000\000\000\000"
    "fff?\003\000\000\000\004\000\000\000\000\000\000\000{\024n?\004\000\000\000\004\000\000\000\001\000\000\000\217\302u?\004\000\000\000\004\000\000\000\002\000\000\000"
    "\000\000\200?\005\000\000\000\004\000\000\000\003";
// FadeDistMult 0x88636c D 4 B (source-only)
alignas(16) unsigned char revstor_35_FadeDistMult[4] asm("FadeDistMult") = {
    0,0,128,63,
};
// FilledColPointIndex 0xc188d4 B 4 B (adapter)
alignas(16) unsigned char revstor_36_FilledColPointIndex[4] asm("FilledColPointIndex");
// ForceGermanBuild 0xd2d634 B 1 B (source-only)
alignas(16) unsigned char revstor_37_ForceGermanBuild[1] asm("ForceGermanBuild");
// FrontEndFilenames 0x8869a8 D 400 B (source-only)
alignas(16) unsigned long long revstor_38_FrontEndFilenames[50] asm("FrontEndFilenames") = {
    reinterpret_cast<unsigned long long>("arrow"), reinterpret_cast<unsigned long long>("arrowA"), reinterpret_cast<unsigned long long>("radio_playback"), reinterpret_cast<unsigned long long>(""),
    reinterpret_cast<unsigned long long>("radio_krose"), reinterpret_cast<unsigned long long>(""), reinterpret_cast<unsigned long long>("radio_KDST"), reinterpret_cast<unsigned long long>(""),
    reinterpret_cast<unsigned long long>("radio_bounce"), reinterpret_cast<unsigned long long>(""), reinterpret_cast<unsigned long long>("radio_SFUR"), reinterpret_cast<unsigned long long>(""),
    reinterpret_cast<unsigned long long>("radio_RLS"), reinterpret_cast<unsigned long long>(""), reinterpret_cast<unsigned long long>("radio_RADIOX"), reinterpret_cast<unsigned long long>(""),
    reinterpret_cast<unsigned long long>("radio_csr"), reinterpret_cast<unsigned long long>(""), reinterpret_cast<unsigned long long>("radio_kjah"), reinterpret_cast<unsigned long long>(""),
    reinterpret_cast<unsigned long long>("radio_mastersounds"), reinterpret_cast<unsigned long long>(""), reinterpret_cast<unsigned long long>("radio_WCTR"), reinterpret_cast<unsigned long long>(""),
    reinterpret_cast<unsigned long long>("radio_TPLAYER"), reinterpret_cast<unsigned long long>(""), reinterpret_cast<unsigned long long>("back2"), reinterpret_cast<unsigned long long>(""),
    reinterpret_cast<unsigned long long>("back3"), reinterpret_cast<unsigned long long>(""), reinterpret_cast<unsigned long long>("back4"), reinterpret_cast<unsigned long long>(""),
    reinterpret_cast<unsigned long long>("back5"), reinterpret_cast<unsigned long long>(""), reinterpret_cast<unsigned long long>("back6"), reinterpret_cast<unsigned long long>(""),
    reinterpret_cast<unsigned long long>("back7"), reinterpret_cast<unsigned long long>(""), reinterpret_cast<unsigned long long>("back8"), reinterpret_cast<unsigned long long>(""),
    reinterpret_cast<unsigned long long>("map"), reinterpret_cast<unsigned long long>(""), reinterpret_cast<unsigned long long>("back8_top"), reinterpret_cast<unsigned long long>(""),
    reinterpret_cast<unsigned long long>("back8_right"), reinterpret_cast<unsigned long long>(""), reinterpret_cast<unsigned long long>("mouse"), reinterpret_cast<unsigned long long>("mousea"),
    reinterpret_cast<unsigned long long>("crosshair"), reinterpret_cast<unsigned long long>("crosshaira"),
};
// GLOBAL_FONT_SCALE 0x88eb28 D 4 B (source-only)
alignas(16) unsigned char revstor_39_GLOBAL_FONT_SCALE[4] asm("GLOBAL_FONT_SCALE") = {
    0,0,128,63,
};
// G_aComponentDamage 0x88cf88 D 28 B (source-only)
alignas(16) unsigned char revstor_40_G_aComponentDamage[28] asm("G_aComponentDamage") = {
    0,0,32,64,0,0,160,63,205,204,76,64,51,51,179,63,
    0,0,32,64,51,51,51,64,0,0,0,63,
};
// GameToSKip 0x8be758 B 4 B (source-only)
alignas(16) unsigned char revstor_41_GameToSKip[4] asm("GameToSKip");
// GamepadType 0x88f868 D 4 B (adapter)
alignas(16) unsigned char revstor_42_GamepadType[4] asm("GamepadType") = {
    255,255,255,255,
};
// GcurSel 0xd3d670 B 4 B (adapter)
alignas(16) unsigned char revstor_43_GcurSel[4] asm("GcurSel");
// GraphicsFinishSemaphore 0x89a228 B 8 B (source-only)
alignas(16) unsigned char revstor_44_GraphicsFinishSemaphore[8] asm("GraphicsFinishSemaphore");
// GraphicsFlushSemaphore 0x89a220 B 8 B (source-only)
alignas(16) unsigned char revstor_45_GraphicsFlushSemaphore[8] asm("GraphicsFlushSemaphore");
// GraphicsThreadHandle 0x89a218 B 8 B (source-only)
alignas(16) unsigned char revstor_46_GraphicsThreadHandle[8] asm("GraphicsThreadHandle");
// HIGHSPEED_ELASTICITY_MULT_COPCAR 0x88631c D 4 B (source-only)
alignas(16) unsigned char revstor_47_HIGHSPEED_ELASTICITY_MULT_COPCAR[4] asm("HIGHSPEED_ELASTICITY_MULT_COPCAR") = {
    0,0,0,64,
};
// IsDownloadBack 0x8be85c B 1 B (source-only)
alignas(16) unsigned char revstor_48_IsDownloadBack[1] asm("IsDownloadBack");
// IsInitialized 0xce1774 B 1 B (adapter)
alignas(16) unsigned char revstor_49_IsInitialized[1] asm("IsInitialized");
// IsJapanese 0xccc5e8 B 1 B (source-only)
alignas(16) unsigned char revstor_50_IsJapanese[1] asm("IsJapanese");
// IsMissionLoad 0xc885f4 B 1 B (adapter)
alignas(16) unsigned char revstor_51_IsMissionLoad[1] asm("IsMissionLoad");
// IsOddJob 0xd2d618 B 4 B (source-only)
alignas(16) unsigned char revstor_52_IsOddJob[4] asm("IsOddJob");
// JETPACK_POS_OFFSET 0x88ce54 D 12 B (source-only)
alignas(16) char revstor_53_JETPACK_POS_OFFSET[12] asm("JETPACK_POS_OFFSET") =
    "\315\314\314=\012\327\243=";
// JETPACK_ROT_AXIS 0x88ce60 D 12 B (source-only)
alignas(16) char revstor_54_JETPACK_ROT_AXIS[12] asm("JETPACK_ROT_AXIS") =
    "\000\000\000\000\000\000\200?";
// JustLoadedDontFadeInYet 0xc99270 B 1 B (source-only)
alignas(16) unsigned char revstor_55_JustLoadedDontFadeInYet[1] asm("JustLoadedDontFadeInYet");
// KillGraphicsThread 0x89a230 B 1 B (source-only)
alignas(16) unsigned char revstor_56_KillGraphicsThread[1] asm("KillGraphicsThread");
// LIGHT_AI_LEVEL_MAX 0x88c29c D 4 B (adapter)
alignas(16) unsigned char revstor_57_LIGHT_AI_LEVEL_MAX[4] asm("LIGHT_AI_LEVEL_MAX") = {
    154,153,153,62,
};
// LIGHT_AI_SCALE_RANGE 0x88c2a0 D 4 B (adapter)
alignas(16) unsigned char revstor_58_LIGHT_AI_SCALE_RANGE[4] asm("LIGHT_AI_SCALE_RANGE") = {
    0,0,240,65,
};
// LIGHT_AI_SCALE_RANGE2 0x88c2a4 D 4 B (adapter)
alignas(16) unsigned char revstor_59_LIGHT_AI_SCALE_RANGE2[4] asm("LIGHT_AI_SCALE_RANGE2") = {
    0,0,72,66,
};
// MI_ESCALATORSTEP 0x886290: no revstor definition here
// (batch30 dedupe) -- Escalator.cpp defines it (uint16 =
// 0xFFFF, .data bytes ff ff TERAMATI), as the exclusion
// comment above the MI_* block already stated; the overlay
// copy that used to sit here contradicted it. The extern
// declaration near the top of this file binds to Escalator's.
// MarketingControllerEnabled 0xd3dc38 B 1 B (source-only)
alignas(16) unsigned char revstor_63_MarketingControllerEnabled[1] asm("MarketingControllerEnabled");
// PHYSICAL_CARCAR_FRICTION_MULT 0x886344 D 4 B (source-only)
alignas(16) unsigned char revstor_64_PHYSICAL_CARCAR_FRICTION_MULT[4] asm("PHYSICAL_CARCAR_FRICTION_MULT") = {
    0,0,128,63,
};
// PHYSICAL_CAR_FRICTION_MULT 0x886340 D 4 B (source-only)
alignas(16) unsigned char revstor_65_PHYSICAL_CAR_FRICTION_MULT[4] asm("PHYSICAL_CAR_FRICTION_MULT") = {
    0,0,22,67,
};
// PHYSICAL_CAR_FRICTION_SPEED_LIMSQR 0x886348 D 4 B (source-only)
alignas(16) unsigned char revstor_66_PHYSICAL_CAR_FRICTION_SPEED_LIMSQR[4] asm("PHYSICAL_CAR_FRICTION_SPEED_LIMSQR") = {
    10,215,163,60,
};
// PHYSICAL_CAR_FRICTION_TURN_LIMSQR 0x88634c D 4 B (source-only)
alignas(16) unsigned char revstor_67_PHYSICAL_CAR_FRICTION_TURN_LIMSQR[4] asm("PHYSICAL_CAR_FRICTION_TURN_LIMSQR") = {
    10,215,35,60,
};
// PHYSICAL_SHIFT_SPEED_DAMP 0x886320 D 4 B (source-only)
alignas(16) unsigned char revstor_68_PHYSICAL_SHIFT_SPEED_DAMP[4] asm("PHYSICAL_SHIFT_SPEED_DAMP") = {
    244,253,52,63,
};
// PLAYER_SPRINT_SET 0x88c3dc D 128 B (source-only)
alignas(16) unsigned char revstor_69_PLAYER_SPRINT_SET[128] asm("PLAYER_SPRINT_SET") = {
    0,0,128,64,51,51,51,63,205,204,76,62,0,0,160,64,
    0,0,32,65,0,0,128,63,0,0,0,63,154,153,153,62,
    0,0,128,64,51,51,51,63,205,204,76,62,0,0,160,64,
    0,0,32,65,0,0,0,0,205,204,204,62,0,0,128,63,
    0,0,128,64,51,51,51,63,205,204,76,62,0,0,160,64,
    0,0,32,65,0,0,128,63,154,153,153,62,154,153,153,62,
    0,0,128,64,51,51,51,63,205,204,76,62,0,0,160,64,
    0,0,32,65,0,0,0,0,0,0,0,0,0,0,128,63,
};
// PLAYER_SPRINT_THRESHOLD 0x88c3d8 D 4 B (source-only)
alignas(16) unsigned char revstor_70_PLAYER_SPRINT_THRESHOLD[4] asm("PLAYER_SPRINT_THRESHOLD") = {
    0,0,160,64,
};
// PS2Keyboard 0xbc3d08 B 1 B (source-only)
alignas(16) unsigned char revstor_71_PS2Keyboard[1] asm("PS2Keyboard");
// PlayerSniperBulletEnd 0xd28bd4 B 12 B (source-only)
alignas(16) unsigned char revstor_72_PlayerSniperBulletEnd[12] asm("PlayerSniperBulletEnd");
// PlayerSniperBulletStart 0xd28bc8 B 12 B (source-only)
alignas(16) unsigned char revstor_73_PlayerSniperBulletStart[12] asm("PlayerSniperBulletStart");
// PostLoadingTimer 0xbb954c B 4 B (adapter)
alignas(16) unsigned char revstor_74_PostLoadingTimer[4] asm("PostLoadingTimer");
// PsGlobal 0xd3d694 B 16 B (source-only)
alignas(16) unsigned char revstor_75_PsGlobal[16] asm("PsGlobal");
// RELINK_TRAILER_DIFF_LIMIT_XY 0x88dc70 D 4 B (source-only)
alignas(16) unsigned char revstor_76_RELINK_TRAILER_DIFF_LIMIT_XY[4] asm("RELINK_TRAILER_DIFF_LIMIT_XY") = {
    143,194,245,62,
};
// RELINK_TRAILER_DIFF_LIMIT_Z 0x88dc74 D 4 B (source-only)
alignas(16) unsigned char revstor_77_RELINK_TRAILER_DIFF_LIMIT_Z[4] asm("RELINK_TRAILER_DIFF_LIMIT_Z") = {
    0,0,128,63,
};
// ROLL_ONTO_WHEELS_FORCE 0x88cf38 D 4 B (source-only)
alignas(16) unsigned char revstor_78_ROLL_ONTO_WHEELS_FORCE[4] asm("ROLL_ONTO_WHEELS_FORCE") = {
    10,215,35,59,
};
// RadarBlipSpriteFilenames 0x8898a0 D 1024 B (source-only)
alignas(16) unsigned long long revstor_79_RadarBlipSpriteFilenames[128] asm("RadarBlipSpriteFilenames") = {
    reinterpret_cast<unsigned long long>(""), reinterpret_cast<unsigned long long>(""), reinterpret_cast<unsigned long long>(""), reinterpret_cast<unsigned long long>(""),
    reinterpret_cast<unsigned long long>("radar_centre"), reinterpret_cast<unsigned long long>(""), reinterpret_cast<unsigned long long>("arrow"), reinterpret_cast<unsigned long long>(""),
    reinterpret_cast<unsigned long long>("radar_north"), reinterpret_cast<unsigned long long>(""), reinterpret_cast<unsigned long long>("radar_airYard"), reinterpret_cast<unsigned long long>(""),
    reinterpret_cast<unsigned long long>("radar_ammugun"), reinterpret_cast<unsigned long long>(""), reinterpret_cast<unsigned long long>("radar_barbers"), reinterpret_cast<unsigned long long>(""),
    reinterpret_cast<unsigned long long>("radar_BIGSMOKE"), reinterpret_cast<unsigned long long>(""), reinterpret_cast<unsigned long long>("radar_boatyard"), reinterpret_cast<unsigned long long>(""),
    reinterpret_cast<unsigned long long>("radar_burgerShot"), reinterpret_cast<unsigned long long>(""), reinterpret_cast<unsigned long long>("radar_bulldozer"), reinterpret_cast<unsigned long long>(""),
    reinterpret_cast<unsigned long long>("radar_CATALINAPINK"), reinterpret_cast<unsigned long long>(""), reinterpret_cast<unsigned long long>("radar_CESARVIAPANDO"), reinterpret_cast<unsigned long long>(""),
    reinterpret_cast<unsigned long long>("radar_chicken"), reinterpret_cast<unsigned long long>(""), reinterpret_cast<unsigned long long>("radar_CJ"), reinterpret_cast<unsigned long long>(""),
    reinterpret_cast<unsigned long long>("radar_CRASH1"), reinterpret_cast<unsigned long long>(""), reinterpret_cast<unsigned long long>("radar_diner"), reinterpret_cast<unsigned long long>(""),
    reinterpret_cast<unsigned long long>("radar_emmetGun"), reinterpret_cast<unsigned long long>(""), reinterpret_cast<unsigned long long>("radar_enemyAttack"), reinterpret_cast<unsigned long long>(""),
    reinterpret_cast<unsigned long long>("radar_fire"), reinterpret_cast<unsigned long long>(""), reinterpret_cast<unsigned long long>("radar_girlfriend"), reinterpret_cast<unsigned long long>(""),
    reinterpret_cast<unsigned long long>("radar_hostpital"), reinterpret_cast<unsigned long long>(""), reinterpret_cast<unsigned long long>("radar_LocoSyndicate"), reinterpret_cast<unsigned long long>(""),
    reinterpret_cast<unsigned long long>("radar_MADDOG"), reinterpret_cast<unsigned long long>(""), reinterpret_cast<unsigned long long>("radar_mafiaCasino"), reinterpret_cast<unsigned long long>(""),
    reinterpret_cast<unsigned long long>("radar_MCSTRAP"), reinterpret_cast<unsigned long long>(""), reinterpret_cast<unsigned long long>("radar_modGarage"), reinterpret_cast<unsigned long long>(""),
    reinterpret_cast<unsigned long long>("radar_OGLOC"), reinterpret_cast<unsigned long long>(""), reinterpret_cast<unsigned long long>("radar_pizza"), reinterpret_cast<unsigned long long>(""),
    reinterpret_cast<unsigned long long>("radar_police"), reinterpret_cast<unsigned long long>(""), reinterpret_cast<unsigned long long>("radar_propertyG"), reinterpret_cast<unsigned long long>(""),
    reinterpret_cast<unsigned long long>("radar_propertyR"), reinterpret_cast<unsigned long long>(""), reinterpret_cast<unsigned long long>("radar_race"), reinterpret_cast<unsigned long long>(""),
    reinterpret_cast<unsigned long long>("radar_RYDER"), reinterpret_cast<unsigned long long>(""), reinterpret_cast<unsigned long long>("radar_saveGame"), reinterpret_cast<unsigned long long>(""),
    reinterpret_cast<unsigned long long>("radar_school"), reinterpret_cast<unsigned long long>(""), reinterpret_cast<unsigned long long>("radar_qmark"), reinterpret_cast<unsigned long long>(""),
    reinterpret_cast<unsigned long long>("radar_SWEET"), reinterpret_cast<unsigned long long>(""), reinterpret_cast<unsigned long long>("radar_tattoo"), reinterpret_cast<unsigned long long>(""),
    reinterpret_cast<unsigned long long>("radar_THETRUTH"), reinterpret_cast<unsigned long long>(""), reinterpret_cast<unsigned long long>("radar_waypoint"), reinterpret_cast<unsigned long long>(""),
    reinterpret_cast<unsigned long long>("radar_TorenoRanch"), reinterpret_cast<unsigned long long>(""), reinterpret_cast<unsigned long long>("radar_triads"), reinterpret_cast<unsigned long long>(""),
    reinterpret_cast<unsigned long long>("radar_triadsCasino"), reinterpret_cast<unsigned long long>(""), reinterpret_cast<unsigned long long>("radar_tshirt"), reinterpret_cast<unsigned long long>(""),
    reinterpret_cast<unsigned long long>("radar_WOOZIE"), reinterpret_cast<unsigned long long>(""), reinterpret_cast<unsigned long long>("radar_ZERO"), reinterpret_cast<unsigned long long>(""),
    reinterpret_cast<unsigned long long>("radar_dateDisco"), reinterpret_cast<unsigned long long>(""), reinterpret_cast<unsigned long long>("radar_dateDrink"), reinterpret_cast<unsigned long long>(""),
    reinterpret_cast<unsigned long long>("radar_dateFood"), reinterpret_cast<unsigned long long>(""), reinterpret_cast<unsigned long long>("radar_truck"), reinterpret_cast<unsigned long long>(""),
    reinterpret_cast<unsigned long long>("radar_cash"), reinterpret_cast<unsigned long long>(""), reinterpret_cast<unsigned long long>("radar_Flag"), reinterpret_cast<unsigned long long>(""),
    reinterpret_cast<unsigned long long>("radar_gym"), reinterpret_cast<unsigned long long>(""), reinterpret_cast<unsigned long long>("radar_impound"), reinterpret_cast<unsigned long long>(""),
    reinterpret_cast<unsigned long long>("radar_light"), reinterpret_cast<unsigned long long>(""), reinterpret_cast<unsigned long long>("radar_runway"), reinterpret_cast<unsigned long long>(""),
    reinterpret_cast<unsigned long long>("radar_gangB"), reinterpret_cast<unsigned long long>(""), reinterpret_cast<unsigned long long>("radar_gangP"), reinterpret_cast<unsigned long long>(""),
    reinterpret_cast<unsigned long long>("radar_gangY"), reinterpret_cast<unsigned long long>(""), reinterpret_cast<unsigned long long>("radar_gangN"), reinterpret_cast<unsigned long long>(""),
    reinterpret_cast<unsigned long long>("radar_gangG"), reinterpret_cast<unsigned long long>(""), reinterpret_cast<unsigned long long>("radar_spray"), reinterpret_cast<unsigned long long>(""),
};
// RopeIndices 0x886370 D 128 B (source-only)
alignas(16) char revstor_81_RopeIndices[128] asm("RopeIndices") =
    "\000\000\001\000\001\000\002\000\002\000\003\000\003\000\004\000\004\000\005\000\005\000\006\000\006\000\007\000\007\000\010\000\010\000\011\000\011\000\012\000\012\000\013\000\013\000\014\000"
    "\014\000\015\000\015\000\016\000\016\000\017\000\017\000\020\000\020\000\021\000\021\000\022\000\022\000\023\000\023\000\024\000\024\000\025\000\025\000\026\000\026\000\027\000\027\000\030\000"
    "\030\000\031\000\031\000\032\000\032\000\033\000\033\000\034\000\034\000\035\000\035\000\036\000\036\000\037\000\037\000 ";
// RwHackNoCompressedTexCoords 0x85c058 D 1 B (adapter)
alignas(16) unsigned char revstor_82_RwHackNoCompressedTexCoords[1] asm("RwHackNoCompressedTexCoords") = {
    1,
};
// RwInitialized 0xd3d668 B 4 B (source-only)
alignas(16) unsigned char revstor_83_RwInitialized[4] asm("RwInitialized");
// SHOTGUN_NUM_PELLETS 0x88f6a4 D 4 B (source-only)
alignas(16) char revstor_84_SHOTGUN_NUM_PELLETS[4] asm("SHOTGUN_NUM_PELLETS") =
    "\017";
// SHOTGUN_SPREAD_RATE 0x88f6a0 D 4 B (source-only)
alignas(16) unsigned char revstor_85_SHOTGUN_SPREAD_RATE[4] asm("SHOTGUN_SPREAD_RATE") = {
    205,204,76,61,
};
// SOFTCOL_CARLINE_SPEED_MULT 0x886334 D 4 B (source-only)
alignas(16) unsigned char revstor_86_SOFTCOL_CARLINE_SPEED_MULT[4] asm("SOFTCOL_CARLINE_SPEED_MULT") = {
    205,204,204,62,
};
// SOFTCOL_DEPTH_MIN 0x886324 D 4 B (source-only)
alignas(16) unsigned char revstor_87_SOFTCOL_DEPTH_MIN[4] asm("SOFTCOL_DEPTH_MIN") = {
    0,0,0,63,
};
// SOFTCOL_DEPTH_MULT 0x886328 D 4 B (source-only)
alignas(16) unsigned char revstor_88_SOFTCOL_DEPTH_MULT[4] asm("SOFTCOL_DEPTH_MULT") = {
    0,0,0,64,
};
// SOFTCOL_SPEED_MULT 0x88632c D 4 B (source-only)
alignas(16) unsigned char revstor_89_SOFTCOL_SPEED_MULT[4] asm("SOFTCOL_SPEED_MULT") = {
    51,51,115,63,
};
// SOFTCOL_SPEED_MULT2 0x886330 D 4 B (source-only)
alignas(16) unsigned char revstor_90_SOFTCOL_SPEED_MULT2[4] asm("SOFTCOL_SPEED_MULT2") = {
    102,102,134,63,
};
// SPAS_NUM_PELLETS 0x88f6a8 D 4 B (source-only)
alignas(16) char revstor_91_SPAS_NUM_PELLETS[4] asm("SPAS_NUM_PELLETS") =
    "\010";
// STEALTH_KILL_RANGE 0x88c2b4 D 4 B (source-only)
alignas(16) unsigned char revstor_92_STEALTH_KILL_RANGE[4] asm("STEALTH_KILL_RANGE") = {
    0,0,32,64,
};
// SaveStreamedScripts 0xc885f6 B 1 B (source-only)
alignas(16) unsigned char revstor_93_SaveStreamedScripts[1] asm("SaveStreamedScripts");
// ScriptParams 0xa001ac B 128 B (adapter)
alignas(16) unsigned char revstor_94_ScriptParams[128] asm("ScriptParams");
// SequenceOfBoatCams 0x885954 D 16 B (source-only)
alignas(16) char revstor_95_SequenceOfBoatCams[16] asm("SequenceOfBoatCams") =
    "\024\000\000\000\003\000\000\000\022";
// SequenceOfCarCams 0x8858cc D 48 B (source-only)
alignas(16) char revstor_96_SequenceOfCarCams[48] asm("SequenceOfCarCams") =
    "\024\000\000\000\026\000\000\000\007\000\000\000\003\000\000\000\026\000\000\000\001\000\000\000\025\000\000\000\010\000\000\000\002\000\000\000\026\000\000\000\005\000\000\000\006";
// SequenceOfHeliCams 0x885918 D 32 B (source-only)
alignas(16) char revstor_97_SequenceOfHeliCams[32] asm("SequenceOfHeliCams") =
    "\032\000\000\000\033\000\000\000\027\000\000\000\024\000\000\000\026\000\000\000\034\000\000\000\027";
// SequenceOfPlaneCams 0x885938 D 28 B (source-only)
alignas(16) char revstor_98_SequenceOfPlaneCams[28] asm("SequenceOfPlaneCams") =
    "\032\000\000\000\033\000\000\000\024\000\000\000\026\000\000\000\034\000\000\000\027";
// SequenceOfTrainCams 0x8858fc D 28 B (source-only)
alignas(16) char revstor_99_SequenceOfTrainCams[28] asm("SequenceOfTrainCams") =
    "\024\000\000\000\026\000\000\000\002\000\000\000\025\000\000\000\003";
// SkipIntroCutscene 0xd2d60c B 1 B (source-only)
alignas(16) unsigned char revstor_100_SkipIntroCutscene[1] asm("SkipIntroCutscene");
// SkipToMissionNumber 0x85f8a0 D 4 B (source-only)
alignas(16) unsigned char revstor_101_SkipToMissionNumber[4] asm("SkipToMissionNumber") = {
    255,255,255,255,
};
// SkipToMissionPage 0xa00264 B 4 B (source-only)
alignas(16) unsigned char revstor_102_SkipToMissionPage[4] asm("SkipToMissionPage");
// StillToFadeOut 0xc99271 B 1 B (source-only)
alignas(16) unsigned char revstor_103_StillToFadeOut[1] asm("StillToFadeOut");
// TEST_ADD_AMBIENT_LIGHT_FRAC 0x886350 D 4 B (source-only)
alignas(16) unsigned char revstor_104_TEST_ADD_AMBIENT_LIGHT_FRAC[4] asm("TEST_ADD_AMBIENT_LIGHT_FRAC") = {
    0,0,0,63,
};
// TIGER_GUNFIRE_RATE 0x88cf34 D 4 B (source-only)
alignas(16) char revstor_105_TIGER_GUNFIRE_RATE[4] asm("TIGER_GUNFIRE_RATE") =
    "<";
// TOWTRUCK_HOIST_DOWN_LIMIT 0x88cf08 D 2 B (source-only)
alignas(16) unsigned char revstor_106_TOWTRUCK_HOIST_DOWN_LIMIT[2] asm("TOWTRUCK_HOIST_DOWN_LIMIT") = {
    32,78,
};
// TOWTRUCK_HOIST_UP_LIMIT 0x88cf0a D 2 B (source-only)
alignas(16) unsigned char revstor_107_TOWTRUCK_HOIST_UP_LIMIT[2] asm("TOWTRUCK_HOIST_UP_LIMIT") = {
    16,39,
};
// TRAILER_TOWED_MINRATIO 0x88dc6c D 4 B (source-only)
alignas(16) unsigned char revstor_108_TRAILER_TOWED_MINRATIO[4] asm("TRAILER_TOWED_MINRATIO") = {
    102,102,102,63,
};
// TimeStartedCountingForFade 0xc99274 B 4 B (source-only)
alignas(16) unsigned char revstor_109_TimeStartedCountingForFade[4] asm("TimeStartedCountingForFade");
// TimeToStayFadedBeforeFadeOut 0x88caf8 D 4 B (source-only)
alignas(16) char revstor_110_TimeToStayFadedBeforeFadeOut[4] asm("TimeToStayFadedBeforeFadeOut") =
    "\326\006";
// TrailIndices 0x88e7e8 D 64 B (source-only)
alignas(16) char revstor_111_TrailIndices[64] asm("TrailIndices") =
    "\000\000\001\000\001\000\002\000\002\000\003\000\003\000\004\000\004\000\005\000\005\000\006\000\006\000\007\000\007\000\010\000\010\000\011\000\011\000\012\000\012\000\013\000\013\000\014\000"
    "\014\000\015\000\015\000\016\000\016\000\017\000\017\000\020";
// USE_GUN_REQ_PISTOL_WHIP_ANGLE_TAN 0x88cd7c D 4 B (source-only)
alignas(16) unsigned char revstor_112_USE_GUN_REQ_PISTOL_WHIP_ANGLE_TAN[4] asm("USE_GUN_REQ_PISTOL_WHIP_ANGLE_TAN") = {
    239,201,19,63,
};
// USE_GUN_REQ_PISTOL_WHIP_RANGE 0x88cd78 D 4 B (source-only)
alignas(16) unsigned char revstor_113_USE_GUN_REQ_PISTOL_WHIP_RANGE[4] asm("USE_GUN_REQ_PISTOL_WHIP_RANGE") = {
    0,0,128,63,
};
// UseCloudSaves 0x85ddf8 D 1 B (adapter)
alignas(16) unsigned char revstor_114_UseCloudSaves[1] asm("UseCloudSaves") = {
    1,
};
// WORLD_PLAYER_SHIFT_DAMPING 0x8869a4 D 4 B (source-only)
alignas(16) unsigned char revstor_115_WORLD_PLAYER_SHIFT_DAMPING[4] asm("WORLD_PLAYER_SHIFT_DAMPING") = {
    244,253,52,63,
};
// WS_ALREADY_SPINNING_LOSS 0x88dd08 D 4 B (source-only)
alignas(16) unsigned char revstor_116_WS_ALREADY_SPINNING_LOSS[4] asm("WS_ALREADY_SPINNING_LOSS") = {
    205,204,76,62,
};
// WS_TRAC_FRAC_LIMIT 0x88dd04 D 4 B (source-only)
alignas(16) unsigned char revstor_117_WS_TRAC_FRAC_LIMIT[4] asm("WS_TRAC_FRAC_LIMIT") = {
    154,153,153,62,
};
// WaitForApplicationInit 0xd2d630 B 4 B (source-only)
alignas(16) unsigned char revstor_118_WaitForApplicationInit[4] asm("WaitForApplicationInit");
// WasDoingResumeBeforeRate 0xc1f9e0 B 1 B (source-only)
alignas(16) unsigned char revstor_119_WasDoingResumeBeforeRate[1] asm("WasDoingResumeBeforeRate");
// WasForegroundApp 0xd3d66c B 4 B (adapter)
alignas(16) unsigned char revstor_120_WasForegroundApp[4] asm("WasForegroundApp");
// WindTabel 0x885cd8 D 64 B (adapter)
alignas(16) unsigned char revstor_121_WindTabel[64] asm("WindTabel") = {
    0,0,128,63,0,0,0,63,205,204,76,62,51,51,51,63,
    205,204,204,62,0,0,128,63,0,0,0,63,154,153,153,62,
    205,204,76,62,205,204,204,61,51,51,51,63,154,153,25,63,
    154,153,153,62,0,0,128,63,0,0,0,63,205,204,76,62,
};
// ZOOM_ONE_DISTANCE 0x885470 D 20 B (source-only)
alignas(16) unsigned char revstor_122_ZOOM_ONE_DISTANCE[20] asm("ZOOM_ONE_DISTANCE") = {
    0,0,128,191,205,204,76,190,205,204,76,192,205,204,76,61,
    113,61,26,192,
};
// ZOOM_THREE_DISTANCE 0x885498 D 20 B (source-only)
alignas(16) unsigned char revstor_123_ZOOM_THREE_DISTANCE[20] asm("ZOOM_THREE_DISTANCE") = {
    0,0,192,64,0,0,192,64,102,102,126,65,102,102,126,65,
    0,0,112,65,
};
// ZOOM_TWO_DISTANCE 0x885484 D 20 B (source-only)
alignas(16) unsigned char revstor_124_ZOOM_TWO_DISTANCE[20] asm("ZOOM_TWO_DISTANCE") = {
    0,0,128,63,51,51,179,63,102,102,38,63,51,51,243,63,
    20,174,207,64,
};
// _ZN11CAutomobile16m_sAllTaxiLightsE 0xca1e18 B 1 B (adapter)
alignas(16) unsigned char revstor_126__ZN11CAutomobile16m_sAllTaxiLightsE[1] asm("_ZN11CAutomobile16m_sAllTaxiLightsE");
// _ZN13CWidgetButton14m_StaticSpriteE 0x8d8e90 B 8 B (source-only)
alignas(16) unsigned char revstor_127__ZN13CWidgetButton14m_StaticSpriteE[8] asm("_ZN13CWidgetButton14m_StaticSpriteE");
// _ZN17BoneNodeManager_c12ms_boneInfosE 0x88c5f8 D 1280 B (source-only)
alignas(16) char revstor_128__ZN17BoneNodeManager_c12ms_boneInfosE[1280] asm("_ZN17BoneNodeManager_c12ms_boneInfosE") =
    "\000\000\377\377\315\314L\276\315\314\314>\232\231\256B\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\001\000\000\000\000\0004\303"
    "\000\000\261\302\000\000\264B\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\002\000\001\000ff\006@\000\000\000\000\315\314L\277"
    "\000\000\360A\000\000\360A\000\000\240A\000\000\240A\000\000\240@\000\000pB\003\000\002\000ff&@\315\314\314>33\303@\000\000 A\000\000 A"
    "\000\000 A\000\000 A\000\000pA\000\000 A\004\000\003\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
    "\000\000\000\000\000\000\000\000\005\000\004\000ff\346\277\000\000\000\277\232\231\351\300\000\000\202B\000\000\202B\000\000pA\000\000pA\000\0004B\000\0004B"
    "\006\000\005\00033\263\277\000\000\020\301\000\000\243B\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\007\000\005\000\315\314L@"
    "ff\326@ff\243B\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\010\000\005\000\000\000\000\000\000\000\000\000\000\000\336B"
    "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\025\000\004\000\000\000\260A33\241B3\263&\303\000\000\000\000\000\000\000\000"
    "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\026\000\025\000\315\314\254\300\000\0004\302\000\000P\301\000\000\000\000\000\000\000\000\000\000\000\000\000\000\346B"
    "\000\000\264B\000\0004B\027\000\026\000\000\000\000\000\000\000\000\000\232\231Y\301\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\007C\000\000PA"
    "\030\000\027\000\315\314\342B\000\000\200\300\000\000\320@\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\031\000\030\000\000\000\000\000"
    "\000\000\000\000\000\000\234A\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\032\000\031\000\000\000\000\000\000\000\000\000\315\314TA"
    "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\037\000\004\000\000\000\260\30133\241\3023\263&\303\000\000\000\000\000\000\000\000"
    "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000 \000\037\000\315\314\254@ff6B\000\000P\301\000\000\000\000\000\000\000\000\000\000\346B\000\000\000\000"
    "\000\000\264B\000\0004B!\000 \000\000\000\000\000\000\000\000\000\232\231Y\301\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\007C\000\000PA"
    "\"\000!\000\315\314\342\302\000\000\200@\000\000\320@\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000#\000\"\000\000\000\000\000"
    "\000\000\000\000\000\000\234A\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000$\000#\000\000\000\000\000\000\000\000\000\315\314TA"
    "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000)\000\001\000\000\0000Cff\366\300f\346%C\000\000\000\000\000\000\000\000"
    "\000\000\240A\000\000\240@\000\000\360A\000\000\000\000*\000)\000\000\000\000\000\000\000\000\00033\303\301\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
    "\000\000\334B\000\000\000\000+\000*\00033\263\277\000\000\240\300\000\000 A\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
    ",\000+\000\000\000\000\000\000\000\000\000\000\000\264B\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\0003\000\001\000\000\0000\303"
    "ff\366@f\346%C\000\000\000\000\000\000\000\000\000\000\240@\000\000\240A\000\000\360A\000\000\000\0004\0003\000\000\000\000\000\000\000\000\00033\303\301"
    "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\334B\000\000\000\0005\0004\00033\263?\000\000\240@\000\000 A\000\000\000\000\000\000\000\000"
    "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\0006\0005\000\000\000\000\000\000\000\000\000\000\000\264B\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
    "\000\000\000\000\000\000\000\000.\001\003\000\232\231qA33\363\277\000\000\242B\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
    "-\001\003\000\000\000\300\300\000\000\000@\232\231\250B\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\311\000\002\000\000\000\000\000"
    "\000\000\000\00033\260B";
// _ZN18CNearbyFireScanner19ms_fNearbyFireRangeE 0x75d7a4 R 4 B (source-only)
alignas(16) unsigned char revstor_129__ZN18CNearbyFireScanner19ms_fNearbyFireRangeE[4] asm("_ZN18CNearbyFireScanner19ms_fNearbyFireRangeE") = {
    0,0,160,65,
};
// _ZN19CTaskSimpleCarAlign20ms_fMinHeightForJumpE 0x75fc4c R 4 B (source-only)
alignas(16) unsigned char revstor_130__ZN19CTaskSimpleCarAlign20ms_fMinHeightForJumpE[4] asm("_ZN19CTaskSimpleCarAlign20ms_fMinHeightForJumpE") = {
    205,204,140,64,
};
// _ZN24CTaskComplexGangFollower15ms_nUseClimbingE 0x88cdd8 D 4 B (source-only)
alignas(16) char revstor_131__ZN24CTaskComplexGangFollower15ms_nUseClimbingE[4] asm("_ZN24CTaskComplexGangFollower15ms_nUseClimbingE") =
    "\001";
// _ZN25CTaskSimpleAchieveHeading20ms_fHeadingToleranceE 0x760a18 R 4 B (source-only)
alignas(16) unsigned char revstor_132__ZN25CTaskSimpleAchieveHeading20ms_fHeadingToleranceE[4] asm("_ZN25CTaskSimpleAchieveHeading20ms_fHeadingToleranceE") = {
    205,204,76,62,
};
// _ZN25CTaskSimpleAchieveHeading25ms_fHeadingChangeRateFracE 0x760a14 R 4 B (source-only)
alignas(16) unsigned char revstor_133__ZN25CTaskSimpleAchieveHeading25ms_fHeadingChangeRateFracE[4] asm("_ZN25CTaskSimpleAchieveHeading25ms_fHeadingChangeRateFracE") = {
    0,0,0,63,
};
// _ZN8RQMatrix8IdentityE 0x85249c D 68 B (adapter)
alignas(16) char revstor_134__ZN8RQMatrix8IdentityE[68] asm("_ZN8RQMatrix8IdentityE") =
    "\000\000\200?\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\200?\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\200?\000\000\000\000"
    "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\200?\001";
// _ZN9CLightFxs15m_aLightFxArrayE 0xcfd974 B 2560 B (source-only)
alignas(16) unsigned char revstor_135__ZN9CLightFxs15m_aLightFxArrayE[2560] asm("_ZN9CLightFxs15m_aLightFxArrayE");
// _rwOpenGLColorArrayEnabled 0x89b344 B 4 B (source-only)
alignas(16) unsigned char revstor_136__rwOpenGLColorArrayEnabled[4] asm("_rwOpenGLColorArrayEnabled");
// _rwOpenGLNormalArrayEnabled 0x89b340 B 4 B (source-only)
alignas(16) unsigned char revstor_137__rwOpenGLNormalArrayEnabled[4] asm("_rwOpenGLNormalArrayEnabled");
// _rwOpenGLTexCoordArrayEnabled 0x89b348 B 8 B (source-only)
alignas(16) unsigned char revstor_138__rwOpenGLTexCoordArrayEnabled[8] asm("_rwOpenGLTexCoordArrayEnabled");
// _rwOpenGLVertexArrayEnabled 0x89b33c B 4 B (source-only)
alignas(16) unsigned char revstor_139__rwOpenGLVertexArrayEnabled[4] asm("_rwOpenGLVertexArrayEnabled");
// _rxExecCtxGlobal 0x89a7a8 B 40 B (adapter)
alignas(16) unsigned char revstor_140__rxExecCtxGlobal[40] asm("_rxExecCtxGlobal");
// _rxPipelineGlobalsOffset 0x89a778 B 4 B (adapter)
alignas(16) unsigned char revstor_141__rxPipelineGlobalsOffset[4] asm("_rxPipelineGlobalsOffset");
// aAlphaFade 0x88dfc4 D 20 B (source-only)
alignas(16) unsigned char revstor_142_aAlphaFade[20] asm("aAlphaFade") = {
    205,204,204,62,0,0,128,63,205,204,76,62,0,0,128,63,
    205,204,204,62,
};
// aAutomobileColPoints 0xca1e48 B 528 B (source-only)
alignas(16) unsigned char revstor_143_aAutomobileColPoints[528] asm("aAutomobileColPoints");
// aStdAnimDescs 0x861520 D 1528 B (source-only)
alignas(16) char revstor_144_aStdAnimDescs[1528] asm("aStdAnimDescs") =
    "\000\000\000\000b\001\000\000\001\000\000\000b\001\000\000\002\000\000\000b\001\000\000\003\000\000\000\002\000\000\000\004\000\000\000\034\000\000\000\005\000\000\000@\000\000\000"
    "\006\000\000\000D\000\000\000\007\000\000\000D\000\000\000\010\000\000\000\022\000\000\000\011\000\000\000\022\000\000\000\012\000\000\000\026\000\000\000\013\000\000\000\022\000\000\000"
    "\014\000\000\000\022\000\000\000\015\000\000\000\030\000\000\000\016\000\000\000\006\000\000\000\017\000\000\000P\010\000\000\020\000\000\000P\010\000\000\021\000\000\000P\010\000\000"
    "\022\000\000\000P\010\000\000\023\000\000\000P\000\000\000\024\000\000\000P\000\000\000\025\000\000\000V\000\000\000\026\000\000\000\020\000\000\000\027\000\000\000\020\000\000\000"
    "\030\000\000\000\020\000\000\000\031\000\000\000\020\000\000\000\032\000\000\000\020\010\000\000\033\000\000\000\020\000\000\000\034\000\000\000\030\004\000\000\035\000\000\000\030\004\000\000"
    "\036\000\000\000\030\004\000\000\037\000\000\000\030\004\000\000 \000\000\000X\000\000\000!\000\000\000\030\000\000\000\"\000\000\000X\000\000\000#\000\000\000\030\000\000\000"
    "$\000\000\000\024\000\000\000%\000\000\000X\000\000\000&\000\000\000X\000\000\000'\000\000\000\024\010\000\000(\000\000\000\030\000\000\000)\000\000\000r\001\000\000"
    "*\000\000\000\362\001\000\000+\000\000\000r\001\000\000,\000\000\000\362\001\000\000-\000\000\000X\000\000\000.\000\000\000X\000\000\000/\000\000\000X\000\000\000"
    "0\000\000\000\030\000\000\0001\000\000\000\002\000\000\0002\000\000\000b\001\000\0003\000\000\000\342\001\000\0004\000\000\000b\001\000\0005\000\000\000\342\001\000\000"
    "6\000\000\000\\\000\000\0007\000\000\000\006\000\000\0008\000\000\000V\001\000\0009\000\000\000\330\000\000\000:\000\000\000V\001\000\000;\000\000\000\330\000\000\000"
    "<\000\000\000\004\000\000\000=\000\000\000\004\000\000\000@\000\000\000\004\000\000\000A\000\000\000\004\000\000\000>\000\000\000\004\000\000\000?\000\000\000\004\000\000\000"
    "B\000\000\000\024\020\000\000C\000\000\000\024\020\000\000D\000\000\000\024\020\000\000E\000\000\000\024\020\000\000F\000\000\000\024\020\000\000G\000\000\000\024\020\000\000"
    "H\000\000\000\024\020\000\000I\000\000\000\024\020\000\000J\000\000\000\024\020\000\000K\000\000\000\024\020\000\000L\000\000\000\024\020\000\000M\000\000\000\024\020\000\000"
    "N\000\000\000\024\020\000\000O\000\000\000\024\020\000\000P\000\000\000\024\020\000\000Q\000\000\000\004\020\000\000R\000\000\000\024\020\000\000S\000\000\000\024\020\000\000"
    "T\000\000\000\024\020\000\000U\000\000\000\024\020\000\000V\000\000\000\024\020\000\000W\000\000\000\024\020\000\000X\000\000\000\024\020\000\000Y\000\000\000\024\020\000\000"
    "Z\000\000\000\024\020\000\000[\000\000\000\004\000\000\000\\\000\000\000\024\020\000\000]\000\000\000\024\020\000\000^\000\000\000\024\020\000\000_\000\000\000\004\000\000\000"
    "`\000\000\000\024\020\000\000a\000\000\000\024\020\000\000b\000\000\000\024\020\000\000c\000\000\000\030\000\000\000d\000\000\000\030\000\000\000e\000\000\000\030\000\000\000"
    "f\000\000\000\030\000\000\000g\000\000\000\030\000\000\000h\000\000\000\030\000\000\000i\000\000\000T\000\000\000j\000\000\000T\000\000\000k\000\000\000\022\000\000\000"
    "l\000\000\000\030\000\000\000m\000\000\000\030\000\000\000n\000\000\000\324\010\000\000o\000\000\000\324\010\000\000p\000\000\000X\000\000\000q\000\000\000X\000\000\000"
    "r\000\000\000X\000\000\000s\000\000\000X\010\000\000t\000\000\000X\000\000\000u\000\000\000X\000\000\000v\000\000\000\024\000\000\000w\000\000\000X\000\000\000"
    "x\000\000\000\026\000\000\000y\000\000\000\024\000\000\000z\000\000\000X\000\000\000{\000\000\000X\000\000\000|\000\000\000\024\000\000\000}\000\000\000\024\010\000\000"
    "~\000\000\000X\000\000\000\177\000\000\000P\010\000\000\200\000\000\000\024\000\000\000\201\000\000\000\026\000\000\000\202\000\000\000\024\000\000\000\203\000\000\000\024\000\000\000"
    "\204\000\000\000\034\000\000\000\205\000\000\000\024\000\000\000\206\000\000\000\034\000\000\000\207\000\000\000\030\002\000\000\210\000\000\000\030\000\000\000\211\000\000\000\006\000\000\000"
    "\212\000\000\000\006\000\000\000\213\000\000\000T\000\000\000\214\000\000\000\020\000\000\000\215\000\000\000\024\000\000\000\216\000\000\000P\000\000\000\217\000\000\000X\000\000\000"
    "\220\000\000\000\034\004\000\000\221\000\000\000\030\000\000\000\222\000\000\000\030\004\000\000\223\000\000\000\026\004\000\000\224\000\000\000\034\000\000\000\225\000\000\000\034\000\000\000"
    "\226\000\000\000\036\000\000\000\227\000\000\000\034\000\000\000\230\000\000\000\024\000\000\000\231\000\000\000\034\000\000\000\232\000\000\000\026\204\000\000\233\000\000\000\026\204\000\000"
    "\234\000\000\000\026\204\000\000\235\000\000\000\026\204\000\000\236\000\000\000\026\204\000\000\237\000\000\000\026\204\000\000\240\000\000\000\026\204\000\000\241\000\000\000\026\204\000\000"
    "\242\000\000\000\024\020\000\000\243\000\000\000\024\020\000\000\244\000\000\000\034\000\000\000\245\000\000\000\034\000\000\000\246\000\000\000\034\000\000\000\247\000\000\000\034\000\000\000"
    "\250\000\000\000\034\000\000\000\251\000\000\000\034\004\000\000\252\000\000\000\034\004\000\000\253\000\000\000\030\000\000\000\254\000\000\000\030\000\000\000\255\000\000\000\030\000\000\000"
    "\256\000\000\000\030\000\000\000\257\000\000\000\030\000\000\000\260\000\000\000\030\000\000\000\261\000\000\000\030\000\000\000\262\000\000\000\030\000\000\000\263\000\000\000\030\000\000\000"
    "\264\000\000\000\030\000\000\000\265\000\000\000\030\000\000\000\266\000\000\000\030\000\000\000\267\000\000\000\030\000\000\000\270\000\000\000\030\000\000\000\271\000\000\000\030\000\000\000"
    "\272\000\000\000\030\000\000\000\273\000\000\000\024\000\000\000\274\000\000\000\024\000\000\000\275\000\000\000\034\000\000\000\276\000\000\000\006";
// aTestAnimList 0x88cd9c D 48 B (source-only)
alignas(16) char revstor_145_aTestAnimList[48] asm("aTestAnimList") =
    "g\001\000\000h\001\000\000i\001\000\000j\001\000\000k\001\000\000o\001\000\000p\001\000\000q\001\000\000r\001\000\000s\001\000\000t\001\000\000\202\001";
// aTrafficLightColoursB 0xa06248 B 3 B (source-only)
alignas(16) unsigned char revstor_146_aTrafficLightColoursB[3] asm("aTrafficLightColoursB");
// aTrafficLightColoursG 0x85f903 D 3 B (source-only)
alignas(16) char revstor_147_aTrafficLightColoursG[3] asm("aTrafficLightColoursG") =
    "\377\200";
// aTrafficLightColoursR 0x85f900 D 3 B (source-only)
alignas(16) unsigned char revstor_148_aTrafficLightColoursR[3] asm("aTrafficLightColoursR") = {
    0,255,255,
};
// abTempNeverLeavesGroup 0xc8dced B 8 B (source-only)
alignas(16) unsigned char revstor_149_abTempNeverLeavesGroup[8] asm("abTempNeverLeavesGroup");
// airstrip_table 0x889860 D 64 B (source-only)
alignas(16) unsigned char revstor_150_airstrip_table[64] asm("airstrip_table") = {
    0,192,218,68,0,224,27,197,0,0,52,67,0,0,122,68,
    0,160,171,196,0,0,240,66,0,128,157,67,0,128,187,68,
    0,192,184,68,0,160,182,68,0,0,180,66,0,0,150,68,
    0,0,47,67,0,96,28,69,0,0,52,67,0,0,122,68,
};
// anytimeMissionScript 0xc9b30e B 8 B (source-only)
alignas(16) unsigned char revstor_151_anytimeMissionScript[8] asm("anytimeMissionScript");
// bAvoidTest1 0xbbb8e9 B 1 B (source-only)
alignas(16) unsigned char revstor_153_bAvoidTest1[1] asm("bAvoidTest1");
// bDidWeProcessAnyCinemaCam 0xbba8c5 B 1 B (adapter)
alignas(16) unsigned char revstor_154_bDidWeProcessAnyCinemaCam[1] asm("bDidWeProcessAnyCinemaCam");
// bDontBuildPaths 0x98b668 B 1 B (adapter)
alignas(16) unsigned char revstor_155_bDontBuildPaths[1] asm("bDontBuildPaths");
// bFirstTime 0x88f890 D 1 B (source-only)
alignas(16) unsigned char revstor_156_bFirstTime[1] asm("bFirstTime") = {
    1,
};
// bLoadingScene 0x972de0 B 1 B (adapter)
alignas(16) unsigned char revstor_157_bLoadingScene[1] asm("bLoadingScene");
// bPendingPause 0xd3d664 B 1 B (source-only)
alignas(16) unsigned char revstor_158_bPendingPause[1] asm("bPendingPause");
// bSaveSettings 0xc1f9a1 B 1 B (source-only)
alignas(16) unsigned char revstor_159_bSaveSettings[1] asm("bSaveSettings");
// blurPShader 0x852320 D 8 B (source-only)
alignas(16) unsigned long long revstor_160_blurPShader[1] asm("blurPShader") = {
    reinterpret_cast<unsigned long long>("precision mediump float;uniform sampler2D Diffuse;varying mediump vec2 Out_Tex0;varying mediump float Out_Z;uniform mediump vec4 RedGrade;uniform mediump vec4 GreenGrade;uniform mediump vec4 BlueGrade;void main(){\011vec4 color = texture2D(Diffuse, Out_Tex0) * 0.25;   mediump vec2 dist = vec2(0.001, 0.001) * Out_Z;\011color += texture2D(Diffuse, Out_Tex0 + dist) * 0.175;\011color += texture2D(Diffuse, Out_Tex0 - dist) * 0.175;\011color += texture2D(Diffuse, Out_Tex0 + vec2(dist.x, -dist.y)) * 0.2;\011color += texture2D(Diffuse, Out_Tex0 + vec2(-dist.x, dist.y)) * 0.2;\011gl_FragColor.x = dot(color, RedGrade);\011gl_FragColor.y = dot(color, GreenGrade);\011gl_FragColor.z = dot(color, BlueGrade);}"),
};
// capsLockOn 0x8b60b8 B 1 B (source-only)
alignas(16) unsigned char revstor_161_capsLockOn[1] asm("capsLockOn");
// carLodLerp 0x88dcf4 D 4 B (adapter)
alignas(16) unsigned char revstor_162_carLodLerp[4] asm("carLodLerp") = {
    0,0,128,191,
};
// clothesIDs 0x889f38 D 6256 B (source-only)
alignas(16) unsigned long long revstor_163_clothesIDs[782] asm("clothesIDs") = {
    reinterpret_cast<unsigned long long>("10ls"), 0x0ULL, reinterpret_cast<unsigned long long>("10ls2"), 0x0ULL,
    reinterpret_cast<unsigned long long>("10ls3"), 0x0ULL, reinterpret_cast<unsigned long long>("10ls4"), 0x0ULL,
    reinterpret_cast<unsigned long long>("10ls5"), 0x0ULL, reinterpret_cast<unsigned long long>("10og"), 0x0ULL,
    reinterpret_cast<unsigned long long>("10weed"), 0x0ULL, reinterpret_cast<unsigned long long>("11dice"), 0x0ULL,
    reinterpret_cast<unsigned long long>("11dice2"), 0x0ULL, reinterpret_cast<unsigned long long>("11godsgift"), 0x0ULL,
    reinterpret_cast<unsigned long long>("11grove"), 0x0ULL, reinterpret_cast<unsigned long long>("11grove2"), 0x0ULL,
    reinterpret_cast<unsigned long long>("11grove3"), 0x0ULL, reinterpret_cast<unsigned long long>("11jail"), 0x0ULL,
    reinterpret_cast<unsigned long long>("12angels"), 0x0ULL, reinterpret_cast<unsigned long long>("12bandit"), 0x0ULL,
    reinterpret_cast<unsigned long long>("12cross7"), 0x0ULL, reinterpret_cast<unsigned long long>("12dagger"), 0x0ULL,
    reinterpret_cast<unsigned long long>("12mayabird"), 0x0ULL, reinterpret_cast<unsigned long long>("12mayaface"), 0x0ULL,
    reinterpret_cast<unsigned long long>("4nation"), 0x0ULL, reinterpret_cast<unsigned long long>("4rip"), 0x0ULL,
    reinterpret_cast<unsigned long long>("4spider"), 0x0ULL, reinterpret_cast<unsigned long long>("4weed"), 0x0ULL,
    reinterpret_cast<unsigned long long>("5cross"), 0x0ULL, reinterpret_cast<unsigned long long>("5cross2"), 0x0ULL,
    reinterpret_cast<unsigned long long>("5cross3"), 0x0ULL, reinterpret_cast<unsigned long long>("5gun"), 0x0ULL,
    reinterpret_cast<unsigned long long>("6africa"), 0x0ULL, reinterpret_cast<unsigned long long>("6aztec"), 0x0ULL,
    reinterpret_cast<unsigned long long>("6clown"), 0x0ULL, reinterpret_cast<unsigned long long>("6crown"), 0x0ULL,
    reinterpret_cast<unsigned long long>("7cross"), 0x0ULL, reinterpret_cast<unsigned long long>("7cross2"), 0x0ULL,
    reinterpret_cast<unsigned long long>("7cross3"), 0x0ULL, reinterpret_cast<unsigned long long>("7mary"), 0x0ULL,
    reinterpret_cast<unsigned long long>("8gun"), 0x0ULL, reinterpret_cast<unsigned long long>("8poker"), 0x0ULL,
    reinterpret_cast<unsigned long long>("8sa"), 0x0ULL, reinterpret_cast<unsigned long long>("8sa2"), 0x0ULL,
    reinterpret_cast<unsigned long long>("8sa3"), 0x0ULL, reinterpret_cast<unsigned long long>("8santos"), 0x0ULL,
    reinterpret_cast<unsigned long long>("8westside"), 0x0ULL, reinterpret_cast<unsigned long long>("9bullet"), 0x0ULL,
    reinterpret_cast<unsigned long long>("9crown"), 0x0ULL, reinterpret_cast<unsigned long long>("9gun"), 0x0ULL,
    reinterpret_cast<unsigned long long>("9gun2"), 0x0ULL, reinterpret_cast<unsigned long long>("9homeboy"), 0x0ULL,
    reinterpret_cast<unsigned long long>("9rasta"), 0x0ULL, reinterpret_cast<unsigned long long>("afro"), 0x0ULL,
    reinterpret_cast<unsigned long long>("afrobeard"), 0x0ULL, reinterpret_cast<unsigned long long>("afroblond"), 0x0ULL,
    reinterpret_cast<unsigned long long>("afrogoatee"), 0x0ULL, reinterpret_cast<unsigned long long>("afrotash"), 0x0ULL,
    reinterpret_cast<unsigned long long>("balaclava"), 0x0ULL, reinterpret_cast<unsigned long long>("bald"), 0x0ULL,
    reinterpret_cast<unsigned long long>("baldbeard"), 0x0ULL, reinterpret_cast<unsigned long long>("baldgoatee"), 0x0ULL,
    reinterpret_cast<unsigned long long>("baldtash"), 0x0ULL, reinterpret_cast<unsigned long long>("bandanablu"), 0x0ULL,
    reinterpret_cast<unsigned long long>("bandanaflag"), 0x0ULL, reinterpret_cast<unsigned long long>("bandanagang"), 0x0ULL,
    reinterpret_cast<unsigned long long>("bandanaleaf"), 0x0ULL, reinterpret_cast<unsigned long long>("bandanared"), 0x0ULL,
    reinterpret_cast<unsigned long long>("bandanaskull"), 0x0ULL, reinterpret_cast<unsigned long long>("bandblack"), 0x0ULL,
    reinterpret_cast<unsigned long long>("bandblack2"), 0x0ULL, reinterpret_cast<unsigned long long>("bandblack3"), 0x0ULL,
    reinterpret_cast<unsigned long long>("bandblue"), 0x0ULL, reinterpret_cast<unsigned long long>("bandblue2"), 0x0ULL,
    reinterpret_cast<unsigned long long>("bandblue3"), 0x0ULL, reinterpret_cast<unsigned long long>("bandgang"), 0x0ULL,
    reinterpret_cast<unsigned long long>("bandgang2"), 0x0ULL, reinterpret_cast<unsigned long long>("bandgang3"), 0x0ULL,
    reinterpret_cast<unsigned long long>("bandgang4"), 0x0ULL, reinterpret_cast<unsigned long long>("bandits"), 0x0ULL,
    reinterpret_cast<unsigned long long>("bandred"), 0x0ULL, reinterpret_cast<unsigned long long>("bandred2"), 0x0ULL,
    reinterpret_cast<unsigned long long>("bandred3"), 0x0ULL, reinterpret_cast<unsigned long long>("bask1eris"), 0x0ULL,
    reinterpret_cast<unsigned long long>("bask1problk"), 0x0ULL, reinterpret_cast<unsigned long long>("bask1prowht"), 0x0ULL,
    reinterpret_cast<unsigned long long>("bask2heatband"), 0x0ULL, reinterpret_cast<unsigned long long>("bask2heatwht"), 0x0ULL,
    reinterpret_cast<unsigned long long>("bask2semi"), 0x0ULL, reinterpret_cast<unsigned long long>("baskballdrib"), 0x0ULL,
    reinterpret_cast<unsigned long long>("baskballloc"), 0x0ULL, reinterpret_cast<unsigned long long>("baskballrim"), 0x0ULL,
    reinterpret_cast<unsigned long long>("bballjackrstar"), 0x0ULL, reinterpret_cast<unsigned long long>("bbjack"), 0x0ULL,
    reinterpret_cast<unsigned long long>("bbjackrim"), 0x0ULL, reinterpret_cast<unsigned long long>("bbjersey"), 0x0ULL,
    reinterpret_cast<unsigned long long>("bbshortred"), 0x0ULL, reinterpret_cast<unsigned long long>("bbshortwht"), 0x0ULL,
    reinterpret_cast<unsigned long long>("beard"), 0x0ULL, reinterpret_cast<unsigned long long>("beretblk"), 0x0ULL,
    reinterpret_cast<unsigned long long>("beretred"), 0x0ULL, reinterpret_cast<unsigned long long>("biegetr"), 0x0ULL,
    reinterpret_cast<unsigned long long>("biker"), 0x0ULL, reinterpret_cast<unsigned long long>("bikerhelmet"), 0x0ULL,
    reinterpret_cast<unsigned long long>("boater"), 0x0ULL, reinterpret_cast<unsigned long long>("boaterblk"), 0x0ULL,
    reinterpret_cast<unsigned long long>("bowler"), 0x0ULL, reinterpret_cast<unsigned long long>("bowlerblue"), 0x0ULL,
    reinterpret_cast<unsigned long long>("bowlergang"), 0x0ULL, reinterpret_cast<unsigned long long>("bowlerred"), 0x0ULL,
    reinterpret_cast<unsigned long long>("bowleryellow"), 0x0ULL, reinterpret_cast<unsigned long long>("bowling"), 0x0ULL,
    reinterpret_cast<unsigned long long>("boxingcap"), 0x0ULL, reinterpret_cast<unsigned long long>("boxingshoe"), 0x0ULL,
    reinterpret_cast<unsigned long long>("boxshort"), 0x0ULL, reinterpret_cast<unsigned long long>("capblk"), 0x0ULL,
    reinterpret_cast<unsigned long long>("capblkback"), 0x0ULL, reinterpret_cast<unsigned long long>("capblkover"), 0x0ULL,
    reinterpret_cast<unsigned long long>("capblkside"), 0x0ULL, reinterpret_cast<unsigned long long>("capblkup"), 0x0ULL,
    reinterpret_cast<unsigned long long>("capblue"), 0x0ULL, reinterpret_cast<unsigned long long>("capblueback"), 0x0ULL,
    reinterpret_cast<unsigned long long>("capblueover"), 0x0ULL, reinterpret_cast<unsigned long long>("capblueside"), 0x0ULL,
    reinterpret_cast<unsigned long long>("capblueup"), 0x0ULL, reinterpret_cast<unsigned long long>("capgang"), 0x0ULL,
    reinterpret_cast<unsigned long long>("capgangback"), 0x0ULL, reinterpret_cast<unsigned long long>("capgangover"), 0x0ULL,
    reinterpret_cast<unsigned long long>("capgangside"), 0x0ULL, reinterpret_cast<unsigned long long>("capgangup"), 0x0ULL,
    reinterpret_cast<unsigned long long>("capgrey"), 0x0ULL, reinterpret_cast<unsigned long long>("capgreyback"), 0x0ULL,
    reinterpret_cast<unsigned long long>("capgreyup"), 0x0ULL, reinterpret_cast<unsigned long long>("capknitblk"), 0x0ULL,
    reinterpret_cast<unsigned long long>("capknitgrn"), 0x0ULL, reinterpret_cast<unsigned long long>("capnband"), 0x0ULL,
    reinterpret_cast<unsigned long long>("capnbandgang"), 0x0ULL, reinterpret_cast<unsigned long long>("capovergang"), 0x0ULL,
    reinterpret_cast<unsigned long long>("capoverred"), 0x0ULL, reinterpret_cast<unsigned long long>("cappolice"), 0x0ULL,
    reinterpret_cast<unsigned long long>("capred"), 0x0ULL, reinterpret_cast<unsigned long long>("capredback"), 0x0ULL,
    reinterpret_cast<unsigned long long>("capredover"), 0x0ULL, reinterpret_cast<unsigned long long>("capredside"), 0x0ULL,
    reinterpret_cast<unsigned long long>("capredup"), 0x0ULL, reinterpret_cast<unsigned long long>("captruck"), 0x0ULL,
    reinterpret_cast<unsigned long long>("capzip"), 0x0ULL, reinterpret_cast<unsigned long long>("capzipback"), 0x0ULL,
    reinterpret_cast<unsigned long long>("capzipover"), 0x0ULL, reinterpret_cast<unsigned long long>("capzipside"), 0x0ULL,
    reinterpret_cast<unsigned long long>("capzipup"), 0x0ULL, reinterpret_cast<unsigned long long>("chinosbiege"), 0x0ULL,
    reinterpret_cast<unsigned long long>("chinosblack"), 0x0ULL, reinterpret_cast<unsigned long long>("chinosblue"), 0x0ULL,
    reinterpret_cast<unsigned long long>("chinoskhaki"), 0x0ULL, reinterpret_cast<unsigned long long>("chongerblue"), 0x0ULL,
    reinterpret_cast<unsigned long long>("chongergang"), 0x0ULL, reinterpret_cast<unsigned long long>("chongergrey"), 0x0ULL,
    reinterpret_cast<unsigned long long>("chongerred"), 0x0ULL, reinterpret_cast<unsigned long long>("chucksblack"), 0x0ULL,
    reinterpret_cast<unsigned long long>("coach"), 0x0ULL, reinterpret_cast<unsigned long long>("coachsemi"), 0x0ULL,
    reinterpret_cast<unsigned long long>("convheatblk"), 0x0ULL, reinterpret_cast<unsigned long long>("convheatorn"), 0x0ULL,
    reinterpret_cast<unsigned long long>("convheatred"), 0x0ULL, reinterpret_cast<unsigned long long>("convproblk"), 0x0ULL,
    reinterpret_cast<unsigned long long>("convproblu"), 0x0ULL, reinterpret_cast<unsigned long long>("convprogrn"), 0x0ULL,
    reinterpret_cast<unsigned long long>("cornrows"), 0x0ULL, reinterpret_cast<unsigned long long>("cornrowsb"), 0x0ULL,
    reinterpret_cast<unsigned long long>("country"), 0x0ULL, reinterpret_cast<unsigned long long>("countrytr"), 0x0ULL,
    reinterpret_cast<unsigned long long>("cowboy"), 0x0ULL, reinterpret_cast<unsigned long long>("cowboyboot"), 0x0ULL,
    reinterpret_cast<unsigned long long>("cowboyboot2"), 0x0ULL, reinterpret_cast<unsigned long long>("croupier"), 0x0ULL,
    reinterpret_cast<unsigned long long>("cutoffchinos"), 0x0ULL, reinterpret_cast<unsigned long long>("cutoffchinosblue"), 0x0ULL,
    reinterpret_cast<unsigned long long>("cutoffdenims"), 0x0ULL, reinterpret_cast<unsigned long long>("denimfade"), 0x0ULL,
    reinterpret_cast<unsigned long long>("denimsgang"), 0x0ULL, reinterpret_cast<unsigned long long>("denimsred"), 0x0ULL,
    reinterpret_cast<unsigned long long>("dogtag"), 0x0ULL, reinterpret_cast<unsigned long long>("dustmask"), 0x0ULL,
    reinterpret_cast<unsigned long long>("elvishair"), 0x0ULL, reinterpret_cast<unsigned long long>("eyepatch"), 0x0ULL,
    reinterpret_cast<unsigned long long>("feet"), 0x0ULL, reinterpret_cast<unsigned long long>("fez"), 0x0ULL,
    reinterpret_cast<unsigned long long>("field"), 0x0ULL, reinterpret_cast<unsigned long long>("flattop"), 0x0ULL,
    reinterpret_cast<unsigned long long>("flipflop"), 0x0ULL, reinterpret_cast<unsigned long long>("foot"), 0x0ULL,
    reinterpret_cast<unsigned long long>("garageleg"), 0x0ULL, reinterpret_cast<unsigned long long>("garagetop"), 0x0ULL,
    reinterpret_cast<unsigned long long>("gimp"), 0x0ULL, reinterpret_cast<unsigned long long>("gimpleg"), 0x0ULL,
    reinterpret_cast<unsigned long long>("gimpmask"), 0x0ULL, reinterpret_cast<unsigned long long>("gimpshoe"), 0x0ULL,
    reinterpret_cast<unsigned long long>("glasses01"), 0x0ULL, reinterpret_cast<unsigned long long>("glasses01dark"), 0x0ULL,
    reinterpret_cast<unsigned long long>("glasses03"), 0x0ULL, reinterpret_cast<unsigned long long>("glasses03blue"), 0x0ULL,
    reinterpret_cast<unsigned long long>("glasses03dark"), 0x0ULL, reinterpret_cast<unsigned long long>("glasses03red"), 0x0ULL,
    reinterpret_cast<unsigned long long>("glasses04"), 0x0ULL, reinterpret_cast<unsigned long long>("glasses04dark"), 0x0ULL,
    reinterpret_cast<unsigned long long>("glasses05"), 0x0ULL, reinterpret_cast<unsigned long long>("glasses05dark"), 0x0ULL,
    reinterpret_cast<unsigned long long>("glassesx"), 0x0ULL, reinterpret_cast<unsigned long long>("goatee"), 0x0ULL,
    reinterpret_cast<unsigned long long>("groovecut"), 0x0ULL, reinterpret_cast<unsigned long long>("groucho"), 0x0ULL,
    reinterpret_cast<unsigned long long>("hairblond"), 0x0ULL, reinterpret_cast<unsigned long long>("hairblue"), 0x0ULL,
    reinterpret_cast<unsigned long long>("hairgreen"), 0x0ULL, reinterpret_cast<unsigned long long>("hairpink"), 0x0ULL,
    reinterpret_cast<unsigned long long>("hairred"), 0x0ULL, reinterpret_cast<unsigned long long>("hands"), 0x0ULL,
    reinterpret_cast<unsigned long long>("hatmancblk"), 0x0ULL, reinterpret_cast<unsigned long long>("hatmancplaid"), 0x0ULL,
    reinterpret_cast<unsigned long long>("hattiger"), 0x0ULL, reinterpret_cast<unsigned long long>("hawaiired"), 0x0ULL,
    reinterpret_cast<unsigned long long>("hawaiiwht"), 0x0ULL, reinterpret_cast<unsigned long long>("head"), 0x0ULL,
    reinterpret_cast<unsigned long long>("helmet"), 0x0ULL, reinterpret_cast<unsigned long long>("highafro"), 0x0ULL,
    reinterpret_cast<unsigned long long>("highfade"), 0x0ULL, reinterpret_cast<unsigned long long>("hitop"), 0x0ULL,
    reinterpret_cast<unsigned long long>("hockey"), 0x0ULL, reinterpret_cast<unsigned long long>("hockeytop"), 0x0ULL,
    reinterpret_cast<unsigned long long>("hoodjackbeige"), 0x0ULL, reinterpret_cast<unsigned long long>("hoodyabase5"), 0x0ULL,
    reinterpret_cast<unsigned long long>("hoodyablack"), 0x0ULL, reinterpret_cast<unsigned long long>("hoodyablue"), 0x0ULL,
    reinterpret_cast<unsigned long long>("hoodyagreen"), 0x0ULL, reinterpret_cast<unsigned long long>("hoodyamerc"), 0x0ULL,
    reinterpret_cast<unsigned long long>("hoodyarockstar"), 0x0ULL, reinterpret_cast<unsigned long long>("hoodyb"), 0x0ULL,
    reinterpret_cast<unsigned long long>("jeansdenim"), 0x0ULL, reinterpret_cast<unsigned long long>("jhericurl"), 0x0ULL,
    reinterpret_cast<unsigned long long>("leather"), 0x0ULL, reinterpret_cast<unsigned long long>("leathertr"), 0x0ULL,
    reinterpret_cast<unsigned long long>("leathertrchaps"), 0x0ULL, reinterpret_cast<unsigned long long>("legs"), 0x0ULL,
    reinterpret_cast<unsigned long long>("legsblack"), 0x0ULL, reinterpret_cast<unsigned long long>("legsboxerswht"), 0x0ULL,
    reinterpret_cast<unsigned long long>("legsheart"), 0x0ULL, reinterpret_cast<unsigned long long>("legspantsgrey"), 0x0ULL,
    reinterpret_cast<unsigned long long>("letter"), 0x0ULL, reinterpret_cast<unsigned long long>("medic"), 0x0ULL,
    reinterpret_cast<unsigned long long>("medictr"), 0x0ULL, reinterpret_cast<unsigned long long>("mohawk"), 0x0ULL,
    reinterpret_cast<unsigned long long>("mohawkbeard"), 0x0ULL, reinterpret_cast<unsigned long long>("mohawkblond"), 0x0ULL,
    reinterpret_cast<unsigned long long>("mohawkpink"), 0x0ULL, reinterpret_cast<unsigned long long>("moto"), 0x0ULL,
    reinterpret_cast<unsigned long long>("neckafrica"), 0x0ULL, reinterpret_cast<unsigned long long>("neckcross"), 0x0ULL,
    reinterpret_cast<unsigned long long>("neckdollar"), 0x0ULL, reinterpret_cast<unsigned long long>("neckgold"), 0x0ULL,
    reinterpret_cast<unsigned long long>("neckhash"), 0x0ULL, reinterpret_cast<unsigned long long>("neckls"), 0x0ULL,
    reinterpret_cast<unsigned long long>("neckropeg"), 0x0ULL, reinterpret_cast<unsigned long long>("neckropes"), 0x0ULL,
    reinterpret_cast<unsigned long long>("necksaints"), 0x0ULL, reinterpret_cast<unsigned long long>("necksilver"), 0x0ULL,
    reinterpret_cast<unsigned long long>("painter"), 0x0ULL, reinterpret_cast<unsigned long long>("pimp"), 0x0ULL,
    reinterpret_cast<unsigned long long>("pimpshoe"), 0x0ULL, reinterpret_cast<unsigned long long>("pimptr"), 0x0ULL,
    reinterpret_cast<unsigned long long>("player_face"), 0x0ULL, reinterpret_cast<unsigned long long>("player_feet"), 0x0ULL,
    reinterpret_cast<unsigned long long>("player_legs"), 0x0ULL, reinterpret_cast<unsigned long long>("player_torso"), 0x0ULL,
    reinterpret_cast<unsigned long long>("policeshirt"), 0x0ULL, reinterpret_cast<unsigned long long>("policetr"), 0x0ULL,
    reinterpret_cast<unsigned long long>("sandal"), 0x0ULL, reinterpret_cast<unsigned long long>("sandalsock"), 0x0ULL,
    reinterpret_cast<unsigned long long>("shadesblk"), 0x0ULL, reinterpret_cast<unsigned long long>("shellsuit"), 0x0ULL,
    reinterpret_cast<unsigned long long>("shellsuittr"), 0x0ULL, reinterpret_cast<unsigned long long>("shirtablue"), 0x0ULL,
    reinterpret_cast<unsigned long long>("shirtagrey"), 0x0ULL, reinterpret_cast<unsigned long long>("shirtayellow"), 0x0ULL,
    reinterpret_cast<unsigned long long>("shirtbblue"), 0x0ULL, reinterpret_cast<unsigned long long>("shirtbcheck"), 0x0ULL,
    reinterpret_cast<unsigned long long>("shirtbgang"), 0x0ULL, reinterpret_cast<unsigned long long>("shirtbplaid"), 0x0ULL,
    reinterpret_cast<unsigned long long>("shoedressblk"), 0x0ULL, reinterpret_cast<unsigned long long>("shoedressbrn"), 0x0ULL,
    reinterpret_cast<unsigned long long>("shoesandal"), 0x0ULL, reinterpret_cast<unsigned long long>("shoespatz"), 0x0ULL,
    reinterpret_cast<unsigned long long>("shortsgang"), 0x0ULL, reinterpret_cast<unsigned long long>("shortsgrey"), 0x0ULL,
    reinterpret_cast<unsigned long long>("shortskhaki"), 0x0ULL, reinterpret_cast<unsigned long long>("sixtyniners"), 0x0ULL,
    reinterpret_cast<unsigned long long>("skullyblk"), 0x0ULL, reinterpret_cast<unsigned long long>("skullygrn"), 0x0ULL,
    reinterpret_cast<unsigned long long>("sleevtbrown"), 0x0ULL, reinterpret_cast<unsigned long long>("slope"), 0x0ULL,
    reinterpret_cast<unsigned long long>("snakeskin"), 0x0ULL, reinterpret_cast<unsigned long long>("sneakerbincblk"), 0x0ULL,
    reinterpret_cast<unsigned long long>("sneakerbincblu"), 0x0ULL, reinterpret_cast<unsigned long long>("sneakerbincgang"), 0x0ULL,
    reinterpret_cast<unsigned long long>("sneakerheatblk"), 0x0ULL, reinterpret_cast<unsigned long long>("sneakerheatgry"), 0x0ULL,
    reinterpret_cast<unsigned long long>("sneakerheatwht"), 0x0ULL, reinterpret_cast<unsigned long long>("sneakerproblu"), 0x0ULL,
    reinterpret_cast<unsigned long long>("sneakerprored"), 0x0ULL, reinterpret_cast<unsigned long long>("sneakerprowht"), 0x0ULL,
    reinterpret_cast<unsigned long long>("sportjack"), 0x0ULL, reinterpret_cast<unsigned long long>("stopwatch"), 0x0ULL,
    reinterpret_cast<unsigned long long>("suit1blk"), 0x0ULL, reinterpret_cast<unsigned long long>("suit1blue"), 0x0ULL,
    reinterpret_cast<unsigned long long>("suit1gang"), 0x0ULL, reinterpret_cast<unsigned long long>("suit1grey"), 0x0ULL,
    reinterpret_cast<unsigned long long>("suit1red"), 0x0ULL, reinterpret_cast<unsigned long long>("suit1trblk"), 0x0ULL,
    reinterpret_cast<unsigned long long>("suit1trblk2"), 0x0ULL, reinterpret_cast<unsigned long long>("suit1trblue"), 0x0ULL,
    reinterpret_cast<unsigned long long>("suit1trgang"), 0x0ULL, reinterpret_cast<unsigned long long>("suit1trgreen"), 0x0ULL,
    reinterpret_cast<unsigned long long>("suit1trgrey"), 0x0ULL, reinterpret_cast<unsigned long long>("suit1trred"), 0x0ULL,
    reinterpret_cast<unsigned long long>("suit1tryellow"), 0x0ULL, reinterpret_cast<unsigned long long>("suit1yellow"), 0x0ULL,
    reinterpret_cast<unsigned long long>("suit2grn"), 0x0ULL, reinterpret_cast<unsigned long long>("sweatrstar"), 0x0ULL,
    reinterpret_cast<unsigned long long>("tash"), 0x0ULL, reinterpret_cast<unsigned long long>("timberfawn"), 0x0ULL,
    reinterpret_cast<unsigned long long>("timbergrey"), 0x0ULL, reinterpret_cast<unsigned long long>("timberhike"), 0x0ULL,
    reinterpret_cast<unsigned long long>("timberred"), 0x0ULL, reinterpret_cast<unsigned long long>("torso"), 0x0ULL,
    reinterpret_cast<unsigned long long>("tracktr"), 0x0ULL, reinterpret_cast<unsigned long long>("tracktrblue"), 0x0ULL,
    reinterpret_cast<unsigned long long>("tracktrblustr"), 0x0ULL, reinterpret_cast<unsigned long long>("tracktreris"), 0x0ULL,
    reinterpret_cast<unsigned long long>("tracktrgang"), 0x0ULL, reinterpret_cast<unsigned long long>("tracktrpro"), 0x0ULL,
    reinterpret_cast<unsigned long long>("tracktrwhstr"), 0x0ULL, reinterpret_cast<unsigned long long>("trackytop1pro"), 0x0ULL,
    reinterpret_cast<unsigned long long>("trackytop2eris"), 0x0ULL, reinterpret_cast<unsigned long long>("tramline"), 0x0ULL,
    reinterpret_cast<unsigned long long>("trilbydrk"), 0x0ULL, reinterpret_cast<unsigned long long>("trilbylght"), 0x0ULL,
    reinterpret_cast<unsigned long long>("tshirt"), 0x0ULL, reinterpret_cast<unsigned long long>("tshirt2"), 0x0ULL,
    reinterpret_cast<unsigned long long>("tshirt2horiz"), 0x0ULL, reinterpret_cast<unsigned long long>("tshirtbase5"), 0x0ULL,
    reinterpret_cast<unsigned long long>("tshirtblunts"), 0x0ULL, reinterpret_cast<unsigned long long>("tshirtbobomonk"), 0x0ULL,
    reinterpret_cast<unsigned long long>("tshirtbobored"), 0x0ULL, reinterpret_cast<unsigned long long>("tshirterisorn"), 0x0ULL,
    reinterpret_cast<unsigned long long>("tshirterisyell"), 0x0ULL, reinterpret_cast<unsigned long long>("tshirtheatwht"), 0x0ULL,
    reinterpret_cast<unsigned long long>("tshirtilovels"), 0x0ULL, reinterpret_cast<unsigned long long>("tshirtlocgrey"), 0x0ULL,
    reinterpret_cast<unsigned long long>("tshirtmaddgrey"), 0x0ULL, reinterpret_cast<unsigned long long>("tshirtmaddgrn"), 0x0ULL,
    reinterpret_cast<unsigned long long>("tshirtmercgry"), 0x0ULL, reinterpret_cast<unsigned long long>("tshirtmercred"), 0x0ULL,
    reinterpret_cast<unsigned long long>("tshirtmercwht"), 0x0ULL, reinterpret_cast<unsigned long long>("tshirtproblk"), 0x0ULL,
    reinterpret_cast<unsigned long long>("tshirtprored"), 0x0ULL, reinterpret_cast<unsigned long long>("tshirtprowh"), 0x0ULL,
    reinterpret_cast<unsigned long long>("tshirtsuburb"), 0x0ULL, reinterpret_cast<unsigned long long>("tshirtwhite"), 0x0ULL,
    reinterpret_cast<unsigned long long>("tshirtzipcrm"), 0x0ULL, reinterpret_cast<unsigned long long>("tshirtzipgry"), 0x0ULL,
    reinterpret_cast<unsigned long long>("tuxedo"), 0x0ULL, reinterpret_cast<unsigned long long>("valet"), 0x0ULL,
    reinterpret_cast<unsigned long long>("vest"), 0x0ULL, reinterpret_cast<unsigned long long>("vestblack"), 0x0ULL,
    reinterpret_cast<unsigned long long>("visor"), 0x0ULL, reinterpret_cast<unsigned long long>("watchcro"), 0x0ULL,
    reinterpret_cast<unsigned long long>("watchcro2"), 0x0ULL, reinterpret_cast<unsigned long long>("watchgno"), 0x0ULL,
    reinterpret_cast<unsigned long long>("watchgno2"), 0x0ULL, reinterpret_cast<unsigned long long>("watchpink"), 0x0ULL,
    reinterpret_cast<unsigned long long>("watchpro"), 0x0ULL, reinterpret_cast<unsigned long long>("watchpro2"), 0x0ULL,
    reinterpret_cast<unsigned long long>("watchsub1"), 0x0ULL, reinterpret_cast<unsigned long long>("watchsub2"), 0x0ULL,
    reinterpret_cast<unsigned long long>("watchyellow"), 0x0ULL, reinterpret_cast<unsigned long long>("watchzip1"), 0x0ULL,
    reinterpret_cast<unsigned long long>("watchzip2"), 0x0ULL, reinterpret_cast<unsigned long long>("wcoatblue"), 0x0ULL,
    reinterpret_cast<unsigned long long>("wedge"), 0x0ULL, reinterpret_cast<unsigned long long>("worktrcamogrn"), 0x0ULL,
    reinterpret_cast<unsigned long long>("worktrcamogry"), 0x0ULL, reinterpret_cast<unsigned long long>("worktrgrey"), 0x0ULL,
    reinterpret_cast<unsigned long long>("worktrkhaki"), 0x0ULL, reinterpret_cast<unsigned long long>("zorro"), 0x0ULL,
    0x0ULL, 0x0ULL,
};
// clothesTextureNames 0x889ee0 D 80 B (source-only)
alignas(16) unsigned long long revstor_164_clothesTextureNames[10] asm("clothesTextureNames") = {
    reinterpret_cast<unsigned long long>("torso"), reinterpret_cast<unsigned long long>("head"), reinterpret_cast<unsigned long long>("torso"), reinterpret_cast<unsigned long long>("legs"),
    reinterpret_cast<unsigned long long>("feet"), reinterpret_cast<unsigned long long>("necklace"), reinterpret_cast<unsigned long long>("watch"), reinterpret_cast<unsigned long long>("glasses"),
    reinterpret_cast<unsigned long long>("hat"), reinterpret_cast<unsigned long long>("extra1"),
};
// colorInterp 0x8901d0 B 4 B (adapter)
alignas(16) unsigned char revstor_165_colorInterp[4] asm("colorInterp");
// contrastPShader 0x852310 D 8 B (source-only)
alignas(16) unsigned long long revstor_166_contrastPShader[1] asm("contrastPShader") = {
    reinterpret_cast<unsigned long long>("precision mediump float;uniform sampler2D Diffuse;varying mediump vec2 Out_Tex0;uniform mediump vec3 ContrastMult;uniform mediump vec3 ContrastAdd;void main(){\011gl_FragColor = texture2D(Diffuse, Out_Tex0);\011gl_FragColor.xyz = gl_FragColor.xyz * ContrastMult + ContrastAdd;}"),
};
// contrastVShader 0x852308 D 8 B (source-only)
alignas(16) unsigned long long revstor_167_contrastVShader[1] asm("contrastVShader") = {
    reinterpret_cast<unsigned long long>("precision highp float;attribute vec3 Position;attribute vec2 TexCoord0;varying mediump vec2 Out_Tex0;varying mediump float Out_Z;void main() {\011gl_Position = vec4(Position.xy, 0.0, 1.0);\011Out_Z = Position.z;\011Out_Tex0 = TexCoord0;}"),
};
// curEmulatorStateFlags 0x8944ac B 4 B (adapter)
alignas(16) unsigned char revstor_168_curEmulatorStateFlags[4] asm("curEmulatorStateFlags");
// curShaderStateFlags 0x8944a8 B 4 B (adapter)
alignas(16) unsigned char revstor_169_curShaderStateFlags[4] asm("curShaderStateFlags");
// currentMissionPage 0x976988 B 4 B (source-only)
alignas(16) unsigned char revstor_170_currentMissionPage[4] asm("currentMissionPage");
// currentSkipToMissionNumber 0x97698c B 4 B (source-only)
alignas(16) unsigned char revstor_171_currentSkipToMissionNumber[4] asm("currentSkipToMissionNumber");
// emu_InternalBlendEnabled 0x891178 B 1 B (adapter)
alignas(16) unsigned char revstor_172_emu_InternalBlendEnabled[1] asm("emu_InternalBlendEnabled");
// extraOffset 0x8861b8 D 4 B (adapter)
alignas(16) char revstor_173_extraOffset[4] asm("extraOffset") =
    "\031";
// fAvoidProbTimerDamp 0x8858c0 D 4 B (source-only)
alignas(16) unsigned char revstor_174_fAvoidProbTimerDamp[4] asm("fAvoidProbTimerDamp") = {
    102,102,102,63,
};
// fAvoidTweakFOV 0x8858c4 D 4 B (source-only)
alignas(16) unsigned char revstor_175_fAvoidTweakFOV[4] asm("fAvoidTweakFOV") = {
    51,51,147,63,
};
// fBikeBurstFallSpeed 0x88cf54 D 4 B (source-only)
alignas(16) unsigned char revstor_176_fBikeBurstFallSpeed[4] asm("fBikeBurstFallSpeed") = {
    154,153,153,62,
};
// fBikeBurstFallSpeedPlayer 0x88cf58 D 4 B (source-only)
alignas(16) unsigned char revstor_177_fBikeBurstFallSpeedPlayer[4] asm("fBikeBurstFallSpeedPlayer") = {
    205,204,12,63,
};
// fBikeBurstForceMult 0x88cf50 D 4 B (source-only)
alignas(16) unsigned char revstor_178_fBikeBurstForceMult[4] asm("fBikeBurstForceMult") = {
    10,215,163,60,
};
// fBurstBikeSpeedMax 0x88dd10 D 4 B (source-only)
alignas(16) unsigned char revstor_179_fBurstBikeSpeedMax[4] asm("fBurstBikeSpeedMax") = {
    143,194,245,61,
};
// fBurstBikeTyreMod 0x88dd0c D 4 B (source-only)
alignas(16) unsigned char revstor_180_fBurstBikeTyreMod[4] asm("fBurstBikeTyreMod") = {
    205,204,76,61,
};
// fBurstForceMult 0x88cf30 D 4 B (source-only)
alignas(16) unsigned char revstor_181_fBurstForceMult[4] asm("fBurstForceMult") = {
    143,194,245,60,
};
// fBurstSpeedMax 0x88dcfc D 4 B (source-only)
alignas(16) unsigned char revstor_182_fBurstSpeedMax[4] asm("fBurstSpeedMax") = {
    154,153,153,62,
};
// fBurstTyreMod 0x88dcf8 D 4 B (source-only)
alignas(16) unsigned char revstor_183_fBurstTyreMod[4] asm("fBurstTyreMod") = {
    184,30,5,62,
};
// fCloseNearClipLimit 0x885420 D 4 B (source-only)
alignas(16) unsigned char revstor_184_fCloseNearClipLimit[4] asm("fCloseNearClipLimit") = {
    154,153,25,62,
};
// fHeliMinHeightAboveWater 0x885978 D 4 B (source-only)
alignas(16) unsigned char revstor_185_fHeliMinHeightAboveWater[4] asm("fHeliMinHeightAboveWater") = {
    0,0,128,63,
};
// fPlayerAimRotRate 0x88f69c D 4 B (source-only)
alignas(16) unsigned char revstor_186_fPlayerAimRotRate[4] asm("fPlayerAimRotRate") = {
    46,227,205,59,
};
// fPlayerAimScale 0x88f694 D 4 B (source-only)
alignas(16) unsigned char revstor_187_fPlayerAimScale[4] asm("fPlayerAimScale") = {
    0,0,64,63,
};
// fPlayerAimScaleDist 0x88f698 D 4 B (source-only)
alignas(16) unsigned char revstor_188_fPlayerAimScaleDist[4] asm("fPlayerAimScaleDist") = {
    0,0,160,64,
};
// fRangeMult 0x88cf84 D 4 B (adapter)
alignas(16) unsigned char revstor_189_fRangeMult[4] asm("fRangeMult") = {
    154,153,25,63,
};
// fSeaplaneMinHeightAboveWater 0x88597c D 4 B (source-only)
alignas(16) unsigned char revstor_190_fSeaplaneMinHeightAboveWater[4] asm("fSeaplaneMinHeightAboveWater") = {
    0,0,0,192,
};
// fShapeLength 0x88cf7c D 4 B (adapter)
alignas(16) unsigned char revstor_191_fShapeLength[4] asm("fShapeLength") = {
    205,204,204,62,
};
// fShapeTime 0x88cf80 D 4 B (adapter)
alignas(16) unsigned char revstor_192_fShapeTime[4] asm("fShapeTime") = {
    205,204,76,61,
};
// fTweakBikeWheelTurnForce 0x88dd14 D 4 B (source-only)
alignas(16) unsigned char revstor_193_fTweakBikeWheelTurnForce[4] asm("fTweakBikeWheelTurnForce") = {
    0,0,0,64,
};
// faceTex 0x889ed0 D 8 B (source-only)
alignas(16) unsigned long long revstor_194_faceTex[1] asm("faceTex") = {
    reinterpret_cast<unsigned long long>("face"),
};
// faceTxdName 0x889e90 D 8 B (source-only)
alignas(16) unsigned long long revstor_195_faceTxdName[1] asm("faceTxdName") = {
    reinterpret_cast<unsigned long long>("player_face"),
};
// fatFaceTex 0x889ed8 D 8 B (source-only)
alignas(16) unsigned long long revstor_196_fatFaceTex[1] asm("fatFaceTex") = {
    reinterpret_cast<unsigned long long>("face_fat"),
};
// fatLegsTex 0x889ec0 D 8 B (source-only)
alignas(16) unsigned long long revstor_197_fatLegsTex[1] asm("fatLegsTex") = {
    reinterpret_cast<unsigned long long>("legs_fat"),
};
// fatTorsoTex 0x889ea8 D 8 B (source-only)
alignas(16) unsigned long long revstor_198_fatTorsoTex[1] asm("fatTorsoTex") = {
    reinterpret_cast<unsigned long long>("torso_fat"),
};
// feetDffName 0x889e78 D 8 B (source-only)
alignas(16) unsigned long long revstor_199_feetDffName[1] asm("feetDffName") = {
    reinterpret_cast<unsigned long long>("feet"),
};
// feetTxdName 0x889e98 D 8 B (source-only)
alignas(16) unsigned long long revstor_200_feetTxdName[1] asm("feetTxdName") = {
    reinterpret_cast<unsigned long long>("player_feet"),
};
// foreign_table 0x88e828 D 256 B (source-only)
alignas(16) char revstor_201_foreign_table[256] asm("foreign_table") =
    "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
    "\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\260\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
    "_\000\000\000\000\000\000\000\261\000\000\000\000\000\000\000\000\000\000\000_\000\000\000\000\000\000\000\000\000\257\000\200\000\201\000\202\000\000\000\203\000\000\000\204\000\205\000"
    "\206\000\207\000\210\000\211\000\212\000\213\000\214\000\215\000\000\000\255\000\216\000\217\000\220\000\000\000\221\000\000\000\000\000\222\000\223\000\224\000\225\000\000\000\000\000\226\000"
    "\227\000\230\000\231\000\000\000\232\000\000\000\233\000\234\000\235\000\236\000\237\000\240\000\241\000\242\000\243\000\244\000\000\000\256\000\245\000\246\000\247\000\000\000\250\000\000\000"
    "\000\000\251\000\252\000\253\000\254";
// gBeatTrackLookup 0x86887c D 28 B (source-only)
alignas(16) char revstor_202_gBeatTrackLookup[28] asm("gBeatTrackLookup") =
    "\264\000\257\000\262\000\263\000\262\000\257\000\257\000\257\000\257\000\260\000\270\000\267\000\266\000\265";
// gBuildings 0xbc0fbc B 4 B (adapter)
alignas(16) unsigned char revstor_203_gBuildings[4] asm("gBuildings");
// gCinematicModeSwitchDir 0x885501 D 1 B (source-only)
alignas(16) unsigned char revstor_204_gCinematicModeSwitchDir[1] asm("gCinematicModeSwitchDir") = {
    1,
};
// gCollisionLookup 0x867c4c D 3120 B (source-only)
alignas(16) char revstor_205_gCollisionLookup[3120] asm("gCollisionLookup") =
    "\"\000\000\000\"\000\000\000F\000\000\000d\000\000\000\"\000\000\000\"\000\000\000F\000\000\000d\000\000\000\"\000\000\000\"\000\000\000F\000\000\000d\000\000\000"
    "\"\000\000\000\"\000\000\000F\000\000\000d\000\000\000\"\000\000\000\"\000\000\000F\000\000\000d\000\000\000\"\000\000\000\"\000\000\000F\000\000\000d\000\000\000"
    "\"\000\000\000\"\000\000\000F\000\000\000d\000\000\000\"\000\000\000\"\000\000\000F\000\000\000d\000\000\000\"\000\000\000\"\000\000\000F\000\000\000d\000\000\000"
    "\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000"
    "\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000"
    "\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000"
    "\"\000\000\000\"\000\000\000F\000\000\000d\000\000\000\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000"
    "\"\000\000\000\"\000\000\000F\000\000\000d\000\000\000\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000"
    "\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000\"\000\000\000\"\000\000\000F\000\000\000d\000\000\000"
    "\"\000\000\000\"\000\000\000F\000\000\000d\000\000\000\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000"
    "\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000"
    "\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000\"\000\000\000\"\000\000\000F\000\000\000d\000\000\000\"\000\000\000\"\000\000\000F\000\000\000d\000\000\000"
    "\"\000\000\000\"\000\000\000F\000\000\000d\000\000\000\"\000\000\000\"\000\000\000F\000\000\000d\000\000\000\377\377\377\377\377\377\377\377\000\000\000\000\024\000\000\000"
    "\377\377\377\377\377\377\377\377\000\000\000\000\024\000\000\000\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000"
    "#\000\000\000%\000\000\000Z\000\000\0002\000\000\000!\000\000\000!\000\000\000\000\000\000\0002\000\000\000(\000\000\000(\000\000\000<\000\000\000(\000\000\000"
    "\377\377\377\377\377\377\377\377\000\000\000\000\036\000\000\000\377\377\377\377\377\377\377\377\000\000\000\000\036\000\000\000\377\377\377\377\377\377\377\377\000\000\000\000\036\000\000\000"
    "\377\377\377\377\377\377\377\377\000\000\000\000\000\000\000\000\377\377\377\377\377\377\377\377\000\000\000\000\000\000\000\000.\000\000\000.\000\000\000Z\000\000\000P\000\000\000"
    "A\000\000\000A\000\000\000<\000\000\000d\000\000\000>\000\000\000>\000\000\000P\000\000\000d\000\000\000 \000\000\000 \000\000\000(\000\000\000d\000\000\000"
    "E\000\000\000G\000\000\000P\000\000\000(\000\000\000E\000\000\000G\000\000\000P\000\000\000(\000\000\000A\000\000\000A\000\000\000<\000\000\000d\000\000\000"
    "6\000\000\0006\000\000\0002\000\000\000d\000\000\000\036\000\000\000\036\000\000\000<\000\000\000d\000\000\000&\000\000\000&\000\000\000F\000\000\000<\000\000\000"
    "<\000\000\000<\000\000\000\000\000\000\000\036\000\000\000\014\000\000\000\016\000\000\000\000\000\000\000(\000\000\000\377\377\377\377\377\377\377\377\000\000\000\000\024\000\000\000"
    "\024\000\000\000\034\000\000\000Z\000\000\000d\000\000\000\024\000\000\000\034\000\000\000Z\000\000\000d\000\000\000\024\000\000\000\034\000\000\000Z\000\000\000d\000\000\000"
    "\377\377\377\377\377\377\377\377\001\000\000\000\024\000\000\000<\000\000\000<\000\000\000\000\000\000\000\036\000\000\000\004\000\000\000\004\000\000\000<\000\000\000\036\000\000\000"
    "\"\000\000\000\"\000\000\000F\000\000\000d\000\000\000\023\000\000\000\023\000\000\000P\000\000\0002\000\000\000\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000"
    "!\000\000\000!\000\000\000\000\000\000\0002\000\000\000!\000\000\000!\000\000\000\000\000\000\0002\000\000\000\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000"
    "\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000"
    "\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000"
    "\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000"
    "\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000\"\000\000\000\"\000\000\000F\000\000\000d\000\000\000\"\000\000\000\"\000\000\000F\000\000\000d\000\000\000"
    "\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000\"\000\000\000\"\000\000\000F\000\000\000d\000\000\000\"\000\000\000\"\000\000\000F\000\000\000d\000\000\000"
    "!\000\000\000!\000\000\000\000\000\000\0002\000\000\000!\000\000\000!\000\000\000\000\000\000\0002\000\000\000!\000\000\000!\000\000\000\000\000\000\0002\000\000\000"
    "!\000\000\000!\000\000\000\000\000\000\0002\000\000\000!\000\000\000!\000\000\000\000\000\000\0002\000\000\000!\000\000\000!\000\000\000\000\000\000\0002\000\000\000"
    "\377\377\377\377\377\377\377\377\000\000\000\000\024\000\000\000\377\377\377\377\377\377\377\377\000\000\000\000\024\000\000\000\377\377\377\377\377\377\377\377\000\000\000\000\024\000\000\000"
    "\377\377\377\377\377\377\377\377\000\000\000\000\024\000\000\000\377\377\377\377\377\377\377\377\000\000\000\000\024\000\000\000\"\000\000\000\"\000\000\000F\000\000\000d\000\000\000"
    "!\000\000\000!\000\000\000\000\000\000\0002\000\000\000\"\000\000\000\"\000\000\000F\000\000\000d\000\000\000!\000\000\000!\000\000\000\000\000\000\0002\000\000\000"
    "!\000\000\000!\000\000\000\000\000\000\0002\000\000\000\"\000\000\000\"\000\000\000F\000\000\000d\000\000\000\"\000\000\000\"\000\000\000F\000\000\000d\000\000\000"
    "\"\000\000\000\"\000\000\000F\000\000\000d\000\000\000\"\000\000\000\"\000\000\000F\000\000\000d\000\000\000\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000"
    "\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000"
    "\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000"
    "\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000"
    "\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000"
    "\"\000\000\000\"\000\000\000F\000\000\000d\000\000\000\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000"
    "\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000\"\000\000\000\"\000\000\000F\000\000\000d\000\000\000\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000"
    "\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000\"\000\000\000\"\000\000\000F\000\000\000d\000\000\000"
    "\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000\"\000\000\000\"\000\000\000F\000\000\000d\000\000\000"
    "\"\000\000\000\"\000\000\000F\000\000\000d\000\000\000\"\000\000\000\"\000\000\000F\000\000\000d\000\000\000!\000\000\000!\000\000\000\000\000\000\0002\000\000\000"
    "\"\000\000\000\"\000\000\000F\000\000\000d\000\000\000\"\000\000\000\"\000\000\000F\000\000\000d\000\000\000\"\000\000\000\"\000\000\000F\000\000\000d\000\000\000"
    "\"\000\000\000\"\000\000\000F\000\000\000d\000\000\000\"\000\000\000\"\000\000\000F\000\000\000d\000\000\000\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000"
    "\"\000\000\000\"\000\000\000F\000\000\000d\000\000\000\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000"
    "\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000"
    "\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000"
    "\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000\377\377\377\377\377\377\377\377\000\000\000\000\024\000\000\000\377\377\377\377\377\377\377\377\000\000\000\000\024\000\000\000"
    "\377\377\377\377\377\377\377\377\000\000\000\000\024\000\000\000\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000!\000\000\000!\000\000\000\000\000\000\000F\000\000\000"
    "\004\000\000\000\004\000\000\000<\000\000\000\036\000\000\000\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000\"\000\000\000\"\000\000\000F\000\000\000d\000\000\000"
    "A\000\000\000A\000\000\000<\000\000\000d\000\000\000\037\000\000\000\037\000\000\000\000\000\000\000\024\000\000\000A\000\000\000A\000\000\000<\000\000\000d\000\000\000"
    "\"\000\000\000\"\000\000\000F\000\000\000d\000\000\000\012\000\000\000\012\000\000\000(\000\000\000\012\000\000\000?\000\000\000@\000\000\0002\000\000\000P\000\000\000"
    "7\000\000\0007\000\000\000<\000\000\000P\000\000\000;\000\000\000;\000\000\000\036\000\000\000\024\000\000\000\004\000\000\000\004\000\000\000<\000\000\000\036\000\000\000"
    "'\000\000\000'\000\000\0002\000\000\000P\000\000\000-\000\000\000-\000\000\000F\000\000\000(\000\000\000(\000\000\000(\000\000\000F\000\000\0002\000\000\000"
    "(\000\000\000(\000\000\000F\000\000\0002\000\000\0003\000\000\0003\000\000\000\036\000\000\0002\000\000\0004\000\000\0004\000\000\0002\000\000\000\024\000\000\000"
    "/\000\000\0001\000\000\000\036\000\000\000\024\000\000\000A\000\000\000A\000\000\000<\000\000\000d\000\000\000\377\377\377\377\377\377\377\377\000\000\000\000\000\000\000\000"
    "\377\377\377\377\377\377\377\377\000\000\000\000\000\000\000\000\377\377\377\377\377\377\377\377\000\000\000\000\000\000\000\000\377\377\377\377\377\377\377\377\000\000\000\000\000\000\000\000"
    "\377\377\377\377\377\377\377\377\000\000\000\000\000\000\000\000\377\377\377\377\377\377\377\377\000\000\000\000\000\000\000\000\377\377\377\377\377\377\377\377\000\000\000\000\000\000\000\000"
    "\377\377\377\377\377\377\377\377\000\000\000\000\000\000\000\000\377\377\377\377\377\377\377\377\000\000\000\000\000\000\000\000\005\000\000\000\011\000\000\000Z\000\000\000<\000\000\000"
    "\013\000\000\000\013\000\000\000\000\000\000\000\036\000\000\000=\000\000\000=\000\000\000\000\000\000\000(\000\000\0002\000\000\0002\000\000\000\000\000\000\000\036\000\000\000"
    "\000\000\000\000\002\000\000\000\000\000\000\000F\000\000\000\000\000\000\000\002\000\000\000\000\000\000\000\036\000\000\000\004\000\000\000\006\000\000\000\000\000\000\000(";
// gColourBottom 0xbc2784 B 4 B (source-only)
alignas(16) unsigned char revstor_206_gColourBottom[4] asm("gColourBottom");
// gColourTop 0xbc2780 B 4 B (source-only)
alignas(16) unsigned char revstor_207_gColourTop[4] asm("gColourTop");
// gEmgSpeechLookup 0x874710 D 6256 B (source-only)
alignas(16) char revstor_208_gEmgSpeechLookup[6256] asm("gEmgSpeechLookup") =
    "\000\000\002\000\000\000\002\000\000\000\004\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\003\000\004\000\003\000\004\000"
    "\005\000\006\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\005\000\006\000\005\000\006\000\007\000\010\000\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\007\000\011\000\007\000\012\000\011\000\014\000\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\"\000$\000\377\377\377\377%\000(\000\033\000\037\000\027\000\034\000"
    "#\000(\000)\0001\000\032\000\037\000$\000,\000'\000,\000\377\377\377\377\377\377\377\377\377\377\377\377\030\000\033\000\026\000\032\000\026\000\027\000\023\000\026\000"
    "\030\000\034\000\026\000\031\000\377\377\377\377\035\000\"\000&\000*\000%\000'\000'\000*\000\032\000\034\000\"\000&\000\037\000'\000\036\000!\000$\000+\000"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\012\000\013\000\013\000\014\000\015\000\016\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\000\000\004\000\000\000\007\000\000\000\006\000\000\000\005\000\000\000\005\000%\000*\000\030\000\034\000)\000/\000 \000$\000\035\000 \000)\0000\0002\0005\000"
    " \000#\000-\0003\000-\0003\000\037\000#\000\032\000\035\000\027\000\034\000\034\000\037\000\033\000\037\000\030\000\033\000\027\000\031\000\035\000!\000\032\000\035\000"
    "\377\377\377\377#\000$\000+\000.\000(\000,\000+\0000\000\035\000 \000'\000.\000(\000+\000\"\000(\000,\0003\000\005\000\012\000\000\000\006\000"
    "\000\000\003\000\000\000\002\000\014\000\017\000\015\000\020\000\017\000\022\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\020\000\021\000\021\000\022\000\023\000\024\000\017\000\024\000\016\000\025\000\022\000\027\000\013\000\016\000\011\000\014\000\021\000\030\000\023\000\032\000\030\000\037\000\020\000\030\000"
    "\021\000\025\0006\0008\000$\000'\000:\000B\000-\0001\000.\0002\000>\000E\000A\000E\000-\0000\000<\000C\000@\000D\000/\0004\000"
    "-\0001\000&\000*\000+\000/\000*\000-\000'\000+\000\036\000!\000+\000.\000(\000,\000\377\377\377\377.\0009\000<\000A\000:\000A\000"
    "?\000D\000(\000.\0009\000@\0002\0008\0003\0005\000B\000E\000\013\000\017\000\007\000\014\000\004\000\010\000\003\000\006\000\022\000\023\000\023\000\024\000"
    "\025\000\026\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\031\000\035\000\033\000\036\000 \000#\000\031\000\033\000\026\000\031\0009\000>\000"
    "(\000,\000C\000I\0002\0005\0003\0007\000F\000L\000F\000J\0001\0005\000D\000J\000E\000L\0005\0009\0002\0006\000+\000.\000"
    "0\0005\000.\0003\000,\0001\000\"\000&\000/\0004\000-\0001\000\000\000\003\000:\000A\000B\000G\000B\000G\000E\000J\000/\0005\000"
    "A\000F\0009\000>\0006\000<\000F\000N\000\020\000\025\000\015\000\021\000\011\000\014\000\007\000\011\000\024\000\027\000\025\000\030\000\027\000\032\000\025\000\"\000"
    "\026\000\037\000\030\000%\000\017\000\027\000\015\000\023\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377?\000H\000-\0005\000J\000V\000"
    "6\000<\0008\000?\000M\000Y\000K\000U\0006\000@\000K\000V\000M\000W\000:\000A\0007\000B\000/\0004\0006\000=\0004\000:\000"
    "2\0008\000'\000+\0005\000:\0002\0009\000\004\000\011\000B\000G\000H\000Q\000H\000Q\000K\000R\0006\000B\000G\000O\000?\000D\000"
    "=\000F\000O\000[\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\030\000\031\000\031\000\032\000\033\000\034\000\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\032\000\033\000\033\000\034\000\035\000\036\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377R\000V\000;\000?\000_\000f\000H\000K\000J\000O\000e\000i\000_\000c\000"
    "G\000J\000a\000d\000d\000j\000\377\377\377\377\377\377\377\377\377\377\377\377F\000J\000C\000F\000A\000D\0002\0006\000C\000F\000@\000D\000"
    "\377\377\377\377R\000W\000\\\000`\000[\000_\000[\000_\000\377\377\377\377W\000Z\000\377\377\377\377O\000W\000g\000l\000\026\000\034\000\377\377\377\377"
    "\377\377\377\377\377\377\377\377\034\000\035\000\035\000\036\000\037\000 \000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\036\000\037\000\037\000\037\000!\000\"\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377 \000$\000 \000%\000"
    "#\000(\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\000\000\011\000"
    "\000\000\007\000\000\000\013\000\000\000\006\000\000\000\010\000\005\000\012\000\010\000\016\000\007\000\016\000\006\000\013\000\006\000\013\000\377\377\377\377\377\377\377\3770\0009\000"
    "%\000)\000!\000(\0001\0007\0006\000=\000\377\377\377\3774\0007\0004\000<\000$\000*\000\036\000'\000\035\000!\000\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377%\000*\000/\0007\000-\0004\0001\0009\000\377\377\377\377/\0004\000\377\377\377\377"
    ")\000.\0004\000=\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\012\000\016\000\010\000\015\000\014\000\021\000"
    "\007\000\012\000\377\377\377\377\013\000\020\000\017\000\022\000\017\000\027\000\014\000\017\000\014\000\020\000+\0005\000\035\000#\000\377\377\377\377*\000,\000)\000-\000"
    "8\000=\000>\000@\000$\000,\0008\000;\000=\000?\000+\000.\000(\000,\000\"\000%\000'\000*\000&\000)\000#\000&\000\035\000\035\000"
    "'\000*\000$\000'\000\377\377\377\377+\000-\0008\000;\0005\0009\000:\000>\000!\000'\0005\0008\000,\0001\000/\0002\000>\000A\000"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377#\000'\000 \000#\000&\000+\000\030\000\033\000\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377(\0001\000$\0001\000,\0007\000\034\000)\000\024\000\033\000\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\3772\000=\0002\000=\0008\000C\000*\0005\000\034\000$\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\036\000 \000\037\000(\000*\000.\000\034\000\"\000\037\000\"\000d\000g\000"
    "G\000I\000m\000r\000W\000[\000X\000[\000z\000~\000u\000x\000V\000X\000k\000r\000w\000|\000Q\000U\000Z\000\\\000H\000J\000"
    "S\000V\000O\000R\000L\000O\0007\0009\000N\000Q\000J\000M\000\023\000\025\000b\000f\000f\000k\000e\000j\000e\000j\000\377\377\377\377"
    "c\000g\000\377\377\377\377n\000s\000{\000\202\000)\000.\000\"\000&\000\026\000\030\000\020\000\022\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377!\000$\000)\0002\000/\0004\000#\000)\000#\000)\000h\000m\000J\000M\000s\000}\000"
    "\\\000^\000\\\000^\000\177\000\205\000y\000}\000Y\000]\000s\000x\000}\000\205\000V\000\\\000]\000`\000K\000P\000W\000\\\000S\000X\000"
    "P\000U\000:\000=\000R\000U\000N\000R\000\026\000\032\000g\000k\000l\000p\000k\000n\000k\000p\000\377\377\377\377h\000n\000\377\377\377\377"
    "t\000x\000\203\000\213\000/\0002\000'\000,\000\031\000\035\000\023\000\025\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377$\000)\000\377\377\377\377\032\000\036\000W\000X\000@\000A\000g\000l\000L\000P\000\377\377\377\377"
    "j\000k\000d\000e\000K\000O\000\377\377\377\377k\000l\000\377\377\377\377M\000P\000;\000@\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\015\000\022\000X\000Y\000\377\377\377\377\377\377\377\377\377\377\377\377F\000G\000\377\377\377\377H\000I\000X\000Y\000m\000n\000"
    "\377\377\377\377\034\000!\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\000\000\010\000\000\000\005\000\000\000\005\000\000\000\010\000\000\000\004\000\000\000\010\000\000\000\011\000"
    "\000\000\010\000\000\000\010\000\000\000\011\000\000\000\005\000\000\000\006\000\000\000\007\000\000\000\004\000\000\000\003\000\000\000\004\000\000\000\002\000\000\000\004\000\000\000\003\000"
    "\377\377\377\377\000\000\012\000\000\000\012\000\000\000\012\000\000\000\011\000\000\000\002\000\000\000\011\000\000\000\007\000\000\000\010\000\000\000\010\000\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\011\000\015\000\006\000\011\000\006\000\014\000\011\000\013\000\005\000\007\000\011\000\014\000\012\000\016\000\011\000\012\000\011\000\014\000"
    "\012\000\016\000\006\000\011\000\007\000\014\000\010\000\011\000\005\000\010\000\377\377\377\377\377\377\377\377\003\000\005\000\005\000\011\000\004\000\007\000\377\377\377\377\377\377\377\377"
    "\013\000\015\000\013\000\017\000\012\000\016\000\003\000\005\000\012\000\015\000\010\000\013\000\011\000\014\000\011\000\015\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\016\000\021\000\012\000\015\000\015\000\021\000\014\000\016\000\010\000\012\000\015\000\020\000\017\000\025\000\013\000\015\000\015\000\021\000\017\000\024\000\012\000\017\000"
    "\377\377\377\377\012\000\014\000\011\000\014\000\010\000\013\000\011\000\014\000\006\000\011\000\012\000\015\000\010\000\013\000\377\377\377\377\013\000\016\000\016\000\025\000\020\000\025\000"
    "\017\000\025\000\006\000\013\000\016\000\023\000\014\000\020\000\015\000\020\000\016\000\022\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\022\000\025\000"
    "\016\000\021\000\022\000\030\000\017\000\022\000\013\000\016\000\021\000\027\000\026\000\033\000\016\000\020\000\022\000\027\000\025\000\033\000\020\000\023\000\015\000\021\000\015\000\021\000"
    "\015\000\021\000\014\000\017\000\015\000\020\000\012\000\015\000\016\000\021\000\014\000\017\000\377\377\377\377\017\000\023\000\026\000\031\000\026\000\031\000\026\000\031\000\014\000\020\000"
    "\024\000\027\000\377\377\377\377\021\000\024\000\023\000\032\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\026\000!\000\022\000\027\000\031\000$\000"
    "\023\000\032\000\017\000\026\000\030\000\"\000\034\000(\000\021\000\031\000\030\000#\000\034\000&\000\024\000\036\000\022\000\031\000\022\000\026\000\022\000\027\000\020\000\025\000"
    "\021\000\025\000\016\000\022\000\022\000\027\000\020\000\025\000\377\377\377\377\024\000\034\000\032\000%\000\032\000$\000\032\000&\000\021\000\031\000\030\000!\000\021\000\036\000"
    "\025\000\035\000\033\000#\000\000\000\004\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377I\000K\0006\0007\000W\000Y\000=\000@\000@\000B\000"
    "Z\000^\000V\000Y\000A\000A\000W\000Z\000X\000\\\000B\000E\000C\000H\0005\0007\000>\000@\000;\000<\0009\000:\000,\000.\000"
    ";\000<\000:\000<\000\377\377\377\377H\000K\000R\000T\000R\000T\000S\000U\000\377\377\377\377P\000Q\000\377\377\377\377G\000I\000\\\000_\000"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377L\000Q\0008\000:\000Z\000^\000A\000G\000C\000I\000_\000d\000Z\000^\000"
    "B\000F\000[\000`\000]\000c\000F\000J\000I\000L\0008\000:\000A\000E\000=\000B\000;\000@\000/\0001\000=\000B\000=\000?\000"
    "\012\000\014\000L\000Q\000U\000[\000U\000Z\000V\000Z\000C\000E\000R\000V\000E\000G\000J\000N\000`\000f\000\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377Y\000c\000B\000F\000\377\377\377\377Q\000V\000P\000W\000l\000v\000f\000n\000P\000U\000e\000j\000"
    "m\000v\000K\000P\000Q\000Y\000A\000G\000K\000R\000G\000N\000E\000K\000\377\377\377\377G\000M\000E\000I\000\377\377\377\377Z\000a\000"
    "a\000e\000`\000d\000`\000d\000\377\377\377\377[\000b\000\377\377\377\377Z\000f\000o\000z\000$\000(\000\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377w\000y\000o\000t\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377g\000m\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    " \000&\000 \000%\000\034\000\"\000\032\000\034\000\"\000&\000\036\000#\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\004\000\007\000"
    "\005\000\010\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\035\000#\000\022\000\033\000\015\000\025\000\012\000\017";
// gEmgSpeechVoiceLookup 0x87431c D 920 B (adapter)
alignas(16) char revstor_209_gEmgSpeechVoiceLookup[920] asm("gEmgSpeechVoiceLookup") =
    "VOICE_EMG_ARMY1\000\000\000\000\000VOICE_EMG_ARMY2\000\000\000\000\000VOICE_EM"
    "G_ARMY3\000\000\000\000\000VOICE_EMG_EMT1\000\000\000\000\000\000VOICE_EMG_EMT2\000\000"
    "\000\000\000\000VOICE_EMG_EMT3\000\000\000\000\000\000VOICE_EMG_EMT4\000\000\000\000\000\000VOIC"
    "E_EMG_EMT5\000\000\000\000\000\000VOICE_EMG_FBI2\000\000\000\000\000\000VOICE_EMG_FB"
    "I3\000\000\000\000\000\000VOICE_EMG_FBI4\000\000\000\000\000\000VOICE_EMG_FBI5\000\000\000\000\000\000"
    "VOICE_EMG_FBI6\000\000\000\000\000\000VOICE_EMG_LAPD1\000\000\000\000\000VOICE_EM"
    "G_LAPD2\000\000\000\000\000VOICE_EMG_LAPD3\000\000\000\000\000VOICE_EMG_LAPD4\000"
    "\000\000\000\000VOICE_EMG_LAPD5\000\000\000\000\000VOICE_EMG_LAPD6\000\000\000\000\000VOIC"
    "E_EMG_LAPD7\000\000\000\000\000VOICE_EMG_LAPD8\000\000\000\000\000VOICE_EMG_LV"
    "PD1\000\000\000\000\000VOICE_EMG_LVPD2\000\000\000\000\000VOICE_EMG_LVPD3\000\000\000\000\000"
    "VOICE_EMG_LVPD4\000\000\000\000\000VOICE_EMG_LVPD5\000\000\000\000\000VOICE_EM"
    "G_MCOP1\000\000\000\000\000VOICE_EMG_MCOP2\000\000\000\000\000VOICE_EMG_MCOP3\000"
    "\000\000\000\000VOICE_EMG_MCOP4\000\000\000\000\000VOICE_EMG_MCOP5\000\000\000\000\000VOIC"
    "E_EMG_MCOP6\000\000\000\000\000VOICE_EMG_PULASKI\000\000\000VOICE_EMG_RC"
    "OP1\000\000\000\000\000VOICE_EMG_RCOP2\000\000\000\000\000VOICE_EMG_RCOP3\000\000\000\000\000"
    "VOICE_EMG_RCOP4\000\000\000\000\000VOICE_EMG_SFPD1\000\000\000\000\000VOICE_EM"
    "G_SFPD2\000\000\000\000\000VOICE_EMG_SFPD3\000\000\000\000\000VOICE_EMG_SFPD4\000"
    "\000\000\000\000VOICE_EMG_SFPD5\000\000\000\000\000VOICE_EMG_SWAT1\000\000\000\000\000VOIC"
    "E_EMG_SWAT2\000\000\000\000\000VOICE_EMG_SWAT4\000\000\000\000\000VOICE_EMG_SW"
    "AT6";
// gEmgSpeechVoiceToBankLookup 0x8746b4 D 92 B (source-only)
alignas(16) unsigned char revstor_210_gEmgSpeechVoiceToBankLookup[92] asm("gEmgSpeechVoiceToBankLookup") = {
    109,1,110,1,111,1,112,1,113,1,114,1,115,1,116,1,
    117,1,118,1,119,1,120,1,121,1,122,1,123,1,124,1,
    125,1,126,1,127,1,128,1,129,1,130,1,131,1,132,1,
    133,1,134,1,135,1,136,1,137,1,138,1,139,1,140,1,
    141,1,142,1,143,1,144,1,145,1,146,1,147,1,148,1,
    149,1,150,1,151,1,152,1,153,1,154,1,
};
// gGenSpeechLookup 0x869aee D 43054 B (source-only)
alignas(16) unsigned char revstor_211_gGenSpeechLookup[43054] asm("gGenSpeechLookup") = {
    0,2,0,2,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,0,2,255,255,255,255,255,255,255,255,
    255,255,3,4,3,4,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,3,4,255,255,255,255,255,255,
    255,255,255,255,5,6,5,6,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,5,6,255,255,255,255,
    255,255,255,255,255,255,7,10,7,10,5,10,6,13,255,255,
    3,9,255,255,255,255,0,7,6,15,2,9,2,9,0,5,
    6,12,5,11,0,5,5,13,255,255,255,255,255,255,0,3,
    255,255,0,9,255,255,255,255,11,20,3,12,255,255,0,5,
    255,255,255,255,5,14,6,12,255,255,255,255,4,7,0,5,
    0,4,0,5,7,12,4,8,6,11,0,7,6,11,5,14,
    255,255,255,255,0,5,4,8,5,10,0,4,6,10,255,255,
    0,4,4,10,4,9,0,4,5,11,4,10,6,16,255,255,
    255,255,0,9,4,13,7,16,3,12,255,255,255,255,13,23,
    255,255,0,7,0,9,5,12,0,9,5,14,255,255,255,255,
    4,9,255,255,2,6,5,9,3,10,6,14,255,255,255,255,
    6,13,0,6,8,17,0,9,7,13,4,7,255,255,4,8,
    10,19,255,255,4,13,0,9,3,11,255,255,255,255,6,8,
    6,12,3,12,255,255,255,255,255,255,11,19,6,14,0,8,
    5,11,6,11,5,10,6,13,4,6,4,11,5,11,6,12,
    255,255,4,9,4,9,5,11,255,255,3,8,4,12,0,5,
    0,8,255,255,3,12,5,14,0,12,255,255,255,255,255,255,
    255,255,255,255,8,16,6,13,5,11,6,15,7,16,255,255,
    255,255,4,10,11,20,6,12,255,255,255,255,9,19,5,13,
    6,15,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    0,6,8,16,255,255,6,13,5,9,255,255,6,13,255,255,
    255,255,255,255,255,255,255,255,0,5,255,255,0,8,255,255,
    255,255,255,255,255,255,0,4,255,255,0,7,255,255,255,255,
    0,4,0,3,255,255,255,255,5,14,5,14,8,16,0,5,
    0,9,0,6,7,13,255,255,0,3,0,2,0,1,255,255,
    255,255,255,255,0,5,255,255,0,6,255,255,7,10,255,255,
    0,9,5,12,9,14,0,3,11,15,11,15,11,21,14,22,
    0,4,10,20,0,4,4,15,8,17,16,28,10,17,10,17,
    6,13,13,16,12,23,255,255,14,25,26,38,8,20,0,8,
    4,8,10,14,10,20,0,4,0,7,21,33,13,22,13,26,
    6,10,0,4,0,4,15,28,13,23,8,16,0,14,8,15,
    6,20,5,13,6,14,13,23,9,14,12,24,8,19,12,17,
    15,25,0,11,0,8,6,13,9,18,11,23,5,15,11,20,
    0,12,5,12,11,22,10,20,5,10,12,23,11,25,17,24,
    0,10,0,7,10,19,14,23,17,30,13,23,0,10,0,4,
    24,36,16,26,8,23,10,21,13,27,10,21,15,24,255,255,
    255,255,10,15,0,0,7,10,10,17,11,20,15,31,255,255,
    0,4,14,27,7,16,18,32,10,21,14,23,8,17,6,19,
    9,14,20,32,255,255,14,16,10,20,12,17,28,40,21,28,
    9,15,13,20,13,22,24,35,7,13,11,20,20,31,15,27,
    9,20,12,20,12,21,11,19,14,19,7,10,12,17,12,23,
    13,20,6,12,10,16,10,14,12,21,5,22,9,16,13,22,
    6,18,9,16,255,255,13,15,15,24,13,24,20,33,16,25,
    21,35,24,34,28,38,17,29,14,22,12,24,16,25,17,28,
    0,11,255,255,11,15,21,30,13,20,8,20,255,255,20,29,
    14,23,16,27,6,18,255,255,0,4,23,34,32,40,4,12,
    0,4,7,12,17,25,255,255,14,22,10,15,0,11,14,24,
    0,4,0,4,0,13,0,13,7,21,6,18,7,16,9,16,
    0,4,0,4,255,255,255,255,5,13,0,4,8,18,28,36,
    0,9,5,9,255,255,10,14,0,7,15,26,15,22,17,22,
    6,10,10,21,7,18,14,23,5,11,4,8,3,7,2,6,
    0,9,0,6,0,4,6,10,0,4,7,14,0,11,255,255,
    0,4,10,18,13,26,15,23,255,255,16,19,16,19,41,44,
    41,46,24,27,40,43,255,255,38,41,39,41,48,52,25,26,
    25,26,21,23,255,255,43,46,6,9,43,47,52,54,34,39,
    26,29,9,12,255,255,35,38,255,255,255,255,48,53,33,35,
    255,255,255,255,255,255,255,255,40,42,39,40,34,37,255,255,
    22,22,40,42,24,26,30,33,255,255,255,255,35,41,41,48,
    34,37,37,41,24,26,20,22,34,37,30,33,35,38,32,35,
    30,34,34,38,26,27,28,29,28,30,22,24,39,43,40,42,
    38,39,32,34,26,29,37,38,45,48,49,53,44,47,31,35,
    255,255,53,55,255,255,48,54,43,47,52,55,255,255,255,255,
    255,255,255,255,35,38,255,255,21,22,29,32,31,34,52,55,
    255,255,255,255,46,50,255,255,46,51,45,48,50,52,36,40,
    41,44,30,31,51,55,255,255,255,255,32,34,28,32,53,55,
    48,51,255,255,40,45,38,40,45,47,35,38,47,52,52,55,
    48,51,41,45,255,255,39,44,255,255,255,255,23,25,26,27,
    255,255,255,255,19,22,31,34,32,35,37,41,255,255,255,255,
    255,255,34,37,39,42,255,255,255,255,255,255,44,47,62,64,
    35,36,48,51,54,61,52,56,255,255,47,51,255,255,42,45,
    46,51,35,35,255,255,255,255,50,54,34,36,40,44,255,255,
    47,49,34,36,255,255,41,46,255,255,255,255,61,68,54,56,
    26,29,255,255,255,255,44,46,255,255,40,44,32,35,27,30,
    46,48,255,255,255,255,31,39,36,41,255,255,34,37,34,37,
    35,37,255,255,255,255,255,255,255,255,20,22,255,255,44,48,
    56,60,26,29,255,255,4,7,255,255,17,20,43,46,255,255,
    255,255,255,255,43,46,46,50,36,40,255,255,255,255,12,13,
    10,12,255,255,255,255,9,12,255,255,255,255,33,36,29,31,
    11,14,10,13,40,43,255,255,47,50,255,255,20,23,20,23,
    56,64,57,63,255,255,51,56,255,255,255,255,52,59,69,77,
    255,255,255,255,255,255,21,28,51,58,14,17,60,64,255,255,
    40,46,255,255,17,20,255,255,45,49,255,255,255,255,62,68,
    42,47,255,255,255,255,255,255,255,255,54,61,52,57,255,255,
    255,255,23,26,60,65,35,39,50,53,41,45,19,23,49,56,
    61,66,44,48,46,54,255,255,255,255,51,57,46,51,50,56,
    49,55,255,255,58,61,39,42,35,39,36,39,34,36,55,60,
    53,56,52,57,255,255,255,255,50,53,64,70,65,73,62,67,
    255,255,255,255,69,76,255,255,65,73,65,70,70,77,43,51,
    41,49,255,255,255,255,58,65,255,255,29,32,40,48,44,49,
    73,81,255,255,255,255,58,64,33,39,64,71,64,68,61,69,
    53,58,255,255,37,41,73,80,255,255,23,30,39,46,42,47,
    255,255,255,255,53,60,56,64,55,60,255,255,255,255,255,255,
    73,79,66,73,61,66,24,27,63,71,45,53,34,41,34,38,
    32,37,56,64,32,36,23,27,41,45,41,46,49,53,255,255,
    32,35,44,51,51,56,61,67,255,255,20,27,41,49,255,255,
    255,255,255,255,255,255,255,255,255,255,63,72,66,72,36,42,
    53,58,64,72,255,255,255,255,22,28,71,79,45,48,255,255,
    255,255,64,73,43,48,45,50,255,255,255,255,255,255,255,255,
    255,255,30,36,255,255,16,25,60,66,255,255,57,65,46,51,
    255,255,58,66,255,255,255,255,255,255,255,255,255,255,51,55,
    255,255,50,56,255,255,255,255,255,255,255,255,29,35,255,255,
    65,69,255,255,255,255,255,255,12,15,255,255,255,255,54,62,
    27,36,30,36,11,16,60,65,73,80,54,58,255,255,12,13,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,47,52,
    255,255,15,18,255,255,60,66,70,77,72,78,4,7,24,27,
    24,27,65,71,64,68,255,255,57,62,255,255,255,255,255,255,
    255,255,37,42,37,42,33,38,255,255,255,255,18,21,65,72,
    255,255,47,54,255,255,21,24,255,255,50,55,255,255,255,255,
    69,76,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,27,29,66,71,40,44,54,58,46,51,24,27,
    57,62,67,71,49,56,55,57,255,255,255,255,255,255,52,59,
    57,62,56,61,46,51,62,67,43,48,40,43,40,45,37,40,
    61,69,255,255,58,65,255,255,255,255,255,255,255,255,255,255,
    68,74,255,255,255,255,77,87,255,255,255,255,255,255,255,255,
    255,255,255,255,0,6,0,6,66,72,255,255,33,33,49,49,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    70,75,59,63,255,255,255,255,255,255,255,255,255,255,255,255,
    48,53,255,255,255,255,61,68,255,255,255,255,255,255,255,255,
    255,255,80,86,255,255,255,255,28,29,72,77,54,60,255,255,
    39,45,255,255,255,255,37,43,28,31,46,48,47,50,255,255,
    255,255,36,38,52,59,255,255,255,255,255,255,255,255,255,255,
    67,74,255,255,255,255,255,255,255,255,255,255,73,78,73,78,
    43,48,255,255,255,255,255,255,255,255,255,255,80,89,49,52,
    255,255,255,255,74,81,49,51,255,255,255,255,255,255,255,255,
    255,255,255,255,37,41,255,255,255,255,67,72,255,255,255,255,
    255,255,255,255,67,73,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,57,62,255,255,10,19,255,255,255,255,255,255,
    255,255,70,77,255,255,255,255,255,255,16,19,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,59,65,255,255,
    14,15,14,17,13,14,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,19,22,255,255,255,255,78,87,79,84,8,11,
    28,31,28,31,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,23,26,255,255,255,255,255,255,255,255,
    255,255,32,35,32,35,72,79,69,78,39,44,63,72,255,255,
    58,65,60,70,78,87,43,48,43,48,39,44,29,36,59,67,
    22,27,73,82,55,62,55,65,39,48,25,29,255,255,56,63,
    5,9,8,13,85,95,48,57,45,54,17,20,255,255,255,255,
    62,71,58,64,55,63,22,29,30,35,72,78,45,48,59,64,
    52,59,28,32,255,255,72,82,57,61,58,64,31,38,26,31,
    58,62,60,68,63,67,62,68,52,57,255,255,49,56,44,48,
    46,49,41,46,70,74,57,63,66,74,44,54,43,49,54,63,
    71,80,74,84,75,84,48,55,5,9,96,102,47,57,74,84,
    71,81,78,87,52,58,50,57,7,9,7,8,85,94,255,255,
    34,36,50,56,255,255,82,91,255,255,255,255,65,76,40,48,
    72,81,69,78,76,79,64,69,60,66,42,49,81,90,255,255,
    31,35,47,52,54,60,56,65,58,66,75,83,78,87,61,67,
    48,59,53,61,72,81,95,103,74,83,67,75,30,35,78,86,
    61,68,42,49,57,61,38,43,65,70,44,51,32,37,49,55,
    63,69,66,72,39,45,39,41,60,67,57,65,68,77,255,255,
    28,31,50,57,75,86,76,85,37,44,57,63,70,81,57,71,
    87,99,79,90,49,60,59,65,73,82,50,59,255,255,29,37,
    96,105,53,59,59,68,255,255,90,99,52,59,51,65,59,68,
    255,255,255,255,82,91,57,64,42,51,255,255,26,34,77,85,
    255,255,66,73,52,59,41,50,74,83,255,255,255,255,49,54,
    42,52,51,61,56,64,49,60,63,66,9,13,20,23,255,255,
    0,2,36,43,11,14,78,87,70,80,39,47,15,18,20,24,
    255,255,21,28,63,72,37,48,37,45,17,20,66,74,81,90,
    74,82,29,38,16,19,18,21,15,18,45,53,7,15,13,17,
    17,20,10,14,53,61,40,49,255,255,14,18,67,72,88,92,
    85,87,12,17,36,43,36,43,255,255,88,99,51,57,76,79,
    255,255,76,86,255,255,98,107,74,81,74,81,54,60,37,43,
    255,255,28,33,92,100,63,70,255,255,55,64,30,34,15,34,
    67,74,10,14,255,255,108,118,67,73,115,124,21,25,10,14,
    10,14,255,255,72,76,76,85,34,39,36,42,82,88,53,58,
    65,69,60,65,33,36,63,68,83,91,62,68,255,255,255,255,
    255,255,255,255,69,74,68,72,69,73,58,62,71,75,60,64,
    49,53,50,54,47,52,75,81,255,255,80,85,66,72,60,66,
    255,255,93,102,255,255,96,104,62,71,10,14,115,126,99,108,
    255,255,95,107,97,106,62,67,62,69,10,11,9,10,109,116,
    255,255,39,42,65,71,255,255,98,107,255,255,5,19,255,255,
    56,62,255,255,90,99,255,255,79,87,76,82,255,255,103,107,
    255,255,36,39,255,255,69,76,66,74,67,75,87,95,90,97,
    81,85,60,67,72,79,91,100,112,122,98,109,89,98,39,44,
    94,100,69,74,52,58,72,78,44,48,255,255,52,56,38,45,
    56,62,76,82,79,86,58,67,45,51,75,82,255,255,94,105,
    255,255,32,38,62,69,99,109,86,92,45,49,64,72,82,90,
    72,78,107,116,96,102,255,255,255,255,95,106,66,74,255,255,
    38,45,112,121,60,64,78,86,255,255,105,114,60,64,255,255,
    79,86,255,255,255,255,92,100,65,75,255,255,255,255,35,40,
    93,100,0,4,255,255,69,74,255,255,87,96,5,8,255,255,
    255,255,63,72,69,77,255,255,255,255,75,80,255,255,24,31,
    0,6,255,255,46,52,15,20,99,106,81,90,53,60,19,24,
    25,29,15,34,37,44,255,255,49,60,46,52,255,255,86,93,
    102,112,95,104,102,111,255,255,255,255,255,255,255,255,16,21,
    18,22,21,25,255,255,255,255,255,255,27,30,19,22,79,89,
    93,98,88,93,18,22,44,48,44,48,255,255,100,104,255,255,
    255,255,255,255,98,102,255,255,255,255,82,86,82,86,61,63,
    255,255,255,255,255,255,255,255,71,76,255,255,255,255,35,39,
    255,255,255,255,255,255,255,255,119,124,255,255,125,129,255,255,
    255,255,255,255,255,255,113,116,86,91,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,53,59,255,255,255,255,255,255,255,255,
    67,72,255,255,255,255,255,255,105,110,255,255,255,255,127,131,
    109,116,255,255,108,113,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,72,76,255,255,255,255,0,4,255,255,
    255,255,255,255,255,255,255,255,255,255,88,92,83,87,255,255,
    255,255,255,255,255,255,255,255,255,255,75,80,255,255,96,100,
    255,255,255,255,68,72,80,84,101,108,123,128,255,255,255,255,
    255,255,101,104,255,255,255,255,83,87,53,56,255,255,61,67,
    255,255,255,255,255,255,255,255,74,79,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,110,117,93,97,50,55,73,78,
    255,255,79,83,117,120,255,255,255,255,255,255,255,255,75,79,
    255,255,255,255,122,126,69,72,87,91,255,255,115,120,255,255,
    255,255,92,96,255,255,255,255,101,105,255,255,255,255,255,255,
    255,255,101,104,255,255,255,255,75,78,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,104,109,255,255,
    255,255,255,255,255,255,255,255,255,255,107,112,255,255,255,255,
    255,255,30,34,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,113,122,105,110,112,117,255,255,255,255,255,255,255,255,
    22,26,255,255,255,255,255,255,255,255,255,255,31,38,255,255,
    255,255,99,103,94,101,23,27,49,52,49,52,126,139,111,122,
    255,255,110,124,255,255,255,255,83,92,114,124,255,255,255,255,
    255,255,50,58,103,111,40,45,107,117,255,255,74,84,255,255,
    40,43,255,255,104,111,255,255,21,24,125,133,78,88,255,255,
    255,255,255,255,255,255,82,94,117,126,255,255,51,59,48,54,
    97,107,64,73,77,84,75,87,37,43,77,90,100,112,74,89,
    71,79,255,255,255,255,109,119,103,118,110,127,109,113,70,83,
    85,95,72,82,61,68,59,68,60,68,87,95,73,78,94,105,
    255,255,255,255,106,114,109,119,96,106,111,122,255,255,255,255,
    132,145,255,255,95,108,114,124,114,125,72,85,75,85,255,255,
    255,255,123,128,255,255,47,51,85,95,90,101,117,131,255,255,
    255,255,123,136,69,80,97,107,105,116,122,129,93,98,255,255,
    68,72,114,126,255,255,46,55,91,99,82,90,255,255,255,255,
    101,111,103,114,90,95,255,255,255,255,255,255,129,138,118,131,
    106,116,53,59,112,122,82,92,66,76,97,104,63,70,106,113,
    76,87,53,60,71,80,95,102,95,99,255,255,61,69,109,118,
    110,120,112,123,255,255,46,55,75,85,126,138,255,255,255,255,
    255,255,255,255,255,255,121,131,112,125,76,90,76,86,112,120,
    255,255,255,255,51,62,127,136,80,86,255,255,255,255,121,130,
    72,84,72,86,255,255,255,255,255,255,255,255,255,255,57,64,
    255,255,48,58,105,113,255,255,121,131,79,88,255,255,122,133,
    255,255,255,255,255,255,255,255,255,255,112,122,255,255,110,119,
    255,255,32,35,255,255,6,7,97,108,255,255,113,121,255,255,
    255,255,255,255,35,38,255,255,255,255,103,113,68,79,61,72,
    25,30,99,110,131,142,111,121,255,255,23,25,27,30,22,24,
    255,255,255,255,255,255,255,255,255,255,110,121,255,255,39,42,
    255,255,137,147,110,117,110,121,28,33,53,56,53,56,140,151,
    123,130,255,255,125,133,255,255,255,255,93,102,125,134,87,92,
    87,92,64,68,59,68,112,120,46,51,118,126,255,255,85,95,
    255,255,44,47,255,255,112,120,255,255,255,255,134,141,89,99,
    255,255,31,36,255,255,255,255,95,104,127,135,255,255,255,255,
    55,57,108,114,74,84,85,92,88,97,44,46,91,100,113,123,
    90,102,80,85,255,255,255,255,120,130,119,129,128,137,114,118,
    84,93,96,104,83,89,69,78,69,73,69,76,96,104,79,82,
    106,115,255,255,255,255,115,122,120,129,107,116,123,130,255,255,
    255,255,146,158,255,255,109,118,125,134,126,137,86,96,86,93,
    255,255,255,255,129,135,255,255,52,54,96,103,102,109,132,138,
    255,255,255,255,137,143,81,91,108,113,117,126,130,138,99,103,
    255,255,73,75,127,136,255,255,56,64,100,108,91,94,255,255,
    255,255,112,120,115,122,96,101,255,255,255,255,255,255,139,148,
    132,143,117,125,60,65,123,131,93,97,77,83,105,110,71,75,
    114,122,88,94,61,70,81,87,103,109,100,106,255,255,70,75,
    119,128,121,129,124,134,255,255,56,62,86,93,139,150,255,255,
    255,255,255,255,255,255,255,255,132,143,126,135,91,102,87,95,
    121,126,255,255,255,255,63,71,137,144,87,92,255,255,255,255,
    131,138,85,92,87,95,255,255,255,255,255,255,255,255,255,255,
    65,73,255,255,59,66,114,119,255,255,132,140,89,97,255,255,
    134,142,255,255,255,255,255,255,255,255,255,255,123,131,255,255,
    120,128,255,255,255,255,255,255,255,255,109,117,255,255,122,131,
    255,255,255,255,30,34,39,42,255,255,255,255,114,124,80,88,
    73,81,31,36,111,122,143,153,122,129,255,255,26,28,31,34,
    255,255,255,255,255,255,255,255,31,35,255,255,122,132,255,255,
    43,46,255,255,148,158,118,128,122,129,34,39,57,60,57,60,
    255,255,131,135,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,69,76,255,255,255,255,128,134,255,255,
    255,255,255,255,255,255,255,255,121,127,255,255,255,255,142,150,
    255,255,255,255,37,40,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,115,120,255,255,255,255,100,104,47,51,105,108,
    127,130,103,109,86,89,255,255,66,69,131,134,130,136,140,145,
    119,123,94,98,105,111,94,96,79,83,77,80,77,81,109,112,
    255,255,118,123,255,255,255,255,255,255,255,255,255,255,131,137,
    255,255,255,255,160,170,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,142,145,255,255,255,255,104,108,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    104,110,255,255,255,255,255,255,255,255,65,68,255,255,95,98,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    159,163,255,255,255,255,255,255,132,137,100,101,255,255,112,118,
    78,79,255,255,95,101,255,255,255,255,255,255,108,111,255,255,
    255,255,255,255,255,255,255,255,255,255,65,72,255,255,151,158,
    255,255,255,255,255,255,255,255,255,255,144,155,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,146,153,255,255,255,255,
    255,255,139,145,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,120,127,255,255,255,255,255,255,
    255,255,146,153,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    132,137,255,255,255,255,35,38,255,255,255,255,255,255,255,255,
    92,95,82,88,255,255,255,255,255,255,131,138,255,255,255,255,
    35,37,25,27,255,255,255,255,255,255,36,39,255,255,255,255,
    255,255,255,255,255,255,255,255,129,135,130,136,255,255,61,63,
    61,62,152,155,136,142,61,64,134,138,255,255,123,128,103,110,
    135,142,93,95,93,95,69,71,255,255,121,125,52,55,135,141,
    83,88,96,104,71,75,48,51,255,255,128,133,255,255,255,255,
    151,157,100,102,255,255,255,255,255,255,255,255,105,109,136,140,
    92,95,60,67,58,59,121,129,90,94,97,104,105,110,52,57,
    109,114,131,138,255,255,255,255,72,80,70,75,135,140,137,144,
    146,152,124,129,99,106,112,119,97,99,84,89,81,86,82,84,
    113,119,83,87,124,127,81,88,90,92,123,125,130,133,117,123,
    138,140,79,83,255,255,171,176,255,255,119,124,135,142,138,143,
    97,100,255,255,255,255,255,255,146,149,255,255,55,55,109,113,
    110,117,139,143,255,255,255,255,144,151,92,96,114,121,127,134,
    139,145,111,117,104,110,76,78,137,143,255,255,255,255,109,113,
    99,106,88,94,80,86,130,137,255,255,102,107,73,80,98,103,
    139,146,164,173,144,150,126,132,66,68,138,144,102,104,255,255,
    119,120,80,82,123,127,102,103,71,76,255,255,110,114,255,255,
    107,112,255,255,255,255,130,135,135,141,255,255,255,255,255,255,
    159,164,104,108,56,58,79,84,98,104,91,99,156,161,136,141,
    255,255,96,101,127,131,95,102,255,255,255,255,154,159,93,95,
    109,116,255,255,146,150,93,94,96,101,115,121,255,255,255,255,
    112,117,81,88,74,81,255,255,255,255,128,131,255,255,141,147,
    98,103,66,71,154,157,255,255,255,255,255,255,78,83,255,255,
    132,137,73,77,129,132,255,255,255,255,255,255,255,255,118,121,
    255,255,138,144,100,105,67,71,255,255,43,46,255,255,51,56,
    125,130,255,255,255,255,255,255,123,129,154,158,139,143,255,255,
    255,255,38,41,28,30,255,255,255,255,28,31,255,255,255,255,
    133,137,50,55,47,50,28,31,159,164,136,140,137,142,255,255,
    64,65,63,64,156,158,143,146,255,255,139,142,255,255,129,131,
    111,115,143,148,96,97,96,97,72,72,255,255,126,127,255,255,
    142,145,89,92,105,106,255,255,52,53,255,255,134,137,255,255,
    255,255,255,255,103,105,130,133,41,41,255,255,255,255,110,112,
    141,143,96,97,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,88,91,128,130,255,255,93,95,126,130,255,255,
    124,129,141,146,255,255,255,255,255,255,117,120,125,131,143,147,
    144,146,101,105,94,96,255,255,255,255,150,151,255,255,56,57,
    255,255,118,120,144,147,255,255,255,255,152,154,97,97,122,126,
    135,138,146,149,118,121,111,113,79,79,144,146,255,255,255,255,
    114,115,107,108,95,99,87,88,255,255,123,125,108,110,81,84,
    104,106,147,151,255,255,151,156,133,136,69,70,145,146,105,106,
    84,85,121,122,83,84,128,132,104,105,77,78,88,89,115,117,
    112,113,113,116,76,78,129,131,136,138,142,145,255,255,255,255,
    94,96,165,170,109,111,59,60,85,87,105,106,100,104,255,255,
    142,148,103,107,102,105,132,136,103,106,255,255,255,255,255,255,
    96,97,117,121,255,255,255,255,95,97,102,104,122,124,255,255,
    255,255,255,255,89,92,82,83,255,255,255,255,255,255,255,255,
    148,151,104,108,255,255,158,160,255,255,255,255,64,67,255,255,
    99,102,138,140,78,81,133,134,19,19,255,255,255,255,255,255,
    122,124,255,255,145,148,106,108,255,255,39,39,47,48,255,255,
    57,58,131,134,255,255,255,255,41,42,130,132,159,162,255,255,
    118,121,29,29,42,43,31,32,64,67,255,255,32,33,40,40,
    19,20,138,141,56,57,255,255,32,33,165,167,255,255,255,255,
    255,255,66,67,65,66,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,51,52,255,255,255,255,255,255,
    255,255,255,255,68,69,67,68,202,202,185,186,102,103,173,177,
    255,255,173,174,166,168,185,186,130,131,130,131,111,113,77,78,
    157,158,255,255,181,182,128,130,158,160,118,120,91,92,255,255,
    183,184,255,255,33,34,206,207,106,107,134,136,42,42,255,255,
    255,255,163,166,176,177,130,132,112,116,95,96,162,164,129,131,
    144,146,155,157,83,84,152,154,191,193,165,167,124,125,125,126,
    108,109,180,182,172,173,189,191,165,167,139,140,158,160,130,130,
    133,136,121,123,107,108,150,151,97,99,159,160,126,128,131,133,
    175,177,175,176,182,185,187,189,127,128,255,255,224,225,121,124,
    172,175,187,188,185,187,106,110,97,98,255,255,255,255,188,189,
    255,255,87,88,155,156,165,167,183,187,255,255,255,255,202,203,
    98,100,172,173,181,183,183,186,157,158,149,151,108,108,188,190,
    10,11,69,70,148,149,142,143,145,147,114,115,210,212,170,171,
    146,147,123,125,143,145,193,195,238,240,196,198,179,181,102,103,
    188,189,147,148,123,124,158,159,116,117,186,187,146,147,112,113,
    123,124,159,160,148,150,154,156,110,111,165,166,184,186,193,196,
    9,10,73,75,97,98,211,214,144,146,89,92,116,117,136,137,
    151,154,225,226,191,193,115,117,149,151,180,181,138,140,255,255,
    79,80,204,205,136,136,169,170,10,11,188,189,133,134,147,149,
    158,159,9,10,255,255,155,157,124,126,121,122,255,255,75,76,
    167,167,255,255,196,198,145,147,115,116,194,196,255,255,255,255,
    75,76,125,126,132,136,186,188,133,135,255,255,25,25,255,255,
    255,255,255,255,159,161,255,255,187,190,154,155,100,101,40,40,
    255,255,255,255,97,98,176,178,96,100,89,93,47,48,175,177,
    204,207,196,197,122,123,34,34,84,85,255,255,76,78,27,28,
    64,65,41,42,26,26,191,193,63,64,255,255,72,73,214,216,
    185,187,189,192,255,255,70,71,69,70,203,205,187,188,104,107,
    178,183,255,255,175,179,169,173,187,190,132,136,132,136,114,116,
    79,81,159,162,91,94,183,187,131,134,161,165,121,124,93,94,
    35,36,185,188,255,255,35,37,208,212,108,114,137,139,43,44,
    255,255,255,255,167,169,178,181,133,136,117,121,97,99,165,167,
    132,135,147,149,158,161,85,87,155,159,194,198,168,172,126,128,
    127,131,110,114,183,186,174,179,192,196,168,171,141,143,161,165,
    131,134,137,139,124,126,109,113,152,155,100,104,161,164,129,133,
    134,137,178,181,177,181,186,188,190,194,129,132,255,255,226,229,
    125,129,176,181,189,194,188,192,111,116,99,102,255,255,255,255,
    190,193,255,255,89,90,157,158,168,171,188,193,255,255,20,21,
    204,208,101,103,174,179,184,187,187,189,159,162,152,154,109,111,
    191,195,12,12,71,73,150,153,144,146,148,152,116,118,213,217,
    172,175,148,151,126,130,146,148,196,201,241,245,199,202,182,185,
    104,104,190,191,149,150,125,126,160,161,255,255,188,192,148,149,
    114,116,125,126,161,163,151,154,157,161,112,112,167,170,187,190,
    197,202,11,12,76,79,99,102,215,219,147,150,93,96,118,121,
    138,141,155,159,227,230,194,197,118,123,152,155,182,185,141,144,
    255,255,81,84,206,209,137,138,171,173,12,13,190,193,135,136,
    150,152,160,163,11,12,19,20,255,255,127,130,123,126,255,255,
    77,80,168,169,255,255,199,202,148,151,117,120,197,201,255,255,
    255,255,77,81,127,131,137,141,189,192,136,139,168,169,26,27,
    255,255,255,255,255,255,162,163,255,255,191,194,156,160,102,104,
    41,41,255,255,35,36,99,103,179,183,101,106,94,97,49,50,
    178,181,208,213,198,200,124,127,35,36,86,87,255,255,79,83,
    29,32,66,66,43,44,27,28,194,197,65,69,255,255,74,75,
    217,219,188,191,193,196,255,255,72,75,71,74,236,242,208,214,
    255,255,205,213,255,255,233,237,209,216,224,227,255,255,255,255,
    255,255,255,255,193,197,95,99,203,208,255,255,187,194,255,255,
    95,98,255,255,224,231,255,255,38,41,221,226,145,150,255,255,
    255,255,255,255,255,255,209,215,211,216,255,255,255,255,106,110,
    178,182,144,150,157,163,170,176,98,102,170,177,211,217,182,186,
    136,141,255,255,255,255,196,201,180,186,206,212,198,204,171,178,
    198,205,163,169,172,176,135,142,122,127,182,189,130,133,176,180,
    255,255,181,189,217,220,211,214,229,234,217,221,255,255,255,255,
    233,238,255,255,214,219,215,220,216,222,147,154,127,134,255,255,
    255,255,231,234,255,255,107,110,186,189,255,255,224,230,255,255,
    255,255,241,247,104,108,215,223,226,231,216,221,178,182,178,181,
    131,137,232,237,255,255,255,255,181,188,175,180,255,255,255,255,
    232,237,199,206,178,181,255,255,203,210,249,254,255,255,244,249,
    215,222,128,132,231,236,175,179,139,143,180,183,142,147,203,207,
    158,163,126,130,149,154,185,189,183,188,255,255,132,136,198,205,
    215,220,243,249,255,255,255,255,127,134,236,242,255,255,255,255,
    255,255,255,255,255,255,234,241,208,214,135,141,192,196,217,222,
    172,179,255,255,255,255,232,237,163,164,200,204,255,255,218,224,
    152,158,189,196,225,233,255,255,255,255,255,255,255,255,127,134,
    255,255,255,255,179,182,255,255,232,238,162,168,255,255,233,243,
    255,255,255,255,255,255,255,255,205,210,221,226,255,255,198,205,
    255,255,36,38,255,255,255,255,182,187,255,255,225,229,255,255,
    255,255,255,255,85,88,255,255,255,255,202,208,255,255,255,255,
    51,55,212,219,233,238,203,209,255,255,37,39,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,232,239,255,255,87,90,
    255,255,236,240,201,212,205,211,45,48,255,255,255,255,0,4,
    0,5,255,255,0,2,255,255,0,3,255,255,0,5,0,1,
    0,1,255,255,0,5,0,4,255,255,0,4,0,5,0,7,
    255,255,255,255,255,255,255,255,255,255,255,255,6,10,0,2,
    7,12,255,255,255,255,255,255,0,4,0,5,4,7,255,255,
    0,3,255,255,255,255,255,255,0,6,0,3,0,5,255,255,
    0,5,0,4,255,255,255,255,255,255,0,3,0,4,255,255,
    0,5,255,255,255,255,0,3,0,3,255,255,0,4,0,3,
    0,5,255,255,255,255,255,255,0,3,0,6,0,2,255,255,
    255,255,7,12,7,15,255,255,255,255,0,4,255,255,0,4,
    255,255,255,255,0,3,255,255,0,1,0,4,0,2,0,5,
    255,255,255,255,0,5,255,255,0,7,255,255,0,6,0,3,
    0,5,0,3,0,9,255,255,0,3,255,255,0,2,0,4,
    0,3,255,255,0,5,0,2,0,4,0,6,0,10,5,10,
    0,5,255,255,0,4,0,5,0,4,0,5,0,3,0,3,
    0,4,0,5,0,5,0,3,0,3,0,4,0,4,0,2,
    0,3,255,255,255,255,255,255,0,2,0,4,255,255,0,4,
    0,2,0,3,0,4,0,5,255,255,0,5,0,4,0,5,
    0,6,255,255,255,255,0,3,6,10,0,5,0,7,255,255,
    5,8,0,4,0,5,0,5,255,255,255,255,255,255,0,5,
    0,3,255,255,255,255,4,7,255,255,0,5,0,4,255,255,
    0,5,255,255,255,255,255,255,255,255,0,6,255,255,0,6,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    0,7,255,255,255,255,255,255,255,255,255,255,0,4,0,4,
    0,7,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,0,4,0,8,255,255,255,255,255,255,
    22,30,23,31,5,11,21,31,255,255,16,27,18,29,29,36,
    18,21,18,21,14,18,17,20,24,39,255,255,26,31,39,51,
    21,33,9,16,255,255,255,255,21,28,255,255,255,255,34,42,
    23,28,27,35,255,255,5,9,5,9,255,255,24,30,17,24,
    15,21,16,21,21,29,14,19,15,20,24,32,15,18,25,34,
    20,27,18,27,26,31,12,18,9,16,14,21,19,26,24,30,
    16,23,21,27,13,24,13,20,23,27,21,27,11,16,24,34,
    26,30,25,28,11,19,8,15,20,24,24,32,31,37,24,31,
    11,18,255,255,37,44,27,37,24,32,22,30,28,42,22,36,
    25,35,255,255,255,255,16,23,255,255,11,15,18,23,255,255,
    32,42,255,255,255,255,28,39,17,27,255,255,22,32,24,39,
    18,25,20,32,15,23,33,40,0,4,17,22,21,27,18,21,
    41,52,29,41,16,29,21,29,23,30,36,44,14,25,21,31,
    32,44,28,36,21,28,255,255,22,32,20,26,255,255,11,16,
    18,20,24,32,21,27,13,18,17,24,15,25,22,27,23,34,
    17,19,23,31,19,24,17,24,0,3,16,19,25,35,25,34,
    34,50,26,34,36,42,35,44,39,51,30,37,23,39,25,31,
    26,34,29,37,12,22,255,255,16,21,31,43,21,26,21,29,
    0,4,30,40,24,33,28,37,19,31,0,3,5,8,35,50,
    41,53,13,25,255,255,13,15,26,38,255,255,23,30,16,23,
    12,15,25,36,255,255,255,255,14,21,14,21,22,36,19,24,
    17,22,17,26,5,8,5,9,255,255,255,255,14,15,5,10,
    19,31,37,46,10,16,255,255,255,255,255,255,8,16,27,37,
    23,26,23,29,255,255,22,30,19,25,24,29,12,21,9,11,
    8,11,7,9,10,22,255,255,5,8,255,255,5,9,15,23,
    12,19,255,255,5,9,19,27,27,36,24,32,255,255,255,255,
    255,255,31,34,255,255,255,255,35,37,255,255,255,255,255,255,
    37,39,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,31,32,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,33,36,31,33,
    28,30,255,255,255,255,255,255,20,23,21,22,255,255,255,255,
    255,255,32,35,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,28,31,255,255,25,27,21,22,255,255,255,255,255,255,
    255,255,35,36,255,255,255,255,255,255,29,32,33,35,255,255,
    255,255,255,255,255,255,255,255,255,255,38,42,31,34,43,45,
    255,255,255,255,255,255,255,255,28,30,255,255,16,16,255,255,
    24,26,255,255,255,255,255,255,255,255,255,255,38,40,33,36,
    40,42,255,255,255,255,24,26,41,43,255,255,255,255,255,255,
    255,255,255,255,44,45,255,255,30,33,31,34,255,255,255,255,
    255,255,255,255,37,40,29,32,255,255,33,35,30,33,22,23,
    255,255,23,25,37,40,255,255,255,255,255,255,29,31,28,31,
    255,255,22,23,255,255,27,30,25,29,255,255,255,255,255,255,
    255,255,54,58,255,255,43,45,48,50,255,255,255,255,255,255,
    255,255,35,37,38,41,255,255,255,255,255,255,255,255,27,29,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    54,56,255,255,255,255,255,255,255,255,255,255,255,255,34,35,
    255,255,255,255,40,42,255,255,255,255,255,255,255,255,255,255,
    27,30,23,26,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,50,52,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,31,34,31,36,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    27,29,20,22,255,255,255,255,28,31,41,44,38,41,255,255,
    255,255,255,255,35,37,255,255,15,18,38,39,255,255,31,34,
    255,255,40,43,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,20,22,255,255,255,255,33,34,255,255,
    255,255,255,255,29,32,255,255,255,255,255,255,255,255,255,255,
    34,35,31,33,255,255,255,255,30,32,255,255,23,25,255,255,
    255,255,255,255,36,40,31,33,34,36,255,255,255,255,22,25,
    255,255,255,255,255,255,255,255,28,30,23,24,255,255,255,255,
    19,21,37,38,37,39,255,255,24,27,19,22,255,255,36,40,
    255,255,255,255,23,26,255,255,255,255,255,255,255,255,35,38,
    46,48,255,255,255,255,255,255,255,255,255,255,255,255,17,18,
    255,255,255,255,43,45,255,255,255,255,255,255,255,255,255,255,
    37,41,43,46,255,255,35,37,255,255,44,47,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,36,39,35,35,255,255,
    29,31,38,41,255,255,41,43,33,36,255,255,255,255,34,35,
    255,255,17,18,255,255,255,255,255,255,255,255,255,255,255,255,
    32,33,255,255,24,25,255,255,255,255,30,34,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,27,30,255,255,255,255,255,255,
    255,255,33,36,255,255,255,255,255,255,255,255,35,37,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    36,39,255,255,19,22,43,45,255,255,255,255,27,30,28,32,
    37,41,255,255,27,30,27,28,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,20,22,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,35,38,37,41,255,255,
    255,255,255,255,255,255,255,255,27,29,255,255,255,255,255,255,
    255,255,255,255,23,25,255,255,255,255,32,35,255,255,255,255,
    255,255,255,255,255,255,38,40,255,255,255,255,255,255,255,255,
    255,255,36,38,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,31,34,255,255,
    19,20,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,47,49,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,46,47,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,36,38,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,28,30,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,59,61,255,255,46,47,51,53,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,32,33,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,57,60,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,53,55,255,255,255,255,255,255,
    255,255,255,255,41,42,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,45,47,255,255,255,255,47,49,
    255,255,255,255,255,255,53,56,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    41,42,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,47,49,41,43,42,44,255,255,255,255,255,255,27,30,
    34,36,255,255,255,255,255,255,53,56,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,40,42,255,255,39,42,28,29,
    255,255,255,255,255,255,255,255,47,48,255,255,255,255,255,255,
    42,45,49,52,255,255,255,255,255,255,255,255,255,255,255,255,
    57,60,48,51,56,58,255,255,255,255,255,255,255,255,43,46,
    255,255,23,24,255,255,38,40,255,255,255,255,255,255,255,255,
    255,255,56,59,49,52,53,54,255,255,255,255,32,34,56,60,
    255,255,255,255,255,255,255,255,255,255,54,55,255,255,46,48,
    41,43,255,255,255,255,255,255,255,255,52,55,46,49,255,255,
    45,48,38,41,29,30,255,255,30,31,49,52,255,255,255,255,
    255,255,38,40,42,44,255,255,27,28,255,255,42,46,43,45,
    255,255,255,255,255,255,255,255,69,72,255,255,52,54,65,67,
    255,255,255,255,255,255,255,255,46,48,52,55,255,255,255,255,
    255,255,255,255,37,39,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,72,74,255,255,255,255,255,255,255,255,
    255,255,255,255,49,52,255,255,255,255,52,54,255,255,255,255,
    255,255,255,255,255,255,42,46,38,41,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,64,66,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,47,49,
    55,59,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,40,42,32,34,255,255,255,255,44,46,
    52,56,57,59,255,255,255,255,255,255,48,51,255,255,32,34,
    50,50,255,255,46,48,255,255,57,59,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,32,35,255,255,
    255,255,43,44,255,255,255,255,255,255,36,38,255,255,255,255,
    255,255,255,255,255,255,44,45,45,48,255,255,255,255,43,45,
    255,255,37,39,255,255,255,255,255,255,57,60,41,43,44,45,
    255,255,255,255,38,40,255,255,255,255,255,255,35,36,43,46,
    30,31,255,255,255,255,27,28,46,47,49,52,255,255,39,40,
    32,35,255,255,53,55,255,255,255,255,40,43,255,255,255,255,
    255,255,255,255,52,55,59,61,255,255,255,255,255,255,255,255,
    255,255,255,255,25,26,255,255,255,255,56,58,255,255,255,255,
    255,255,255,255,255,255,53,56,55,58,255,255,49,52,255,255,
    61,65,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    52,55,44,47,255,255,42,45,56,59,255,255,56,58,50,52,
    255,255,49,51,42,44,255,255,26,27,255,255,255,255,255,255,
    255,255,255,255,255,255,45,47,255,255,29,31,255,255,255,255,
    46,52,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,40,42,
    255,255,255,255,255,255,255,255,48,49,255,255,255,255,255,255,
    255,255,50,52,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,53,56,255,255,34,36,55,57,255,255,
    255,255,45,48,255,255,42,45,255,255,42,45,38,39,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,33,35,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    50,52,60,64,255,255,255,255,255,255,255,255,255,255,37,40,
    255,255,255,255,255,255,255,255,255,255,35,37,255,255,255,255,
    47,50,255,255,255,255,255,255,255,255,255,255,52,55,255,255,
    255,255,255,255,255,255,255,255,49,51,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,47,50,255,255,27,28,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,59,60,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,56,57,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,52,55,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,38,40,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,73,75,255,255,
    55,56,68,69,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,42,44,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,75,78,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,67,69,
    255,255,255,255,255,255,255,255,255,255,50,53,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,80,83,
    85,87,48,50,73,75,255,255,72,75,71,76,255,255,70,73,
    70,73,255,255,255,255,255,255,255,255,88,91,255,255,255,255,
    255,255,255,255,255,255,64,66,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,72,76,255,255,255,255,30,33,
    255,255,79,81,49,52,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,39,42,32,33,63,64,255,255,255,255,255,255,
    255,255,68,70,57,59,255,255,255,255,255,255,255,255,64,66,
    78,79,62,65,56,59,64,66,255,255,255,255,93,95,56,61,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,104,108,255,255,37,38,62,64,50,53,255,255,
    255,255,255,255,255,255,255,255,82,86,255,255,80,82,77,78,
    73,75,50,51,255,255,255,255,255,255,255,255,64,68,255,255,
    255,255,255,255,88,89,255,255,255,255,68,71,88,90,255,255,
    255,255,255,255,36,38,255,255,255,255,50,51,68,71,255,255,
    255,255,255,255,255,255,255,255,255,255,76,78,52,57,42,44,
    72,74,66,69,88,93,255,255,255,255,255,255,94,98,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,66,69,
    255,255,64,65,255,255,255,255,255,255,255,255,74,77,255,255,
    255,255,255,255,255,255,75,78,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,74,77,66,68,55,58,
    84,86,255,255,255,255,55,57,59,62,67,68,65,68,61,65,
    70,74,255,255,255,255,255,255,255,255,255,255,255,255,95,98,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,81,85,255,255,92,94,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,68,70,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    84,89,255,255,255,255,80,83,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,68,72,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,75,79,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,77,83,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,43,46,34,37,65,69,75,77,73,78,
    74,80,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,67,72,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,54,59,
    255,255,255,255,255,255,77,81,255,255,255,255,255,255,83,86,
    255,255,255,255,52,54,255,255,255,255,255,255,53,57,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,71,74,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,83,85,70,76,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,78,83,255,255,
    255,255,97,99,255,255,255,255,255,255,255,255,255,255,69,75,
    255,255,81,83,255,255,255,255,255,255,255,255,53,58,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,73,75,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,71,73,
    255,255,255,255,255,255,90,95,255,255,255,255,255,255,255,255,
    255,255,90,95,255,255,255,255,84,87,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,73,78,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,80,84,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,84,88,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,47,50,38,41,70,74,78,80,
    79,83,81,85,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,73,78,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    60,65,255,255,255,255,255,255,82,87,255,255,255,255,255,255,
    87,92,255,255,255,255,55,56,255,255,255,255,255,255,58,61,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,75,79,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,86,88,77,81,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,84,89,
    255,255,255,255,100,102,255,255,255,255,255,255,255,255,255,255,
    76,80,255,255,84,86,255,255,255,255,255,255,255,255,59,63,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    76,78,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    74,78,255,255,255,255,255,255,96,100,255,255,255,255,255,255,
    255,255,255,255,96,101,255,255,255,255,88,91,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,79,82,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,85,87,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    89,94,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,51,53,42,46,75,80,
    81,83,84,88,86,89,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,79,84,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,66,70,255,255,255,255,255,255,88,92,255,255,255,255,
    255,255,93,97,255,255,255,255,57,59,255,255,255,255,255,255,
    62,66,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,80,82,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,89,91,82,89,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    90,95,255,255,255,255,103,105,255,255,255,255,255,255,255,255,
    255,255,81,88,255,255,87,89,255,255,255,255,255,255,255,255,
    64,68,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,79,81,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,79,82,255,255,255,255,255,255,101,107,255,255,255,255,
    255,255,255,255,255,255,102,105,255,255,255,255,92,94,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,83,86,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,88,90,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,95,100,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,54,57,47,49,
    81,85,84,86,89,95,90,94,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,85,88,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,71,74,255,255,255,255,255,255,93,99,255,255,
    255,255,255,255,98,103,255,255,255,255,60,60,255,255,255,255,
    255,255,67,71,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,83,86,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,92,94,90,93,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,96,100,255,255,255,255,106,108,255,255,255,255,255,255,
    255,255,255,255,89,92,255,255,90,93,255,255,255,255,255,255,
    255,255,69,75,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,82,84,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,83,89,255,255,255,255,255,255,108,113,255,255,
    255,255,255,255,255,255,255,255,106,110,255,255,255,255,95,96,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    87,90,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    91,93,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,101,104,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,58,60,
    50,53,86,91,87,89,255,255,95,97,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    89,94,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,75,78,255,255,255,255,255,255,100,103,
    255,255,255,255,255,255,104,107,255,255,255,255,61,62,255,255,
    255,255,255,255,72,75,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,45,48,
    255,255,75,77,255,255,79,82,49,52,87,91,57,60,255,255,
    255,255,83,86,255,255,255,255,52,55,95,97,94,98,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,65,68,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,101,105,255,255,255,255,109,111,255,255,255,255,
    255,255,255,255,255,255,93,97,255,255,94,97,255,255,255,255,
    255,255,255,255,76,80,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,85,86,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,90,93,255,255,255,255,255,255,114,118,
    255,255,255,255,255,255,255,255,255,255,111,114,255,255,255,255,
    97,99,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,91,95,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,94,96,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,105,108,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    61,63,54,56,92,96,90,92,96,99,98,100,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,95,99,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,79,82,255,255,255,255,255,255,
    104,109,255,255,255,255,255,255,108,111,255,255,255,255,255,255,
    255,255,255,255,255,255,76,80,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,92,95,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,98,100,99,102,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,106,111,255,255,255,255,112,114,255,255,
    255,255,255,255,255,255,255,255,98,101,255,255,98,101,255,255,
    255,255,255,255,255,255,81,86,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,87,92,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,94,98,255,255,255,255,255,255,
    119,124,255,255,255,255,255,255,255,255,255,255,115,117,255,255,
    255,255,100,102,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,96,97,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,97,98,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,109,112,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,64,64,57,60,97,101,93,94,100,101,101,103,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,100,101,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,83,85,255,255,255,255,
    255,255,110,114,255,255,255,255,255,255,112,113,255,255,255,255,
    255,255,255,255,255,255,255,255,81,84,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,96,98,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,101,102,
    103,104,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,112,112,255,255,255,255,115,116,
    255,255,255,255,255,255,255,255,255,255,102,106,255,255,102,103,
    255,255,255,255,255,255,255,255,87,89,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,93,94,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,99,103,255,255,255,255,
    255,255,125,130,255,255,255,255,255,255,255,255,255,255,118,125,
    105,110,58,60,103,109,5,9,255,255,77,82,108,113,255,255,
    255,255,255,255,44,49,98,102,34,39,101,106,77,82,66,73,
    65,70,255,255,255,255,99,103,255,255,14,20,255,255,74,77,
    255,255,26,30,15,19,15,19,77,81,255,255,255,255,40,50,
    43,47,89,96,59,63,70,76,66,74,255,255,69,76,92,99,
    69,73,65,70,65,71,61,65,102,108,95,102,102,109,104,108,
    63,69,76,84,65,71,54,60,55,58,255,255,82,86,67,72,
    86,93,73,80,255,255,102,105,103,108,90,95,255,255,72,78,
    255,255,255,255,255,255,85,94,255,255,107,113,68,71,70,74,
    255,255,255,255,117,122,255,255,43,46,77,84,86,89,108,116,
    255,255,255,255,115,122,63,68,87,96,100,104,114,121,255,255,
    255,255,63,67,108,113,255,255,40,45,85,90,77,81,81,87,
    76,79,255,255,98,102,86,89,255,255,255,255,255,255,255,255,
    110,117,99,105,49,52,105,111,78,81,59,65,88,96,57,62,
    99,105,68,75,46,52,63,70,87,94,87,94,255,255,56,60,
    103,108,105,109,106,111,255,255,39,45,70,74,118,125,98,103,
    255,255,255,255,91,97,84,90,255,255,103,111,67,75,70,75,
    107,111,255,255,255,255,46,50,255,255,73,79,255,255,255,255,
    255,255,65,71,66,71,255,255,255,255,9,13,106,111,76,80,
    52,56,5,9,41,47,255,255,255,255,113,120,255,255,59,65,
    117,121,255,255,5,9,58,63,73,77,255,255,107,111,66,72,
    255,255,14,18,255,255,255,255,3,5,90,96,21,26,255,255,
    91,99,61,66,25,29,255,255,255,255,45,50,95,102,61,67,
    53,60,21,24,94,98,123,130,255,255,255,255,20,22,22,26,
    19,21,58,63,255,255,23,27,26,30,15,18,104,109,255,255,
    255,255,23,27,131,136,104,109,102,109,255,255,255,255,255,255,
    159,162,147,150,65,68,143,145,255,255,132,134,116,120,149,151,
    98,101,98,101,73,76,255,255,128,129,56,59,146,148,93,95,
    107,110,76,79,54,57,255,255,138,141,255,255,255,255,164,166,
    255,255,255,255,255,255,255,255,255,255,113,116,144,146,98,99,
    68,69,60,61,130,132,95,97,105,107,111,114,58,59,115,118,
    139,143,110,115,90,92,81,84,76,78,141,144,145,147,153,156,
    130,131,107,108,120,123,100,101,90,93,87,89,85,86,120,122,
    255,255,131,134,89,92,96,98,131,134,134,137,130,133,147,148,
    84,87,255,255,183,186,255,255,132,135,148,152,147,150,255,255,
    255,255,255,255,255,255,152,154,255,255,58,59,114,117,121,123,
    148,152,255,255,255,255,155,158,255,255,127,131,139,142,150,153,
    122,125,114,117,80,82,147,150,255,255,255,255,116,117,109,110,
    100,104,89,90,146,148,126,129,111,112,85,88,107,110,152,155,
    182,186,157,160,137,140,71,73,147,150,107,110,86,88,123,125,
    85,87,133,136,106,108,79,80,90,93,118,120,255,255,117,119,
    79,80,132,134,139,143,146,150,255,255,255,255,255,255,171,174,
    112,114,61,64,88,90,107,109,105,108,168,173,149,151,255,255,
    106,109,137,140,107,109,255,255,255,255,165,167,98,100,122,125,
    255,255,157,159,98,100,105,108,125,127,255,255,255,255,121,124,
    93,95,84,86,255,255,255,255,136,138,255,255,152,155,109,111,
    72,75,161,163,255,255,255,255,255,255,84,85,103,107,141,145,
    82,83,135,137,255,255,255,255,255,255,255,255,125,127,255,255,
    149,152,109,113,72,74,255,255,49,52,255,255,59,62,135,137,
    255,255,255,255,255,255,133,135,163,168,152,155,255,255,255,255,
    44,47,33,36,255,255,255,255,34,37,255,255,255,255,142,145,
    255,255,53,56,34,37,168,172,141,144,143,148,255,255,255,255,
    255,255,163,165,151,154,69,72,146,149,255,255,135,138,121,124,
    152,156,102,105,102,105,77,80,255,255,130,131,60,63,149,150,
    96,98,111,114,80,83,58,61,255,255,142,144,255,255,255,255,
    167,171,255,255,255,255,255,255,255,255,255,255,117,120,147,149,
    100,102,70,71,62,64,133,136,98,101,108,110,115,118,60,62,
    119,121,144,148,116,120,93,95,85,88,79,81,145,148,148,149,
    157,160,132,135,109,110,124,127,102,104,94,98,90,93,87,88,
    123,125,255,255,135,137,93,97,99,101,135,138,138,141,134,137,
    149,152,88,91,255,255,187,190,255,255,136,139,153,156,151,154,
    255,255,255,255,255,255,255,255,155,158,255,255,60,61,118,120,
    124,127,153,154,255,255,255,255,159,162,255,255,132,135,143,146,
    154,156,126,129,118,120,83,85,151,155,255,255,255,255,118,120,
    111,113,105,108,91,92,149,156,130,133,113,116,89,93,111,114,
    156,159,187,191,161,164,141,144,74,76,151,154,111,113,89,91,
    126,127,88,90,137,139,109,112,81,81,94,96,121,124,114,116,
    120,124,81,83,135,137,144,146,151,155,255,255,255,255,255,255,
    175,178,115,117,65,67,255,255,110,112,109,113,174,179,152,156,
    255,255,110,113,141,144,110,113,255,255,255,255,168,172,101,103,
    126,130,255,255,160,162,101,103,109,111,128,130,255,255,255,255,
    125,127,96,98,87,88,255,255,255,255,139,141,255,255,156,159,
    112,113,76,78,164,166,255,255,255,255,255,255,86,90,108,111,
    146,148,84,87,138,140,255,255,255,255,255,255,255,255,128,130,
    255,255,153,156,114,118,75,77,255,255,53,56,255,255,63,66,
    138,140,255,255,255,255,255,255,136,138,169,172,156,159,255,255,
    255,255,48,51,37,40,255,255,255,255,38,41,255,255,255,255,
    146,149,255,255,57,60,38,41,173,176,145,150,149,153,255,255,
    255,255,255,255,166,169,155,158,73,74,150,152,255,255,139,142,
    125,129,157,160,106,108,106,108,81,83,255,255,132,133,64,66,
    151,154,99,101,115,118,84,87,62,64,255,255,145,149,255,255,
    255,255,172,175,255,255,255,255,255,255,255,255,255,255,121,125,
    150,153,103,104,72,75,65,67,137,139,102,104,111,113,119,121,
    63,64,122,124,149,153,121,125,96,98,89,91,82,83,149,151,
    150,151,161,163,136,138,111,113,128,130,105,106,99,102,94,96,
    89,90,126,128,255,255,138,139,98,100,102,104,139,143,142,146,
    138,142,153,157,92,95,255,255,191,193,255,255,140,143,157,159,
    155,157,255,255,255,255,255,255,255,255,159,161,255,255,62,63,
    121,123,128,130,155,157,255,255,255,255,163,165,255,255,136,138,
    147,149,157,159,130,134,121,122,86,87,156,159,255,255,255,255,
    121,123,114,116,109,112,93,94,157,162,134,137,117,119,94,97,
    115,117,160,164,192,197,165,168,145,148,77,78,155,157,114,117,
    92,94,128,129,91,93,140,142,113,115,82,84,97,99,125,127,
    117,119,125,127,84,86,138,140,147,149,156,160,255,255,255,255,
    255,255,179,181,118,120,68,69,91,95,113,115,114,117,180,184,
    157,160,255,255,114,118,145,149,114,116,255,255,255,255,173,177,
    104,106,131,135,255,255,163,165,104,106,112,114,131,133,255,255,
    255,255,128,130,99,100,89,91,255,255,255,255,142,144,255,255,
    160,162,114,117,79,83,167,169,255,255,255,255,255,255,91,94,
    112,115,149,151,88,91,141,143,255,255,255,255,255,255,255,255,
    131,134,255,255,157,160,119,122,78,80,255,255,57,59,255,255,
    67,69,141,143,255,255,255,255,255,255,139,143,173,176,160,164,
    255,255,255,255,52,54,41,43,255,255,255,255,42,45,255,255,
    255,255,150,152,255,255,61,63,42,44,177,180,151,155,154,158,
    255,255,255,255,255,255,170,172,159,161,75,77,153,154,255,255,
    143,145,130,132,161,164,109,111,109,111,84,88,255,255,134,136,
    67,69,155,158,102,105,119,122,88,91,65,67,255,255,150,154,
    255,255,255,255,176,179,255,255,255,255,255,255,255,255,255,255,
    126,129,154,155,105,108,76,81,68,69,140,142,105,107,114,116,
    122,126,65,67,125,127,154,159,126,128,99,100,92,94,84,86,
    152,154,152,153,164,166,139,141,114,116,131,133,107,109,103,106,
    97,98,91,92,129,132,255,255,140,141,101,103,105,107,144,146,
    147,149,143,148,158,160,96,99,255,255,194,198,255,255,144,147,
    160,162,158,160,255,255,255,255,255,255,255,255,162,164,255,255,
    64,65,124,127,131,133,158,163,255,255,255,255,166,169,255,255,
    139,142,150,153,160,163,135,136,123,126,88,90,160,162,255,255,
    255,255,124,126,117,119,113,115,95,97,163,170,138,141,120,123,
    98,100,118,119,165,168,198,202,169,171,149,150,255,255,158,160,
    118,119,95,97,130,131,94,96,143,148,116,118,85,87,100,102,
    128,130,120,122,128,130,87,89,141,143,150,153,161,165,255,255,
    255,255,255,255,182,184,121,123,70,71,96,97,116,119,118,122,
    185,189,161,163,255,255,119,122,150,152,117,119,255,255,255,255,
    178,179,107,109,136,141,255,255,166,168,107,109,115,116,134,136,
    255,255,255,255,131,133,101,103,92,93,255,255,255,255,145,148,
    255,255,163,165,118,121,84,86,170,172,255,255,255,255,255,255,
    95,98,116,118,152,155,92,97,144,146,255,255,255,255,255,255,
    255,255,135,137,255,255,161,163,123,126,81,83,255,255,60,62,
    255,255,70,72,144,146,255,255,255,255,255,255,144,147,177,179,
    165,169,255,255,255,255,55,57,44,46,255,255,255,255,46,47,
    255,255,255,255,153,158,255,255,64,65,45,47,181,185,156,158,
    159,161,255,255,255,255,255,255,173,176,162,164,78,80,155,156,
    255,255,146,148,133,135,165,167,112,113,112,113,89,91,255,255,
    137,138,70,72,159,160,106,108,123,125,92,94,68,70,255,255,
    155,158,255,255,255,255,180,182,255,255,255,255,255,255,255,255,
    255,255,130,133,156,158,109,111,82,84,70,72,143,145,108,109,
    117,120,127,129,68,69,128,130,160,163,129,134,101,102,95,97,
    87,88,155,157,154,156,167,170,142,145,117,119,134,136,110,111,
    107,110,99,100,93,94,133,134,255,255,142,144,104,105,108,110,
    147,149,150,152,149,152,161,163,100,102,255,255,199,201,255,255,
    148,150,163,166,161,163,255,255,255,255,255,255,255,255,165,167,
    255,255,66,68,128,130,134,136,164,166,255,255,255,255,170,172,
    255,255,143,145,154,156,164,164,137,138,127,129,91,92,163,165,
    255,255,255,255,127,128,120,121,116,119,98,99,171,175,142,143,
    124,126,101,103,120,122,169,171,203,205,172,174,151,154,79,81,
    161,163,120,122,98,100,132,134,97,98,149,151,119,121,88,90,
    103,105,131,133,123,125,131,133,90,92,144,146,154,157,166,169,
    255,255,255,255,255,255,185,187,124,126,72,74,98,99,120,120,
    123,126,190,194,164,166,255,255,123,123,153,156,120,122,255,255,
    255,255,180,182,110,112,142,144,255,255,169,171,110,111,117,119,
    137,139,255,255,255,255,134,136,104,106,94,97,255,255,255,255,
    149,150,255,255,166,168,122,125,87,89,173,175,255,255,255,255,
    255,255,99,102,255,255,156,159,98,101,147,149,255,255,255,255,
    255,255,255,255,138,140,255,255,164,165,127,130,84,86,255,255,
    63,65,255,255,73,75,147,149,255,255,255,255,255,255,148,151,
    180,182,170,173,255,255,255,255,58,60,47,49,255,255,255,255,
    48,49,255,255,255,255,159,161,255,255,66,68,48,50,186,189,
    159,161,162,164,255,255,255,255,255,255,177,179,165,167,81,83,
    157,159,255,255,149,151,136,139,168,170,114,116,114,116,92,94,
    255,255,139,140,73,75,161,163,109,111,126,128,95,98,71,73,
    255,255,159,162,255,255,255,255,183,186,255,255,255,255,255,255,
    255,255,255,255,134,137,159,161,112,114,85,88,73,75,146,148,
    110,111,121,123,130,134,70,71,131,133,164,167,135,140,103,104,
    98,101,89,90,158,160,157,159,171,173,146,149,120,122,137,139,
    112,114,111,114,101,103,95,96,135,136,255,255,145,147,106,107,
    111,113,150,152,153,155,153,156,164,167,103,106,255,255,202,205,
    255,255,151,153,167,169,164,165,255,255,255,255,255,255,255,255,
    168,170,255,255,69,71,131,133,137,139,167,169,255,255,255,255,
    173,175,255,255,146,148,157,159,165,166,139,141,130,132,93,93,
    166,168,255,255,255,255,129,130,122,123,120,123,100,101,176,180,
    144,145,127,129,104,106,123,125,172,174,206,208,175,177,155,158,
    82,84,164,166,123,125,101,103,135,136,99,101,152,156,122,124,
    91,92,106,108,134,136,126,128,134,136,93,94,147,149,158,161,
    170,173,255,255,255,255,255,255,188,190,127,129,75,77,100,101,
    121,123,127,129,195,201,167,170,255,255,124,124,157,160,123,123,
    255,255,255,255,183,185,113,115,145,148,255,255,172,174,112,114,
    120,122,140,142,255,255,255,255,137,138,107,108,98,99,255,255,
    255,255,151,152,255,255,169,171,126,129,90,92,176,178,255,255,
    255,255,255,255,103,106,255,255,160,163,102,105,150,152,255,255,
    255,255,255,255,255,255,141,143,255,255,166,168,131,133,87,88,
    255,255,66,68,255,255,76,78,150,152,255,255,255,255,255,255,
    152,155,183,185,174,176,255,255,255,255,61,63,50,52,255,255,
    255,255,50,52,255,255,255,255,162,164,255,255,69,71,51,53,
    190,193,162,165,165,167,255,255,255,255,255,255,180,181,168,170,
    84,86,160,162,255,255,152,154,140,142,171,173,117,118,117,118,
    95,98,255,255,141,142,76,78,164,165,112,114,129,131,99,102,
    74,76,255,255,163,165,255,255,255,255,187,189,255,255,255,255,
    255,255,255,255,255,255,138,140,162,164,115,117,89,90,76,77,
    149,150,112,114,124,126,135,137,72,73,134,136,168,171,141,143,
    105,106,102,104,91,93,161,162,160,161,174,176,150,152,123,125,
    140,142,115,116,115,117,104,106,97,99,137,139,255,255,148,150,
    108,110,114,116,153,155,156,158,157,160,168,170,107,110,255,255,
    206,209,255,255,154,157,170,172,166,168,255,255,255,255,255,255,
    255,255,171,173,255,255,72,72,134,136,140,142,170,171,255,255,
    255,255,176,178,255,255,149,151,160,162,167,169,142,144,133,135,
    94,95,169,172,255,255,255,255,131,132,124,127,124,126,102,103,
    181,183,146,148,130,132,107,109,126,128,175,177,209,211,178,181,
    159,162,85,87,167,169,126,127,104,106,137,138,102,103,157,160,
    125,127,93,93,109,110,137,139,129,132,137,139,95,96,150,152,
    162,164,174,176,255,255,255,255,255,255,191,193,130,132,78,79,
    102,103,124,126,130,134,202,207,171,174,255,255,125,127,161,163,
    124,125,255,255,255,255,186,188,116,117,149,152,255,255,175,177,
    115,115,123,125,143,145,255,255,255,255,139,141,109,111,100,101,
    255,255,255,255,153,154,255,255,172,174,130,131,93,96,179,181,
    255,255,255,255,255,255,107,109,119,123,164,166,106,109,153,155,
    255,255,255,255,255,255,255,255,144,146,255,255,169,171,134,136,
    89,90,255,255,69,71,255,255,79,81,153,155,255,255,255,255,
    255,255,156,159,186,188,177,180,255,255,255,255,64,66,53,55,
    255,255,255,255,53,54,255,255,255,255,165,168,255,255,72,74,
    54,56,194,197,166,171,168,170,255,255,255,255,255,255,182,185,
    171,173,87,89,163,165,255,255,155,157,143,145,174,176,119,121,
    119,121,99,101,255,255,143,144,79,81,166,169,115,117,132,135,
    103,106,77,79,255,255,166,169,255,255,255,255,190,193,255,255,
    255,255,255,255,255,255,255,255,141,143,165,166,118,120,91,95,
    78,79,151,153,115,117,127,128,138,140,74,75,137,139,172,177,
    144,147,107,109,105,107,94,96,163,164,162,164,177,178,153,155,
    126,128,143,145,117,119,118,120,107,109,100,100,140,141,255,255,
    151,152,111,113,117,119,156,158,159,161,161,164,171,172,111,114,
    255,255,210,213,255,255,158,161,173,175,169,171,255,255,255,255,
    255,255,255,255,174,176,255,255,73,73,137,139,143,145,172,174,
    255,255,255,255,179,181,255,255,152,154,163,165,170,172,145,147,
    136,138,96,98,173,176,255,255,255,255,133,134,128,130,127,130,
    104,105,184,186,149,152,133,135,110,113,129,132,178,180,212,216,
    182,185,163,166,88,90,170,172,128,130,107,109,139,141,104,105,
    161,164,128,130,94,96,111,113,140,142,133,135,140,142,97,98,
    153,155,165,167,177,180,255,255,255,255,255,255,194,196,133,135,
    80,81,104,106,127,129,135,138,208,211,175,177,255,255,128,130,
    164,166,126,127,255,255,255,255,189,191,118,119,153,156,255,255,
    178,180,116,117,126,128,146,148,255,255,255,255,142,144,112,114,
    102,104,255,255,255,255,155,156,255,255,175,177,132,134,97,99,
    182,184,255,255,255,255,255,255,110,114,124,126,167,169,110,113,
    156,158,255,255,255,255,255,255,255,255,147,149,255,255,172,174,
    137,140,91,92,255,255,72,74,255,255,82,84,156,158,255,255,
    255,255,255,255,160,163,189,192,181,184,255,255,255,255,67,69,
    56,58,255,255,255,255,55,57,255,255,255,255,169,172,255,255,
    75,77,57,59,198,201,172,175,171,174,255,255,255,255,255,255,
    186,187,174,178,90,93,166,167,255,255,158,163,146,149,177,180,
    122,124,122,124,102,104,255,255,145,146,82,85,170,173,118,121,
    136,140,107,110,80,83,255,255,170,174,255,255,255,255,194,197,
    255,255,255,255,255,255,255,255,255,255,144,149,167,171,121,123,
    96,98,80,83,154,156,118,120,129,131,141,145,76,78,140,143,
    178,181,148,153,110,112,108,111,97,98,165,168,165,167,179,182,
    156,158,129,131,146,150,120,122,121,126,110,114,101,103,142,144,
    255,255,153,155,114,117,120,122,159,161,162,166,165,167,173,178,
    115,118,255,255,214,217,255,255,162,164,176,179,172,175,255,255,
    255,255,255,255,255,255,177,180,255,255,74,75,140,142,146,148,
    175,178,255,255,255,255,182,185,255,255,155,158,166,171,255,255,
    148,151,139,142,99,100,177,180,255,255,255,255,135,135,131,134,
    131,136,106,108,187,192,153,156,136,139,114,115,133,136,181,185,
    217,221,186,188,167,171,91,92,173,175,131,134,110,110,142,143,
    106,107,165,169,131,132,97,99,114,116,143,144,136,137,143,147,
    99,99,156,158,168,169,181,184,255,255,255,255,255,255,197,201,
    136,138,82,83,107,109,130,131,139,143,212,215,178,181,255,255,
    131,134,167,171,128,131,255,255,255,255,192,195,120,122,157,161,
    255,255,181,183,118,121,129,131,149,151,255,255,255,255,145,147,
    115,117,105,108,255,255,255,255,157,160,255,255,178,181,135,140,
    100,103,185,187,255,255,255,255,255,255,115,117,127,131,170,171,
    114,118,159,161,255,255,255,255,255,255,255,255,150,153,255,255,
    175,178,141,145,93,95,255,255,75,78,255,255,85,88,159,161,
    255,255,255,255,255,255,164,168,193,198,185,187,255,255,255,255,
    70,73,59,61,255,255,255,255,58,58,255,255,255,255,173,176,
    255,255,78,78,60,63,202,205,176,178,175,178,255,255,255,255,
    255,255,188,190,179,181,94,97,168,169,255,255,164,168,150,153,
    181,182,125,126,125,126,105,107,255,255,147,149,86,88,174,176,
    122,124,141,144,111,114,84,87,255,255,175,178,255,255,255,255,
    198,201,255,255,255,255,255,255,255,255,255,255,150,152,172,173,
    124,126,99,101,84,85,157,158,121,122,132,134,146,150,79,80,
    144,147,182,186,154,156,113,114,112,115,99,100,169,171,168,169,
    183,184,159,161,132,134,151,154,123,125,127,129,115,117,104,105,
    145,146,255,255,156,156,118,121,123,126,162,164,167,170,168,171,
    179,182,119,122,255,255,218,220,255,255,165,167,180,183,176,179,
    255,255,255,255,255,255,255,255,181,184,255,255,76,76,143,145,
    149,152,179,179,255,255,255,255,186,188,255,255,159,162,172,176,
    173,176,152,153,143,145,101,101,181,184,255,255,255,255,136,138,
    135,137,137,140,109,110,193,194,157,159,140,142,116,119,137,139,
    186,188,222,225,189,191,172,174,93,94,176,178,135,137,111,113,
    144,147,108,108,170,173,133,134,100,102,117,119,145,147,138,140,
    148,150,100,101,159,161,170,173,185,188,255,255,255,255,255,255,
    202,205,139,141,84,85,110,112,132,133,144,146,216,220,182,185,
    255,255,135,138,172,175,132,134,255,255,255,255,196,199,123,125,
    162,164,255,255,184,185,122,123,132,134,152,154,255,255,255,255,
    148,151,118,120,109,111,255,255,255,255,161,163,255,255,182,185,
    141,142,104,105,188,190,255,255,255,255,255,255,118,120,255,255,
    172,175,119,121,162,164,255,255,255,255,255,255,255,255,154,155,
    255,255,179,182,146,149,96,97,255,255,79,80,255,255,89,92,
    162,164,255,255,255,255,255,255,169,171,199,203,188,191,255,255,
    255,255,74,76,62,64,255,255,255,255,59,61,255,255,255,255,
    177,181,255,255,79,82,64,67,206,209,179,181,179,183,255,255,
    255,255,255,255,191,194,182,184,98,101,170,172,255,255,169,172,
    154,158,183,184,127,129,127,129,108,110,255,255,150,151,89,90,
    177,180,125,127,145,148,115,117,88,90,255,255,179,182,255,255,
    255,255,202,205,255,255,255,255,255,255,255,255,255,255,153,156,
    174,175,127,129,102,103,86,88,159,161,123,124,135,137,151,154,
    81,82,148,151,187,190,157,158,115,117,116,119,101,102,172,173,
    170,171,185,188,162,164,135,138,155,157,126,129,130,132,118,120,
    106,106,147,149,255,255,157,158,122,125,127,130,165,168,171,174,
    172,175,183,186,123,126,255,255,221,223,255,255,168,171,184,186,
    180,184,255,255,255,255,255,255,255,255,185,187,255,255,77,78,
    146,147,153,156,180,182,255,255,255,255,189,192,255,255,163,166,
    177,180,177,178,154,156,146,148,102,104,185,187,255,255,255,255,
    139,141,138,141,141,144,111,113,195,197,160,162,143,145,120,122,
    140,142,189,192,226,229,192,195,175,178,95,97,179,181,138,139,
    114,115,148,150,109,110,174,176,135,137,103,105,120,122,148,150,
    255,255,151,153,102,102,162,164,174,177,189,192,255,255,255,255,
    255,255,206,210,142,143,86,88,113,115,134,135,147,150,221,224,
    186,190,255,255,139,142,176,179,135,137,255,255,255,255,200,203,
    126,128,165,168,255,255,186,187,124,125,135,137,155,157,255,255,
    255,255,152,154,121,123,112,114,255,255,255,255,164,166,255,255,
    186,188,143,144,106,107,191,193,255,255,255,255,255,255,121,124,
    255,255,176,179,122,125,165,167,255,255,255,255,255,255,255,255,
    156,158,255,255,183,186,150,153,98,99,255,255,81,84,255,255,
    93,96,165,167,255,255,255,255,255,255,172,174,255,255,192,195,
    255,255,255,255,77,80,65,67,255,255,255,255,62,63,255,255,
    255,255,182,184,255,255,83,86,68,71,210,213,182,184,184,188,
    255,255,255,255,255,255,195,201,255,255,255,255,255,255,10,14,
    255,255,159,165,255,255,255,255,255,255,255,255,255,255,152,156,
    255,255,255,255,255,255,149,157,255,255,255,255,255,255,255,255,
    255,255,25,32,255,255,255,255,255,255,255,255,255,255,255,255,
    157,162,255,255,255,255,104,111,89,94,255,255,125,128,138,143,
    255,255,255,255,255,255,255,255,159,164,118,123,120,124,103,107,
    174,179,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,92,96,255,255,255,255,255,255,169,174,
    255,255,176,181,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    79,86,148,154,157,164,255,255,5,7,255,255,193,201,255,255,
    167,171,255,255,179,182,255,255,255,255,105,107,255,255,5,9,
    255,255,142,147,255,255,255,255,255,255,198,209,163,169,255,255,
    255,255,255,255,255,255,230,237,255,255,255,255,98,101,182,187,
    140,146,116,122,151,157,111,115,177,185,138,145,106,111,255,255,
    151,158,141,147,255,255,103,109,255,255,178,183,255,255,4,8,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,108,114,143,148,255,255,255,255,255,255,255,255,
    255,255,129,135,255,255,5,9,255,255,126,132,138,146,255,255,
    4,8,14,18,255,255,255,255,115,120,10,14,255,255,255,255,
    255,255,189,195,255,255,108,114,255,255,255,255,10,14,68,74,
    255,255,255,255,180,185,126,132,255,255,20,24,255,255,255,255,
    8,14,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,168,175,255,255,255,255,43,46,255,255,255,255,
    255,255,255,255,30,33,81,83,68,71,68,75,255,255,255,255,
    255,255,21,25,185,190,58,62,255,255,255,255,255,255,255,255,
    255,255,40,44,255,255,255,255,206,211,189,195,255,255,184,185,
    255,255,255,255,174,179,191,197,255,255,255,255,255,255,255,255,
    163,166,255,255,188,190,255,255,166,172,255,255,255,255,255,255,
    189,194,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,170,174,182,186,137,139,122,128,100,101,168,172,136,139,
    150,152,162,165,88,92,160,164,199,205,173,176,129,132,255,255,
    255,255,187,190,255,255,197,203,172,176,144,148,166,172,135,138,
    140,145,127,130,114,117,156,160,255,255,165,169,255,255,255,255,
    182,186,182,188,189,193,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,117,121,103,107,255,255,255,255,194,197,
    255,255,91,91,159,163,172,175,194,200,255,255,255,255,209,215,
    255,255,180,185,188,193,190,192,163,168,255,255,112,115,196,200,
    255,255,255,255,154,158,147,150,255,255,255,255,218,222,176,179,
    152,155,255,255,255,255,202,206,246,248,203,208,255,255,105,108,
    192,195,151,153,127,131,162,163,118,121,193,196,150,151,117,120,
    127,130,164,166,155,159,162,166,255,255,171,174,191,193,203,206,
    255,255,255,255,103,107,220,227,255,255,255,255,255,255,255,255,
    255,255,255,255,198,202,124,129,156,162,186,189,255,255,255,255,
    255,255,210,213,255,255,255,255,255,255,194,197,255,255,255,255,
    164,168,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    170,173,255,255,203,208,152,158,255,255,202,207,255,255,255,255,
    255,255,255,255,142,146,193,195,255,255,170,173,255,255,255,255,
    255,255,255,255,255,255,255,255,195,201,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,182,187,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,198,203,255,255,255,255,255,255,220,227,
    192,195,197,200,255,255,255,255,255,255,212,217,196,200,255,255,
    186,189,255,255,180,183,180,182,198,203,255,255,255,255,255,255,
    255,255,167,169,255,255,191,195,255,255,173,180,255,255,255,255,
    255,255,195,200,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,175,180,187,189,255,255,129,131,102,105,173,177,
    140,143,153,156,166,169,93,97,165,169,206,210,177,181,133,135,
    255,255,255,255,191,195,255,255,204,205,177,181,149,153,173,177,
    139,141,146,151,131,134,118,121,161,163,255,255,170,172,255,255,
    255,255,187,192,189,193,194,199,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,122,126,255,255,255,255,255,255,
    198,202,255,255,92,94,164,167,176,178,201,206,255,255,255,255,
    216,220,255,255,186,191,194,198,193,196,169,173,255,255,116,118,
    201,206,255,255,255,255,159,162,151,154,255,255,255,255,223,228,
    180,182,156,159,255,255,255,255,207,213,249,252,209,214,255,255,
    109,112,196,200,154,157,132,136,164,167,122,125,197,200,152,155,
    121,125,131,133,167,169,160,163,167,171,113,116,175,178,194,198,
    207,211,255,255,255,255,255,255,228,233,255,255,255,255,255,255,
    255,255,255,255,255,255,203,207,130,134,163,166,190,193,255,255,
    255,255,255,255,214,216,255,255,255,255,255,255,198,200,255,255,
    255,255,169,172,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,174,177,255,255,209,213,159,161,255,255,208,210,255,255,
    255,255,255,255,255,255,147,152,196,200,255,255,174,176,255,255,
    255,255,255,255,255,255,255,255,255,255,202,205,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    188,193,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,204,208,255,255,255,255,255,255,
    228,232,196,200,201,204,255,255,255,255,255,255,218,221,255,255,
    255,255,190,190,255,255,214,216,188,190,209,210,255,255,255,255,
    255,255,255,255,170,172,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,201,204,255,255,255,255,255,255,123,125,255,255,
    255,255,255,255,255,255,186,189,194,196,140,142,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,132,134,115,118,255,255,255,255,255,255,182,184,154,156,
    178,182,142,146,152,157,255,255,255,255,164,166,110,113,255,255,
    255,255,163,165,196,199,194,196,204,208,198,201,255,255,255,255,
    255,255,255,255,189,193,195,197,193,196,127,130,108,110,255,255,
    255,255,203,207,255,255,95,97,168,171,179,181,207,209,255,255,
    255,255,221,224,255,255,196,197,205,208,197,199,255,255,255,255,
    119,120,207,210,255,255,255,255,163,166,157,159,255,255,255,255,
    255,255,183,185,164,165,255,255,185,187,255,255,255,255,220,224,
    192,194,113,115,212,214,158,160,255,255,168,169,126,128,255,255,
    255,255,255,255,134,134,170,171,164,165,208,210,117,120,179,182,
    199,201,218,222,255,255,255,255,108,110,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,167,170,197,199,
    255,255,255,255,255,255,217,218,148,150,255,255,255,255,201,203,
    255,255,172,174,204,206,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,214,216,255,255,255,255,211,215,
    255,255,255,255,255,255,255,255,184,186,205,207,148,151,177,178,
    255,255,255,255,255,255,255,255,164,166,255,255,206,209,255,255,
    255,255,255,255,255,255,255,255,255,255,184,186,255,255,255,255,
    255,255,194,197,214,217,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,209,210,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,222,222,
    206,207,255,255,191,192,255,255,217,218,191,193,211,212,255,255,
    255,255,255,255,255,255,173,174,255,255,201,202,255,255,255,255,
    255,255,255,255,255,255,205,206,255,255,255,255,219,220,126,127,
    255,255,255,255,255,255,255,255,190,191,197,198,143,144,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,167,167,114,115,
    173,175,255,255,166,167,200,201,197,198,209,211,202,203,255,255,
    255,255,230,232,255,255,194,196,198,199,197,200,131,132,111,111,
    255,255,255,255,208,209,255,255,98,98,172,173,182,182,210,211,
    255,255,255,255,225,226,255,255,198,199,209,210,200,202,176,177,
    176,177,255,255,211,213,255,255,255,255,167,168,160,161,255,255,
    255,255,229,231,186,186,166,166,255,255,188,190,246,248,253,254,
    225,227,195,197,116,117,215,217,161,162,137,138,170,170,129,130,
    201,202,156,157,255,255,135,136,172,173,166,168,211,214,121,121,
    183,184,202,203,223,226,255,255,255,255,111,111,234,235,255,255,
    255,255,255,255,255,255,255,255,231,233,255,255,255,255,171,173,
    200,202,255,255,255,255,255,255,219,220,151,152,199,199,255,255,
    204,205,150,151,175,176,207,208,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,178,178,255,255,217,218,255,255,255,255,
    216,217,255,255,255,255,255,255,255,255,187,188,208,209,152,154,
    179,181,255,255,255,255,255,255,255,255,167,168,255,255,210,211,
    255,255,255,255,255,255,255,255,255,255,255,255,187,188,255,255,
    255,255,255,255,198,199,218,219,201,202,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,211,214,255,255,
    255,255,255,255,233,235,255,255,255,255,255,255,255,255,255,255,
    223,225,255,255,255,255,193,195,255,255,219,224,194,200,213,215,
    255,255,255,255,255,255,255,255,175,180,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,207,212,255,255,255,255,255,255,
    128,131,255,255,255,255,255,255,255,255,192,197,199,201,145,149,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,135,138,119,121,255,255,255,255,255,255,
    185,189,157,160,183,187,147,150,158,161,255,255,255,255,168,172,
    116,118,255,255,255,255,168,171,202,205,199,201,212,216,204,207,
    255,255,255,255,255,255,255,255,197,202,200,204,201,204,133,136,
    112,115,255,255,255,255,210,215,255,255,99,101,174,176,183,185,
    212,215,255,255,255,255,227,230,255,255,200,205,211,214,203,206,
    255,255,255,255,121,122,214,220,255,255,255,255,169,172,162,164,
    255,255,255,255,255,255,187,190,167,169,255,255,191,193,255,255,
    255,255,228,232,198,203,118,120,218,223,163,166,255,255,171,173,
    131,134,255,255,255,255,255,255,137,140,174,177,169,173,215,218,
    122,125,185,187,204,207,227,231,255,255,255,255,112,115,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    174,179,203,206,255,255,255,255,255,255,221,223,153,157,255,255,
    255,255,206,209,255,255,177,180,209,214,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,219,222,255,255,
    255,255,218,222,255,255,255,255,255,255,255,255,189,193,210,213,
    155,159,182,187,255,255,255,255,255,255,255,255,169,171,255,255,
    212,215,255,255,255,255,255,255,255,255,255,255,255,255,189,192,
    255,255,255,255,255,255,200,204,220,223,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,215,218,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,226,227,255,255,255,255,196,198,255,255,225,227,201,203,
    216,218,255,255,255,255,255,255,255,255,181,183,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,213,215,255,255,255,255,
    255,255,132,134,255,255,255,255,255,255,255,255,198,201,202,204,
    150,151,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,139,141,122,125,255,255,255,255,
    255,255,190,192,161,163,188,191,151,154,162,166,255,255,255,255,
    173,175,119,121,255,255,255,255,172,174,206,208,202,204,217,220,
    208,210,255,255,255,255,255,255,255,255,203,207,205,208,205,208,
    137,140,116,118,255,255,255,255,216,220,255,255,102,102,177,179,
    186,188,216,218,255,255,255,255,231,233,255,255,206,208,215,218,
    207,210,255,255,255,255,123,124,221,224,255,255,255,255,173,175,
    165,166,255,255,255,255,255,255,191,192,170,172,255,255,194,197,
    255,255,255,255,233,236,204,207,121,122,224,225,167,169,255,255,
    174,176,135,136,255,255,255,255,255,255,141,142,178,180,174,176,
    219,221,126,127,188,192,208,210,232,235,255,255,255,255,116,118,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,180,184,207,210,255,255,255,255,255,255,224,225,158,158,
    255,255,255,255,210,212,255,255,181,183,215,218,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,223,225,
    255,255,255,255,223,226,255,255,255,255,255,255,255,255,194,196,
    214,216,160,162,188,190,255,255,255,255,255,255,255,255,172,174,
    255,255,216,218,255,255,255,255,255,255,255,255,255,255,255,255,
    193,195,255,255,255,255,255,255,205,206,224,226,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    219,222,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,228,231,255,255,255,255,199,201,255,255,228,230,
    204,206,219,221,255,255,255,255,255,255,255,255,184,188,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,216,220,255,255,
    255,255,255,255,135,138,255,255,255,255,255,255,255,255,202,205,
    205,208,152,154,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,142,145,126,127,255,255,
    255,255,255,255,193,195,164,167,192,195,155,158,167,168,255,255,
    255,255,176,179,122,125,255,255,255,255,175,177,209,212,205,208,
    221,225,211,215,255,255,255,255,255,255,255,255,208,211,209,212,
    209,212,141,144,119,123,255,255,255,255,221,226,255,255,103,106,
    180,182,189,191,219,221,255,255,255,255,234,237,255,255,209,212,
    219,222,211,213,255,255,255,255,125,128,225,227,255,255,255,255,
    176,178,167,170,255,255,255,255,255,255,193,195,173,175,255,255,
    198,201,255,255,255,255,237,241,208,211,123,124,226,228,170,172,
    255,255,177,178,137,139,255,255,255,255,255,255,143,146,181,182,
    177,179,222,225,128,130,193,196,255,255,236,239,255,255,255,255,
    119,123,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,185,188,211,214,255,255,255,255,255,255,226,228,
    159,160,255,255,255,255,213,214,255,255,184,186,219,222,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    226,229,255,255,255,255,227,230,255,255,255,255,255,255,255,255,
    197,201,255,255,163,165,191,194,255,255,255,255,255,255,255,255,
    175,178,255,255,219,221,255,255,255,255,255,255,255,255,255,255,
    255,255,196,199,255,255,255,255,255,255,207,209,227,230,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,223,227,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,232,235,255,255,255,255,202,204,255,255,
    231,232,207,208,222,223,255,255,255,255,255,255,255,255,189,192,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,221,223,
    255,255,255,255,255,255,139,144,255,255,255,255,255,255,255,255,
    206,208,209,210,155,157,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,146,147,128,128,
    255,255,255,255,255,255,196,197,168,170,196,197,159,162,169,171,
    255,255,255,255,180,181,126,129,255,255,255,255,178,180,213,216,
    209,210,226,228,216,216,255,255,255,255,255,255,255,255,212,213,
    213,214,213,215,145,146,124,126,255,255,255,255,227,230,255,255,
    255,255,183,185,192,193,222,223,255,255,255,255,238,240,255,255,
    213,214,223,225,214,215,255,255,255,255,129,130,228,231,255,255,
    255,255,179,180,171,174,255,255,255,255,255,255,196,198,176,177,
    255,255,202,202,255,255,255,255,242,243,212,214,125,127,229,230,
    173,174,255,255,179,179,140,141,255,255,255,255,255,255,147,148,
    183,184,180,182,226,227,131,131,197,197,211,214,240,242,255,255,
    255,255,124,126,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,189,191,215,216,255,255,255,255,255,255,
    229,231,161,162,255,255,255,255,215,217,255,255,187,188,223,224,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,230,231,255,255,255,255,231,232,255,255,255,255,255,255,
    255,255,202,204,217,220,166,167,195,197,255,255,255,255,255,255,
    255,255,179,181,255,255,222,224,255,255,255,255,255,255,255,255,
    255,255,255,255,200,201,255,255,255,255,255,255,210,211,231,232,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,228,231,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,32,35,19,21,255,255,
    255,255,255,255,255,255,44,47,255,255,255,255,255,255,255,255,
    255,255,255,255,32,35,255,255,255,255,23,25,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,36,38,255,255,255,255,255,255,33,35,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,26,29,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,29,32,28,31,255,255,
    255,255,41,44,255,255,32,35,27,30,255,255,255,255,255,255,
    255,255,39,42,49,51,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,24,26,255,255,46,48,255,255,255,255,255,255,
    255,255,255,255,42,44,255,255,26,28,255,255,255,255,48,50,
    255,255,255,255,255,255,22,24,255,255,255,255,255,255,255,255,
    36,37,255,255,255,255,255,255,255,255,44,47,37,40,21,23,
    255,255,255,255,255,255,19,20,255,255,255,255,255,255,255,255,
    255,255,255,255,34,36,255,255,255,255,32,34,255,255,35,38,
    255,255,255,255,255,255,35,36,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,42,45,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,24,27,23,26,255,255,255,255,255,255,
    255,255,33,35,255,255,255,255,31,33,29,31,255,255,255,255,
    255,255,255,255,255,255,255,255,32,35,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,39,42,
    42,45,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,26,28,255,255,255,255,36,39,
    255,255,255,255,255,255,255,255,255,255,255,255,36,37,255,255,
    255,255,255,255,35,37,255,255,255,255,22,24,22,24,19,20,
    255,255,255,255,255,255,36,38,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,36,39,
    255,255,26,29,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,30,33,255,255,255,255,255,255,255,255,31,33,
    25,25,255,255,255,255,255,255,255,255,255,255,33,35,255,255,
    23,25,255,255,255,255,255,255,36,39,255,255,255,255,49,52,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,27,28,255,255,49,51,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,29,32,38,40,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,34,37,
    255,255,255,255,255,255,32,34,42,46,49,51,255,255,255,255,
    255,255,255,255,255,255,255,255,21,22,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,35,37,255,255,
    255,255,255,255,255,255,255,255,37,38,255,255,255,255,255,255,
    255,255,255,255,41,44,40,42,255,255,255,255,255,255,31,34,
    255,255,255,255,47,49,255,255,37,39,255,255,44,46,255,255,
    255,255,38,40,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,42,43,255,255,255,255,28,29,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,32,34,255,255,
    255,255,255,255,255,255,255,255,255,255,36,39,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,33,35,255,255,255,255,255,255,255,255,30,32,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,38,40,
    22,23,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,39,42,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,33,36,255,255,255,255,255,255,255,255,
    255,255,19,23,17,19,255,255,27,29,31,34,255,255,28,29,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,36,37,
    255,255,255,255,255,255,255,255,46,48,40,43,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,33,35,255,255,
    255,255,255,255,255,255,255,255,255,255,25,27,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,41,44,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,39,43,255,255,255,255,
    255,255,255,255,255,255,255,255,43,46,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,30,31,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,40,43,255,255,
    23,25,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,45,47,42,46,255,255,255,255,255,255,255,255,
    47,50,35,36,255,255,255,255,255,255,255,255,60,63,255,255,
    255,255,255,255,255,255,255,255,255,255,48,49,255,255,255,255,
    36,38,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,46,48,255,255,255,255,
    255,255,46,48,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,41,43,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    40,42,41,43,255,255,255,255,56,59,255,255,48,50,44,47,
    255,255,255,255,255,255,255,255,56,59,62,64,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,59,62,
    255,255,255,255,255,255,255,255,255,255,57,60,255,255,41,43,
    255,255,255,255,66,69,255,255,255,255,255,255,33,36,255,255,
    255,255,255,255,255,255,48,50,255,255,255,255,255,255,255,255,
    59,61,53,56,255,255,255,255,255,255,255,255,28,30,255,255,
    255,255,255,255,255,255,255,255,255,255,48,48,255,255,255,255,
    38,40,255,255,53,56,255,255,255,255,255,255,48,50,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    56,59,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,36,38,37,40,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,46,48,
    40,42,255,255,255,255,255,255,255,255,255,255,255,255,49,52,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,53,56,65,69,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,38,39,
    255,255,255,255,51,54,255,255,255,255,255,255,255,255,255,255,
    255,255,51,52,255,255,255,255,255,255,49,52,255,255,255,255,
    27,29,27,29,24,25,255,255,255,255,255,255,50,52,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,49,52,255,255,40,42,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,44,47,255,255,255,255,
    255,255,255,255,47,50,32,32,255,255,255,255,255,255,255,255,
    255,255,43,45,255,255,36,38,255,255,255,255,255,255,51,54,
    255,255,255,255,60,63,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,33,35,255,255,
    63,66,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    44,47,53,55,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,42,45,255,255,255,255,255,255,46,48,60,64,
    60,63,255,255,255,255,255,255,255,255,255,255,255,255,31,33,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,41,43,255,255,255,255,255,255,255,255,255,255,51,54,
    255,255,255,255,255,255,255,255,255,255,50,53,52,55,255,255,
    255,255,255,255,43,46,255,255,255,255,58,60,255,255,50,54,
    255,255,53,55,255,255,255,255,53,55,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,50,52,255,255,255,255,39,40,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,43,45,255,255,255,255,255,255,255,255,255,255,255,255,
    53,56,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,44,47,255,255,255,255,
    255,255,255,255,41,44,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,53,54,37,38,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,53,55,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,37,40,255,255,
    255,255,255,255,255,255,255,255,27,30,23,25,255,255,34,36,
    39,41,255,255,37,39,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,46,47,255,255,255,255,255,255,255,255,61,64,
    55,57,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,48,50,255,255,255,255,255,255,255,255,255,255,255,255,
    37,38,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,53,55,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    55,58,255,255,255,255,255,255,255,255,255,255,255,255,56,59,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    41,42,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,57,60,255,255,36,38,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,57,60,60,64,255,255,
    255,255,255,255,255,255,55,56,255,255,255,255,255,255,255,255,
    255,255,64,68,30,36,30,36,26,32,255,255,255,255,10,13,
    56,59,255,255,255,255,255,255,13,16,255,255,255,255,255,255,
    255,255,58,61,39,41,255,255,11,16,255,255,255,255,255,255,
    49,51,255,255,255,255,255,255,53,59,31,34,43,49,255,255,
    255,255,42,48,255,255,255,255,255,255,255,255,255,255,48,50,
    37,45,42,49,43,48,40,45,51,57,33,38,30,34,31,35,
    29,33,48,54,255,255,48,51,255,255,255,255,255,255,60,63,
    255,255,58,61,255,255,255,255,64,68,255,255,255,255,60,64,
    65,69,37,42,36,40,255,255,255,255,51,57,255,255,255,255,
    36,39,255,255,67,72,255,255,255,255,255,255,28,32,255,255,
    61,63,255,255,51,52,255,255,255,255,70,72,255,255,255,255,
    255,255,39,41,255,255,255,255,46,52,255,255,51,54,255,255,
    255,255,255,255,64,72,62,65,57,60,255,255,56,62,255,255,
    255,255,255,255,255,255,255,255,28,31,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,57,60,255,255,255,255,
    36,40,59,66,255,255,255,255,255,255,255,255,255,255,54,62,
    60,65,32,35,255,255,60,63,255,255,255,255,255,255,61,70,
    255,255,255,255,255,255,56,63,37,42,38,44,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,53,59,255,255,
    255,255,43,45,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,46,49,255,255,255,255,255,255,255,255,
    255,255,255,255,61,64,255,255,255,255,10,14,8,11,255,255,
    255,255,255,255,255,255,255,255,255,255,57,59,70,72,48,53,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,11,16,
    255,255,255,255,255,255,255,255,255,255,55,59,61,69,65,71,
    255,255,255,255,255,255,255,255,79,84,255,255,255,255,255,255,
    66,71,255,255,88,93,56,59,56,59,45,49,255,255,255,255,
    255,255,83,87,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,96,101,58,61,255,255,255,255,255,255,255,255,
    255,255,65,68,64,66,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,75,77,255,255,50,55,255,255,
    81,87,255,255,85,92,255,255,255,255,103,110,255,255,255,255,
    82,88,88,91,59,61,58,61,255,255,255,255,95,97,255,255,
    255,255,57,61,255,255,92,97,255,255,255,255,255,255,49,52,
    255,255,79,85,255,255,70,76,67,72,255,255,91,98,255,255,
    255,255,255,255,61,63,255,255,255,255,84,86,255,255,68,73,
    255,255,62,67,82,87,104,111,84,92,76,82,255,255,87,93,
    255,255,255,255,62,67,255,255,255,255,255,255,255,255,255,255,
    70,75,73,75,46,51,255,255,68,71,255,255,78,87,255,255,
    255,255,58,61,87,93,255,255,255,255,255,255,255,255,255,255,
    100,106,91,95,61,66,255,255,83,88,60,63,255,255,255,255,
    106,111,255,255,69,73,255,255,100,104,255,255,255,255,69,74,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,86,92,
    255,255,255,255,60,65,255,255,255,255,255,255,255,255,255,255,
    255,255,62,66,255,255,255,255,67,69,255,255,255,255,255,255,
    255,255,255,255,255,255,88,94,255,255,255,255,255,255,255,255,
    255,255,29,32,255,255,255,255,255,255,255,255,75,80,91,98,
    83,91,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,62,67,255,255,255,255,255,255,73,78,255,255,
    255,255,255,255,255,255,255,255,255,255,201,205,108,110,255,255,
    255,255,255,255,183,187,204,208,255,255,255,255,255,255,255,255,
    255,255,255,255,196,200,255,255,181,186,255,255,255,255,255,255,
    255,255,255,255,255,255,213,218,115,122,161,163,255,255,255,255,
    255,255,181,185,190,193,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,105,109,255,255,255,255,255,255,
    193,195,255,255,200,203,195,197,255,255,255,255,255,255,255,255,
    182,188,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,192,195,199,204,255,255,174,175,255,255,255,255,255,255,
    255,255,255,255,255,255,155,156,255,255,255,255,255,255,255,255,
    160,163,255,255,255,255,241,245,255,255,215,219,186,191,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,212,217,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,194,196,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,121,125,255,255,255,255,255,255,
    82,87,132,134,255,255,201,204,140,147,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,215,217,255,255,
    255,255,255,255,255,255,217,221,228,231,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,232,236,255,255,255,255,255,255,151,152,255,255,255,255,
    255,255,255,255,216,219,255,255,158,160,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,134,137,255,255,255,255,
    255,255,221,224,255,255,235,238,255,255,255,255,255,255,255,255,
    255,255,220,225,221,224,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,224,228,232,236,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,221,225,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,197,201,223,226,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,227,231,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    220,223,239,244,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,240,244,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,218,220,
    255,255,255,255,255,255,255,255,222,224,232,234,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,237,240,255,255,255,255,255,255,153,156,255,255,
    255,255,255,255,255,255,220,223,255,255,161,163,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,138,139,255,255,
    255,255,255,255,225,228,255,255,239,242,255,255,255,255,255,255,
    255,255,255,255,226,230,225,228,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,229,231,237,242,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    226,229,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,202,205,227,230,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,232,235,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,224,227,245,249,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,245,249,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    221,224,255,255,255,255,255,255,255,255,225,228,235,238,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,241,245,255,255,255,255,255,255,157,160,
    255,255,255,255,255,255,255,255,224,227,255,255,164,166,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,140,141,
    255,255,255,255,255,255,229,232,255,255,243,247,255,255,255,255,
    255,255,255,255,255,255,231,235,229,232,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,232,235,243,248,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,230,234,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,206,211,
    231,233,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,236,240,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,228,232,250,253,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,250,253,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,12,14,255,255,255,255,255,255,33,35,255,255,
    255,255,255,255,255,255,255,255,42,42,255,255,255,255,255,255,
    255,255,17,19,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,37,39,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,20,23,255,255,33,36,255,255,42,45,255,255,
    19,22,255,255,255,255,255,255,43,47,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,27,30,
    255,255,255,255,255,255,43,45,255,255,41,45,255,255,255,255,
    255,255,255,255,27,29,255,255,255,255,255,255,30,31,255,255,
    255,255,255,255,255,255,34,35,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,24,26,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,31,33,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    38,41,255,255,255,255,255,255,255,255,255,255,30,31,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    16,18,255,255,255,255,255,255,22,26,22,27,255,255,31,33,
    255,255,255,255,255,255,255,255,255,255,255,255,18,19,255,255,
    255,255,255,255,17,19,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,23,26,255,255,255,255,255,255,255,255,30,32,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,28,31,255,255,255,255,255,255,45,48,
    255,255,255,255,255,255,255,255,255,255,49,50,255,255,255,255,
    255,255,255,255,30,31,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,50,53,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,35,38,255,255,46,49,255,255,58,60,
    255,255,36,39,255,255,255,255,255,255,61,64,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    41,43,255,255,255,255,255,255,55,57,255,255,60,63,255,255,
    255,255,255,255,255,255,35,36,255,255,255,255,255,255,37,38,
    255,255,255,255,255,255,255,255,49,51,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,31,33,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,47,50,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,49,52,255,255,255,255,255,255,255,255,255,255,40,41,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,31,33,255,255,255,255,255,255,40,44,255,255,255,255,
    47,50,255,255,255,255,255,255,255,255,255,255,255,255,26,28,
    255,255,255,255,255,255,30,32,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,33,36,255,255,255,255,255,255,255,255,
    43,46,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,45,47,255,255,255,255,255,255,
    255,255,94,97,66,69,66,69,50,53,255,255,255,255,255,255,
    255,255,255,255,255,255,49,54,255,255,255,255,255,255,255,255,
    255,255,102,107,62,66,111,114,255,255,255,255,255,255,255,255,
    69,71,67,75,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,55,61,255,255,255,255,88,92,
    85,89,255,255,255,255,255,255,111,114,93,98,255,255,89,94,
    92,96,255,255,255,255,255,255,255,255,98,103,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,53,55,255,255,
    86,89,255,255,255,255,255,255,255,255,99,102,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,74,80,255,255,
    255,255,255,255,255,255,93,97,83,88,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,89,94,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,51,54,255,255,255,255,255,255,255,255,53,58,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    44,45,255,255,255,255,255,255,48,52,255,255,255,255,255,255,
    33,36,255,255,255,255,255,255,255,255,255,255,99,101,255,255,
    98,101,255,255,255,255,255,255,54,57,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,32,34,255,255,
    28,30,30,32,255,255,255,255,255,255,255,255,255,255,40,41,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,29,30,
    255,255,255,255,43,47,255,255,255,255,255,255,255,255,255,255,
    29,32,255,255,25,27,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,28,31,28,30,32,33,255,255,255,255,
    255,255,255,255,255,255,24,27,255,255,255,255,255,255,255,255,
    255,255,17,18,35,36,31,34,255,255,255,255,16,18,25,28,
    255,255,38,41,255,255,255,255,255,255,45,48,255,255,33,37,
    255,255,255,255,255,255,255,255,255,255,255,255,24,27,255,255,
    255,255,255,255,21,23,255,255,255,255,255,255,40,42,255,255,
    33,37,255,255,255,255,255,255,33,34,255,255,255,255,255,255,
    255,255,28,29,255,255,255,255,42,43,30,33,255,255,255,255,
    255,255,26,28,32,37,45,48,255,255,255,255,255,255,255,255,
    27,29,20,21,255,255,21,22,33,36,255,255,255,255,25,27,
    26,28,255,255,255,255,20,21,255,255,25,26,255,255,255,255,
    255,255,255,255,255,255,51,53,255,255,255,255,45,47,255,255,
    38,40,255,255,255,255,255,255,255,255,23,26,255,255,255,255,
    44,46,255,255,30,32,255,255,41,43,255,255,255,255,32,34,
    255,255,255,255,51,53,255,255,255,255,255,255,255,255,39,41,
    255,255,31,33,255,255,255,255,37,39,255,255,255,255,255,255,
    255,255,255,255,25,26,255,255,255,255,255,255,255,255,255,255,
    255,255,16,17,255,255,255,255,47,49,255,255,255,255,255,255,
    255,255,255,255,38,40,255,255,255,255,255,255,255,255,26,30,
    30,32,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,24,26,255,255,255,255,255,255,255,255,37,40,
    33,37,255,255,255,255,255,255,255,255,255,255,255,255,44,46,
    255,255,42,45,42,44,255,255,255,255,255,255,255,255,255,255,
    47,48,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    39,40,255,255,255,255,54,57,255,255,255,255,255,255,255,255,
    255,255,43,46,255,255,38,41,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,49,52,38,40,42,43,255,255,
    255,255,255,255,255,255,255,255,36,39,255,255,255,255,255,255,
    255,255,255,255,25,26,44,45,43,46,255,255,255,255,30,31,
    39,41,255,255,54,57,255,255,255,255,255,255,56,59,255,255,
    55,56,255,255,255,255,255,255,255,255,255,255,255,255,39,42,
    255,255,255,255,255,255,35,37,255,255,255,255,255,255,51,54,
    255,255,52,55,255,255,255,255,255,255,45,48,255,255,255,255,
    255,255,255,255,35,36,255,255,255,255,52,53,38,41,255,255,
    255,255,255,255,39,41,53,55,56,59,255,255,255,255,255,255,
    255,255,36,37,27,28,255,255,28,29,45,48,255,255,255,255,
    35,37,36,37,255,255,255,255,26,26,255,255,38,41,255,255,
    255,255,255,255,255,255,255,255,65,68,255,255,255,255,62,64,
    255,255,45,49,255,255,255,255,255,255,255,255,36,39,255,255,
    255,255,55,57,255,255,45,47,255,255,50,52,255,255,255,255,
    47,49,255,255,255,255,69,71,255,255,255,255,255,255,255,255,
    47,49,255,255,45,48,255,255,255,255,49,51,255,255,255,255,
    255,255,255,255,255,255,38,41,255,255,255,255,255,255,255,255,
    255,255,255,255,23,25,255,255,255,255,61,63,255,255,255,255,
    255,255,255,255,255,255,47,49,255,255,255,255,255,255,255,255,
    51,54,41,43,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,37,39,255,255,255,255,255,255,255,255,
    48,51,51,56,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,53,57,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,77,84,255,255,36,44,255,255,
    255,255,255,255,255,255,255,255,49,54,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    39,42,255,255,255,255,255,255,255,255,255,255,255,255,88,95,
    38,46,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,56,59,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,69,74,
    255,255,255,255,255,255,49,52,65,71,87,94,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,35,38,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,79,86,255,255,255,255,255,255,255,255,47,49,
    255,255,255,255,90,95,255,255,55,58,255,255,82,89,255,255,
    255,255,56,58,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,73,76,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,46,50,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,66,73,22,28,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,87,97,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,68,73,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,87,91,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,78,82,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,103,122,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,73,89,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    88,103,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,85,97,109,138,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,80,106,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,80,94,255,255,255,255,255,255,255,255,92,108,255,255,
    255,255,255,255,255,255,97,114,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,83,98,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,184,193,255,255,255,255,
    137,139,137,139,255,255,255,255,255,255,255,255,255,255,135,138,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,140,152,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,138,145,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,130,140,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,155,163,255,255,255,255,255,255,255,255,255,255,255,255,
    153,156,119,121,255,255,255,255,255,255,131,133,149,161,214,225,
    255,255,255,255,255,255,255,255,201,205,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,172,186,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    151,154,97,99,122,126,142,148,160,165,255,255,255,255,255,255,
    255,255,255,255,145,153,255,255,255,255,255,255,139,141,174,184,
    255,255,255,255,137,140,153,154,173,186,255,255,255,255,158,164,
    131,135,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,153,164,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,161,166,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,128,138,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,194,201,255,255,
    255,255,140,141,140,141,255,255,255,255,255,255,255,255,255,255,
    139,140,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,153,160,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,146,152,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,141,151,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,164,166,255,255,255,255,255,255,255,255,255,255,
    255,255,157,160,122,123,255,255,255,255,255,255,134,137,162,174,
    226,231,255,255,255,255,255,255,255,255,206,208,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    187,199,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,155,156,100,102,127,132,149,153,166,167,255,255,255,255,
    255,255,255,255,255,255,154,162,255,255,255,255,255,255,142,145,
    185,193,255,255,255,255,141,145,155,169,187,193,255,255,255,255,
    165,169,136,138,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,165,173,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,167,170,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,202,213,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,141,142,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,153,162,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,152,160,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,167,175,255,255,255,255,255,255,255,255,
    255,255,255,255,161,165,124,125,255,255,255,255,255,255,138,140,
    175,184,232,240,255,255,255,255,255,255,255,255,209,211,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,200,207,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,157,158,103,104,133,134,154,157,168,169,255,255,
    255,255,255,255,255,255,255,255,163,171,255,255,255,255,255,255,
    146,147,194,198,255,255,255,255,146,149,170,171,194,203,255,255,
    255,255,170,174,139,143,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    174,183,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,171,174,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,49,49,49,49,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,55,67,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,58,64,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,39,51,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,50,52,50,52,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,68,80,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,65,69,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,52,63,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,53,54,53,54,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,81,90,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    70,74,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,64,74,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,55,55,55,55,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,91,105,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,75,80,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,75,86,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,60,65,
    60,65,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    106,110,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,81,92,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,87,97,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,127,127,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,85,89,93,96,98,99,255,255,101,104,
    124,126,255,255,255,255,255,255,255,255,255,255,255,255,138,139,
    255,255,255,255,255,255,90,93,255,255,74,76,255,255,105,108,
    255,255,116,117,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,159,159,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,136,141,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,121,129,255,255,255,255,255,255,255,255,255,255,
    149,158,255,255,255,255,255,255,255,255,98,99,255,255,111,111,
    76,77,255,255,255,255,255,255,255,255,255,255,107,107,255,255,
    255,255,255,255,255,255,255,255,255,255,63,64,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,72,78,145,145,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,67,74,255,255,255,255,255,255,255,255,
    255,255,143,145,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    89,91,255,255,37,40,255,255,255,255,130,130,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    6,11,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,5,11,4,7,255,255,255,255,255,255,5,9,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,5,10,3,6,4,7,5,9,6,10,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    0,5,6,12,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,8,13,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,12,17,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,12,18,8,12,255,255,255,255,255,255,10,16,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,11,14,7,11,8,12,10,14,11,18,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,6,10,13,20,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,14,19,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,18,25,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,19,27,13,20,255,255,255,255,255,255,
    17,23,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,15,19,12,15,13,20,15,23,19,27,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,11,22,21,31,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,20,27,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,0,9,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,0,9,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,0,5,255,255,0,6,255,255,
    255,255,255,255,255,255,255,255,0,3,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,0,6,
    0,6,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,0,5,
    255,255,255,255,255,255,255,255,255,255,0,4,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,0,7,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,0,5,255,255,255,255,255,255,0,4,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,0,3,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,0,6,0,4,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,158,163,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    177,182,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    138,145,255,255,255,255,255,255,255,255,255,255,174,181,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,162,167,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,160,164,255,255,255,255,255,255,151,156,
    255,255,255,255,255,255,255,255,255,255,118,120,255,255,255,255,
    255,255,255,255,132,135,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,144,151,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    12,19,11,16,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,73,76,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,65,67,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,46,48,
    255,255,255,255,255,255,255,255,255,255,51,54,54,56,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,77,78,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,68,70,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    49,50,255,255,255,255,255,255,255,255,255,255,55,57,57,60,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,79,81,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,71,73,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,51,53,255,255,255,255,255,255,255,255,255,255,58,60,
    61,64,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,82,84,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,74,77,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,54,56,255,255,255,255,255,255,255,255,255,255,
    61,62,65,65,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,0,4,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    5,9,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,10,11,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,12,13,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,79,81,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,
};
// gGenSpeechVoiceLookup 0x8688f8 D 4180 B (adapter)
alignas(16) char revstor_212_gGenSpeechVoiceLookup[4180] asm("gGenSpeechVoiceLookup") =
    "VOICE_GEN_BBDYG1\000\000\000\000VOICE_GEN_BBDYG2\000\000\000\000VOICE_GE"
    "N_BFORI\000\000\000\000\000VOICE_GEN_BFOST\000\000\000\000\000VOICE_GEN_BFYBE\000"
    "\000\000\000\000VOICE_GEN_BFYBU\000\000\000\000\000VOICE_GEN_BFYCRP\000\000\000\000VOIC"
    "E_GEN_BFYPRO\000\000\000\000VOICE_GEN_BFYRI\000\000\000\000\000VOICE_GEN_BF"
    "YST\000\000\000\000\000VOICE_GEN_BIKDRUG\000\000\000VOICE_GEN_BIKERA\000\000\000\000"
    "VOICE_GEN_BIKERB\000\000\000\000VOICE_GEN_BMOCD\000\000\000\000\000VOICE_GE"
    "N_BMORI\000\000\000\000\000VOICE_GEN_BMOSEC\000\000\000\000VOICE_GEN_BMOST\000"
    "\000\000\000\000VOICE_GEN_BMOTR1\000\000\000\000VOICE_GEN_BMYAP\000\000\000\000\000VOIC"
    "E_GEN_BMYBE\000\000\000\000\000VOICE_GEN_BMYBOUN\000\000\000VOICE_GEN_BM"
    "YBOX\000\000\000\000VOICE_GEN_BMYBU\000\000\000\000\000VOICE_GEN_BMYCG\000\000\000\000\000"
    "VOICE_GEN_BMYCON\000\000\000\000VOICE_GEN_BMYCR\000\000\000\000\000VOICE_GE"
    "N_BMYDJ\000\000\000\000\000VOICE_GEN_BMYDRUG\000\000\000VOICE_GEN_BMYMOU"
    "N\000\000\000VOICE_GEN_BMYPOL1\000\000\000VOICE_GEN_BMYPOL2\000\000\000VOIC"
    "E_GEN_BMYRI\000\000\000\000\000VOICE_GEN_BMYST\000\000\000\000\000VOICE_GEN_BY"
    "MPI\000\000\000\000\000VOICE_GEN_CWFOFR\000\000\000\000VOICE_GEN_CWFOHB\000\000\000\000"
    "VOICE_GEN_CWFYFR1\000\000\000VOICE_GEN_CWFYFR2\000\000\000VOICE_GE"
    "N_CWFYHB1\000\000\000VOICE_GEN_CWMOFR1\000\000\000VOICE_GEN_CWMOHB"
    "1\000\000\000VOICE_GEN_CWMOHB2\000\000\000VOICE_GEN_CWMYFR\000\000\000\000VOIC"
    "E_GEN_CWMYHB1\000\000\000VOICE_GEN_CWMYHB2\000\000\000VOICE_GEN_DN"
    "FOLC1\000\000\000VOICE_GEN_DNFOLC2\000\000\000VOICE_GEN_DNFYLC\000\000\000\000"
    "VOICE_GEN_DNMOLC1\000\000\000VOICE_GEN_DNMOLC2\000\000\000VOICE_GE"
    "N_DNMYLC\000\000\000\000VOICE_GEN_DWFOLC\000\000\000\000VOICE_GEN_DWFYLC"
    "1\000\000\000VOICE_GEN_DWFYLC2\000\000\000VOICE_GEN_DWMOLC1\000\000\000VOIC"
    "E_GEN_DWMOLC2\000\000\000VOICE_GEN_DWMYLC1\000\000\000VOICE_GEN_DW"
    "MYLC2\000\000\000VOICE_GEN_HFORI\000\000\000\000\000VOICE_GEN_HFOST\000\000\000\000\000"
    "VOICE_GEN_HFYBE\000\000\000\000\000VOICE_GEN_HFYPRO\000\000\000\000VOICE_GE"
    "N_HFYRI\000\000\000\000\000VOICE_GEN_HFYST\000\000\000\000\000VOICE_GEN_HMORI\000"
    "\000\000\000\000VOICE_GEN_HMOST\000\000\000\000\000VOICE_GEN_HMYBE\000\000\000\000\000VOIC"
    "E_GEN_HMYCM\000\000\000\000\000VOICE_GEN_HMYCR\000\000\000\000\000VOICE_GEN_HM"
    "YDRUG\000\000\000VOICE_GEN_HMYRI\000\000\000\000\000VOICE_GEN_HMYST\000\000\000\000\000"
    "VOICE_GEN_IMYST\000\000\000\000\000VOICE_GEN_IRFYST\000\000\000\000VOICE_GE"
    "N_IRMYST\000\000\000\000VOICE_GEN_MAFFA\000\000\000\000\000VOICE_GEN_MAFFB\000"
    "\000\000\000\000VOICE_GEN_MALE01\000\000\000\000VOICE_GEN_NOVOICE\000\000\000VOIC"
    "E_GEN_OFORI\000\000\000\000\000VOICE_GEN_OFOST\000\000\000\000\000VOICE_GEN_OF"
    "YRI\000\000\000\000\000VOICE_GEN_OFYST\000\000\000\000\000VOICE_GEN_OMOBOAT\000\000\000"
    "VOICE_GEN_OMOKUNG\000\000\000VOICE_GEN_OMORI\000\000\000\000\000VOICE_GE"
    "N_OMOST\000\000\000\000\000VOICE_GEN_OMYRI\000\000\000\000\000VOICE_GEN_OMYST\000"
    "\000\000\000\000VOICE_GEN_SBFORI\000\000\000\000VOICE_GEN_SBFOST\000\000\000\000VOIC"
    "E_GEN_SBFYPRO\000\000\000VOICE_GEN_SBFYRI\000\000\000\000VOICE_GEN_SB"
    "FYST\000\000\000\000VOICE_GEN_SBFYSTR\000\000\000VOICE_GEN_SBMOCD\000\000\000\000"
    "VOICE_GEN_SBMORI\000\000\000\000VOICE_GEN_SBMOST\000\000\000\000VOICE_GE"
    "N_SBMOTR1\000\000\000VOICE_GEN_SBMOTR2\000\000\000VOICE_GEN_SBMYCR"
    "\000\000\000\000VOICE_GEN_SBMYRI\000\000\000\000VOICE_GEN_SBMYST\000\000\000\000VOIC"
    "E_GEN_SBMYTR3\000\000\000VOICE_GEN_SFYPRO\000\000\000\000VOICE_GEN_SH"
    "FYPRO\000\000\000VOICE_GEN_SHMYCR\000\000\000\000VOICE_GEN_SMYST\000\000\000\000\000"
    "VOICE_GEN_SMYST2\000\000\000\000VOICE_GEN_SOFORI\000\000\000\000VOICE_GE"
    "N_SOFOST\000\000\000\000VOICE_GEN_SOFYBU\000\000\000\000VOICE_GEN_SOFYRI"
    "\000\000\000\000VOICE_GEN_SOFYST\000\000\000\000VOICE_GEN_SOMOBU\000\000\000\000VOIC"
    "E_GEN_SOMORI\000\000\000\000VOICE_GEN_SOMOST\000\000\000\000VOICE_GEN_SO"
    "MYAP\000\000\000\000VOICE_GEN_SOMYBU\000\000\000\000VOICE_GEN_SOMYRI\000\000\000\000"
    "VOICE_GEN_SOMYST\000\000\000\000VOICE_GEN_SWFOPRO\000\000\000VOICE_GE"
    "N_SWFORI\000\000\000\000VOICE_GEN_SWFOST\000\000\000\000VOICE_GEN_SWFYRI"
    "\000\000\000\000VOICE_GEN_SWFYST\000\000\000\000VOICE_GEN_SWFYSTR\000\000\000VOIC"
    "E_GEN_SWMOCD\000\000\000\000VOICE_GEN_SWMORI\000\000\000\000VOICE_GEN_SW"
    "MOST\000\000\000\000VOICE_GEN_SWMOTR1\000\000\000VOICE_GEN_SWMOTR2\000\000\000"
    "VOICE_GEN_SWMOTR3\000\000\000VOICE_GEN_SWMOTR4\000\000\000VOICE_GE"
    "N_SWMOTR5\000\000\000VOICE_GEN_SWMYCR\000\000\000\000VOICE_GEN_SWMYHP"
    "1\000\000\000VOICE_GEN_SWMYHP2\000\000\000VOICE_GEN_SWMYRI\000\000\000\000VOIC"
    "E_GEN_SWMYST\000\000\000\000VOICE_GEN_VBFYPRO\000\000\000VOICE_GEN_VB"
    "FYST2\000\000\000VOICE_GEN_VBMOCD\000\000\000\000VOICE_GEN_VBMYCR\000\000\000\000"
    "VOICE_GEN_VBMYELV\000\000\000VOICE_GEN_VHFYPRO\000\000\000VOICE_GE"
    "N_VHFYST3\000\000\000VOICE_GEN_VHMYCR\000\000\000\000VOICE_GEN_VHMYEL"
    "V\000\000\000VOICE_GEN_VIMYELV\000\000\000VOICE_GEN_VWFYPRO\000\000\000VOIC"
    "E_GEN_VWFYST1\000\000\000VOICE_GEN_VWFYWAI\000\000\000VOICE_GEN_VW"
    "MOTR1\000\000\000VOICE_GEN_VWMOTR2\000\000\000VOICE_GEN_VWMYAP\000\000\000\000"
    "VOICE_GEN_VWMYBJD\000\000\000VOICE_GEN_VWMYCD\000\000\000\000VOICE_GE"
    "N_VWMYCR\000\000\000\000VOICE_GEN_WFOPJ\000\000\000\000\000VOICE_GEN_WFORI\000"
    "\000\000\000\000VOICE_GEN_WFOST\000\000\000\000\000VOICE_GEN_WFYBE\000\000\000\000\000VOIC"
    "E_GEN_WFYBU\000\000\000\000\000VOICE_GEN_WFYCRK\000\000\000\000VOICE_GEN_WF"
    "YCRP\000\000\000\000VOICE_GEN_WFYJG\000\000\000\000\000VOICE_GEN_WFYLG\000\000\000\000\000"
    "VOICE_GEN_WFYPRO\000\000\000\000VOICE_GEN_WFYRI\000\000\000\000\000VOICE_GE"
    "N_WFYRO\000\000\000\000\000VOICE_GEN_WFYST\000\000\000\000\000VOICE_GEN_WFYSTE"
    "W\000\000\000VOICE_GEN_WMOMIB\000\000\000\000VOICE_GEN_WMOPJ\000\000\000\000\000VOIC"
    "E_GEN_WMOPREA\000\000\000VOICE_GEN_WMORI\000\000\000\000\000VOICE_GEN_WM"
    "OSCI\000\000\000\000VOICE_GEN_WMOST\000\000\000\000\000VOICE_GEN_WMOTR1\000\000\000\000"
    "VOICE_GEN_WMYBE\000\000\000\000\000VOICE_GEN_WMYBMX\000\000\000\000VOICE_GE"
    "N_WMYBOUN\000\000\000VOICE_GEN_WMYBOX\000\000\000\000VOICE_GEN_WMYBP\000"
    "\000\000\000\000VOICE_GEN_WMYBU\000\000\000\000\000VOICE_GEN_WMYCD1\000\000\000\000VOIC"
    "E_GEN_WMYCD2\000\000\000\000VOICE_GEN_WMYCH\000\000\000\000\000VOICE_GEN_WM"
    "YCON\000\000\000\000VOICE_GEN_WMYCONB\000\000\000VOICE_GEN_WMYCR\000\000\000\000\000"
    "VOICE_GEN_WMYDRUG\000\000\000VOICE_GEN_WMYGAR\000\000\000\000VOICE_GE"
    "N_WMYGOL1\000\000\000VOICE_GEN_WMYGOL2\000\000\000VOICE_GEN_WMYJG\000"
    "\000\000\000\000VOICE_GEN_WMYLG\000\000\000\000\000VOICE_GEN_WMYMECH\000\000\000VOIC"
    "E_GEN_WMYMOUN\000\000\000VOICE_GEN_WMYPLT\000\000\000\000VOICE_GEN_WM"
    "YRI\000\000\000\000\000VOICE_GEN_WMYRO\000\000\000\000\000VOICE_GEN_WMYSGRD\000\000\000"
    "VOICE_GEN_WMYSKAT\000\000\000VOICE_GEN_WMYST\000\000\000\000\000VOICE_GE"
    "N_WMYTX1\000\000\000\000VOICE_GEN_WMYTX2\000\000\000\000VOICE_GEN_WMYVA";
// gGenSpeechVoiceToBankLookup 0x86994c D 418 B (source-only)
alignas(16) unsigned char revstor_213_gGenSpeechVoiceToBankLookup[418] asm("gGenSpeechVoiceToBankLookup") = {
    173,1,174,1,175,1,176,1,177,1,178,1,179,1,180,1,
    181,1,182,1,183,1,184,1,185,1,186,1,187,1,188,1,
    189,1,190,1,191,1,192,1,193,1,194,1,195,1,196,1,
    197,1,198,1,199,1,200,1,201,1,202,1,203,1,204,1,
    205,1,206,1,207,1,208,1,209,1,210,1,211,1,212,1,
    213,1,214,1,215,1,216,1,217,1,218,1,219,1,220,1,
    221,1,222,1,223,1,224,1,225,1,226,1,227,1,228,1,
    229,1,230,1,231,1,232,1,233,1,234,1,235,1,236,1,
    237,1,238,1,239,1,240,1,241,1,242,1,243,1,244,1,
    245,1,246,1,247,1,248,1,249,1,250,1,251,1,252,1,
    253,1,254,1,255,1,0,2,1,2,2,2,3,2,4,2,
    5,2,6,2,7,2,8,2,9,2,10,2,11,2,12,2,
    13,2,14,2,15,2,16,2,17,2,18,2,19,2,20,2,
    21,2,22,2,23,2,24,2,25,2,26,2,27,2,28,2,
    29,2,30,2,31,2,32,2,33,2,34,2,35,2,36,2,
    37,2,38,2,39,2,40,2,41,2,42,2,43,2,44,2,
    45,2,46,2,47,2,48,2,49,2,50,2,51,2,52,2,
    53,2,54,2,55,2,56,2,57,2,58,2,59,2,60,2,
    61,2,62,2,63,2,64,2,65,2,66,2,67,2,68,2,
    69,2,70,2,71,2,72,2,73,2,74,2,75,2,76,2,
    77,2,78,2,79,2,80,2,81,2,82,2,83,2,84,2,
    85,2,86,2,87,2,88,2,89,2,90,2,91,2,92,2,
    93,2,94,2,95,2,96,2,97,2,98,2,99,2,100,2,
    101,2,102,2,103,2,104,2,105,2,106,2,107,2,108,2,
    109,2,110,2,111,2,112,2,113,2,114,2,115,2,116,2,
    117,2,118,2,119,2,120,2,121,2,122,2,123,2,124,2,
    125,2,
};
// gGfdSpeechLookup 0x87e4ec D 8640 B (source-only)
alignas(16) unsigned char revstor_214_gGfdSpeechLookup[8640] asm("gGfdSpeechLookup") = {
    0,0,9,0,255,255,255,255,255,255,255,255,255,255,255,255,
    4,0,12,0,0,0,8,0,0,0,7,0,0,0,6,0,
    0,0,7,0,0,0,5,0,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,10,0,15,0,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,9,0,15,0,
    8,0,12,0,7,0,13,0,8,0,15,0,6,0,13,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    16,0,20,0,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,16,0,21,0,13,0,15,0,14,0,17,0,
    16,0,20,0,14,0,18,0,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,21,0,25,0,255,255,255,255,
    255,255,255,255,255,255,255,255,13,0,16,0,22,0,27,0,
    16,0,19,0,18,0,20,0,21,0,24,0,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    26,0,30,0,255,255,255,255,255,255,255,255,255,255,255,255,
    17,0,20,0,28,0,32,0,20,0,23,0,21,0,24,0,
    25,0,29,0,19,0,22,0,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,31,0,37,0,255,255,255,255,
    255,255,255,255,255,255,255,255,21,0,28,0,33,0,39,0,
    24,0,29,0,25,0,28,0,30,0,37,0,23,0,30,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    38,0,41,0,255,255,255,255,255,255,255,255,255,255,255,255,
    29,0,34,0,40,0,44,0,30,0,33,0,29,0,32,0,
    38,0,42,0,31,0,35,0,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,42,0,46,0,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,45,0,50,0,
    34,0,38,0,33,0,36,0,43,0,48,0,41,0,45,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    47,0,51,0,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,51,0,55,0,39,0,42,0,37,0,40,0,
    49,0,53,0,46,0,50,0,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,52,0,57,0,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,56,0,59,0,
    43,0,47,0,41,0,44,0,54,0,58,0,51,0,54,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    58,0,63,0,255,255,255,255,255,255,255,255,255,255,255,255,
    68,0,72,0,60,0,65,0,64,0,68,0,45,0,49,0,
    64,0,68,0,59,0,63,0,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,64,0,69,0,255,255,255,255,
    255,255,255,255,255,255,255,255,73,0,84,0,66,0,71,0,
    69,0,76,0,50,0,55,0,69,0,75,0,64,0,68,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    70,0,74,0,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,72,0,76,0,77,0,81,0,56,0,61,0,
    76,0,80,0,69,0,72,0,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,75,0,76,0,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,77,0,79,0,
    82,0,83,0,62,0,65,0,81,0,83,0,73,0,75,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    77,0,80,0,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,80,0,84,0,84,0,87,0,66,0,69,0,
    84,0,88,0,76,0,80,0,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,81,0,85,0,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,85,0,89,0,
    88,0,92,0,70,0,73,0,89,0,92,0,81,0,84,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    86,0,87,0,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,90,0,91,0,93,0,98,0,74,0,76,0,
    93,0,95,0,85,0,87,0,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,88,0,89,0,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,92,0,93,0,
    99,0,102,0,77,0,81,0,96,0,99,0,88,0,89,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    90,0,92,0,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,94,0,96,0,103,0,105,0,82,0,84,0,
    100,0,103,0,90,0,92,0,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,93,0,94,0,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,97,0,98,0,
    106,0,107,0,85,0,85,0,104,0,105,0,93,0,94,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    95,0,100,0,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,99,0,103,0,108,0,112,0,86,0,90,0,
    106,0,110,0,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,101,0,102,0,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,109,0,111,0,
    113,0,115,0,91,0,92,0,116,0,116,0,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    103,0,107,0,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,112,0,115,0,116,0,120,0,93,0,97,0,
    117,0,121,0,95,0,99,0,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,108,0,112,0,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,116,0,119,0,
    121,0,124,0,98,0,102,0,122,0,126,0,100,0,104,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    113,0,117,0,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,120,0,123,0,125,0,129,0,103,0,106,0,
    127,0,130,0,105,0,109,0,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,118,0,120,0,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,124,0,126,0,
    130,0,132,0,107,0,110,0,131,0,133,0,110,0,111,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    121,0,124,0,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,127,0,133,0,133,0,136,0,111,0,115,0,
    134,0,137,0,112,0,116,0,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,125,0,128,0,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,134,0,138,0,
    137,0,139,0,116,0,119,0,138,0,143,0,117,0,120,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    129,0,134,0,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,139,0,144,0,140,0,145,0,120,0,123,0,
    144,0,149,0,121,0,125,0,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,135,0,144,0,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,145,0,154,0,
    146,0,155,0,124,0,133,0,150,0,159,0,126,0,135,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    145,0,149,0,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,155,0,159,0,156,0,159,0,134,0,138,0,
    160,0,165,0,136,0,140,0,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,150,0,152,0,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,160,0,170,0,
    160,0,162,0,139,0,142,0,166,0,168,0,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    153,0,154,0,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,171,0,172,0,163,0,163,0,143,0,143,0,
    169,0,171,0,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,155,0,156,0,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,173,0,174,0,
    164,0,165,0,144,0,145,0,172,0,173,0,141,0,142,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    157,0,158,0,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,175,0,176,0,166,0,168,0,146,0,149,0,
    174,0,175,0,143,0,144,0,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,159,0,164,0,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,177,0,180,0,
    169,0,172,0,150,0,154,0,176,0,182,0,145,0,150,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    165,0,169,0,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,181,0,185,0,173,0,176,0,155,0,159,0,
    183,0,186,0,151,0,155,0,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,170,0,174,0,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,186,0,190,0,
    177,0,181,0,160,0,164,0,187,0,190,0,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    175,0,179,0,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,191,0,194,0,182,0,186,0,165,0,168,0,
    191,0,195,0,156,0,160,0,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,180,0,185,0,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,195,0,199,0,
    187,0,190,0,169,0,173,0,196,0,200,0,161,0,166,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    186,0,191,0,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,200,0,205,0,191,0,195,0,174,0,181,0,
    201,0,205,0,167,0,171,0,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,192,0,196,0,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,206,0,211,0,
    196,0,201,0,182,0,188,0,206,0,211,0,172,0,178,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    197,0,198,0,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,202,0,202,0,189,0,189,0,
    212,0,212,0,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,199,0,203,0,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,212,0,216,0,
    203,0,206,0,190,0,193,0,213,0,216,0,179,0,180,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    204,0,208,0,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,217,0,221,0,207,0,210,0,194,0,198,0,
    217,0,221,0,181,0,185,0,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,209,0,213,0,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,222,0,226,0,
    211,0,214,0,199,0,202,0,222,0,226,0,186,0,190,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    214,0,215,0,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,215,0,215,0,203,0,203,0,
    227,0,227,0,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,216,0,220,0,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,227,0,231,0,
    216,0,219,0,204,0,207,0,228,0,232,0,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    221,0,223,0,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,232,0,234,0,220,0,222,0,208,0,210,0,
    233,0,235,0,191,0,193,0,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,224,0,228,0,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,235,0,239,0,
    223,0,225,0,211,0,213,0,236,0,239,0,194,0,197,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    229,0,231,0,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,226,0,226,0,214,0,215,0,
    255,255,255,255,198,0,200,0,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,232,0,235,0,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    227,0,228,0,216,0,217,0,255,255,255,255,201,0,204,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    236,0,238,0,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,240,0,242,0,229,0,231,0,218,0,220,0,
    240,0,243,0,205,0,207,0,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,239,0,243,0,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,243,0,247,0,
    232,0,234,0,221,0,223,0,244,0,246,0,208,0,210,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    244,0,247,0,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,248,0,251,0,235,0,237,0,224,0,226,0,
    247,0,250,0,211,0,213,0,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,248,0,251,0,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,252,0,255,0,
    238,0,240,0,227,0,230,0,251,0,255,0,214,0,217,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    252,0,254,0,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,0,1,2,1,241,0,243,0,231,0,233,0,
    0,1,1,1,218,0,220,0,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,0,3,1,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,3,1,5,1,
    244,0,245,0,234,0,234,0,2,1,4,1,221,0,225,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    4,1,8,1,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,6,1,11,1,246,0,250,0,235,0,236,0,
    10,1,13,1,226,0,229,0,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,9,1,12,1,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,12,1,16,1,
    251,0,254,0,237,0,238,0,14,1,20,1,230,0,235,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    13,1,17,1,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,17,1,22,1,255,0,3,1,239,0,243,0,
    21,1,27,1,236,0,240,0,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,18,1,31,1,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,28,1,48,1,
    4,1,20,1,244,0,0,1,28,1,39,1,248,0,6,1,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    32,1,36,1,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,49,1,53,1,21,1,25,1,1,1,4,1,
    40,1,44,1,7,1,12,1,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,37,1,41,1,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,54,1,59,1,
    26,1,30,1,5,1,9,1,45,1,48,1,13,1,18,1,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    42,1,50,1,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,60,1,64,1,31,1,35,1,255,255,255,255,
    49,1,54,1,19,1,22,1,255,255,255,255,10,0,13,0,
    5,0,9,0,255,255,255,255,255,255,255,255,12,0,15,0,
    0,0,2,0,15,0,19,0,51,1,57,1,255,255,255,255,
    255,255,255,255,255,255,255,255,85,0,88,0,65,1,69,1,
    36,1,43,1,14,1,19,1,55,1,60,1,27,1,32,1,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    58,1,60,1,255,255,255,255,255,255,255,255,255,255,255,255,
    89,0,92,0,70,1,73,1,44,1,47,1,20,1,21,1,
    61,1,66,1,33,1,37,1,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,61,1,64,1,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,74,1,78,1,
    48,1,50,1,22,1,25,1,67,1,70,1,38,1,41,1,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    65,1,68,1,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,51,1,54,1,255,255,255,255,
    71,1,74,1,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,69,1,72,1,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    55,1,58,1,255,255,255,255,75,1,78,1,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    73,1,76,1,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,59,1,63,1,255,255,255,255,
    79,1,81,1,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,77,1,79,1,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    64,1,68,1,255,255,255,255,82,1,84,1,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    80,1,83,1,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,69,1,71,1,255,255,255,255,
    85,1,88,1,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,84,1,87,1,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    72,1,74,1,255,255,255,255,89,1,92,1,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    88,1,90,1,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,75,1,77,1,255,255,255,255,
    93,1,96,1,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,91,1,93,1,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    78,1,81,1,255,255,255,255,97,1,100,1,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    94,1,96,1,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,82,1,85,1,255,255,255,255,
    101,1,104,1,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,97,1,99,1,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    86,1,88,1,255,255,255,255,105,1,106,1,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    100,1,102,1,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,89,1,91,1,255,255,255,255,
    107,1,109,1,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,103,1,107,1,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    92,1,96,1,26,1,29,1,110,1,111,1,42,1,45,1,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    108,1,109,1,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,79,1,80,1,97,1,98,1,30,1,31,1,
    112,1,113,1,46,1,47,1,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,110,1,114,1,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,81,1,85,1,
    99,1,103,1,32,1,34,1,114,1,118,1,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    115,1,118,1,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,86,1,88,1,104,1,107,1,35,1,37,1,
    119,1,121,1,48,1,51,1,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,119,1,123,1,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,89,1,92,1,
    111,1,116,1,38,1,42,1,122,1,126,1,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,0,0,7,0,0,0,7,0,0,0,9,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,3,0,9,0,
    0,0,4,0,8,0,17,0,0,0,8,0,4,0,11,0,
    255,255,255,255,5,0,14,0,255,255,255,255,8,0,9,0,
    8,0,9,0,10,0,16,0,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,14,0,15,0,10,0,11,0,18,0,19,0,
    9,0,10,0,16,0,17,0,3,0,4,0,255,255,255,255,
    255,255,255,255,10,0,13,0,10,0,14,0,25,0,29,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,20,0,33,0,11,0,14,0,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,14,0,19,0,
    15,0,22,0,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,34,0,52,0,
    15,0,21,0,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,20,0,22,0,23,0,25,0,255,255,255,255,
    255,255,255,255,255,255,255,255,108,1,110,1,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,23,0,25,0,
    20,0,21,0,53,0,55,0,22,0,24,0,27,0,28,0,
    14,0,15,0,255,255,255,255,255,255,255,255,23,0,28,0,
    26,0,32,0,30,0,39,0,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    25,0,31,0,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,29,0,32,0,33,0,36,0,40,0,49,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,26,0,29,0,
    22,0,26,0,56,0,59,0,32,0,35,0,255,255,255,255,
    16,0,18,0,255,255,255,255,255,255,255,255,33,0,40,0,
    37,0,45,0,50,0,59,0,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,30,0,33,0,255,255,255,255,60,0,74,0,
    36,0,45,0,29,0,37,0,255,255,255,255,32,0,41,0,
    255,255,255,255,255,255,255,255,255,255,255,255,17,0,24,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,0,0,3,0,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    35,0,39,0,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,40,0,45,0,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    46,0,50,0,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,51,0,58,0,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    59,0,63,0,255,255,255,255,255,255,255,255,255,255,255,255,
    59,0,63,0,55,0,58,0,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,64,0,67,0,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    93,0,98,0,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,104,0,108,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,23,1,27,1,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    48,0,51,0,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,52,0,55,0,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    56,0,59,0,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,60,0,63,0,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,10,1,13,1,255,255,255,255,23,1,26,1,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    111,0,115,0,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,5,1,9,1,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,36,0,40,0,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,241,0,247,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,0,0,29,0,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    30,0,81,0,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,82,0,107,0,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,0,0,2,0,255,255,255,255,0,0,7,0,
    255,255,255,255,0,0,3,0,255,255,255,255,0,0,4,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,16,0,18,0,
    255,255,255,255,255,255,255,255,255,255,255,255,18,0,22,0,
    255,255,255,255,20,0,26,0,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,19,0,22,0,12,0,15,0,255,255,255,255,
    255,255,255,255,23,0,26,0,5,0,9,0,27,0,31,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    16,0,19,0,255,255,255,255,255,255,255,255,255,255,255,255,
    10,0,13,0,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,27,0,34,0,255,255,255,255,
    255,255,255,255,255,255,255,255,19,0,24,0,255,255,255,255,
};
// gGfdSpeechVoiceLookup 0x87e360 D 360 B (adapter)
alignas(16) char revstor_215_gGfdSpeechVoiceLookup[360] asm("gGfdSpeechVoiceLookup") =
    "VOICE_GFD_BARBARA\000\000\000VOICE_GFD_BMOBAR\000\000\000\000VOICE_GF"
    "D_BMYBARB\000\000\000VOICE_GFD_BMYTATT\000\000\000VOICE_GFD_CATALI"
    "NA\000\000VOICE_GFD_DENISE\000\000\000\000VOICE_GFD_HELENA\000\000\000\000VOIC"
    "E_GFD_KATIE\000\000\000\000\000VOICE_GFD_MICHELLE\000\000VOICE_GFD_MI"
    "LLIE\000\000\000\000VOICE_GFD_POL_ANN\000\000\000VOICE_GFD_WFYBURG\000\000\000"
    "VOICE_GFD_WFYCLOT\000\000\000VOICE_GFD_WMYAMMO\000\000\000VOICE_GF"
    "D_WMYBARB\000\000\000VOICE_GFD_WMYBELL\000\000\000VOICE_GFD_WMYCLO"
    "T\000\000\000VOICE_GFD_WMYPIZZ";
// gGfdSpeechVoiceToBankLookup 0x87e4c8 D 36 B (source-only)
alignas(16) unsigned char revstor_216_gGfdSpeechVoiceToBankLookup[36] asm("gGfdSpeechVoiceToBankLookup") = {
    155,1,156,1,157,1,158,1,159,1,160,1,161,1,162,1,
    163,1,164,1,165,1,166,1,167,1,168,1,169,1,170,1,
    171,1,172,1,
};
// gGngSpeechLookup 0x878860 D 23296 B (source-only)
alignas(16) char revstor_217_gGngSpeechLookup[23296] asm("gGngSpeechLookup") =
    "\000\000\006\000\000\000\005\000\000\000\004\000\000\000\003\000\031\000\035\000\377\377\377\377\011\000\014\000\024\000\027\000\021\000\024\000\021\000\023\000\015\000\017\000\377\377\377\377"
    "\026\000\031\000\022\000\025\000\022\000\025\000\017\000\022\000\017\000\022\000\377\377\377\377!\000$\000'\000*\000\035\000 \000 \000\"\000\033\000\036\000\377\377\377\377"
    "\377\377\377\377\377\377\377\377\000\000\002\000\007\000\012\000\016\000\021\000\012\000\016\000\012\000\013\000\014\000\015\000\000\000\003\000\002\000\004\000\004\000\006\000\003\000\004\000"
    "\002\000\005\000\377\377\377\377\377\377\377\377\000\000\002\000\377\377\377\377\032\000\035\000\027\000\032\000\031\000\034\000\031\000\034\000\030\000\033\000\003\000\005\000\002\000\003\000"
    "\003\000\003\000\000\000\002\000\003\000\004\000\377\377\377\377\007\000\017\000\006\000\024\000\005\000\016\000\004\000\020\000\036\0001\000\377\377\377\377\377\377\377\377\030\000%\000"
    "\025\000!\000\024\000\037\000\020\000\034\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377%\000.\000+\0007\000"
    "!\000*\000#\000.\000\037\000(\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\013\000\036\000\022\000\033\000\017\000\033\000\014\000\021\000\016\000\023\000"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\036\000'\000\033\000)\000\035\000*\000"
    "\035\000$\000\034\000)\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\020\000\025\000\025\000\030\000\017\000\022\000\021\000\024\000"
    "2\0005\000\377\377\377\377\377\377\377\377/\0002\000(\000+\000\377\377\377\377%\000&\000\377\377\377\377 \000#\000-\0000\0001\0004\000(\000+\000"
    "'\000*\000\377\377\377\377/\0002\000B\000D\0004\0007\0006\0008\0000\0004\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377&\000*\000"
    "$\000&\000#\000%\000\030\000\031\000\032\000\034\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\3771\0003\0002\0003\0003\0005\0000\0003\000/\0001\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\026\000\033\000\031\000\037\000\023\000\031\000\025\000\033\0006\000<\000\377\377\377\377\025\000\031\0003\000:\000,\0003\000(\000-\000'\000-\000\377\377\377\377"
    "$\000+\0001\0006\0005\000<\000,\0000\000+\0000\000\000\000\001\0003\000:\000E\000K\0008\000>\0009\000=\0005\0009\000\377\377\377\377"
    "\000\000\003\000\377\377\377\377\003\000\005\000+\0001\000'\000,\000&\000*\000\032\000\035\000\035\000#\000\004\000\007\000\011\000\015\000\014\000\020\000\005\000\011\000"
    "\006\000\013\000\377\377\377\377\377\377\377\377\377\377\377\377\000\000\004\0004\0009\0004\000:\0006\000<\0004\0009\0002\0008\000\006\000\012\000\004\000\007\000"
    "\004\000\007\000\003\000\006\000\005\000\011\000\000\000\001\000\034\000 \000 \000#\000\032\000\035\000\034\000\037\000=\000?\000\377\377\377\377\377\377\377\377;\000=\000"
    "4\0006\000.\0001\000.\0001\000\377\377\377\377,\000/\0007\000:\000\377\377\377\3771\0005\0001\0005\000\377\377\377\377;\000>\000L\000N\000"
    "?\000B\000>\000@\000:\000<\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\3772\0005\000-\0000\000+\000.\000\036\000 \000$\000&\000"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377:\000<\000;\000=\000=\000?\000"
    ":\000<\0009\000;\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377!\000%\000$\000(\000\036\000!\000 \000$\000"
    "@\000B\000\377\377\377\377\377\377\377\377>\000@\0007\0009\0002\0005\0002\0004\000\377\377\377\3770\0003\000;\000>\000=\000?\0006\000:\000"
    "6\000:\000\377\377\377\377?\000B\000O\000Q\000C\000F\000A\000C\000=\000?\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\3776\0008\000"
    "1\0002\000/\0001\000!\000#\000'\000)\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377=\000?\000>\000@\000@\000B\000=\000?\000<\000>\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "&\000+\000)\000.\000\"\000'\000%\000*\000C\000H\000\020\000\025\000\032\000\"\000A\000H\000:\000A\0006\000>\0005\0009\000\000\000\003\000"
    "4\000;\000?\000F\000@\000G\000;\000B\000;\000B\000\002\000\007\000C\000K\000R\000X\000G\000P\000D\000K\000@\000I\000\377\377\377\377"
    "\004\000\006\000\000\000\003\000\006\000\012\0009\000@\0003\000:\0002\0007\000$\000)\000*\0000\000\010\000\015\000\016\000\020\000\021\000\025\000\012\000\017\000"
    "\014\000\017\000\024\000\032\000\000\000\005\000\003\000\006\000\005\000\006\000@\000F\000A\000H\000C\000K\000@\000H\000?\000E\000\013\000\017\000\010\000\013\000"
    "\010\000\013\000\007\000\011\000\012\000\015\000\002\000\012\000,\0004\000/\000;\000(\0000\000+\0003\000I\000S\000\377\377\377\377\377\377\377\377I\000T\000"
    "B\000I\000?\000H\000:\000H\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377L\000S\000Y\000a\000"
    "Q\000Z\000L\000S\000J\000R\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377A\000L\000;\000E\0008\000@\000*\000/\0001\0008\000"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377G\000O\000I\000T\000L\000X\000"
    "I\000M\000F\000Q\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\3775\000<\000<\000C\0001\0009\0004\000<\000"
    "T\000Z\000\377\377\377\377\377\377\377\377U\000]\000J\000O\000I\000P\000I\000O\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377T\000[\000\377\377\377\377[\000`\000\377\377\377\377S\000X\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377M\000Q\000"
    "F\000L\000A\000F\0000\0003\0009\000?\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377P\000W\000U\000Z\000Y\000_\000N\000U\000R\000W\000\020\000\023\000\014\000\017\000\014\000\021\000\012\000\015\000\016\000\021\000\377\377\377\377"
    "=\000F\000D\000L\000:\000?\000=\000B\000[\000b\000-\0000\000U\000^\000^\000g\000P\000W\000Q\000W\000P\000W\000\377\377\377\377"
    "t\000\203\000}\000\205\000\201\000\213\000z\000\201\000\205\000\214\000\377\377\377\377\\\000c\000b\000g\000a\000e\000T\000Z\000Y\000`\000\024\000\026\000"
    "\377\377\377\377\377\377\377\377)\0006\000R\000X\000M\000T\000G\000M\0004\0006\000@\000B\000*\0002\000\021\000\025\000\026\000\033\000\020\000\023\000"
    "\020\000\022\000\377\377\377\377\377\377\377\377\377\377\377\377\032\000$\000X\000\\\000[\000_\000`\000g\000V\000Y\000X\000^\000\024\000\027\000\020\000\023\000"
    "\022\000\030\000\016\000\021\000\022\000\025\000\377\377\377\377G\000L\000M\000T\000@\000E\000C\000K\000c\000l\000\377\377\377\377\377\377\377\377n\000q\000"
    "\\\000_\000X\000Z\000X\000]\000\377\377\377\377\220\000\224\000\225\000\230\000\234\000\240\000\221\000\225\000\226\000\232\000\377\377\377\377m\000u\000n\000u\000"
    "o\000u\000b\000k\000j\000q\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377Y\000`\000[\000_\000S\000\\\000=\000B\000L\000O\000"
    "\377\377\377\377\032\000\035\000\037\000!\000\030\000\032\000\026\000\030\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377e\000n\000i\000m\000q\000z\000"
    "a\000c\000h\000n\000\030\000\032\000\024\000\025\000\031\000\033\000\022\000\024\000\026\000\030\000\377\377\377\377M\000S\000U\000W\000F\000I\000L\000P\000"
    "m\000p\000\377\377\377\377_\000f\000x\000}\000f\000j\000[\000_\000^\000b\000\377\377\377\377\243\000\247\000\261\000\265\000\261\000\265\000\245\000\251\000"
    "\252\000\256\000\377\377\377\377\177\000\203\000\377\377\377\377\177\000\204\000\377\377\377\377{\000~\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377a\000e\000"
    "e\000h\000c\000f\000I\000L\000W\000Y\000\377\377\377\377\"\000%\000&\000(\000\037\000!\000\035\000 \000F\000H\000\033\000\035\000\377\377\377\377"
    "\377\377\377\377z\000|\000w\000|\000\205\000\210\000m\000r\000x\000}\000\033\000\036\000\026\000\030\000\034\000\036\000\025\000\031\000\031\000\034\000'\000(\000"
    "T\000V\000X\000[\000J\000M\000Q\000T\000q\000t\000\377\377\377\377g\000i\000~\000\203\000k\000o\000`\000e\000c\000i\000\377\377\377\377"
    "\250\000\253\000\266\000\271\000\266\000\271\000\252\000\255\000\257\000\263\000\377\377\377\377\204\000\211\000~\000\201\000\205\000\211\000t\000y\000\177\000\203\000\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377f\000l\000i\000n\000g\000k\000M\000P\000Z\000\\\0003\0006\000\377\377\377\377\377\377\377\377\377\377\377\377"
    "!\000#\000\377\377\377\377\377\377\377\377\377\377\377\377%\000'\000}\000\201\000}\000\201\000\211\000\214\000s\000w\000~\000\201\000\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377W\000[\000\\\000c\000N\000Q\000U\000Z\000u\000y\000\377\377\377\377j\000n\000\204\000\215\000"
    "p\000t\000f\000m\000j\000n\000\377\377\377\377\254\000\263\000\272\000\301\000\272\000\301\000\256\000\264\000\264\000\273\000\032\000\033\000\212\000\221\000\202\000\211\000"
    "\212\000\222\000z\000~\000\204\000\211\000\377\377\377\377\007\000\012\000\377\377\377\3777\0009\000m\000r\000o\000u\000l\000o\000Q\000T\000]\000c\000"
    "7\000<\000&\000)\000)\000,\000\"\000&\000$\000(\000\377\377\377\377\377\377\377\377\377\377\377\377(\000)\000\202\000\207\000\202\000\210\000\215\000\224\000"
    "x\000\177\000\202\000\207\000\037\000#\000\031\000\035\000\037\000#\000\032\000\035\000\035\000!\000)\000.\000\\\000^\000d\000h\000R\000S\000[\000_\000"
    "z\000}\0001\0003\000o\000r\000\216\000\221\000u\000w\000n\000p\000o\000q\000\377\377\377\377\264\000\270\000\302\000\307\000\302\000\306\000\265\000\267\000"
    "\274\000\300\000\034\000\035\000\222\000\225\000\212\000\214\000\223\000\226\000\177\000\203\000\212\000\215\000\377\377\377\377\013\000\015\000\013\000\016\000:\000=\000s\000w\000"
    "v\000x\000p\000q\000U\000W\000d\000g\000=\000@\000*\000,\000-\000/\000'\000)\000)\000+\000\377\377\377\377\036\000 \000\023\000\026\000"
    "*\000,\000\210\000\212\000\211\000\214\000\225\000\230\000\200\000\203\000\210\000\213\000$\000%\000\036\000 \000$\000&\000\036\000 \000\"\000$\000/\0001\000"
    "_\000c\000i\000m\000T\000X\000`\000e\000~\000\201\000\377\377\377\377s\000v\000\222\000\226\000x\000|\000q\000s\000r\000t\000\377\377\377\377"
    "\271\000\274\000\310\000\314\000\307\000\312\000\270\000\273\000\301\000\304\000\377\377\377\377\226\000\231\000\215\000\220\000\227\000\232\000\204\000\207\000\216\000\221\000\377\377\377\377"
    "\377\377\377\377\377\377\377\377>\000@\000x\000{\000y\000|\000r\000u\000X\000Y\000h\000k\000A\000D\000-\000/\0000\0002\000*\000+\000"
    ",\000.\000\377\377\377\377\377\377\377\377\027\000\032\000\377\377\377\377\213\000\217\000\215\000\220\000\231\000\233\000\204\000\207\000\214\000\217\000&\000'\000!\000#\000"
    "'\000)\000!\000#\000%\000'\000\377\377\377\377d\000k\000n\000v\000Y\000_\000f\000m\000\202\000\211\0004\0007\000w\000z\000\227\000\237\000"
    "}\000\203\000t\000}\000u\000{\000\024\000\026\000\275\000\302\000\315\000\322\000\313\000\322\000\274\000\300\000\305\000\312\000\036\000 \000\232\000\236\000\221\000\225\000"
    "\233\000\243\000\210\000\216\000\222\000\227\000\027\000\034\000\016\000\021\000\017\000\022\000A\000D\000|\000\202\000}\000\204\000v\000z\000Z\000]\000l\000q\000"
    "E\000H\0000\0003\0003\0007\000\377\377\377\377/\0006\000I\000N\000!\000#\000\033\000\037\000-\0002\000\220\000\226\000\221\000\230\000\234\000\242\000"
    "\210\000\215\000\220\000\227\000(\000,\000$\000'\000*\0000\000$\000)\000(\000+\0002\0005\000l\000u\000w\000\205\000`\000h\000n\000v\000"
    "\212\000\230\000\377\377\377\377\377\377\377\377\240\000\253\000\204\000\217\000~\000\211\000|\000\211\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\237\000\251\000\226\000\243\000\244\000\255\000\217\000\226\000\230\000\236\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\203\000\215\000"
    "\205\000\220\000{\000\204\000^\000c\000r\000y\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\227\000\240\000\231\000\244\000\243\000\253\000\216\000\224\000\230\000\245\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "v\000{\000\212\000\216\000q\000u\000w\000|\000\237\000\243\000\377\377\377\377{\000\201\000\257\000\263\000\223\000\230\000\215\000\220\000\215\000\224\000\377\377\377\377"
    "\317\000\323\000\341\000\345\000\341\000\345\000\316\000\322\000\331\000\335\000\377\377\377\377\256\000\263\000\377\377\377\377\261\000\265\000\377\377\377\377\242\000\246\000\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\220\000\225\000\225\000\226\000\211\000\215\000f\000h\000}\000\201\000\377\377\377\3774\0008\0008\000;\000,\000.\000"
    "7\000;\000O\000R\000$\000&\000\377\377\377\377\377\377\377\377\243\000\250\000\250\000\254\000\260\000\264\000\230\000\235\000\251\000\256\000-\0000\000(\000-\000"
    "1\0003\000*\000.\000,\000/\000\377\377\377\377|\000\205\000\217\000\232\000v\000|\000}\000\203\000\244\000\252\000\377\377\377\377\377\377\377\377\264\000\276\000"
    "\231\000\243\000\221\000\232\000\225\000\244\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\264\000\275\000\250\000\264\000"
    "\266\000\277\000\231\000\242\000\247\000\255\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\226\000\243\000\227\000\243\000\216\000\230\000i\000o\000\202\000\211\000"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\251\000\263\000\255\000\273\000\265\000\275\000"
    "\236\000\252\000\257\000\274\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\206\000\211\000\233\000\236\000}\000\177\000\204\000\207\000"
    "\253\000\256\000\377\377\377\377\377\377\377\377\277\000\303\000\244\000\250\000\233\000\236\000\245\000\250\000\377\377\377\377\324\000\327\000\346\000\352\000\346\000\353\000\323\000\327\000"
    "\336\000\341\000\377\377\377\377\276\000\304\000\377\377\377\377\300\000\303\000\243\000\244\000\256\000\261\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\244\000\250\000"
    "\244\000\251\000\231\000\233\000p\000q\000\212\000\214\000\377\377\377\377\377\377\377\377<\000=\000\377\377\377\377<\000=\000\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\264\000\265\000\274\000\277\000\276\000\301\000\253\000\257\000\275\000\301\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\3770\0001\000\377\377\377\377"
    "\212\000\215\000\237\000\242\000\200\000\203\000\210\000\213\000\257\000\262\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\353\000\357\000\354\000\361\000\330\000\333\000\342\000\345\000\377\377\377\377\377\377\377\377\377\377\377\377\304\000\307\000\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\216\000\233\000\243\000\255\000\204\000\222\000\214\000\231\000\263\000\277\0008\000;\000\202\000\213\000\304\000\316\000"
    "\251\000\263\000\237\000\245\000\251\000\261\000\027\000\033\000\330\000\341\000\360\000\366\000\362\000\371\000\334\000\347\000\346\000\355\000\377\377\377\377\305\000\317\000\271\000\301\000"
    "\310\000\322\000\245\000\255\000\262\000\273\000\035\000!\000\022\000\027\000\023\000\026\000E\000K\000\251\000\261\000\252\000\262\000\234\000\242\000r\000w\000\215\000\224\000"
    "I\000O\000;\000@\000>\000D\0001\0005\000>\000B\000S\000[\000'\000/\000 \000%\0003\0008\000\266\000\275\000\300\000\310\000\302\000\306\000"
    "\260\000\271\000\302\000\312\0003\0006\0000\0005\0006\000;\0001\0006\0002\0006\0006\000<\000\234\000\243\000\256\000\271\000\223\000\226\000\232\000\242\000"
    "\300\000\311\000\377\377\377\377\377\377\377\377\317\000\330\000\264\000\272\000\246\000\257\000\262\000\277\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\320\000\331\000\302\000\314\000\323\000\334\000\256\000\266\000\274\000\301\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\262\000\277\000"
    "\263\000\271\000\243\000\251\000x\000~\000\225\000\233\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\276\000\306\000\311\000\324\000\307\000\320\000\272\000\303\000\313\000\326\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\244\000\257\000\272\000\311\000\227\000\236\000\243\000\252\000\312\000\325\000<\000=\000\214\000\220\000\331\000\337\000\273\000\302\000\260\000\267\000\377\377\377\377\377\377\377\377"
    "\365\000\372\000\013\001\017\001\014\001\023\001\373\000\005\001\000\001\007\001!\000#\000\332\000\342\000\315\000\321\000\335\000\346\000\267\000\277\000\302\000\307\000\377\377\377\377"
    "\377\377\377\377\027\000\030\000L\000P\000\300\000\306\000\272\000\300\000\252\000\261\000\177\000\203\000\377\377\377\377P\000S\000A\000E\000E\000K\0006\0009\000"
    "C\000F\000\\\000^\000\377\377\377\377&\000*\0009\000;\000\307\000\315\000\325\000\335\000\321\000\331\000\304\000\314\000\327\000\336\0007\000;\0006\0009\000"
    "<\000@\0007\0009\0007\000;\000\377\377\377\377\260\000\271\000\321\000\333\000\237\000\251\000\253\000\264\000\326\000\335\000>\000@\000\221\000\226\000\340\000\351\000"
    "\303\000\315\000\270\000\300\000\305\000\315\000\377\377\377\377\373\000\002\001\020\001\027\001\024\001\035\001\006\001\016\001\010\001\021\001$\000%\000\343\000\353\000\322\000\332\000"
    "\347\000\360\000\300\000\314\000\310\000\317\000%\000'\000\030\000\032\000\031\000\033\000Q\000U\000\307\000\320\000\301\000\312\000\262\000\267\000\204\000\211\000\234\000\243\000"
    "T\000V\000F\000K\000L\000Q\000:\000=\000G\000K\000_\000a\0000\0001\000+\000.\000@\000C\000\316\000\323\000\336\000\352\000\332\000\340\000"
    "\315\000\325\000\337\000\351\000<\000?\000:\000=\000A\000D\000:\000=\000<\000?\000=\000A\000\272\000\300\000\334\000\341\000\252\000\257\000\265\000\275\000"
    "\336\000\344\000\377\377\377\377\227\000\234\000\352\000\361\000\316\000\325\000\301\000\310\000\316\000\326\000\037\000!\000\003\001\010\001\030\001\035\001\036\001#\001\017\001\025\001"
    "\022\001\033\001&\000'\000\354\000\363\000\333\000\342\000\361\000\372\000\315\000\324\000\320\000\327\000(\000*\000\377\377\377\377\034\000\035\000V\000Z\000\321\000\327\000"
    "\313\000\322\000\270\000\272\000\212\000\215\000\244\000\254\000W\000Y\000L\000O\000R\000U\000>\000A\000L\000N\000\377\377\377\3772\0003\000/\0000\000"
    "D\000F\000\324\000\332\000\353\000\361\000\341\000\347\000\326\000\333\000\352\000\362\000@\000B\000>\000@\000E\000H\000>\000A\000@\000B\000B\000D\000"
    "\301\000\302\000\342\000\342\000\377\377\377\377\276\000\277\000\345\000\347\000\377\377\377\377\235\000\236\000\362\000\365\000\326\000\327\000\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\034\001\036\001\377\377\377\377\364\000\370\000\343\000\344\000\373\000\376\000\377\377\377\377\330\000\333\000\377\377\377\377"
    "\377\377\377\377\377\377\377\377[\000\\\000\377\377\377\377\323\000\324\000\273\000\275\000\216\000\216\000\255\000\255\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\362\000\362\000\377\377\377\377\334\000\335\000\363\000\364\000\377\377\377\377\377\377\377\377"
    "\377\377\377\377B\000B\000\377\377\377\377\377\377\377\377\303\000\306\000\343\000\347\000\260\000\267\000\300\000\306\000\350\000\355\000A\000B\000\237\000\242\000\366\000\367\000"
    "\330\000\333\000\311\000\315\000\327\000\332\000\377\377\377\377\011\001\015\001\036\001#\001$\001)\001\026\001\033\001\037\001\"\001(\000)\000\371\000\371\000\345\000\347\000"
    "\377\000\377\000\325\000\331\000\334\000\334\000\377\377\377\377\377\377\377\377\377\377\377\377]\000a\000\330\000\334\000\325\000\330\000\377\377\377\377\217\000\220\000\256\000\260\000"
    "Z\000]\000P\000S\000V\000Y\000B\000C\000O\000Q\000b\000f\0004\0006\0001\0002\000G\000H\000\333\000\337\000\363\000\366\000\350\000\354\000"
    "\336\000\341\000\365\000\367\000C\000F\000A\000E\000I\000J\000C\000C\000C\000F\000E\000H\000\307\000\312\000\350\000\355\000\270\000\273\000\307\000\314\000"
    "\356\000\363\000\377\377\377\377\377\377\377\377\376\000\002\001\341\000\345\000\323\000\325\000\342\000\346\000\377\377\377\377\036\001\"\0012\0016\0019\001@\001*\001-\001"
    "3\0019\001\377\377\377\377\377\000\004\001\377\377\377\377\004\001\010\001\377\377\377\377\343\000\346\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\344\000\350\000"
    "\340\000\344\000\300\000\304\000\225\000\227\000\265\000\271\000\377\377\377\377X\000[\000^\000`\000H\000J\000V\000Y\000g\000h\000\377\377\377\377\377\377\377\377"
    "\377\377\377\377\346\000\353\000\374\000\001\001\363\000\367\000\347\000\354\000\374\000\000\001J\000M\000H\000K\000M\000O\000F\000I\000K\000N\000\377\377\377\377"
    "\313\000\315\000\356\000\356\000\274\000\277\000\315\000\317\000\364\000\365\000\377\377\377\377\243\000\245\000\003\001\004\001\346\000\347\000\326\000\327\000\347\000\350\000\377\377\377\377"
    "#\001%\0017\0018\001A\001C\001.\001/\001:\001<\001\377\377\377\377\005\001\006\001\354\000\355\000\011\001\012\001\337\000\337\000\347\000\350\000\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\351\000\352\000\345\000\346\000\305\000\306\000\230\000\231\000\272\000\273\000^\000_\000\\\000]\000a\000b\000K\000L\000"
    "Z\000[\000\377\377\377\377\377\377\377\377\377\377\377\377I\000J\000\354\000\355\000\002\001\003\001\370\000\371\000\355\000\356\000\001\001\002\001N\000O\000L\000M\000"
    "P\000Q\000J\000K\000O\000O\000\377\377\377\377\316\000\324\000\357\000\361\000\377\377\377\377\377\377\377\377\366\000\370\000\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\3779\001:\001D\001G\0010\0013\001=\001@\001\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\325\000\335\000\362\000\373\000\300\000\310\000\320\000\325\000"
    "\371\000\377\000\377\377\377\377\377\377\377\377&\0012\001\011\001\021\001\376\000\002\001\014\001\026\001\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377)\0014\001\015\001\024\001+\0014\001\004\001\011\001\015\001\020\001\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\025\001\034\001"
    "\013\001\022\001\345\000\354\000\232\000\236\000\332\000\341\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\3777\000;\000\377\377\377\377"
    "\377\377\377\377\017\001\027\001#\001-\001\035\001&\001\020\001\031\001&\0011\001w\000{\000r\000t\000t\000x\000p\000r\000s\000u\000\377\377\377\377"
    "\336\000\340\000\374\000\376\000\311\000\312\000\326\000\330\000\000\001\001\001\377\377\377\377\377\377\377\3773\0014\001\022\001\023\001\003\001\004\001\027\001\030\001\377\377\377\377"
    "0\0011\001E\001F\001L\001M\001<\001>\001M\001O\001\377\377\377\3775\0016\001\025\001\026\0015\0016\001\012\001\013\001\021\001\022\001\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\035\001\036\001\377\377\377\377\355\000\357\000\237\000\240\000\342\000\343\000\377\377\377\377~\000\177\000\204\000\205\000w\000x\000"
    "\203\000\204\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\030\001\031\001.\001/\001'\001)\001\032\001\032\0012\0013\001|\000}\000u\000u\000"
    "y\000z\000s\000t\000v\000w\000\377\377\377\377\341\000\347\000\377\000\003\001\313\000\320\000\331\000\336\000\002\001\007\001\377\377\377\377\377\377\377\3775\001:\001"
    "\024\001\030\001\005\001\012\001\031\001\035\001\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\3777\001<\001\377\377\377\377"
    "7\001;\001\377\377\377\377\023\001\027\001\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\037\001%\001\023\001\030\001\360\000\364\000\241\000\244\000\344\000\345\000"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\032\001\037\0010\0015\001*\001.\001"
    "\033\001 \0014\0018\001~\000\177\000v\000x\000{\000~\000u\000x\000x\000z\000\377\377\377\377\350\000\352\000\004\001\007\001\321\000\324\000\337\000\340\000"
    "\010\001\011\001\377\377\377\377\246\000\247\000;\001<\001\031\001\032\001\013\001\014\001\036\001\037\001\377\377\377\3772\0015\001G\001J\001N\001R\001?\001@\001"
    "P\001R\001\377\377\377\377=\001@\001\027\001\030\001<\001=\001\014\001\015\001\030\001\031\001\377\377\377\377\377\377\377\377\377\377\377\377b\000d\000&\001&\001"
    "\031\001\033\001\365\000\366\000\377\377\377\377\346\000\347\000`\000a\000\200\000\201\000\206\000\207\000y\000z\000\205\000\206\000i\000j\000\377\377\377\3773\0004\000"
    "K\000L\000 \001!\0016\0018\001/\0010\001!\001#\0019\001;\001\200\000\200\000y\000z\000\177\000\200\000y\000z\000{\000|\000I\000J\000"
    "\353\000\360\000\010\001\023\001\325\000\336\000\341\000\346\000\012\001\031\001\377\377\377\377\377\377\377\377=\001G\001\033\001$\001\015\001\032\001 \001.\001\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377A\001L\001\377\377\377\377>\001G\001\377\377\377\377\032\001\036\001\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377'\0011\001\034\001'\001\367\000\376\000\245\000\252\000\350\000\360\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\"\001+\0019\001C\0011\001:\001$\001+\001<\001G\001\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\361\000\366\000\024\001\034\001\337\000\345\000\347\000\357\000\032\001$\001K\000N\000\256\000\267\000H\001O\001"
    "%\001,\001\033\001\037\001/\0017\001\377\377\377\377?\001D\001S\001Z\001_\001f\001K\001O\001]\001e\001\377\377\377\377M\001U\001\031\001 \001"
    "H\001Q\001\016\001\024\001\037\001%\001\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\3772\001=\001(\0011\001\377\000\006\001\253\000\256\000\361\000\365\000"
    "\377\377\377\377\202\000\211\000\210\000\217\000{\000\201\000\207\000\216\000t\000|\000<\000C\000\377\377\377\377\377\377\377\377,\0013\001D\001N\001;\001C\001"
    ",\0016\001H\001N\001\201\000\213\000{\000\177\000\201\000\210\000{\000\201\000}\000\204\000R\000Z\000\367\000\373\000\035\001!\001\346\000\350\000\360\000\365\000"
    "%\001'\001\377\377\377\377\377\377\377\377P\001R\001-\001/\001 \001#\0018\001;\001\377\377\377\377Q\001T\001g\001j\001u\001y\001c\001g\001"
    "z\001~\001\377\377\377\377V\001Y\001!\001#\001R\001U\001\025\001\027\001&\001(\001\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377>\001A\001"
    "2\0015\001\007\001\010\001\257\000\261\000\366\000\370\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\3774\0016\001O\001Q\001D\001F\0017\0019\001O\001Q\001\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\374\000\000\001\"\001&\001\351\000\354\000\366\000\372\000(\001*\001\377\377\377\377\377\377\377\377S\001U\0010\0012\001$\001'\001<\001?\001\377\377\377\377"
    "U\001X\001k\001n\001z\001~\001h\001k\001\177\001\203\001\377\377\377\377Z\001]\001$\001&\001V\001Y\001\030\001\032\001)\001+\001\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377B\001E\0016\0018\001\011\001\012\001\262\000\264\000\371\000\373\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\3777\0019\001R\001T\001G\001I\001:\001<\001R\001T\001\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\001\001\003\001\377\377\377\377\355\000\356\000\377\000\000\001\377\377\377\377\377\377\377\377\377\377\377\377Y\001Z\001"
    "7\0018\001(\001)\001@\001A\001\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377b\001c\001+\001,\001"
    "^\001_\001\033\001\034\0010\0011\001\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377F\001H\001=\001>\001\013\001\014\001\265\000\266\000\377\000\000\001"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377>\001?\001Y\001Z\001M\001M\001"
    "A\001B\001Y\001Z\001\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\004\001\016\001*\0016\001\357\000\364\000\001\001\011\001"
    "+\0013\001\377\377\377\377\377\377\377\377[\001d\0019\001C\001*\0012\001B\001N\001\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377d\001m\001-\0011\001`\001k\001\035\001(\0012\001;\001\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377I\001W\001"
    "?\001J\001\015\001\025\001\267\000\274\000\001\001\006\001\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377@\001E\001[\001f\001N\001W\001C\001G\001[\001f\001\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\017\001\023\0017\001;\001\365\000\371\000\012\001\016\0014\0019\001Q\000R\000\377\377\377\377e\001j\001D\001I\0013\0018\001O\001R\001\377\377\377\377"
    "Y\001]\001s\001x\001\205\001\212\001p\001u\001\211\001\215\001\377\377\377\377n\001s\0012\0017\001l\001p\001)\001,\001<\001B\001\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377X\001\\\001K\001P\001\026\001\032\001\275\000\300\000\007\001\013\001\377\377\377\377\212\000\215\000\224\000\226\000\202\000\204\000"
    "\217\000\221\000}\000~\000D\000F\000\377\377\377\377\377\377\377\377F\001J\001g\001l\001X\001\\\001H\001M\001g\001k\001\214\000\215\000\205\000\207\000"
    "\217\000\221\000\206\000\207\000\205\000\207\000\377\377\377\377\024\001\033\001<\001H\001\372\000\002\001\017\001\026\001:\001E\001\377\377\377\377\377\377\377\377k\001u\001"
    "J\001S\0019\001D\001S\001^\001\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377t\001z\0018\001B\001"
    "q\001|\001-\0018\001C\001G\001\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377]\001j\001Q\001[\001\033\001\"\001\301\000\307\000\014\001\024\001"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377K\001Q\001m\001y\001]\001i\001"
    "N\001Y\001l\001y\001\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\034\001%\001I\001T\001\003\001\013\001\027\001 \001"
    "F\001R\001\377\377\377\377\377\377\377\377v\001\177\001T\001]\001E\001N\001_\001b\001\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377{\001\203\001C\001M\001}\001\207\0019\001B\001H\001O\001\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377k\001s\001"
    "\\\001d\001#\001*\001\377\377\377\377\025\001\033\001\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377R\001\\\001z\001\202\001j\001t\001Z\001`\001z\001\204\001\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\206\000\211\000i\000p\000\377\377\377\377\231\000\236\000\377\377\377\377\377\377\377\377\254\000\256\000\220\000\222\000\212\000\214\000\212\000\214\000\377\377\377\377"
    "\313\000\316\000\335\000\340\000\335\000\340\000\312\000\315\000\325\000\330\000\377\377\377\377\252\000\255\000\244\000\247\000\256\000\260\000\227\000\230\000\237\000\241\000\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\216\000\217\000\221\000\224\000\205\000\210\000d\000e\000z\000|\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\241\000\242\000\245\000\247\000\254\000\257\000\225\000\227\000\246\000\250\000\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\312\000\320\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\300\000\304\000\034\000\036\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\"\000$\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377<\000?\000\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377'\001)\001\377\377\377\377\373\000\376\000"
    "\377\377\377\377O\000P\000\377\377\377\377V\001X\0013\0016\001\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377o\001r\001\177\001\204\001l\001o\001"
    "\204\001\210\001\377\377\377\377^\001a\001'\001*\001Z\001]\001\377\377\377\377,\001/\001\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "9\001<\001\377\377\377\377\377\377\377\377\374\000\376\000\377\377\377\377\377\377\377\377\220\000\223\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377:\001=\001U\001X\001J\001L\001=\001@\001U\001X\001\377\377\377\377\200\000\204\000\211\000\216\000\202\000\205\000\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\000\000\012\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\012\000\026\000\013\000\032\000\011\000\022\000\013\000\026\000\007\000\020\000\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\010\000\017\000\010\000\015\000\006\000\015\000\010\000\021\000\011\000\020\000\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\013\000\021\000\003\000\004\000\004\000\010\000\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\012\000\017\000\010\000\014\000\010\000\014\000\005\000\011\000\005\000\011\000\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\020\000\031\000\016\000\026\000\016\000\030\000"
    "\022\000\030\000\021\000\027\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\022\000\030\000\005\000\007\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\020\000\025\000\015\000\021\000\015\000\021\000\012\000\016\000"
    "\012\000\016\000\377\377\377\377\027\000 \000\033\000&\000\023\000\034\000\027\000\037\000\021\000\032\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\000\000\002\000\000\000\003\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\000\000\011\000\000\000\007\000\000\000\007\000\000\000\004\000\000\000\004\000\377\377\377\377\000\000\011\000\000\000\012\000\000\000\010\000\000\000\012\000\000\000\006\000\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\000\000\007\000\377\377\377\377\377\377\377\377\377\377\377\377\000\000\007\000\000\000\007\000\000\000\005\000\000\000\007\000\000\000\010\000\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\010\000\013\000\015\000\024\000\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\032\000\037\000\026\000\032\000\026\000\033\000\023\000\027\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\010\000\015\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\014\000\017\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\033\000\"\000\034\000$\000\030\000\034\000"
    "\023\000\027\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\016\000\023\000\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\026\000\031\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "<\000A\000G\000N\000H\000L\000C\000J\000C\000H\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\033\000\"\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\032\000\035\000#\000+\000\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377L\000O\000W\000Z\000V\000[\000S\000W\000Q\000V\000\010\000\012\000\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\013\000\020\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\016\000\021\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377*\000-\000\006\000\012\000\377\377\377\377\007\000\010\000\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\013\000\016\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\036\000\037\000,\0000\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\004\000\007\000P\000S\000[\000^\000\\\000_\000X\000[\000"
    "W\000\\\000\013\000\014\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\000\000\001\000\377\377\377\377\004\000\005\000\021\000\023\000\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\022\000\024\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377.\000/\000\013\000\015\000\007\000\011\000"
    "\011\000\013\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\017\000\022\000"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377 \000\"\0001\0004\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\010\000\012\000"
    "T\000W\000_\000b\000`\000c\000\\\000_\000]\000b\000\015\000\017\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\002\000\006\000"
    "\377\377\377\377\377\377\377\377\024\000\027\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\025\000\026\000\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\3770\0003\000\016\000\020\000\012\000\014\000\014\000\017\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\023\000\025\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377#\000&\0005\000<\000\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\013\000\015\000\\\000a\000g\000l\000h\000m\000d\000i\000i\000n\000\020\000\024\000\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\007\000\020\000\377\377\377\377\006\000\010\000\030\000\037\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\027\000\035\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\3774\0007\000\021\000\024\000\377\377\377\377\020\000\023\000\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\026\000\035\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377'\000'\000=\000D\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\016\000\020\000b\000f\000m\000p\000n\000r\000j\000m\000"
    "o\000t\000\025\000\026\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\021\000\023\000\377\377\377\377\011\000\012\000 \000\"\000\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\036\000$\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\3778\000:\000\025\000\027\000\015\000\016\000"
    "\024\000\026\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\036\000 \000"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377(\000*\000E\000M\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "g\000k\000q\000u\000s\000w\000n\000r\000u\000y\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377;\000?\000\030\000\032\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377!\000\"\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377+\000,\000\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\021\000\023\000q\000s\000z\000|\000~\000\200\000w\000y\000\200\000\204\000\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377D\000E\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377C\000F\000\377\377\377\377\032\001\034\001\375\000\377\000\362\000\365\000\002\001\004\001\377\377\377\377+\001/\001@\001D\001\377\377\377\3778\001;\001"
    "G\001L\001\377\377\377\377\034\001\036\001\003\001\005\001 \001\"\001\366\000\370\000\000\001\002\001\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\007\001\012\001"
    "\375\000\377\000\331\000\331\000\377\377\377\377\317\000\320\000\377\377\377\377p\000s\000u\000x\000g\000j\000w\000y\000\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\003\001\005\001\030\001\032\001\020\001\022\001\005\001\007\001\031\001\033\001g\000j\000d\000g\000j\000m\000d\000g\000f\000g\000\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377G\000J\000\250\000\255\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "6\001>\001K\001R\001S\001^\001A\001J\001S\001\\\001\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377k\000s\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377N\000T\000\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377l\000p\000v\000y\000x\000}\000s\000v\000z\000\177\000\027\000\031\000\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377#\000(\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "%\000)\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377@\000C\000\377\377\377\377\017\000\022\000\027\000\031\000\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377#\000&\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\270\000\273\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377E\001J\001[\001`\001g\001l\001P\001X\001"
    "f\001o\001\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\000\000\010\000\000\000\007\000\000\000\007\000\000\000\005\000\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\011\000\023\000"
    "\010\000\020\000\010\000\020\000\006\000\014\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\005\000\006\000\010\000\015\000\005\000\011\000\005\000\011\000\006\000\013\000"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\000\000\002\000\000\000\001\000\000\000\002\000\377\377\377\377\000\000\002\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377&\000.\000\"\000'\000 \000'\000\035\000$\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\3778\000A\000+\0003\000/\0005\000)\000/\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\037\000%\000"
    "\034\000#\000\034\000\"\000\022\000\027\000\024\000\031\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377(\0000\000*\0001\000+\0002\000%\000/\000*\000.\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377h\000i\000X\000Y\000\377\377\377\377\377\377\377\377\377\377\377\377"
    "\204\000\207\000\206\000\210\000\214\000\217\000\377\377\377\377\215\000\217\000\377\377\377\377d\000f\000h\000i\000f\000h\000[\000\\\000a\000c\000\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377N\000O\0007\0008\000C\000E\000\377\377\377\377\377\377\377\377\034\000\036\000\024\000\025\000"
    "\023\000\024\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377]\000^\000`\000b\000h\000j\000Z\000Z\000_\000a\000\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377j\000k\000"
    "Z\000[\000\377\377\377\377\377\377\377\377\377\377\377\377\210\000\213\000\211\000\213\000\377\377\377\377\202\000\206\000\377\377\377\377\377\377\377\377g\000i\000j\000k\000"
    "i\000k\000]\000_\000d\000f\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377U\000W\000P\000Q\0009\000:\000F\000H\000"
    "\377\377\377\377\026\000\031\000\377\377\377\377\026\000\027\000\025\000\025\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377_\000a\000c\000e\000k\000m\000"
    "[\000]\000b\000d\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377l\000m\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\214\000\217\000\217\000\221\000\224\000\227\000\214\000\220\000"
    "\377\377\377\377\377\377\377\377j\000l\000l\000m\000l\000n\000`\000a\000g\000i\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "X\000Z\000R\000R\000;\000<\000I\000K\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377b\000d\000f\000h\000n\000p\000^\000`\000e\000g\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377r\000s\000`\000b\000\377\377\377\377\377\377\377\377\377\377\377\377"
    "\225\000\231\000\231\000\235\000\241\000\244\000\377\377\377\377\233\000\237\000\377\377\377\377v\000x\000v\000w\000v\000x\000l\000m\000r\000t\000\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377]\000]\000C\000D\000P\000R\000\377\377\377\377\377\377\377\377\"\000%\000\033\000\034\000"
    "\031\000\032\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377o\000r\000n\000p\000{\000~\000d\000f\000o\000q\000\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377t\000u\000"
    "c\000e\000\377\377\377\377\377\377\377\377\377\377\377\377\232\000\236\000\236\000\242\000\377\377\377\377\226\000\232\000\377\377\377\377\377\377\377\377y\000{\000x\000{\000"
    "y\000{\000n\000p\000u\000w\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377`\000a\000^\000`\000E\000F\000S\000T\000"
    "\377\377\377\377\036\000!\000\377\377\377\377\035\000\036\000\033\000\034\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377s\000v\000q\000s\000\177\000\201\000"
    "g\000i\000r\000t\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377v\000w\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\237\000\242\000\250\000\253\000\251\000\254\000\240\000\244\000"
    "\377\377\377\377\377\377\377\377|\000~\000|\000}\000|\000~\000q\000s\000x\000z\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "b\000d\000a\000b\000G\000H\000U\000V\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377w\000y\000t\000v\000\202\000\204\000j\000l\000u\000w\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\370\000\375\000\334\000\340\000\316\000\322\000\333\000\341\000\377\377\377\377"
    "\031\001\035\001-\0011\0013\0018\001%\001)\001-\0012\001\377\377\377\377\372\000\376\000\350\000\353\000\000\001\003\001\332\000\336\000\335\000\342\000\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\335\000\343\000\331\000\337\000\276\000\277\000\221\000\224\000\261\000\264\000\377\377\377\377T\000W\000Z\000]\000D\000G\000"
    "R\000U\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\340\000\345\000\367\000\373\000\355\000\362\000\342\000\346\000\370\000\373\000G\000I\000F\000G\000"
    "K\000L\000D\000E\000G\000J\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\005\001\007\001"
    "\350\000\352\000\330\000\333\000\351\000\354\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\007\001\011\001\356\000\360\000"
    "\013\001\015\001\340\000\342\000\351\000\353\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\353\000\356\000\347\000\351\000\307\000\311\000\377\377\377\377\274\000\276\000"
    "\377\377\377\377^\000a\000c\000f\000M\000P\000\\\000_\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\356\000\360\000\004\001\006\001\372\000\374\000"
    "\357\000\361\000\003\001\005\001P\000S\000N\000P\000R\000U\000L\000N\000P\000S\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\010\001\012\001\353\000\355\000\334\000\336\000\355\000\360\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\012\001\014\001\361\000\363\000\016\001\020\001\343\000\345\000\354\000\356\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\357\000\362\000"
    "\352\000\354\000\312\000\314\000\377\377\377\377\277\000\301\000\377\377\377\377b\000e\000g\000j\000Q\000S\000`\000c\000\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\361\000\363\000\007\001\011\001\375\000\377\000\362\000\364\000\006\001\010\001T\000W\000Q\000R\000V\000Y\000O\000R\000T\000W\000\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\013\001\014\001\356\000\360\000\337\000\341\000\361\000\363\000\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\015\001\017\001\364\000\366\000\021\001\023\001\346\000\350\000\357\000\362\000\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\363\000\366\000\355\000\357\000\315\000\317\000\377\377\377\377\302\000\304\000\377\377\377\377f\000h\000k\000m\000T\000V\000"
    "d\000g\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\364\000\366\000\012\001\014\001\000\001\002\001\365\000\370\000\011\001\013\001X\000[\000S\000V\000"
    "Z\000\\\000S\000V\000X\000Z\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\015\001\020\001"
    "\361\000\363\000\342\000\345\000\364\000\367\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\020\001\022\001\367\000\371\000"
    "\024\001\026\001\351\000\354\000\363\000\366\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\367\000\372\000\360\000\361\000\320\000\321\000\377\377\377\377\305\000\306\000"
    "\377\377\377\377i\000k\000n\000p\000W\000Z\000h\000k\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\367\000\371\000\015\001\016\001\003\001\006\001"
    "\371\000\373\000\014\001\017\001\\\000_\000W\000X\000]\000^\000W\000X\000[\000\\\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\021\001\023\001\364\000\366\000\346\000\351\000\370\000\373\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\023\001\025\001\372\000\374\000\027\001\031\001\355\000\357\000\367\000\371\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\373\000\376\000"
    "\362\000\365\000\322\000\323\000\377\377\377\377\307\000\311\000\377\377\377\377\377\377\377\377\377\377\377\377[\000^\000l\000n\000\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\372\000\374\000\017\001\021\001\007\001\011\001\374\000\376\000\020\001\022\001`\000b\000Y\000\\\000_\000a\000Y\000[\000]\000_\000\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\024\001\026\001\367\000\371\000\352\000\355\000\374\000\376\000\377\377\377\377"
    "&\001*\001;\001?\001H\001K\0014\0017\001A\001F\001\377\377\377\377\026\001\030\001\375\000\377\000\032\001\034\001\360\000\362\000\372\000\374\000\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\000\002\001\366\000\371\000\324\000\325\000\377\377\377\377\312\000\313\000\377\377\377\377l\000o\000q\000t\000_\000b\000"
    "o\000r\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\375\000\377\000\022\001\024\001\012\001\014\001\377\000\001\001\023\001\025\001c\000f\000]\000`\000"
    "b\000e\000\\\000_\000`\000b\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\027\001\031\001"
    "\372\000\374\000\356\000\361\000\377\000\001\001\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\031\001\033\001\000\001\002\001"
    "\035\001\037\001\363\000\365\000\375\000\377\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\003\001\006\001\372\000\374\000\326\000\330\000\377\377\377\377\314\000\316\000"
    "\377\377\377\377\377\377\377\377\377\377\377\377c\000f\000s\000v\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\000\001\002\001\025\001\027\001\015\001\017\001"
    "\002\001\004\001\026\001\030\001\377\377\377\377a\000c\000f\000i\000`\000c\000c\000e\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\035\001\037\001\000\001\003\001\366\000\371\000\005\001\007\001\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\037\001\"\001\006\001\010\001#\001%\001\371\000\375\000\003\001\006\001\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\013\001\014\001"
    "\000\001\003\001\332\000\336\000\377\377\377\377\321\000\323\000\377\377\377\377t\000v\000y\000|\000k\000n\000z\000}\000\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\006\001\010\001\033\001\036\001\023\001\026\001\010\001\011\001\034\001\037\001k\000n\000h\000k\000n\000o\000h\000j\000h\000j\000\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377 \001\"\001\004\001\005\001\372\000\372\000\010\001\011\001\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377#\001%\001\011\001\012\001&\001'\001\376\000\000\001\007\001\011\001\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\015\001\020\001\004\001\006\001\337\000\341\000\377\377\377\377\324\000\326\000\377\377\377\377w\000z\000}\000\177\000o\000r\000"
    "~\000\177\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\011\001\013\001\037\001\037\001\027\001\031\001\012\001\014\001 \001\"\001o\000r\000l\000n\000"
    "p\000q\000k\000l\000k\000n\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377#\001%\001"
    "\006\001\010\001\373\000\375\000\012\001\013\001\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377&\001(\001\013\001\014\001"
    "(\001*\001\001\001\003\001\012\001\014\001\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\021\001\024\001\007\001\012\001\342\000\344\000\377\377\377\377\327\000\331\000"
    "\377\377\377\377{\000}\000\200\000\203\000s\000v\000\200\000\202\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\014\001\016\001 \001\"\001\032\001\034\001"
    "\015\001\017\001#\001%\001s\000v\000o\000q\000r\000s\000m\000o\000o\000r\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\"\000&\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "B\000F\000O\000R\000M\000P\000K\000N\000I\000L\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377#\000&\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377G\000K\000S\000V\000Q\000U\000O\000R\000M\000P\000\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377'\000)\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377X\000[\000c\000f\000d\000g\000`\000c\000"
    "c\000h\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\303\000\306\000\323\000\330\000\323\000\330\000\301\000\305\000\313\000\316\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\307\000\312\000\331\000\334\000\331\000\334\000\306\000\311\000\317\000\324\000\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\342\000\346\000\367\000\373\000\372\000\375\000\350\000\354\000"
    "\356\000\361\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\347\000\353\000\374\000\000\001\376\000\001\001\355\000\361\000\362\000\366\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\354\000\360\000\001\001\006\001\002\001\007\001\362\000\366\000\367\000\373\000\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\361\000\364\000\007\001\012\001\010\001\013\001\367\000\372\000"
    "\374\000\377\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\016\001\022\001$\001'\001*\001-\001\034\001\037\001#\001'\001\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\023\001\030\001(\001,\001.\0012\001 \001$\001(\001,\001\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377K\001P\001a\001f\001m\001t\001Y\001b\001"
    "p\001y\001\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377#\000'\000%\000*\000\035\000\"\000\030\000\034\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377(\000,\000+\0000\000#\000'\000\035\000!\000\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\214\000\216\000\220\000\223\000\207\000\213\000"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\222\000\224\000\230\000\233\000\377\377\377\377\223\000\225\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\243\000\247\000\245\000\250\000\233\000\237\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\254\000\260\000\255\000\260\000\377\377\377\377"
    "\245\000\251\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\"\000&\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\220\000\222\000\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\240\000\244\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\265\000\270\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\3779\000:\000\377\377\377\377/\0000\000"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\3771\0002\000.\000/\000"
    "4\0005\000/\0000\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\000\000\004\000\000\000\007\000\000\000\004\000\000\000\004\000\000\000\005\000"
    "\377\377\377\377\000\000\001\000\000\000\003\000\000\000\002\000\000\000\001\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\005\000\010\000\007\000\013\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377K\000Q";
// gGngSpeechVoiceLookup 0x8783e8 D 1040 B (adapter)
alignas(16) char revstor_218_gGngSpeechVoiceLookup[1040] asm("gGngSpeechVoiceLookup") =
    "VOICE_GNG_BALLAS1\000\000\000VOICE_GNG_BALLAS2\000\000\000VOICE_GN"
    "G_BALLAS3\000\000\000VOICE_GNG_BALLAS4\000\000\000VOICE_GNG_BALLAS"
    "5\000\000\000VOICE_GNG_BIG_BEAR\000\000VOICE_GNG_CESAR\000\000\000\000\000VOIC"
    "E_GNG_DNB1\000\000\000\000\000\000VOICE_GNG_DNB2\000\000\000\000\000\000VOICE_GNG_DN"
    "B3\000\000\000\000\000\000VOICE_GNG_DNB5\000\000\000\000\000\000VOICE_GNG_DWAINE\000\000\000\000"
    "VOICE_GNG_FAM1\000\000\000\000\000\000VOICE_GNG_FAM2\000\000\000\000\000\000VOICE_GN"
    "G_FAM3\000\000\000\000\000\000VOICE_GNG_FAM4\000\000\000\000\000\000VOICE_GNG_FAM5\000\000"
    "\000\000\000\000VOICE_GNG_JIZZY\000\000\000\000\000VOICE_GNG_LSV1\000\000\000\000\000\000VOIC"
    "E_GNG_LSV2\000\000\000\000\000\000VOICE_GNG_LSV3\000\000\000\000\000\000VOICE_GNG_LS"
    "V4\000\000\000\000\000\000VOICE_GNG_LSV5\000\000\000\000\000\000VOICE_GNG_MACCER\000\000\000\000"
    "VOICE_GNG_MAFBOSS\000\000\000VOICE_GNG_OGLOC\000\000\000\000\000VOICE_GN"
    "G_RYDER\000\000\000\000\000VOICE_GNG_SFR1\000\000\000\000\000\000VOICE_GNG_SFR2\000\000"
    "\000\000\000\000VOICE_GNG_SFR3\000\000\000\000\000\000VOICE_GNG_SFR4\000\000\000\000\000\000VOIC"
    "E_GNG_SFR5\000\000\000\000\000\000VOICE_GNG_SMOKE\000\000\000\000\000VOICE_GNG_ST"
    "RI1\000\000\000\000\000VOICE_GNG_STRI2\000\000\000\000\000VOICE_GNG_STRI4\000\000\000\000\000"
    "VOICE_GNG_STRI5\000\000\000\000\000VOICE_GNG_SWEET\000\000\000\000\000VOICE_GN"
    "G_TBONE\000\000\000\000\000VOICE_GNG_TORENO\000\000\000\000VOICE_GNG_TRUTH\000"
    "\000\000\000\000VOICE_GNG_VLA1\000\000\000\000\000\000VOICE_GNG_VLA2\000\000\000\000\000\000VOIC"
    "E_GNG_VLA3\000\000\000\000\000\000VOICE_GNG_VLA4\000\000\000\000\000\000VOICE_GNG_VL"
    "A5\000\000\000\000\000\000VOICE_GNG_VMAFF1\000\000\000\000VOICE_GNG_VMAFF2\000\000\000\000"
    "VOICE_GNG_VMAFF3\000\000\000\000VOICE_GNG_VMAFF4\000\000\000\000VOICE_GN"
    "G_VMAFF5\000\000\000\000VOICE_GNG_WOOZIE";
// gGngSpeechVoiceToBankLookup 0x8787f8 D 104 B (source-only)
alignas(16) unsigned char revstor_219_gGngSpeechVoiceToBankLookup[104] asm("gGngSpeechVoiceToBankLookup") = {
    126,2,127,2,128,2,129,2,130,2,131,2,132,2,133,2,
    134,2,135,2,136,2,137,2,138,2,139,2,140,2,141,2,
    142,2,143,2,144,2,145,2,146,2,147,2,148,2,149,2,
    150,2,151,2,152,2,153,2,154,2,155,2,156,2,157,2,
    158,2,159,2,160,2,161,2,162,2,163,2,164,2,165,2,
    166,2,167,2,168,2,169,2,170,2,171,2,172,2,173,2,
    174,2,175,2,176,2,177,2,
};
// gGxtString 0xca1338 B 1100 B (source-only)
alignas(16) unsigned char revstor_220_gGxtString[1100] asm("gGxtString");
// gGxtString2 0xca1784 B 1100 B (source-only)
alignas(16) unsigned char revstor_221_gGxtString2[1100] asm("gGxtString2");
// gHorZ 0xbc277c B 4 B (source-only)
alignas(16) unsigned char revstor_222_gHorZ[4] asm("gHorZ");
// gLightSurfProps 0x85fba4 D 12 B (source-only)
alignas(16) unsigned char revstor_223_gLightSurfProps[12] asm("gLightSurfProps") = {
    0,0,160,64,0,0,0,0,0,0,128,63,
};
// gPainLookup 0x8806ee D 264 B (source-only)
alignas(16) char revstor_224_gPainLookup[264] asm("gPainLookup") =
    "\000\000\015\000\377\377\377\377\377\377\377\377\016\000\030\000\377\377\377\377\377\377\377\377\031\000!\000\377\377\377\377\377\377\377\377\"\000'\000\377\377\377\377\377\377\377\377"
    "(\000?\000\377\377\377\377\377\377\377\377@\000N\000\377\377\377\377\377\377\377\377O\000V\000\377\377\377\377\377\377\377\377W\000d\000\377\377\377\377\377\377\377\377"
    "e\000y\000\377\377\377\377\377\377\377\377z\000\177\000\377\377\377\377\377\377\377\377\200\000\205\000\377\377\377\377\377\377\377\377\206\000\217\000\377\377\377\377\377\377\377\377"
    "\220\000\233\000\377\377\377\377\377\377\377\377\234\000\242\000\377\377\377\377\377\377\377\377\243\000\250\000\377\377\377\377\377\377\377\377\377\377\377\377\000\000\030\000\000\000\006\000"
    "\377\377\377\377\031\000#\000\007\000\022\000\377\377\377\377$\000-\000\023\000#\000\377\377\377\377.\000W\000$\000D\000\377\377\377\377X\000f\000E\000S\000"
    "\377\377\377\377g\000w\000T\000^\000\377\377\377\377x\000\202\000_\000d";
// gPainVoiceToBankLookup 0x8806e8 D 6 B (source-only)
alignas(16) char revstor_225_gPainVoiceToBankLookup[6] asm("gPainVoiceToBankLookup") =
    "\220\000\221\000\222";
// gPedClipDist 0xbbba28 B 4 B (source-only)
alignas(16) unsigned char revstor_226_gPedClipDist[4] asm("gPedClipDist");
// gPhoneInfo 0x990b00 B 4008 B (adapter)
alignas(16) unsigned char revstor_227_gPhoneInfo[4008] asm("gPhoneInfo");
// gPlySpeechLookup 0x876138 D 8880 B (source-only)
alignas(16) unsigned char revstor_228_gPlySpeechLookup[8880] asm("gPlySpeechLookup") = {
    0,0,2,0,0,0,1,0,0,0,1,0,0,0,1,0,
    7,0,9,0,6,0,9,0,8,0,12,0,8,0,11,0,
    8,0,11,0,10,0,13,0,8,0,11,0,9,0,14,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    7,0,10,0,8,0,10,0,8,0,15,0,8,0,15,0,
    3,0,4,0,2,0,3,0,2,0,4,0,2,0,4,0,
    14,0,16,0,14,0,15,0,18,0,20,0,16,0,18,0,
    16,0,18,0,17,0,18,0,16,0,20,0,19,0,20,0,
    255,255,255,255,255,255,255,255,0,0,2,0,0,0,1,0,
    15,0,17,0,15,0,16,0,21,0,22,0,21,0,22,0,
    5,0,7,0,4,0,6,0,255,255,255,255,255,255,255,255,
    17,0,24,0,16,0,22,0,21,0,29,0,19,0,27,0,
    19,0,27,0,19,0,29,0,21,0,26,0,21,0,28,0,
    255,255,255,255,255,255,255,255,3,0,9,0,2,0,6,0,
    255,255,255,255,255,255,255,255,23,0,26,0,23,0,25,0,
    8,0,14,0,7,0,14,0,5,0,15,0,5,0,14,0,
    53,0,62,0,47,0,55,0,56,0,65,0,51,0,60,0,
    48,0,60,0,50,0,60,0,49,0,61,0,47,0,62,0,
    255,255,255,255,255,255,255,255,10,0,24,0,7,0,21,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    15,0,23,0,15,0,23,0,16,0,25,0,15,0,24,0,
    73,0,80,0,65,0,71,0,74,0,83,0,69,0,76,0,
    67,0,78,0,67,0,77,0,69,0,80,0,71,0,84,0,
    255,255,255,255,255,255,255,255,25,0,31,0,22,0,28,0,
    23,0,26,0,21,0,25,0,36,0,42,0,33,0,37,0,
    24,0,29,0,24,0,29,0,26,0,32,0,25,0,30,0,
    81,0,86,0,72,0,77,0,84,0,91,0,77,0,83,0,
    79,0,86,0,78,0,85,0,81,0,85,0,85,0,92,0,
    255,255,255,255,255,255,255,255,32,0,36,0,29,0,32,0,
    27,0,30,0,26,0,29,0,43,0,45,0,38,0,41,0,
    30,0,37,0,30,0,36,0,33,0,38,0,31,0,35,0,
    89,0,97,0,79,0,86,0,94,0,103,0,86,0,95,0,
    89,0,93,0,87,0,91,0,89,0,93,0,95,0,99,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    32,0,38,0,31,0,36,0,48,0,56,0,43,0,50,0,
    38,0,45,0,37,0,41,0,39,0,47,0,36,0,43,0,
    98,0,104,0,87,0,94,0,104,0,111,0,96,0,102,0,
    99,0,109,0,96,0,107,0,103,0,116,0,115,0,132,0,
    255,255,255,255,255,255,255,255,37,0,42,0,33,0,38,0,
    39,0,45,0,37,0,43,0,57,0,62,0,51,0,56,0,
    46,0,50,0,42,0,46,0,63,0,70,0,59,0,65,0,
    129,0,136,0,118,0,124,0,141,0,147,0,128,0,133,0,
    142,0,153,0,138,0,148,0,166,0,173,0,185,0,193,0,
    255,255,255,255,255,255,255,255,43,0,49,0,39,0,44,0,
    60,0,64,0,57,0,61,0,80,0,83,0,72,0,75,0,
    51,0,55,0,47,0,51,0,71,0,79,0,66,0,73,0,
    137,0,141,0,125,0,129,0,148,0,153,0,134,0,138,0,
    154,0,163,0,149,0,157,0,174,0,185,0,255,255,255,255,
    255,255,255,255,255,255,255,255,50,0,56,0,45,0,50,0,
    65,0,72,0,62,0,68,0,84,0,93,0,76,0,84,0,
    56,0,61,0,52,0,57,0,80,0,85,0,74,0,78,0,
    142,0,146,0,130,0,134,0,154,0,160,0,139,0,144,0,
    164,0,172,0,158,0,167,0,186,0,195,0,194,0,202,0,
    255,255,255,255,255,255,255,255,57,0,61,0,51,0,54,0,
    73,0,77,0,69,0,73,0,94,0,97,0,85,0,88,0,
    62,0,66,0,58,0,62,0,255,255,255,255,255,255,255,255,
    147,0,152,0,135,0,139,0,255,255,255,255,255,255,255,255,
    173,0,177,0,168,0,171,0,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    78,0,81,0,74,0,77,0,255,255,255,255,255,255,255,255,
    67,0,71,0,63,0,67,0,92,0,96,0,84,0,88,0,
    153,0,158,0,140,0,145,0,165,0,171,0,149,0,154,0,
    178,0,186,0,172,0,179,0,206,0,214,0,212,0,221,0,
    255,255,255,255,255,255,255,255,67,0,71,0,59,0,63,0,
    82,0,87,0,78,0,84,0,103,0,108,0,93,0,98,0,
    72,0,75,0,68,0,71,0,255,255,255,255,255,255,255,255,
    159,0,164,0,146,0,151,0,172,0,175,0,155,0,158,0,
    187,0,192,0,180,0,184,0,215,0,219,0,222,0,226,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    88,0,93,0,85,0,87,0,109,0,114,0,99,0,104,0,
    76,0,81,0,72,0,77,0,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    193,0,197,0,185,0,189,0,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    94,0,100,0,88,0,92,0,255,255,255,255,255,255,255,255,
    82,0,86,0,78,0,81,0,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    198,0,202,0,190,0,192,0,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    101,0,106,0,93,0,97,0,255,255,255,255,255,255,255,255,
    87,0,92,0,82,0,87,0,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    253,0,1,1,237,0,241,0,255,255,255,255,255,255,255,255,
    0,0,3,0,0,0,4,0,255,255,255,255,255,255,255,255,
    151,0,156,0,140,0,146,0,255,255,255,255,255,255,255,255,
    93,0,97,0,88,0,92,0,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    2,1,5,1,242,0,245,0,255,255,255,255,255,255,255,255,
    4,0,7,0,5,0,7,0,255,255,255,255,255,255,255,255,
    157,0,161,0,147,0,152,0,255,255,255,255,255,255,255,255,
    98,0,102,0,93,0,96,0,97,0,101,0,89,0,92,0,
    227,0,232,0,209,0,214,0,229,0,231,0,204,0,206,0,
    41,1,46,1,18,1,23,1,32,1,39,1,30,1,35,1,
    255,255,255,255,255,255,255,255,72,0,76,0,64,0,67,0,
    165,0,169,0,154,0,158,0,166,0,170,0,159,0,162,0,
    103,0,109,0,97,0,106,0,102,0,117,0,93,0,108,0,
    233,0,240,0,215,0,221,0,232,0,239,0,207,0,214,0,
    47,1,60,1,24,1,32,1,40,1,52,1,36,1,47,1,
    255,255,255,255,255,255,255,255,77,0,84,0,68,0,75,0,
    170,0,175,0,159,0,162,0,171,0,176,0,163,0,168,0,
    110,0,116,0,107,0,113,0,118,0,130,0,109,0,120,0,
    241,0,248,0,222,0,226,0,240,0,244,0,215,0,219,0,
    61,1,68,1,33,1,39,1,53,1,66,1,48,1,61,1,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    176,0,181,0,163,0,170,0,177,0,181,0,169,0,173,0,
    117,0,120,0,114,0,116,0,131,0,135,0,121,0,124,0,
    249,0,254,0,227,0,232,0,245,0,250,0,220,0,223,0,
    69,1,72,1,40,1,43,1,67,1,70,1,62,1,65,1,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    121,0,123,0,117,0,119,0,136,0,139,0,125,0,127,0,
    255,0,2,1,233,0,236,0,251,0,254,0,224,0,226,0,
    73,1,76,1,44,1,47,1,71,1,73,1,66,1,69,1,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    124,0,127,0,120,0,123,0,146,0,150,0,133,0,137,0,
    20,1,25,1,252,0,0,1,14,1,18,1,240,0,243,0,
    97,1,102,1,68,1,72,1,94,1,96,1,89,1,92,1,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    193,0,198,0,180,0,184,0,196,0,200,0,187,0,191,0,
    255,255,255,255,255,255,255,255,48,0,57,0,44,0,53,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,117,0,121,0,133,0,137,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,58,0,62,0,54,0,58,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,122,0,127,0,138,0,143,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,86,0,91,0,79,0,83,0,
    255,255,255,255,255,255,255,255,161,0,164,0,145,0,148,0,
    255,255,255,255,255,255,255,255,196,0,205,0,203,0,211,0,
    255,255,255,255,255,255,255,255,62,0,66,0,55,0,58,0,
    255,255,255,255,255,255,255,255,98,0,102,0,89,0,92,0,
    255,255,255,255,255,255,255,255,140,0,145,0,128,0,132,0,
    14,1,19,1,246,0,251,0,8,1,13,1,235,0,239,0,
    91,1,96,1,62,1,67,1,90,1,93,1,85,1,88,1,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    188,0,192,0,176,0,179,0,191,0,195,0,182,0,186,0,
    255,255,255,255,255,255,255,255,151,0,156,0,138,0,144,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,137,1,143,1,138,1,143,1,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    0,0,2,0,0,0,1,0,0,0,1,0,0,0,2,0,
    0,0,2,0,0,0,4,0,0,0,2,0,0,0,1,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    0,0,1,0,0,0,2,0,0,0,2,0,0,0,2,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    3,0,4,0,2,0,3,0,2,0,4,0,3,0,5,0,
    3,0,5,0,5,0,7,0,3,0,4,0,2,0,5,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    2,0,4,0,3,0,5,0,3,0,4,0,3,0,5,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    5,0,6,0,4,0,5,0,5,0,7,0,6,0,7,0,
    6,0,7,0,8,0,9,0,5,0,7,0,6,0,8,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    5,0,6,0,6,0,7,0,5,0,7,0,6,0,7,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    10,0,11,0,10,0,11,0,13,0,14,0,12,0,13,0,
    12,0,13,0,14,0,15,0,12,0,13,0,15,0,16,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    11,0,12,0,11,0,12,0,16,0,17,0,16,0,17,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    12,0,13,0,12,0,13,0,15,0,17,0,14,0,15,0,
    14,0,15,0,16,0,16,0,14,0,15,0,17,0,18,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    13,0,14,0,13,0,14,0,18,0,20,0,18,0,20,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    25,0,28,0,23,0,24,0,30,0,32,0,28,0,29,0,
    28,0,30,0,30,0,32,0,27,0,30,0,29,0,31,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    29,0,33,0,25,0,28,0,33,0,37,0,30,0,34,0,
    31,0,33,0,33,0,36,0,31,0,34,0,32,0,34,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    34,0,35,0,29,0,30,0,38,0,40,0,35,0,36,0,
    34,0,36,0,37,0,39,0,35,0,36,0,35,0,36,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    36,0,40,0,31,0,35,0,41,0,45,0,37,0,40,0,
    37,0,39,0,40,0,42,0,37,0,39,0,37,0,39,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    41,0,46,0,36,0,41,0,46,0,50,0,41,0,46,0,
    40,0,43,0,43,0,45,0,43,0,45,0,42,0,43,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    47,0,52,0,42,0,46,0,51,0,55,0,47,0,50,0,
    44,0,47,0,46,0,49,0,46,0,48,0,44,0,46,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    63,0,65,0,56,0,58,0,66,0,68,0,61,0,63,0,
    61,0,63,0,61,0,63,0,62,0,63,0,63,0,67,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    18,0,20,0,17,0,18,0,27,0,29,0,26,0,26,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    66,0,69,0,59,0,61,0,69,0,70,0,64,0,65,0,
    64,0,66,0,64,0,66,0,64,0,66,0,68,0,68,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    21,0,22,0,19,0,20,0,30,0,32,0,27,0,29,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    70,0,72,0,62,0,64,0,71,0,73,0,66,0,68,0,
    255,255,255,255,255,255,255,255,67,0,68,0,69,0,70,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,33,0,35,0,30,0,32,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    87,0,88,0,78,0,78,0,92,0,93,0,84,0,85,0,
    87,0,88,0,86,0,86,0,86,0,88,0,93,0,94,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    31,0,31,0,30,0,30,0,46,0,47,0,42,0,42,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    105,0,108,0,95,0,98,0,112,0,116,0,103,0,106,0,
    110,0,114,0,108,0,112,0,128,0,130,0,144,0,148,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    46,0,48,0,44,0,45,0,63,0,65,0,57,0,58,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    109,0,112,0,99,0,102,0,117,0,121,0,107,0,111,0,
    115,0,119,0,113,0,117,0,131,0,133,0,149,0,153,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    49,0,51,0,46,0,48,0,66,0,68,0,59,0,60,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    113,0,118,0,103,0,108,0,122,0,129,0,112,0,118,0,
    120,0,129,0,118,0,127,0,134,0,140,0,154,0,159,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    52,0,53,0,49,0,51,0,69,0,70,0,61,0,62,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    119,0,126,0,109,0,115,0,130,0,137,0,119,0,125,0,
    130,0,139,0,128,0,136,0,141,0,146,0,160,0,165,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    54,0,57,0,52,0,54,0,71,0,74,0,63,0,66,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    127,0,128,0,116,0,117,0,138,0,140,0,126,0,127,0,
    140,0,141,0,137,0,137,0,153,0,155,0,172,0,174,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    58,0,59,0,55,0,56,0,77,0,79,0,70,0,71,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    165,0,168,0,152,0,154,0,176,0,178,0,159,0,160,0,
    203,0,206,0,193,0,195,0,220,0,222,0,227,0,229,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    107,0,109,0,98,0,98,0,115,0,115,0,105,0,107,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    169,0,171,0,155,0,157,0,179,0,181,0,161,0,163,0,
    207,0,209,0,196,0,198,0,223,0,226,0,230,0,232,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    110,0,111,0,99,0,101,0,116,0,117,0,108,0,110,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    172,0,178,0,158,0,164,0,182,0,186,0,164,0,167,0,
    210,0,217,0,199,0,205,0,227,0,233,0,233,0,238,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    112,0,117,0,102,0,106,0,118,0,122,0,111,0,115,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    179,0,187,0,165,0,172,0,187,0,191,0,168,0,172,0,
    218,0,220,0,206,0,208,0,234,0,240,0,239,0,246,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    118,0,123,0,107,0,113,0,123,0,128,0,116,0,119,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    188,0,190,0,173,0,175,0,192,0,194,0,173,0,174,0,
    221,0,224,0,209,0,211,0,241,0,243,0,247,0,250,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    124,0,124,0,114,0,115,0,129,0,130,0,120,0,121,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    191,0,197,0,176,0,182,0,195,0,199,0,175,0,179,0,
    225,0,229,0,212,0,216,0,244,0,249,0,251,0,252,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    125,0,129,0,116,0,120,0,131,0,136,0,122,0,127,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    198,0,204,0,183,0,189,0,200,0,203,0,180,0,183,0,
    230,0,234,0,217,0,221,0,250,0,254,0,253,0,254,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    130,0,134,0,121,0,125,0,137,0,143,0,128,0,134,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    205,0,206,0,190,0,192,0,204,0,207,0,184,0,186,0,
    235,0,237,0,222,0,223,0,255,0,1,1,255,0,1,1,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    135,0,137,0,126,0,127,0,144,0,148,0,135,0,139,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    207,0,210,0,193,0,195,0,208,0,210,0,187,0,188,0,
    238,0,241,0,224,0,227,0,2,1,5,1,2,1,5,1,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    138,0,140,0,128,0,130,0,149,0,151,0,140,0,143,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    211,0,214,0,196,0,198,0,211,0,213,0,189,0,191,0,
    242,0,243,0,228,0,228,0,6,1,8,1,6,1,7,1,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    141,0,143,0,131,0,132,0,152,0,155,0,144,0,146,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    215,0,218,0,199,0,201,0,214,0,217,0,192,0,194,0,
    244,0,247,0,229,0,231,0,9,1,11,1,8,1,10,1,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    144,0,146,0,133,0,135,0,156,0,157,0,147,0,149,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    219,0,220,0,202,0,203,0,218,0,220,0,195,0,196,0,
    248,0,250,0,232,0,234,0,15,1,17,1,14,1,15,1,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    147,0,148,0,136,0,137,0,158,0,159,0,150,0,151,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    221,0,222,0,204,0,205,0,221,0,222,0,197,0,198,0,
    255,255,255,255,255,255,255,255,18,1,20,1,16,1,17,1,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,160,0,160,0,152,0,153,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    223,0,224,0,206,0,207,0,223,0,224,0,199,0,200,0,
    251,0,252,0,235,0,236,0,21,1,23,1,18,1,20,1,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    149,0,150,0,138,0,139,0,161,0,162,0,154,0,156,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    225,0,226,0,208,0,208,0,225,0,228,0,201,0,203,0,
    38,1,40,1,16,1,17,1,24,1,26,1,21,1,23,1,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    162,0,164,0,153,0,153,0,163,0,165,0,157,0,158,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    3,1,7,1,237,0,240,0,255,0,3,1,227,0,231,0,
    77,1,80,1,48,1,51,1,81,1,83,1,77,1,80,1,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    182,0,187,0,171,0,175,0,182,0,185,0,174,0,177,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    8,1,13,1,241,0,245,0,4,1,7,1,232,0,234,0,
    81,1,90,1,52,1,61,1,84,1,89,1,81,1,84,1,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,186,0,190,0,178,0,181,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    26,1,28,1,1,1,2,1,19,1,22,1,244,0,246,0,
    103,1,104,1,73,1,74,1,131,1,133,1,130,1,132,1,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    199,0,200,0,185,0,186,0,201,0,202,0,192,0,195,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    29,1,32,1,3,1,6,1,23,1,25,1,247,0,249,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    33,1,36,1,7,1,10,1,26,1,28,1,250,0,252,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    94,0,98,0,92,0,95,0,94,0,102,0,100,0,114,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    6,1,9,1,246,0,249,0,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    10,1,11,1,250,0,251,0,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    12,1,14,1,252,0,253,0,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    15,1,16,1,254,0,255,0,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    17,1,19,1,0,1,0,1,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    20,1,22,1,1,1,2,1,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    23,1,24,1,3,1,4,1,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    25,1,26,1,5,1,5,1,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    27,1,28,1,6,1,7,1,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    29,1,31,1,8,1,9,1,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    32,1,34,1,10,1,12,1,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    35,1,37,1,13,1,15,1,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,40,0,42,0,40,0,41,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,147,0,149,0,166,0,168,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,75,0,75,0,67,0,67,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,150,0,152,0,169,0,171,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,76,0,76,0,68,0,69,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,156,0,160,0,175,0,179,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,161,0,165,0,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,12,1,14,1,11,1,13,1,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,27,1,28,1,24,1,26,1,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,29,1,31,1,27,1,29,1,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,74,1,80,1,70,1,76,1,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,97,1,100,1,93,1,96,1,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,101,1,104,1,97,1,99,1,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,105,1,108,1,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,109,1,112,1,103,1,107,1,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,113,1,113,1,108,1,110,1,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,114,1,114,1,111,1,111,1,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,115,1,115,1,112,1,112,1,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,116,1,117,1,113,1,113,1,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,118,1,119,1,114,1,115,1,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,120,1,121,1,116,1,116,1,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,122,1,122,1,117,1,118,1,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,123,1,123,1,119,1,120,1,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,124,1,124,1,121,1,122,1,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,125,1,125,1,123,1,124,1,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,126,1,126,1,125,1,126,1,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,127,1,127,1,127,1,127,1,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,128,1,130,1,128,1,129,1,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,134,1,136,1,133,1,137,1,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,180,0,184,0,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,100,1,102,1,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
};
// gPlySpeechVoiceLookup 0x875f80 D 400 B (adapter)
alignas(16) char revstor_229_gPlySpeechVoiceLookup[400] asm("gPlySpeechVoiceLookup") =
    "VOICE_PLY_AG\000\000\000\000\000\000\000\000VOICE_PLY_AG2\000\000\000\000\000\000\000VOICE_PL"
    "Y_AR\000\000\000\000\000\000\000\000VOICE_PLY_AR2\000\000\000\000\000\000\000VOICE_PLY_CD\000\000\000\000"
    "\000\000\000\000VOICE_PLY_CD2\000\000\000\000\000\000\000VOICE_PLY_CF\000\000\000\000\000\000\000\000VOIC"
    "E_PLY_CF2\000\000\000\000\000\000\000VOICE_PLY_CG\000\000\000\000\000\000\000\000VOICE_PLY_CG"
    "2\000\000\000\000\000\000\000VOICE_PLY_CR\000\000\000\000\000\000\000\000VOICE_PLY_CR2\000\000\000\000\000\000\000"
    "VOICE_PLY_PG\000\000\000\000\000\000\000\000VOICE_PLY_PG2\000\000\000\000\000\000\000VOICE_PL"
    "Y_PR\000\000\000\000\000\000\000\000VOICE_PLY_PR2\000\000\000\000\000\000\000VOICE_PLY_WG\000\000\000\000"
    "\000\000\000\000VOICE_PLY_WG2\000\000\000\000\000\000\000VOICE_PLY_WR\000\000\000\000\000\000\000\000VOIC"
    "E_PLY_WR2";
// gPlySpeechVoiceToBankLookup 0x876110 D 40 B (source-only)
alignas(16) unsigned char revstor_230_gPlySpeechVoiceToBankLookup[40] asm("gPlySpeechVoiceToBankLookup") = {
    178,2,179,2,180,2,181,2,182,2,183,2,184,2,185,2,
    186,2,187,2,188,2,189,2,190,2,191,2,192,2,193,2,
    194,2,195,2,196,2,197,2,
};
// gRadarTextures 0xc21090 B 1152 B (source-only)
alignas(16) unsigned char revstor_231_gRadarTextures[1152] asm("gRadarTextures");
// gRadioAdverts 0x882348 D 8 B (source-only)
alignas(16) char revstor_232_gRadioAdverts[8] asm("gRadioAdverts") =
    "B\000\000\000\206";
// gRadioDJBanterBC 0x8823b0 D 96 B (source-only)
alignas(16) char revstor_233_gRadioDJBanterBC[96] asm("gRadioDJBanterBC") =
    "\202\007\000\000\202\007\000\000\271\000\000\000\271\000\000\000;\001\000\000;\001\000\000\326\001\000\000\326\001\000\000\377\002\000\000\377\002\000\000\262\003\000\000\262\003\000\000"
    "%\004\000\000%\004\000\000\275\004\000\000\275\004\000\000P\005\000\000P\005\000\000\322\005\000\000\322\005\000\000s\006\000\000s\006\000\000\202\007\000\000\202\007";
// gRadioDJBanterBO 0x882410 D 96 B (source-only)
alignas(16) char revstor_234_gRadioDJBanterBO[96] asm("gRadioDJBanterBO") =
    "\202\007\000\000\202\007\000\000\272\000\000\000\273\000\000\000<\001\000\000=\001\000\000\327\001\000\000\330\001\000\000\000\003\000\000\001\003\000\000\263\003\000\000\264\003\000\000"
    "&\004\000\000'\004\000\000\276\004\000\000\277\004\000\000Q\005\000\000R\005\000\000\323\005\000\000\324\005\000\000t\006\000\000u\006\000\000\202\007\000\000\202\007";
// gRadioDJBanterGN 0x882470 D 96 B (source-only)
alignas(16) char revstor_235_gRadioDJBanterGN[96] asm("gRadioDJBanterGN") =
    "\000\000\000\000&\000\000\000\274\000\000\000\315\000\000\000>\001\000\000S\001\000\000\331\001\000\000\344\001\000\000\002\003\000\000\"\003\000\000\265\003\000\000\313\003\000\000"
    "(\004\000\0009\004\000\000\300\004\000\000\316\004\000\000S\005\000\000`\005\000\000\325\005\000\000\352\005\000\000v\006\000\000\220\006\000\000\202\007\000\000\202\007";
// gRadioDJBanterTE 0x882530 D 96 B (source-only)
alignas(16) char revstor_236_gRadioDJBanterTE[96] asm("gRadioDJBanterTE") =
    "\202\007\000\000\202\007\000\000\316\000\000\000\317\000\000\000\202\007\000\000\202\007\000\000\350\001\000\000\351\001\000\000%\003\000\000&\003\000\000\314\003\000\000\316\003\000\000"
    ">\004\000\000?\004\000\000\323\004\000\000\324\004\000\000d\005\000\000d\005\000\000\357\005\000\000\360\005\000\000\226\006\000\000\227\006\000\000\202\007\000\000\202\007";
// gRadioDJBanterTM 0x882590 D 96 B (source-only)
alignas(16) char revstor_237_gRadioDJBanterTM[96] asm("gRadioDJBanterTM") =
    "\202\007\000\000\202\007\000\000\320\000\000\000\321\000\000\000Y\001\000\000Z\001\000\000\352\001\000\000\354\001\000\000'\003\000\000)\003\000\000\317\003\000\000\321\003\000\000"
    "@\004\000\000A\004\000\000\325\004\000\000\326\004\000\000e\005\000\000f\005\000\000\361\005\000\000\362\005\000\000\230\006\000\000\231\006\000\000\202\007\000\000\202\007";
// gRadioDJBanterTN 0x8825f0 D 96 B (source-only)
alignas(16) char revstor_238_gRadioDJBanterTN[96] asm("gRadioDJBanterTN") =
    "'\000\000\000;\000\000\000\322\000\000\000\323\000\000\000[\001\000\000\\\001\000\000\355\001\000\000\357\001\000\000*\003\000\000+\003\000\000\322\003\000\000\324\003\000\000"
    "B\004\000\000C\004\000\000\327\004\000\000\330\004\000\000g\005\000\000h\005\000\000\363\005\000\000\364\005\000\000\232\006\000\000\233\006\000\000\202\007\000\000\202\007";
// gRadioDJBanterWF 0x882710 D 96 B (source-only)
alignas(16) char revstor_239_gRadioDJBanterWF[96] asm("gRadioDJBanterWF") =
    "\202\007\000\000\202\007\000\000\324\000\000\000\326\000\000\000]\001\000\000^\001\000\000\360\001\000\000\361\001\000\000,\003\000\000.\003\000\000\202\007\000\000\202\007\000\000"
    "D\004\000\000E\004\000\000\331\004\000\000\332\004\000\000i\005\000\000j\005\000\000\365\005\000\000\366\005\000\000\234\006\000\000\236\006\000\000\202\007\000\000\202\007";
// gRadioDJBanterWR 0x882650 D 96 B (source-only)
alignas(16) char revstor_240_gRadioDJBanterWR[96] asm("gRadioDJBanterWR") =
    "\202\007\000\000\202\007\000\000\327\000\000\000\331\000\000\000_\001\000\000a\001\000\000\362\001\000\000\363\001\000\000/\003\000\0000\003\000\000\202\007\000\000\202\007\000\000"
    "F\004\000\000I\004\000\000\333\004\000\000\335\004\000\000k\005\000\000l\005\000\000\367\005\000\000\371\005\000\000\237\006\000\000\240\006\000\000\202\007\000\000\202\007";
// gRadioIdents 0x882770 D 96 B (source-only)
alignas(16) char revstor_241_gRadioIdents[96] asm("gRadioIdents") =
    "\202\007\000\000\202\007\000\000\334\000\000\000\346\000\000\000d\001\000\000l\001\000\000\366\001\000\000\000\002\000\0003\003\000\000:\003\000\000\202\007\000\000\202\007\000\000"
    "L\004\000\000V\004\000\000\340\004\000\000\352\004\000\000o\005\000\000v\005\000\000\374\005\000\000\005\006\000\000\242\006\000\000\251\006\000\000\035\007\000\000$\007";
// gRadioMusicIntros 0x882dd0 D 2976 B (source-only)
alignas(16) char revstor_242_gRadioMusicIntros[2976] asm("gRadioMusicIntros") =
    "=\000\000\000=\000\000\000@\000\000\000@\000\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\350\000\000\000\352\000\000\000\357\000\000\000\361\000\000\000\366\000\000\000\370\000\000\000\375\000\000\000\377\000\000\000\004\001\000\000\006\001\000\000"
    "\013\001\000\000\015\001\000\000\022\001\000\000\024\001\000\000\031\001\000\000\033\001\000\000 \001\000\000\"\001\000\000'\001\000\000)\001\000\000.\001\000\0000\001\000\000"
    "5\001\000\0007\001\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000n\001\000\000p\001\000\000u\001\000\000w\001\000\000|\001\000\000~\001\000\000\203\001\000\000\205\001\000\000"
    "\212\001\000\000\214\001\000\000\221\001\000\000\223\001\000\000\230\001\000\000\232\001\000\000\237\001\000\000\241\001\000\000\246\001\000\000\250\001\000\000\255\001\000\000\257\001\000\000"
    "\264\001\000\000\266\001\000\000\273\001\000\000\275\001\000\000\302\001\000\000\304\001\000\000\311\001\000\000\313\001\000\000\320\001\000\000\322\001\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\002\002\000\000\004\002\000\000\011\002\000\000\013\002\000\000\020\002\000\000\022\002\000\000"
    "\027\002\000\000\031\002\000\000\036\002\000\000 \002\000\000$\002\000\000&\002\000\000+\002\000\000-\002\000\0002\002\000\0002\002\000\0005\002\000\0007\002\000\000"
    ";\002\000\000=\002\000\000B\002\000\000D\002\000\000I\002\000\000K\002\000\000P\002\000\000R\002\000\000W\002\000\000Y\002\000\000^\002\000\000`\002\000\000"
    "e\002\000\000g\002\000\000l\002\000\000n\002\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000<\003\000\000>\003\000\000C\003\000\000E\003\000\000"
    "J\003\000\000L\003\000\000Q\003\000\000S\003\000\000X\003\000\000Z\003\000\000_\003\000\000a\003\000\000f\003\000\000h\003\000\000m\003\000\000o\003\000\000"
    "t\003\000\000v\003\000\000{\003\000\000}\003\000\000\202\003\000\000\204\003\000\000\211\003\000\000\213\003\000\000\220\003\000\000\222\003\000\000\227\003\000\000\231\003\000\000"
    "\236\003\000\000\240\003\000\000\245\003\000\000\247\003\000\000\254\003\000\000\256\003\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\326\003\000\000\327\003\000\000"
    "\333\003\000\000\334\003\000\000\340\003\000\000\341\003\000\000\345\003\000\000\346\003\000\000\352\003\000\000\353\003\000\000\357\003\000\000\360\003\000\000\364\003\000\000\365\003\000\000"
    "\371\003\000\000\372\003\000\000\376\003\000\000\377\003\000\000\003\004\000\000\004\004\000\000\010\004\000\000\011\004\000\000\015\004\000\000\016\004\000\000\022\004\000\000\023\004\000\000"
    "\027\004\000\000\030\004\000\000\034\004\000\000\035\004\000\000!\004\000\000\"\004\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "X\004\000\000Z\004\000\000_\004\000\000a\004\000\000f\004\000\000h\004\000\000m\004\000\000o\004\000\000t\004\000\000v\004\000\000{\004\000\000}\004\000\000"
    "\201\004\000\000\203\004\000\000\207\004\000\000\211\004\000\000\215\004\000\000\216\004\000\000\222\004\000\000\224\004\000\000\231\004\000\000\233\004\000\000\240\004\000\000\242\004\000\000"
    "\247\004\000\000\250\004\000\000\254\004\000\000\256\004\000\000\263\004\000\000\264\004\000\000\271\004\000\000\271\004\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\354\004\000\000\356\004\000\000\363\004\000\000\365\004\000\000\372\004\000\000\374\004\000\000\001\005\000\000\003\005\000\000\010\005\000\000\012\005\000\000"
    "\017\005\000\000\021\005\000\000\026\005\000\000\030\005\000\000\035\005\000\000\037\005\000\000$\005\000\000&\005\000\000+\005\000\000-\005\000\0002\005\000\0004\005\000\000"
    "9\005\000\000;\005\000\000@\005\000\000B\005\000\000G\005\000\000I\005\000\000N\005\000\000N\005\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000x\005\000\000z\005\000\000\177\005\000\000\201\005\000\000\206\005\000\000\210\005\000\000\215\005\000\000\217\005\000\000"
    "\224\005\000\000\226\005\000\000\233\005\000\000\235\005\000\000\242\005\000\000\244\005\000\000\251\005\000\000\253\005\000\000\260\005\000\000\262\005\000\000\267\005\000\000\271\005\000\000"
    "\276\005\000\000\300\005\000\000\305\005\000\000\307\005\000\000\314\005\000\000\316\005\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\007\006\000\000\011\006\000\000\016\006\000\000\020\006\000\000\025\006\000\000\027\006\000\000"
    "\034\006\000\000\036\006\000\000#\006\000\000%\006\000\000*\006\000\000,\006\000\0001\006\000\0003\006\000\0008\006\000\000:\006\000\000?\006\000\000A\006\000\000"
    "F\006\000\000H\006\000\000M\006\000\000O\006\000\000T\006\000\000U\006\000\000Z\006\000\000\\\006\000\000a\006\000\000c\006\000\000h\006\000\000j\006\000\000"
    "n\006\000\000p\006\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\253\006\000\000\255\006\000\000\262\006\000\000\264\006\000\000"
    "\271\006\000\000\273\006\000\000\300\006\000\000\302\006\000\000\307\006\000\000\311\006\000\000\316\006\000\000\320\006\000\000\325\006\000\000\327\006\000\000\333\006\000\000\335\006\000\000"
    "\342\006\000\000\344\006\000\000\351\006\000\000\353\006\000\000\360\006\000\000\362\006\000\000\367\006\000\000\370\006\000\000\374\006\000\000\374\006\000\000\377\006\000\000\001\007\000\000"
    "\005\007\000\000\007\007\000\000\014\007\000\000\016\007\000\000\022\007\000\000\024\007\000\000\027\007\000\000\031\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000&\007\000\000&\007\000\000"
    ")\007\000\000)\007\000\000,\007\000\000,\007\000\000/\007\000\000/\007\000\0002\007\000\0002\007\000\0005\007\000\0005\007\000\0008\007\000\0008\007\000\000"
    ";\007\000\000;\007\000\000>\007\000\000>\007\000\000A\007\000\000A\007\000\000D\007\000\000D\007\000\000G\007\000\000G\007\000\000J\007\000\000J\007\000\000"
    "M\007\000\000M\007\000\000P\007\000\000P\007\000\000S\007\000\000S\007\000\000V\007\000\000V\007\000\000Y\007\000\000Y\007\000\000\\\007\000\000\\\007\000\000"
    "_\007\000\000_\007\000\000b\007\000\000b\007\000\000e\007\000\000e\007\000\000h\007\000\000h\007\000\000k\007\000\000k\007\000\000n\007\000\000n\007\000\000"
    "q\007\000\000q\007\000\000t\007\000\000t\007\000\000w\007\000\000w\007\000\000z\007\000\000z\007\000\000}\007\000\000}\007\000\000\200\007\000\000\200\007";
// gRadioMusicOutros 0x883970 D 2976 B (source-only)
alignas(16) char revstor_243_gRadioMusicOutros[2976] asm("gRadioMusicOutros") =
    ">\000\000\000>\000\000\000A\000\000\000A\000\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\353\000\000\000\355\000\000\000\362\000\000\000\364\000\000\000\371\000\000\000\373\000\000\000\000\001\000\000\002\001\000\000\007\001\000\000\011\001\000\000"
    "\016\001\000\000\020\001\000\000\025\001\000\000\027\001\000\000\034\001\000\000\036\001\000\000#\001\000\000%\001\000\000*\001\000\000,\001\000\0001\001\000\0003\001\000\000"
    "8\001\000\000:\001\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000q\001\000\000s\001\000\000x\001\000\000z\001\000\000\177\001\000\000\201\001\000\000\206\001\000\000\210\001\000\000"
    "\215\001\000\000\217\001\000\000\224\001\000\000\226\001\000\000\233\001\000\000\235\001\000\000\242\001\000\000\244\001\000\000\251\001\000\000\253\001\000\000\260\001\000\000\262\001\000\000"
    "\267\001\000\000\271\001\000\000\276\001\000\000\300\001\000\000\305\001\000\000\307\001\000\000\314\001\000\000\316\001\000\000\323\001\000\000\325\001\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\005\002\000\000\007\002\000\000\014\002\000\000\016\002\000\000\023\002\000\000\025\002\000\000"
    "\032\002\000\000\034\002\000\000!\002\000\000\"\002\000\000'\002\000\000)\002\000\000.\002\000\0000\002\000\0003\002\000\0003\002\000\0008\002\000\0009\002\000\000"
    ">\002\000\000@\002\000\000E\002\000\000G\002\000\000L\002\000\000N\002\000\000S\002\000\000U\002\000\000Z\002\000\000\\\002\000\000a\002\000\000c\002\000\000"
    "h\002\000\000j\002\000\000o\002\000\000q\002\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000?\003\000\000A\003\000\000F\003\000\000H\003\000\000"
    "M\003\000\000O\003\000\000T\003\000\000V\003\000\000[\003\000\000]\003\000\000b\003\000\000d\003\000\000i\003\000\000k\003\000\000p\003\000\000r\003\000\000"
    "w\003\000\000y\003\000\000~\003\000\000\200\003\000\000\205\003\000\000\207\003\000\000\214\003\000\000\216\003\000\000\223\003\000\000\225\003\000\000\232\003\000\000\234\003\000\000"
    "\241\003\000\000\243\003\000\000\250\003\000\000\252\003\000\000\257\003\000\000\261\003\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\330\003\000\000\331\003\000\000"
    "\335\003\000\000\336\003\000\000\342\003\000\000\343\003\000\000\347\003\000\000\350\003\000\000\354\003\000\000\355\003\000\000\361\003\000\000\362\003\000\000\366\003\000\000\367\003\000\000"
    "\373\003\000\000\374\003\000\000\000\004\000\000\001\004\000\000\005\004\000\000\006\004\000\000\012\004\000\000\013\004\000\000\017\004\000\000\020\004\000\000\024\004\000\000\025\004\000\000"
    "\031\004\000\000\032\004\000\000\036\004\000\000\037\004\000\000#\004\000\000$\004\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "[\004\000\000]\004\000\000b\004\000\000d\004\000\000i\004\000\000k\004\000\000p\004\000\000r\004\000\000w\004\000\000y\004\000\000~\004\000\000\177\004\000\000"
    "\204\004\000\000\205\004\000\000\212\004\000\000\213\004\000\000\217\004\000\000\220\004\000\000\225\004\000\000\227\004\000\000\234\004\000\000\236\004\000\000\243\004\000\000\245\004\000\000"
    "\251\004\000\000\252\004\000\000\257\004\000\000\261\004\000\000\265\004\000\000\267\004\000\000\272\004\000\000\274\004\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\357\004\000\000\361\004\000\000\366\004\000\000\370\004\000\000\375\004\000\000\377\004\000\000\004\005\000\000\006\005\000\000\013\005\000\000\015\005\000\000"
    "\022\005\000\000\024\005\000\000\031\005\000\000\033\005\000\000 \005\000\000\"\005\000\000'\005\000\000)\005\000\000.\005\000\0000\005\000\0005\005\000\0007\005\000\000"
    "<\005\000\000>\005\000\000C\005\000\000E\005\000\000J\005\000\000L\005\000\000O\005\000\000O\005\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000{\005\000\000}\005\000\000\202\005\000\000\204\005\000\000\211\005\000\000\213\005\000\000\220\005\000\000\222\005\000\000"
    "\227\005\000\000\231\005\000\000\236\005\000\000\240\005\000\000\245\005\000\000\247\005\000\000\254\005\000\000\256\005\000\000\263\005\000\000\265\005\000\000\272\005\000\000\274\005\000\000"
    "\301\005\000\000\303\005\000\000\310\005\000\000\312\005\000\000\317\005\000\000\321\005\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\012\006\000\000\014\006\000\000\021\006\000\000\023\006\000\000\030\006\000\000\032\006\000\000"
    "\037\006\000\000!\006\000\000&\006\000\000(\006\000\000-\006\000\000/\006\000\0004\006\000\0006\006\000\000;\006\000\000=\006\000\000B\006\000\000D\006\000\000"
    "I\006\000\000K\006\000\000P\006\000\000R\006\000\000V\006\000\000X\006\000\000]\006\000\000_\006\000\000d\006\000\000f\006\000\000k\006\000\000l\006\000\000"
    "q\006\000\000r\006\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\256\006\000\000\260\006\000\000\265\006\000\000\267\006\000\000"
    "\274\006\000\000\276\006\000\000\303\006\000\000\305\006\000\000\312\006\000\000\314\006\000\000\321\006\000\000\323\006\000\000\330\006\000\000\331\006\000\000\336\006\000\000\340\006\000\000"
    "\345\006\000\000\347\006\000\000\354\006\000\000\356\006\000\000\363\006\000\000\365\006\000\000\371\006\000\000\372\006\000\000\375\006\000\000\375\006\000\000\002\007\000\000\003\007\000\000"
    "\010\007\000\000\012\007\000\000\017\007\000\000\020\007\000\000\025\007\000\000\025\007\000\000\032\007\000\000\034\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000'\007\000\000'\007\000\000"
    "*\007\000\000*\007\000\000-\007\000\000-\007\000\0000\007\000\0000\007\000\0003\007\000\0003\007\000\0006\007\000\0006\007\000\0009\007\000\0009\007\000\000"
    "<\007\000\000<\007\000\000?\007\000\000?\007\000\000B\007\000\000B\007\000\000E\007\000\000E\007\000\000H\007\000\000H\007\000\000K\007\000\000K\007\000\000"
    "N\007\000\000N\007\000\000Q\007\000\000Q\007\000\000T\007\000\000T\007\000\000W\007\000\000W\007\000\000Z\007\000\000Z\007\000\000]\007\000\000]\007\000\000"
    "`\007\000\000`\007\000\000c\007\000\000c\007\000\000f\007\000\000f\007\000\000i\007\000\000i\007\000\000l\007\000\000l\007\000\000o\007\000\000o\007\000\000"
    "r\007\000\000r\007\000\000u\007\000\000u\007\000\000x\007\000\000x\007\000\000{\007\000\000{\007\000\000~\007\000\000~\007\000\000\201\007\000\000\201\007";
// gRadioMusicTracks 0x882800 D 1488 B (source-only)
alignas(16) char revstor_244_gRadioMusicTracks[1488] asm("gRadioMusicTracks") =
    "<\000\000\000?\000\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\347\000\000\000\356\000\000\000\365\000\000\000\374\000\000\000\003\001\000\000"
    "\012\001\000\000\021\001\000\000\030\001\000\000\037\001\000\000&\001\000\000-\001\000\0004\001\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000m\001\000\000t\001\000\000{\001\000\000\202\001\000\000\211\001\000\000\220\001\000\000\227\001\000\000\236\001\000\000\245\001\000\000\254\001\000\000"
    "\263\001\000\000\272\001\000\000\301\001\000\000\310\001\000\000\317\001\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\001\002\000\000\010\002\000\000\017\002\000\000"
    "\026\002\000\000\035\002\000\000#\002\000\000*\002\000\0001\002\000\0004\002\000\000:\002\000\000A\002\000\000H\002\000\000O\002\000\000V\002\000\000]\002\000\000"
    "d\002\000\000k\002\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000;\003\000\000B\003\000\000I\003\000\000P\003\000\000W\003\000\000^\003\000\000e\003\000\000l\003\000\000"
    "s\003\000\000z\003\000\000\201\003\000\000\210\003\000\000\217\003\000\000\226\003\000\000\235\003\000\000\244\003\000\000\253\003\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\325\003\000\000"
    "\332\003\000\000\337\003\000\000\344\003\000\000\351\003\000\000\356\003\000\000\363\003\000\000\370\003\000\000\375\003\000\000\002\004\000\000\007\004\000\000\014\004\000\000\021\004\000\000"
    "\026\004\000\000\033\004\000\000 \004\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000W\004\000\000^\004\000\000e\004\000\000l\004\000\000s\004\000\000z\004\000\000"
    "\200\004\000\000\206\004\000\000\214\004\000\000\221\004\000\000\230\004\000\000\237\004\000\000\246\004\000\000\253\004\000\000\262\004\000\000\270\004\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\353\004\000\000\362\004\000\000\371\004\000\000\000\005\000\000\007\005\000\000\016\005\000\000\025\005\000\000\034\005\000\000#\005\000\000*\005\000\0001\005\000\000"
    "8\005\000\000?\005\000\000F\005\000\000M\005\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000w\005\000\000~\005\000\000\205\005\000\000\214\005\000\000"
    "\223\005\000\000\232\005\000\000\241\005\000\000\250\005\000\000\257\005\000\000\266\005\000\000\275\005\000\000\304\005\000\000\313\005\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\202\007\000\000\006\006\000\000\015\006\000\000\024\006\000\000\033\006\000\000\"\006\000\000)\006\000\0000\006\000\0007\006\000\000>\006\000\000"
    "E\006\000\000L\006\000\000S\006\000\000Y\006\000\000`\006\000\000g\006\000\000m\006\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\252\006\000\000\261\006\000\000"
    "\270\006\000\000\277\006\000\000\306\006\000\000\315\006\000\000\324\006\000\000\332\006\000\000\341\006\000\000\350\006\000\000\357\006\000\000\366\006\000\000\373\006\000\000\376\006\000\000"
    "\004\007\000\000\013\007\000\000\021\007\000\000\026\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000"
    "\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000\202\007\000\000%\007\000\000(\007\000\000+\007\000\000.\007\000\0001\007\000\0004\007\000\0007\007\000\000"
    ":\007\000\000=\007\000\000@\007\000\000C\007\000\000F\007\000\000I\007\000\000L\007\000\000O\007\000\000R\007\000\000U\007\000\000X\007\000\000[\007\000\000"
    "^\007\000\000a\007\000\000d\007\000\000g\007\000\000j\007\000\000m\007\000\000p\007\000\000s\007\000\000v\007\000\000y\007\000\000|\007\000\000\177\007";
// gRadioNumMusicTracksPerStation 0x8827d0 D 48 B (source-only)
alignas(16) char revstor_245_gRadioNumMusicTracksPerStation[48] asm("gRadioNumMusicTracksPerStation") =
    "\002\000\000\000\014\000\000\000\017\000\000\000\021\000\000\000\021\000\000\000\020\000\000\000\020\000\000\000\017\000\000\000\015\000\000\000\020\000\000\000\022\000\000\000\037";
// gRadiusScalarForLengthToVehicle 0x885c3c D 4 B (source-only)
alignas(16) unsigned char revstor_246_gRadiusScalarForLengthToVehicle[4] asm("gRadiusScalarForLengthToVehicle") = {
    16,122,150,62,
};
// gScriptBanksLookup 0x867bd4 D 120 B (adapter)
alignas(16) char revstor_247_gScriptBanksLookup[120] asm("gScriptBanksLookup") =
    "`\001\000\0006\001\000\000(\001\000\000#\001\000\000\362\000\000\000#\001\000\000\336\000\000\000\321\000\000\000#\001\000\000\247\000\000\000\243\000\000\000\240\000\000\000"
    "\011\001\000\0000\001\000\000\236\000\000\000#\001\000\000#\001\000\000$\001\000\000\253\000\000\000\306\000\000\000\342\000\000\000%\001\000\000?\001\000\000Y\001\000\000"
    "_\001\000\000\012\001\000\000\267\000\000\000\231\000\000\000*\001\000\000S\001";
// gSpecialPedVoiceLookup 0x880b7a D 270 B (source-only)
alignas(16) char revstor_248_gSpecialPedVoiceLookup[270] asm("gSpecialPedVoiceLookup") =
    "\005\000\004\000\001\000\005\000\004\000\001\000\005\000\004\000\001\000\010\000\004\000\001\000\010\000\004\000\001\000\010\000\004\000\001\000\006\000\004\000\001\000\006\000\004\000\001\000"
    "\006\000\004\000\001\000\000\000\004\000\001\000\000\000\004\000\001\000\000\000\004\000\001\000\007\000\004\000\001\000\007\000\004\000\001\000\007\000\004\000\001\000\011\000\004\000\001\000"
    "\011\000\004\000\001\000\011\000\004\000\001\000\377\377\377\377\000\000\377\377\377\377\000\000\377\377\377\377\000\000\027\000\003\000\000\000\377\377\377\377\000\000 \000\001\000\000\000"
    "\377\377\377\377\000\000 \000\003\000\000\000\031\000\003\000\000\000\032\000\003\000\000\000\032\000\003\000\000\000\006\000\003\000\000\000(\000\003\000\000\000&\000\003\000\000\000"
    "\377\377\377\377\000\000 \000\003\000\000\000\377\377\377\377\000\000\377\377\377\377\000\000\013\000\003\000\000\000\377\377\377\377\000\000%\000\003\000\000\000\004\000\004\000\001\000"
    "\005\000\003\000\000\000\005\000\003\000\000\000\021\000\003\000\000\000'\000\003\000\000\0003\000\003";
// gSpecialPedVoiceNameLookup 0x8807f6 D 900 B (source-only)
alignas(16) char revstor_249_gSpecialPedVoiceNameLookup[900] asm("gSpecialPedVoiceNameLookup") =
    "GANGRL1\000\000\000\000\000\000\000\000\000\000\000\000\000GANGRL2\000\000\000\000\000\000\000\000\000\000\000\000\000GANGRL3\000"
    "\000\000\000\000\000\000\000\000\000\000\000\000MECGRL1\000\000\000\000\000\000\000\000\000\000\000\000\000MECGRL2\000\000\000\000\000\000\000\000\000"
    "\000\000\000\000MECGRL3\000\000\000\000\000\000\000\000\000\000\000\000\000GUNGRL1\000\000\000\000\000\000\000\000\000\000\000\000\000GUNG"
    "RL2\000\000\000\000\000\000\000\000\000\000\000\000\000GUNGRL3\000\000\000\000\000\000\000\000\000\000\000\000\000COPGRL1\000\000\000\000\000"
    "\000\000\000\000\000\000\000\000COPGRL2\000\000\000\000\000\000\000\000\000\000\000\000\000COPGRL3\000\000\000\000\000\000\000\000\000\000\000\000\000"
    "NURGRL1\000\000\000\000\000\000\000\000\000\000\000\000\000NURGRL2\000\000\000\000\000\000\000\000\000\000\000\000\000NURGRL3\000"
    "\000\000\000\000\000\000\000\000\000\000\000\000CROGRL1\000\000\000\000\000\000\000\000\000\000\000\000\000CROGRL2\000\000\000\000\000\000\000\000\000"
    "\000\000\000\000CROGRL3\000\000\000\000\000\000\000\000\000\000\000\000\000maddogg\000\000\000\000\000\000\000\000\000\000\000\000\000jani"
    "tor\000\000\000\000\000\000\000\000\000\000\000\000\000paul\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000macca\000\000\000\000\000\000\000"
    "\000\000\000\000\000\000\000\000claude\000\000\000\000\000\000\000\000\000\000\000\000\000\000pulaski\000\000\000\000\000\000\000\000\000\000\000\000\000"
    "sindaco\000\000\000\000\000\000\000\000\000\000\000\000\000smoke\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000ogloc\000\000\000"
    "\000\000\000\000\000\000\000\000\000\000\000\000ryder\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000ryder2\000\000\000\000\000\000\000\000\000\000"
    "\000\000\000\000cesar\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000truth\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000tbon"
    "e\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000tenpen\000\000\000\000\000\000\000\000\000\000\000\000\000\000smokev\000\000\000\000\000\000"
    "\000\000\000\000\000\000\000\000rose\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000hern\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
    "dwayne\000\000\000\000\000\000\000\000\000\000\000\000\000\000jethro\000\000\000\000\000\000\000\000\000\000\000\000\000\000sweet\000\000\000"
    "\000\000\000\000\000\000\000\000\000\000\000\000cat\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000bb\000\000\000\000\000\000\000\000\000\000\000\000\000\000"
    "\000\000\000\000bbthin\000\000\000\000\000\000\000\000\000\000\000\000\000\000jizzy\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000tori"
    "no\000\000\000\000\000\000\000\000\000\000\000\000\000\000wuzimu";
// gSpeechContextLookup 0x880c92 D 5760 B (adapter)
alignas(16) char revstor_250_gSpeechContextLookup[5760] asm("gSpeechContextLookup") =
    "\000\000\377\377\377\377\377\377\377\377\377\377X\033\000\000\001\000\377\377\377\377\377\3773\000\377\377X\033\000\000\002\000\377\377\377\377\377\3771\000\377\377X\033\000\000"
    "\003\000\377\377\377\377\377\3772\000\377\377X\033\000\000\004\000\377\377\377\377\377\3770\000\377\377X\033\000\000\005\000\377\377\377\377\377\377\377\377\377\377X\033\000\000"
    "\006\000\377\377\377\377\377\377\377\377\377\377X\033\000\000\007\000\377\377\377\377\377\377\377\377\377\377X\033\000\000\010\000\377\377\377\377\377\377\377\377\377\377X\033\000\000"
    "\011\000\377\377\377\377\035\000\377\377\377\377X\033\000\000\012\000\377\377\377\377\036\000\377\377\377\377X\033\000\000\013\000\377\377\377\377\000\000\377\377\377\377X\033\000\000"
    "\014\000\377\377\377\377\001\000\377\377\377\377X\033\000\000\015\000\377\377\026\000\377\377\377\377\377\377X\033\000\000\016\000\377\377\027\000\377\377\377\377\377\377X\033\000\000"
    "\017\000[\000\377\377\002\000\000\000\377\377X\033\000\000\020\000\377\377\377\377\377\3774\000\377\377\210\023\000\000\021\000\377\377\377\377\377\3775\000\377\377X\033\000\000"
    "\022\000\377\377\377\377\377\377c\000\377\377X\033\000\000\023\000\377\377\377\377\377\377d\000\377\377X\033\000\000\024\000\377\377\377\377\377\377D\000\377\377X\033\000\000"
    "\025\000\025\000\377\377\377\377\002\000\377\377 N\000\000\026\000\003\000\030\000\377\377\003\000]\000X\033\000\000\027\000\377\377\377\377\377\377\004\000\377\377X\033\000\000"
    "\030\000\377\377\377\377\377\377\005\000\377\377X\033\000\000\031\000W\000\377\377\377\377\377\377\377\377X\033\000\000\032\000X\000\377\377\377\377\377\377\377\377X\033\000\000"
    "\033\000Y\000\377\377\377\377\377\377\377\377X\033\000\000\034\000\004\000\031\000\377\377\006\000\000\000X\033\000\000\035\000\377\377\377\377\377\3776\000\001\000X\033\000\000"
    "\036\000\377\377\377\377\377\377W\000\377\377X\033\000\000\037\000\377\377\377\377\377\377X\000\377\377X\033\000\000 \000\377\377\377\377\377\3777\000\002\000X\033\000\000"
    "!\000\377\377\377\377\377\3778\000\003\000X\033\000\000\"\000\377\377\377\377\377\3779\000\004\000X\033\000\000#\000\377\377\377\377\377\377Y\000\377\377X\033\000\000"
    "$\000\377\377\377\377\377\377:\000\005\000X\033\000\000%\000\377\377\377\377\377\377;\000\006\000X\033\000\000&\000\377\377\377\377\377\377<\000\007\000\230:\000\000"
    "'\000\377\377\377\377\377\377@\000\010\000X\033\000\000(\000\377\377\377\377\377\377=\000\377\377X\033\000\000)\000\377\377\377\377\377\377\377\377\377\377X\033\000\000"
    "*\000\377\377\377\377\377\377\377\377\377\377 N\000\000+\000\377\377\032\000\377\377\010\000\377\377X\033\000\000,\000\377\377\377\377\003\000\377\377\377\377X\033\000\000"
    "-\000\026\000\003\000\377\377\011\000^\000\230:\000\000.\000\377\377\377\377)\000\377\377\377\377X\033\000\000/\000\377\377\377\377*\000\377\377\377\377X\033\000\000"
    "0\000I\000\377\377\377\377E\000\377\377X\033\000\0001\000\027\000\377\377\377\377F\000\377\377X\033\000\0002\000F\000\377\377\377\377e\000\377\377X\033\000\000"
    "3\000\030\000\377\377\377\377j\000_\000X\033\000\0004\000\031\000\377\377\377\377G\000\377\377X\033\000\0005\000:\000\377\377\377\377\377\377\377\377X\033\000\000"
    "6\000;\000\377\377\377\377f\000\377\377X\033\000\0007\000<\000\377\377\377\377\377\377\377\377X\033\000\0008\000\005\000\377\377\377\377\012\000\377\377X\033\000\000"
    "9\000J\000\377\377\377\377H\000\377\377X\033\000\000:\000\032\000\377\377\377\377I\000\377\377X\033\000\000;\000G\000\377\377\377\377g\000\377\377X\033\000\000"
    "<\000\033\000\377\377\377\377k\000`\000X\033\000\000=\000\034\000\377\377\377\377J\000\377\377X\033\000\000>\000=\000\377\377\377\377\377\377\377\377X\033\000\000"
    "?\000>\000\377\377\377\377h\000\377\377X\033\000\000@\000?\000\377\377\377\377\377\377\377\377X\033\000\000A\000\377\377\004\000\377\377\013\000\377\377X\033\000\000"
    "B\000@\000\037\000\377\377\014\000a\000X\033\000\000C\000\006\000\016\000\004\000\015\000b\000X\033\000\000D\000\007\000\017\000\005\000\016\000c\000X\033\000\000"
    "E\000K\000\377\377\377\377\017\000\377\377X\033\000\000F\000\377\377\377\377\377\377\377\377\377\377X\033\000\000G\000\377\377\377\377\377\377\377\377\377\377X\033\000\000"
    "H\000\377\377\377\377\377\377\377\377\377\377X\033\000\000I\000\377\377\377\377\377\377\377\377\377\377X\033\000\000J\000\011\000\006\000\377\377\020\000\012\000X\033\000\000"
    "K\000Q\000\377\377\377\377\377\377\377\377X\033\000\000L\000R\000\377\377\377\377\377\377\377\377X\033\000\000M\000\377\377\377\377\006\000\377\377\377\377X\033\000\000"
    "N\000\377\377\377\377E\000\377\377\377\377X\033\000\000O\000S\000\377\377\377\377\377\377\377\377X\033\000\000P\000T\000\377\377\377\377\377\377\377\377X\033\000\000"
    "Q\000\377\377\377\377\377\377Z\000\377\377 N\000\000R\000\377\377\377\377\377\377[\000\377\377X\033\000\000S\000A\000\377\377\377\377-\000\377\377X\033\000\000"
    "T\000U\000\377\377\377\377\377\377\377\377X\033\000\000U\000\377\377\007\000\377\377\022\000\377\377X\033\000\000V\000H\000\377\377\377\377\024\000\377\377X\033\000\000"
    "W\000\377\377\377\377\377\377\025\000\377\377X\033\000\000X\000\035\000\377\377\377\377l\000\377\377X\033\000\000Y\000\012\000\010\000\007\000\026\000\013\000X\033\000\000"
    "Z\000\377\377\377\377\377\377\\\000\377\377\230:\000\000[\000\377\377\377\377\377\377]\000\377\377X\033\000\000\\\000\377\377\377\377\377\377^\000\377\377X\033\000\000"
    "]\000\036\000\377\377#\000\377\377\377\377X\033\000\000^\000\037\000\377\377\377\377\377\377\377\377X\033\000\000_\000 \000\377\377%\000\377\377\377\377X\033\000\000"
    "`\000!\000\377\377\377\377\377\377\377\377X\033\000\000a\000 \000\377\377%\000\377\377\377\377X\033\000\000b\000\377\377\377\377\"\000\377\377\377\377X\033\000\000"
    "c\000\377\377\377\377$\000\377\377\377\377X\033\000\000d\000\377\377\377\377'\000\377\377\377\377X\033\000\000e\000\377\377\377\377&\000\377\377\377\377X\033\000\000"
    "f\000\"\000\377\377\377\377\377\377\377\377X\033\000\000g\000#\000\377\377\377\377\377\377\377\377 N\000\000h\000$\000\377\377\377\377\377\377\377\377X\033\000\000"
    "i\000\377\377\377\377\377\377_\000\377\377X\033\000\000j\000\377\377\377\377\030\000\377\377\377\377X\033\000\000k\000\377\377\377\377\031\000\377\377\377\377X\033\000\000"
    "l\000\377\377\377\377-\000\377\377\377\377X\033\000\000m\000\377\377\377\377,\000\377\377\377\377X\033\000\000n\000\377\377\377\377/\000\377\377\377\377X\033\000\000"
    "o\000\377\377\377\377.\000\377\377\377\377X\033\000\000p\000L\000\377\377\377\377\377\377\377\377X\033\000\000q\000\377\377\033\000\377\377\377\377\377\377X\033\000\000"
    "r\000\013\000\034\000\377\377\030\000\377\377X\033\000\000s\000%\000\020\000\377\377.\000\377\377X\033\000\000t\000M\000\377\377U\000\377\377\377\377\304\011\000\000"
    "u\000\377\377\377\377V\000\377\377\377\377\304\011\000\000w\000\377\377\377\377\011\000\377\377\377\377X\033\000\000v\000\014\000\377\377\010\000\031\000A\000\350\003\000\000"
    "x\000\015\000\377\377\377\377\032\000B\000\350\003\000\000y\000\016\000\011\000\012\000\034\000d\000\350\003\000\000z\000V\000\011\000\032\000\033\000d\000\350\003\000\000"
    "{\000V\000\011\000\014\000\033\000d\000\350\003\000\000|\000\016\000\011\000\015\000\034\000d\000\350\003\000\000}\000\377\377\377\377\377\377`\000\377\377\334\005\000\000"
    "~\000\377\377\377\377\377\377a\000\377\377\334\005\000\000\177\000\377\377\377\377\016\000\377\377\377\377\350\003\000\000\200\000\377\377\377\377\017\000\377\377\377\377\270\013\000\000"
    "\201\000\377\377\377\3771\000\377\377\377\377X\033\000\000\202\000\377\377\377\3772\000\377\377\377\377X\033\000\000\203\000\377\377\377\3773\000\377\377\377\377X\033\000\000"
    "\204\000\377\377\377\3774\000\377\377\377\377X\033\000\000\205\000\017\000\377\377\377\377K\000\377\377X\033\000\000\206\000\377\377\377\3775\000\377\377\377\377X\033\000\000"
    "\207\000\377\377\377\3776\000\377\377\377\377X\033\000\000\210\000\377\377\377\3777\000\377\377\377\377X\033\000\000\211\000\377\377\377\3778\000\377\377\377\377X\033\000\000"
    "\212\000\377\377\377\3779\000\377\377\377\377X\033\000\000\213\000\377\377\377\377:\000\377\377\377\377X\033\000\000\214\000\377\377\377\377;\000\377\377\377\377X\033\000\000"
    "\215\000\377\377\377\377W\000\377\377\377\377X\033\000\000\216\000\377\377\377\377<\000\377\377\377\377X\033\000\000\217\000\377\377\377\377=\000\377\377\377\377X\033\000\000"
    "\220\000\377\377\012\000\377\377\035\000\377\377X\033\000\000\221\000\020\000\377\377\377\377\036\000\377\377X\033\000\000\222\000\\\000\377\377\377\377\037\000\377\377X\033\000\000"
    "\223\000\377\377\377\377\020\000\377\377\377\377X\033\000\000\224\000\377\377\377\377\021\000\377\377\377\377X\033\000\000\225\000\377\377\377\377F\000\377\377\377\377X\033\000\000"
    "\226\000\377\377\377\377G\000\377\377\377\377X\033\000\000\227\000\377\377\377\377H\000\377\377\377\377X\033\000\000\230\000\377\377\377\377I\000\377\377\377\377X\033\000\000"
    "\231\000\377\377\377\377J\000\377\377\377\377X\033\000\000\232\000\377\377\377\377K\000\377\377\377\377X\033\000\000\233\000\377\377\377\377L\000\377\377\377\377X\033\000\000"
    "\234\000\377\377\377\377M\000\377\377\377\377X\033\000\000\235\000\377\377\377\377N\000\377\377\377\377X\033\000\000\236\000\377\377\377\377O\000\377\377\377\377X\033\000\000"
    "\237\000\377\377\377\377P\000\377\377\377\377X\033\000\000\240\000\377\377\377\377Q\000\377\377\377\377X\033\000\000\241\000&\000\377\377\377\377L\000\377\377X\033\000\000"
    "\242\000'\000\377\377\377\377M\000\377\377X\033\000\000\243\000(\000\377\377\377\377N\000\377\377X\033\000\000\244\000)\000\377\377\377\377O\000\377\377X\033\000\000"
    "\245\000*\000\377\377\377\377P\000\377\377X\033\000\000\246\000+\000\377\377\377\377Q\000\377\377\270\013\000\000\247\000,\000\377\377\377\377R\000\377\377X\033\000\000"
    "\250\000-\000\377\377\377\377>\000\377\377X\033\000\000\251\000.\000\377\377\377\377S\000\377\377X\033\000\000\252\000/\000\377\377\377\377T\000\377\377X\033\000\000"
    "\253\0000\000\377\377\377\377U\000\377\377X\033\000\000\254\000\377\377\377\377\022\000\377\377\377\377X\033\000\000\255\000\377\377\377\377\377\377\377\377p\000\020'\000\000"
    "\256\000\377\377\377\377\377\377\377\377q\000\020'\000\000\257\000\377\377\377\377\377\377\377\377r\000\020'\000\000\260\000\377\377\377\377\023\000\377\377\377\377 N\000\000"
    "\261\000\377\377!\000\377\377\377\377\377\377X\033\000\000\262\0001\000\377\377\377\377V\000\377\377X\033\000\000\263\000\022\000\377\377\377\377!\000\377\377X\033\000\000"
    "\264\000\377\377\025\000\377\377\"\000\377\377X\033\000\000\265\000\023\000\014\000\377\377#\000\377\377X\033\000\000\266\000\377\377\377\377\024\000\377\377\377\377X\033\000\000"
    "\267\000\377\377\377\377\377\377?\000\377\377X\033\000\000\270\000\377\377\015\000\377\377%\000\377\377X\033\000\000\271\000\377\377\377\377\377\377A\000\377\377X\033\000\000"
    "\272\000\377\377\377\377\377\377b\000\377\377X\033\000\000\273\000\377\377\377\377\377\377$\000\377\377X\033\000\000\274\0002\000\377\377\377\377\377\377\377\377X\033\000\000"
    "\275\0003\000\377\377\377\377\377\377\377\377X\033\000\000\276\000\377\377\377\377\377\377\377\377T\000X\033\000\000\277\000\377\377\377\377\377\377\377\377Z\000X\033\000\000"
    "\300\000N\000\377\377\377\377\377\377\377\377X\033\000\000\301\000\377\377\377\377@\000\377\377\377\377X\033\000\000\302\000\377\377\377\377A\000\377\377\377\377X\033\000\000"
    "\303\000\377\377\377\377\033\000\377\377\377\377X\033\000\000\304\000\377\377\377\377\027\000\377\377\377\377X\033\000\000\305\000O\000\377\377\377\377\377\377\377\377X\033\000\000"
    "\306\000P\000\377\377\377\377\377\377\377\377X\033\000\000\307\000\377\377\035\000\377\377\377\377\377\377X\033\000\000\310\000\377\377\377\377\377\377&\000\377\377X\033\000\000"
    "\311\000\377\377\377\377\377\377'\000\377\377X\033\000\000\312\000\002\000\002\000\377\377\377\377\377\377X\033\000\000\313\000\001\000\001\000\377\377\377\377\377\377X\033\000\000"
    "\314\000\000\000\000\000\377\377\377\377\377\377X\033\000\000\315\000\010\000\377\377\377\377\377\377\377\377X\033\000\000\316\000\377\377\013\000\377\377\377\377\377\377X\033\000\000"
    "\317\000\377\377\023\000\377\377\377\377\377\377X\033\000\000\334\000\377\377\024\000\377\377\377\377\377\377X\033\000\000\320\000\377\377\377\377\377\377\377\377\377\377\270\013\000\000"
    "\321\000\377\377\377\377\377\377\377\377\377\377\270\013\000\000\322\000\377\377\377\377\377\377\377\377\377\377\270\013\000\000\323\000\377\377\377\377\377\377\377\377\377\377\270\013\000\000"
    "\324\000\377\377\377\377\377\377\377\377\377\377\270\013\000\000\325\000\377\377\377\377\377\377\377\377\377\377\270\013\000\000\326\000\377\377\377\377\377\377\377\377\377\377\270\013\000\000"
    "\327\000\377\377\377\377\377\377\377\377\377\377\270\013\000\000\330\000\377\377\377\377\377\377\377\377\377\377\270\013\000\000\331\000\377\377\377\377\377\377\377\377\377\377\270\013\000\000"
    "\332\000\377\377\377\377\377\377\377\377\377\377\270\013\000\000\333\000\377\377\377\377\377\377\377\377\377\377\270\013\000\000\335\0004\000\377\377\377\377\377\377\377\377X\033\000\000"
    "\336\0005\000\377\377\377\377(\000\377\377X\033\000\000\337\0006\000\377\377\377\377\377\377\377\377X\033\000\000\340\0007\000\377\377\377\377\377\377\377\377X\033\000\000"
    "\341\0008\000\377\377\377\377\377\377\377\377X\033\000\000\342\0009\000\377\377\377\377\377\377\377\377X\033\000\000\343\000\024\000\377\377\377\377*\000\377\377\254\015\000\000"
    "\344\000C\000\377\377\377\377\377\377\377\377X\033\000\000\345\000D\000\377\377\377\377\377\377\377\377X\033\000\000\346\000E\000\377\377\377\377\377\377\377\377X\033\000\000"
    "\347\000\377\377\021\000\377\377\377\377\377\377X\033\000\000\350\000\377\377\022\000\377\377\377\377\377\377X\033\000\000\351\000\377\377\377\377C\000\377\377\377\377X\033\000\000"
    "\352\000\377\377\377\377D\000\377\377\377\377X\033\000\000\353\000\377\377\377\377l\000\377\377\377\377X\033\000\000\354\000\377\377\377\377\034\000\377\377\377\377X\033\000\000"
    "\355\000\377\377\377\377[\000\377\377\377\377X\033\000\000\356\000\377\377\377\377\\\000\377\377\377\377X\033\000\000\357\000\377\377\377\377]\000\377\377\377\377X\033\000\000"
    "\360\000\377\377\377\3770\000\377\377\377\377X\033\000\000\361\000\377\377\377\377?\000\377\377\377\377X\033\000\000\362\000\377\377\377\377B\000\377\377\377\377X\033\000\000"
    "\363\000\377\377\377\377(\000\377\377\377\377X\033\000\000\364\000\377\377\377\377 \000\377\377\377\377X\033\000\000\365\000\377\377\377\377!\000\377\377\377\377X\033\000\000"
    "\366\000\377\377\377\377>\000\377\377\377\377X\033\000\000\367\000\377\377\377\377\037\000\377\377\377\377X\033\000\000\370\000\377\377\377\377+\000\377\377\377\377X\033\000\000"
    "\371\000\377\377\377\377T\000\377\377\377\377X\033\000\000\372\000\377\377\377\377S\000\377\377\377\377X\033\000\000\373\000\377\377\377\377\377\377+\000\377\377X\033\000\000"
    "\374\000\377\377\377\377\377\377\027\000\377\377X\033\000\000\375\000\377\377\377\377\377\377,\000\377\377X\033\000\000\376\000\377\377\377\377\377\377\021\000\377\377X\033\000\000"
    "\377\000\377\377\377\377\377\377\001\000\377\377X\033\000\000\000\001\377\377\377\377\377\377)\000\377\377X\033\000\000\001\001\377\377\377\377\377\377\007\000\377\377X\033\000\000"
    "\002\001\377\377\377\377\377\377\023\000\377\377X\033\000\000\003\001\377\377\377\377\377\377 \000\377\377X\033\000\000\004\001\377\377\377\377\377\377\377\377\377\377X\033\000\000"
    "\005\001\377\377\377\377\377\377\377\3772\000X\033\000\000\006\001\377\377\377\377\377\377\377\3773\000X\033\000\000\007\001\377\377\377\377\377\377\377\3776\000X\033\000\000"
    "\010\001\377\377\377\377\377\377\377\3777\000X\033\000\000\011\001\377\377\377\377\377\377\377\3774\000X\033\000\000\012\001\377\377\377\377\377\377\377\3775\000X\033\000\000"
    "\013\001\377\377\377\377\377\377\377\3770\000X\033\000\000\014\001\377\377\377\377\377\377\377\3771\000X\033\000\000\015\001\377\377\377\377\377\377\377\3778\000X\033\000\000"
    "\016\001\377\377\377\377\377\377\377\3779\000X\033\000\000\017\001\377\377\377\377\377\377\377\377\014\000X\033\000\000\020\001\377\377\377\377\377\377\377\377\015\000X\033\000\000"
    "\021\001\377\377\377\377\377\377\377\377=\000X\033\000\000\022\001\377\377\377\377\377\377\377\377&\000X\033\000\000\023\001\377\377\377\377\377\377\377\377$\000X\033\000\000"
    "\024\001\377\377\377\377\377\377\377\377+\000X\033\000\000\025\001\377\377\377\377\377\377\377\377\030\000X\033\000\000\026\001\377\377\377\377\377\377\377\377\027\000X\033\000\000"
    "\027\001\377\377\377\377\377\377\377\377\026\000X\033\000\000\030\001\377\377\377\377\377\377\377\377?\000X\033\000\000\031\001\377\377\377\377\377\377\377\377>\000X\033\000\000"
    "\032\001\377\377\377\377\377\377\377\377\023\000X\033\000\000\033\001\377\377\377\377\377\377\377\377(\000X\033\000\000\034\001\377\377\377\377\377\377\377\377)\000X\033\000\000"
    "\035\001\377\377\377\377\377\377\377\377\035\000X\033\000\000\036\001\377\377\377\377\377\377\377\377\020\000X\033\000\000\037\001\377\377\377\377\377\377\377\377\021\000X\033\000\000"
    " \001\377\377\377\377\377\377\377\377\022\000X\033\000\000!\001\377\377\377\377\377\377\377\377;\000X\033\000\000\"\001\377\377\377\377\377\377\377\377<\000X\033\000\000"
    "#\001\377\377\377\377\377\377\377\377:\000X\033\000\000$\001\377\377\377\377\377\377\377\377'\000X\033\000\000%\001\377\377\377\377\377\377\377\377!\000X\033\000\000"
    "&\001\377\377\377\377\377\377\377\377\"\000X\033\000\000'\001\377\377\377\377\377\377\377\377\034\000X\033\000\000(\001\377\377\377\377\377\377\377\377\033\000X\033\000\000"
    ")\001\377\377\377\377\377\377\377\377#\000X\033\000\000*\001\377\377\377\377\377\377\377\377\036\000X\033\000\000+\001\377\377\377\377\377\377\377\377\032\000X\033\000\000"
    ",\001\377\377\377\377\377\377\377\377\377\377X\033\000\000-\001\377\377\377\377\377\377\377\377-\000X\033\000\000.\001\377\377\377\377\377\377\377\377,\000X\033\000\000"
    "/\001\377\377\377\377\377\377\377\377\031\000X\033\000\0000\001\377\377\377\377\377\377\377\377\017\000X\033\000\0001\001\377\377\377\377\377\377\377\377\016\000X\033\000\000"
    "2\001\377\377\377\377\377\377\377\377e\000X\033\000\0003\001\377\377\377\377\377\377\377\377f\000X\033\000\0004\001\377\377\377\377\377\377\377\377/\000X\033\000\000"
    "5\001\377\377\377\377\377\377\377\377m\000X\033\000\0006\001\377\377\377\377\377\377\377\377l\000X\033\000\0007\001\377\377\377\377\377\377\377\377\024\000X\033\000\000"
    "8\001\377\377\377\377\377\377\377\377%\000X\033\000\0009\001\377\377\377\377\377\377\377\377\037\000X\033\000\000:\001\377\377\377\377\377\377\377\377\025\000X\033\000\000"
    ";\001\377\377\377\377\377\377\377\377\377\377X\033\000\000<\001\377\377\377\377\377\377\377\377Q\000X\033\000\000=\001\377\377\377\377\377\377\377\377O\000X\033\000\000"
    ">\001\377\377\377\377\377\377\377\377 \000X\033\000\000?\001\377\377\377\377\377\377\377\377*\000X\033\000\000@\001\377\377\377\377\377\377\377\377.\000X\033\000\000"
    "A\001Z\000\377\377\377\377\377\377\377\377\270\013\000\000B\001\377\377\377\377\377\377\377\377s\000\320\007\000\000C\001\377\377\377\377\377\377\377\377T\000\320\007\000\000"
    "D\001\377\377\377\377\377\377\377\377U\000\320\007\000\000E\001\377\377\377\377\377\377\377\377t\000X\033\000\000F\001\377\377\377\377\377\377\377\377\\\000\270\013\000\000"
    "G\001\377\377\377\377\377\377\377\377u\000X\033\000\000H\001\377\377\377\377\377\377\377\377v\000\270\013\000\000I\001\377\377\377\377\377\377\377\377W\000\230:\000\000"
    "J\001\377\377\377\377\377\377\377\377Y\000X\033\000\000K\001\377\377\377\377\377\377\377\377Z\000X\033\000\000L\001\377\377\377\377\377\377\377\377w\000X\033\000\000"
    "M\001\377\377\377\377\377\377\377\377[\000\320\007\000\000N\001\377\377\377\377X\000\377\377\377\377\240\017\000\000O\001\377\377\377\377Y\000\377\377\377\377\240\017\000\000"
    "P\001\377\377\377\377Z\000\377\377\377\3770u\000\000Q\001\377\377\377\377_\000\377\377\377\377\210\023\000\000R\001\377\377\377\377R\000\377\377\377\377\240\017\000\000"
    "T\001\017\000\017\000\001\000\017\000\017\000\270\013\000\000U\001\377\377\377\377\377\377\377\377\377\377X\033\000\000V\001\020\000\020\000\002\000\020\000\020\000\320\007\000\000"
    "W\001\021\000\021\000\002\000\021\000\021\000\320\007\000\000X\001\022\000\022\000\007\000\022\000\022\000\320\007\000\000Y\001\022\000\022\000\010\000\022\000\022\000\320\007\000\000"
    "Z\001\023\000\023\000\006\000\023\000\023\000d\000\000\000[\001\024\000\024\000\377\377\024\000\024\000@\037\000\000\\\001\025\000\025\000\377\377\025\000\025\000\320\007\000\000"
    "]\001\377\377\377\377\000\000\377\377\377\377\270\013\000\000^\001\377\377\377\377\004\000\377\377\377\377X\033\000\000a\001\377\377\377\377\013\000\377\377\377\377\270\013\000\000"
    "_\001\377\377\377\377\011\000\377\377\377\377\350\003\000\000`\001\377\377\377\377\012\000\377\377\377\377\350\003\000\000b\001\377\377\377\377\014\000\377\377\377\377\270\013\000\000"
    "c\001\377\377\377\377\015\000\377\377\377\377\270\013\000\000d\001\377\377\377\377\016\000\377\377\377\377\020'\000\000e\001\377\377\377\377\003\000\377\377\377\377\320\007\000\000"
    "f\001\377\377\377\377\005\000\377\377\377\377\270\013\000\000h\001\377\377\377\377\377\377\377\377\377\377X\033\000\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377";
// gString2 0xbc0e48 B 352 B (source-only)
alignas(16) unsigned char revstor_251_gString2[352] asm("gString2");
// gVehicleDistanceFromCamera 0xd289f8 B 4 B (adapter)
alignas(16) unsigned char revstor_252_gVehicleDistanceFromCamera[4] asm("gVehicleDistanceFromCamera");
// g_bUsingAnimViewer 0xbc2778 B 1 B (source-only)
alignas(16) unsigned char revstor_253_g_bUsingAnimViewer[1] asm("g_bUsingAnimViewer");
// g_blendFunctions 0x85f918 D 44 B (source-only)
alignas(16) char revstor_254_g_blendFunctions[44] asm("g_blendFunctions") =
    "\001\000\000\000\002\000\000\000\003\000\000\000\004\000\000\000\005\000\000\000\006\000\000\000\007\000\000\000\010\000\000\000\011\000\000\000\012\000\000\000\013";
// g_numSoundChannelsUsed 0xba9638 B 4 B (adapter)
alignas(16) unsigned char revstor_257_g_numSoundChannelsUsed[4] asm("g_numSoundChannelsUsed");
// g_surfaceInfos 0xbd6b6c B 2652 B (adapter)
alignas(16) unsigned char revstor_258_g_surfaceInfos[2652] asm("g_surfaceInfos");
// gaGangColoursB 0x88bde4 D 10 B (source-only)
alignas(16) unsigned char revstor_262_gaGangColoursB[10] asm("gaGangColoursB") = {
    200,0,0,200,190,200,240,255,255,255,
};
// gaGangColoursG 0x88bdda D 10 B (source-only)
alignas(16) unsigned char revstor_263_gaGangColoursG[10] asm("gaGangColoursG") = {
    0,200,200,0,220,200,140,200,255,255,
};
// gaGangColoursR 0x88bdd0 D 10 B (source-only)
alignas(16) unsigned char revstor_264_gaGangColoursR[10] asm("gaGangColoursR") = {
    200,70,255,0,255,200,240,0,255,255,
};
// gaTempSphereColPoints 0xc188d8 B 1408 B (adapter)
alignas(16) unsigned char revstor_265_gaTempSphereColPoints[1408] asm("gaTempSphereColPoints");
// gameTxdSlot 0xbc2450 B 4 B (source-only)
alignas(16) unsigned char revstor_266_gameTxdSlot[4] asm("gameTxdSlot");
// gbCineyCamProcessedOnFrame 0xbbb690 B 4 B (adapter)
alignas(16) unsigned char revstor_267_gbCineyCamProcessedOnFrame[4] asm("gbCineyCamProcessedOnFrame");
// gbLARiots 0xbc24a8 B 1 B (source-only)
alignas(16) unsigned char revstor_268_gbLARiots[1] asm("gbLARiots");
// gbLARiots_NoPoliceCars 0xbc24a9 B 1 B (source-only)
alignas(16) unsigned char revstor_269_gbLARiots_NoPoliceCars[1] asm("gbLARiots_NoPoliceCars");
// gbModelViewer 0xc1f9a0 B 1 B (adapter)
alignas(16) unsigned char revstor_270_gbModelViewer[1] asm("gbModelViewer");
// gfFireFrequencyVariations 0x8688d8 D 20 B (source-only)
alignas(16) unsigned char revstor_271_gfFireFrequencyVariations[20] asm("gfFireFrequencyVariations") = {
    225,122,148,63,113,61,138,63,0,0,128,63,31,133,107,63,
    61,10,87,63,
};
// gfLaRiotsLightMult 0x885d9c D 4 B (adapter)
alignas(16) unsigned char revstor_272_gfLaRiotsLightMult[4] asm("gfLaRiotsLightMult") = {
    0,0,128,63,
};
// gfRocketFrequencyVariations 0x8688ec D 12 B (source-only)
alignas(16) unsigned char revstor_273_gfRocketFrequencyVariations[12] asm("gfRocketFrequencyVariations") = {
    113,61,138,63,0,0,128,63,31,133,107,63,
};
// gfThunderFrequencyVariations 0x8853c4 D 12 B (source-only)
alignas(16) unsigned char revstor_274_gfThunderFrequencyVariations[12] asm("gfThunderFrequencyVariations") = {
    51,51,147,63,0,0,128,63,154,153,89,63,
};
// gfWeaponPlaneFrequencyVariations 0x8853bc D 8 B (source-only)
alignas(16) unsigned char revstor_275_gfWeaponPlaneFrequencyVariations[8] asm("gfWeaponPlaneFrequencyVariations") = {
    113,61,138,63,0,0,128,63,
};
// globalVM 0x8b79d0 B 8 B (adapter)
alignas(16) unsigned char revstor_276_globalVM[8] asm("globalVM");
// gpCloudTex 0xcc4cd8 B 16 B (source-only)
alignas(16) unsigned char revstor_277_gpCloudTex[16] asm("gpCloudTex");
// gpMoonMask 0xcc4ce8 B 8 B (source-only)
alignas(16) unsigned char revstor_278_gpMoonMask[8] asm("gpMoonMask");
// gpSeaBedTex 0xcbd070 B 8 B (source-only)
alignas(16) unsigned char revstor_279_gpSeaBedTex[8] asm("gpSeaBedTex");
// gpShadowCarTex 0xceb1c0 B 8 B (adapter)
alignas(16) unsigned char revstor_280_gpShadowCarTex[8] asm("gpShadowCarTex");
// gpWaterTex 0xcbd068 B 8 B (source-only)
alignas(16) unsigned char revstor_281_gpWaterTex[8] asm("gpWaterTex");
// gpWaterWakeTex 0xcbd078 B 8 B (source-only)
alignas(16) unsigned char revstor_282_gpWaterWakeTex[8] asm("gpWaterWakeTex");
// gpWhiteTexture 0xb8db38 B 8 B (source-only)
alignas(16) unsigned char revstor_283_gpWhiteTexture[8] asm("gpWhiteTexture");
// gradingPShader 0x852318 D 8 B (source-only)
alignas(16) unsigned long long revstor_284_gradingPShader[1] asm("gradingPShader") = {
    reinterpret_cast<unsigned long long>("precision mediump float;uniform sampler2D Diffuse;varying mediump vec2 Out_Tex0;uniform mediump vec4 RedGrade;uniform mediump vec4 GreenGrade;uniform mediump vec4 BlueGrade;void main(){\011vec4 color = texture2D(Diffuse, Out_Tex0);\011gl_FragColor.x = dot(color, RedGrade);\011gl_FragColor.y = dot(color, GreenGrade);\011gl_FragColor.z = dot(color, BlueGrade);}"),
};
// hackNextTick 0xd3d6a4 B 1 B (source-only)
alignas(16) unsigned char revstor_285_hackNextTick[1] asm("hackNextTick");
// handsDffName 0x889e68 D 8 B (source-only)
alignas(16) unsigned long long revstor_286_handsDffName[1] asm("handsDffName") = {
    reinterpret_cast<unsigned long long>("hands"),
};
// headDffName 0x889e60 D 8 B (source-only)
alignas(16) unsigned long long revstor_287_headDffName[1] asm("headDffName") = {
    reinterpret_cast<unsigned long long>("head"),
};
// isPostLoading 0xbb9548 B 1 B (source-only)
alignas(16) unsigned char revstor_288_isPostLoading[1] asm("isPostLoading");
// isRecording 0x8ea200 B 1 B (source-only)
alignas(16) unsigned char revstor_289_isRecording[1] asm("isRecording");
// lastDevice 0x8be850 B 4 B (source-only)
alignas(16) unsigned char revstor_291_lastDevice[4] asm("lastDevice");
// lastSaveForResume 0x85df24 D 4 B (source-only)
alignas(16) unsigned char revstor_292_lastSaveForResume[4] asm("lastSaveForResume") = {
    255,255,255,255,
};
// leftStickPos 0xd3d674 B 16 B (source-only)
alignas(16) unsigned char revstor_293_leftStickPos[16] asm("leftStickPos");
// legsDffName 0x889e70 D 8 B (source-only)
alignas(16) unsigned long long revstor_294_legsDffName[1] asm("legsDffName") = {
    reinterpret_cast<unsigned long long>("legs"),
};
// legsTex 0x889eb8 D 8 B (source-only)
alignas(16) unsigned long long revstor_295_legsTex[1] asm("legsTex") = {
    reinterpret_cast<unsigned long long>("legs"),
};
// legsTxdName 0x889e88 D 8 B (source-only)
alignas(16) unsigned long long revstor_296_legsTxdName[1] asm("legsTxdName") = {
    reinterpret_cast<unsigned long long>("player_legs"),
};
// loadingPed 0xc885f8 B 8 B (source-only)
alignas(16) unsigned char revstor_297_loadingPed[8] asm("loadingPed");
// maVertices 0x8be868 B 112 B (adapter)
alignas(16) unsigned char revstor_298_maVertices[112] asm("maVertices");
// mainThread 0xd3dc30 B 8 B (source-only)
alignas(16) unsigned char revstor_299_mainThread[8] asm("mainThread");
// mapModeOpacity 0x8be854 B 4 B (source-only)
alignas(16) unsigned char revstor_300_mapModeOpacity[4] asm("mapModeOpacity");
// missionLabel 0x9769a8 B 24576 B (source-only)
alignas(16) unsigned char revstor_301_missionLabel[24576] asm("missionLabel");
// missionList 0x97c9a8 B 16384 B (source-only)
alignas(16) unsigned char revstor_302_missionList[16384] asm("missionList");
// missionReplaySetting 0xd2d614 B 4 B (adapter)
alignas(16) unsigned char revstor_303_missionReplaySetting[4] asm("missionReplaySetting");
// missionScript 0xc88618 B 8 B (source-only)
alignas(16) unsigned char revstor_304_missionScript[8] asm("missionScript");
// numBBfailed 0xbc0fc0 B 4 B (source-only)
alignas(16) unsigned char revstor_305_numBBfailed[4] asm("numBBfailed");
// numMissions 0x976990 B 24 B (source-only)
alignas(16) unsigned char revstor_306_numMissions[24] asm("numMissions");
// pDriveByCar 0x9825a8 B 8 B (source-only)
alignas(16) unsigned char revstor_307_pDriveByCar[8] asm("pDriveByCar");
// pFogHorn 0xbaafa0 B 8 B (source-only)
alignas(16) unsigned char revstor_309_pFogHorn[8] asm("pFogHorn");
// pNastyClump 0xc89c10 B 8 B (source-only)
alignas(16) unsigned char revstor_310_pNastyClump[8] asm("pNastyClump");
// pOldToGarageWeAreIn 0x9855b0 B 8 B (source-only)
alignas(16) unsigned char revstor_311_pOldToGarageWeAreIn[8] asm("pOldToGarageWeAreIn");
// pWaterfall 0xbaafa8 B 24 B (source-only)
alignas(16) unsigned char revstor_312_pWaterfall[24] asm("pWaterfall");
// printingCredits 0xc43668 B 1 B (source-only)
alignas(16) unsigned char revstor_316_printingCredits[1] asm("printingCredits");
// pumpHack 0xbc2878 B 1 B (adapter)
alignas(16) unsigned char revstor_317_pumpHack[1] asm("pumpHack");
// renderQueue 0x89a238 B 8 B (adapter)
alignas(16) unsigned char revstor_318_renderQueue[8] asm("renderQueue");
// rightStickPos 0xd3d684 B 16 B (source-only)
alignas(16) unsigned char revstor_319_rightStickPos[16] asm("rightStickPos");
// rippedLegsTex 0x889ec8 D 8 B (source-only)
alignas(16) unsigned long long revstor_320_rippedLegsTex[1] asm("rippedLegsTex") = {
    reinterpret_cast<unsigned long long>("legs_ripped"),
};
// rippedTorsoTex 0x889eb0 D 8 B (source-only)
alignas(16) unsigned long long revstor_321_rippedTorsoTex[1] asm("rippedTorsoTex") = {
    reinterpret_cast<unsigned long long>("torso_ripped"),
};
// shadowResolvePShader 0x852328 D 8 B (source-only)
alignas(16) unsigned long long revstor_356_shadowResolvePShader[1] asm("shadowResolvePShader") = {
    reinterpret_cast<unsigned long long>("precision mediump float;uniform sampler2D Diffuse;varying mediump vec2 Out_Tex0;uniform mediump vec4 RedGrade;void main(){\011vec4 color = texture2D(Diffuse, Out_Tex0);\011gl_FragColor = vec4(0, 0, 0, (1.0 - color.x) * RedGrade.a);}"),
};
// skipFirstMissionSave 0xc88620 B 4 B (source-only)
alignas(16) unsigned char revstor_357_skipFirstMissionSave[4] asm("skipFirstMissionSave");
// skipFrame 0xbc287c B 4 B (adapter)
alignas(16) unsigned char revstor_358_skipFrame[4] asm("skipFrame");
// skipMissionStartCount 0xc885f0 B 4 B (source-only)
alignas(16) unsigned char revstor_359_skipMissionStartCount[4] asm("skipMissionStartCount");
// startDownloadTime 0x8be754 B 4 B (adapter)
alignas(16) unsigned char revstor_360_startDownloadTime[4] asm("startDownloadTime");
// startupDeactivate 0xd3d63c B 4 B (source-only)
alignas(16) unsigned char revstor_361_startupDeactivate[4] asm("startupDeactivate");
// tempTimeOffset 0xbab98c B 4 B (source-only)
alignas(16) unsigned char revstor_362_tempTimeOffset[4] asm("tempTimeOffset");
// torsoDffName 0x889e58 D 8 B (source-only)
alignas(16) unsigned long long revstor_363_torsoDffName[1] asm("torsoDffName") = {
    reinterpret_cast<unsigned long long>("torso"),
};
// torsoTex 0x889ea0 D 8 B (source-only)
alignas(16) unsigned long long revstor_364_torsoTex[1] asm("torsoTex") = {
    reinterpret_cast<unsigned long long>("torso"),
};
// torsoTxdName 0x889e80 D 8 B (source-only)
alignas(16) unsigned long long revstor_365_torsoTxdName[1] asm("torsoTxdName") = {
    reinterpret_cast<unsigned long long>("player_torso"),
};
// trashMutex 0x8be390 B 8 B (adapter)
alignas(16) unsigned char revstor_366_trashMutex[8] asm("trashMutex");
// versionString 0x8861b0 D 8 B (source-only)
alignas(16) unsigned long long revstor_367_versionString[1] asm("versionString") = {
    reinterpret_cast<unsigned long long>("69XXX6"),
};
// version_name 0xbc278a B 64 B (adapter)
alignas(16) unsigned char revstor_368_version_name[64] asm("version_name");
// wasPlaylistPlaying 0xbb63e8 B 1 B (source-only)
alignas(16) unsigned char revstor_369_wasPlaylistPlaying[1] asm("wasPlaylistPlaying");
// waterVars 0x852124 D 16 B (adapter)
alignas(16) unsigned char revstor_370_waterVars[16] asm("waterVars") = {
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,128,63,
};
