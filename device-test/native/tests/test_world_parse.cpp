// Differential A/B: WORLD/PARSE group.
// CFileLoader line parsing, CWaterLevel/CWeather pure calc,
// CPathFind/CNodeAddress-adjacent helpers, CStreamingInfo /
// CLoadedCarGroup / CDirectory entry helpers.
//
// Deliberately avoided (global/world state differs between the
// original and reversed copies, or would load real data):
//  - CFileLoader::LoadLine(file), LoadObject*, LoadScene etc.
//    (file IO / model-info globals); only the buffer LoadLine,
//    LoadPathHeader and LoadBoundingBox parsers are A/B-tested.
//  - CWaterLevel wave-height calc (reads CTimer + CWeather::
//    Wavyness/SunGlare globals) and quad/triangle tests (read the
//    global m_aVertices table).
//  - CWeather::ForceWeather* (writes globals with no observable
//    readback); Init+UpdateWeatherRegion+FindWeatherTypesList+
//    ForecastWeather are deterministic after Init on both sides.
//  - CStreamingInfo::AddToList/RemoveFromList/GetCdPosn (need
//    ms_pArrayBase / ms_files globals); GetCdPosnAndSize is only
//    exercised on its cdSize==0 early-out path for the same reason.
//  - CDirectory::ReadDirFile/WriteDirFile (real file IO) and
//    AddItem overflow (puts() to stdout).
// Adapter structs are local ABI mirrors; no source headers included.
#include "../framework.h"

#include <string>
#include <vector>

namespace {

struct Vec3 { float x, y, z; };

// CWaterVertex (0x14): int16 x/y, CRenPar{z,big,small,flowX,flowY,pad}
struct WaterVertex {
    int16_t x, y;
    float z, big, small;
    int8_t flowX, flowY;
    uint8_t pad[2];
};
static_assert(sizeof(WaterVertex) == 0x14, "WaterVertex size");

// CPathNode (0x28); only pNext/pPrevious/DistanceToTarget touched.
struct PathNode {
    void* next;     // 0x00
    void* prev;     // 0x08
    int16_t coors[3]; // 0x10
    int16_t dist;   // 0x16 DistanceToTarget
    int16_t idxAdj; // 0x18
    uint16_t region, index; // 0x1A CNodeAddress
    uint8_t rest[8]; // 0x20
};
static_assert(sizeof(PathNode) == 0x28, "PathNode size");

// CCarPathLink (0xE); lanes byte: bits0..2 LanesTo, bits3..5 LanesFro.
struct CarPathLink {
    int16_t x, y;
    uint16_t region, index;
    int8_t dirX, dirY;
    uint8_t width;
    uint8_t lanes;
    uint8_t byteC;
    uint8_t pad;
};
static_assert(sizeof(CarPathLink) == 0xE, "CarPathLink size");

// CStreamingInfo (0x14)
struct StreamingInfo {
    int16_t next, prev, nextModel;
    uint8_t flags, image;
    uint32_t cdPosn, cdSize;
    uint8_t status;
    uint8_t pad[3];
};
static_assert(sizeof(StreamingInfo) == 0x14, "StreamingInfo size");

struct LoadedCarGroup { int16_t m[23]; }; // 0x2E

struct DirInfo { // CDirectory::DirectoryInfo (0x20)
    uint32_t posn;
    uint16_t size, realSize;
    char name[24];
};
static_assert(sizeof(DirInfo) == 0x20, "DirInfo size");

struct Directory { // CDirectory (0x18)
    DirInfo* info;
    int32_t size, number;
    bool own;
    uint8_t pad[7];
};
static_assert(sizeof(Directory) == 0x18, "Directory size");

uint32_t upperKey(const char* s) { // CKeyGen::GetUppercaseKey replica
    uint32_t key = 0xFFFFFFFFu;
    while (*s) {
        uint8_t ch = static_cast<uint8_t>(*s++);
        if (ch >= 'a' && ch <= 'z') ch = static_cast<uint8_t>(ch - 'a' + 'A');
        uint32_t crc = (key ^ ch) & 0xFF;
        for (int b = 0; b < 8; ++b)
            crc = (crc & 1) ? (crc >> 1) ^ 0xEDB88320u : crc >> 1;
        key = crc ^ (key >> 8);
    }
    return key;
}

void fillRand(dt::Ctx& c, void* p, size_t n) {
    auto* b = static_cast<uint8_t*>(p);
    for (size_t i = 0; i < n; ++i) b[i] = static_cast<uint8_t>(c.irand(0, 255));
}

} // namespace

// ------------------------------------------------------------------
// CFileLoader::LoadLine(uint8** buffer, int32& size)
// Real GTA text formats fed line by line (IPL inst, water.dat quad,
// handling.cfg, IDE objs); the buffer overload turns ',' and
// control chars into ' ' like the file overload (TERAMATI).
// When size runs out mid-line the original writes the NUL one
// byte past the copied text (stale PC_Scratch byte in the line);
// PC_Scratch is shared between the sides, so A/B still matches.
// ------------------------------------------------------------------
DT_TEST(world, fileloader_loadline_buffer,
        "_ZN11CFileLoader8LoadLineEPPhRi") {
    using Fn = char* (*)(uint8_t**, int32_t*);
    Fn o, r;
    if (!c.pair("_ZN11CFileLoader8LoadLineEPPhRi", o, r)) return;

    struct Step { bool null; std::string line; long adv; int32_t size; };
    auto run = [](Fn fn, const uint8_t* text, size_t len, int32_t size0) {
        std::vector<uint8_t> buf(8192, 0); // zero padding = terminator
        std::memcpy(buf.data(), text, len);
        uint8_t* cur = buf.data();
        int32_t size = size0;
        std::vector<Step> steps;
        for (int i = 0; i < 80; ++i) {
            char* line = fn(&cur, &size);
            Step s{line == nullptr, line ? line : "",
                   static_cast<long>(cur - buf.data()), size};
            steps.push_back(s);
            if (!line) break;
        }
        return steps;
    };
    auto compare = [&](const uint8_t* text, size_t len, int32_t size0,
                       const char* what) {
        auto a = run(o, text, len, size0);
        auto b = run(r, text, len, size0);
        c.expectEq((int)a.size(), (int)b.size(), what);
        size_t n = a.size() < b.size() ? a.size() : b.size();
        for (size_t i = 0; i < n; ++i) {
            c.expectEq(a[i].null, b[i].null, what);
            c.check(a[i].line == b[i].line, what);
            c.expectEq(a[i].adv, b[i].adv, what);
            c.expectEq(a[i].size, b[i].size, what);
        }
    };
    auto cmpStr = [&](const char* text, int32_t size0, const char* what) {
        compare(reinterpret_cast<const uint8_t*>(text), std::strlen(text),
                size0, what);
    };

    const char* block =
        "# IPL inst section\n"
        "inst\n"
        "1234, lae2_stream0, 0, 2488.5, -1666.25, 13.5, 0, 0, 0, 1, -1\n"
        "5678, cj_house, 0, 2495.0, -1690.0, 14.25, 0.0, 0.0, 0.7071, 0.7071, -1\n"
        "end\n"
        // water.dat quad: 4x (x,y,z,big,small,flowX,flowY) + flags
        "-3000, -3000, 0.0, 1.0, 1.0, 0, 0, 3000, -3000, 0.0, 1.0, 1.0, 0, 0, "
        "-3000, 3000, 0.0, 1.0, 1.0, 0, 0, 3000, 3000, 0.0, 1.0, 1.0, 0, 0, 1\n"
        // handling.cfg line
        "LANDSTAL 1700.0 3500.0 2.0 0.0 0.0 -0.25 70 0.70 0.80 0.50 5 160.0 "
        "25.0 10.0 R P 6.0 0.51 0 30.0 1.2 0.15 0.0 0.25 -0.10 0.5 0.4 0.2 "
        "0.55 25000 40002004 210010 1 1 1\n"
        // IDE objs line
        "1234, lae2_stream0, lae2_stream0, 299, 0\n"
        "\n"
        "   \t  leading whitespace trimmed\n"
        "trailing spaces kept   \n"
        "crlf line\r\n"
        "tab\tseparated\tfields\n"
        "no trailing newline at eof";
    int32_t blen = static_cast<int32_t>(std::strlen(block));
    cmpStr(block, blen, "LoadLine block exact size");
    cmpStr(block, blen + 500, "LoadLine block oversize");
    cmpStr(block, 10, "LoadLine block truncated size");
    cmpStr(block, 1, "LoadLine size 1");
    cmpStr(block, 2, "LoadLine size 2");
    cmpStr(block, 0, "LoadLine size 0");
    cmpStr(block, -7, "LoadLine size negative");
    cmpStr("", 10, "LoadLine empty");
    cmpStr("\n\n\n", 10, "LoadLine only newlines");
    cmpStr("x", 10, "LoadLine single char no newline");
    cmpStr("x\n", 1, "LoadLine single char size 1");
    cmpStr("ab\ncd\n", 3, "LoadLine size cuts mid-line");
    cmpStr("ab\ncd\n", 4, "LoadLine size cuts at newline");
    { // control / high bytes become spaces or pass through
        const uint8_t raw[] = {'a', 0x01, 'b', 0x1F, 'c', 0x7F, 'd',
                               0x80, 'e', 0xFF, 'f', '\n', 'g', '\n'};
        compare(raw, sizeof raw, 100, "LoadLine control bytes");
        const uint8_t emb[] = {'a', 'b', 0, 'c', 'd', '\n'};
        compare(emb, sizeof emb, 100, "LoadLine embedded NUL");
    }
    { // long line (scratch is 64K in the original)
        std::string lng(400, 'q');
        lng += "\nshort\n";
        compare(reinterpret_cast<const uint8_t*>(lng.data()), lng.size(),
                1000, "LoadLine long line");
    }
    for (int i = 0; i < 300; ++i) { // random byte soup
        uint8_t soup[220];
        static const uint8_t alpha[] = {'a', 'Z', '0', ',', ' ', '\t', '\r',
                                        '\n', 0x01, 0x1F, 0x7F, 0x80, 0xFF,
                                        '.', '-', '#'};
        for (auto& ch : soup) ch = alpha[c.irand(0, (int)sizeof(alpha) - 1)];
        compare(soup, sizeof soup, c.irand(-2, 260), "LoadLine soup");
    }
}

// ------------------------------------------------------------------
// CFileLoader::LoadPathHeader + LoadBoundingBox (pure parsers)
// ------------------------------------------------------------------
DT_TEST(world, fileloader_parse_helpers,
        "_ZN11CFileLoader14LoadPathHeaderEPKcRi",
        "_ZN11CFileLoader15LoadBoundingBoxEPhR12CBoundingBox") {
    using PathFn = int32_t (*)(const char*, int32_t*);
    using BoxFn = void (*)(uint8_t*, void*);
    PathFn oP, rP;
    BoxFn oB, rB;
    if (!c.pair("_ZN11CFileLoader14LoadPathHeaderEPKcRi", oP, rP)) return;
    if (!c.pair("_ZN11CFileLoader15LoadBoundingBoxEPhR12CBoundingBox",
                oB, rB)) return;

    // IDE "path" section header lines (after LoadLine turned ','
    // into ' '): group type name. >= 2 ints always: with fewer,
    // the original returns an uninitialised `type`.
    const char* lines[] = {
        "0 0 pedpath_la", "1 1 carpath_sf", "-1 -2 neg", "63 2 last_group",
        "  12   3   spaced_name  ", "\t7\t0\ttabs", "5 6",
        "2147483647 -2147483648 extremes", "007 01 leading_zeros",
        "3 4 name extra tokens ignored", "9 9 averylongpathname_0123456789",
    };
    for (const char* ln : lines) {
        int32_t ga = -777, gb = -777;
        int32_t ta = oP(ln, &ga), tb = rP(ln, &gb);
        c.expectEq(ta, tb, "LoadPathHeader type");
        c.expectEq(ga, gb, "LoadPathHeader group");
    }
    for (int i = 0; i < 500; ++i) {
        char buf[128];
        std::snprintf(buf, sizeof buf, "%d %d node_%d",
                      c.irand(-100000, 100000), c.irand(-100, 100),
                      c.irand(0, 9999));
        int32_t ga = 1, gb = 1;
        c.expectEq(oP(buf, &ga), rP(buf, &gb), "LoadPathHeader random type");
        c.expectEq(ga, gb, "LoadPathHeader random group");
    }

    // CBoundingBox = sphere(radius,centre) + box(min,max), 0x28 raw.
    for (int i = 0; i < 600; ++i) {
        uint8_t src[0x28], outA[0x28], outB[0x28];
        fillRand(c, src, sizeof src); // incl. NaN bit patterns
        std::memset(outA, 0xA5, sizeof outA);
        std::memset(outB, 0xA5, sizeof outB);
        oB(src, outA);
        rB(src, outB);
        c.expectMem(outA, outB, sizeof outA, "LoadBoundingBox random");
    }
    { // plausible collision bounds
        float vals[10] = {12.5f, 1.f, -2.f, 3.f, -5.f,
                          -6.f, 0.f, 5.f, 6.f, 9.f};
        uint8_t outA[0x28], outB[0x28];
        std::memset(outA, 0, sizeof outA);
        std::memset(outB, 0, sizeof outB);
        oB(reinterpret_cast<uint8_t*>(vals), outA);
        rB(reinterpret_cast<uint8_t*>(vals), outB);
        c.expectMem(outA, outB, sizeof outA, "LoadBoundingBox values");
    }
}

// ------------------------------------------------------------------
// CWaterLevel pure calc: FixVertexOnToLine + world-bounds test.
// (Wave-height calc excluded: timer/Wavyness globals, see header.)
// ------------------------------------------------------------------
DT_TEST(world, water_pure_calc,
        "_ZN11CWaterLevel17FixVertexOnToLineEP12CWaterVertexS1_S1_Pf",
        "_ZN11CWaterLevel29IsLocationOutOfWorldBounds_WSERK7CVectori") {
    using FixFn = void (*)(WaterVertex*, WaterVertex*, WaterVertex*, float*);
    using BoundsFn = bool (*)(const Vec3*, int32_t);
    FixFn oF, rF;
    BoundsFn oB, rB;
    if (!c.pair("_ZN11CWaterLevel17FixVertexOnToLineEP12CWaterVertexS1_S1_Pf",
                oF, rF)) return;
    if (!c.pair("_ZN11CWaterLevel29IsLocationOutOfWorldBounds_WSERK7CVectori",
                oB, rB)) return;

    auto mkVert = [&](int16_t x, int16_t y) {
        WaterVertex v;
        v.x = x; v.y = y;
        v.z = c.frand(-5.f, 20.f);
        v.big = c.frand(0.f, 2.f);
        v.small = c.frand(0.f, 2.f);
        v.flowX = static_cast<int8_t>(c.irand(-64, 64));
        v.flowY = static_cast<int8_t>(c.irand(-64, 64));
        v.pad[0] = 0x5A; v.pad[1] = 0xC3;
        return v;
    };
    auto runFix = [&](WaterVertex v, WaterVertex a, WaterVertex b,
                      const char* what) {
        WaterVertex va = v, vb = v, aa = a, ab = a, ba = b, bb = b;
        float pa = 1.25f, pb = 1.25f;
        oF(&va, &aa, &ba, &pa);
        rF(&vb, &ab, &bb, &pb);
        c.expectMem(&va, &vb, sizeof va, what);
        c.expectF32(pa, pb, what);
    };
    // vertical / horizontal / diagonal, on and off the segment
    runFix(mkVert(100, 0), mkVert(100, -500), mkVert(100, 500), "Fix vert on");
    runFix(mkVert(100, 500), mkVert(100, -500), mkVert(100, 500), "Fix vert end");
    runFix(mkVert(101, 0), mkVert(100, -500), mkVert(100, 500), "Fix vert off");
    runFix(mkVert(0, -200), mkVert(-500, -200), mkVert(500, -200), "Fix horiz on");
    runFix(mkVert(500, -200), mkVert(500, -200), mkVert(-500, -200), "Fix horiz rev end");
    runFix(mkVert(250, 250), mkVert(0, 0), mkVert(1000, 1000), "Fix diag on");
    runFix(mkVert(250, 251), mkVert(0, 0), mkVert(1000, 1000), "Fix diag off");
    runFix(mkVert(-250, -250), mkVert(0, 0), mkVert(1000, 1000), "Fix diag outside");
    runFix(mkVert(0, 0), mkVert(0, 0), mkVert(0, 0), "Fix degenerate");
    runFix(mkVert(-3000, 3000), mkVert(-3000, -3000), mkVert(-3000, 3000),
           "Fix world corner end");
    for (int i = 0; i < 2000; ++i) {
        // small coords so collinearity hits happen; bounded so the
        // original's int32 cross product cannot overflow
        int16_t ax = (int16_t)c.irand(-400, 400), ay = (int16_t)c.irand(-400, 400);
        int16_t bx = (int16_t)c.irand(-400, 400), by = (int16_t)c.irand(-400, 400);
        int16_t vx, vy;
        if (i % 3 == 0) { // midpoint-ish: often exactly on the line
            vx = (int16_t)((ax + bx) / 2); vy = (int16_t)((ay + by) / 2);
        } else if (i % 3 == 1) { vx = ax; vy = (int16_t)c.irand(-400, 400); }
        else { vx = (int16_t)c.irand(-400, 400); vy = ay; }
        runFix(mkVert(vx, vy), mkVert(ax, ay), mkVert(bx, by), "Fix random");
    }

    const float coords[] = {-3000.f, -2999.9f, -2950.f, -50.f, 0.f, 49.9f,
                            50.f, 2950.f, 2999.9f, 3000.f, 1e6f, -1e6f};
    const int32_t margins[] = {-5, 0, 1, 2, 59, 60, 61, 119, 120, 121, 1000};
    for (float x : coords)
        for (float y : coords)
            for (int32_t m : margins) {
                Vec3 p{x, y, 0.f};
                c.expectEq(oB(&p, m), rB(&p, m), "OutOfBounds edge");
            }
    for (int i = 0; i < 2000; ++i) {
        Vec3 p{c.frand(-4000.f, 4000.f), c.frand(-4000.f, 4000.f),
               c.frand(-100.f, 1000.f)};
        int32_t m = c.irand(-10, 130);
        c.expectEq(oB(&p, m), rB(&p, m), "OutOfBounds random");
    }
}

// ------------------------------------------------------------------
// CWeather region/list/forecast (deterministic after Init both sides)
// ------------------------------------------------------------------
DT_TEST(world, weather_region_forecast,
        "_ZN8CWeather4InitEv",
        "_ZN8CWeather19UpdateWeatherRegionEP7CVector",
        "_ZN8CWeather20FindWeatherTypesListEv",
        "_ZN8CWeather15ForecastWeatherEii") {
    using InitFn = void (*)();
    using RegionFn = void (*)(Vec3*);
    using ListFn = int8_t* (*)();
    using ForecastFn = bool (*)(int32_t, int32_t);
    InitFn oI, rI;
    RegionFn oR, rR;
    ListFn oL, rL;
    ForecastFn oF, rF;
    if (!c.pair("_ZN8CWeather4InitEv", oI, rI)) return;
    if (!c.pair("_ZN8CWeather19UpdateWeatherRegionEP7CVector", oR, rR)) return;
    if (!c.pair("_ZN8CWeather20FindWeatherTypesListEv", oL, rL)) return;
    if (!c.pair("_ZN8CWeather15ForecastWeatherEii", oF, rF)) return;

    oI(); rI(); // WeatherTypeInList=0, WeatherRegion=0 on both sides

    auto checkPos = [&](Vec3 p, const char* what) {
        Vec3 pa = p, pb = p;
        oR(&pa);
        int8_t la[64];
        std::memcpy(la, oL(), 64);
        rR(&pb);
        int8_t lb[64];
        std::memcpy(lb, rL(), 64);
        c.expectMem(la, lb, 64, what);
    };
    // region box boundaries (Vegas/Desert/SF/LA/default) +- epsilon
    const float xs[] = {-3000.f, -1430.001f, -1430.f, -1429.999f, -850.001f,
                        -850.f, -849.999f, 0.f, 249.999f, 250.f, 250.001f,
                        999.999f, 1000.f, 1000.001f, 2999.999f, 3000.f, 4000.f};
    const float ys[] = {-3000.f, -850.001f, -850.f, -849.999f, -580.001f,
                        -580.f, -579.999f, 0.f, 909.999f, 910.f, 910.001f,
                        1279.999f, 1280.f, 1280.001f, 1429.999f, 1430.f,
                        1430.001f, 4000.f};
    for (float x : xs)
        for (float y : ys) checkPos({x, y, 0.f}, "WeatherRegion boundary");
    for (int i = 0; i < 1000; ++i)
        checkPos({c.frand(-4000.f, 4000.f), c.frand(-4000.f, 4000.f), 0.f},
                 "WeatherRegion random");

    // forecast from each region (list index starts at 0 after Init)
    const Vec3 reps[] = {{0.f, 0.f, 0.f},       // default
                         {1000.f, -1500.f, 0.f}, // LA
                         {-2000.f, 0.f, 0.f},    // SF
                         {2000.f, 2000.f, 0.f},  // Vegas
                         {0.f, 2000.f, 0.f}};    // Desert
    const int32_t counts[] = {-5, -1, 0, 1, 2, 5, 63, 64, 65, 500};
    for (Vec3 rep : reps) {
        Vec3 pa = rep, pb = rep;
        oR(&pa); rR(&pb);
        for (int32_t type = -2; type <= 25; ++type)
            for (int32_t count : counts)
                c.expectEq(oF(type, count), rF(type, count),
                           "ForecastWeather");
    }
}

// ------------------------------------------------------------------
// CPathFind region helpers + CCarPathLink::OneWayLaneOffset +
// hash-list Add/RemoveNodeFromList on zeroed local CPathFind buffers
// (apHashTable at 0x8, NodesOnListDuringPathfinding at 0x4568).
// ------------------------------------------------------------------
DT_TEST(world, pathfind_region_helpers,
        "_ZN9CPathFind18FindRegionForCoorsEff",
        "_ZN9CPathFind19FindXRegionForCoorsEf",
        "_ZN9CPathFind19FindYRegionForCoorsEf",
        "_ZN9CPathFind19FindXCoorsForRegionEi",
        "_ZN9CPathFind19FindYCoorsForRegionEi",
        "_ZN9CPathFind22FindStartPointOfRegionEiiRfS0_",
        "_ZN12CCarPathLink16OneWayLaneOffsetEv",
        "_ZN9CPathFind13AddNodeToListEP9CPathNodei",
        "_ZN9CPathFind18RemoveNodeFromListEP9CPathNode") {
    using RegionFn = int32_t (*)(void*, float, float);
    using AxisRegionFn = int32_t (*)(void*, float);
    using AxisCoorsFn = float (*)(void*, int32_t);
    using StartFn = void (*)(void*, int32_t, int32_t, float*, float*);
    using LaneFn = float (*)(void*);
    using AddFn = void (*)(void*, PathNode*, int32_t);
    using RemoveFn = void (*)(void*, PathNode*);
    RegionFn oReg, rReg;
    AxisRegionFn oXR, rXR, oYR, rYR;
    AxisCoorsFn oXC, rXC, oYC, rYC;
    StartFn oSt, rSt;
    LaneFn oLane, rLane;
    AddFn oAdd, rAdd;
    RemoveFn oRem, rRem;
    if (!c.pair("_ZN9CPathFind18FindRegionForCoorsEff", oReg, rReg)) return;
    if (!c.pair("_ZN9CPathFind19FindXRegionForCoorsEf", oXR, rXR)) return;
    if (!c.pair("_ZN9CPathFind19FindYRegionForCoorsEf", oYR, rYR)) return;
    if (!c.pair("_ZN9CPathFind19FindXCoorsForRegionEi", oXC, rXC)) return;
    if (!c.pair("_ZN9CPathFind19FindYCoorsForRegionEi", oYC, rYC)) return;
    if (!c.pair("_ZN9CPathFind22FindStartPointOfRegionEiiRfS0_", oSt, rSt))
        return;
    if (!c.pair("_ZN12CCarPathLink16OneWayLaneOffsetEv", oLane, rLane)) return;
    if (!c.pair("_ZN9CPathFind13AddNodeToListEP9CPathNodei", oAdd, rAdd)) return;
    if (!c.pair("_ZN9CPathFind18RemoveNodeFromListEP9CPathNode", oRem, rRem))
        return;

    static uint8_t pfO[0x4CA8], pfR[0x4CA8];
    std::memset(pfO, 0, sizeof pfO);
    std::memset(pfR, 0, sizeof pfR);

    const float coords[] = {-1e6f, -3750.f, -3000.001f, -3000.f, -2999.999f,
                            -2250.f, -1500.f, -750.f, -0.001f, 0.f, 0.001f,
                            749.999f, 750.f, 2250.f, 2999.999f, 3000.f,
                            3750.f, 1e6f};
    for (float x : coords) {
        c.expectEq(oXR(pfO, x), rXR(pfR, x), "FindXRegion edge");
        c.expectEq(oYR(pfO, x), rYR(pfR, x), "FindYRegion edge");
        for (float y : coords)
            c.expectEq(oReg(pfO, x, y), rReg(pfR, x, y), "FindRegion edge");
    }
    for (int i = 0; i < 2000; ++i) {
        float x = c.frand(-5000.f, 5000.f), y = c.frand(-5000.f, 5000.f);
        c.expectEq(oReg(pfO, x, y), rReg(pfR, x, y), "FindRegion random");
        c.expectEq(oXR(pfO, x), rXR(pfR, x), "FindXRegion random");
        c.expectEq(oYR(pfO, y), rYR(pfR, y), "FindYRegion random");
    }
    const int32_t regions[] = {-100, -1, 0, 1, 7, 8, 63, 64, 71, 100, 100000};
    for (int32_t reg : regions) {
        c.expectF32(oXC(pfO, reg), rXC(pfR, reg), "FindXCoors edge");
        c.expectF32(oYC(pfO, reg), rYC(pfR, reg), "FindYCoors edge");
        float xa = 9.f, ya = 9.f, xb = 9.f, yb = 9.f;
        oSt(pfO, reg, reg + 1, &xa, &ya);
        rSt(pfR, reg, reg + 1, &xb, &yb);
        c.expectF32(xa, xb, "FindStartPoint x");
        c.expectF32(ya, yb, "FindStartPoint y");
    }
    for (int i = 0; i < 500; ++i) {
        int32_t rx = c.irand(-1000, 1000), ry = c.irand(-1000, 1000);
        c.expectF32(oXC(pfO, rx), rXC(pfR, rx), "FindXCoors random");
        c.expectF32(oYC(pfO, ry), rYC(pfR, ry), "FindYCoors random");
        float xa, ya, xb, yb;
        oSt(pfO, rx, ry, &xa, &ya);
        rSt(pfR, rx, ry, &xb, &yb);
        c.expectF32(xa, xb, "FindStartPoint random x");
        c.expectF32(ya, yb, "FindStartPoint random y");
    }

    for (int to = 0; to < 8; ++to)
        for (int fro = 0; fro < 8; ++fro)
            for (int w : {0, 1, 86, 173, 255}) {
                CarPathLink la{}, lb{};
                la.width = lb.width = static_cast<uint8_t>(w);
                la.lanes = lb.lanes =
                    static_cast<uint8_t>(to | (fro << 3) | 0xC0);
                c.expectF32(oLane(&la), rLane(&lb), "OneWayLaneOffset edge");
            }
    for (int i = 0; i < 1000; ++i) {
        CarPathLink la, lb;
        fillRand(c, &la, sizeof la);
        lb = la;
        c.expectF32(oLane(&la), rLane(&lb), "OneWayLaneOffset random");
    }

    // hash list: snapshot pointers normalised to node/bucket indices
    const int kNodes = 12;
    static PathNode nodesO[kNodes], nodesR[kNodes];
    std::memset(nodesO, 0, sizeof nodesO);
    std::memset(nodesR, 0, sizeof nodesR);
    auto encode = [](const void* p, const PathNode* nodes,
                     const uint8_t* pf) -> int32_t {
        if (!p) return -1;
        const auto* b = static_cast<const uint8_t*>(p);
        const auto* nb = reinterpret_cast<const uint8_t*>(nodes);
        if (b >= nb && b < nb + sizeof(PathNode) * kNodes)
            return static_cast<int32_t>((b - nb) / sizeof(PathNode));
        const uint8_t* hash = pf + 0x8;
        if (b >= hash && b < hash + 512 * sizeof(void*))
            return 1000 + static_cast<int32_t>((b - hash) / sizeof(void*));
        return -999;
    };
    auto snapshot = [&](const PathNode* nodes, const uint8_t* pf,
                        int32_t* out) {
        int k = 0;
        for (int i = 0; i < kNodes; ++i) {
            out[k++] = encode(nodes[i].next, nodes, pf);
            out[k++] = encode(nodes[i].prev, nodes, pf);
            out[k++] = nodes[i].dist;
        }
        for (int bucket = 0; bucket < 512; ++bucket) {
            void* head;
            std::memcpy(&head, pf + 0x8 + bucket * sizeof(void*), sizeof head);
            if (head) { out[k++] = 2000 + bucket; out[k++] = encode(head, nodes, pf); }
        }
        int32_t count;
        std::memcpy(&count, pf + 0x4568, 4);
        out[k++] = count;
        return k;
    };
    auto checkList = [&](const char* what) {
        int32_t sa[kNodes * 3 + 512 * 2 + 1], sb[kNodes * 3 + 512 * 2 + 1];
        int na = snapshot(nodesO, pfO, sa);
        int nb = snapshot(nodesR, pfR, sb);
        c.expectEq(na, nb, what);
        if (na == nb) c.expectMem(sa, sb, na * sizeof(int32_t), what);
    };
    const int32_t dists[kNodes] = {0, 1, 511, 512, 513, -1,
                                   -512, 7, 7 + 512, 7, 32767, -32768};
    for (int i = 0; i < kNodes; ++i) {
        oAdd(pfO, &nodesO[i], dists[i]);
        rAdd(pfR, &nodesR[i], dists[i]);
        checkList("AddNodeToList");
    }
    const int removeOrder[] = {8, 0, 11, 7, 9, 3, 5, 1, 2, 4, 6, 10};
    for (int idx : removeOrder) {
        oRem(pfO, &nodesO[idx]);
        rRem(pfR, &nodesR[idx]);
        checkList("RemoveNodeFromList");
    }
}

// ------------------------------------------------------------------
// CStreamingInfo entry helpers (base-independent subset, see header)
// ------------------------------------------------------------------
DT_TEST(world, streaming_info_entry,
        "_ZN14CStreamingInfo4InitEv",
        "_ZN14CStreamingInfo6InListEv",
        "_ZN14CStreamingInfo7GetNextEv",
        "_ZN14CStreamingInfo7GetPrevEv",
        "_ZN14CStreamingInfo7SetNextEPS_",
        "_ZN14CStreamingInfo7SetPrevEPS_",
        "_ZN14CStreamingInfo9GetCdSizeEv",
        "_ZN14CStreamingInfo16SetCdPosnAndSizeEjj",
        "_ZN14CStreamingInfo16GetCdPosnAndSizeERjS0_") {
    using VoidFn = void (*)(void*);
    using BoolFn = bool (*)(void*);
    using PtrFn = void* (*)(void*);
    using SetPtrFn = void (*)(void*, void*);
    using SizeFn = uint32_t (*)(void*);
    using SetCdFn = void (*)(void*, uint32_t, uint32_t);
    using GetCdFn = bool (*)(void*, uint32_t*, uint32_t*);
    VoidFn oInit, rInit;
    BoolFn oIn, rIn;
    PtrFn oNext, rNext, oPrev, rPrev;
    SetPtrFn oSetN, rSetN, oSetP, rSetP;
    SizeFn oSize, rSize;
    SetCdFn oSetCd, rSetCd;
    GetCdFn oGetCd, rGetCd;
    if (!c.pair("_ZN14CStreamingInfo4InitEv", oInit, rInit)) return;
    if (!c.pair("_ZN14CStreamingInfo6InListEv", oIn, rIn)) return;
    if (!c.pair("_ZN14CStreamingInfo7GetNextEv", oNext, rNext)) return;
    if (!c.pair("_ZN14CStreamingInfo7GetPrevEv", oPrev, rPrev)) return;
    if (!c.pair("_ZN14CStreamingInfo7SetNextEPS_", oSetN, rSetN)) return;
    if (!c.pair("_ZN14CStreamingInfo7SetPrevEPS_", oSetP, rSetP)) return;
    if (!c.pair("_ZN14CStreamingInfo9GetCdSizeEv", oSize, rSize)) return;
    if (!c.pair("_ZN14CStreamingInfo16SetCdPosnAndSizeEjj", oSetCd, rSetCd))
        return;
    if (!c.pair("_ZN14CStreamingInfo16GetCdPosnAndSizeERjS0_", oGetCd, rGetCd))
        return;

    for (int i = 0; i < 800; ++i) {
        StreamingInfo a, b;
        fillRand(c, &a, sizeof a);
        b = a;
        oInit(&a); rInit(&b);
        c.expectMem(&a, &b, sizeof a, "StreamingInfo Init");
        c.expectEq(oIn(&a), rIn(&b), "StreamingInfo InList after Init");
        c.check(oNext(&a) == nullptr && rNext(&b) == nullptr,
                "StreamingInfo GetNext -1");
        c.check(oPrev(&a) == nullptr && rPrev(&b) == nullptr,
                "StreamingInfo GetPrev -1");

        uint32_t posn = static_cast<uint32_t>(c.irand(0, 0x7FFFFFFF));
        uint32_t size = static_cast<uint32_t>(c.irand(0, 0x7FFFFFFF));
        if (i % 7 == 0) size = 0xFFFFFFFFu;
        oSetCd(&a, posn, size); rSetCd(&b, posn, size);
        c.expectMem(&a, &b, sizeof a, "StreamingInfo SetCdPosnAndSize");
        c.expectEq(oSize(&a), rSize(&b), "StreamingInfo GetCdSize");

        // cdSize==0 early-out (nonzero path reads ms_files global)
        oSetCd(&a, posn, 0); rSetCd(&b, posn, 0);
        uint32_t pa = 0xDEADBEEFu, sa = 0x12345678u;
        uint32_t pb = pa, sb = sa;
        c.expectEq(oGetCd(&a, &pa, &sa), rGetCd(&b, &pb, &sb),
                   "StreamingInfo GetCdPosnAndSize zero");
        c.expectEq(pa, pb, "StreamingInfo GetCdPosnAndSize posn untouched");
        c.expectEq(sa, sb, "StreamingInfo GetCdPosnAndSize size untouched");

        int16_t idx = static_cast<int16_t>(c.irand(-32768, 32767));
        a.next = b.next = idx;
        a.prev = b.prev = static_cast<int16_t>(-idx);
        c.expectEq(oIn(&a), rIn(&b), "StreamingInfo InList random");
        oSetN(&a, nullptr); rSetN(&b, nullptr);
        oSetP(&a, nullptr); rSetP(&b, nullptr);
        c.expectMem(&a, &b, sizeof a, "StreamingInfo SetNext/Prev null");
        c.expectEq(oIn(&a), rIn(&b), "StreamingInfo InList cleared");
    }
}

// ------------------------------------------------------------------
// CLoadedCarGroup member-list helpers (declared in Streaming.h)
// ------------------------------------------------------------------
DT_TEST(world, loaded_car_group,
        "_ZN15CLoadedCarGroup5ClearEv",
        "_ZN15CLoadedCarGroup9AddMemberEi",
        "_ZN15CLoadedCarGroup12RemoveMemberEi",
        "_ZN15CLoadedCarGroup9GetMemberEi",
        "_ZN15CLoadedCarGroup12CountMembersEv") {
    using VoidFn = void (*)(void*);
    using ModelFn = void (*)(void*, int32_t);
    using IntFn = int32_t (*)(void*);
    using GetFn = int32_t (*)(void*, int32_t);
    VoidFn oClear, rClear;
    ModelFn oAdd, rAdd, oRem, rRem;
    GetFn oGet, rGet;
    IntFn oCount, rCount;
    if (!c.pair("_ZN15CLoadedCarGroup5ClearEv", oClear, rClear)) return;
    if (!c.pair("_ZN15CLoadedCarGroup9AddMemberEi", oAdd, rAdd)) return;
    if (!c.pair("_ZN15CLoadedCarGroup12RemoveMemberEi", oRem, rRem)) return;
    if (!c.pair("_ZN15CLoadedCarGroup9GetMemberEi", oGet, rGet)) return;
    if (!c.pair("_ZN15CLoadedCarGroup12CountMembersEv", oCount, rCount))
        return;

    LoadedCarGroup a, b;
    fillRand(c, &a, sizeof a);
    b = a;
    auto sync = [&](const char* what) {
        c.expectMem(&a, &b, sizeof a, what);
        c.expectEq(oCount(&a), rCount(&b), what);
    };
    oClear(&a); rClear(&b);
    sync("CarGroup Clear");
    const int32_t models[] = {400, 401, 402, 400, -1, -2, 0, 32767, 32768,
                              65535, 70000, -32768, 2147483647, 411, 411};
    for (int32_t m : models) {
        oAdd(&a, m); rAdd(&b, m);
        sync("CarGroup AddMember edge");
    }
    for (int32_t m : models) {
        oRem(&a, m); rRem(&b, m);
        sync("CarGroup RemoveMember edge");
    }
    // fill to capacity, then extra adds are no-ops
    oClear(&a); rClear(&b);
    for (int i = 0; i < 30; ++i) {
        oAdd(&a, 400 + i); rAdd(&b, 400 + i);
        sync("CarGroup fill");
    }
    for (int i = 0; i < 23; ++i)
        c.expectEq(oGet(&a, i), rGet(&b, i), "CarGroup GetMember");
    for (int i = 0; i < 600; ++i) { // random op sequence
        int32_t m = (i % 4 == 0) ? models[c.irand(0, 14)]
                                 : c.irand(-5, 70000);
        switch (c.irand(0, 4)) {
        case 0: case 1: oAdd(&a, m); rAdd(&b, m); break;
        case 2: oRem(&a, m); rRem(&b, m); break;
        case 3: {
            int idx = c.irand(0, 22);
            c.expectEq(oGet(&a, idx), rGet(&b, idx), "CarGroup GetMember rnd");
            break;
        }
        default: oClear(&a); rClear(&b); break;
        }
        sync("CarGroup random ops");
    }
}

// ------------------------------------------------------------------
// CDirectory entry helpers: ctors/dtors, Init/AddItem/FindItem x3.
// FindItem(hash) hashes names with CKeyGen::GetUppercaseKey
// (CRC-32, seed 0xFFFFFFFF, no final xor) -- replicated above.
// ------------------------------------------------------------------
DT_TEST(world, directory_entries,
        "_ZN10CDirectoryC1Ev",
        "_ZN10CDirectoryC2Ev",
        "_ZN10CDirectoryC1Ei",
        "_ZN10CDirectoryC2Ei",
        "_ZN10CDirectoryD1Ev",
        "_ZN10CDirectoryD2Ev",
        "_ZN10CDirectory4InitEiPv",
        "_ZN10CDirectory7AddItemERKNS_13DirectoryInfoE",
        "_ZN10CDirectory8FindItemEPKc",
        "_ZN10CDirectory8FindItemEPKcRjS2_",
        "_ZN10CDirectory8FindItemEjRjS0_") {
    using CtorFn = void (*)(void*);
    using CtorSizeFn = void (*)(void*, int32_t);
    using InitFn = void (*)(void*, int32_t, void*);
    using AddFn = void (*)(void*, const DirInfo*);
    using FindFn = DirInfo* (*)(void*, const char*);
    using FindOutFn = bool (*)(void*, const char*, uint32_t*, uint32_t*);
    using FindHashFn = bool (*)(void*, uint32_t, uint32_t*, uint32_t*);
    CtorFn oC1, rC1, oC2, rC2, oD1, rD1, oD2, rD2;
    CtorSizeFn oCS1, rCS1, oCS2, rCS2;
    InitFn oInit, rInit;
    AddFn oAdd, rAdd;
    FindFn oFind, rFind;
    FindOutFn oFindO, rFindO;
    FindHashFn oFindH, rFindH;
    if (!c.pair("_ZN10CDirectoryC1Ev", oC1, rC1)) return;
    if (!c.pair("_ZN10CDirectoryC2Ev", oC2, rC2)) return;
    if (!c.pair("_ZN10CDirectoryC1Ei", oCS1, rCS1)) return;
    if (!c.pair("_ZN10CDirectoryC2Ei", oCS2, rCS2)) return;
    if (!c.pair("_ZN10CDirectoryD1Ev", oD1, rD1)) return;
    if (!c.pair("_ZN10CDirectoryD2Ev", oD2, rD2)) return;
    if (!c.pair("_ZN10CDirectory4InitEiPv", oInit, rInit)) return;
    if (!c.pair("_ZN10CDirectory7AddItemERKNS_13DirectoryInfoE", oAdd, rAdd))
        return;
    if (!c.pair("_ZN10CDirectory8FindItemEPKc", oFind, rFind)) return;
    if (!c.pair("_ZN10CDirectory8FindItemEPKcRjS2_", oFindO, rFindO)) return;
    if (!c.pair("_ZN10CDirectory8FindItemEjRjS0_", oFindH, rFindH)) return;

    auto mkInfo = [](uint32_t posn, uint16_t size, uint16_t real,
                     const char* name) {
        DirInfo d{};
        d.posn = posn; d.size = size; d.realSize = real;
        std::strncpy(d.name, name, sizeof d.name);
        return d;
    };

    // default ctors: m_bOwnBuffer left uninitialised (quirk), so
    // compare only info/size/number (first 0x10 bytes)
    for (int which = 0; which < 2; ++which) {
        Directory a, b;
        std::memset(&a, 0xAA, sizeof a);
        std::memset(&b, 0xAA, sizeof b);
        (which ? oC2 : oC1)(&a);
        (which ? rC2 : rC1)(&b);
        c.expectMem(&a, &b, 0x10, "Directory default ctor");
    }
    // size ctors allocate; add/find inside, then matching dtor frees
    for (int which = 0; which < 2; ++which) {
        Directory a, b;
        (which ? oCS2 : oCS1)(&a, 4);
        (which ? rCS2 : rCS1)(&b, 4);
        c.check(a.info != nullptr && b.info != nullptr, "Directory sized ctor alloc");
        c.expectEq(a.size, b.size, "Directory sized ctor size");
        c.expectEq(a.number, b.number, "Directory sized ctor number");
        c.expectEq(a.own, b.own, "Directory sized ctor own");
        DirInfo item = mkInfo(12345, 67, 89, "landstal.dff");
        oAdd(&a, &item); rAdd(&b, &item);
        c.expectMem(a.info, b.info, sizeof(DirInfo), "Directory sized ctor entry");
        DirInfo* fa = oFind(&a, "LANDSTAL.DFF");
        DirInfo* fb = rFind(&b, "LANDSTAL.DFF");
        c.expectEq(fa ? (int)(fa - a.info) : -1, fb ? (int)(fb - b.info) : -1,
                   "Directory sized ctor find");
        (which ? oD2 : oD1)(&a);
        (which ? rD2 : rD1)(&b);
    }

    // main sequence on local buffers (padding entries stay zero)
    const int kCap = 10;
    static DirInfo bufA[kCap + 2], bufB[kCap + 2];
    std::memset(bufA, 0, sizeof bufA);
    std::memset(bufB, 0, sizeof bufB);
    Directory a, b;
    std::memset(&a, 0xAA, sizeof a);
    std::memset(&b, 0xAA, sizeof b);
    oInit(&a, kCap, bufA);
    rInit(&b, kCap, bufB);
    c.check(a.info == bufA && b.info == bufB, "Directory Init buffer");
    c.expectEq(a.size, b.size, "Directory Init size");
    c.expectEq(a.number, b.number, "Directory Init number");
    c.expectEq(a.own, b.own, "Directory Init own");

    auto queryAll = [&](const char* name, const char* what) {
        DirInfo* fa = oFind(&a, name);
        DirInfo* fb = rFind(&b, name);
        c.expectEq(fa ? (int)(fa - bufA) : -1, fb ? (int)(fb - bufB) : -1, what);
        uint32_t pa = 0xDEADBEEFu, sa = 0x12345678u, pb = pa, sb = sa;
        c.expectEq(oFindO(&a, name, &pa, &sa), rFindO(&b, name, &pb, &sb), what);
        c.expectEq(pa, pb, what);
        c.expectEq(sa, sb, what);
        uint32_t h = upperKey(name);
        pa = 0xDEADBEEFu; sa = 0x12345678u; pb = pa; sb = sa;
        c.expectEq(oFindH(&a, h, &pa, &sa), rFindH(&b, h, &pb, &sb), what);
        c.expectEq(pa, pb, what);
        c.expectEq(sa, sb, what);
    };
    queryAll("landstal.dff", "Directory find empty");

    const DirInfo entries[] = {
        mkInfo(1000, 10, 11, "landstal.dff"),
        mkInfo(2000, 20, 21, "infernu.txd"),
        mkInfo(3000, 30, 31, "LANDSTAL.DFF"), // duplicate, other case
        mkInfo(4000, 40, 41, ""),
        mkInfo(5000, 50, 51, "a12345678901234567890ab"), // 23 chars
        mkInfo(6000, 60, 61, "b12345678901234567890abc"), // 24, no NUL
        mkInfo(0, 0, 0, "zero.col"),
        mkInfo(0xFFFFFFFFu, 0xFFFF, 0xFFFF, "max.ipl"),
        mkInfo(9000, 90, 91, "cj_house.dff"),
        mkInfo(10000, 100, 101, "last.ide"),
    };
    for (const DirInfo& e : entries) {
        oAdd(&a, &e); rAdd(&b, &e);
        c.expectEq(a.number, b.number, "Directory AddItem number");
        c.expectMem(bufA, bufB, sizeof bufA, "Directory AddItem entries");
    }
    const char* queries[] = {
        "landstal.dff", "LANDSTAL.DFF", "LandStal.Dff", "infernu.txd",
        "INFERNU.TXD", "", "a12345678901234567890ab",
        "A12345678901234567890AB", "b12345678901234567890abc",
        "zero.col", "max.ipl", "cj_house.dff", "last.ide",
        "missing.dff", "landstal", "landstal.dffx", "x",
    };
    for (const char* q : queries) queryAll(q, "Directory find");
    for (int i = 0; i < 300; ++i) { // random names + random hashes
        char name[32];
        int len = c.irand(0, 24);
        for (int j = 0; j < len; ++j)
            name[j] = "abcXYZ019._"[c.irand(0, 10)];
        name[len] = 0;
        queryAll(name, "Directory find random");
        uint32_t h = static_cast<uint32_t>(c.irand(0, 0x7FFFFFFF));
        uint32_t pa = 7, sa = 8, pb = 7, sb = 8;
        c.expectEq(oFindH(&a, h, &pa, &sa), rFindH(&b, h, &pb, &sb),
                   "Directory find random hash");
        c.expectEq(pa, pb, "Directory find random hash posn");
        c.expectEq(sa, sb, "Directory find random hash size");
    }
}
