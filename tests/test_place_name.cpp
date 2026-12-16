// Host tests for CPlaceName (reversed, NOT verified on
// device). External stubs are at the front, out-of-line:
// stubs for symbols already reversed in this repo (CWorld,
// CGame, CHud, CTheZones, CEntryExitManager) are weak;
// CZone::GetTranslatedName is still unmapped, so its stub is
// strong.
#undef NDEBUG
#include <cstdio>
#include <cstring>

#include "../source/game/Core/PlaceName.h"
#include "../source/game/Core/Vector.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- external stubs --------------------------------------------------
static CZone* g_zoneResult = nullptr;
static CVector g_findPos(0.0f, 0.0f, 0.0f);
static int g_findCheckType = -1;
static int g_findCalls = 0;
static CVector g_outsideDelta(0.0f, 0.0f, 0.0f);
static int g_outsideCalls = 0;
static uint16* g_setName = nullptr;
static int g_setForce = -1;
static int g_setCalls = 0;

extern CZone* stub_FindSmallest(const CVector*, uint8)
    asm("_ZN9CTheZones27FindSmallestZoneForPositionEPK7CVectorh");
__attribute__((weak)) CZone* stub_FindSmallest(const CVector* pos,
                                               uint8 checkType) {
    g_findPos = *pos;
    g_findCheckType = checkType;
    ++g_findCalls;
    return g_zoneResult;
}

extern void stub_GetPosOutside(CVector&)
    asm("_ZN17CEntryExitManager33GetPositionRelativeToOutsideWorldER7CVector");
__attribute__((weak)) void stub_GetPosOutside(CVector& pos) {
    ++g_outsideCalls;
    pos.x += g_outsideDelta.x;
    pos.y += g_outsideDelta.y;
    pos.z += g_outsideDelta.z;
}

extern void stub_SetZoneName(uint16*, uint8)
    asm("_ZN4CHud11SetZoneNameEPth");
__attribute__((weak)) void stub_SetZoneName(uint16* name, uint8 force) {
    g_setName = name;
    g_setForce = force;
    ++g_setCalls;
}

extern char stub_Players[] asm("_ZN6CWorld7PlayersE");
__attribute__((weak)) alignas(16) char stub_Players[2 * 0x1D8] = {};

extern uint8 stub_PlayerInFocus asm("_ZN6CWorld13PlayerInFocusE");
__attribute__((weak)) uint8 stub_PlayerInFocus = 0;

extern int32 stub_currArea asm("_ZN5CGame8currAreaE");
__attribute__((weak)) int32 stub_currArea = 0;

extern int32 stub_ZoneState asm("_ZN4CHud11m_ZoneStateE");
__attribute__((weak)) int32 stub_ZoneState = 0;

extern uint16* stub_pLastZoneName asm("_ZN4CHud15m_pLastZoneNameE");
__attribute__((weak)) uint16* stub_pLastZoneName = nullptr;

// Strong: CZone is not reversed yet. Identity cast gives each
// zone a distinct, recognisable "translated name" pointer.
extern uint16* stub_GetTranslatedName(CZone*)
    asm("_ZN5CZone17GetTranslatedNameEv");
uint16* stub_GetTranslatedName(CZone* zone) {
    return reinterpret_cast<uint16*>(zone);
}

// ---- helpers ---------------------------------------------------------
alignas(16) static char g_ped[0x720];
alignas(16) static char g_vehicle[0x40];
alignas(16) static char g_matrix[0x50];

static void SetPtr(char* base, int offset, const void* ptr) {
    std::memcpy(base + offset, &ptr, sizeof(ptr));
}
static void SetPos(char* base, int offset, float x, float y, float z) {
    const float v[3] = {x, y, z};
    std::memcpy(base + offset, v, sizeof(v));
}
static void SetPlayerPed(int slot, void* ped) {
    std::memcpy(stub_Players + slot * 0x1D8, &ped, sizeof(ped));
}
static void ResetPed() {
    std::memset(g_ped, 0, sizeof(g_ped));
    std::memset(g_vehicle, 0, sizeof(g_vehicle));
    std::memset(g_matrix, 0, sizeof(g_matrix));
    stub_PlayerInFocus = 0;
    stub_currArea = 0;
    g_outsideDelta = CVector(0.0f, 0.0f, 0.0f);
    g_findCalls = g_outsideCalls = g_setCalls = 0;
    g_setName = nullptr;
    g_setForce = -1;
    SetPlayerPed(0, g_ped);
    SetPlayerPed(1, nullptr);
}

int main() {
    CZone zoneA{}, zoneB{}, zoneC{};
    zoneA.TextLabel = 0x1111;
    zoneB.TextLabel = 0x1111; // same label as A
    zoneC.TextLabel = 0x2222;

    // Ctor / Init clear pNavZone+Timer, padding untouched.
    {
        CPlaceName pn;
        CHECK(pn.pNavZone == nullptr && pn.Timer == 0);
        std::memset(static_cast<void*>(&pn), 0xAB, sizeof(pn));
        pn.Init();
        CHECK(pn.pNavZone == nullptr && pn.Timer == 0);
        const unsigned char* bytes =
            reinterpret_cast<const unsigned char*>(&pn);
        CHECK(bytes[0xA] == 0xAB && bytes[0xF] == 0xAB);
    }

    // Display: null and set zone, Timer untouched, force 0.
    {
        ResetPed();
        CPlaceName pn;
        pn.Timer = 77;
        pn.Display();
        CHECK(g_setCalls == 1 && g_setName == nullptr && g_setForce == 0);
        pn.pNavZone = &zoneA;
        pn.Display();
        CHECK(g_setName == reinterpret_cast<uint16*>(&zoneA));
        CHECK(pn.Timer == 77);
    }

    // ProcessAfterFrontEndShutDown: HUD state cleared,
    // Timer=250, pNavZone kept (quirk).
    {
        CPlaceName pn;
        pn.pNavZone = &zoneA;
        pn.Timer = 1;
        stub_ZoneState = 5;
        stub_pLastZoneName = reinterpret_cast<uint16*>(&zoneB);
        pn.ProcessAfterFrontEndShutDown();
        CHECK(stub_ZoneState == 0 && stub_pLastZoneName == nullptr);
        CHECK(pn.Timer == 250 && pn.pNavZone == &zoneA);
    }

    // GetForMap with no ped: z=0, no outside-world call,
    // own state untouched.
    {
        ResetPed();
        SetPlayerPed(0, nullptr);
        g_zoneResult = &zoneA;
        CPlaceName pn;
        pn.pNavZone = &zoneB;
        pn.Timer = 42;
        uint16* name = pn.GetForMap(100.0f, -200.0f);
        CHECK(name == reinterpret_cast<uint16*>(&zoneA));
        CHECK(g_findCalls == 1 && g_findCheckType == 0);
        CHECK(g_findPos.x == 100.0f && g_findPos.y == -200.0f &&
              g_findPos.z == 0.0f);
        CHECK(g_outsideCalls == 0);
        CHECK(pn.pNavZone == &zoneB && pn.Timer == 42);
    }

    // GetForMap on foot, simple transform: z is the player z
    // after the outside-world adjustment; x/y from arguments.
    {
        ResetPed();
        SetPos(g_ped, 0x8, 1.0f, 2.0f, 3.0f);
        g_outsideDelta = CVector(10.0f, 20.0f, 30.0f);
        g_zoneResult = &zoneC;
        CPlaceName pn;
        CHECK(pn.GetForMap(5.0f, 6.0f) ==
              reinterpret_cast<uint16*>(&zoneC));
        CHECK(g_outsideCalls == 1);
        CHECK(g_findPos.x == 5.0f && g_findPos.y == 6.0f &&
              g_findPos.z == 33.0f);
    }

    // GetForMap in vehicle with matrix: position entity is
    // the vehicle, translation from matrix +0x30; slot 1.
    {
        ResetPed();
        stub_PlayerInFocus = 1;
        SetPlayerPed(0, nullptr);
        SetPlayerPed(1, g_ped);
        g_ped[0x585] = 1; // bInVehicle
        SetPtr(g_ped, 0x708, g_vehicle);
        SetPos(g_ped, 0x8, 99.0f, 99.0f, 99.0f);     // ignored
        SetPos(g_vehicle, 0x8, 88.0f, 88.0f, 88.0f); // ignored
        SetPtr(g_vehicle, 0x18, g_matrix);
        SetPos(g_matrix, 0x30, 7.0f, 8.0f, 9.0f);
        g_zoneResult = &zoneA;
        CPlaceName pn;
        pn.GetForMap(-1.0f, -2.0f);
        CHECK(g_findPos.x == -1.0f && g_findPos.y == -2.0f &&
              g_findPos.z == 9.0f);
    }

    // Process: switch from null, then same zone decrements
    // and saturates at 0.
    {
        ResetPed();
        SetPos(g_ped, 0x8, 10.0f, 20.0f, 30.0f);
        g_outsideDelta = CVector(1.0f, 2.0f, 3.0f);
        g_zoneResult = &zoneA;
        CPlaceName pn;
        pn.Process();
        CHECK(pn.pNavZone == &zoneA && pn.Timer == 250);
        CHECK(g_findPos.x == 11.0f && g_findPos.y == 22.0f &&
              g_findPos.z == 33.0f);
        CHECK(g_setName == reinterpret_cast<uint16*>(&zoneA) &&
              g_setForce == 0);
        pn.Process();
        CHECK(pn.pNavZone == &zoneA && pn.Timer == 249);
        pn.Timer = 0;
        pn.Process();
        CHECK(pn.Timer == 0); // saturates, no wrap
    }

    // Process: different zone, same TextLabel -> keep old.
    {
        ResetPed();
        g_zoneResult = &zoneB;
        CPlaceName pn;
        pn.pNavZone = &zoneA;
        pn.Timer = 10;
        pn.Process();
        CHECK(pn.pNavZone == &zoneA && pn.Timer == 9);
        CHECK(g_setName == reinterpret_cast<uint16*>(&zoneA));
    }

    // Process: different label outdoors -> switch, Timer=250.
    {
        ResetPed();
        g_zoneResult = &zoneC;
        CPlaceName pn;
        pn.pNavZone = &zoneA;
        pn.Timer = 10;
        pn.Process();
        CHECK(pn.pNavZone == &zoneC && pn.Timer == 250);
        CHECK(g_setName == reinterpret_cast<uint16*>(&zoneC));
    }

    // Process: different label indoors (currArea != 0) ->
    // keep old zone, decrement.
    {
        ResetPed();
        stub_currArea = 1;
        g_zoneResult = &zoneC;
        CPlaceName pn;
        pn.pNavZone = &zoneA;
        pn.Timer = 10;
        pn.Process();
        CHECK(pn.pNavZone == &zoneA && pn.Timer == 9);
        CHECK(g_setName == reinterpret_cast<uint16*>(&zoneA));
    }

    // Process: no zone -> pNavZone=nullptr but Timer ends at
    // 250 (the 0 store is overwritten, quirk), name null.
    {
        ResetPed();
        g_zoneResult = nullptr;
        CPlaceName pn;
        pn.pNavZone = &zoneA;
        pn.Timer = 10;
        pn.Process();
        CHECK(pn.pNavZone == nullptr && pn.Timer == 250);
        CHECK(g_setName == nullptr && g_setForce == 0);
    }

    if (failures == 0)
        std::printf("test_place_name: all checks passed\n");
    return failures != 0;
}
