// SurfaceInfos_c — original Core/SurfaceTable.cpp. Reimplemented from
// the arm64 disassembly at 0x4FFD70..0x501E6C of the locked target
// build (SHA-256 in docs/TARGET.md). Status: reversed, NOT verified.
//
// External dependencies, not yet reversed in this repo. Declared with
// asm labels (same pattern as AnimManager.cpp) because placeholder
// CFileMgr classes already exist in Animation/MemoryHeap.h and
// Collision/ColAccel.h and would collide:
//   CFileMgr::SetDir     _ZN8CFileMgr6SetDirEPKc       @ 0x4D293C
//   CFileMgr::OpenFile   _ZN8CFileMgr8OpenFileEPKcS1_  @ 0x4D2B74
//   CFileMgr::CloseFile  _ZN8CFileMgr9CloseFileEy       @ 0x4D2F4C
//   CFileLoader::LoadLine _ZN11CFileLoader8LoadLineEy  @ 0x4D007C
//   CWeather::WetRoads  _ZN8CWeather8WetRoadsE        @ 0xD21700
#include "SurfaceInfos.h"

#include <cstdio>
#include <cstring>

void CFileMgr_SetDir(const char* dir) asm("_ZN8CFileMgr6SetDirEPKc");
unsigned long long CFileMgr_OpenFile(const char* name, const char* mode)
    asm("_ZN8CFileMgr8OpenFileEPKcS1_");
void CFileMgr_CloseFile(unsigned long long file)
    asm("_ZN8CFileMgr9CloseFileEy");
char* CFileLoader_LoadLine(unsigned long long file)
    asm("_ZN11CFileLoader8LoadLineEy");
extern float CWeather_WetRoads asm("_ZN8CWeather8WetRoadsE");

SurfaceInfos_c::SurfaceInfos_c() {}
SurfaceInfos_c::~SurfaceInfos_c() {}

void SurfaceInfos_c::Init() {
    // Only m_surfaceInfos is cleared; m_adhesiveLimitTable keeps
    // whatever it held until LoadAdhesiveLimits overwrites it
    // (TERAMATI 0x4FFD88: memset(this + 0x90, 0, 0x9CC)).
    std::memset(m_surfaceInfos, 0, sizeof(m_surfaceInfos));
    LoadAdhesiveLimits();
    LoadSurfaceInfos();
    LoadSurfaceAudioInfos();
}

void SurfaceInfos_c::LoadAdhesiveLimits() {
    CFileMgr_SetDir("");
    unsigned long long file = CFileMgr_OpenFile("data\\surface.dat", "rb");
    char* line = CFileLoader_LoadLine(file);
    int32 row = 0;
    while (line) {
        if (line[0] == ';' || line[0] == '\0') {
            line = CFileLoader_LoadLine(file);
            continue;
        }
        // Group name is read and thrown away; row order alone decides
        // the group. Buffer size INFERENSI from the stack frame.
        char name[256];
        std::sscanf(line, "%s", name);
        char* p = line;
        while (*p != ' ' && *p != '\t')
            ++p;
        // Row r holds r+1 values (lower triangle), mirrored into the
        // transpose cell. No bound check on row: a 7th data line
        // writes past the 36-float table into m_surfaceInfos
        // (TERAMATI 0x4FFE88..0x4FFF3C).
        for (int32 i = 0; i < row + 1; ++i) {
            while (*p == ' ' || *p == '\t')
                ++p;
            float value = 0.0f;
            // A '-' token is never scanned: it stays 0.0f, which is
            // how the data file marks empty cells (TERAMATI
            // 0x4FFEB4..0x4FFEC0; negative values are impossible).
            if (*p != '-')
                std::sscanf(p, "%f", &value);
            // Skip to the next ' ' or end of line. A tab inside the
            // token does not stop the scan (TERAMATI mask bits 0/32
            // at 0x4FFEDC..0x4FFEF0).
            while (*p != ' ' && *p != '\0')
                ++p;
            m_adhesiveLimitTable[row * 6 + i] = value;
            m_adhesiveLimitTable[i * 6 + row] = value;
        }
        ++row;
        line = CFileLoader_LoadLine(file);
    }
    CFileMgr_CloseFile(file);
}

void SurfaceInfos_c::LoadSurfaceInfos() {
    unsigned long long file = CFileMgr_OpenFile("data\\surfinfo.dat", "r");
    char* line = CFileLoader_LoadLine(file);
    while (line) {
        if (line[0] != '#' && line[0] != '\0') {
            // 32-byte token buffers (TERAMATI stack layout); sscanf
            // has no width limits, like the original.
            char name[32], adhesion[32], skidmark[32], friction[32],
                bullet[32];
            float tyreGrip, wetMult;
            int32 softLanding, seeThrough, shootThrough, sand, water,
                shallowWater, beach, steepSlope, glass, stairs,
                skateable, pavement, roughness, flammability, sparks,
                cantSprint, footsteps, footDust, carDirty, carClean,
                wheelGrass, wheelGravel, wheelMud, wheelDust, wheelSand,
                wheelSpray, plants, objects, canClimb;
            std::sscanf(line,
                        "%s %s %f %f %s %s %d %d %d %d %d %d %d %d %d %d "
                        "%d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d "
                        "%d %d %d %s",
                        name, adhesion, &tyreGrip, &wetMult, skidmark,
                        friction, &softLanding, &seeThrough, &shootThrough,
                        &sand, &water, &shallowWater, &beach, &steepSlope,
                        &glass, &stairs, &skateable, &pavement, &roughness,
                        &flammability, &sparks, &cantSprint, &footsteps,
                        &footDust, &carDirty, &carClean, &wheelGrass,
                        &wheelGravel, &wheelMud, &wheelDust, &wheelSand,
                        &wheelSpray, &plants, &objects, &canClimb, bullet);
            SurfaceInfo_t& info = m_surfaceInfos[GetSurfaceIdFromName(name)];

            // An unrecognised token leaves the field untouched (no
            // else branch in the original, TERAMATI 0x500124..).
            if (!std::strcmp(adhesion, "RUBBER"))
                info.adhesionGroup = 0;
            else if (!std::strcmp(adhesion, "HARD"))
                info.adhesionGroup = 1;
            else if (!std::strcmp(adhesion, "ROAD"))
                info.adhesionGroup = 2;
            else if (!std::strcmp(adhesion, "LOOSE"))
                info.adhesionGroup = 3;
            else if (!std::strcmp(adhesion, "SAND"))
                info.adhesionGroup = 4;
            else if (!std::strcmp(adhesion, "WET"))
                info.adhesionGroup = 5;

            info.tyreGrip = static_cast<int8>(tyreGrip * 10.0f);
            info.wetMult = static_cast<int8>(wetMult * 100.0f);

            // Loader stores the eSkidmarkType values directly
            // (batch64: A/B batch63 init GRASS_SHORT_LUSH MUDDY
            // entry byte+2 orig 0x2B = adhesion 3 | skid 1<<3 |
            // friction 1<<5, rev lama 0x33 skid 2; klaim lama
            // "SANDY=1/MUDDY=2 swapped" terbukti keliru).
            if (!std::strcmp(skidmark, "DEFAULT"))
                info.skidmarkType = 0;
            else if (!std::strcmp(skidmark, "MUDDY"))
                info.skidmarkType = 1;
            else if (!std::strcmp(skidmark, "SANDY"))
                info.skidmarkType = 2;

            if (!std::strcmp(friction, "NONE"))
                info.frictionEffect = 0;
            else if (!std::strcmp(friction, "SPARKS"))
                info.frictionEffect = 1;

            if (!std::strcmp(bullet, "NONE"))
                info.bulletFx = 0;
            else if (!std::strcmp(bullet, "SPARKS"))
                info.bulletFx = 1;
            else if (!std::strcmp(bullet, "SAND"))
                info.bulletFx = 2;
            else if (!std::strcmp(bullet, "WOOD"))
                info.bulletFx = 3;
            else if (!std::strcmp(bullet, "DUST"))
                info.bulletFx = 4;

            // Bitfield assignment truncates like the original's
            // ubfiz/and-1 for 27 of the 29 values. makesCarDirty and
            // canClimb were ORed in unmasked (0x5004AC/0x50051C), so a
            // value > 1 in the file would leak into higher bits
            // there; not reproduced (data files hold 0/1).
            info.isSoftLanding = softLanding;
            info.isSeeThrough = seeThrough;
            info.isShootThrough = shootThrough;
            info.isSand = sand;
            info.isWater = water;
            info.isShallowWater = shallowWater;
            info.isBeach = beach;
            info.isSteepSlope = steepSlope;
            info.isGlass = glass;
            info.isStairs = stairs;
            info.isSkateable = skateable;
            info.isPavement = pavement;
            info.roughness = roughness;
            info.flammability = flammability;
            info.createsSparks = sparks;
            info.cantSprintOn = cantSprint;
            info.leavesFootsteps = footsteps;
            info.producesFootDust = footDust;
            info.makesCarDirty = carDirty;
            info.makesCarClean = carClean;
            info.createsWheelGrass = wheelGrass;
            info.createsWheelGravel = wheelGravel;
            info.createsWheelMud = wheelMud;
            info.createsWheelDust = wheelDust;
            info.createsWheelSand = wheelSand;
            info.createsWheelSpray = wheelSpray;
            info.createsPlants = plants;
            info.createsObjects = objects;
            info.canClimb = canClimb;
        }
        line = CFileLoader_LoadLine(file);
    }
    CFileMgr_CloseFile(file);
}

void SurfaceInfos_c::LoadSurfaceAudioInfos() {
    unsigned long long file = CFileMgr_OpenFile("data\\surfaud.dat", "r");
    char* line = CFileLoader_LoadLine(file);
    while (line) {
        if (line[0] != '#' && line[0] != '\0') {
            char name[64]; // size INFERENSI from the stack frame
            int32 concrete, grass, sand, gravel, wood, water, metal,
                longGrass, tile;
            std::sscanf(line, "%s %d %d %d %d %d %d %d %d %d", name,
                        &concrete, &grass, &sand, &gravel, &wood, &water,
                        &metal, &longGrass, &tile);
            SurfaceInfo_t& info = m_surfaceInfos[GetSurfaceIdFromName(name)];
            info.isAudioConcrete = concrete;
            info.isAudioGrass = grass;
            info.isAudioSand = sand;
            info.isAudioGravel = gravel;
            info.isAudioWood = wood;
            info.isAudioWater = water;
            info.isAudioMetal = metal;
            info.isAudioLongGrass = longGrass;
            info.isAudioTile = tile;
        }
        line = CFileLoader_LoadLine(file);
    }
    CFileMgr_CloseFile(file);
}

uint32 SurfaceInfos_c::GetSurfaceIdFromName(char* name) {
    // The original is a 179-long strcmp chain in id order
    // (0x5006F4..0x501508); a table loop is observably the same.
    // Names extracted from the locked binary's .rodata.
    static const char* const names[] = {
        "DEFAULT", "TARMAC", "TARMAC_FUCKED", "TARMAC_REALLYFUCKED",
        "PAVEMENT", "PAVEMENT_FUCKED", "GRAVEL", "FUCKED_CONCRETE",
        "PAINTED_GROUND", "GRASS_SHORT_LUSH", "GRASS_MEDIUM_LUSH", "GRASS_LONG_LUSH",
        "GRASS_SHORT_DRY", "GRASS_MEDIUM_DRY", "GRASS_LONG_DRY", "GOLFGRASS_ROUGH",
        "GOLFGRASS_SMOOTH", "STEEP_SLIDYGRASS", "STEEP_CLIFF", "FLOWERBED",
        "MEADOW", "WASTEGROUND", "WOODLANDGROUND", "VEGETATION",
        "MUD_WET", "MUD_DRY", "DIRT", "DIRTTRACK",
        "SAND_DEEP", "SAND_MEDIUM", "SAND_COMPACT", "SAND_ARID",
        "SAND_MORE", "SAND_BEACH", "CONCRETE_BEACH", "ROCK_DRY",
        "ROCK_WET", "ROCK_CLIFF", "WATER_RIVERBED", "WATER_SHALLOW",
        "CORNFIELD", "HEDGE", "WOOD_CRATES", "WOOD_SOLID",
        "WOOD_THIN", "GLASS", "GLASS_WINDOWS_LARGE", "GLASS_WINDOWS_SMALL",
        "EMPTY1", "EMPTY2", "GARAGE_DOOR", "THICK_METAL_PLATE",
        "SCAFFOLD_POLE", "LAMP_POST", "METAL_GATE", "METAL_CHAIN_FENCE",
        "GIRDER", "FIRE_HYDRANT", "CONTAINER", "NEWS_VENDOR",
        "WHEELBASE", "CARDBOARDBOX", "PED", "CAR",
        "CAR_PANEL", "CAR_MOVINGCOMPONENT", "TRANSPARENT_CLOTH", "RUBBER",
        "PLASTIC", "TRANSPARENT_STONE", "WOOD_BENCH", "CARPET",
        "FLOORBOARD", "STAIRSWOOD", "P_SAND", "P_SAND_DENSE",
        "P_SAND_ARID", "P_SAND_COMPACT", "P_SAND_ROCKY", "P_SANDBEACH",
        "P_GRASS_SHORT", "P_GRASS_MEADOW", "P_GRASS_DRY", "P_WOODLAND",
        "P_WOODDENSE", "P_ROADSIDE", "P_ROADSIDEDES", "P_FLOWERBED",
        "P_WASTEGROUND", "P_CONCRETE", "P_OFFICEDESK", "P_711SHELF1",
        "P_711SHELF2", "P_711SHELF3", "P_RESTUARANTTABLE", "P_BARTABLE",
        "P_UNDERWATERLUSH", "P_UNDERWATERBARREN", "P_UNDERWATERCORAL", "P_UNDERWATERDEEP",
        "P_RIVERBED", "P_RUBBLE", "P_BEDROOMFLOOR", "P_KIRCHENFLOOR",
        "P_LIVINGRMFLOOR", "P_CORRIDORFLOOR", "P_711FLOOR", "P_FASTFOODFLOOR",
        "P_SKANKYFLOOR", "P_MOUNTAIN", "P_MARSH", "P_BUSHY",
        "P_BUSHYMIX", "P_BUSHYDRY", "P_BUSHYMID", "P_GRASSWEEFLOWERS",
        "P_GRASSDRYTALL", "P_GRASSLUSHTALL", "P_GRASSGRNMIX", "P_GRASSBRNMIX",
        "P_GRASSLOW", "P_GRASSROCKY", "P_GRASSSMALLTREES", "P_DIRTROCKY",
        "P_DIRTWEEDS", "P_GRASSWEEDS", "P_RIVEREDGE", "P_POOLSIDE",
        "P_FORESTSTUMPS", "P_FORESTSTICKS", "P_FORRESTLEAVES", "P_DESERTROCKS",
        "P_FORRESTDRY", "P_SPARSEFLOWERS", "P_BUILDINGSITE", "P_DOCKLANDS",
        "P_INDUSTRIAL", "P_INDUSTJETTY", "P_CONCRETELITTER", "P_ALLEYRUBISH",
        "P_JUNKYARDPILES", "P_JUNKYARDGRND", "P_DUMP", "P_CACTUSDENSE",
        "P_AIRPORTGRND", "P_CORNFIELD", "P_GRASSLIGHT", "P_GRASSLIGHTER",
        "P_GRASSLIGHTER2", "P_GRASSMID1", "P_GRASSMID2", "P_GRASSDARK",
        "P_GRASSDARK2", "P_GRASSDIRTMIX", "P_RIVERBEDSTONE", "P_RIVERBEDSHALLOW",
        "P_RIVERBEDWEEDS", "P_SEAWEED", "DOOR", "PLASTICBARRIER",
        "PARKGRASS", "STAIRSSTONE", "STAIRSMETAL", "STAIRSCARPET",
        "FLOORMETAL", "FLOORCONCRETE", "BIN_BAG", "THIN_METAL_SHEET",
        "METAL_BARREL", "PLASTIC_CONE", "PLASTIC_DUMPSTER", "METAL_DUMPSTER",
        "WOOD_PICKET_FENCE", "WOOD_SLATTED_FENCE", "WOOD_RANCH_FENCE", "UNBREAKABLE_GLASS",
        "HAY_BALE", "GORE", "RAILTRACK",
    };
    for (uint32 i = 0; i < sizeof(names) / sizeof(names[0]); ++i) {
        if (!std::strcmp(name, names[i]))
            return i;
    }
    return 0;
}

int32 SurfaceInfos_c::GetAdhesionGroup(uint32 surfaceId) {
    return m_surfaceInfos[surfaceId].adhesionGroup;
}
float SurfaceInfos_c::GetTyreGrip(uint32 surfaceId) {
    return m_surfaceInfos[surfaceId].tyreGrip / 10.0f;
}
float SurfaceInfos_c::GetWetMultiplier(uint32 surfaceId) {
    return 1.0f + CWeather_WetRoads *
                      (m_surfaceInfos[surfaceId].wetMult / 100.0f);
}
eSkidmarkType SurfaceInfos_c::GetSkidmarkType(uint32 surfaceId) {
    return static_cast<eSkidmarkType>(m_surfaceInfos[surfaceId].skidmarkType);
}
int32 SurfaceInfos_c::GetFrictionEffect(uint32 surfaceId) {
    return m_surfaceInfos[surfaceId].frictionEffect;
}
int32 SurfaceInfos_c::GetBulletFx(uint32 surfaceId) {
    return m_surfaceInfos[surfaceId].bulletFx;
}
bool8 SurfaceInfos_c::IsSoftLanding(uint32 surfaceId) {
    return m_surfaceInfos[surfaceId].isSoftLanding;
}
bool8 SurfaceInfos_c::IsSeeThrough(uint32 surfaceId) {
    return m_surfaceInfos[surfaceId].isSeeThrough;
}
bool8 SurfaceInfos_c::IsShootThrough(uint32 surfaceId) {
    return m_surfaceInfos[surfaceId].isShootThrough;
}
bool8 SurfaceInfos_c::IsSand(uint32 surfaceId) {
    return m_surfaceInfos[surfaceId].isSand;
}
bool8 SurfaceInfos_c::IsWater(uint32 surfaceId) {
    return m_surfaceInfos[surfaceId].isWater;
}
bool8 SurfaceInfos_c::IsShallowWater(uint32 surfaceId) {
    return m_surfaceInfos[surfaceId].isShallowWater;
}
bool8 SurfaceInfos_c::IsBeach(uint32 surfaceId) {
    return m_surfaceInfos[surfaceId].isBeach;
}
bool8 SurfaceInfos_c::IsSteepSlope(uint32 surfaceId) {
    return m_surfaceInfos[surfaceId].isSteepSlope;
}
bool8 SurfaceInfos_c::IsGlass(uint32 surfaceId) {
    return m_surfaceInfos[surfaceId].isGlass;
}
bool8 SurfaceInfos_c::IsStairs(uint32 surfaceId) {
    return m_surfaceInfos[surfaceId].isStairs;
}
bool8 SurfaceInfos_c::IsSkateable(uint32 surfaceId) {
    return m_surfaceInfos[surfaceId].isSkateable;
}
bool8 SurfaceInfos_c::IsPavement(uint32 surfaceId) {
    return m_surfaceInfos[surfaceId].isPavement;
}
int32 SurfaceInfos_c::GetRoughness(uint32 surfaceId) {
    return m_surfaceInfos[surfaceId].roughness;
}
int32 SurfaceInfos_c::GetFlammability(uint32 surfaceId) {
    return m_surfaceInfos[surfaceId].flammability;
}
bool8 SurfaceInfos_c::CreatesSparks(uint32 surfaceId) {
    return m_surfaceInfos[surfaceId].createsSparks;
}
bool8 SurfaceInfos_c::CantSprintOn(uint32 surfaceId) {
    return m_surfaceInfos[surfaceId].cantSprintOn;
}
bool8 SurfaceInfos_c::LeavesFootsteps(uint32 surfaceId) {
    return m_surfaceInfos[surfaceId].leavesFootsteps;
}
bool8 SurfaceInfos_c::ProducesFootDust(uint32 surfaceId) {
    return m_surfaceInfos[surfaceId].producesFootDust;
}
bool8 SurfaceInfos_c::MakesCarDirty(uint32 surfaceId) {
    return m_surfaceInfos[surfaceId].makesCarDirty;
}
bool8 SurfaceInfos_c::MakesCarClean(uint32 surfaceId) {
    return m_surfaceInfos[surfaceId].makesCarClean;
}
bool8 SurfaceInfos_c::CreatesWheelGrass(uint32 surfaceId) {
    return m_surfaceInfos[surfaceId].createsWheelGrass;
}
bool8 SurfaceInfos_c::CreatesWheelGravel(uint32 surfaceId) {
    return m_surfaceInfos[surfaceId].createsWheelGravel;
}
bool8 SurfaceInfos_c::CreatesWheelMud(uint32 surfaceId) {
    return m_surfaceInfos[surfaceId].createsWheelMud;
}
bool8 SurfaceInfos_c::CreatesWheelDust(uint32 surfaceId) {
    return m_surfaceInfos[surfaceId].createsWheelDust;
}
bool8 SurfaceInfos_c::CreatesWheelSand(uint32 surfaceId) {
    return m_surfaceInfos[surfaceId].createsWheelSand;
}
bool8 SurfaceInfos_c::CreatesWheelSpray(uint32 surfaceId) {
    return m_surfaceInfos[surfaceId].createsWheelSpray;
}
bool8 SurfaceInfos_c::CreatesPlants(uint32 surfaceId) {
    return m_surfaceInfos[surfaceId].createsPlants;
}
bool8 SurfaceInfos_c::CreatesObjects(uint32 surfaceId) {
    return m_surfaceInfos[surfaceId].createsObjects;
}
bool8 SurfaceInfos_c::CanClimb(uint32 surfaceId) {
    return m_surfaceInfos[surfaceId].canClimb;
}
bool8 SurfaceInfos_c::IsAudioConcrete(uint32 surfaceId) {
    return m_surfaceInfos[surfaceId].isAudioConcrete;
}
bool8 SurfaceInfos_c::IsAudioGrass(uint32 surfaceId) {
    return m_surfaceInfos[surfaceId].isAudioGrass;
}
bool8 SurfaceInfos_c::IsAudioSand(uint32 surfaceId) {
    return m_surfaceInfos[surfaceId].isAudioSand;
}
bool8 SurfaceInfos_c::IsAudioGravel(uint32 surfaceId) {
    return m_surfaceInfos[surfaceId].isAudioGravel;
}
bool8 SurfaceInfos_c::IsAudioWood(uint32 surfaceId) {
    return m_surfaceInfos[surfaceId].isAudioWood;
}
bool8 SurfaceInfos_c::IsAudioWater(uint32 surfaceId) {
    return m_surfaceInfos[surfaceId].isAudioWater;
}
bool8 SurfaceInfos_c::IsAudioMetal(uint32 surfaceId) {
    return m_surfaceInfos[surfaceId].isAudioMetal;
}
bool8 SurfaceInfos_c::IsAudioLongGrass(uint32 surfaceId) {
    return m_surfaceInfos[surfaceId].isAudioLongGrass;
}
bool8 SurfaceInfos_c::IsAudioTile(uint32 surfaceId) {
    return m_surfaceInfos[surfaceId].isAudioTile;
}

float SurfaceInfos_c::GetAdhesiveLimit(CColPoint& colPoint) {
    uint32 groupA = GetAdhesionGroup(colPoint.m_dataA.m_nSurfaceType);
    uint32 groupB = GetAdhesionGroup(colPoint.m_dataB.m_nSurfaceType);
    return m_adhesiveLimitTable[groupB * 6 + groupA];
}
