// Host tests for CSetPieces (reversed, NOT verified on device).
// CSetPiece::Update is not reversed yet (class CSetPiece ledger
// rows), so its stub is strong; CTimer::m_FrameCounter and the
// CGenericGameStorage work-buffer helpers are already reversed in
// other repo files, so their stubs are weak (attribute in front
// of the out-of-line definition).
#undef NDEBUG
#include "../source/game/Control/SetPieces.h"
#include "../source/game/Core/GenericGameStorage.h"
#include "../source/game/Core/Timer.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            failures++;                                                 \
        }                                                               \
    } while (0)

// ---- stubs / doubles ----
static std::vector<int> g_updated;
static int32 g_shrinkTo = -1; // if >= 0, Update() sets NumSetPieces

void CSetPiece::Update() {
    g_updated.push_back(
        static_cast<int>(this - CSetPieces::aSetPieces));
    if (g_shrinkTo >= 0)
        CSetPieces::NumSetPieces = g_shrinkTo;
}

__attribute__((weak)) uint32 CTimer::m_FrameCounter = 0;

static std::vector<std::vector<uint8>> g_saved;
static std::vector<std::vector<uint8>> g_loadQueue;
static bool g_saveResult = true;
static bool g_loadResult = true;

__attribute__((weak)) bool
CGenericGameStorage::_SaveDataToWorkBuffer(void* data, int32 size) {
    const uint8* p = static_cast<const uint8*>(data);
    g_saved.emplace_back(p, p + size);
    return g_saveResult;
}

__attribute__((weak)) bool
CGenericGameStorage::_LoadDataFromWorkBuffer(void* data, int32 size) {
    if (!g_loadQueue.empty()) {
        std::memcpy(data, g_loadQueue.front().data(),
                    static_cast<std::size_t>(size));
        g_loadQueue.erase(g_loadQueue.begin());
    }
    return g_loadResult;
}

static void Reset() {
    std::memset(CSetPieces::aSetPieces, 0, sizeof(CSetPieces::aSetPieces));
    CSetPieces::NumSetPieces = 0;
    CSetPieces::bDebug = false;
    CTimer::m_FrameCounter = 0;
    g_updated.clear();
    g_saved.clear();
    g_loadQueue.clear();
    g_shrinkTo = -1;
    g_saveResult = true;
    g_loadResult = true;
}

int main() {
    // Init: count + bDebug reset, array contents untouched.
    Reset();
    CSetPieces::NumSetPieces = 42;
    CSetPieces::bDebug = true;
    CSetPieces::aSetPieces[0].Type = 7;
    CSetPieces::Init();
    CHECK(CSetPieces::NumSetPieces == 0);
    CHECK(CSetPieces::bDebug == false);
    CHECK(CSetPieces::aSetPieces[0].Type == 7); // quirk: not cleared

    // AddOne: corner min/max, interleaved generation/helper order,
    // fixed point *4 truncated toward zero.
    Reset();
    CSetPieces::aSetPieces[0].LastActivationTime = 12345;
    CSetPieces::AddOne(CSetPiece::SP_CREATECOPPERONFOOT,
                       CVector2D(10.5f, -20.25f),  // corner 1
                       CVector2D(-30.0f, 40.75f),  // corner 2
                       CVector2D(1.9f, -1.9f),     // generation 1
                       CVector2D(2.0f, 3.0f),      // helper 1
                       CVector2D(4.0f, 5.0f),      // generation 2
                       CVector2D(6.0f, 7.0f));     // helper 2
    CHECK(CSetPieces::NumSetPieces == 1);
    const CSetPiece& p = CSetPieces::aSetPieces[0];
    CHECK(p.iActivationAreaMinX == -120); // -30*4
    CHECK(p.iActivationAreaMinY == -81);  // -20.25*4
    CHECK(p.iActivationAreaMaxX == 42);   // 10.5*4
    CHECK(p.iActivationAreaMaxY == 163);  // 40.75*4
    CHECK(p.iGenerationCoors1X == 7);     // trunc(1.9*4)=trunc(7.6)
    CHECK(p.iGenerationCoors1Y == -7);    // trunc(-7.6), not floor
    CHECK(p.iGenerationCoors2X == 16);
    CHECK(p.iGenerationCoors2Y == 20);
    CHECK(p.iHelperPoint1X == 8);
    CHECK(p.iHelperPoint1Y == 12);
    CHECK(p.iHelperPoint2X == 24);
    CHECK(p.iHelperPoint2Y == 28);
    CHECK(p.Type == CSetPiece::SP_CREATECOPPERONFOOT);
    CHECK(p.LastActivationTime == 12345); // quirk: never written

    // Fixed-point wrap: fcvtzs saturates int32, xtn keeps low 16
    // bits. 20000*4 = 80000 -> 80000-65536 = 14464. NaN -> 0.
    Reset();
    CSetPieces::AddOne(1, CVector2D(20000.0f, std::nanf("")),
                       CVector2D(20000.0f, std::nanf("")),
                       CVector2D(0, 0), CVector2D(0, 0),
                       CVector2D(0, 0), CVector2D(0, 0));
    CHECK(CSetPieces::aSetPieces[0].iActivationAreaMinX == 14464);
    CHECK(CSetPieces::aSetPieces[0].iActivationAreaMinY == 0);

    // Capacity: 210 accepted, 211th dropped.
    Reset();
    for (int i = 0; i < 215; i++)
        CSetPieces::AddOne(2, CVector2D(0, 0), CVector2D(1, 1),
                           CVector2D(0, 0), CVector2D(0, 0),
                           CVector2D(0, 0), CVector2D(0, 0));
    CHECK(CSetPieces::NumSetPieces == 210);
    CHECK(CSetPieces::aSetPieces[209].Type == 2);

    // Update slicing: 16 pieces, frame f covers [2f, 2f+2).
    for (uint32 f = 0; f < 8; f++) {
        Reset();
        CSetPieces::NumSetPieces = 16;
        CTimer::m_FrameCounter = f + 8; // & 7 must wrap
        CSetPieces::Update();
        CHECK(g_updated.size() == 2);
        if (g_updated.size() == 2) {
            CHECK(g_updated[0] == static_cast<int>(2 * f));
            CHECK(g_updated[1] == static_cast<int>(2 * f + 1));
        }
    }
    // Uneven split: 10 pieces frame 0 -> [0,1), frame 7 -> [8,10).
    Reset();
    CSetPieces::NumSetPieces = 10;
    CTimer::m_FrameCounter = 0;
    CSetPieces::Update();
    CHECK(g_updated.size() == 1 && g_updated[0] == 0);
    Reset();
    CSetPieces::NumSetPieces = 10;
    CTimer::m_FrameCounter = 7;
    CSetPieces::Update();
    CHECK(g_updated.size() == 2 && g_updated[0] == 8 &&
          g_updated[1] == 9);
    // Empty / zero slice: no calls.
    Reset();
    CSetPieces::Update();
    CHECK(g_updated.empty());

    // Quirk: NumSetPieces re-read after each piece; shrinking it
    // mid-slice ends the loop early.
    Reset();
    CSetPieces::NumSetPieces = 16;
    CTimer::m_FrameCounter = 7; // slice [14,16)
    g_shrinkTo = 8;             // end becomes 8 after first piece
    CSetPieces::Update();
    CHECK(g_updated.size() == 1 && g_updated[0] == 14);

    // Save: count block (4) then whole array (210*32), always true
    // even when the work buffer reports failure.
    Reset();
    CSetPieces::NumSetPieces = 3;
    CSetPieces::aSetPieces[2].Type = 9;
    g_saveResult = false;
    CHECK(CSetPieces::Save() == true);
    CHECK(g_saved.size() == 2);
    if (g_saved.size() == 2) {
        CHECK(g_saved[0].size() == 4);
        int32 savedNum = 0;
        std::memcpy(&savedNum, g_saved[0].data(), 4);
        CHECK(savedNum == 3);
        CHECK(g_saved[1].size() == 210 * 0x20);
        CHECK(std::memcmp(g_saved[1].data(), CSetPieces::aSetPieces,
                          210 * 0x20) == 0);
    }

    // Load: count then whole array, always true on failure too.
    Reset();
    std::vector<uint8> numBlock(4);
    int32 loadNum = 5;
    std::memcpy(numBlock.data(), &loadNum, 4);
    std::vector<uint8> arrayBlock(210 * 0x20, 0);
    arrayBlock[0x20 + 0x1C] = 6; // aSetPieces[1].Type
    g_loadQueue = {numBlock, arrayBlock};
    g_loadResult = false;
    CSetPieces::bDebug = true;
    CHECK(CSetPieces::Load() == true);
    CHECK(CSetPieces::NumSetPieces == 5);
    CHECK(CSetPieces::aSetPieces[1].Type == 6);
    CHECK(CSetPieces::bDebug == true); // not restored

    if (failures == 0)
        std::printf("test_set_pieces: all checks passed\n");
    return failures == 0 ? 0 : 1;
}
