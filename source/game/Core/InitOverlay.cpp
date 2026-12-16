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
