// Host tests for the Core/Init_overlay.cpp free functions
// (InitOverlay, reversed, not device-verified). Strong
// recording stubs for the externals reached (RsRwInitialize,
// RsTimer, CGame::InitialiseRenderWare, CFileMgr file ops,
// CFileLoader::LoadLine, CStreaming::LoadScene, LoadingScreen,
// the Rw/Rp creation calls); no libc/libm/std::/new/delete/
// vtable/typeinfo stubs — srand/rand/sscanf/strncmp/strncpy
// are the real ones. version_name, pAmbient/pDirect/
// pExtraDirectionals, CWorld::Players and the MI_* globals are
// storage owned by other TUs in the real build, defined here.
// ValidateVersion's failure path (LoadingScreen + infinite
// spin) is deliberately not exercised: it never returns.

#undef NDEBUG
#include "../source/game/Core/InitOverlay.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "../source/game/Core/FileLoader.h"
#include "../source/game/Core/FileMgr.h"
#include "../source/game/Core/Game.h"
#include "../source/game/Core/Skeleton.h"
#include "../source/game/Core/Streaming.h"
#include "../source/game/Core/World.h"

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
char version_name[0x40];
// RwClump TU pulled transitively references this data symbol;
// no TU defines it yet (owner P2Core pending), weak storage here.
__attribute__((weak)) int32 stub_rxPipelineGlobalsOffset
    asm("_rxPipelineGlobalsOffset") = 0;
struct RpLight;
RpLight* pAmbient;
RpLight* pDirect;
RpLight* pExtraDirectionals[3];
CPlayerInfo CWorld::Players[2];
uint16 MI_TRAFFICLIGHTS, MI_TRAFFICLIGHTS_VERTICAL, MI_TRAFFICLIGHTS_MIAMI, MI_TRAFFICLIGHTS_VEGAS;
uint16 MI_TRAFFICLIGHTS_TWOVERTICAL, MI_SINGLESTREETLIGHTS1, MI_SINGLESTREETLIGHTS2, MI_SINGLESTREETLIGHTS3;
uint16 MI_DOUBLESTREETLIGHTS, MI_STREETLAMP1, MI_STREETLAMP2, MODELID_CRANE_1;
uint16 MODELID_CRANE_2, MODELID_CRANE_3, MODELID_CRANE_4, MODELID_CRANE_5;
uint16 MODELID_CRANE_6, MI_PARKINGMETER, MI_PARKINGMETER2, MI_MALLFAN;
uint16 MI_HOTELFAN_NIGHT, MI_HOTELFAN_DAY, MI_HOTROOMFAN, MI_PHONEBOOTH1;
uint16 MI_WASTEBIN, MI_BIN, MI_POSTBOX1, MI_NEWSSTAND;
uint16 MI_TRAFFICCONE, MI_DUMP1, MI_ROADWORKBARRIER1, MI_ROADBLOCKFUCKEDCAR1;
uint16 MI_ROADBLOCKFUCKEDCAR2, MI_BUSSIGN1, MI_NOPARKINGSIGN1, MI_PHONESIGN;
uint16 MI_FIRE_HYDRANT, MI_COLLECTABLE1, MI_MONEY, MI_CARMINE;
uint16 MI_NAUTICALMINE, MI_TELLY, MI_BRIEFCASE, MI_GLASS1;
uint16 MI_GLASS8, MI_EXPLODINGBARREL, MI_PICKUP_ADRENALINE, MI_PICKUP_BODYARMOUR;
uint16 MI_PICKUP_INFO, MI_PICKUP_HEALTH, MI_PICKUP_PROPERTY, MI_PICKUP_PROPERTY_FORSALE;
uint16 MI_PICKUP_BONUS, MI_PICKUP_BRIBE, MI_PICKUP_KILLFRENZY, MI_PICKUP_CAMERA;
uint16 MI_PICKUP_PARACHUTE, MI_PICKUP_REVENUE, MI_PICKUP_SAVEGAME, MI_PICKUP_CLOTHES;
uint16 MI_PICKUP_2P_KILLFRENZY, MI_PICKUP_2P_COOP, MI_BOLLARDLIGHT, MI_PARACHUTE_BACKPACK;
uint16 MI_OYSTER, MI_HORSESHOE, MI_LAMPPOST1, MI_MLAMPPOST;
uint16 MI_BARRIER1, MI_LITTLEHA_POLICE, MI_TELPOLE02, MI_TRAFFICLIGHT01;
uint16 MI_PARKBENCH, MI_LIGHTBEAM, MI_AIRPORTRADAR, MI_RCBOMB;
uint16 MI_BEACHBALL, MI_SANDCASTLE1, MI_SANDCASTLE2, MI_JELLYFISH;
uint16 MI_JELLYFISH01, MI_FISH1SINGLE, MI_FISH1S, MI_FISH2SINGLE;
uint16 MI_FISH2S, MI_FISH3SINGLE, MI_FISH3S, MI_TURTLE;
uint16 MI_DOLPHIN, MI_SHARK, MI_SUBMARINE, MI_ESCALATORSTEP;
uint16 MI_ESCALATORSTEP8, MI_LOUNGE_WOOD_UP, MI_LOUNGE_TOWEL_UP, MI_LOUNGE_WOOD_DN;
uint16 MI_LOTION, MI_BEACHTOWEL01, MI_BEACHTOWEL02, MI_BEACHTOWEL03;
uint16 MI_BEACHTOWEL04, MI_BLIMP_NIGHT, MI_BLIMP_DAY, MI_YT_MAIN_BODY;
uint16 MI_YT_MAIN_BODY2, MI_TRAFFICLIGHTS_3, MI_TRAFFICLIGHTS_4, MI_TRAFFICLIGHTS_5;
uint16 MI_TRAFFICLIGHTS_GAY, MI_IMY_SHASH_WALL, MI_HYDRAULICS, MI_STEREO_UPGRADE;
uint16 MI_BASKETBALL, MI_POOL_CUE_BALL, MI_PUNCHBAG, MI_IMY_GRAY_CRATE;
uint16 MI_FENCE; // not reset by InitModelIndices (TERAMATI)

// ---- recording stub state ----
static int32 g_rsResult;
static void* g_rsParam;
static int g_rsCalls;
static uint32 g_timer;
static bool g_gameResult;
static int g_gameCalls;

int32 RsRwInitialize(void* param) {
    g_rsCalls++;
    g_rsParam = param;
    return g_rsResult;
}
uint32 RsTimer() { return g_timer; }
bool CGame::InitialiseRenderWare() {
    g_gameCalls++;
    return g_gameResult;
}

// File stub: encoded peds.col bytes at 100, 200, 300, ...
static std::vector<uint8> g_encoded;
static long g_filePos;
static bool g_coordsExists;
static std::vector<std::string> g_openArgs;
static std::vector<std::pair<int32, int32>> g_seeks;
static std::vector<unsigned long long> g_closes;
static char g_line[128];

unsigned long long CFileMgr::OpenFile(const char* name,
                                      const char* mode) {
    g_openArgs.push_back(std::string(name) + "|" + mode);
    if (std::strcmp(name, "models\\coll\\peds.col") == 0)
        return 1;
    if (std::strcmp(name, "playercoords.txt") == 0 &&
        g_coordsExists)
        return 2;
    return 0;
}
bool CFileMgr::Seek(unsigned long long, int32 offset,
                    int32 whence) {
    g_seeks.push_back({offset, whence});
    g_filePos = whence == 0 ? offset : g_filePos + offset;
    return true;
}
int32 CFileMgr::ReadBytes(unsigned long long, char* buf,
                          int32 size) {
    for (int32 i = 0; i < size; i++) {
        long idx = (g_filePos - 100) / 100;
        buf[i] = (g_filePos >= 100 && (g_filePos - 100) % 100 == 0 &&
                  idx < (long)g_encoded.size())
                     ? (char)g_encoded[idx]
                     : 0;
        g_filePos++;
    }
    return size;
}
int32 CFileMgr::CloseFile(unsigned long long file) {
    g_closes.push_back(file);
    return 0;
}
char* CFileLoader::LoadLine(unsigned long long) { return g_line; }

static int g_loadSceneCalls;
static CVector g_loadScenePos;
void CStreaming::LoadScene(const CVector& posn) {
    g_loadSceneCalls++;
    g_loadScenePos = posn;
}

static int g_loadingCalls;
void LoadingScreen(const char*, const char*, const char*) {
    g_loadingCalls++;
}

// RenderWare stubs.
struct RwFrame {};
struct RwRaster {};
struct RwRGBAReal {
    float red, green, blue, alpha;
};
enum RwOpCombineType : int32 { rwCOMBINEPRECONCAT = 1 };

static RwCamera* g_camera;
static RwFrame* g_frame;
static std::vector<RwRaster*> g_rasters;
static std::vector<std::vector<int32>> g_rasterArgs;
static std::vector<RwCamera*> g_destroyed;
static std::vector<RpLight*> g_lights;
static std::vector<int32> g_lightTypes;
struct ColourRec {
    RpLight* light;
    float r, g, b;
};
static std::vector<ColourRec> g_colours;
static std::vector<std::pair<RpLight*, float>> g_radii;
static std::vector<RpLight*> g_added;
static RwFrame* g_rotateFrame;
static RwV3d g_rotateAxis;
static float g_rotateAngle;
static int32 g_rotateCombine;

RwCamera* RwCameraCreate() { return g_camera; }
RwFrame* RwFrameCreate() { return g_frame; }
void _rwObjectHasFrameSetFrame(void* object, RwFrame* frame) {
    *reinterpret_cast<RwFrame**>(static_cast<char*>(object) + 8) =
        frame;
}
RwRaster* RwRasterCreate(int32 w, int32 h, int32 depth,
                         int32 flags) {
    g_rasterArgs.push_back({w, h, depth, flags});
    size_t i = g_rasterArgs.size() - 1;
    return i < g_rasters.size() ? g_rasters[i] : nullptr;
}
void CameraDestroy(RwCamera* camera) {
    g_destroyed.push_back(camera);
}
RpLight* RpLightCreate(int32 type) {
    g_lightTypes.push_back(type);
    size_t i = g_lightTypes.size() - 1;
    return i < g_lights.size() ? g_lights[i] : nullptr;
}
RpLight* RpLightSetColor(RpLight* light,
                         const RwRGBAReal* colour) {
    g_colours.push_back(
        {light, colour->red, colour->green, colour->blue});
    return light;
}
RpLight* RpLightSetRadius(RpLight* light, float radius) {
    g_radii.push_back({light, radius});
    return light;
}
RwFrame* RwFrameRotate(RwFrame* frame, const RwV3d* axis,
                       float angle, RwOpCombineType combine) {
    g_rotateFrame = frame;
    g_rotateAxis = *axis;
    g_rotateAngle = angle;
    g_rotateCombine = combine;
    return frame;
}
RpWorld* RpWorldAddLight(RpWorld* world, RpLight* light) {
    g_added.push_back(light);
    return world;
}

static void ResetStubs() {
    g_rsResult = 1;
    g_rsParam = nullptr;
    g_rsCalls = 0;
    g_timer = 0;
    g_gameResult = true;
    g_gameCalls = 0;
    g_encoded.clear();
    g_filePos = 0;
    g_coordsExists = false;
    g_openArgs.clear();
    g_seeks.clear();
    g_closes.clear();
    g_line[0] = '\0';
    g_loadSceneCalls = 0;
    g_loadingCalls = 0;
    g_camera = nullptr;
    g_frame = nullptr;
    g_rasters.clear();
    g_rasterArgs.clear();
    g_destroyed.clear();
    g_lights.clear();
    g_lightTypes.clear();
    g_colours.clear();
    g_radii.clear();
    g_added.clear();
    pAmbient = pDirect = nullptr;
    pExtraDirectionals[0] = pExtraDirectionals[1] =
        pExtraDirectionals[2] = nullptr;
    CWorld::Players[0].pPed = nullptr;
    std::memset(version_name, 0x7F, sizeof(version_name));
}

static void Encode(const std::string& plain, bool terminate) {
    g_encoded.clear();
    for (char c : plain)
        g_encoded.push_back((uint8)(c + 0x17));
    if (terminate)
        g_encoded.push_back(0x17);
}

int main() {
    // Initialise3D / GameInit / DoHaspChecks
    ResetStubs();
    g_rsResult = 0;
    int marker;
    CHECK(Initialise3D(&marker) == 0);
    CHECK(g_rsParam == &marker && g_gameCalls == 0);
    ResetStubs();
    CHECK(Initialise3D(nullptr) == 1 && g_gameCalls == 1);
    g_gameResult = false;
    CHECK(Initialise3D(nullptr) == 0);
    ResetStubs();
    g_timer = 12345;
    GameInit();
    int first = std::rand();
    std::srand(12345);
    CHECK(first == std::rand());
    CHECK(g_rsParam == nullptr && g_gameCalls == 1);
    ResetStubs();
    g_rsResult = 0;
    g_timer = 777;
    GameInit(); // srand still runs when RsRwInitialize fails
    first = std::rand();
    std::srand(777);
    CHECK(first == std::rand() && g_gameCalls == 0);
    CHECK(DoHaspChecks() == true);

    // ValidateVersion: short version, terminator byte
    ResetStubs();
    Encode("grandtheftauto3XYZ", true);
    ValidateVersion();
    CHECK(g_openArgs.size() == 1 &&
          g_openArgs[0] == "models\\coll\\peds.col|rb");
    CHECK(std::strcmp(version_name, "XYZ") == 0);
    CHECK(g_seeks.size() == 19); // 100/0 + 18x 99/1
    CHECK(g_seeks[0] == std::make_pair(100, 0));
    CHECK(g_seeks[1] == std::make_pair(99, 1));
    CHECK(g_closes.size() == 1 && g_closes[0] == 1);
    CHECK(g_loadingCalls == 0);
    // ValidateVersion: full 128 bytes, no terminator, seek
    // still runs after the last byte; version_name unterminated
    ResetStubs();
    Encode("grandtheftauto3" + std::string(113, 'A'), false);
    ValidateVersion();
    CHECK(g_seeks.size() == 129);
    bool allA = true;
    for (int i = 0; i < 0x40; i++)
        allA = allA && version_name[i] == 'A';
    CHECK(allA);
    CHECK(g_closes.size() == 1);

    // CameraCreate
    alignas(8) static char camBuf[0x90];
    alignas(8) static char frameBuf[0xC8];
    alignas(8) static char rasterBuf[2][0x48];
    auto* camera = reinterpret_cast<RwCamera*>(camBuf);
    auto* frame = reinterpret_cast<RwFrame*>(frameBuf);
    auto* raster0 = reinterpret_cast<RwRaster*>(rasterBuf[0]);
    auto* raster1 = reinterpret_cast<RwRaster*>(rasterBuf[1]);
    auto slot = [&](int32 off) {
        return *reinterpret_cast<void**>(camBuf + off);
    };
    auto setupCam = [&]() {
        ResetStubs();
        std::memset(camBuf, 0, sizeof(camBuf));
        std::memset(rasterBuf, 0, sizeof(rasterBuf));
        *reinterpret_cast<void**>(rasterBuf[0]) = rasterBuf[0];
        *reinterpret_cast<void**>(rasterBuf[1]) = rasterBuf[1];
        g_camera = camera;
        g_frame = frame;
        g_rasters = {raster0, raster1};
    };
    setupCam();
    CHECK(CameraCreate(1920, 1080, 1) == camera);
    CHECK(g_rasterArgs.size() == 2);
    CHECK(g_rasterArgs[0] ==
          (std::vector<int32>{1920, 1080, 0, 2}));
    CHECK(g_rasterArgs[1] ==
          (std::vector<int32>{1920, 1080, 0, 1}));
    CHECK(slot(8) == frameBuf && slot(0x80) == rasterBuf[0] &&
          slot(0x88) == rasterBuf[1]);
    CHECK(g_destroyed.empty());
    setupCam();
    CHECK(CameraCreate(640, 480, 0) == camera);
    CHECK(g_rasterArgs.size() == 1 && g_destroyed.empty());
    setupCam();
    g_camera = nullptr;
    CHECK(CameraCreate(640, 480, 1) == nullptr);
    CHECK(g_destroyed.size() == 1 && g_destroyed[0] == nullptr);
    CHECK(g_rasterArgs.empty());
    setupCam();
    g_frame = nullptr;
    CHECK(CameraCreate(640, 480, 0) == nullptr);
    CHECK(g_destroyed.size() == 1 && g_destroyed[0] == camera);
    setupCam();
    g_rasters = {nullptr, raster1};
    CHECK(CameraCreate(640, 480, 0) == nullptr &&
          g_destroyed.size() == 1);
    setupCam();
    *reinterpret_cast<void**>(rasterBuf[0]) = nullptr;
    CHECK(CameraCreate(640, 480, 0) == nullptr &&
          g_destroyed.size() == 1);
    setupCam();
    g_rasters = {raster0, nullptr};
    CHECK(CameraCreate(640, 480, 1) == nullptr &&
          g_destroyed.size() == 1);
    setupCam();
    *reinterpret_cast<void**>(rasterBuf[1]) = nullptr;
    CHECK(CameraCreate(640, 480, 1) == nullptr &&
          g_destroyed.size() == 1);

    // LightsCreate
    ResetStubs();
    CHECK(LightsCreate(nullptr) == nullptr);
    CHECK(g_lightTypes.empty() && g_added.empty());
    alignas(8) static char lightBuf[5][0x68];
    alignas(8) static char worldBuf[0xA8];
    auto* world = reinterpret_cast<RpWorld*>(worldBuf);
    for (int i = 0; i < 5; i++) {
        std::memset(lightBuf[i], 0x55, 0x68);
        g_lights.push_back(
            reinterpret_cast<RpLight*>(lightBuf[i]));
    }
    g_frame = frame;
    CHECK(LightsCreate(world) == world);
    CHECK(g_lightTypes == (std::vector<int32>{2, 1, 1, 1, 1}));
    CHECK(pAmbient == g_lights[0] && pDirect == g_lights[1]);
    CHECK(pExtraDirectionals[0] == g_lights[2] &&
          pExtraDirectionals[1] == g_lights[3] &&
          pExtraDirectionals[2] == g_lights[4]);
    CHECK((uint8)lightBuf[0][2] == 1 &&
          (uint8)lightBuf[1][2] == 1);
    CHECK((uint8)lightBuf[2][2] == 0 &&
          (uint8)lightBuf[3][2] == 0 &&
          (uint8)lightBuf[4][2] == 0);
    CHECK(g_colours.size() == 5);
    CHECK(g_colours[0].r == 0.25f && g_colours[0].g == 0.25f &&
          g_colours[0].b == 0.2f);
    CHECK(g_colours[1].r == 1.0f && g_colours[1].g == 0.85f &&
          g_colours[1].b == 0.45f);
    for (int i = 2; i < 5; i++)
        CHECK(g_colours[i].r == 1.0f && g_colours[i].g == 0.5f &&
              g_colours[i].b == 0.0f);
    CHECK(g_radii.size() == 4); // direct + 3 extra, not ambient
    for (auto& r : g_radii)
        CHECK(r.second == 2.0f);
    CHECK(g_radii[0].first == pDirect);
    CHECK(g_rotateFrame == frame && g_rotateAxis.x == 1.0f &&
          g_rotateAxis.y == 1.0f && g_rotateAxis.z == 0.0f &&
          g_rotateAngle == 160.0f && g_rotateCombine == 1);
    CHECK(g_added == g_lights); // ambient, direct, extra x3

    // InitModelIndices
    MI_TRAFFICLIGHTS = 0x1234, MI_TRAFFICLIGHTS_VERTICAL = 0x1234, MI_TRAFFICLIGHTS_MIAMI = 0x1234, MI_TRAFFICLIGHTS_VEGAS = 0x1234;
    MI_TRAFFICLIGHTS_TWOVERTICAL = 0x1234, MI_SINGLESTREETLIGHTS1 = 0x1234, MI_SINGLESTREETLIGHTS2 = 0x1234, MI_SINGLESTREETLIGHTS3 = 0x1234;
    MI_DOUBLESTREETLIGHTS = 0x1234, MI_STREETLAMP1 = 0x1234, MI_STREETLAMP2 = 0x1234, MODELID_CRANE_1 = 0x1234;
    MODELID_CRANE_2 = 0x1234, MODELID_CRANE_3 = 0x1234, MODELID_CRANE_4 = 0x1234, MODELID_CRANE_5 = 0x1234;
    MODELID_CRANE_6 = 0x1234, MI_PARKINGMETER = 0x1234, MI_PARKINGMETER2 = 0x1234, MI_MALLFAN = 0x1234;
    MI_HOTELFAN_NIGHT = 0x1234, MI_HOTELFAN_DAY = 0x1234, MI_HOTROOMFAN = 0x1234, MI_PHONEBOOTH1 = 0x1234;
    MI_WASTEBIN = 0x1234, MI_BIN = 0x1234, MI_POSTBOX1 = 0x1234, MI_NEWSSTAND = 0x1234;
    MI_TRAFFICCONE = 0x1234, MI_DUMP1 = 0x1234, MI_ROADWORKBARRIER1 = 0x1234, MI_ROADBLOCKFUCKEDCAR1 = 0x1234;
    MI_ROADBLOCKFUCKEDCAR2 = 0x1234, MI_BUSSIGN1 = 0x1234, MI_NOPARKINGSIGN1 = 0x1234, MI_PHONESIGN = 0x1234;
    MI_FIRE_HYDRANT = 0x1234, MI_COLLECTABLE1 = 0x1234, MI_MONEY = 0x1234, MI_CARMINE = 0x1234;
    MI_NAUTICALMINE = 0x1234, MI_TELLY = 0x1234, MI_BRIEFCASE = 0x1234, MI_GLASS1 = 0x1234;
    MI_GLASS8 = 0x1234, MI_EXPLODINGBARREL = 0x1234, MI_PICKUP_ADRENALINE = 0x1234, MI_PICKUP_BODYARMOUR = 0x1234;
    MI_PICKUP_INFO = 0x1234, MI_PICKUP_HEALTH = 0x1234, MI_PICKUP_PROPERTY = 0x1234, MI_PICKUP_PROPERTY_FORSALE = 0x1234;
    MI_PICKUP_BONUS = 0x1234, MI_PICKUP_BRIBE = 0x1234, MI_PICKUP_KILLFRENZY = 0x1234, MI_PICKUP_CAMERA = 0x1234;
    MI_PICKUP_PARACHUTE = 0x1234, MI_PICKUP_REVENUE = 0x1234, MI_PICKUP_SAVEGAME = 0x1234, MI_PICKUP_CLOTHES = 0x1234;
    MI_PICKUP_2P_KILLFRENZY = 0x1234, MI_PICKUP_2P_COOP = 0x1234, MI_BOLLARDLIGHT = 0x1234, MI_PARACHUTE_BACKPACK = 0x1234;
    MI_OYSTER = 0x1234, MI_HORSESHOE = 0x1234, MI_LAMPPOST1 = 0x1234, MI_MLAMPPOST = 0x1234;
    MI_BARRIER1 = 0x1234, MI_LITTLEHA_POLICE = 0x1234, MI_TELPOLE02 = 0x1234, MI_TRAFFICLIGHT01 = 0x1234;
    MI_PARKBENCH = 0x1234, MI_LIGHTBEAM = 0x1234, MI_AIRPORTRADAR = 0x1234, MI_RCBOMB = 0x1234;
    MI_BEACHBALL = 0x1234, MI_SANDCASTLE1 = 0x1234, MI_SANDCASTLE2 = 0x1234, MI_JELLYFISH = 0x1234;
    MI_JELLYFISH01 = 0x1234, MI_FISH1SINGLE = 0x1234, MI_FISH1S = 0x1234, MI_FISH2SINGLE = 0x1234;
    MI_FISH2S = 0x1234, MI_FISH3SINGLE = 0x1234, MI_FISH3S = 0x1234, MI_TURTLE = 0x1234;
    MI_DOLPHIN = 0x1234, MI_SHARK = 0x1234, MI_SUBMARINE = 0x1234, MI_ESCALATORSTEP = 0x1234;
    MI_ESCALATORSTEP8 = 0x1234, MI_LOUNGE_WOOD_UP = 0x1234, MI_LOUNGE_TOWEL_UP = 0x1234, MI_LOUNGE_WOOD_DN = 0x1234;
    MI_LOTION = 0x1234, MI_BEACHTOWEL01 = 0x1234, MI_BEACHTOWEL02 = 0x1234, MI_BEACHTOWEL03 = 0x1234;
    MI_BEACHTOWEL04 = 0x1234, MI_BLIMP_NIGHT = 0x1234, MI_BLIMP_DAY = 0x1234, MI_YT_MAIN_BODY = 0x1234;
    MI_YT_MAIN_BODY2 = 0x1234, MI_TRAFFICLIGHTS_3 = 0x1234, MI_TRAFFICLIGHTS_4 = 0x1234, MI_TRAFFICLIGHTS_5 = 0x1234;
    MI_TRAFFICLIGHTS_GAY = 0x1234, MI_IMY_SHASH_WALL = 0x1234, MI_HYDRAULICS = 0x1234, MI_STEREO_UPGRADE = 0x1234;
    MI_BASKETBALL = 0x1234, MI_POOL_CUE_BALL = 0x1234, MI_PUNCHBAG = 0x1234, MI_IMY_GRAY_CRATE = 0x1234;
    MI_FENCE = 0x1234;
    InitModelIndices();
    CHECK(MI_TRAFFICLIGHTS == 0xFFFF && MI_TRAFFICLIGHTS_VERTICAL == 0xFFFF);
    CHECK(MI_TRAFFICLIGHTS_MIAMI == 0xFFFF && MI_TRAFFICLIGHTS_VEGAS == 0xFFFF);
    CHECK(MI_TRAFFICLIGHTS_TWOVERTICAL == 0xFFFF && MI_SINGLESTREETLIGHTS1 == 0xFFFF);
    CHECK(MI_SINGLESTREETLIGHTS2 == 0xFFFF && MI_SINGLESTREETLIGHTS3 == 0xFFFF);
    CHECK(MI_DOUBLESTREETLIGHTS == 0xFFFF && MI_STREETLAMP1 == 0xFFFF);
    CHECK(MI_STREETLAMP2 == 0xFFFF && MODELID_CRANE_1 == 0xFFFF);
    CHECK(MODELID_CRANE_2 == 0xFFFF && MODELID_CRANE_3 == 0xFFFF);
    CHECK(MODELID_CRANE_4 == 0xFFFF && MODELID_CRANE_5 == 0xFFFF);
    CHECK(MODELID_CRANE_6 == 0xFFFF && MI_PARKINGMETER == 0xFFFF);
    CHECK(MI_PARKINGMETER2 == 0xFFFF && MI_MALLFAN == 0xFFFF);
    CHECK(MI_HOTELFAN_NIGHT == 0xFFFF && MI_HOTELFAN_DAY == 0xFFFF);
    CHECK(MI_HOTROOMFAN == 0xFFFF && MI_PHONEBOOTH1 == 0xFFFF);
    CHECK(MI_WASTEBIN == 0xFFFF && MI_BIN == 0xFFFF);
    CHECK(MI_POSTBOX1 == 0xFFFF && MI_NEWSSTAND == 0xFFFF);
    CHECK(MI_TRAFFICCONE == 0xFFFF && MI_DUMP1 == 0xFFFF);
    CHECK(MI_ROADWORKBARRIER1 == 0xFFFF && MI_ROADBLOCKFUCKEDCAR1 == 0xFFFF);
    CHECK(MI_ROADBLOCKFUCKEDCAR2 == 0xFFFF && MI_BUSSIGN1 == 0xFFFF);
    CHECK(MI_NOPARKINGSIGN1 == 0xFFFF && MI_PHONESIGN == 0xFFFF);
    CHECK(MI_FIRE_HYDRANT == 0xFFFF && MI_COLLECTABLE1 == 0xFFFF);
    CHECK(MI_MONEY == 0xFFFF && MI_CARMINE == 0xFFFF);
    CHECK(MI_NAUTICALMINE == 0xFFFF && MI_TELLY == 0xFFFF);
    CHECK(MI_BRIEFCASE == 0xFFFF && MI_GLASS1 == 0xFFFF);
    CHECK(MI_GLASS8 == 0xFFFF && MI_EXPLODINGBARREL == 0xFFFF);
    CHECK(MI_PICKUP_ADRENALINE == 0xFFFF && MI_PICKUP_BODYARMOUR == 0xFFFF);
    CHECK(MI_PICKUP_INFO == 0xFFFF && MI_PICKUP_HEALTH == 0xFFFF);
    CHECK(MI_PICKUP_PROPERTY == 0xFFFF && MI_PICKUP_PROPERTY_FORSALE == 0xFFFF);
    CHECK(MI_PICKUP_BONUS == 0xFFFF && MI_PICKUP_BRIBE == 0xFFFF);
    CHECK(MI_PICKUP_KILLFRENZY == 0xFFFF && MI_PICKUP_CAMERA == 0xFFFF);
    CHECK(MI_PICKUP_PARACHUTE == 0xFFFF && MI_PICKUP_REVENUE == 0xFFFF);
    CHECK(MI_PICKUP_SAVEGAME == 0xFFFF && MI_PICKUP_CLOTHES == 0xFFFF);
    CHECK(MI_PICKUP_2P_KILLFRENZY == 0xFFFF && MI_PICKUP_2P_COOP == 0xFFFF);
    CHECK(MI_BOLLARDLIGHT == 0xFFFF && MI_PARACHUTE_BACKPACK == 0xFFFF);
    CHECK(MI_OYSTER == 0xFFFF && MI_HORSESHOE == 0xFFFF);
    CHECK(MI_LAMPPOST1 == 0xFFFF && MI_MLAMPPOST == 0xFFFF);
    CHECK(MI_BARRIER1 == 0xFFFF && MI_LITTLEHA_POLICE == 0xFFFF);
    CHECK(MI_TELPOLE02 == 0xFFFF && MI_TRAFFICLIGHT01 == 0xFFFF);
    CHECK(MI_PARKBENCH == 0xFFFF && MI_LIGHTBEAM == 0xFFFF);
    CHECK(MI_AIRPORTRADAR == 0xFFFF && MI_RCBOMB == 0xFFFF);
    CHECK(MI_BEACHBALL == 0xFFFF && MI_SANDCASTLE1 == 0xFFFF);
    CHECK(MI_SANDCASTLE2 == 0xFFFF && MI_JELLYFISH == 0xFFFF);
    CHECK(MI_JELLYFISH01 == 0xFFFF && MI_FISH1SINGLE == 0xFFFF);
    CHECK(MI_FISH1S == 0xFFFF && MI_FISH2SINGLE == 0xFFFF);
    CHECK(MI_FISH2S == 0xFFFF && MI_FISH3SINGLE == 0xFFFF);
    CHECK(MI_FISH3S == 0xFFFF && MI_TURTLE == 0xFFFF);
    CHECK(MI_DOLPHIN == 0xFFFF && MI_SHARK == 0xFFFF);
    CHECK(MI_SUBMARINE == 0xFFFF && MI_ESCALATORSTEP == 0xFFFF);
    CHECK(MI_ESCALATORSTEP8 == 0xFFFF && MI_LOUNGE_WOOD_UP == 0xFFFF);
    CHECK(MI_LOUNGE_TOWEL_UP == 0xFFFF && MI_LOUNGE_WOOD_DN == 0xFFFF);
    CHECK(MI_LOTION == 0xFFFF && MI_BEACHTOWEL01 == 0xFFFF);
    CHECK(MI_BEACHTOWEL02 == 0xFFFF && MI_BEACHTOWEL03 == 0xFFFF);
    CHECK(MI_BEACHTOWEL04 == 0xFFFF && MI_BLIMP_NIGHT == 0xFFFF);
    CHECK(MI_BLIMP_DAY == 0xFFFF && MI_YT_MAIN_BODY == 0xFFFF);
    CHECK(MI_YT_MAIN_BODY2 == 0xFFFF && MI_TRAFFICLIGHTS_3 == 0xFFFF);
    CHECK(MI_TRAFFICLIGHTS_4 == 0xFFFF && MI_TRAFFICLIGHTS_5 == 0xFFFF);
    CHECK(MI_TRAFFICLIGHTS_GAY == 0xFFFF && MI_IMY_SHASH_WALL == 0xFFFF);
    CHECK(MI_HYDRAULICS == 0xFFFF && MI_STEREO_UPGRADE == 0xFFFF);
    CHECK(MI_BASKETBALL == 0xFFFF && MI_POOL_CUE_BALL == 0xFFFF);
    CHECK(MI_PUNCHBAG == 0xFFFF && MI_IMY_GRAY_CRATE == 0xFFFF);
    CHECK(MI_FENCE == 0x1234);

    // ReadPlayerCoordsFile
    alignas(8) static char pedBuf[0x100];
    alignas(8) static char matrixBuf[0x50];
    auto pedPos = [&](int32 off) {
        return reinterpret_cast<float*>(pedBuf + off);
    };
    ResetStubs();
    ReadPlayerCoordsFile(); // missing file: silent, no close
    CHECK(g_closes.empty() && g_loadSceneCalls == 0);
    ResetStubs();
    g_coordsExists = true;
    std::strcpy(g_line, "1.5 2.5");
    CWorld::Players[0].pPed =
        reinterpret_cast<CPed*>(pedBuf);
    ReadPlayerCoordsFile(); // only 2 floats
    CHECK(g_closes.size() == 1 && g_loadSceneCalls == 0);
    ResetStubs();
    g_coordsExists = true;
    std::strcpy(g_line, "1.5 2.5 3.5");
    ReadPlayerCoordsFile(); // pPed null
    CHECK(g_closes.size() == 1 && g_loadSceneCalls == 0);
    ResetStubs();
    g_coordsExists = true;
    std::strcpy(g_line, "1.5 -2.5 3.5");
    std::memset(pedBuf, 0, sizeof(pedBuf));
    CWorld::Players[0].pPed =
        reinterpret_cast<CPed*>(pedBuf);
    ReadPlayerCoordsFile(); // no matrix: transform pos at +8
    CHECK(g_loadSceneCalls == 1 && g_loadScenePos.x == 1.5f &&
          g_loadScenePos.y == -2.5f && g_loadScenePos.z == 3.5f);
    CHECK(pedPos(8)[0] == 1.5f && pedPos(8)[1] == -2.5f &&
          pedPos(8)[2] == 3.5f);
    CHECK(g_closes.size() == 1 && g_closes[0] == 2);
    ResetStubs();
    g_coordsExists = true;
    std::strcpy(g_line, "4 5 6");
    std::memset(pedBuf, 0, sizeof(pedBuf));
    std::memset(matrixBuf, 0, sizeof(matrixBuf));
    *reinterpret_cast<char**>(pedBuf + 0x18) = matrixBuf;
    CWorld::Players[0].pPed =
        reinterpret_cast<CPed*>(pedBuf);
    ReadPlayerCoordsFile(); // matrix pos at +0x30
    float* mpos = reinterpret_cast<float*>(matrixBuf + 0x30);
    CHECK(mpos[0] == 4.0f && mpos[1] == 5.0f && mpos[2] == 6.0f);
    CHECK(pedPos(8)[0] == 0.0f && pedPos(8)[1] == 0.0f &&
          pedPos(8)[2] == 0.0f);

    if (failures == 0)
        std::printf("test_init_overlay: all checks passed\n");
    return failures ? 1 : 0;
}
