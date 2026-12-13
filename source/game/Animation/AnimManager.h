#pragma once

#include "../../core/Types.h"
#include "AnimBlendAssocGroup.h" // CAnimBlock, CAnimBlendAssocGroup,
                                 // CAnimBlendAssociation,
                                 // CAnimBlendStaticAssociation, RpClump
#include "AnimBlendHierarchy.h"  // CAnimBlendHierarchy, CAnimBlendSequence,
                                 // CAnimBlendClumpData, keyframe structs
#include "MemoryHeap.h"          // CFileMgr (partial), CMemoryHeap

// Animation/AnimManager.h + AnimManagerData.h in the original
// (DWARF decl AnimManager.h:65, size 0x01: empty class, all
// members static). Layouts from DWARF in the target build; bodies
// in AnimManager.cpp from the arm64 disassembly at
// 0x466668..0x469AF4 plus Initialise @ 0x55E5F4 and
// ReadAnimAssociationDefinitions @ 0x560CC4 (both in
// Core/Init_overlay.cpp originally; RemoveFromUncompressedCache
// @ 0x4668AC is inlined into AnimBlendHierarchy.h originally).
// Status: reversed, NOT yet verified on device (see ledger).
//
// Statics (TERAMATI addresses/sizes):
//   ms_aAnimations            0xB8EB80  CAnimBlendHierarchy[2500]
//   ms_aAnimBlocks            0xBA7220  CAnimBlock[180] (public)
//   ms_numAnimations          0xBA88A0  int32
//   ms_numAnimBlocks          0xBA88A4  int32
//   ms_aAnimAssocGroups       0xBA88A8  CAnimBlendAssocGroup*
//   ms_animCache              0xBA88B0  CLinkList<...> (0x68)
//   ms_numAnimAssocDefinitions 0xBA8918 int32
//   ms_aAnimAssocDefinitions  0x865940  AnimAssocDefinition[145]
// The other statics are protected in the original; public here
// (ponytail, same convention as the other Animation headers).
//
// Association m_bitsFlag bits used here (TERAMATI): 0x0001 playing,
// 0x0004 blend-out/delete, 0x0010 blend group, 0x0020 sync with a
// playing association, 0x8000 sign bit compared in BlendAnimation
// (meaning INFERENSI, no name invented).

struct RpAtomic; // RenderWare, incomplete here
struct RwStream; // RenderWare, incomplete here
enum RwStreamType : int32;
enum RwStreamAccessType : int32;

// RenderWare stream helpers, not yet reversed (TERAMATI calls):
//   RwStreamOpen  @ 0x280E44, RwStreamClose @ 0x280D24,
//   RwStreamRead  @ 0x28091C, RwStreamReadInt32 @ 0x27CCBC
RwStream* RwStreamOpen(RwStreamType type, RwStreamAccessType access,
                       const void* data);
bool RwStreamClose(RwStream* stream, void* data);
uint32 RwStreamRead(RwStream* stream, void* data, uint32 length);
bool RwStreamReadInt32(RwStream* stream, int32* data, uint32 length);

// Animation/AnimManagerData.cpp free functions (0x46992C/0x469AD0).
// ConvertBoneTag2BoneName returns nullptr for unknown tags in
// 0..302 except tag 5, which returns the default "Head" (quirk
// TERAMATI: the switch default is only reachable for tag 5 and
// out-of-range tags return nullptr instead).
const char* ConvertBoneTag2BoneName(int32 boneTag);
int32 ConvertPedNode2BoneTag(int32 pedNode);

// SwapEndianness<T> instantiations in AnimManager.cpp are all a
// single ret in this build (0x467740..0x46776C, TERAMATI: the
// little-endian target needs no swapping).
template <typename T>
void SwapEndianness(T*) {}

// Templates/LinkList.h in the original (DWARF decl lines 21/44).
// Only the methods CAnimManager's inlined cache code uses are
// defined; GetPrevious/GetNext/GetFirst/GetLast/GetNumFree/
// GetNumUsed are DWARF-declared with no symbols and are not
// reimplemented (same convention as AnimBlendSequence).
template <typename T>
class CLink {
public:
    T item;            // 0x00
    CLink* m_pPrev;    // 0x08
    CLink* m_pNext;    // 0x10

    // Insert this link directly after `link` (TERAMATI inlined
    // in UncompressAnimation/RemoveFromUncompressedCache).
    void Insert(CLink* link) {
        m_pNext = link->m_pNext;
        m_pNext->m_pPrev = this;
        m_pPrev = link;
        link->m_pNext = this;
    }
    void Remove() {
        m_pNext->m_pPrev = m_pPrev;
        m_pPrev->m_pNext = m_pNext;
    }
};
VALIDATE_SIZE(CLink<CAnimBlendHierarchy*>, 0x18);
VALIDATE_OFFSET(CLink<CAnimBlendHierarchy*>, item, 0x0);
VALIDATE_OFFSET(CLink<CAnimBlendHierarchy*>, m_pPrev, 0x8);
VALIDATE_OFFSET(CLink<CAnimBlendHierarchy*>, m_pNext, 0x10);

template <typename T>
class CLinkList {
public:
    CLink<T> m_firstLink;      // 0x00 sentinel, used list
    CLink<T> m_lastLink;       // 0x18 sentinel
    CLink<T> m_firstFreeLink;  // 0x30 sentinel, free list
    CLink<T> m_lastFreeLink;   // 0x48 sentinel
    CLink<T>* m_pStore;        // 0x60

    // Inlined into CAnimManager::Initialise with count 50
    // (TERAMATI). Free list ends up store[0]..store[count-1].
    void Init(int32 count) {
        m_pStore = new CLink<T>[count];
        m_firstLink.m_pNext = &m_lastLink;
        m_lastLink.m_pPrev = &m_firstLink;
        m_firstFreeLink.m_pNext = &m_lastFreeLink;
        m_lastFreeLink.m_pPrev = &m_firstFreeLink;
        for (int32 i = count - 1; i >= 0; --i)
            m_pStore[i].Insert(&m_firstFreeLink);
    }
    // Inlined into CAnimManager::Shutdown (TERAMATI).
    void Shutdown() {
        delete[] m_pStore;
        m_pStore = nullptr;
    }
    // Pop a free link to the front of the used list; nullptr
    // when the free list is empty (INFERENSI from the inlined
    // code in UncompressAnimation, which then evicts).
    CLink<T>* Insert(const T& item) {
        CLink<T>* link = m_firstFreeLink.m_pNext;
        if (link == &m_lastFreeLink)
            return nullptr;
        link->Remove();
        link->item = item;
        link->Insert(&m_firstLink);
        return link;
    }
    // Move a used link back to the front of the free list.
    void Remove(CLink<T>* link) {
        link->Remove();
        link->Insert(&m_firstFreeLink);
    }
    void Clear() { // INFERENSI body, no symbol
        while (m_firstLink.m_pNext != &m_lastLink)
            Remove(m_firstLink.m_pNext);
    }
};
VALIDATE_SIZE(CLinkList<CAnimBlendHierarchy*>, 0x68);
VALIDATE_OFFSET(CLinkList<CAnimBlendHierarchy*>, m_firstLink, 0x0);
VALIDATE_OFFSET(CLinkList<CAnimBlendHierarchy*>, m_lastLink, 0x18);
VALIDATE_OFFSET(CLinkList<CAnimBlendHierarchy*>, m_firstFreeLink, 0x30);
VALIDATE_OFFSET(CLinkList<CAnimBlendHierarchy*>, m_lastFreeLink, 0x48);
VALIDATE_OFFSET(CLinkList<CAnimBlendHierarchy*>, m_pStore, 0x60);

// AnimManagerData.h enums (DWARF decl lines 28/204, 4 bytes).
// Enumerator lists extracted from DWARF in the target build.
enum AssocGroupId : int32 {
    ANIM_STD_PED = 0,
    ANIM_STD_DOOR = 1,
    ANIM_BIKE_PED = 2,
    ANIM_BIKEV_PED = 3,
    ANIM_BIKEH_PED = 4,
    ANIM_BIKED_PED = 5,
    ANIM_BIKEW_PED = 6,
    ANIM_BMX_PED = 7,
    ANIM_MTB_PED = 8,
    ANIM_CHOPPA_PED = 9,
    ANIM_QUAD_PED = 10,
    ANIM_ATTACK_PYTHON = 11,
    ANIM_ATTACK_PYTHON_POOR = 12,
    ANIM_ATTACK_COLT45 = 13,
    ANIM_ATTACK_COLT45_COP = 14,
    ANIM_ATTACK_COLT45_PRO = 15,
    ANIM_ATTACK_SAWNOFF = 16,
    ANIM_ATTACK_SAWNOFF_PRO = 17,
    ANIM_ATTACK_SILENCED = 18,
    ANIM_ATTACK_SHOTGUN = 19,
    ANIM_ATTACK_SHOTGUN_POOR = 20,
    ANIM_ATTACK_BUDDYSGUN = 21,
    ANIM_ATTACK_BUDDY_POOR = 22,
    ANIM_ATTACK_UZI = 23,
    ANIM_ATTACK_UZI_POOR = 24,
    ANIM_ATTACK_RIFLE = 25,
    ANIM_ATTACK_RIFLE_POOR = 26,
    ANIM_ATTACK_SNIPER = 27,
    ANIM_ATTACK_GRENADE = 28,
    ANIM_ATTACK_FLAME = 29,
    ANIM_ATTACK_ROCKET = 30,
    ANIM_ATTACK_SPRAYCAN = 31,
    ANIM_ATTACK_GOGGLES = 32,
    ANIM_MELEE_UNARMED_1 = 33,
    ANIM_MELEE_UNARMED_2 = 34,
    ANIM_MELEE_UNARMED_3 = 35,
    ANIM_MELEE_UNARMED_4 = 36,
    ANIM_MELEE_BBBAT_1 = 37,
    ANIM_MELEE_GOLFCLUB_1 = 38,
    ANIM_MELEE_KNIFE_1 = 39,
    ANIM_MELEE_SWORD_1 = 40,
    ANIM_MELEE_DILDO = 41,
    ANIM_MELEE_FLOWERS = 42,
    ANIM_MELEE_CHAINSAW = 43,
    ANIM_MELEE_KICK_STD = 44,
    ANIM_MELEE_PISTOLWHIP = 45,
    ANIM_MEDIC_PED = 46,
    ANIM_BEACH_PED = 47,
    ANIM_SUNBATHE_PED = 48,
    ANIM_PLAYER_IDLES_PED = 49,
    ANIM_RIOT_PED = 50,
    ANIM_STRIPPER_PED = 51,
    ANIM_GANG_PED = 52,
    ANIM_ATTR_PED = 53,
    ANIM_PLAYER_PED = 54,
    ANIM_PLAYER_FAT_PED = 55,
    ANIM_PLAYER_MUSCLE_PED = 56,
    ANIM_PLAYER_ROCKET_PED = 57,
    ANIM_PLAYER_FAT_ROCKET_PED = 58,
    ANIM_PLAYER_MUSCLE_ROCKET_PED = 59,
    ANIM_PLAYER_2ARMED_PED = 60,
    ANIM_PLAYER_FAT_2ARMED_PED = 61,
    ANIM_PLAYER_MUSCLE_2ARMED_PED = 62,
    ANIM_PLAYER_BBBAT_PED = 63,
    ANIM_PLAYER_FAT_BBBAT_PED = 64,
    ANIM_PLAYER_MUSCLE_BBBAT_PED = 65,
    ANIM_PLAYER_CHAINSAW_PED = 66,
    ANIM_PLAYER_FAT_CHAINSAW_PED = 67,
    ANIM_PLAYER_MUSCLE_CHAINSAW_PED = 68,
    ANIM_PLAYER_SNEAK_PED = 69,
    ANIM_PLAYER_JETPACK_PED = 70,
    ANIM_SWIM_PED = 71,
    ANIM_GANG_DRIVEBY = 72,
    ANIM_BIKE_DRIVEBY = 73,
    ANIM_COP_DRIVEBY = 74,
    ANIM_QUAD_DRIVEBY = 75,
    ANIM_PLAYER_FAT_TIRED_PED = 76,
    ANIM_HANDSIGNAL_PED = 77,
    ANIM_HANDSIGNAL_PEDL = 78,
    ANIM_HANDSIGNAL_LHAND = 79,
    ANIM_HANDSIGNAL_RHAND = 80,
    ANIM_CARRY_BOX = 81,
    ANIM_CARRY_BOX_05 = 82,
    ANIM_CARRY_BOX_105 = 83,
    ANIM_INT_HOUSE_PED = 84,
    ANIM_INT_OFFICE_PED = 85,
    ANIM_INT_SHOP_PED = 86,
    ANIM_STEALTH_KNIFE = 87,
    ANIM_VEH_STD = 88,
    ANIM_VEH_LOW = 89,
    ANIM_VEH_TRK = 90,
    ANIM_VEH_BIKESTD = 91,
    ANIM_VEH_BIKESPORT = 92,
    ANIM_VEH_BIKEVESPA = 93,
    ANIM_VEH_BIKEHARLEY = 94,
    ANIM_VEH_BIKEDIRT = 95,
    ANIM_VEH_BIKEWAYF = 96,
    ANIM_VEH_BIKEBMX = 97,
    ANIM_VEH_BIKEMTB = 98,
    ANIM_VEH_BIKECHOPPA = 99,
    ANIM_VEH_BIKEQUAD = 100,
    ANIM_VEH_VAN = 101,
    ANIM_VEH_RUSTLER = 102,
    ANIM_VEH_COACH = 103,
    ANIM_VEH_BUS = 104,
    ANIM_VEH_DOZER = 105,
    ANIM_VEH_KART = 106,
    ANIM_VEH_CONVERTIBLE = 107,
    ANIM_VEH_MTRUCK = 108,
    ANIM_VEH_TRAINCARRIAGE = 109,
    ANIM_VEH_STD_HIGH = 110,
    ANIM_VEH_STD_VORTEX = 111,
    ANIM_VEH_TANK = 112,
    ANIM_VEH_BFINJ = 113,
    ANIM_VEH_LEAR = 114,
    ANIM_VEH_HARRIER = 115,
    ANIM_VEH_STD_UPRIGHT = 116,
    ANIM_VEH_NEVADA = 117,
    ANIM_NUM_ASSOCGROUPS = 118,};

enum AnimationId : int32 {
    ANIM_STD_WALK = 0,
    ANIM_STD_RUN = 1,
    ANIM_STD_RUNFAST = 2,
    ANIM_STD_IDLE = 3,
    ANIM_STD_ROADCROSS = 4,
    ANIM_STD_STARTWALK = 5,
    ANIM_STD_RUNSTOP1 = 6,
    ANIM_STD_RUNSTOP2 = 7,
    ANIM_STD_IDLE_CAM = 8,
    ANIM_STD_IDLE_HBHB = 9,
    ANIM_STD_IDLE_TIRED = 10,
    ANIM_STD_IDLE_BIGGUN = 11,
    ANIM_STD_CHAT = 12,
    ANIM_STD_HAILTAXI = 13,
    ANIM_STD_IDLE_SWIM = 14,
    ANIM_STD_KO_FRONT = 15,
    ANIM_STD_KO_LEFT = 16,
    ANIM_STD_KO_BACK = 17,
    ANIM_STD_KO_RIGHT = 18,
    ANIM_STD_KO_SHOT_FACE = 19,
    ANIM_STD_KO_SHOT_STOMACH = 20,
    ANIM_STD_CHOKING_GAS = 21,
    ANIM_STD_SPINFORWARD_LEFT = 22,
    ANIM_STD_SPINFORWARD_RIGHT = 23,
    ANIM_STD_HIGHIMPACT_FRONT = 24,
    ANIM_STD_HIGHIMPACT_LEFT = 25,
    ANIM_STD_HIGHIMPACT_BACK = 26,
    ANIM_STD_HIGHIMPACT_RIGHT = 27,
    ANIM_STD_HITBYGUN_FRONT = 28,
    ANIM_STD_HITBYGUN_LEFT = 29,
    ANIM_STD_HITBYGUN_BACK = 30,
    ANIM_STD_HITBYGUN_RIGHT = 31,
    ANIM_STD_HIT_FRONT = 32,
    ANIM_STD_HIT_LEFT = 33,
    ANIM_STD_HIT_BACK = 34,
    ANIM_STD_HIT_RIGHT = 35,
    ANIM_STD_HIT_FLOOR = 36,
    ANIM_STD_HIT_WALK = 37,
    ANIM_STD_HIT_WALL = 38,
    ANIM_STD_HIT_FLOOR_FRONT = 39,
    ANIM_STD_HIT_BEHIND = 40,
    ANIM_STD_MELEE_FWD = 41,
    ANIM_STD_MELEE_LEFT = 42,
    ANIM_STD_MELEE_BACK = 43,
    ANIM_STD_MELEE_RIGHT = 44,
    ANIM_STD_FIGHT_SHUFFLE_F = 45,
    ANIM_STD_FIGHT_SHUFFLE_B = 46,
    ANIM_STD_FIGHT_2IDLE = 47,
    ANIM_STD_DETONATE = 48,
    ANIM_STD_WEAPON_STANCE = 49,
    ANIM_STD_WEAPON_FWD = 50,
    ANIM_STD_WEAPON_LEFT = 51,
    ANIM_STD_WEAPON_BACK = 52,
    ANIM_STD_WEAPON_RIGHT = 53,
    ANIM_STD_WEAPON_2IDLE = 54,
    ANIM_STD_WEAPON_CROUCH = 55,
    ANIM_STD_WEAPON_CROUCH_FWD = 56,
    ANIM_STD_WEAPON_CROUCH_LEFT = 57,
    ANIM_STD_WEAPON_CROUCH_BACK = 58,
    ANIM_STD_WEAPON_CROUCH_RIGHT = 59,
    ANIM_STD_CAR_SIT = 60,
    ANIM_STD_CAR_SIT_LO = 61,
    ANIM_STD_CAR_SIT_BAD = 62,
    ANIM_STD_CAR_SIT_PRO = 63,
    ANIM_STD_CAR_SIT_P = 64,
    ANIM_STD_CAR_SIT_P_LO = 65,
    ANIM_STD_CAR_DRIVE_LEFT = 66,
    ANIM_STD_CAR_DRIVE_RIGHT = 67,
    ANIM_STD_CAR_DRIVE_LEFT_LO = 68,
    ANIM_STD_CAR_DRIVE_RIGHT_LO = 69,
    ANIM_STD_CAR_DRIVE_LEFT_BAD = 70,
    ANIM_STD_CAR_DRIVE_RIGHT_BAD = 71,
    ANIM_STD_CAR_DRIVE_LEFT_PRO = 72,
    ANIM_STD_CAR_DRIVE_RIGHT_PRO = 73,
    ANIM_STD_CAR_DRIVEBY_LEFT = 74,
    ANIM_STD_CAR_DRIVEBY_RIGHT = 75,
    ANIM_STD_CAR_DRIVEBY_LEFT_LO = 76,
    ANIM_STD_CAR_DRIVEBY_RIGHT_LO = 77,
    ANIM_STD_CAR_LOOKBEHIND = 78,
    ANIM_STD_CAR_LOOKBEHIND_BAD = 79,
    ANIM_STD_CAR_LOOKBEHIND_PRO = 80,
    ANIM_STD_BOAT_DRIVE = 81,
    ANIM_STD_BOAT_DRIVE_LEFT = 82,
    ANIM_STD_BOAT_DRIVE_RIGHT = 83,
    ANIM_STD_BOAT_LOOKBEHIND = 84,
    ANIM_STD_CAR_DRIVE_LEFT_SLOW = 85,
    ANIM_STD_CAR_DRIVE_RIGHT_SLOW = 86,
    ANIM_STD_CAR_DRIVE_LEFT_BAD_SLOW = 87,
    ANIM_STD_CAR_DRIVE_RIGHT_BAD_SLOW = 88,
    ANIM_STD_CAR_DRIVE_LEFT_PRO_SLOW = 89,
    ANIM_STD_CAR_DRIVE_RIGHT_PRO_SLOW = 90,
    ANIM_STD_CAR_SIT_TRUCK = 91,
    ANIM_STD_CAR_DRIVE_LEFT_TRUCK = 92,
    ANIM_STD_CAR_DRIVE_RIGHT_TRUCK = 93,
    ANIM_STD_CAR_LOOKBEHIND_TRUCK = 94,
    ANIM_STD_CAR_SIT_KART = 95,
    ANIM_STD_CAR_DRIVE_LEFT_KART = 96,
    ANIM_STD_CAR_DRIVE_RIGHT_KART = 97,
    ANIM_STD_CAR_LOOKBEHIND_KART = 98,
    ANIM_STD_BIKE_PICKUP_LHS = 99,
    ANIM_STD_BIKE_PICKUP_RHS = 100,
    ANIM_STD_BIKE_PULLUP_LHS = 101,
    ANIM_STD_BIKE_PULLUP_RHS = 102,
    ANIM_STD_BIKE_ELBOW_LHS = 103,
    ANIM_STD_BIKE_ELBOW_RHS = 104,
    ANIM_STD_BIKE_FALLOFF = 105,
    ANIM_STD_BIKE_FALLBACK = 106,
    ANIM_STD_CAR_HOOKERTALK = 107,
    ANIM_STD_CRAWLOUT_LHS = 108,
    ANIM_STD_CRAWLOUT_RHS = 109,
    ANIM_STD_ROLLOUT_LHS = 110,
    ANIM_STD_ROLLOUT_RHS = 111,
    ANIM_STD_GET_UP = 112,
    ANIM_STD_GET_UP_LEFT = 113,
    ANIM_STD_GET_UP_RIGHT = 114,
    ANIM_STD_GET_UP_FRONT = 115,
    ANIM_STD_JUMP_LAUNCH = 116,
    ANIM_STD_JUMP_LAUNCH_R = 117,
    ANIM_STD_JUMP_GLIDE = 118,
    ANIM_STD_JUMP_LAND = 119,
    ANIM_STD_FALL = 120,
    ANIM_STD_FALL_GLIDE = 121,
    ANIM_STD_FALL_LAND = 122,
    ANIM_STD_FALL_COLLAPSE = 123,
    ANIM_STD_FALL_ONBACK = 124,
    ANIM_STD_FALL_ONFRONT = 125,
    ANIM_STD_EVADE_STEP = 126,
    ANIM_STD_EVADE_DIVE = 127,
    ANIM_STD_CLIMB_GRAB = 128,
    ANIM_STD_CLIMB_IDLE = 129,
    ANIM_STD_CLIMB_PULLUP = 130,
    ANIM_STD_CLIMB_STANDUP = 131,
    ANIM_STD_CLIMB_STANDFINISH = 132,
    ANIM_STD_CLIMB_VAULTOVER = 133,
    ANIM_STD_CLIMB_VAULTFINISH = 134,
    ANIM_STD_XPRESS_SCRATCH = 135,
    ANIM_STD_TURN180 = 136,
    ANIM_STD_TURN_L = 137,
    ANIM_STD_TURN_R = 138,
    ANIM_STD_ARREST = 139,
    ANIM_STD_DROWN = 140,
    ANIM_STD_DUCK_COWER = 141,
    ANIM_STD_HANDSUP = 142,
    ANIM_STD_HANDSCOWER = 143,
    ANIM_STD_PARTIAL_FUCKU = 144,
    ANIM_STD_PHONE_IN = 145,
    ANIM_STD_PHONE_OUT = 146,
    ANIM_STD_PHONE_TALK = 147,
    ANIM_STD_SEAT_DOWN = 148,
    ANIM_STD_SEAT_UP = 149,
    ANIM_STD_SEAT_IDLE = 150,
    ANIM_STD_ATM = 151,
    ANIM_STD_ABSEIL = 152,
    ANIM_STD_OPENDOOR = 153,
    ANIM_STD_FACIAL_SURPRISEPANIC = 154,
    ANIM_STD_FACIAL_SURPRISEMILD = 155,
    ANIM_STD_FACIAL_CURIOSITY = 156,
    ANIM_STD_FACIAL_ANGER = 157,
    ANIM_STD_FACIAL_HAPPINESS = 158,
    ANIM_STD_FACIAL_SADNESS = 159,
    ANIM_STD_FACIAL_TALKING = 160,
    ANIM_STD_FACIAL_CHEWING = 161,
    ANIM_DRIVE_RELAXED_TAP_L = 162,
    ANIM_DRIVE_RELAXED_TAP_R = 163,
    ANIM_STD_SHOVE = 164,
    ANIM_STD_LOOK = 165,
    ANIM_STD_ENDCHAT1 = 166,
    ANIM_STD_ENDCHAT2 = 167,
    ANIM_STD_ENDCHAT3 = 168,
    ANIM_STD_CAR_SMOKING = 169,
    ANIM_STD_CAR_SMOKING_PASS = 170,
    ANIM_STD_DAM_ARML_B = 171,
    ANIM_STD_DAM_ARML_F = 172,
    ANIM_STD_DAM_ARML_L = 173,
    ANIM_STD_DAM_ARMR_B = 174,
    ANIM_STD_DAM_ARMR_F = 175,
    ANIM_STD_DAM_ARMR_R = 176,
    ANIM_STD_DAM_LEGL_B = 177,
    ANIM_STD_DAM_LEGL_F = 178,
    ANIM_STD_DAM_LEGL_L = 179,
    ANIM_STD_DAM_LEGR_B = 180,
    ANIM_STD_DAM_LEGR_F = 181,
    ANIM_STD_DAM_LEGR_R = 182,
    ANIM_STD_DAM_STOMACH_B = 183,
    ANIM_STD_DAM_STOMACH_F = 184,
    ANIM_STD_DAM_STOMACH_L = 185,
    ANIM_STD_DAM_STOMACH_R = 186,
    ANIM_STD_DEAD_IN_CAR_LHS = 187,
    ANIM_STD_DEAD_IN_CAR_RHS = 188,
    ANIM_STD_CAR_RADIO = 189,
    ANIM_STD_GANG_WEAPON_IDLE = 190,
    ANIM_STD_NUM = 191,
    ANIM_DOOR_OPENLEFT = 192,
    ANIM_DOOR_OPENRIGHT = 193,
    ANIM_BIKE_RIDE = 194,
    ANIM_BIKE_READY = 195,
    ANIM_BIKE_LEFT = 196,
    ANIM_BIKE_RIGHT = 197,
    ANIM_BIKE_LEANB = 198,
    ANIM_BIKE_LEANF = 199,
    ANIM_BIKE_WALKBACK = 200,
    ANIM_BIKE_HIT = 201,
    ANIM_BIKE_DRIVEBY_LHS = 202,
    ANIM_BIKE_DRIVEBY_RHS = 203,
    ANIM_BIKE_DRIVEBY_FORWARD = 204,
    ANIM_BIKE_RIDE_P = 205,
    ANIM_BIKE_BUNNYHOP = 206,
    ANIM_BIKE_PEDAL = 207,
    ANIM_BIKE_SPRINT = 208,
    ANIM_ATTACK_1 = 209,
    ANIM_ATTACK_2 = 210,
    ANIM_ATTACK_EXTRA1 = 211,
    ANIM_ATTACK_EXTRA2 = 212,
    ANIM_ATTACK_3 = 213,
    ANIM_MELEE_ATTACK_1 = 214,
    ANIM_MELEE_ATTACK_2 = 215,
    ANIM_MELEE_ATTACK_3 = 216,
    ANIM_MELEE_GROUND = 217,
    ANIM_MELEE_RUNNING = 218,
    ANIM_MELEE_HIT_1 = 219,
    ANIM_MELEE_HIT_2 = 220,
    ANIM_MELEE_HIT_3 = 221,
    ANIM_MELEE_BLOCK = 222,
    ANIM_MELEE_IDLE = 223,
    ANIM_WEAPON_ATTACK = 224,
    ANIM_WEAPON_ATTACK_CROUCH = 225,
    ANIM_WEAPON_RELOAD = 226,
    ANIM_WEAPON_RELOAD_CROUCH = 227,
    ANIM_WEAPON_THROW_START = 228,
    ANIM_WEAPON_THROW_LO = 229,
    ANIM_WEAPON_THROW_HI = 230,
    ANIM_GANGDB_WINDOW_LHS = 231,
    ANIM_GANGDB_ROOF_LHS = 232,
    ANIM_GANGDB_FWD_LHS = 233,
    ANIM_GANGDB_BAK_LHS = 234,
    ANIM_GANGDB_WINDOW_RHS = 235,
    ANIM_GANGDB_ROOF_RHS = 236,
    ANIM_GANGDB_FWD_RHS = 237,
    ANIM_GANGDB_BAK_RHS = 238,
    ANIM_BEACH_LIE_MALE_1 = 239,
    ANIM_BEACH_LIE_MALE_2 = 240,
    ANIM_BEACH_LIE_FEMALE_1 = 241,
    ANIM_BEACH_LIE_FEMALE_2 = 242,
    ANIM_BEACH_LIE_FEMALE_3 = 243,
    ANIM_SUNBATHE_DOWN_MALE_1 = 244,
    ANIM_SUNBATHE_DOWN_MALE_2 = 245,
    ANIM_SUNBATHE_DOWN_FEMALE_1 = 246,
    ANIM_SUNBATHE_DOWN_FEMALE_2 = 247,
    ANIM_SUNBATHE_DOWN_FEMALE_3 = 248,
    ANIM_SUNBATHE_UP_MALE_1 = 249,
    ANIM_SUNBATHE_UP_MALE_2 = 250,
    ANIM_SUNBATHE_UP_FEMALE_1 = 251,
    ANIM_SUNBATHE_UP_FEMALE_2 = 252,
    ANIM_SUNBATHE_UP_FEMALE_3 = 253,
    ANIM_SUNBATHE_IDLEA_MALE_1 = 254,
    ANIM_SUNBATHE_IDLEB_MALE_1 = 255,
    ANIM_SUNBATHE_IDLEC_MALE_1 = 256,
    ANIM_SUNBATHE_IDLEA_FEMALE_1 = 257,
    ANIM_SUNBATHE_IDLEB_FEMALE_1 = 258,
    ANIM_SUNBATHE_IDLEC_FEMALE_1 = 259,
    ANIM_MEDIC_CPR = 260,
    ANIM_PLAYER_IDLE1 = 261,
    ANIM_PLAYER_IDLE2 = 262,
    ANIM_PLAYER_IDLE3 = 263,
    ANIM_PLAYER_IDLE4 = 264,
    ANIM_RIOT_ANGRY = 265,
    ANIM_RIOT_ANGRY_B = 266,
    ANIM_RIOT_CHANT = 267,
    ANIM_RIOT_PUNCHES = 268,
    ANIM_RIOT_SHOUT = 269,
    ANIM_RIOT_CHALLENGE = 270,
    ANIM_RIOT_FUCKYOU = 271,
    ANIM_STRIP_A = 272,
    ANIM_STRIP_B = 273,
    ANIM_STRIP_C = 274,
    ANIM_STRIP_D = 275,
    ANIM_STRIP_E = 276,
    ANIM_STRIP_F = 277,
    ANIM_STRIP_G = 278,
    ANIM_GANG_TALK_A = 279,
    ANIM_GANG_TALK_B = 280,
    ANIM_GANG_TALK_C = 281,
    ANIM_GANG_TALK_D = 282,
    ANIM_GANG_TALK_E = 283,
    ANIM_GANG_TALK_F = 284,
    ANIM_GANG_TALK_G = 285,
    ANIM_GANG_TALK_H = 286,
    ANIM_GANG_DRUGS_DEAL = 287,
    ANIM_GANG_DRUGS_BUY = 288,
    ANIM_GANG_GREET_A = 289,
    ANIM_GANG_GREET_B = 290,
    ANIM_GANG_GREET_CA = 291,
    ANIM_GANG_GREET_CB = 292,
    ANIM_GANG_GREET_D = 293,
    ANIM_GANG_GREET_E = 294,
    ANIM_GANG_GREET_F = 295,
    ANIM_GANG_SHAKE_CAR = 296,
    ANIM_GANG_BARGE_CAR = 297,
    ANIM_GANG_KICK_CAR = 298,
    ANIM_GANG_DRINK = 299,
    ANIM_GANG_SMOKE = 300,
    ANIM_GANG_DRINK_FAT = 301,
    ANIM_GANG_SMOKE_FAT = 302,
    ANIM_GANG_CARLEAN_IN = 303,
    ANIM_GANG_CARLEAN_LOOP = 304,
    ANIM_GANG_CARLEAN_OUT = 305,
    ANIM_GANG_JOIN_YES = 306,
    ANIM_GANG_JOIN_NO = 307,
    ANIM_ATTR_SEATSTEP_DOWN = 308,
    ANIM_ATTR_SEATSTEP_UP = 309,
    ANIM_ATTR_SEATSTEP_IDLE = 310,
    ANIM_SWIM_BREAST = 311,
    ANIM_SWIM_CRAWL = 312,
    ANIM_SWIM_DIVE = 313,
    ANIM_SWIM_UWATER = 314,
    ANIM_SWIM_UWATER_IDLE = 315,
    ANIM_SWIM_JUMP = 316,
    ANIM_CARRY_PICKUP = 317,
    ANIM_CARRY_HOLD = 318,
    ANIM_CARRY_PUTDOWN = 319,
    ANIM_HANDSIGNAL1 = 320,
    ANIM_HANDSIGNAL2 = 321,
    ANIM_HANDSIGNAL3 = 322,
    ANIM_HANDSIGNAL4 = 323,
    ANIM_HANDSIGNAL5 = 324,
    ANIM_INT_SHOP_SHELF = 325,
    ANIM_INT_SHOP_PAY = 326,
    ANIM_INT_SHOP_SERVE = 327,
    ANIM_INT_OFFICE_DESK_IN = 328,
    ANIM_INT_OFFICE_DESK_OUT = 329,
    ANIM_INT_OFFICE_DESK_IDLELOOP = 330,
    ANIM_INT_OFFICE_DESK_TYPELOOP = 331,
    ANIM_INT_OFFICE_DESK_BOREDLOOP = 332,
    ANIM_INT_OFFICE_DESK_CRASH = 333,
    ANIM_INT_OFFICE_DESK_DRINK = 334,
    ANIM_INT_OFFICE_DESK_READ = 335,
    ANIM_INT_OFFICE_DESK_WATCH = 336,
    ANIM_INT_BEDRM_BED_IN_L = 337,
    ANIM_INT_BEDRM_BED_LOOP_L = 338,
    ANIM_INT_BEDRM_BED_OUT_L = 339,
    ANIM_INT_BEDRM_BED_IN_R = 340,
    ANIM_INT_BEDRM_BED_LOOP_R = 341,
    ANIM_INT_BEDRM_BED_OUT_R = 342,
    ANIM_INT_LOUNGE_CHAIR_IN = 343,
    ANIM_INT_LOUNGE_CHAIR_OUT = 344,
    ANIM_INT_LOUNGE_CHAIR_LOOP = 345,
    ANIM_INT_KITCHEN_SINK = 346,
    ANIM_STEALTH_READY = 347,
    ANIM_STEALTH_ATTACK = 348,
    ANIM_STEALTH_HIT_PART1 = 349,
    ANIM_STEALTH_HIT_PART2 = 350,
    ANIM_VEH_ALIGN_LHS = 351,
    ANIM_VEH_ALIGN_RHS = 352,
    ANIM_VEH_ALIGNHI_LHS = 353,
    ANIM_VEH_ALIGNHI_RHS = 354,
    ANIM_VEH_OPEN_OUTSIDE_FRONT_LHS = 355,
    ANIM_VEH_OPEN_OUTSIDE_FRONT_RHS = 356,
    ANIM_VEH_OPEN_OUTSIDE_REAR_LHS = 357,
    ANIM_VEH_OPEN_OUTSIDE_REAR_RHS = 358,
    ANIM_VEH_GETIN_FRONT_LHS = 359,
    ANIM_VEH_GETIN_FRONT_RHS = 360,
    ANIM_VEH_GETIN_REAR_LHS = 361,
    ANIM_VEH_GETIN_REAR_RHS = 362,
    ANIM_VEH_GETIN_WINDOW = 363,
    ANIM_VEH_PULLOUT_LHS = 364,
    ANIM_VEH_PULLOUT_RHS = 365,
    ANIM_VEH_PULLOUT_WINDOW = 366,
    ANIM_VEH_CLOSE_INSIDE_FRONT_LHS = 367,
    ANIM_VEH_CLOSE_INSIDE_FRONT_RHS = 368,
    ANIM_VEH_CLOSE_INSIDE_REAR_LHS = 369,
    ANIM_VEH_CLOSE_INSIDE_REAR_RHS = 370,
    ANIM_VEH_SHUFFLE_LHS = 371,
    ANIM_VEH_SHUFFLE_RHS = 372,
    ANIM_VEH_GETOUT_FRONT_LHS = 373,
    ANIM_VEH_GETOUT_FRONT_RHS = 374,
    ANIM_VEH_GETOUT_REAR_LHS = 375,
    ANIM_VEH_GETOUT_REAR_RHS = 376,
    ANIM_VEH_GETOUT_WINDOW = 377,
    ANIM_VEH_JACKED_LHS = 378,
    ANIM_VEH_JACKED_RHS = 379,
    ANIM_VEH_CLOSE_OUTSIDE_FRONT_LHS = 380,
    ANIM_VEH_CLOSE_OUTSIDE_FRONT_RHS = 381,
    ANIM_VEH_CLOSE_OUTSIDE_REAR_LHS = 382,
    ANIM_VEH_CLOSE_OUTSIDE_REAR_RHS = 383,
    ANIM_VEH_JUMPOUT_LHS = 384,
    ANIM_VEH_JUMPOUT_RHS = 385,
    ANIM_VEH_CLOSE_DOOR_ROLLING = 386,
    ANIM_VEH_FALL_OUT_LHS = 387,
    ANIM_VEH_FALL_OUT_RHS = 388,
    ANIM_VEH_OPEN_OUTSIDE_LOCKED_LHS = 389,
    ANIM_VEH_OPEN_OUTSIDE_LOCKED_RHS = 390,};

class CAnimManager {
public:
    // DWARF AnimManager.h:71-95. IFF (old .ifp) chunk payloads.
    struct CIFFAnimData { // 0x2C
        char NodeName[24]; // 0x00
        int32 AnimFlags;   // 0x18
        int32 NFrames;     // 0x1C
        int32 LoopStart;   // 0x20
        int32 LoopEnd;     // 0x24
        int32 BoneTag;     // 0x28
    };
    struct CIFFRKey { // 0x14, "KR00"
        QuaternionData quatRotation; // 0x00
        float time;                  // 0x10
    };
    struct CIFFRTKey { // 0x20, "KRT0"
        QuaternionData quatRotation; // 0x00
        CVector vecTranslation;      // 0x10
        float time;                  // 0x1C
    };
    struct CIFFRTSKey { // 0x2C, "KRTS"
        QuaternionData quatRotation; // 0x00
        CVector vecTranslation;      // 0x10
        CVector vecScale;            // 0x1C (read, then ignored)
        float time;                  // 0x28
    };
    // DWARF AnimManager.h:100-113.
    struct AnimDescriptor { // 0x08
        AnimationId id;       // 0x00
        uint32 defaultFlags;  // 0x04
    };
    struct AnimAssocDefinition { // 0x38
        char pName[16];          // 0x00 group name
        char pBlockName[16];     // 0x10
        int32 associatedClumpId; // 0x20 model id, -1 = none
        int32 numReqAnims;       // 0x24
        const char** aReqAnims;  // 0x28
        AnimDescriptor* aAnimDesc; // 0x30
    };

    static void Initialise(); // 0x55E5F4
    static void Shutdown();   // 0x466668
    static void LoadAnimFiles(); // 0x46719C
    static int32 RegisterAnimBlock(const char* name); // 0x467650
    static void LoadAnimFile(const char* name);       // 0x46729C
    // 0x46776C (+ out-of-line chunk at 0x468930 for the old IFF
    // path). `compressed` is the default for old-IFF animations;
    // namesToLoad (32-byte entries, empty string terminates)
    // lists animations to keep uncompressed instead.
    static void LoadAnimFile(RwStream* stream, bool compressed,
                             const char (*namesToLoad)[32]);
    static void RemoveLastAnimFile();        // 0x468710
    static void RemoveAnimBlock(int32 block); // 0x4687D4

    static AnimAssocDefinition* AddAnimAssocDefinition(
        const char* groupName, const char* blockName,
        uint32 associatedClumpId, uint32 numAnims,
        AnimDescriptor* descriptors); // 0x467500
    static void AddAnimToAssocDefinition(AnimAssocDefinition* definition,
                                         const char* animName); // 0x46763C
    static void ReadAnimAssociationDefinitions(); // 0x560CC4
    static void CreateAnimAssocGroups();          // 0x467328

    static CAnimBlendAssociation* CreateAnimAssociation(
        AssocGroupId group, AnimationId anim); // 0x466B1C
    static CAnimBlendStaticAssociation* GetAnimAssociation(
        AssocGroupId group, AnimationId anim); // 0x466B34
    static CAnimBlendStaticAssociation* GetAnimAssociation(
        AssocGroupId group, const char* name); // 0x466B4C
    static CAnimBlendAssociation* AddAnimation(
        RpClump* clump, AssocGroupId group, AnimationId anim); // 0x466B64
    static CAnimBlendAssociation* AddAnimation(
        RpClump* clump, CAnimBlendHierarchy* hierarchy,
        int32 flags); // 0x466C14
    static CAnimBlendAssociation* BlendAnimation(
        RpClump* clump, AssocGroupId group, AnimationId anim,
        float blendDelta); // 0x466F3C
    static CAnimBlendAssociation* BlendAnimation(
        RpClump* clump, CAnimBlendHierarchy* hierarchy, int32 flags,
        float blendDelta); // 0x466D8C
    static CAnimBlendAssociation* AddAnimationAndSync(
        RpClump* clump, CAnimBlendAssociation* syncAssociation,
        AssocGroupId group, AnimationId anim); // 0x466CE0

    static const char* GetAnimGroupName(AssocGroupId group); // 0x466AF0
    static const char* GetAnimBlockName(AssocGroupId group); // 0x466B04
    static void UncompressAnimation(CAnimBlendHierarchy* hierarchy);
    // 0x466740
    static void RemoveFromUncompressedCache(
        CAnimBlendHierarchy* hierarchy); // 0x4668AC

    static CAnimBlock* GetAnimationBlock(const char* name); // 0x4668F0
    static int32 GetAnimationBlockIndex(const char* name);  // 0x46695C
    static AssocGroupId GetFirstAssocGroup(const char* blockName);
    // 0x4669DC, searches only the first 118 definitions
    static CAnimBlendHierarchy* GetAnimation(
        const char* name, const CAnimBlock* block); // 0x466A3C
    static CAnimBlendHierarchy* GetAnimation(
        uint32 hashKey, const CAnimBlock* block); // 0x466AA4

    static void AddAnimBlockRef(int32 block);    // 0x4688B4
    static void RemoveAnimBlockRef(int32 block); // 0x4688D4
    // 0x4688F4: body identical to RemoveAnimBlockRef (quirk
    // TERAMATI: neither deletes the block at zero refs).
    static void RemoveAnimBlockRefWithoutDelete(int32 block);
    static int32 GetNumRefsToAnimBlock(int32 block); // 0x468914

    // Header-inline in the original (DWARF decls, no symbols);
    // bodies INFERENSI from the member names.
    static int32 GetNumAnimAssocDefinitions() {
        return ms_numAnimAssocDefinitions;
    }
    static CAnimBlendAssocGroup* GetAnimBlendAssoc(AssocGroupId group) {
        return &ms_aAnimAssocGroups[group];
    }
    static CAnimBlendHierarchy* GetAnimation(int32 index) {
        return &ms_aAnimations[index];
    }
    static CAnimBlock* GetAnimationBlock(int32 index) {
        return &ms_aAnimBlocks[index];
    }

    static CAnimBlock ms_aAnimBlocks[180];
    static CAnimBlendHierarchy ms_aAnimations[2500];
    static int32 ms_numAnimations;
    static int32 ms_numAnimBlocks;
    static CAnimBlendAssocGroup* ms_aAnimAssocGroups;
    static AnimAssocDefinition ms_aAnimAssocDefinitions[145];
    static int32 ms_numAnimAssocDefinitions;
    static CLinkList<CAnimBlendHierarchy*> ms_animCache;
};
VALIDATE_SIZE(CAnimManager, 0x1);
VALIDATE_SIZE(CAnimManager::CIFFAnimData, 0x2C);
VALIDATE_OFFSET(CAnimManager::CIFFAnimData, AnimFlags, 0x18);
VALIDATE_OFFSET(CAnimManager::CIFFAnimData, NFrames, 0x1C);
VALIDATE_OFFSET(CAnimManager::CIFFAnimData, BoneTag, 0x28);
VALIDATE_SIZE(CAnimManager::CIFFRKey, 0x14);
VALIDATE_OFFSET(CAnimManager::CIFFRKey, time, 0x10);
VALIDATE_SIZE(CAnimManager::CIFFRTKey, 0x20);
VALIDATE_OFFSET(CAnimManager::CIFFRTKey, vecTranslation, 0x10);
VALIDATE_OFFSET(CAnimManager::CIFFRTKey, time, 0x1C);
VALIDATE_SIZE(CAnimManager::CIFFRTSKey, 0x2C);
VALIDATE_OFFSET(CAnimManager::CIFFRTSKey, vecScale, 0x1C);
VALIDATE_OFFSET(CAnimManager::CIFFRTSKey, time, 0x28);
VALIDATE_SIZE(CAnimManager::AnimDescriptor, 0x8);
VALIDATE_OFFSET(CAnimManager::AnimDescriptor, defaultFlags, 0x4);
VALIDATE_SIZE(CAnimManager::AnimAssocDefinition, 0x38);
VALIDATE_OFFSET(CAnimManager::AnimAssocDefinition, pBlockName, 0x10);
VALIDATE_OFFSET(CAnimManager::AnimAssocDefinition, associatedClumpId, 0x20);
VALIDATE_OFFSET(CAnimManager::AnimAssocDefinition, numReqAnims, 0x24);
VALIDATE_OFFSET(CAnimManager::AnimAssocDefinition, aReqAnims, 0x28);
VALIDATE_OFFSET(CAnimManager::AnimAssocDefinition, aAnimDesc, 0x30);
