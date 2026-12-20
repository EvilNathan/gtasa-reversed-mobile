#include "Cheat.h"

#include <cstddef>
#include <cstring>
#include <strings.h>

#include "../Maths/Matrix.h"  // CMatrix::SetRotate
#include "KeyGen.h"           // CKeyGen::GetKey
#include "Pad.h"              // CPad, CVector2D
#include "Stats.h"            // CStats
#include "Streaming.h"        // CStreaming, CStreamingInfo, CEntity
#include "Timer.h"            // CTimer
#include "Vector.h"           // CVector
#include "World.h"            // CWorld, CPlayerInfo

// CCheat — reimplemented from the arm64 disassembly of the locked
// target build (SHA-256 12527bfd...), functions at
// 0x3C1248..0x3C54F4, statics/tables read from .data + relocations.
// Status: reversed, NOT yet verified on device. Claims are TERAMATI
// unless marked INFERENSI / BELUM TERBUKTI. Quirks are kept as-is
// and noted where they look like original bugs.
//
// External classes not yet reversed are declared minimally below
// with their original mangled names (same practice as Pad.cpp);
// raw offsets are TERAMATI from the disassembly. Including this TU
// next to the real headers for those classes will need dedupe by
// the coordinator (Clock.h/Physical.h CCheat placeholders first).

enum eWeaponType : int32;
enum ePedPieceTypes : int32;
enum RsKeyCodes : int32;
enum OSKeyboardKey : int32;
enum HIDMapping : int32;

class CPed : public CEntity {
public:
    void GiveWeapon(eWeaponType weapon, uint32 ammo, bool a);
    void GiveDelayedWeapon(eWeaponType weapon, uint32 ammo);
    void SetCurrentWeapon(eWeaponType weapon);
    bool IsPlayer() const;
};

class CPlayerPed : public CPed {
public:
    static uint8 bDebugPlayerInvincible;  // 0xC8DCE8
    static uint8 bDebugTargetting;        // 0xC8DCE9
    static uint8 bDebugTapToTarget;       // 0xC8DCEA
    void CheatWantedLevel(int32 level);
    void ClearWeaponTarget();
};

CPlayerPed* FindPlayerPed(int32 player);
class CVehicle : public CEntity {
public:
    static void* operator new(std::size_t size);
    static void* operator new(std::size_t, void* p) { return p; }
};
CVehicle* FindPlayerVehicle(int32 player, bool a);

class CAutomobile : public CVehicle {
public:
    CAutomobile(int32 model, uint8 a, uint8 b);
    void PlaceOnRoadProperly();
};
class CBike : public CVehicle {
public:
    CBike(int32 model, uint8 a);
    void PlaceOnRoadProperly();
};
class CBmx : public CVehicle {
public:
    CBmx(int32 model, uint8 a);
};
class CBoat : public CVehicle {
public:
    CBoat(int32 model, uint8 a);
};
class CHeli : public CVehicle {
public:
    CHeli(int32 model, uint8 a);
};
class CMonsterTruck : public CVehicle {
public:
    CMonsterTruck(int32 model, uint8 a);
};
class CPlane : public CVehicle {
public:
    CPlane(int32 model, uint8 a);
};
class CQuadBike : public CVehicle {
public:
    CQuadBike(int32 model, uint8 a);
};
class CTrailer : public CVehicle {
public:
    CTrailer(int32 model, uint8 a);
};

class CClock {
public:
    static uint8 ms_nGameClockDays;
    static uint8 ms_nGameClockHours;
    static uint8 ms_nGameClockMinutes;
    static uint16 ms_nGameClockSeconds;
    static void SetGameClock(uint8 hours, uint8 minutes, uint8 day);
};

class CWeather {
public:
    static float Rain;  // 0xD21720
    static float Wind;  // 0xD21728
    static void ForceWeatherNow(int16 weather);
    static void ReleaseWeather();
};

class CClothes {
public:
    static void RebuildPlayer(CPlayerPed* player, bool a);
};

class CPedClothesDesc {
public:
    void SetTextureAndModel(const char* texture, const char* model,
                            int32 part);
};

class CPedType {
public:
    static void SetPedTypeAsAcquaintance(int32 type, int32 other,
                                         uint32 respect);
    static uint32 GetPedFlag(int32 type);
};

class CAcquaintance {
public:
    void SetAsAcquaintance(int32 type, uint32 flags);
};

// Event objects live on the stack in the original; sizes are the
// stack slots TERAMATI at the call sites (INFERENSI exact size).
class CEvent {
public:
    void* m_vptr;
};
class CEventAcquaintancePed : public CEvent {
public:
    explicit CEventAcquaintancePed(CPed* ped);
    ~CEventAcquaintancePed();

private:
    uint8 m_pad[0x18];
};
VALIDATE_SIZE(CEventAcquaintancePed, 0x20);
extern void* g_vtableCEventAcquaintancePedHate[]
    asm("_ZTV25CEventAcquaintancePedHate");

class CPedDamageResponse {
public:
    uint8 m_pad[0x10];
};
class CPedDamageResponseCalculator {
public:
    CPedDamageResponseCalculator(const CEntity* entity, float damage,
                                 eWeaponType weapon,
                                 ePedPieceTypes piece, bool a);
    ~CPedDamageResponseCalculator();
    void ComputeDamageResponse(CPed* ped, CPedDamageResponse& response,
                               bool a);

private:
    uint8 m_pad[0x28];
};
VALIDATE_SIZE(CPedDamageResponseCalculator, 0x28);

class CEventDamage : public CEvent {
public:
    CEventDamage(CEntity* entity, uint32 time, eWeaponType weapon,
                 ePedPieceTypes piece, uint8 a, bool b, bool c);
    ~CEventDamage();
    bool AffectsPed(CPed* ped) const;

    uint8 m_pad[0x42];  // response at +0x40, flag byte at +0x4A
};
VALIDATE_SIZE(CEventDamage, 0x50);

class CTask {
public:
    static void* operator new(std::size_t size);
    static void* operator new(std::size_t, void* p) { return p; }
};
class CTaskSimpleJetPack : public CTask {
public:
    CTaskSimpleJetPack(const CVector* pos, float a, int32 b,
                       CEntity* entity);
};
class CEventScriptCommand : public CEvent {
public:
    CEventScriptCommand(int32 type, CTask* task, bool a);
    ~CEventScriptCommand();

private:
    uint8 m_pad[0x30];
};
VALIDATE_SIZE(CEventScriptCommand, 0x38);

class CEventGroup {
public:
    void Add(CEvent& event, bool a);
};
class CPedIntelligence {
public:
    CTaskSimpleJetPack* GetTaskJetPack() const;
};
class CPedScanner {
public:
    CPed* GetClosestPedInRange() const;
};

class CPickups {
public:
    static void GivePlayerGoodiesWithPickUpMI(uint16 model, int32 a);
};
extern uint16 MI_PICKUP_ADRENALINE;

// Pool header layout TERAMATI from the iteration code in
// Mayhem/BlowUpCars/VehicleCheat: objects, per-slot flag bytes
// (sign bit = free), slot count.
struct CPoolBase {
    void* m_objects;   // 0x00
    int8* m_flags;     // 0x08
    int32 m_size;      // 0x10
};
VALIDATE_SIZE(CPoolBase, 0x18);
VALIDATE_OFFSET(CPoolBase, m_flags, 0x8);
VALIDATE_OFFSET(CPoolBase, m_size, 0x10);

// CPools is already declared (ColModel.h, col-model pool only);
// these two members are reached by asm label until dedupe.
extern CPoolBase* g_pPedPool asm("_ZN6CPools11ms_pPedPoolE");
extern CPoolBase* g_pVehiclePool asm("_ZN6CPools15ms_pVehiclePoolE");

class CModelInfo {
public:
    static void* ms_modelInfoPtrs[];  // 0xB666E0
};

class CPopulation {
public:
    static uint8 m_bOnlyCreateRandomGangMembers;  // 0xC90AB3
};
class CPostEffects {
public:
    static uint8 m_bHeatHazeFX;  // 0xCEA6BD
};
class CCutsceneMgr {
public:
    static uint8 ms_running;  // 0xBA8925
};

class CText {
public:
    uint16* Get(const char* key);
};
extern CText TheText;

class CHud {
public:
    static void SetHelpMessage(const char* key, uint16* text, bool a,
                               bool b, bool c, uint32 d);
};

class CTheScripts {
public:
    static void ClearSpaceForMissionEntity(const CVector& pos,
                                           CEntity* entity);
    static uint8 IsPlayerOnAMission();
};

class CWidget;
class CWidgetList {
public:
    int32 GetSelectedEntry(char* buffer);
};
class CWidgetListText {
public:
    static float m_fLastScroll;  // 0x8EA1DC
};

// WidgetPosition: 16 bytes copied from .rodata (320,220,80,90) at
// the one call site; field names INFERENSI.
struct WidgetPosition {
    float x, y, w, h;
};
VALIDATE_SIZE(WidgetPosition, 0x10);

class CTouchInterface {
public:
    enum WidgetIDs : int32;
    static CWidget* m_pWidgets[];  // 0x8D2010, 190 entries
    static void DeleteWidget(WidgetIDs id);
    static void ClearTapHistory(WidgetIDs id);
    static bool IsDoubleTapped(WidgetIDs id, bool a, int32 b);
    static bool IsReleased(WidgetIDs id, CVector2D* pos, int32 a);
    static void CreateListTextWidget(const char** list, int32 count,
                                     WidgetIDs id, bool a, bool b,
                                     bool c);
    static void CreateListTextWidget(const char** list, int32 count,
                                     WidgetIDs id,
                                     WidgetPosition& pos, bool a,
                                     bool b, bool c);
};

class CHID {
public:
    static int32 GetInputType();
    static bool IsReleased(HIDMapping mapping);
};

OSKeyboardKey RsKeyToOSWKey(RsKeyCodes key);
bool LIB_KeyboardPressed(OSKeyboardKey key);
void ToggleDebugFPS();

// Free functions in the same original TU (not CCheat ledger rows).
void HandleSlotMelee();
void HandleSlotHandguns();
void HandleSlotSubmachineGuns();
void HandleSlotShotguns();
void HandleSlotAssaultRifles();
void HandleSlotLongRifles();
void HandleSlotThrow();
void HandleSlotArtillery();
void HandleSlotEquipment();
void HandleSlotOther();

// Mission-jump globals (sizes TERAMATI from symtab).
extern int32 numMissions[6];        // 0x976990
extern char missionLabel[24576];    // 0x9769A8
extern char missionList[16384];     // 0x97C9A8
extern int32 currentMissionPage;    // 0x976988
extern int32 SkipToMissionPage;     // 0xA00264
extern int32 SkipToMissionNumber;   // 0x85F8A0 (.data)
extern int32 currentSkipToMissionNumber;  // 0x97698C
extern int32 missionReplaySetting;        // 0xD2D614
extern uint8 DoMissionCleanup;            // 0x976973

namespace {

// Raw field access at TERAMATI offsets in not-yet-reversed classes.
template <typename T>
T& At(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
template <typename T>
const T& At(const void* base, std::size_t offset) {
    return *reinterpret_cast<const T*>(static_cast<const char*>(base) +
                                       offset);
}

// Placeable position: matrix translation when allocated, else the
// simple transform (m_pMat +0x18, transform +0x08, TERAMATI).
CVector& PosOf(CEntity* entity) {
    if (entity->m_pMat)
        return *reinterpret_cast<CVector*>(&entity->m_pMat->tx);
    return entity->m_transform.m_translate;
}

bool Toggle(uint8& flag) {  // returns the previous value
    const uint8 was = flag;
    flag = was == 0 ? 1 : 0;
    return was != 0;
}

// Ped/vehicle pool walk, backwards, skipping free slots (flag sign
// bit), exactly as the original loops. Strides TERAMATI: ped
// 0x9C8, vehicle 0xC68.
template <typename Fn>
void ForEachPed(Fn fn) {
    CPoolBase* pool = g_pPedPool;
    for (int32 i = pool->m_size - 1; i >= 0; --i) {
        if (pool->m_flags[i] < 0)
            continue;
        auto* ped = reinterpret_cast<CPed*>(
            static_cast<char*>(pool->m_objects) + i * 0x9C8);
        if (ped)
            fn(ped);
    }
}
template <typename Fn>
void ForEachVehicle(Fn fn) {
    CPoolBase* pool = g_pVehiclePool;
    for (int32 i = pool->m_size - 1; i >= 0; --i) {
        if (pool->m_flags[i] < 0)
            continue;
        auto* vehicle = reinterpret_cast<CVehicle*>(
            static_cast<char*>(pool->m_objects) + i * 0xC68);
        if (vehicle)
            fn(vehicle);
    }
}

// Player clothes descriptor: *(void**)(player + 0x540) + 8
// (TERAMATI; field names BELUM TERBUKTI).
CPedClothesDesc* ClothesDesc() {
    void* data = At<void*>(FindPlayerPed(-1), 0x540);
    return At<CPedClothesDesc*>(data, 0x8);
}

// Rebuild unless the player model field at +0x54C is 0x32
// (TERAMATI in Fat/Muscle/Skinny/BeachParty/Funhouse/...).
void RebuildPlayerIfNeeded() {
    if (At<int32>(FindPlayerPed(-1), 0x54C) != 0x32)
        CClothes::RebuildPlayer(FindPlayerPed(-1), false);
}

// Close a list widget the way every Handle*/Clear* does: save
// scroll, delete, end pause, clear weapon target on HID type 1.
void CloseListWidget(int32 id, float& savedScroll) {
    savedScroll = CWidgetListText::m_fLastScroll;
    CTouchInterface::DeleteWidget(
        static_cast<CTouchInterface::WidgetIDs>(id));
    CTimer::EndUserPause();
    if (CHID::GetInputType() == 1)
        FindPlayerPed(-1)->ClearWeaponTarget();
}

bool WidgetReleased(int32 id) {
    return CTouchInterface::IsReleased(
               static_cast<CTouchInterface::WidgetIDs>(id), nullptr,
               1) ||
           CHID::IsReleased(static_cast<HIDMapping>(0x38));
}

}  // namespace

uint8 CCheat::m_bHasPlayerCheated = 0;
int32 CCheat::m_nLastScriptBypasstime = 0;
bool CCheat::m_bShowMappings = false;
uint8 CCheat::m_aCheatsActive[NUM_CHEATS] = {};
char CCheat::m_CheatString[30] = {};

// Tables extracted from .data + relocations (TERAMATI), quirks
// included: CheatLabel[101..110] start with a space; the strings
// are the classic PC-order cheat codes while the function table is
// eCheat-ordered, so e.g. INEEDSOMEHELP (index 3) runs
// WeaponCheat4; m_aCheatHashKeys[i] is GetKey(reversed string)
// but shifted by one from index 38 on (hash[38] belongs to
// strings[39]), so typed codes from there trigger the previous
// index's function; strings[93..110] are nullptr, hash 0.
const char* CCheat::CheatLabel[NUM_CHEATS] = {
    "WEAPON1", "WEAPON2", "WEAPON3", "WEAPON4",
    "TIMETRAVEL", "SCRIPTBYPASS", "SHOWMAPPINGS", "INVINCIBILITY",
    "SHOWTAPTOTARGET", "SHOWTARGETING", "MONEYARMOURHEALTH", "WANTEDLEVELUP",
    "WANTEDLEVELDOWN", "SUNNYWEATHER", "EXTRASUNNYWEATHER", "CLOUDYWEATHER",
    "RAINYWEATHER", "FOGGYWEATHER", "FASTWEATHER", "FASTTIME",
    "SLOWTIME", "MAYHEM", "EVERYBODYATTACKSPLAYER", "WEAPONSFORALL",
    "TANK", "STOCKCAR", "STOCKCAR2", "STOCKCAR3",
    "STOCKCAR4", "HEARSE", "LOVEFIST", "TRASHMASTER",
    "GOLFCART", "BLOWUPCARS", "ONLYRENDERWHEELS", "STRONGGRIP",
    "SUICIDE", "TRAFFICLIGHTS", "MADDRIVERS", "PINKCARS",
    "BLACKCARS", "BACKTOTHEFUTURE", "FLYINGFISH", "FAT",
    "MUSCLE", "THEGAMBLER", "SKINNY", "ELVISLIVES",
    "VILLAGEPEOPLE", "BEACHPARTY", "GANGS", "GANGLAND",
    "NINJA", "LOVECONQUERSALL", "ALLCARSARESHIT", "ALLCARSAREGREAT",
    "FLYINGCARS", "CJPHONEHOME", "FLYBOY", "VORTEX",
    "VEHICLEOFDEATH", "NITRO", "SUPERPOWERCAR", "MIDNIGHT",
    "DUSK", "STORM", "SANDSTORM", "PREDATOR",
    "HIGHJUMP", "BULLETPROOF", "SCUBA", "PARACHUTE",
    "JETPACK", "NOTWANTED", "WANTED", "SUPERPUNCH",
    "NOFOOD", "RIOT", "FUNHOUSE", "ADRENALINE",
    "AMMO", "DRIVEBY", "WASTELAND", "COUNTRYSIDEINVASION",
    "RECRUITME", "RECRUITME_AK47", "RECRUITME_ROCKET", "RESPECT",
    "SEXAPPEAL", "STAMINA", "WEAPONSKILLS", "VEHICLESKILLS",
    "APACHE", "QUAD", "TANKER", "DOZER",
    "STUNTPLANE", "MONSTERTRUCK", "PIMP", "TAXINITRO",
    "SLOT_MELEE", " SLOT_HANDGUN", " SLOT_SMG", " SLOT_SHOTGUN",
    " SLOT_ASSAULT_RIFLES", " SLOT_LONG_RIFLES", " SLOT_THROWN", " SLOT_HEAVY_ARTILLERY",
    " SLOT_EQUIPMENT", " SLOT_OTHER", " XBOX_HELPER",
};

const char* CCheat::m_aCheatStrings[NUM_CHEATS] = {
    "THUGSARMOURY", "PROFESSIONALSKIT", "NUTTERSTOYS", "INEEDSOMEHELP",
    "TURNUPTHEHEAT", "TURNDOWNTHEHEAT", "PLEASANTLYWARM", "TOODAMNHOT",
    "DULLDULLDAY", "STAYINANDWATCHTV", "CANTSEEWHEREIMGOING", "TIMEJUSTFLIESBY",
    "SPEEDITUP", "SLOWITDOWN", "ROUGHNEIGHBOURHOOD", "STOPPICKINGONME",
    "SURROUNDEDBYNUTTERS", "TIMETOKICKASS", "OLDSPEEDDEMON", "",
    "NOTFORPUBLICROADS", "JUSTTRYANDSTOPME", "WHERESTHEFUNERAL", "CELEBRITYSTATUS",
    "TRUEGRIME", "18HOLES", "ALLCARSGOBOOM", "WHEELSONLYPLEASE",
    "STICKLIKEGLUE", "GOODBYECRUELWORLD", "DONTTRYANDSTOPME", "ALLDRIVERSARECRIMINALS",
    "PINKISTHENEWCOOL", "SOLONGASITSBLACK", "", "FLYINGFISH",
    "WHOATEALLTHEPIES", "BUFFMEUP", "THEGAMBLER", "LEANANDMEAN",
    "BLUESUEDESHOES", "ATTACKOFTHEVILLAGEPEOPLE", "LIFESABEACH", "ONLYHOMIESALLOWED",
    "BETTERSTAYINDOORS", "NINJATOWN", "LOVECONQUERSALL", "EVERYONEISPOOR",
    "EVERYONEISRICH", "CHITTYCHITTYBANGBANG", "CJPHONEHOME", "JUMPJET",
    "IWANTTOHOVER", "TOUCHMYCARYOUDIE", "SPEEDFREAK", "BUBBLECARS",
    "NIGHTPROWLER", "DONTBRINGONTHENIGHT", "SCOTTISHSUMMER", "SANDINMYEARS",
    "", "KANGAROO", "NOONECANHURTME", "MANFROMATLANTIS",
    "LETSGOBASEJUMPING", "ROCKETMAN", "IDOASIPLEASE", "BRINGITON",
    "STINGLIKEABEE", "IAMNEVERHUNGRY", "STATEOFEMERGENCY", "CRAZYTOWN",
    "TAKEACHILLPILL", "FULLCLIP", "IWANNADRIVEBY", "GHOSTTOWN",
    "HICKSVILLE", "WANNABEINMYGANG", "NOONECANSTOPUS", "ROCKETMAYHEM",
    "WORSHIPME", "HELLOLADIES", "ICANGOALLNIGHT", "PROFESSIONALKILLER",
    "NATURALTALENT", "OHDUDE", "FOURWHEELFUN", "HITTHEROADJACK",
    "ITSALLBULL", "FLYINGTOSTUNT", "MONSTERMASH", "",
    "", nullptr, nullptr, nullptr,
    nullptr, nullptr, nullptr, nullptr,
    nullptr, nullptr, nullptr, nullptr,
    nullptr, nullptr, nullptr, nullptr,
    nullptr, nullptr, nullptr,
};

CCheat::CheatFunction CCheat::m_aCheatFunctions[NUM_CHEATS] = {
    &CCheat::WeaponCheat1, &CCheat::WeaponCheat2, &CCheat::WeaponCheat3,
    &CCheat::WeaponCheat4, &CCheat::TimeTravelCheat, &CCheat::ScriptBypassCheat,
    &CCheat::ShowMappingsCheat, &CCheat::TogglePlayerInvincibility, &CCheat::ToggleShowTapToTarget,
    &CCheat::ToggleShowTargeting, &CCheat::MoneyArmourHealthCheat, &CCheat::WantedLevelUpCheat,
    &CCheat::WantedLevelDownCheat, &CCheat::SunnyWeatherCheat, &CCheat::ExtraSunnyWeatherCheat,
    &CCheat::CloudyWeatherCheat, &CCheat::RainyWeatherCheat, &CCheat::FoggyWeatherCheat,
    nullptr, &CCheat::FastTimeCheat, &CCheat::SlowTimeCheat,
    &CCheat::MayhemCheat, &CCheat::EverybodyAttacksPlayerCheat, nullptr,
    &CCheat::TankCheat, &CCheat::StockCarCheat, &CCheat::StockCar2Cheat,
    &CCheat::StockCar3Cheat, &CCheat::StockCar4Cheat, &CCheat::HearseCheat,
    &CCheat::LovefistCheat, &CCheat::TrashmasterCheat, &CCheat::GolfcartCheat,
    &CCheat::BlowUpCarsCheat, nullptr, nullptr,
    &CCheat::SuicideCheat, nullptr, nullptr,
    &CCheat::PinkCarsCheat, &CCheat::BlackCarsCheat, nullptr,
    nullptr, &CCheat::FatCheat, &CCheat::MuscleCheat,
    &CCheat::TheGamblerCheat, &CCheat::SkinnyCheat, &CCheat::ElvisLivesCheat,
    &CCheat::VillagePeopleCheat, &CCheat::BeachPartyCheat, &CCheat::GangsCheat,
    &CCheat::GangLandCheat, &CCheat::NinjaCheat, &CCheat::LoveConquersAllCheat,
    &CCheat::AllCarsAreShitCheat, &CCheat::AllCarsAreGreatCheat, nullptr,
    nullptr, &CCheat::FlyboyCheat, &CCheat::VortexCheat,
    nullptr, nullptr, nullptr,
    &CCheat::MidnightCheat, &CCheat::DuskCheat, &CCheat::StormCheat,
    &CCheat::SandstormCheat, &CCheat::PredatorCheat, nullptr,
    nullptr, nullptr, &CCheat::ParachuteCheat,
    &CCheat::JetpackCheat, &CCheat::NotWantedCheat, &CCheat::WantedCheat,
    nullptr, nullptr, &CCheat::RiotCheat,
    &CCheat::FunhouseCheat, &CCheat::AdrenalineCheat, nullptr,
    &CCheat::DrivebyCheat, nullptr, &CCheat::CountrysideInvasionCheat,
    nullptr, nullptr, nullptr,
    nullptr, nullptr, &CCheat::StaminaCheat,
    &CCheat::WeaponSkillsCheat, &CCheat::VehicleSkillsCheat, &CCheat::ApacheCheat,
    &CCheat::QuadCheat, &CCheat::TankerCheat, &CCheat::DozerCheat,
    &CCheat::StuntPlaneCheat, &CCheat::MonsterTruckCheat, nullptr,
    nullptr, &CCheat::WeaponSlotCheat, &CCheat::WeaponSlotCheat,
    &CCheat::WeaponSlotCheat, &CCheat::WeaponSlotCheat, &CCheat::WeaponSlotCheat,
    &CCheat::WeaponSlotCheat, &CCheat::WeaponSlotCheat, &CCheat::WeaponSlotCheat,
    &CCheat::WeaponSlotCheat, &CCheat::WeaponSlotCheat, &CCheat::xboxHelperCheat,
};

uint32 CCheat::m_aCheatHashKeys[NUM_CHEATS] = {
    0xDE4B237Du, 0xB22A28D1u, 0x5A783FAEu, 0xEECCEA2Bu, 0x42AF1E28u, 0x555FC201u,
    0x2A845345u, 0xE1EF01EAu, 0x771B83FCu, 0x5BF12848u, 0x44453A17u, 0xFCFF1D08u,
    0xB69E8532u, 0x8B828076u, 0xDD6ED9E9u, 0xA290FD8Cu, 0x3484B5A7u, 0x43DB914Eu,
    0xDBC0DD65u, 0x00000000u, 0xD08A30FEu, 0x37BF1B4Eu, 0xB5D40866u, 0xE63B0D99u,
    0x675B8945u, 0x4987D5EEu, 0x2E8F84E8u, 0x1A9AA3D6u, 0xE842F3BCu, 0x0D5C6A4Eu,
    0x74D4FCB1u, 0xB01D13B8u, 0x66516EBCu, 0x4B137E45u, 0x00000000u, 0x78520E33u,
    0x3A577325u, 0xD4966D59u, 0x5FD1B49Du, 0xA7613F99u, 0x1792D871u, 0xCBC579DFu,
    0x4FEDCCFFu, 0x44B34866u, 0x2EF877DBu, 0x2781E797u, 0x2BC1A045u, 0xB2AFE368u,
    0xFA8DD45Bu, 0x8DED75BDu, 0x1A5526BCu, 0xA48A770Bu, 0xB07D3B32u, 0x80C1E54Bu,
    0x5DAD0087u, 0x7F80B950u, 0x6C0FA650u, 0xF46F2FA4u, 0x70164385u, 0x00000000u,
    0x885D0B50u, 0x151BDCB3u, 0xADFA640Au, 0xE57F96CEu, 0x040CF761u, 0xE1B33EB9u,
    0xFEDA77F7u, 0x8CA870DDu, 0x9A629401u, 0xF53EF5A5u, 0xF2AA0C1Du, 0xF36345A8u,
    0x8990D5E1u, 0xB7013B1Bu, 0xCAEC94EEu, 0x31F0C3CCu, 0xB3B3E72Au, 0xC25CDBFFu,
    0xD5CF4EFFu, 0x680416B1u, 0xCF5FDA18u, 0xF01286E9u, 0xA841CC0Au, 0x31EA09CFu,
    0xE958788Au, 0x02C83A7Cu, 0xE49C3ED4u, 0x171BA8CCu, 0x86988DAEu, 0x2BDD2FA1u,
    0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
    0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
    0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
    0x00000000u, 0x00000000u, 0x00000000u,
};

// 0x3C1248. Request models, give weapons to player -1 and (if it
// exists) player 1, mark models deletable. The three weapon
// cheats share this exact shape; only the tables differ.
namespace {
void WeaponCheat(const int32* models, int32 numModels,
                 const int32 (*weapons)[2], int32 numWeapons,
                 const int32* deletable = nullptr,
                 int32 numDeletable = 0) {
    for (int32 i = 0; i < numModels; ++i)
        CStreaming::RequestModel(models[i], 2);
    CStreaming::LoadAllRequestedModels(false);
    for (int32 player = -1; player <= 1; player += 2) {
        if (player == 1 && !FindPlayerPed(1))
            break;
        for (int32 i = 0; i < numWeapons; ++i)
            FindPlayerPed(player)->GiveWeapon(
                static_cast<eWeaponType>(weapons[i][0]),
                static_cast<uint32>(weapons[i][1]), true);
    }
    if (!deletable) {
        deletable = models;
        numDeletable = numModels;
    }
    for (int32 i = 0; i < numDeletable; ++i)
        CStreaming::SetModelIsDeletable(deletable[i]);
}
}  // namespace

void CCheat::WeaponCheat1() {  // 0x3C1248
    static const int32 models[] = {0x14B, 0x150, 0x158, 0x15A, 0x15D,
                                   0x160, 0x163, 0x165, 0x167, 0x16D};
    static const int32 weapons[][2] = {{1, 1},   {5, 1},   {0x12, 10},
                                       {0x16, 100}, {0x19, 50},
                                       {0x1C, 150}, {0x1E, 120},
                                       {0x21, 25},  {0x23, 200},
                                       {0x29, 200}};
    // Deletable list differs: shuffled, 0x15A missing (TERAMATI).
    static const int32 deletable[] = {0x14B, 0x160, 0x150, 0x158,
                                      0x15D, 0x163, 0x165, 0x167,
                                      0x16D};
    WeaponCheat(models, 10, weapons, 10, deletable, 9);
}

void CCheat::WeaponCheat2() {  // 0x3C1508
    static const int32 models[] = {0x14F, 0x156, 0x15C, 0x15E, 0x174,
                                   0x164, 0x166, 0x169, 0x16E};
    static const int32 weapons[][2] = {{4, 0},    {0x10, 10},
                                       {0x18, 40}, {0x1A, 40},
                                       {0x20, 150}, {0x1F, 150},
                                       {0x22, 21}, {0x25, 500},
                                       {0x2A, 200}};
    WeaponCheat(models, 9, weapons, 9);
}

void CCheat::WeaponCheat3() {  // 0x3C178C
    static const int32 models[] = {0x155, 0x15B, 0x15F, 0x161,
                                   0x164, 0x168, 0x16B, 0x16C};
    static const int32 weapons[][2] = {{9, 0},    {0x27, 5},
                                       {0x17, 40}, {0x1B, 30},
                                       {0x1D, 100}, {0x1F, 150},
                                       {0x24, 200}};
    WeaponCheat(models, 8, weapons, 7);
}

// 0x3C199C. Alternates night-vision (model 0x170, weapon 0x2C)
// and thermal (0x171, weapon 0x2D) goggles via a function-static
// bool at 0x976984; note models are never marked deletable here.
void CCheat::WeaponCheat4() {
    static uint8 bNVGoggles = 0;
    CStreaming::RequestModel(bNVGoggles ? 0x170 : 0x171, 2);
    CStreaming::RequestModel(0x16A, 2);
    CStreaming::RequestModel(0x142, 2);
    CStreaming::LoadAllRequestedModels(false);
    FindPlayerPed(-1)->GiveWeapon(
        static_cast<eWeaponType>(bNVGoggles ? 0x2C : 0x2D), 1, true);
    FindPlayerPed(-1)->GiveWeapon(static_cast<eWeaponType>(0x26), 500,
                                  true);
    FindPlayerPed(-1)->GiveWeapon(static_cast<eWeaponType>(0x0B), 0,
                                  true);
    bNVGoggles ^= 1;
}

// 0x3C1A50
void CCheat::TimeTravelCheat() {
    CClock::SetGameClock(
        static_cast<uint8>(CClock::ms_nGameClockHours + 4),
        CClock::ms_nGameClockMinutes, CClock::ms_nGameClockDays);
}

// 0x3C1A7C
void CCheat::ScriptBypassCheat() {
    m_nLastScriptBypasstime =
        static_cast<int32>(CTimer::m_snTimeInMilliseconds);
}

// 0x3C1A98
void CCheat::ShowMappingsCheat() { m_bShowMappings = !m_bShowMappings; }

// 0x3C1AB0 / 0x3C1AEC / 0x3C1B28. FindPlayerPed(-1) is called
// twice and its result discarded both times (TERAMATI).
void CCheat::TogglePlayerInvincibility() {
    FindPlayerPed(-1);
    const uint8 was = CPlayerPed::bDebugPlayerInvincible;
    FindPlayerPed(-1);
    CPlayerPed::bDebugPlayerInvincible = was ^ 1;
}
void CCheat::ToggleShowTapToTarget() {
    FindPlayerPed(-1);
    const uint8 was = CPlayerPed::bDebugTapToTarget;
    FindPlayerPed(-1);
    CPlayerPed::bDebugTapToTarget = was ^ 1;
}
void CCheat::ToggleShowTargeting() {
    FindPlayerPed(-1);
    const uint8 was = CPlayerPed::bDebugTargetting;
    FindPlayerPed(-1);
    CPlayerPed::bDebugTargetting = was ^ 1;
}

// 0x3C1B64. Money is Players[PlayerInFocus] + 0xF0, but armour
// reads Players[0] + 0x18C unindexed (quirk, TERAMATI); field
// names INFERENSI (money / max armour). Ped armour at +0x6B4.
void CCheat::MoneyArmourHealthCheat() {
    CPlayerInfo& info = CWorld::Players[CWorld::PlayerInFocus];
    At<int32>(&info, 0xF0) += 250000;
    const float armour =
        static_cast<float>(At<uint8>(&CWorld::Players[0], 0x18C));
    At<float>(FindPlayerPed(-1), 0x6B4) = armour;
    HealthCheat();
}

// 0x3C1BC0. Wanted level at *(*(ped+0x540)) + 0x2C; +2, capped
// to 6 when already above 3 (TERAMATI).
void CCheat::WantedLevelUpCheat() {
    CPlayerPed* player = FindPlayerPed(-1);
    void* data = At<void*>(FindPlayerPed(-1), 0x540);
    const int32 level = At<int32>(At<void*>(data, 0), 0x2C);
    player->CheatWantedLevel(level > 3 ? 6 : level + 2);
}

// 0x3C1C24
void CCheat::WantedLevelDownCheat() {
    FindPlayerPed(-1)->CheatWantedLevel(0);
}

void CCheat::SunnyWeatherCheat() {  // 0x3C1C40
    CWeather::ForceWeatherNow(1);
}
void CCheat::ExtraSunnyWeatherCheat() {  // 0x3C1C48
    CWeather::ForceWeatherNow(0);
}
void CCheat::CloudyWeatherCheat() {  // 0x3C1C50
    CWeather::ForceWeatherNow(4);
}
void CCheat::RainyWeatherCheat() {  // 0x3C1C58
    CWeather::ForceWeatherNow(16);
}
void CCheat::FoggyWeatherCheat() {  // 0x3C1C60
    CWeather::ForceWeatherNow(9);
}

// 0x3C1C68 / 0x3C1C8C
void CCheat::FastTimeCheat() {
    if (CTimer::ms_fTimeScale < 4.0f)
        CTimer::ms_fTimeScale += CTimer::ms_fTimeScale;
}
void CCheat::SlowTimeCheat() {
    if (CTimer::ms_fTimeScale > 0.25f)
        CTimer::ms_fTimeScale *= 0.5f;
}

namespace {
// Hate event: construct, swap vtable to the Hate subclass, set
// the int16 at +0xE to 1000, add to the ped's intelligence event
// group (*(ped+0x538) + 0xC8), destroy (TERAMATI, Mayhem +
// EverybodyAttacksPlayer).
void AddHateEvent(CPed* ped, CPed* target) {
    CEventAcquaintancePed event(target);
    event.m_vptr = &g_vtableCEventAcquaintancePedHate[2];
    At<int16>(&event, 0xE) = 1000;
    void* intelligence = At<void*>(ped, 0x538);
    reinterpret_cast<CEventGroup*>(static_cast<char*>(intelligence) +
                                   0xC8)
        ->Add(event, false);
}
}  // namespace

// 0x3C1CB4. Toggling off does nothing else; toggling on makes
// ped types 4..22 hate each other and sends every non-player ped
// at its closest ped.
void CCheat::MayhemCheat() {
    if (Toggle(m_aCheatsActive[MAYHEM_CHEAT]))
        return;
    for (int32 i = 4; i <= 0x16; ++i)
        CPedType::SetPedTypeAsAcquaintance(4, i, 0xFFFFF);
    ForEachPed([](CPed* ped) {
        if (ped->IsPlayer())
            return;
        auto* acquaintance = reinterpret_cast<CAcquaintance*>(
            reinterpret_cast<char*>(ped) + 0x104);
        for (int32 i = 4; i <= 0x16; ++i)
            acquaintance->SetAsAcquaintance(
                4, CPedType::GetPedFlag(i));
        void* intelligence = At<void*>(ped, 0x538);
        auto* scanner = reinterpret_cast<CPedScanner*>(
            static_cast<char*>(intelligence) + 0x218);
        if (CPed* target = scanner->GetClosestPedInRange())
            AddHateEvent(ped, target);
    });
}

// 0x3C20C0
void CCheat::EverybodyAttacksPlayerCheat() {
    if (Toggle(m_aCheatsActive[EVERYBODYATTACKSPLAYER_CHEAT]))
        return;
    ForEachPed([](CPed* ped) {
        if (ped->IsPlayer())
            return;
        auto* acquaintance = reinterpret_cast<CAcquaintance*>(
            reinterpret_cast<char*>(ped) + 0x104);
        acquaintance->SetAsAcquaintance(4, CPedType::GetPedFlag(0));
        AddHateEvent(ped, FindPlayerPed(-1));
    });
}

void CCheat::TankCheat() { VehicleCheat(0x1B0); }        // 0x3C21D8
void CCheat::StockCarCheat() { VehicleCheat(0x1F8); }    // 0x3C21E0
void CCheat::StockCar2Cheat() { VehicleCheat(0x1F9); }   // 0x3C21E8
void CCheat::StockCar3Cheat() { VehicleCheat(0x1F6); }   // 0x3C21F0
void CCheat::StockCar4Cheat() { VehicleCheat(0x1F7); }   // 0x3C21F8
void CCheat::HearseCheat() { VehicleCheat(0x1BA); }      // 0x3C2200
void CCheat::LovefistCheat() { VehicleCheat(0x199); }    // 0x3C2208
void CCheat::TrashmasterCheat() { VehicleCheat(0x198); } // 0x3C2210
void CCheat::GolfcartCheat() { VehicleCheat(0x1C9); }    // 0x3C2218

// 0x3C2220. Virtual call through vtable slot +0x150 with
// (nullptr, false) — BlowUpCar in the original (INFERENSI name).
void CCheat::BlowUpCarsCheat() {
    ForEachVehicle([](CVehicle* vehicle) {
        void** vtable = At<void**>(vehicle, 0);
        auto fn = reinterpret_cast<void (*)(CVehicle*, CEntity*,
                                            bool)>(vtable[0x150 / 8]);
        fn(vehicle, nullptr, false);
    });
}

// 0x3C22A4
void CCheat::SuicideCheat() {
    CPedDamageResponseCalculator calculator(
        nullptr, 1000.0f, static_cast<eWeaponType>(0),
        static_cast<ePedPieceTypes>(3), false);
    CEventDamage event(nullptr, CTimer::m_snTimeInMilliseconds,
                       static_cast<eWeaponType>(0),
                       static_cast<ePedPieceTypes>(3), 0, false,
                       false);
    if (event.AffectsPed(FindPlayerPed(-1))) {
        calculator.ComputeDamageResponse(
            FindPlayerPed(-1),
            *reinterpret_cast<CPedDamageResponse*>(
                reinterpret_cast<char*>(&event) + 0x40),
            true);
    } else {
        At<uint8>(&event, 0x4A) = 1;
    }
    void* intelligence = At<void*>(FindPlayerPed(-1), 0x538);
    reinterpret_cast<CEventGroup*>(static_cast<char*>(intelligence) +
                                   0xC8)
        ->Add(event, false);
}

// 0x3C2380 / 0x3C23A8. Turning one on clears the other.
void CCheat::PinkCarsCheat() {
    if (!Toggle(m_aCheatsActive[PINKCARS_CHEAT]))
        m_aCheatsActive[BLACKCARS_CHEAT] = 0;
}
void CCheat::BlackCarsCheat() {
    if (!Toggle(m_aCheatsActive[BLACKCARS_CHEAT]))
        m_aCheatsActive[PINKCARS_CHEAT] = 0;
}

void CCheat::FatCheat() {  // 0x3C23D0
    CStats::SetStatValue(0x15, 1000.0f);
    RebuildPlayerIfNeeded();
}
void CCheat::MuscleCheat() {  // 0x3C2418
    CStats::SetStatValue(0x17, 1000.0f);
    RebuildPlayerIfNeeded();
}
void CCheat::TheGamblerCheat() {  // 0x3C2460
    CStats::SetStatValue(0x51, 1000.0f);
}
void CCheat::SkinnyCheat() {  // 0x3C2470
    CStats::SetStatValue(0x15, 0.0f);
    CStats::SetStatValue(0x17, 0.0f);
    RebuildPlayerIfNeeded();
}

namespace {
// Ped-model slot tables from .rodata (TERAMATI), -2 = empty slot.
void StreamPeds(const int32 (&slots)[8]) {
    int32 copy[8];
    std::memcpy(copy, slots, sizeof(copy));
    CStreaming::StreamPedsIntoRandomSlots(copy);
}
}  // namespace

void CCheat::ElvisLivesCheat() {  // 0x3C24C0
    if (!Toggle(m_aCheatsActive[ELVISLIVES_CHEAT]))
        StreamPeds({82, 83, 84, -2, -2, -2, -2, -2});
}

// 0x3C2510. Also drives EverybodyAttacksPlayerCheat and the
// WEAPONSFORALL flag (TERAMATI sequence).
void CCheat::VillagePeopleCheat() {
    if (Toggle(m_aCheatsActive[VILLAGEPEOPLE_CHEAT])) {
        m_aCheatsActive[WEAPONSFORALL_CHEAT] = 0;
        EverybodyAttacksPlayerCheat();
    } else {
        StreamPeds({27, 161, 287, 284, 248, -2, -2, -2});
        EverybodyAttacksPlayerCheat();
        m_aCheatsActive[WEAPONSFORALL_CHEAT] = 1;
    }
}

// 0x3C2584
void CCheat::BeachPartyCheat() {
    if (Toggle(m_aCheatsActive[BEACHPARTY_CHEAT]))
        return;
    StreamPeds({18, 45, 138, 139, 140, -2, -2, -2});
    ClothesDesc()->SetTextureAndModel("torso", nullptr, 0);
    ClothesDesc()->SetTextureAndModel("shortskhaki", "shorts", 2);
    ClothesDesc()->SetTextureAndModel("flipflop", "flipflop", 3);
    ClothesDesc()->SetTextureAndModel("glasses04dark", "glasses04",
                                      15);
    RebuildPlayerIfNeeded();
    CWeather::ForceWeatherNow(0);
    ClearVehiclePopulationCheats(BEACHPARTY_CHEAT);
    CStreaming::ReclassifyLoadedCars();
}

void CCheat::GangsCheat() {  // 0x3C26A4
    if (!Toggle(m_aCheatsActive[GANGS_CHEAT]))
        StreamPeds({102, 103, 104, 105, 106, 108, 109, 110});
}

// 0x3C26F4
void CCheat::GangLandCheat() {
    const bool was = Toggle(m_aCheatsActive[GANGLAND_CHEAT]);
    CPopulation::m_bOnlyCreateRandomGangMembers = was ? 0 : 1;
}

// 0x3C271C
void CCheat::NinjaCheat() {
    if (Toggle(m_aCheatsActive[NINJA_CHEAT])) {
        if (m_aCheatsActive[BLACKCARS_CHEAT])
            m_aCheatsActive[BLACKCARS_CHEAT] = 0;
        return;
    }
    StreamPeds({117, 118, 120, -2, -2, -2, -2, -2});
    if (m_aCheatsActive[BEACHPARTY_CHEAT])
        BeachPartyCheat();
    if (m_aCheatsActive[ALLCARSARESHIT_CHEAT])
        m_aCheatsActive[ALLCARSARESHIT_CHEAT] = 0;
    if (m_aCheatsActive[ALLCARSAREGREAT_CHEAT])
        m_aCheatsActive[ALLCARSAREGREAT_CHEAT] = 0;
    if (m_aCheatsActive[FUNHOUSE_CHEAT])
        FunhouseCheat();
    if (m_aCheatsActive[COUNTRYSIDEINVASION_CHEAT])
        CountrysideInvasionCheat();
    CStreaming::ReclassifyLoadedCars();
    if (!m_aCheatsActive[BLACKCARS_CHEAT]) {
        m_aCheatsActive[PINKCARS_CHEAT] = 0;   // 16-bit store of
        m_aCheatsActive[BLACKCARS_CHEAT] = 1;  // 0x100 at +39
    }
    CStreaming::RequestModel(0x153, 2);
    CStreaming::LoadAllRequestedModels(false);
    FindPlayerPed(-1)->GiveWeapon(static_cast<eWeaponType>(8), 0,
                                  true);
    FindPlayerPed(-1)->SetCurrentWeapon(static_cast<eWeaponType>(8));
}

// 0x3C280C
void CCheat::LoveConquersAllCheat() {
    if (Toggle(m_aCheatsActive[LOVECONQUERSALL_CHEAT]))
        return;
    StreamPeds({249, 63, 64, 75, 238, 85, 207, -2});
    ClothesDesc()->SetTextureAndModel("gimpleg", "gimpleg", 0x11);
    RebuildPlayerIfNeeded();
}

// 0x3C28A4 / 0x3C28DC
void CCheat::AllCarsAreShitCheat() {
    if (!Toggle(m_aCheatsActive[ALLCARSARESHIT_CHEAT])) {
        ClearVehiclePopulationCheats(ALLCARSARESHIT_CHEAT);
        CStreaming::ReclassifyLoadedCars();
    }
}
void CCheat::AllCarsAreGreatCheat() {
    if (!Toggle(m_aCheatsActive[ALLCARSAREGREAT_CHEAT])) {
        ClearVehiclePopulationCheats(ALLCARSAREGREAT_CHEAT);
        CStreaming::ReclassifyLoadedCars();
    }
}

void CCheat::FlyboyCheat() { VehicleCheat(0x208); }  // 0x3C2914
void CCheat::VortexCheat() { VehicleCheat(0x21B); }  // 0x3C291C

// 0x3C2924 / 0x3C296C. Only set the clock when turning on.
void CCheat::MidnightCheat() {
    if (!Toggle(m_aCheatsActive[MIDNIGHT_CHEAT])) {
        CClock::ms_nGameClockHours = 0;
        CClock::ms_nGameClockMinutes = 0;
        CClock::ms_nGameClockSeconds = 0;
    }
}
void CCheat::DuskCheat() {
    if (!Toggle(m_aCheatsActive[DUSK_CHEAT])) {
        CClock::ms_nGameClockHours = 0x15;
        CClock::ms_nGameClockMinutes = 0;
        CClock::ms_nGameClockSeconds = 0;
    }
}

// 0x3C29B8
void CCheat::StormCheat() {
    CWeather::ForceWeatherNow(16);
    CWeather::Rain = 1.0f;
    CWeather::Wind = 1.0f;
}

void CCheat::SandstormCheat() {  // 0x3C29EC
    CWeather::ForceWeatherNow(0x13);
}

void CCheat::PredatorCheat() {}  // 0x3C29F4, empty in the original

// 0x3C29F8
void CCheat::ParachuteCheat() {
    CStreaming::RequestModel(0x173, 2);
    CStreaming::LoadAllRequestedModels(false);
    FindPlayerPed(-1)->GiveWeapon(static_cast<eWeaponType>(0x2E), 0,
                                  true);
    FindPlayerPed(-1)->SetCurrentWeapon(
        static_cast<eWeaponType>(0x2E));
}

// 0x3C2A40
void CCheat::JetpackCheat() {
    void* intelligence = At<void*>(FindPlayerPed(-1), 0x538);
    if (reinterpret_cast<CPedIntelligence*>(intelligence)
            ->GetTaskJetPack())
        return;
    auto* task = new (CTask::operator new(0x90))
        CTaskSimpleJetPack(nullptr, 10.0f, 0, nullptr);
    CEventScriptCommand event(3, task, false);
    void* intelligence2 = At<void*>(FindPlayerPed(-1), 0x538);
    reinterpret_cast<CEventGroup*>(static_cast<char*>(intelligence2) +
                                   0xC8)
        ->Add(event, false);
}

// 0x3C2ACC
void CCheat::NotWantedCheat() {
    FindPlayerPed(-1)->CheatWantedLevel(0);
    Toggle(m_aCheatsActive[NOTWANTED_CHEAT]);
}

// 0x3C2B04
void CCheat::WantedCheat() {
    FindPlayerPed(-1)->CheatWantedLevel(6);
}

// 0x3C2B20
void CCheat::RiotCheat() { Toggle(m_aCheatsActive[RIOT_CHEAT]); }

// 0x3C2B3C
void CCheat::FunhouseCheat() {
    if (Toggle(m_aCheatsActive[FUNHOUSE_CHEAT])) {
        CPostEffects::m_bHeatHazeFX = 0;
        return;
    }
    StreamPeds({167, 205, 264, -2, -2, -2, -2, -2});
    ClothesDesc()->SetTextureAndModel("torso", "torso", 0);
    ClothesDesc()->SetTextureAndModel("legsheart", "legs", 2);
    ClothesDesc()->SetTextureAndModel("timberhike", "bask1", 3);
    ClothesDesc()->SetTextureAndModel("groucho", "grouchos", 15);
    ClothesDesc()->SetTextureAndModel("hairpink", "head", 1);
    RebuildPlayerIfNeeded();
    ClearVehiclePopulationCheats(FUNHOUSE_CHEAT);
    CStreaming::ReclassifyLoadedCars();
    CWeather::ForceWeatherNow(0);
    CPostEffects::m_bHeatHazeFX = 1;
}

// 0x3C2CAC. Turning off clears bit 1 of the uint16 at
// *(player+0x540)+0x48 (TERAMATI).
void CCheat::AdrenalineCheat() {
    if (Toggle(m_aCheatsActive[ADRENALINE_CHEAT])) {
        void* data = At<void*>(FindPlayerPed(-1), 0x540);
        At<uint16>(data, 0x48) &= static_cast<uint16>(~2);
    } else {
        CPickups::GivePlayerGoodiesWithPickUpMI(MI_PICKUP_ADRENALINE,
                                                0);
    }
}

// 0x3C2D08. Only grants the weapon when turning ON (previous
// flag zero; TERAMATI disasm ab39a4ce 0x3C2D28 cbnz old -> ret)
// and the int at player+0x7B0 is zero.
void CCheat::DrivebyCheat() {
    if (Toggle(m_aCheatsActive[DRIVEBY_CHEAT]))
        return;
    if (At<int32>(FindPlayerPed(-1), 0x7B0) != 0)
        return;
    FindPlayerPed(-1)->GiveDelayedWeapon(
        static_cast<eWeaponType>(0x1C), 150);
    FindPlayerPed(-1)->SetCurrentWeapon(
        static_cast<eWeaponType>(0x1C));
}

// 0x3C2D6C
void CCheat::CountrysideInvasionCheat() {
    if (Toggle(m_aCheatsActive[COUNTRYSIDEINVASION_CHEAT]))
        return;
    StreamPeds({196, 197, 198, 157, 158, 159, 160, 161});
    ClothesDesc()->SetTextureAndModel("timberfawn", "bask1", 3);
    ClothesDesc()->SetTextureAndModel("captruck", "captruck", 0x10);
    ClothesDesc()->SetTextureAndModel("countrytr", "countrytr",
                                      0x11);
    RebuildPlayerIfNeeded();
    ClearVehiclePopulationCheats(COUNTRYSIDEINVASION_CHEAT);
    CStreaming::ReclassifyLoadedCars();
}

void CCheat::StaminaCheat() {  // 0x3C2E5C
    CStats::SetStatValue(0x16, 1000.0f);
    CStats::SetStatValue(0xE1, 1000.0f);
}

void CCheat::WeaponSkillsCheat() {  // 0x3C2E90
    for (uint16 stat = 0x45; stat <= 0x4F; ++stat)
        CStats::SetStatValue(stat, 1000.0f);
}

void CCheat::VehicleSkillsCheat() {  // 0x3C2F30
    CStats::SetStatValue(0xA0, 1000.0f);
    CStats::SetStatValue(0xDF, 1000.0f);
    CStats::SetStatValue(0xE5, 1000.0f);
    CStats::SetStatValue(0xE6, 1000.0f);
}

void CCheat::ApacheCheat() { VehicleCheat(0x1A9); }  // 0x3C2F7C
void CCheat::QuadCheat() { VehicleCheat(0x1D7); }    // 0x3C2F84

namespace {
// Set heading around Z, preserving position the way the original
// does: save pos, SetRotate (which rewrites the matrix), add the
// saved pos back. Without a matrix: heading float at +0x14. The
// flag byte at +0x5A = (old & 7) | 0x20 is written on BOTH paths
// (TERAMATI disasm ab39a4ce VehicleCheat 0x3C3DF8 and TankerCheat
// 0x3C30A0, after the matrix/no-matrix branches merge).
void SetHeading(CVehicle* vehicle, float heading) {
    if (vehicle->m_pMat) {
        const CVector pos = PosOf(vehicle);
        vehicle->m_pMat->SetRotate(0.0f, 0.0f, heading);
        PosOf(vehicle).x = pos.x + PosOf(vehicle).x;
        PosOf(vehicle).y = pos.y + PosOf(vehicle).y;
        PosOf(vehicle).z = pos.z + PosOf(vehicle).z;
    } else {
        At<float>(vehicle, 0x14) = heading;
    }
    At<uint8>(vehicle, 0x5A) =
        static_cast<uint8>((At<uint8>(vehicle, 0x5A) & 7) | 0x20);
}
}  // namespace

// 0x3C2F8C. Spawns a tanker (0x202) plus trailer (0x248) at the
// same position, heading 3.4906585 rad; trailer attach is the
// virtual call through vtable slot +0x1F0 (INFERENSI name).
// RequestModel flags are 0 here, unlike VehicleCheat (quirk).
void CCheat::TankerCheat() {
    CVehicle* tanker = VehicleCheat(0x202);
    if (!tanker)
        return;
    CStreaming::RequestModel(0x248, 0);
    CStreaming::LoadAllRequestedModels(false);
    if (CStreaming::ms_aInfoForModel[0x248].m_status != 1)
        return;
    auto* trailer = new (CVehicle::operator new(0xC38)) CTrailer(0x248, 1);
    if (!trailer)
        return;
    PosOf(trailer) = PosOf(tanker);
    SetHeading(trailer, 3.4906585f);
    CWorld::Add(trailer);
    void** vtable = At<void**>(trailer, 0);
    auto fn = reinterpret_cast<void (*)(CVehicle*, CVehicle*,
                                        bool)>(vtable[0x1F0 / 8]);
    fn(trailer, tanker, true);
}

void CCheat::DozerCheat() { VehicleCheat(0x1E6); }        // 0x3C30E0
void CCheat::StuntPlaneCheat() { VehicleCheat(0x201); }   // 0x3C30E8
void CCheat::MonsterTruckCheat() { VehicleCheat(0x22C); } // 0x3C30F0

namespace {
// File-static in the original TU at 0x85F828 (.data, init -1
// bytes 0xFF.. in file; value here INFERENSI -1).
int32 nWeaponSlot = -1;
}  // namespace

// 0x3C30F8. Reads the selected cheat-menu entry, stores slot =
// entry - 100, deletes widget 154, opens the weapon list for the
// slot as widget 151 and pauses. List orders TERAMATI, including
// the reversed M4/AK47 and RIFLE/SNIPER pairs and the "SLIENCED"
// spelling. Out-of-range slot still opens an empty list.
void CCheat::WeaponSlotCheat() {
    char buffer[2048];
    auto* widget = reinterpret_cast<CWidgetList*>(
        CTouchInterface::m_pWidgets[154]);
    nWeaponSlot = widget->GetSelectedEntry(buffer) - 100;
    CTouchInterface::DeleteWidget(
        static_cast<CTouchInterface::WidgetIDs>(154));
    static const char* const kLists[10][9] = {
        {"BRASS KNUCKLES", "BASEBALL BAT", "NIGHTSTICK", "POOL CUE",
         "GOLF CLUB", "SHOVEL", "KNIFE", "KATANA", "CHAINSAW"},
        {"9MM", "SLIENCED 9MM", "DESERT EAGLE"},
        {"TEC-9", "MICRO SMG", "SMG"},
        {"SHOTGUN", "SAWNOFF SHOTGUN", "SPAS"},
        {"M4", "AK47"},
        {"RIFLE", "SNIPER RIFLE"},
        {"MOLOTOV COCKTAIL", "GRENADE", "TEAR GAS", "C4"},
        {"FLAME THROWER", "MINI GUN", "ROCKET LAUNCHER",
         "HS ROCKET LAUNCHER"},
        {"SPRAY CAN", "CAMERA", "FIRE EXTINGUISHER", "PARACHUTE",
         "THERMAL GOGGLES", "NIGHT-VISION GOGGLES"},
        {"CANE", "FLOWERS", "DILDO1", "DILDO2", "VIBRA1", "VIBRA2"},
    };
    static const int32 kCounts[10] = {9, 3, 3, 3, 2, 2, 4, 4, 6, 6};
    const char* list[9];
    int32 count = 0;
    if (static_cast<uint32>(nWeaponSlot) <= 9) {
        count = kCounts[nWeaponSlot];
        for (int32 i = 0; i < count; ++i)
            list[i] = kLists[nWeaponSlot][i];
    }
    CTouchInterface::CreateListTextWidget(
        list, count, static_cast<CTouchInterface::WidgetIDs>(151),
        false, false, true);
    CTimer::StartUserPause();
}

// 0x3C33CC
void CCheat::xboxHelperCheat() {
    CStats::SetStatValue(0x85, 49.0f);
    CStats::SetStatValue(0x1E, 6968.0f);
    CStats::SetStatValue(0x79, 3999.0f);
}

// 0x3C3408
int32 CCheat::FindCheatIndex(const char* label) {
    for (int32 i = 0; i < NUM_CHEATS; ++i) {
        if (std::strcmp(label, CheatLabel[i]) == 0)
            return i;
    }
    return -1;
}

// 0x3C345C. GetPad(0) result is discarded every iteration
// (TERAMATI); key 100 in OSW space is skipped.
void CCheat::DoCheats() {
    for (int32 i = 0; i < 256; ++i) {
        CPad::GetPad(0);
        const OSKeyboardKey key =
            RsKeyToOSWKey(static_cast<RsKeyCodes>(i));
        if (key != static_cast<OSKeyboardKey>(100) &&
            LIB_KeyboardPressed(key))
            AddToCheatString(static_cast<char>(i));
    }
}

// 0x3C34AC. Prepends the char to the reversed cheat string and
// tries hash matches for prefixes of length >= 6. On a match the
// help message differs if the cheat was already active, but the
// function still runs (or the flag toggles when there is no
// function); the one-time warning + stat only happen on the
// first not-already-active activation (TERAMATI). Return value
// is whatever the last call left in w0 (DWARF char).
char CCheat::AddToCheatString(char c) {
    static uint8 bDisplayedCheatWarning = 0;  // 0x976980
    if (CCutsceneMgr::ms_running)
        return c;
    for (int32 i = 29; i > 0; --i)
        m_CheatString[i] = m_CheatString[i - 1];
    m_CheatString[0] = c;
    m_CheatString[29] = '\0';
    int32 length = static_cast<int32>(std::strlen(m_CheatString));
    if (length <= 5)
        return c;
    char buffer[32];
    for (;;) {
        // strncpy in the original; memcpy is identical here
        // (source is at least `length` long, no NUL padding).
        std::memcpy(buffer, m_CheatString,
                    static_cast<std::size_t>(length));
        buffer[length] = '\0';
        const uint32 hash = CKeyGen::GetKey(buffer);
        int32 i = 0;
        while (i < NUM_CHEATS && m_aCheatHashKeys[i] != hash)
            ++i;
        if (i < NUM_CHEATS) {
            if (m_aCheatsActive[i]) {
                CHud::SetHelpMessage("CHEAT8", TheText.Get("CHEAT8"),
                                     true, false, false, 0);
            } else {
                CHud::SetHelpMessage("CHEAT1", TheText.Get("CHEAT1"),
                                     true, false, false, 0);
                if (!bDisplayedCheatWarning) {
                    CHud::SetHelpMessage(
                        "YOUCHTD", TheText.Get("YOUCHTD"), true,
                        false, false, 0);
                    bDisplayedCheatWarning = 1;
                    CStats::IncrementStat(0x89, 1.0f);
                }
            }
            CheatFunction fn = m_aCheatFunctions[i];
            m_bHasPlayerCheated = 1;
            if (fn) {
                fn();
            } else {
                m_aCheatsActive[i] = m_aCheatsActive[i] == 0 ? 1 : 0;
            }
            m_CheatString[0] = '\0';
            return c;
        }
        if (length <= 6)
            return c;
        --length;
    }
}

// 0x3C36C8
void CCheat::ResetCheats() {
    std::memset(m_aCheatsActive, 0, NUM_CHEATS);
    CWeather::ReleaseWeather();
    CTimer::ms_fTimeScale = 1.0f;
    m_CheatString[0] = '\0';
    m_bHasPlayerCheated = 0;
}

// 0x3C3984. Health reads Players[0] + 0x18B unindexed (quirk,
// as in MoneyArmourHealthCheat); ped health at +0x6AC. Vehicle
// health 1000 at +0x634; type int at +0x734: 0 clears +0xB00,
// 9 clears +0x9AC, then virtual call through slot +0x198
// (INFERENSI name Fix; field names BELUM TERBUKTI).
void CCheat::HealthCheat() {
    const float health =
        static_cast<float>(At<uint8>(&CWorld::Players[0], 0x18B));
    At<float>(FindPlayerPed(-1), 0x6AC) = health;
    if (!FindPlayerVehicle(-1, false))
        return;
    At<float>(FindPlayerVehicle(-1, false), 0x634) = 1000.0f;
    const int32 type = At<int32>(FindPlayerVehicle(-1, false), 0x734);
    if (type != 0 && type != 9)
        return;
    CVehicle* vehicle = FindPlayerVehicle(-1, false);
    At<int32>(vehicle, type == 0 ? 0xB00 : 0x9AC) = 0;
    vehicle = FindPlayerVehicle(-1, false);
    void** vtable = At<void**>(vehicle, 0);
    auto fn = reinterpret_cast<void (*)(CVehicle*)>(vtable[0x198 / 8]);
    fn(vehicle);
}

// 0x3C3A60
CVehicle* CCheat::VehicleCheat(int32 model) {
    if (At<uint8>(FindPlayerPed(-1), 0x4B) != 0)
        return nullptr;
    int32 used = 0;
    CPoolBase* pool = g_pVehiclePool;
    for (int32 i = 0; i < pool->m_size; ++i) {
        if (pool->m_flags[i] >= 0)
            ++used;
    }
    if (used > 0x32)
        return nullptr;
    CStreamingInfo& info = CStreaming::ms_aInfoForModel[model];
    const uint8 flags = info.m_flags;
    CStreaming::RequestModel(model, 2);
    CStreaming::LoadAllRequestedModels(false);
    if (info.m_status != 1)
        return nullptr;
    if (!(flags & 2)) {
        CStreaming::SetModelIsDeletable(model);
        CStreaming::SetModelTxdIsDeletable(model);
    }
    void* modelInfo = CModelInfo::ms_modelInfoPtrs[model];
    const int32 type = At<int32>(modelInfo, 0x6C);
    CVehicle* vehicle = nullptr;
    switch (type) {
        case 1: vehicle = new (CVehicle::operator new(0xBE0)) CMonsterTruck(model, 1); break;
        case 2: vehicle = new (CVehicle::operator new(0xC00)) CQuadBike(model, 1); break;
        case 3: vehicle = new (CVehicle::operator new(0xC60)) CHeli(model, 1); break;
        case 4: vehicle = new (CVehicle::operator new(0xC68)) CPlane(model, 1); break;
        case 5: vehicle = new (CVehicle::operator new(0x9E0)) CBoat(model, 1); break;
        case 9:
            vehicle = new (CVehicle::operator new(0xA18)) CBike(model, 1);
            At<uint8>(vehicle, 0x800) |= 0x10;
            break;
        case 10:
            vehicle = new (CVehicle::operator new(0xA40)) CBmx(model, 1);
            At<uint8>(vehicle, 0x800) |= 0x10;
            break;
        case 11: vehicle = new (CVehicle::operator new(0xC38)) CTrailer(model, 1); break;
        default: vehicle = new (CVehicle::operator new(0xBC8)) CAutomobile(model, 1, 1); break;
    }
    // Orig (disasm 0x3C3A60): ctor dipanggil tanpa syarat
    // lalu cbnz vehicle -> return nullptr bila operator
    // new gagal. Tanpa barrier, clang meng-elide cek ini
    // (placement-new dianggap non-null) dan badan rev
    // deref vehicle+0x32 -> crash operator-new null
    // (rerun 2026-12-21 bp_cheat_vehicle signal 11;
    // disasm rev lama ldrsh [x20,#0x32] tanpa cbz).
    // Barrier mempertahankan cek + panggilan ctor persis
    // orig. Byte 0x800 bike/bmx tetap sebelum cek,
    // persis orig (quirk: null bike/bmx crash dua sisi).
    __asm__ volatile("" : "+r"(vehicle));
    if (!vehicle)
        return nullptr;
    // Spawn in front of the player: pos + (col radius + 2) *
    // matrix Y column. Radius float at *(modelInfo+0x30)+0x24 of
    // the vehicle's own model index (int16 at +0x32), TERAMATI.
    const int16 modelIndex = At<int16>(vehicle, 0x32);
    void* vehModelInfo = CModelInfo::ms_modelInfoPtrs[modelIndex];
    const float radius =
        At<float>(At<void*>(vehModelInfo, 0x30), 0x24);
    CPlayerPed* player = FindPlayerPed(-1);
    CVector pos = PosOf(player);
    CMatrix* mat = FindPlayerPed(-1)->m_pMat;
    const float dist = radius + 2.0f;
    pos.x += dist * mat->xy;
    pos.y += dist * mat->yy;
    pos.z += dist * mat->zy;
    PosOf(vehicle) = pos;
    const float heading =
        At<float>(FindPlayerPed(-1), 0x6C4) + 1.5707964f;
    SetHeading(vehicle, heading);
    At<int32>(vehicle, 0x684) = 1;
    CWorld::Add(vehicle);
    CTheScripts::ClearSpaceForMissionEntity(pos, vehicle);
    const int32 vehType = At<int32>(vehicle, 0x734);
    if (vehType == 5)
        return vehicle;
    if (vehType == 9)
        static_cast<CBike*>(vehicle)->PlaceOnRoadProperly();
    else
        static_cast<CAutomobile*>(vehicle)->PlaceOnRoadProperly();
    return vehicle;
}

// 0x3C3E4C
void CCheat::StartPause() { CTimer::StartUserPause(); }

// 0x3C3E50
void CCheat::ClearMissionSkip() {
    CloseListWidget(153, CPad::m_fLastMissionSkipScroll);
}

// 0x3C3EA0
void CCheat::EndPause() {
    CTimer::EndUserPause();
    if (CHID::GetInputType() == 1)
        FindPlayerPed(-1)->ClearWeaponTarget();
}

// 0x3C3ED0
void CCheat::ClearGameCheatsList() {
    CloseListWidget(154, CPad::m_fLastCheatScroll);
}

// 0x3C3F20. Toggles widget 154 with the non-null CheatLabels.
void CCheat::HandleGameCheats() {
    if (CTouchInterface::m_pWidgets[154]) {
        CloseListWidget(154, CPad::m_fLastCheatScroll);
        return;
    }
    const char* list[NUM_CHEATS];
    int32 count = 0;
    for (int32 i = 0; i < NUM_CHEATS; ++i) {
        if (CheatLabel[i])
            list[count++] = CheatLabel[i];
    }
    CWidgetListText::m_fLastScroll = CPad::m_fLastCheatScroll;
    CTouchInterface::CreateListTextWidget(
        list, count, static_cast<CTouchInterface::WidgetIDs>(154),
        false, false, true);
    CTimer::StartUserPause();
}

// 0x3C3FF8. Toggles widget 152 with model names (info + 0x62)
// for models 400..611 that have model info.
void CCheat::HandleCarCheat() {
    if (CTouchInterface::m_pWidgets[152]) {
        CloseListWidget(152, CPad::m_fLastCarCheatScroll);
        return;
    }
    const char* list[212];
    int32 count = 0;
    for (int32 model = 400; model < 612; ++model) {
        void* info = CModelInfo::ms_modelInfoPtrs[model];
        if (info)
            list[count++] = static_cast<const char*>(info) + 0x62;
    }
    CWidgetListText::m_fLastScroll = CPad::m_fLastCarCheatScroll;
    CTouchInterface::CreateListTextWidget(
        list, count, static_cast<CTouchInterface::WidgetIDs>(152),
        true, true, false);
    CTimer::StartUserPause();
}

// 0x3C40D8. With open=false does nothing. Toggles widget 153;
// opening lists mission labels of page (16-byte labels at
// missionLabel + (page-1)*4096, copied to 64-byte slots in
// missionList). Return value is garbage in the original (DWARF
// bool); false here.
bool CCheat::HandleMissionJump(bool open, int32 page) {
    if (!open)
        return false;
    if (CTouchInterface::m_pWidgets[153]) {
        CloseListWidget(153, CPad::m_fLastMissionSkipScroll);
        return false;
    }
    SkipToMissionPage = page;
    currentMissionPage = page - 1;
    const char* list[256];
    int32 count = 0;
    if (numMissions[page - 1] >= 1) {
        for (int32 i = 0;
             i < static_cast<uint16>(numMissions[currentMissionPage]);
             ++i) {
            const char* label = missionLabel +
                                (page - 1) * 4096 + i * 16;
            char* slot = missionList + i * 64;
            std::strcpy(slot, label);
            list[count++] = slot;
        }
    }
    CWidgetListText::m_fLastScroll = CPad::m_fLastMissionSkipScroll;
    CTouchInterface::CreateListTextWidget(
        list, count, static_cast<CTouchInterface::WidgetIDs>(153),
        false, true, true);
    CTimer::StartUserPause();
    return false;
}

// 0x3C4254. Pad combo (RightShoulder2 + DPadDown, with old
// DPadDown) or double-tap on widget 174 triggers the menu;
// open=true toggles the top menu (widget 155, or closes 151),
// open=false closes whichever sub-list is open. ClearTapHistory
// runs on every path except the no-trigger return (TERAMATI).
bool CCheat::HandleCheatMenu(bool open) {
    bool trigger = false;
    CPad* pad = CPad::GetPad(0);
    if (pad->NewState.RightShoulder2 && pad->NewState.DPadDown) {
        if (!pad->OldState.DPadDown || open)
            trigger = true;
    } else if (open) {
        trigger = true;
    }
    if (!trigger) {
        if (!CTouchInterface::IsDoubleTapped(
                static_cast<CTouchInterface::WidgetIDs>(174), false,
                1))
            return false;
    }
    if (!open) {
        if (CTouchInterface::m_pWidgets[153]) {
            HandleMissionJump(true, 0);
        } else if (CTouchInterface::m_pWidgets[154]) {
            HandleGameCheats();
        } else if (CTouchInterface::m_pWidgets[152]) {
            HandleCarCheat();
        } else {
            open = true;  // fall through to the toggle below
        }
    }
    if (open) {
        if (CTouchInterface::m_pWidgets[155]) {
            CTouchInterface::DeleteWidget(
                static_cast<CTouchInterface::WidgetIDs>(155));
            CTimer::EndUserPause();
            if (CHID::GetInputType() == 1)
                FindPlayerPed(-1)->ClearWeaponTarget();
        } else if (CTouchInterface::m_pWidgets[151]) {
            CTouchInterface::DeleteWidget(
                static_cast<CTouchInterface::WidgetIDs>(151));
            CTimer::EndUserPause();
            if (CHID::GetInputType() == 1)
                FindPlayerPed(-1)->ClearWeaponTarget();
        } else {
            static const char* kItems[8] = {
                "CHT_GAM", "CHT_CAR", "CHT_MJ0", "CHT_MJ1",
                "CHT_MJ2", "CHT_MJ3", "CHT_MJ4", "CHT_FPS",
            };
            WidgetPosition pos = {320.0f, 220.0f, 80.0f, 90.0f};
            CWidgetListText::m_fLastScroll = 0.0f;
            CTouchInterface::CreateListTextWidget(
                kItems, 8,
                static_cast<CTouchInterface::WidgetIDs>(155), pos,
                false, true, false);
            CTimer::StartUserPause();
        }
    }
    CTouchInterface::ClearTapHistory(
        static_cast<CTouchInterface::WidgetIDs>(174));
    return false;
}

void CCheat::ProcessAllCheats() {}  // 0x3C4400, empty
void CCheat::HandleAllCheats() {}   // 0x3C4404, empty

// 0x3C4408. On release, finds the selected model name among
// 400..629 and spawns it. Quirk: when not found, VehicleCheat
// still runs with the last strcasecmp result in w0 (TERAMATI).
void CCheat::ProcessDebugCarCheats() {
    CWidget* widget = CTouchInterface::m_pWidgets[152];
    if (!widget || !WidgetReleased(152))
        return;
    char buffer[256];
    if (reinterpret_cast<CWidgetList*>(widget)->GetSelectedEntry(
            buffer) == -1)
        return;
    int32 result = 0;
    int32 model = 400;
    for (; model <= 0x275; ++model) {
        void* info = CModelInfo::ms_modelInfoPtrs[model];
        if (!info)
            continue;
        result = strcasecmp(static_cast<const char*>(info) + 0x62,
                            buffer);
        if (result == 0)
            break;
    }
    CPad::m_fLastCarCheatScroll = CWidgetListText::m_fLastScroll;
    VehicleCheat(model <= 0x275 ? model : result);
    CTouchInterface::DeleteWidget(
        static_cast<CTouchInterface::WidgetIDs>(152));
    CTimer::EndUserPause();
    if (CHID::GetInputType() == 1)
        FindPlayerPed(-1)->ClearWeaponTarget();
}

// 0x3C451C
void CCheat::ProcessDebugMissionSkip() {
    CWidget* widget = CTouchInterface::m_pWidgets[153];
    if (!widget || !WidgetReleased(153))
        return;
    char buffer[256];
    const int32 selected =
        reinterpret_cast<CWidgetList*>(widget)->GetSelectedEntry(
            buffer);
    if (selected == -1)
        return;
    SkipToMissionNumber = selected;
    currentSkipToMissionNumber = selected;
    CPad::m_fLastMissionSkipScroll = CWidgetListText::m_fLastScroll;
    missionReplaySetting = 0;
    if (CTheScripts::IsPlayerOnAMission())
        DoMissionCleanup = 1;
    CPad::m_fLastMissionSkipScroll = CWidgetListText::m_fLastScroll;
    CTouchInterface::DeleteWidget(
        static_cast<CTouchInterface::WidgetIDs>(153));
    CTimer::EndUserPause();
    if (CHID::GetInputType() == 1)
        FindPlayerPed(-1)->ClearWeaponTarget();
}

// 0x3C4638
void CCheat::ProcessCheatMenu() {
    CWidget* widget = CTouchInterface::m_pWidgets[155];
    if (!widget)
        return;
    CPad::GetPad(0)->bHasCheated = 1;
    if (!WidgetReleased(155))
        return;
    char buffer[256];
    const int32 selected =
        reinterpret_cast<CWidgetList*>(widget)->GetSelectedEntry(
            buffer);
    if (selected == -1)
        return;
    HandleCheatMenu(true);
    switch (selected) {
        case 0: HandleGameCheats(); break;
        case 1: HandleCarCheat(); break;
        case 2:
        case 3:
        case 4:
        case 5:
        case 6: HandleMissionJump(true, selected - 1); break;
        case 7: ToggleDebugFPS(); break;
        default: break;
    }
}

// 0x3C4728. Returns true only when a cheat was selected and run
// (w0=1 at the end of that path, TERAMATI).
bool CCheat::ProcessCheats() {
    CWidget* widget = CTouchInterface::m_pWidgets[154];
    if (!widget || !WidgetReleased(154))
        return false;
    char buffer[256];
    if (reinterpret_cast<CWidgetList*>(widget)->GetSelectedEntry(
            buffer) == -1)
        return false;
    const int32 index = FindCheatIndex(buffer);
    if (index == -1)
        return false;
    if (m_aCheatFunctions[index]) {
        m_aCheatFunctions[index]();
    } else {
        m_aCheatsActive[index] = m_aCheatsActive[index] == 0 ? 1 : 0;
    }
    CloseListWidget(154, CPad::m_fLastCheatScroll);
    return true;
}

// 0x3C5364
void CCheat::ProcessWeaponSlotCheats() {
    if (!CTouchInterface::m_pWidgets[151])
        return;
    if (!CTimer::m_UserPause)
        CTimer::StartUserPause();
    if (!WidgetReleased(151))
        return;
    switch (nWeaponSlot) {
        case 0: HandleSlotMelee(); break;
        case 1: HandleSlotHandguns(); break;
        case 2: HandleSlotSubmachineGuns(); break;
        case 3: HandleSlotShotguns(); break;
        case 4: HandleSlotAssaultRifles(); break;
        case 5: HandleSlotLongRifles(); break;
        case 6: HandleSlotThrow(); break;
        case 7: HandleSlotArtillery(); break;
        case 8: HandleSlotEquipment(); break;
        case 9: HandleSlotOther(); break;
        default: break;
    }
    nWeaponSlot = -1;
    CTouchInterface::DeleteWidget(
        static_cast<CTouchInterface::WidgetIDs>(151));
    CTimer::EndUserPause();
    if (CHID::GetInputType() == 1)
        FindPlayerPed(-1)->ClearWeaponTarget();
}

// 0x3C5464. Clears the vehicle-population cheats other than
// `keep`; BeachParty/Funhouse/Countryside go through their
// toggle functions, the car-quality pair is cleared directly.
CCheat::eCheat CCheat::ClearVehiclePopulationCheats(eCheat keep) {
    if (keep != BEACHPARTY_CHEAT && m_aCheatsActive[BEACHPARTY_CHEAT])
        BeachPartyCheat();
    if (keep != ALLCARSARESHIT_CHEAT &&
        m_aCheatsActive[ALLCARSARESHIT_CHEAT])
        m_aCheatsActive[ALLCARSARESHIT_CHEAT] = 0;
    if (keep != ALLCARSAREGREAT_CHEAT &&
        m_aCheatsActive[ALLCARSAREGREAT_CHEAT])
        m_aCheatsActive[ALLCARSAREGREAT_CHEAT] = 0;
    if (keep != FUNHOUSE_CHEAT && m_aCheatsActive[FUNHOUSE_CHEAT])
        FunhouseCheat();
    if (keep != COUNTRYSIDEINVASION_CHEAT &&
        m_aCheatsActive[COUNTRYSIDEINVASION_CHEAT])
        CountrysideInvasionCheat();
    return keep;
}
