// Host tests for DamageMgr.cpp (CDamageManager, 25 ledger
// symbols). Externals of already-reversed classes
// (CAutomobile::SetPanelDamage/SetBumperDamage/SetDoorDamage)
// and G_aComponentDamage are weak recording/value stubs up
// front, so strong definitions win when linked together.
// CDoor::Open is not reversed yet; its stub records the call.
// rand() is libc, seeded per test.
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "../source/game/Vehicles/DamageMgr.h"

#define WEAK __attribute__((weak))

static int g_doorOpenCalls;
static void* g_doorOpenThis;
static float g_doorOpenArg;
WEAK void stub_CDoorOpen(void* door, float ratio)
    asm("_ZN5CDoor4OpenEf");
WEAK void stub_CDoorOpen(void* door, float ratio) {
    ++g_doorOpenCalls;
    g_doorOpenThis = door;
    g_doorOpenArg = ratio;
}

static int g_setPanelCalls, g_setBumperCalls, g_setDoorCalls;
static int g_lastPanel, g_lastBumper, g_lastDoor;
static bool g_lastFlag;
WEAK void stub_SetPanelDamage(CAutomobile*, ePanels panel, bool flag)
    asm("_ZN11CAutomobile14SetPanelDamageE7ePanelsb");
WEAK void stub_SetPanelDamage(CAutomobile*, ePanels panel, bool flag) {
    ++g_setPanelCalls;
    g_lastPanel = panel;
    g_lastFlag = flag;
}
WEAK void stub_SetBumperDamage(CAutomobile*, ePanels panel, bool flag)
    asm("_ZN11CAutomobile15SetBumperDamageE7ePanelsb");
WEAK void stub_SetBumperDamage(CAutomobile*, ePanels panel, bool flag) {
    ++g_setBumperCalls;
    g_lastBumper = panel;
    g_lastFlag = flag;
}
WEAK void stub_SetDoorDamage(CAutomobile*, eDoors door, bool flag)
    asm("_ZN11CAutomobile13SetDoorDamageE6eDoorsb");
WEAK void stub_SetDoorDamage(CAutomobile*, eDoors door, bool flag) {
    ++g_setDoorCalls;
    g_lastDoor = door;
    g_lastFlag = flag;
}

// Values TERAMATI from .data 0x88CF88, plus the following
// float (0.5) the CG_MAX guard in ApplyDamage may read.
WEAK float stub_G_aComponentDamage[] asm("G_aComponentDamage") = {
    2.5f, 1.25f, 3.2f, 1.4f, 2.5f, 2.8f, 0.5f, 0.5f};

static int g_failures;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++g_failures;                                               \
        }                                                               \
    } while (0)

// Seed libc rand so the first roll satisfies (rand & mask) == want.
static void SeedRand(int mask, int want) {
    for (unsigned seed = 1;; ++seed) {
        std::srand(seed);
        if ((std::rand() & mask) == want) {
            std::srand(seed);
            return;
        }
    }
}

static CDamageManager Fresh() {
    CDamageManager d;
    std::memset(&d, 0, sizeof(d));
    return d;
}

int main() {
    // GetComponentGroup mapping for every component.
    {
        CDamageManager d = Fresh();
        struct {
            tComponent comp;
            tComponentGroup group;
            int index;
        } cases[] = {
            {CT_ENGINE, CG_ENGINE, 0},
            {CT_WHEEL_FRONT_LEFT, CG_WHEEL, 0},
            {CT_WHEEL_REAR_RIGHT, CG_WHEEL, 3},
            {CT_DOOR_BONNET, CG_BONNET, 0},
            {CT_DOOR_BOOT, CG_BOOT, 1},
            {CT_DOOR_FRONT_LEFT, CG_DOOR, 2},
            {CT_DOOR_REAR_RIGHT, CG_DOOR, 5},
            {CT_PANEL_FRONT_LEFT, CG_PANEL, 0},
            {CT_PANEL_WINDSCREEN, CG_PANEL, 4},
            {CT_PANEL_FRONT_BUMPER, CG_BUMPER, 5},
            {CT_PANEL_REAR_BUMPER, CG_BUMPER, 6},
        };
        for (const auto& c : cases) {
            tComponentGroup group = CG_MAX;
            uint8 index = 0;
            CHECK(d.GetComponentGroup(c.comp, &group, &index));
            CHECK(group == c.group);
            CHECK(index == c.index);
        }
        // Negative: false, index preset 0xFE, group untouched.
        tComponentGroup group = CG_DOOR;
        uint8 index = 0;
        CHECK(!d.GetComponentGroup(static_cast<tComponent>(-1), &group,
                                   &index));
        CHECK(index == 0xFE);
        CHECK(group == CG_DOOR);
    }

    // ResetDamageStatus keeps fWheelDamageEffect.
    {
        CDamageManager d;
        std::memset(&d, 0xFF, sizeof(d));
        d.fWheelDamageEffect = 0.5f;
        d.ResetDamageStatus();
        CHECK(d.fWheelDamageEffect == 0.5f);
        CHECK(d.m_Engine == 0 && d.m_Lights == 0 && d.m_Panels == 0);
        for (uint8 w : d.m_Wheel)
            CHECK(w == 0);
        for (uint8 door : d.m_Door)
            CHECK(door == 0);
    }

    // Lights / panels / wheels / engine / aeroplane fields.
    {
        CDamageManager d = Fresh();
        d.SetLightStatus(RIGHT_TAIL_LIGHT, 2);
        CHECK(d.GetLightStatus(RIGHT_TAIL_LIGHT) == 2);
        CHECK(d.GetLightStatus(LEFT_HEADLIGHT) == 0);
        d.SetLightStatus(LEFT_HEADLIGHT, 7); // unmasked spill
        CHECK(d.GetLightStatus(LEFT_HEADLIGHT) == 3);
        CHECK(d.GetLightStatus(RIGHT_HEADLIGHT) == 1);

        d.SetPanelStatus(REAR_BUMPER, 3);
        CHECK(d.GetPanelStatus(REAR_BUMPER) == 3);
        CHECK(d.GetPanelStatus(FRONT_BUMPER) == 0);
        d.SetPanelStatus(FRONT_LEFT_PANEL, 0x1F); // spill
        CHECK(d.GetPanelStatus(FRONT_LEFT_PANEL) == 0xF);
        CHECK(d.GetPanelStatus(FRONT_RIGHT_PANEL) == 1);

        d.SetWheelStatus(REAR_RIGHT_WHEEL, 0x102);
        CHECK(d.GetWheelStatus(REAR_RIGHT_WHEEL) == 2);

        d.SetEngineStatus(300);
        CHECK(d.GetEngineStatus() == 250);
        d.SetEngineStatus(249);
        CHECK(d.GetEngineStatus() == 249);

        // Aeroplane components 12.. share m_Panels, 2 bits each.
        CDamageManager a = Fresh();
        a.SetAeroplaneCompStatus(12, 3);
        a.SetAeroplaneCompStatus(13, 1);
        CHECK(a.GetAeroplaneCompStatus(12) == 3);
        CHECK(a.GetAeroplaneCompStatus(13) == 1);
        CHECK(a.m_Panels == 0b0111u);
    }

    // Door status, both overloads and out-of-range behaviour.
    {
        CDamageManager d = Fresh();
        d.SetDoorStatus(FRONT_LEFT_DOOR, 3);
        CHECK(d.GetDoorStatus(FRONT_LEFT_DOOR) == 3);
        d.SetDoorStatus(static_cast<eDoors>(6), 4); // ignored
        CHECK(d.GetDoorStatus(static_cast<eDoors>(6)) == 4);
        CHECK(d.GetDoorStatus(static_cast<eDoors>(-1)) == 4);
        // int ids 8..11 map to doors {3, 5, 2, 4}.
        d.SetDoorStatus(8, 1);
        d.SetDoorStatus(9, 2);
        d.SetDoorStatus(10, 3);
        d.SetDoorStatus(11, 4);
        CHECK(d.m_Door[3] == 1 && d.m_Door[5] == 2);
        CHECK(d.m_Door[2] == 3 && d.m_Door[4] == 4);
        CHECK(d.GetDoorStatus(8) == 1 && d.GetDoorStatus(11) == 4);
        CHECK(d.GetDoorStatus(7) == 4 && d.GetDoorStatus(12) == 4);
        d.SetDoorStatus(12, 1); // ignored, no crash
    }

    // ProgressDoorDamage state machine.
    {
        alignas(16) static char car[0xBC8];
        std::memset(car, 0, sizeof(car));
        auto* automobile = reinterpret_cast<CAutomobile*>(car);
        CDamageManager d = Fresh();
        CHECK(!d.ProgressDoorDamage(6, automobile));
        g_doorOpenCalls = 0;
        CHECK(d.ProgressDoorDamage(FRONT_LEFT_DOOR, automobile));
        CHECK(d.m_Door[FRONT_LEFT_DOOR] == 2);
        CHECK(g_doorOpenCalls == 1 && g_doorOpenArg == 0.0f);
        CHECK(g_doorOpenThis == car + 0x770 + FRONT_LEFT_DOOR * 0x18);
        CHECK(d.ProgressDoorDamage(FRONT_LEFT_DOOR, automobile));
        CHECK(d.m_Door[FRONT_LEFT_DOOR] == 3);
        SeedRand(7, 1); // losing roll
        CHECK(!d.ProgressDoorDamage(FRONT_LEFT_DOOR, automobile));
        CHECK(d.m_Door[FRONT_LEFT_DOOR] == 3);
        SeedRand(7, 0); // winning roll
        CHECK(d.ProgressDoorDamage(FRONT_LEFT_DOOR, automobile));
        CHECK(d.m_Door[FRONT_LEFT_DOOR] == 4);
        CHECK(!d.ProgressDoorDamage(FRONT_LEFT_DOOR, automobile));
        d.m_Door[BONNET] = 7; // above 4: true, unchanged
        CHECK(d.ProgressDoorDamage(BONNET, automobile));
        CHECK(d.m_Door[BONNET] == 7);
    }

    // ProgressEngineDamage is a stub; wheel/aeroplane/panel.
    {
        CDamageManager d = Fresh();
        CHECK(!d.ProgressEngineDamage(1000.0f));
        CHECK(d.ProgressWheelDamage(0) && d.m_Wheel[0] == 1);
        CHECK(d.ProgressWheelDamage(0) && d.m_Wheel[0] == 2);
        CHECK(!d.ProgressWheelDamage(0));
        d.m_Wheel[1] = 5; // above 2 keeps incrementing
        CHECK(d.ProgressWheelDamage(1) && d.m_Wheel[1] == 6);

        CHECK(d.ProgressAeroplaneDamage(12));
        CHECK(d.GetAeroplaneCompStatus(12) == 1);
        d.SetAeroplaneCompStatus(12, 2);
        CHECK(!d.ProgressAeroplaneDamage(12));

        CDamageManager p = Fresh();
        CHECK(p.ProgressPanelDamage(FRONT_LEFT_PANEL));
        CHECK(p.GetPanelStatus(FRONT_LEFT_PANEL) == 1);
        CHECK(p.ProgressPanelDamage(FRONT_LEFT_PANEL));
        SeedRand(7, 3);
        CHECK(!p.ProgressPanelDamage(FRONT_LEFT_PANEL));
        SeedRand(7, 0);
        CHECK(p.ProgressPanelDamage(FRONT_LEFT_PANEL));
        CHECK(p.GetPanelStatus(FRONT_LEFT_PANEL) == 3);
        CHECK(!p.ProgressPanelDamage(FRONT_LEFT_PANEL));
        // Windscreen from 2 needs only a 1-in-2 roll.
        p.SetPanelStatus(WINDSCREEN_PANEL, 2);
        SeedRand(1, 1);
        CHECK(!p.ProgressPanelDamage(WINDSCREEN_PANEL));
        SeedRand(1, 0);
        CHECK(p.ProgressPanelDamage(WINDSCREEN_PANEL));
        CHECK(p.GetPanelStatus(WINDSCREEN_PANEL) == 3);
    }

    // ApplyDamage: flag gate, threshold, group dispatch.
    {
        alignas(16) static char car[0xBC8];
        std::memset(car, 0, sizeof(car));
        auto* automobile = reinterpret_cast<CAutomobile*>(car);
        CDamageManager d = Fresh();
        // bCanBeVisiblyDamaged (0xA84 bit 4) clear: no damage.
        CHECK(!d.ApplyDamage(automobile, CT_PANEL_FRONT_LEFT, 1000.0f,
                             1.0f));
        car[0xA84] = 0x10;
        // Panel multiplier 2.8: 50*2.8=140 <= 150, 100*2.8 > 150.
        // The multiplier parameter is ignored (quirk).
        CHECK(!d.ApplyDamage(automobile, CT_PANEL_FRONT_LEFT, 50.0f,
                             100.0f));
        g_setPanelCalls = 0;
        CHECK(d.ApplyDamage(automobile, CT_PANEL_FRONT_LEFT, 100.0f,
                            0.0f));
        CHECK(d.GetPanelStatus(FRONT_LEFT_PANEL) == 1);
        CHECK(d.GetLightStatus(LEFT_HEADLIGHT) == 1);
        CHECK(g_setPanelCalls == 1 && g_lastPanel == FRONT_LEFT_PANEL);
        CHECK(g_lastFlag == false);
        // Windscreen: 100*2.8*0.6=168 > 150; light bits 8..9 set.
        CHECK(d.ApplyDamage(automobile, CT_PANEL_WINDSCREEN, 100.0f,
                            1.0f));
        CHECK(d.GetPanelStatus(WINDSCREEN_PANEL) == 1);
        CHECK(((d.m_Lights >> 8) & 3u) == 1u);
        CHECK(!d.ApplyDamage(automobile, CT_PANEL_WINDSCREEN, 80.0f,
                             1.0f)); // 80*2.8*0.6=134.4
        // Bumper goes through SetBumperDamage, no light change.
        const uint32 lightsBefore = d.m_Lights;
        g_setBumperCalls = 0;
        CHECK(d.ApplyDamage(automobile, CT_PANEL_FRONT_BUMPER, 100.0f,
                            1.0f));
        CHECK(d.GetPanelStatus(FRONT_BUMPER) == 1);
        CHECK(d.m_Lights == lightsBefore);
        CHECK(g_setBumperCalls == 1 && g_lastBumper == FRONT_BUMPER);
        // Door: ProgressDoorDamage + SetDoorDamage.
        g_setDoorCalls = 0;
        g_doorOpenCalls = 0;
        CHECK(d.ApplyDamage(automobile, CT_DOOR_FRONT_LEFT, 100.0f,
                            1.0f));
        CHECK(d.m_Door[FRONT_LEFT_DOOR] == 2);
        CHECK(g_doorOpenCalls == 1);
        CHECK(g_setDoorCalls == 1 && g_lastDoor == FRONT_LEFT_DOOR);
        // Wheel and engine: true, wheel progresses, engine not.
        CHECK(d.ApplyDamage(automobile, CT_WHEEL_FRONT_LEFT, 200.0f,
                            1.0f));
        CHECK(d.m_Wheel[FRONT_LEFT_WHEEL] == 1);
        CHECK(d.ApplyDamage(automobile, CT_ENGINE, 1000.0f, 1.0f));
        CHECK(d.m_Engine == 0);
        // Failed progression roll still returns true, no callback.
        d.SetPanelStatus(FRONT_RIGHT_PANEL, 2);
        g_setPanelCalls = 0;
        SeedRand(7, 5);
        CHECK(d.ApplyDamage(automobile, CT_PANEL_FRONT_RIGHT, 100.0f,
                            1.0f));
        CHECK(d.GetPanelStatus(FRONT_RIGHT_PANEL) == 2);
        CHECK(g_setPanelCalls == 0);
    }

    // FuckCarCompletely.
    {
        CDamageManager d = Fresh();
        d.m_Lights = 0xFF;
        d.SetPanelStatus(FRONT_LEFT_PANEL, 1);
        d.FuckCarCompletely(true); // wheels untouched
        for (uint8 w : d.m_Wheel)
            CHECK(w == 0);
        for (uint8 door : d.m_Door)
            CHECK(door == 4);
        CHECK(d.m_Engine == 250);
        CHECK(d.m_Lights == 0);
        CHECK(d.m_Panels == 0); // bumper progression wiped (quirk)
        // Random wheel is only ever 0..2.
        for (unsigned seed = 1; seed <= 200; ++seed) {
            CDamageManager r = Fresh();
            std::srand(seed);
            r.FuckCarCompletely(false);
            int damaged = 0;
            for (int i = 0; i < MAX_WHEELS; ++i)
                if (r.m_Wheel[i] == 2)
                    ++damaged;
            CHECK(damaged == 1);
            CHECK(r.m_Wheel[REAR_RIGHT_WHEEL] == 0);
        }
    }

    // Car node index tables.
    {
        const int32 panelNodes[MAX_PANELS] = {15, 14, -1, -1, 18, 12, 13};
        for (int i = 0; i < MAX_PANELS; ++i)
            CHECK(CDamageManager::GetCarNodeIndexFromPanel(
                      static_cast<ePanels>(i)) == panelNodes[i]);
        CHECK(CDamageManager::GetCarNodeIndexFromPanel(
                  static_cast<ePanels>(7)) == -1);
        CHECK(CDamageManager::GetCarNodeIndexFromPanel(
                  static_cast<ePanels>(-1)) == -1);
        const int32 doorNodes[MAX_DOORS] = {16, 17, 10, 8, 11, 9};
        for (int i = 0; i < MAX_DOORS; ++i)
            CHECK(CDamageManager::GetCarNodeIndexFromDoor(
                      static_cast<eDoors>(i)) == doorNodes[i]);
        CHECK(CDamageManager::GetCarNodeIndexFromDoor(
                  static_cast<eDoors>(6)) == -1);
    }

    if (g_failures == 0)
        std::printf("test_damage_manager: all checks passed\n");
    return g_failures ? 1 : 0;
}
