// CConversationForPed reimplementation from the arm64
// disassembly of the locked target build (0x3C5564,
// 0x3C5770, 0x3C5C50; Control/conversations.cpp). Status:
// reversed, NOT verified on device. Claims TERAMATI unless
// marked INFERENSI / BELUM TERBUKTI. Quirks of the original
// are kept and noted inline.
//
// Externals are asm-labelled declarations carrying the
// original mangled name, so placeholder classes in other
// repo headers cannot collide. CPed fields are reached by
// raw offset (names from the canonical Peds/Ped.h layout):
// +0x08 position (CPlaceable), +0x18 m_pMat, +0x68
// m_vecMoveSpeed.x/y, +0x540 m_pPlayerData (its +0x4C is
// m_PlayerGroup, Core/PlayerPedData.h), +0x940
// pLastDamageEntity, +0x948 LastDamagedTime. CMatrix
// position is at +0x30, its forward row at +0x10..0x18
// (INFERENSI name; offsets TERAMATI).

#include "ConversationForPed.h"

#include <cmath>
#include <cstddef>
#include <cstring>

#define EXT(ret, name, mangled, args) \
    extern ret name args __asm__(mangled)
#define EXTV(type, name, mangled) extern type name __asm__(mangled)

// ---- externals (original mangled names) ----
EXTV(uint32, TimeInMilliseconds,
     "_ZN6CTimer22m_snTimeInMillisecondsE"); // 0xBDC558
EXTV(uint8, AudioEngineRaw[], "AudioEngine"); // 0xBB65F8
EXTV(uint8, TheTextRaw[], "TheText");         // 0xCA0888
EXTV(char, gStringRaw[], "gString");          // 0xBC0CE8
EXTV(uint8, PedGroupsRaw[],
     "_ZN10CPedGroups9ms_groupsE"); // 0xC89C20, CPedGroup[8] 0x4A0 each

EXT(void, NodeClearRecursively,
    "_ZN17CConversationNode16ClearRecursivelyEv",
    (CConversationNode* self));
EXT(void*, PadGetPad, "_ZN4CPad6GetPadEi", (int32 pad));
EXT(bool, PadConversationYesJustDown,
    "_ZN4CPad23ConversationYesJustDownEv", (void* pad));
EXT(bool, PadConversationNoJustDown,
    "_ZN4CPad22ConversationNoJustDownEv", (void* pad));
EXT(void, ClearSmallMessagesOnly,
    "_ZN9CMessages22ClearSmallMessagesOnlyEv", ());
EXT(void, AddMessage, "_ZN9CMessages10AddMessageEPKcPtjtb",
    (const char* key, uint16* text, uint32 time, uint16 style,
     bool flag));
EXT(void, AddMessageJumpQ, "_ZN9CMessages15AddMessageJumpQEPKcPtjtb",
    (const char* key, uint16* text, uint32 time, uint16 style,
     bool flag));
EXT(uint16*, TextGet, "_ZN5CText3GetEPKc",
    (void* self, const char* key));
EXT(void, PedSay, "_ZN4CPed3SayEtjfhhh",
    (CPed* self, uint16 speech, uint32 unk, float volume,
     uint8 a, uint8 b, uint8 c));
EXT(void, PreloadMissionAudio,
    "_ZN12CAudioEngine19PreloadMissionAudioEhi",
    (void* self, uint8 slot, int32 speech));
EXT(void, AttachMissionAudioToPed,
    "_ZN12CAudioEngine23AttachMissionAudioToPedEhP4CPed",
    (void* self, uint8 slot, CPed* ped));
EXT(CPed*, FindPlayerPed, "_Z13FindPlayerPedi", (int32 player));
struct Vec3 {
    float x, y, z;
};
EXT(Vec3, FindPlayerCoors, "_Z15FindPlayerCoorsi", (int32 player));
EXT(bool, PedIsReadyForConversation,
    "_ZN4CPed25PedIsReadyForConversationEb", (CPed* self, bool flag));
EXT(int32, CountMembersExcludingLeader,
    "_ZNK19CPedGroupMembership27CountMembersExcludingLeaderEv",
    (const void* self));

namespace {

template <typename T>
T& At(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + offset);
}

// Negative speech id = mission-audio id, negated with the
// original's wrapping arithmetic (INT_MIN stays INT_MIN).
int32 Negate(int32 v) {
    return static_cast<int32>(0u - static_cast<uint32>(v));
}

} // namespace

// 0x3C5564. Quirks: m_Status/m_bEnabled/m_bSuppressSubtitles
// survive; with flag=false the tree rooted at m_FirstNode is
// cleared even when m_FirstNode is -1 (reads m_aNodes[-1]).
void ConversationForPed_Clear(CConversationForPed* self, bool flag) {
    if (!flag)
        NodeClearRecursively(
            &CConversations::m_aNodes[self->m_FirstNode]);
    self->m_pPed = nullptr;
    self->m_LastChange = 0;
    self->m_LastTimeWeWereCloseEnough = 0;
    self->m_FirstNode = -1;
    self->m_CurrentNode = -1;
}

// 0x3C5770. State machine over m_Status (0 inactive,
// 1 player speaking, 2 ped speaking, 3 waiting for input).
// Quirks kept (all TERAMATI):
// - Any gate failure (no ped / disabled / player out of
//   position) forces m_Status=0 and returns; nothing else
//   is touched, m_LastTimeWeWereCloseEnough included.
// - If the player has been close for >10000 ms since
//   m_LastTimeWeWereCloseEnough, the ped speaks the current
//   node immediately, whatever m_Status was. The same
//   ped-speaks path is taken from STATUS_PLAYER_SPEAKING
//   after 4000 ms, or on a Yes OR No press while the player
//   is speaking (the press does not advance the node).
// - Yes/No input is only polled >400 ms after m_LastChange
//   and only in statuses 0/2/3 (status 1 and >3 just refresh
//   m_LastTimeWeWereCloseEnough). No is polled before Yes,
//   so No wins a same-frame tie; Yes is not polled at all
//   when m_NodeYes < 0. m_CurrentNode is dereferenced into
//   m_aNodes unchecked (-1 included).
// - Speech id 0 is silent; >=1 is CPed::Say (truncated to
//   uint16), <0 preloads mission audio slot 0 with the
//   negated id, attaches it, and sets
//   CConversations::m_AwkwardSayStatus=1 (LOADING) — which
//   then blocks CConversations::Update for every slot.
// - Yes/No subtitles build "<name>Y"/"<name>N" in gString
//   with unbounded strcpy; the ped's own line uses the node
//   name directly. All messages last 4000 ms; styles are
//   3 (Yes/No echo), 1 (ped line, JumpQ) and 1 (next node
//   prompt, AddMessage). m_bSuppressSubtitles skips every
//   message (and ClearSmallMessagesOnly) but not speech.
// - After the ped speaks, m_Status=2 and both timestamps
//   are set to now, then the original re-checks
//   now > m_LastChange+4000 to promote to 3 — dead except
//   across a uint32 time wrap. The live 2->3 promotion is
//   the waiting path below, which also refreshes
//   m_LastTimeWeWereCloseEnough first.
// - Node fields and m_CurrentNode are re-read after every
//   external call, as in the original.
void ConversationForPed_Update(CConversationForPed* self) {
    auto node = [self]() -> CConversationNode& {
        return CConversations::m_aNodes[self->m_CurrentNode];
    };

    // Ped speaks the current node, then STATUS_PED_SPEAKING.
    auto pedSpeaks = [&]() {
        if (!self->m_bSuppressSubtitles) {
            ClearSmallMessagesOnly();
            AddMessageJumpQ(node().m_Name,
                            TextGet(TheTextRaw, node().m_Name),
                            4000, 1, true);
        }
        if (node().m_Speech >= 1)
            PedSay(self->m_pPed,
                   static_cast<uint16>(node().m_Speech), 0, 1.0f,
                   0, 0, 0);
        if (node().m_Speech < 0) {
            PreloadMissionAudio(AudioEngineRaw, 0,
                                Negate(node().m_Speech));
            AttachMissionAudioToPed(AudioEngineRaw, 0, self->m_pPed);
            CConversations::m_AwkwardSayStatus =
                CConversations::AWKWARDSAY_LOADING;
        }
        self->m_Status = CConversationForPed::STATUS_PED_SPEAKING;
        const uint32 now = TimeInMilliseconds;
        self->m_LastChange = now;
        self->m_LastTimeWeWereCloseEnough = now;
        if (TimeInMilliseconds > self->m_LastChange + 4000)
            self->m_Status =
                CConversationForPed::STATUS_WAITINGFORINPUT;
    };

    if (!self->m_pPed || !self->m_bEnabled ||
        !ConversationForPed_IsPlayerInPositionForConversation(self,
                                                              false)) {
        self->m_Status = CConversationForPed::STATUS_INACTIVE;
        return;
    }

    if (TimeInMilliseconds >
        self->m_LastTimeWeWereCloseEnough + 10000) {
        pedSpeaks();
        return;
    }

    if (self->m_Status ==
        CConversationForPed::STATUS_PLAYER_SPEAKING) {
        if (TimeInMilliseconds > self->m_LastChange + 4000 ||
            PadConversationNoJustDown(PadGetPad(0)) ||
            PadConversationYesJustDown(PadGetPad(0))) {
            pedSpeaks();
            return;
        }
    }

    if (TimeInMilliseconds > self->m_LastChange + 400 &&
        static_cast<uint32>(self->m_Status) <= 3 &&
        self->m_Status !=
            CConversationForPed::STATUS_PLAYER_SPEAKING) {
        // Player answers; speech field is m_SpeechY/m_SpeechN.
        auto answer = [&](int32 CConversationNode::*speech,
                          char suffix, int16 CConversationNode::*next) {
            if (!self->m_bSuppressSubtitles) {
                ClearSmallMessagesOnly();
                std::strcpy(gStringRaw, node().m_Name);
                const std::size_t len = std::strlen(gStringRaw);
                gStringRaw[len] = suffix;
                gStringRaw[len + 1] = '\0';
                AddMessageJumpQ(gStringRaw,
                                TextGet(TheTextRaw, gStringRaw),
                                4000, 3, true);
            }
            if (node().*speech >= 1)
                PedSay(FindPlayerPed(-1),
                       static_cast<uint16>(node().*speech), 0, 1.0f,
                       0, 0, 0);
            if (node().*speech < 0) {
                CPed* player = FindPlayerPed(-1);
                PreloadMissionAudio(AudioEngineRaw, 0,
                                    Negate(node().*speech));
                AttachMissionAudioToPed(AudioEngineRaw, 0, player);
                CConversations::m_AwkwardSayStatus =
                    CConversations::AWKWARDSAY_LOADING;
            }
            self->m_CurrentNode = node().*next;
            self->m_LastChange = TimeInMilliseconds;
            if (!self->m_bSuppressSubtitles)
                AddMessage(node().m_Name,
                           TextGet(TheTextRaw, node().m_Name),
                           4000, 1, true);
            self->m_Status =
                CConversationForPed::STATUS_PLAYER_SPEAKING;
            self->m_LastTimeWeWereCloseEnough = TimeInMilliseconds;
        };

        if (node().m_NodeNo >= 0 &&
            PadConversationNoJustDown(PadGetPad(0))) {
            answer(&CConversationNode::m_SpeechN, 'N',
                   &CConversationNode::m_NodeNo);
            return;
        }
        if (node().m_NodeYes >= 0 &&
            PadConversationYesJustDown(PadGetPad(0))) {
            answer(&CConversationNode::m_SpeechY, 'Y',
                   &CConversationNode::m_NodeYes);
            return;
        }
    }

    // Waiting: refresh the close-enough timestamp; a ped who
    // has been speaking >4000 ms starts waiting for input.
    const int32 status = self->m_Status;
    self->m_LastTimeWeWereCloseEnough = TimeInMilliseconds;
    if (status == CConversationForPed::STATUS_PED_SPEAKING &&
        TimeInMilliseconds > self->m_LastChange + 4000)
        self->m_Status = CConversationForPed::STATUS_WAITINGFORINPUT;
}

// 0x3C5C50. Quirks kept (all TERAMATI):
// - m_pPed (and both peds' m_pMat for the facing test) are
//   dereferenced unchecked; only the position lookup has
//   the m_pMat ? matrix+0x30 : ped+0x08 fallback.
// - FindPlayerPed(-1) is called fresh for almost every
//   check (up to 6 times), FindPlayerCoors(-1) once.
// - Facing test is dot(playerForward, pedForward) > 0
//   fails, so exactly perpendicular (or NaN anywhere in the
//   distance/facing/speed tests) passes.
// - If the ped was last damaged by the player <6000 ms ago
//   it refuses; at exactly +6000 ms it accepts.
// - With flag set, a player group with any member besides
//   the leader refuses (group index unchecked).
// - Both peds must PedIsReadyForConversation(flag), player
//   first; the ped's answer is the result.
bool ConversationForPed_IsPlayerInPositionForConversation(
    CConversationForPed* self, bool flag) {
    const Vec3 playerPos = FindPlayerCoors(-1);
    void* ped = self->m_pPed;
    void* matrix = At<void*>(ped, 0x18);
    const float* pos = matrix
        ? &At<float>(matrix, 0x30)
        : &At<float>(ped, 0x08);
    const float dy = playerPos.y - pos[1];
    const float dx = playerPos.x - pos[0];
    const float dz = playerPos.z - pos[2];
    if (std::sqrt(dx * dx + dy * dy + dz * dz) > 4.0f)
        return false;

    void* player = FindPlayerPed(-1);
    const float* playerForward =
        &At<float>(At<void*>(player, 0x18), 0x10);
    const float* pedForward = &At<float>(At<void*>(ped, 0x18), 0x10);
    const float dot = playerForward[0] * pedForward[0] +
                      playerForward[1] * pedForward[1] +
                      playerForward[2] * pedForward[2];
    if (dot > 0.0f)
        return false;

    player = FindPlayerPed(-1);
    const float vx = At<float>(player, 0x68);
    const float vy = At<float>(player, 0x6C);
    if (std::sqrt(vy * vy + vx * vx) > 0.01f)
        return false;

    if (At<void*>(ped, 0x940) == FindPlayerPed(-1) &&
        TimeInMilliseconds < At<uint32>(ped, 0x948) + 6000)
        return false;

    if (flag) {
        player = FindPlayerPed(-1);
        const int32 group =
            At<int32>(At<void*>(player, 0x540), 0x4C);
        // CPedGroup stride 0x4A0, membership at +0x10.
        if (CountMembersExcludingLeader(
                PedGroupsRaw + group * 0x4A0 + 0x10) > 0)
            return false;
    }

    if (!PedIsReadyForConversation(FindPlayerPed(-1), flag))
        return false;
    return PedIsReadyForConversation(self->m_pPed, flag);
}
