// Host tests for SurfaceInfos_c. No device, no game process.
// The CFileMgr/CFileLoader/CWeather externals are stubbed here with
// the original mangled names (asm labels), backed by in-memory files.
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "../source/game/Core/SurfaceInfos.h"

// ---- external stubs -------------------------------------------------
static std::string g_setDirArg;
static std::vector<std::string> g_openedFiles;
struct FakeFile {
    std::vector<std::string> lines;
    std::size_t next = 0;
    std::string current;
};
static std::vector<FakeFile> g_files; // handle = index + 1, 0 = failed
static std::vector<std::pair<std::string, std::vector<std::string>>> g_fs;

void stubSetDir(const char* dir) asm("_ZN8CFileMgr6SetDirEPKc");
void stubSetDir(const char* dir) { g_setDirArg = dir; }

unsigned long long stubOpenFile(const char* name, const char* mode)
    asm("_ZN8CFileMgr8OpenFileEPKcS1_");
unsigned long long stubOpenFile(const char* name, const char*) {
    g_openedFiles.emplace_back(name);
    for (auto& entry : g_fs) {
        if (entry.first == name) {
            g_files.push_back(FakeFile{entry.second, 0, {}});
            return g_files.size();
        }
    }
    return 0;
}

void stubCloseFile(unsigned long long) asm("_ZN8CFileMgr9CloseFileEy");
void stubCloseFile(unsigned long long) {}

char* stubLoadLine(unsigned long long file)
    asm("_ZN11CFileLoader8LoadLineEy");
char* stubLoadLine(unsigned long long file) {
    if (!file || file > g_files.size())
        return nullptr;
    FakeFile& f = g_files[file - 1];
    if (f.next >= f.lines.size())
        return nullptr;
    f.current = f.lines[f.next++];
    return f.current.data();
}

float stubWetRoads asm("_ZN8CWeather8WetRoadsE") = 0.0f;

// ---- tests ----------------------------------------------------------
static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

static bool near(float a, float b) { return a - b < 0.0001f && b - a < 0.0001f; }

int main() {
    // Bitfield packing matches the original qword at +2: adhesionGroup
    // bits 0..2, isWater bit 15, isAudioTile bit 50.
    {
        SurfaceInfo_t info{};
        info.adhesionGroup = 5;
        info.isWater = 1;
        info.isAudioTile = 1;
        uint64 raw;
        std::memcpy(&raw, reinterpret_cast<char*>(&info) + 2, 8);
        CHECK(raw == (5ull | (1ull << 15) | (1ull << 50)));
    }

    g_fs = {
        {"data\\surface.dat",
         {"; comment", "", "RUBBER 1.5", "HARD 0.5 -", "ROAD 0.1 0.2 2.5",
          "LOOSE - 0.3 0.4 0.5", "SAND 0.6 0.7 0.8 0.9 1.0",
          "WET 1.1 1.2 1.3 1.4 1.5 1.6"}},
        {"data\\surfinfo.dat",
         {"# comment",
          // TARMAC(1): ROAD, grip 1.0, wet -0.5, SANDY, SPARKS,
          // soft..canClimb pattern, bullet WOOD
          "TARMAC ROAD 1.0 -0.5 SANDY SPARKS "
          "1 0 1 0 1 0 1 0 1 0 1 0 2 3 1 0 1 0 1 0 1 0 1 0 1 0 1 0 1 WOOD",
          // GRAVEL(6): unknown tokens leave fields at their memset 0
          "GRAVEL BOGUS 0.25 0.1 BOGUS BOGUS "
          "0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 BOGUS",
          "NOSUCHSURFACE WET 2.0 0.0 MUDDY NONE "
          "0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 DUST"}},
        {"data\\surfaud.dat",
         {"# comment", "TARMAC 1 0 1 0 1 0 1 0 1"}},
    };

    SurfaceInfos_c surfaces;
    // Poison the adhesive table: Init must not clear it, the loader
    // overwrites the triangle (and mirrors), '-' cells become 0.
    for (float& v : surfaces.m_adhesiveLimitTable)
        v = 99.0f;
    surfaces.Init();

    CHECK(g_setDirArg.empty());
    CHECK(g_openedFiles.size() == 3);
    CHECK(g_openedFiles[0] == "data\\surface.dat");
    CHECK(g_openedFiles[1] == "data\\surfinfo.dat");
    CHECK(g_openedFiles[2] == "data\\surfaud.dat");

    // Adhesive matrix: symmetric, '-' -> 0.
    CHECK(near(surfaces.m_adhesiveLimitTable[0 * 6 + 0], 1.5f));
    CHECK(near(surfaces.m_adhesiveLimitTable[1 * 6 + 0], 0.5f));
    CHECK(near(surfaces.m_adhesiveLimitTable[0 * 6 + 1], 0.5f));
    CHECK(surfaces.m_adhesiveLimitTable[1 * 6 + 1] == 0.0f);
    CHECK(near(surfaces.m_adhesiveLimitTable[2 * 6 + 2], 2.5f));
    CHECK(surfaces.m_adhesiveLimitTable[3 * 6 + 0] == 0.0f);
    CHECK(near(surfaces.m_adhesiveLimitTable[5 * 6 + 4], 1.5f));
    CHECK(near(surfaces.m_adhesiveLimitTable[4 * 6 + 5], 1.5f));

    // Name lookup: ids in table order, unknown -> 0 like DEFAULT.
    char def[] = "DEFAULT", tarmac[] = "TARMAC", rail[] = "RAILTRACK",
         bogus[] = "BOGUS", gore[] = "GORE";
    CHECK(surfaces.GetSurfaceIdFromName(def) == 0);
    CHECK(surfaces.GetSurfaceIdFromName(tarmac) == 1);
    CHECK(surfaces.GetSurfaceIdFromName(gore) == 177);
    CHECK(surfaces.GetSurfaceIdFromName(rail) == 178);
    CHECK(surfaces.GetSurfaceIdFromName(bogus) == 0);

    // TARMAC row.
    CHECK(surfaces.GetAdhesionGroup(1) == 2); // ROAD
    CHECK(near(surfaces.GetTyreGrip(1), 1.0f));
    stubWetRoads = 0.5f;
    CHECK(near(surfaces.GetWetMultiplier(1), 1.0f + 0.5f * -0.5f));
    stubWetRoads = 0.0f;
    CHECK(near(surfaces.GetWetMultiplier(1), 1.0f));
    // Loader quirk: SANDY stored as 1 (= SKIDMARKTYPE_MUDDY).
    CHECK(surfaces.GetSkidmarkType(1) == 1);
    CHECK(surfaces.GetFrictionEffect(1) == 1); // SPARKS
    CHECK(surfaces.GetBulletFx(1) == 3);       // WOOD
    CHECK(surfaces.IsSoftLanding(1) == 1);
    CHECK(surfaces.IsSeeThrough(1) == 0);
    CHECK(surfaces.IsShootThrough(1) == 1);
    CHECK(surfaces.IsSand(1) == 0);
    CHECK(surfaces.IsWater(1) == 1);
    CHECK(surfaces.IsShallowWater(1) == 0);
    CHECK(surfaces.IsBeach(1) == 1);
    CHECK(surfaces.IsSteepSlope(1) == 0);
    CHECK(surfaces.IsGlass(1) == 1);
    CHECK(surfaces.IsStairs(1) == 0);
    CHECK(surfaces.IsSkateable(1) == 1);
    CHECK(surfaces.IsPavement(1) == 0);
    CHECK(surfaces.GetRoughness(1) == 2);
    CHECK(surfaces.GetFlammability(1) == 3);
    CHECK(surfaces.CreatesSparks(1) == 1);
    CHECK(surfaces.CantSprintOn(1) == 0);
    CHECK(surfaces.LeavesFootsteps(1) == 1);
    CHECK(surfaces.ProducesFootDust(1) == 0);
    CHECK(surfaces.MakesCarDirty(1) == 1);
    CHECK(surfaces.MakesCarClean(1) == 0);
    CHECK(surfaces.CreatesWheelGrass(1) == 1);
    CHECK(surfaces.CreatesWheelGravel(1) == 0);
    CHECK(surfaces.CreatesWheelMud(1) == 1);
    CHECK(surfaces.CreatesWheelDust(1) == 0);
    CHECK(surfaces.CreatesWheelSand(1) == 1);
    CHECK(surfaces.CreatesWheelSpray(1) == 0);
    CHECK(surfaces.CreatesPlants(1) == 1);
    CHECK(surfaces.CreatesObjects(1) == 0);
    CHECK(surfaces.CanClimb(1) == 1);
    // Audio row for TARMAC.
    CHECK(surfaces.IsAudioConcrete(1) == 1);
    CHECK(surfaces.IsAudioGrass(1) == 0);
    CHECK(surfaces.IsAudioSand(1) == 1);
    CHECK(surfaces.IsAudioGravel(1) == 0);
    CHECK(surfaces.IsAudioWood(1) == 1);
    CHECK(surfaces.IsAudioWater(1) == 0);
    CHECK(surfaces.IsAudioMetal(1) == 1);
    CHECK(surfaces.IsAudioLongGrass(1) == 0);
    CHECK(surfaces.IsAudioTile(1) == 1);

    // GRAVEL row: unknown tokens left the enum fields at 0.
    CHECK(surfaces.GetAdhesionGroup(6) == 0);
    CHECK(surfaces.GetSkidmarkType(6) == 0);
    CHECK(surfaces.GetFrictionEffect(6) == 0);
    CHECK(surfaces.GetBulletFx(6) == 0);
    CHECK(near(surfaces.GetTyreGrip(6), 0.2f)); // 0.25*10 truncates to 2

    // Unknown surface name in surfinfo.dat landed on id 0 (DEFAULT).
    CHECK(surfaces.GetAdhesionGroup(0) == 5); // WET
    CHECK(surfaces.GetSkidmarkType(0) == 2);  // MUDDY stored as 2
    CHECK(surfaces.GetBulletFx(0) == 4);      // DUST

    // GetAdhesiveLimit: table[groupB * 6 + groupA].
    CColPoint point{};
    point.m_dataA.m_nSurfaceType = 1; // TARMAC, group ROAD=2
    point.m_dataB.m_nSurfaceType = 0; // DEFAULT, group WET=5
    CHECK(near(surfaces.GetAdhesiveLimit(point),
               surfaces.m_adhesiveLimitTable[5 * 6 + 2]));
    point.m_dataA.m_nSurfaceType = 0;
    point.m_dataB.m_nSurfaceType = 1;
    CHECK(near(surfaces.GetAdhesiveLimit(point),
               surfaces.m_adhesiveLimitTable[2 * 6 + 5]));

    // Missing files: loaders still run LoadLine/CloseFile on handle 0
    // and leave the (memset) table alone.
    g_fs.clear();
    g_files.clear();
    SurfaceInfos_c empty;
    empty.Init();
    CHECK(empty.GetAdhesionGroup(1) == 0);
    CHECK(empty.GetTyreGrip(1) == 0.0f);

    if (failures == 0)
        std::printf("test_surface_infos: all checks passed\n");
    return failures != 0;
}
