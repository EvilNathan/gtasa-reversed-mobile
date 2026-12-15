// Host test for CPedDamageResponseCalculator (reversed, not verified).
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#define private public
#include "../source/game/Events/PedDamageResponseCalculator.h"
#undef private

// Weak stubs (attribute in front) for externals already reversed
// elsewhere; strong stubs only for FindPlayerPed/FindPlayerVehicle
// (not yet reversed). No libc/libm/std::/new/delete/vtable/
// typeinfo stubs: rand/strcmp are the real libc ones.

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)
static bool Near(float a, float b) { return std::fabs(a - b) < 1e-4f; }

struct State {
    void* players[4] = {};
    void* findPlayer = nullptr;
    void* findVehicle = nullptr;
    int sameGroup = 0, friends = 0, killPeds = 1;
    void* fightTask = nullptr;
    int sayId = -1, sayCalls = 0;
    int annoyCalls = 0, registerRefCalls = 0, groupRespondCalls = 0;
    int isMemberCalls = 0;
    const void* isMemberThis = nullptr;
    int eventCtorCalls = 0, eventDtorCalls = 0;
    int eventWeapon = -1, eventHitZone = -1, eventWitnessed = -1;
    uint32 eventTime = 99;
};
static State S;

// ---- weak stubs: already reversed elsewhere ----------------------
extern "C" __attribute__((weak)) void* stub_is_player(const void*) asm("_ZNK4CPed8IsPlayerEv");
extern "C" __attribute__((weak)) void* stub_is_player(const void* p) {
    for (void* q : S.players)
        if (q && q == p)
            return reinterpret_cast<void*>(uintptr_t{1});
    return nullptr;
}
extern "C" __attribute__((weak)) void* stub_annoy(void*, bool) asm("_ZN10CPlayerPed14AnnoyPlayerPedEb");
extern "C" __attribute__((weak)) void* stub_annoy(void*, bool) { ++S.annoyCalls; return nullptr; }
extern "C" __attribute__((weak)) void* stub_regref(const void*, const void**) asm("_ZN7CEntity17RegisterReferenceEPPS_");
extern "C" __attribute__((weak)) void* stub_regref(const void*, const void**) { ++S.registerRefCalls; return nullptr; }
extern "C" __attribute__((weak)) void* stub_group_respond(void*, const void*) asm("_ZN10CPlayerPed36MakeGroupRespondToPlayerTakingDamageERK12CEventDamage");
extern "C" __attribute__((weak)) void* stub_group_respond(void*, const void*) { ++S.groupRespondCalls; return nullptr; }
extern "C" __attribute__((weak)) void* stub_is_member(const void*, const void*) asm("_ZNK19CPedGroupMembership8IsMemberEPK4CPed");
extern "C" __attribute__((weak)) void* stub_is_member(const void* self, const void*) {
    ++S.isMemberCalls; S.isMemberThis = self; return nullptr;
}
extern "C" __attribute__((weak)) void* stub_same_group(const void*, const void*) asm("_ZN10CPedGroups14AreInSameGroupEPK4CPedS2_");
extern "C" __attribute__((weak)) void* stub_same_group(const void*, const void*) {
    return reinterpret_cast<void*>(static_cast<uintptr_t>(S.sameGroup));
}
extern "C" __attribute__((weak)) void* stub_friends(const void*, const void*, const void*) asm("_ZN16CPedIntelligence10AreFriendsERK4CPedS2_");
extern "C" __attribute__((weak)) void* stub_friends(const void*, const void*, const void*) {
    return reinterpret_cast<void*>(static_cast<uintptr_t>(S.friends));
}
extern "C" __attribute__((weak)) void* stub_say(void*, uint16 id, uint32, float, uint8, uint8, uint8) asm("_ZN4CPed3SayEtjfhhh");
extern "C" __attribute__((weak)) void* stub_say(void*, uint16 id, uint32, float, uint8, uint8, uint8) {
    S.sayId = id; ++S.sayCalls; return nullptr;
}
extern "C" __attribute__((weak)) void* stub_kill_peds() asm("_ZN13CLocalisation8KillPedsEv");
extern "C" __attribute__((weak)) void* stub_kill_peds() {
    return reinterpret_cast<void*>(static_cast<uintptr_t>(S.killPeds));
}
extern "C" __attribute__((weak)) void* stub_fight_task(const void*) asm("_ZNK16CPedIntelligence15GetTaskFightingEv");
extern "C" __attribute__((weak)) void* stub_fight_task(const void*) { return S.fightTask; }
extern "C" __attribute__((weak)) void stub_event_ctor(void*, void*, uint32, int, int, uint8, bool, bool) asm("_ZN12CEventDamageC1EP7CEntityj11eWeaponType14ePedPieceTypeshbb");
extern "C" __attribute__((weak)) void stub_event_ctor(void* self, void* inflictor, uint32 t, int weapon, int hitZone, uint8, bool, bool witnessed) {
    ++S.eventCtorCalls;
    S.eventTime = t; S.eventWeapon = weapon; S.eventHitZone = hitZone;
    S.eventWitnessed = witnessed;
    *reinterpret_cast<void**>(static_cast<char*>(self) + 0x18) = inflictor;
}
extern "C" __attribute__((weak)) void stub_event_dtor(void*) asm("_ZN12CEventDamageD1Ev");
extern "C" __attribute__((weak)) void stub_event_dtor(void*) { ++S.eventDtorCalls; }

// Weak storage for globals defined in other reversed TUs.
__attribute__((weak)) alignas(16) char stub_players[0x1D8 * 2] asm("_ZN6CWorld7PlayersE");
__attribute__((weak)) uint8 stub_player_in_focus asm("_ZN6CWorld13PlayerInFocusE");
__attribute__((weak)) uint32 stub_timer asm("_ZN6CTimer22m_snTimeInMillisecondsE");
__attribute__((weak)) uint8 stub_cheats[256] asm("_ZN6CCheat15m_aCheatsActiveE");
__attribute__((weak)) char* stub_active_scripts asm("_ZN11CTheScripts14pActiveScriptsE");
__attribute__((weak)) alignas(16) char stub_groups[0x4A0 * 8] asm("_ZN10CPedGroups9ms_groupsE");
__attribute__((weak)) uint8 stub_debug_invincible asm("_ZN10CPlayerPed22bDebugPlayerInvincibleE");

// ---- strong stubs: not yet reversed ------------------------------
extern "C" void* stub_find_player_ped(int) asm("_Z13FindPlayerPedi");
extern "C" void* stub_find_player_ped(int) { return S.findPlayer; }
extern "C" void* stub_find_player_vehicle(int, bool) asm("_Z17FindPlayerVehicleib");
extern "C" void* stub_find_player_vehicle(int, bool) { return S.findVehicle; }

// ---- fake objects -------------------------------------------------
template <typename T>
static T& at(void* base, int offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
static char* fakePed(float health = 100.0f, float armour = 0.0f) {
    char* p = static_cast<char*>(std::calloc(1, 0x1000));
    at<uint8>(p, 0x5A) = 3; // entity type ped
    at<float>(p, 0x6AC) = health;
    at<float>(p, 0x6B4) = armour;
    char* stats = static_cast<char*>(std::calloc(1, 0x40));
    at<float>(stats, 0x2C) = 1.0f; // m_fDefendMult
    at<void*>(p, 0x728) = stats;
    at<void*>(p, 0x538) = std::calloc(1, 0x40);  // intelligence
    at<void*>(p, 0x540) = std::calloc(1, 0x100); // player data
    return p;
}
static void reset() {
    S = State{};
    std::memset(stub_players, 0, sizeof(stub_players));
    std::memset(stub_cheats, 0, sizeof(stub_cheats));
    stub_player_in_focus = 0;
    stub_timer = 123456;
    stub_active_scripts = nullptr;
    stub_debug_invincible = 0;
}
using Calc = CPedDamageResponseCalculator;
static Calc makeCalc(const void* inflictor, float raw, int weapon,
                     int hitZone = 0, bool jumped = false) {
    return Calc(reinterpret_cast<const CEntity*>(inflictor), raw,
                static_cast<eWeaponType>(weapon),
                static_cast<ePedPieceTypes>(hitZone), jumped);
}

int main() {
    // Layout / ctor / static
    {
        char* inf = fakePed();
        Calc c = makeCalc(inf, 42.5f, 22, 9, true);
        CHECK(sizeof(Calc) == 0x18);
        CHECK(c.m_pInflictor == reinterpret_cast<const CEntity*>(inf));
        CHECK(Near(c.m_fRawDamage, 42.5f));
        CHECK(c.m_eHitZone == 9 && c.m_eWeaponUsed == 22);
        CHECK(c.m_bJumpedOutOfMovingCar);
        CHECK(Near(Calc::ms_fStealthKillDamage, 5555.55f));
    }

    // ComputeDamageResponse: already calculated -> untouched
    {
        reset();
        char* ped = fakePed();
        CPedDamageResponse r{1, 2, true, true, true, false};
        makeCalc(nullptr, 50, 22).ComputeDamageResponse(
            reinterpret_cast<CPed*>(ped), r, false);
        CHECK(Near(r.m_fHealthLost, 1) && r.m_bKilled && !r.m_bAffectsPed);
        CHECK(Near(at<float>(ped, 0x6AC), 100));
    }

    // Debug invincible: marked calculated, zero damage, early out
    {
        reset();
        char* ped = fakePed(100, 50);
        S.players[0] = ped;
        stub_debug_invincible = 1;
        CPedDamageResponse r{};
        makeCalc(nullptr, 50, 22).ComputeDamageResponse(
            reinterpret_cast<CPed*>(ped), r, false);
        CHECK(r.m_bDamageCalculated && r.m_bAffectsPed);
        CHECK(Near(r.m_fHealthLost, 0) && Near(at<float>(ped, 0x6AC), 100));
        CHECK(Near(at<float>(ped, 0x6B4), 50));
    }

    // Full path: player inflictor, NPC victim, armour absorbs part,
    // havoc++, bleeding (knife), last-damage fields, IsMember tail
    {
        reset();
        char* ped = fakePed(100, 10);
        char* inf = fakePed();
        S.players[0] = inf;
        S.findPlayer = inf;
        at<int32>(at<void*>(inf, 0x540), 0x4C) = 2; // player group 2
        CPedDamageResponse r{};
        Calc c = makeCalc(inf, 30, 4); // knife
        c.ComputeDamageResponse(reinterpret_cast<CPed*>(ped), r, false);
        CHECK(Near(r.m_fArmourLost, 10));
        CHECK(Near(r.m_fHealthLost, 20));
        CHECK(Near(at<float>(ped, 0x6AC), 80));
        CHECK(Near(at<float>(ped, 0x6B4), 0));
        CHECK(!r.m_bKilled && r.m_bDamageCalculated && r.m_bAffectsPed);
        CHECK(at<int32>(stub_players, 0x17C) == 1); // HavocCaused
        CHECK(at<uint8>(ped, 0x8FF) == 200);        // BleedingFrames
        CHECK(at<int8>(ped, 0x93C) == 4);
        CHECK(at<void*>(ped, 0x940) == inf);
        CHECK(at<uint32>(ped, 0x948) == 123456);
        CHECK(S.registerRefCalls == 1);
        CHECK(S.isMemberCalls == 1);
        CHECK(S.isMemberThis == stub_groups + 2 * 0x4A0 + 0x10);
        CHECK(S.annoyCalls == 0 && S.groupRespondCalls == 0);
    }

    // Player victim: 0.33 defend scale, armour/energy timers,
    // annoy + group respond event
    {
        reset();
        char* ped = fakePed(100, 100);
        char* inf = fakePed();
        S.players[0] = ped;
        S.findPlayer = ped;
        at<uint8>(ped, 0x585) = 1; // bInVehicle
        CPedDamageResponse r{};
        makeCalc(inf, 100, 22).ComputeDamageResponse(
            reinterpret_cast<CPed*>(ped), r, false);
        CHECK(Near(r.m_fArmourLost, 33));
        CHECK(Near(r.m_fHealthLost, 0));
        CHECK(at<uint32>(stub_players, 0x124) == 123456);
        CHECK(S.annoyCalls == 1);
        CHECK(S.groupRespondCalls == 1);
        CHECK(S.eventCtorCalls == 1 && S.eventDtorCalls == 1);
        CHECK(S.eventTime == 0 && S.eventWeapon == 22 && S.eventWitnessed == 1);
        // total damage 33 > 0 but victim is player: no bleeding,
        // energy timer set, last damage recorded
        CHECK(at<uint32>(stub_players, 0x120) == 123456);
        CHECK(at<void*>(ped, 0x940) == inf);
    }

    // AccountForPedDamageStats variants
    {
        reset();
        char* ped = fakePed();
        char* inf = fakePed();
        CPedDamageResponse r{};
        // NPC defend mult 2.0
        at<float>(at<void*>(ped, 0x728), 0x2C) = 2.0f;
        Calc c = makeCalc(nullptr, 10, 22);
        c.AccountForPedDamageStats(reinterpret_cast<CPed*>(ped), r);
        CHECK(Near(c.m_fRawDamage, 20));
        // same group as player inflictor: *0.1 capped 12.5
        at<float>(at<void*>(ped, 0x728), 0x2C) = 1.0f;
        S.players[0] = inf;
        S.sameGroup = 1;
        Calc c2 = makeCalc(inf, 1000, 22);
        c2.AccountForPedDamageStats(reinterpret_cast<CPed*>(ped), r);
        CHECK(Near(c2.m_fRawDamage, 12.5f));
        // flamethrower exempt from same-group scale-down
        Calc c3 = makeCalc(inf, 100, 37);
        c3.AccountForPedDamageStats(reinterpret_cast<CPed*>(ped), r);
        CHECK(Near(c3.m_fRawDamage, 100));
        // stealth-kill damage exempt
        Calc c4 = makeCalc(inf, Calc::ms_fStealthKillDamage, 8);
        c4.AccountForPedDamageStats(reinterpret_cast<CPed*>(ped), r);
        CHECK(Near(c4.m_fRawDamage, Calc::ms_fStealthKillDamage));
        // not same group: no scale-down
        S.sameGroup = 0;
        Calc c5 = makeCalc(inf, 100, 22);
        c5.AccountForPedDamageStats(reinterpret_cast<CPed*>(ped), r);
        CHECK(Near(c5.m_fRawDamage, 100));
        // player victim, friends with inflictor: 0.33 then *0.1
        reset();
        S.players[0] = ped;
        S.friends = 1;
        Calc c6 = makeCalc(inf, 100, 22);
        c6.AccountForPedDamageStats(reinterpret_cast<CPed*>(ped), r);
        CHECK(Near(c6.m_fRawDamage, 3.3f));
        // player victim, CharCreatedBy==2, not friends
        S.friends = 0;
        at<uint8>(ped, 0x548) = 2;
        Calc c7 = makeCalc(inf, 100, 22);
        c7.AccountForPedDamageStats(reinterpret_cast<CPed*>(ped), r);
        CHECK(Near(c7.m_fRawDamage, 3.3f));
        // explosion exempt in CharCreatedBy path
        Calc c8 = makeCalc(inf, 100, 51);
        c8.AccountForPedDamageStats(reinterpret_cast<CPed*>(ped), r);
        CHECK(Near(c8.m_fRawDamage, 33));
    }

    // AccountForPedArmour variants
    {
        reset();
        char* ped = fakePed(100, 30);
        CPedDamageResponse r{};
        Calc c = makeCalc(nullptr, 10, 53); // drowning bypasses
        c.AccountForPedArmour(reinterpret_cast<CPed*>(ped), r);
        CHECK(Near(c.m_fRawDamage, 10) && Near(at<float>(ped, 0x6B4), 30));
        Calc c2 = makeCalc(nullptr, 10, 22);
        c2.AccountForPedArmour(reinterpret_cast<CPed*>(ped), r);
        CHECK(Near(c2.m_fRawDamage, 0) && Near(r.m_fArmourLost, 10));
        CHECK(Near(at<float>(ped, 0x6B4), 20));
    }

    // ComputeWillKillPed: bulletproof cheat early return
    {
        reset();
        char* ped = fakePed(100);
        S.players[0] = ped;
        stub_cheats[69] = 1;
        CPedDamageResponse r{};
        makeCalc(nullptr, 50, 22).ComputeWillKillPed(
            reinterpret_cast<CPed*>(ped), r, false);
        CHECK(Near(at<float>(ped, 0x6AC), 100));
        CHECK(Near(r.m_fHealthLost, 0) && !r.m_bKilled);
        // weapon >= 47 not protected
        makeCalc(nullptr, 50, 51).ComputeWillKillPed(
            reinterpret_cast<CPed*>(ped), r, false);
        CHECK(Near(at<float>(ped, 0x6AC), 50));
    }

    // Instant kill: sniper headshot (v=0 path, no rand)
    {
        reset();
        char* ped = fakePed(100);
        CPedDamageResponse r{};
        makeCalc(nullptr, 1, 34, 9).ComputeWillKillPed(
            reinterpret_cast<CPed*>(ped), r, false);
        CHECK(r.m_bInstantKill && r.m_bKilled);
        CHECK(Near(r.m_fHealthLost, 100) && Near(at<float>(ped, 0x6AC), 0));
        // non-headshot sniper: normal damage
        char* ped2 = fakePed(100);
        CPedDamageResponse r2{};
        makeCalc(nullptr, 1, 34, 0).ComputeWillKillPed(
            reinterpret_cast<CPed*>(ped2), r2, false);
        CHECK(!r2.m_bInstantKill && !r2.m_bKilled);
        CHECK(Near(at<float>(ped2, 0x6AC), 99));
    }

    // Super-punch + intro1 scaling in ComputeWillKillPed/Adjust
    {
        reset();
        char* ped = fakePed(100);
        stub_cheats[75] = 1;
        Calc c = makeCalc(nullptr, 1, 14); // flowers, mask bit 14
        c.AdjustPedDamage(reinterpret_cast<CPed*>(ped));
        CHECK(Near(c.m_fRawDamage, 100));
        char script[0x20] = {};
        std::strcpy(script + 0x10, "intro1");
        stub_active_scripts = script;
        S.findPlayer = ped;
        Calc c2 = makeCalc(nullptr, 100, 22);
        c2.AdjustPedDamage(reinterpret_cast<CPed*>(ped));
        CHECK(Near(c2.m_fRawDamage, 77));
        Calc c3 = makeCalc(nullptr, 5, 22);
        c3.AdjustPedDamage(nullptr); // null ped, no super-punch weapon
        CHECK(Near(c3.m_fRawDamage, 5));
    }

    // Fall from moving car: health clamped at 5, speak 345
    {
        reset();
        char* ped = fakePed(50);
        CPedDamageResponse r{};
        makeCalc(nullptr, 100, 54, 0, true).ComputeWillKillPed(
            reinterpret_cast<CPed*>(ped), r, true);
        CHECK(!r.m_bKilled);
        CHECK(Near(at<float>(ped, 0x6AC), 5));
        CHECK(Near(r.m_fHealthLost, 45));
        CHECK(S.sayId == 345);
    }

    // Normal kill / survive + speak ids
    {
        reset();
        char* ped = fakePed(10);
        CPedDamageResponse r{};
        makeCalc(nullptr, 9.5f, 22).ComputeWillKillPed(
            reinterpret_cast<CPed*>(ped), r, false);
        CHECK(r.m_bKilled && Near(at<float>(ped, 0x6AC), 0));
        char* ped2 = fakePed(100);
        CPedDamageResponse r2{};
        makeCalc(nullptr, 3, 22).ComputeWillKillPed(
            reinterpret_cast<CPed*>(ped2), r2, true);
        CHECK(S.sayId == 345); // raw<5, health>10
        char* ped3 = fakePed(100);
        CPedDamageResponse r3{};
        makeCalc(nullptr, 6, 22).ComputeWillKillPed(
            reinterpret_cast<CPed*>(ped3), r3, true);
        CHECK(S.sayId == 344); // raw>=5
        char* ped4 = fakePed(100);
        CPedDamageResponse r4{};
        makeCalc(nullptr, 3, 53).ComputeWillKillPed(
            reinterpret_cast<CPed*>(ped4), r4, true);
        CHECK(S.sayId == 357); // drowning
    }

    // IsBleedingWeapon
    {
        reset();
        char* ped = fakePed();
        CHECK(makeCalc(nullptr, 1, 4).IsBleedingWeapon(reinterpret_cast<CPed*>(ped)));
        CHECK(makeCalc(nullptr, 1, 8).IsBleedingWeapon(reinterpret_cast<CPed*>(ped)));
        CHECK(makeCalc(nullptr, 1, 9).IsBleedingWeapon(reinterpret_cast<CPed*>(ped)));
        CHECK(!makeCalc(nullptr, 1, 5).IsBleedingWeapon(reinterpret_cast<CPed*>(ped)));
        CHECK(!makeCalc(nullptr, 1, 22).IsBleedingWeapon(reinterpret_cast<CPed*>(ped)));
        S.players[0] = ped;
        CHECK(!makeCalc(nullptr, 1, 4).IsBleedingWeapon(reinterpret_cast<CPed*>(ped)));
    }

    // ComputeWillForceDeath: gates
    {
        reset();
        char* ped = fakePed(100);
        CPedDamageResponse r{};
        at<uint8>(ped, 0x589) = 0x10; // bNoCriticalHits
        CHECK(!makeCalc(nullptr, 100, 34, 9).ComputeWillForceDeath(
            reinterpret_cast<CPed*>(ped), r));
        at<uint8>(ped, 0x589) = 0;
        CHECK(!makeCalc(nullptr, 100, 53, 9).ComputeWillForceDeath(
            reinterpret_cast<CPed*>(ped), r)); // weapon > 52
        // firearm rand path: v=rand()&7; v==0 -> headshot decides
        unsigned seed = 1;
        for (;; ++seed) {
            std::srand(seed);
            if ((std::rand() & 7) == 0)
                break;
        }
        std::srand(seed);
        CHECK(makeCalc(nullptr, 1, 22, 9).ComputeWillForceDeath(
            reinterpret_cast<CPed*>(ped), r));
        seed = 1;
        for (;; ++seed) {
            std::srand(seed);
            if ((std::rand() & 7) != 0)
                break;
        }
        std::srand(seed);
        CHECK(!makeCalc(nullptr, 1, 22, 9).ComputeWillForceDeath(
            reinterpret_cast<CPed*>(ped), r));
        // firearm, in vehicle with vehicle: headshot decides
        at<uint8>(ped, 0x585) = 1;
        at<void*>(ped, 0x708) = fakePed();
        CHECK(makeCalc(nullptr, 1, 22, 9).ComputeWillForceDeath(
            reinterpret_cast<CPed*>(ped), r));
        CHECK(!makeCalc(nullptr, 1, 22, 0).ComputeWillForceDeath(
            reinterpret_cast<CPed*>(ped), r));
        at<uint8>(ped, 0x585) = 0;
        at<void*>(ped, 0x708) = nullptr;
        // player inflictor, playerData field 0x8C == 5: headshot
        char* inf = fakePed();
        S.players[0] = inf;
        at<int32>(at<void*>(inf, 0x540), 0x8C) = 5;
        CHECK(makeCalc(inf, 1, 22, 9).ComputeWillForceDeath(
            reinterpret_cast<CPed*>(ped), r));
        CHECK(!makeCalc(inf, 1, 22, 0).ComputeWillForceDeath(
            reinterpret_cast<CPed*>(ped), r));
    }

    // Explosives
    {
        reset();
        char* ped = fakePed(50);
        CPedDamageResponse r{};
        CHECK(makeCalc(nullptr, 50, 51).ComputeWillForceDeath(
            reinterpret_cast<CPed*>(ped), r)); // 50+1 > 50
        CHECK(!makeCalc(nullptr, 49, 51).ComputeWillForceDeath(
            reinterpret_cast<CPed*>(ped), r)); // 49+1 !> 50
        S.killPeds = 0;
        CHECK(!makeCalc(nullptr, 100, 51).ComputeWillForceDeath(
            reinterpret_cast<CPed*>(ped), r));
        S.killPeds = 1;
        S.players[0] = ped;
        CHECK(!makeCalc(nullptr, 100, 51).ComputeWillForceDeath(
            reinterpret_cast<CPed*>(ped), r));
        S.players[0] = nullptr;
        at<uint8>(ped, 0x585) = 1;
        CHECK(!makeCalc(nullptr, 100, 51).ComputeWillForceDeath(
            reinterpret_cast<CPed*>(ped), r));
    }

    // Katana stealth kill: rand consumption order
    {
        reset();
        char* ped = fakePed(100);
        char* inf = fakePed();
        S.players[0] = inf;
        CPedDamageResponse r{};
        CHECK(!makeCalc(inf, 1, 8).ComputeWillForceDeath(
            reinterpret_cast<CPed*>(ped), r)); // no fight task
        char* task = static_cast<char*>(std::calloc(1, 0x40));
        S.fightTask = task;
        at<uint8>(task, 0x38) = 11;
        at<uint8>(task, 0x39) = 2;
        // find a seed whose first rand is odd -> immediate true
        unsigned seed = 1;
        for (;; ++seed) {
            std::srand(seed);
            if (std::rand() & 1)
                break;
        }
        std::srand(seed);
        CHECK(makeCalc(inf, 1, 8).ComputeWillForceDeath(
            reinterpret_cast<CPed*>(ped), r));
        // byte 0x39 != 2: second-stage rand&7 must be 0
        at<uint8>(task, 0x39) = 0;
        seed = 1;
        for (;; ++seed) {
            std::srand(seed);
            if ((std::rand() & 7) == 0)
                break;
        }
        std::srand(seed);
        CHECK(makeCalc(inf, 1, 8).ComputeWillForceDeath(
            reinterpret_cast<CPed*>(ped), r));
        seed = 1;
        for (;; ++seed) {
            std::srand(seed);
            if ((std::rand() & 7) != 0)
                break;
        }
        std::srand(seed);
        CHECK(!makeCalc(inf, 1, 8).ComputeWillForceDeath(
            reinterpret_cast<CPed*>(ped), r));
        // non-player inflictor
        S.players[0] = nullptr;
        CHECK(!makeCalc(inf, 1, 8).ComputeWillForceDeath(
            reinterpret_cast<CPed*>(ped), r));
    }

    if (failures == 0)
        std::printf("ALL PASS\n");
    return failures ? 1 : 0;
}
