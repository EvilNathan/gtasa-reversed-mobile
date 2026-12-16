// CPedToPlayerConversations reimplementation from the arm64
// disassembly of the locked target build (Clear 0x3C6C40,
// Update 0x3C6C88, EndConversation 0x3C7E78, Control/
// conversations.cpp). Status: reversed, NOT verified on
// device. Claims TERAMATI unless marked INFERENSI / BELUM
// TERBUKTI. Quirks of the original are kept and noted inline.
//
// Externals are asm-labelled declarations carrying the
// original mangled name, so placeholder classes in other repo
// headers cannot collide. rand/sinf/cosf are the real libc /
// libm ones. Field offsets below are TERAMATI from the
// disassembly (names from the canonical headers where they
// exist: CPed in Peds/Ped.h, CEntity in Core/Entity.h,
// CConversationForPed in Control/Conversations.h).

#include "PedToPlayerConversations.h"

#include <cmath>
#include <cstddef>
#include <cstdlib>

#include "../Control/Conversations.h" // CConversationForPed layout
#include "../Core/Vector.h"           // CVector

#define EXT(ret, name, mangled, args) \
    extern ret name args __asm__(mangled)
#define EXTV(type, name, mangled) extern type name __asm__(mangled)

// ---- externals (original mangled names) ----
EXT(CPed*, FindPlayerPed, "_Z13FindPlayerPedi", (int32 player));
EXT(void*, FindPlayerVehicle, "_Z17FindPlayerVehicleib",
    (int32 player, bool flag));
EXT(CVector, FindPlayerCoors, "_Z15FindPlayerCoorsi", (int32 player));
EXTV(uint32, TimeInMilliseconds,
     "_ZN6CTimer22m_snTimeInMillisecondsE");
EXTV(bool, GangWarsActive, "_ZN9CGangWars15bGangWarsActiveE");
EXTV(float, WeatherWind, "_ZN8CWeather4WindE");
EXTV(uint8, GameClockHours, "_ZN6CClock18ms_nGameClockHoursE");
EXTV(void*, PedPool, "_ZN6CPools11ms_pPedPoolE");
EXTV(void*, ModelInfoPtrs[], "_ZN10CModelInfo16ms_modelInfoPtrsE");
EXTV(CConversationForPed, Conversations[14],
     "_ZN14CConversations16m_aConversationsE");
EXTV(uint8, IkChainManRaw[], "g_ikChainMan");

EXT(void, RegisterReference, "_ZN7CEntity17RegisterReferenceEPPS_",
    (void* entity, void** ref));
EXT(bool, GetIsOnScreen, "_ZN7CEntity13GetIsOnScreenEv", (void* entity));
EXT(bool, PedIsReadyForConversation,
    "_ZN4CPed25PedIsReadyForConversationEb", (CPed* ped, bool flag));
EXT(int16, PedSay, "_ZN4CPed3SayEtjfhhh",
    (CPed* ped, uint16 speech, uint32, float, uint8, uint8, uint8));
EXT(uint8, GetPedTalking, "_ZN4CPed13GetPedTalkingEv", (CPed* ped));
EXT(void, EnablePedSpeech, "_ZN4CPed15EnablePedSpeechEv", (CPed* ped));
EXT(void, DisablePedSpeech, "_ZN4CPed16DisablePedSpeechEs",
    (CPed* ped, int16));
EXT(uint8, RequestPlayerConversation,
    "_ZN23CAEPedSpeechAudioEntity25RequestPlayerConversationEP4CPed",
    (CPed* ped));
EXT(void, ReleasePlayerConversation,
    "_ZN23CAEPedSpeechAudioEntity25ReleasePlayerConversationEv", ());
// this = ped + 0x340 (m_PedSpeechAudioEntity).
EXT(uint8, WillPedChatAboutTopic,
    "_ZN23CAEPedSpeechAudioEntity21WillPedChatAboutTopicEs",
    (void* speechEntity, int16 topic));
EXT(bool, HasVisibleNewHairCut,
    "_ZN15CPedClothesDesc20HasVisibleNewHairCutEi",
    (void* clothes, int32));
EXT(bool, HasVisibleTattoo, "_ZN15CPedClothesDesc16HasVisibleTattooEv",
    (void* clothes));
EXT(float, GetStatValue, "_ZN6CStats12GetStatValueEt", (uint16 stat));
EXT(void*, GetPad, "_ZN4CPad6GetPadEi", (int32 pad));
EXT(bool, ConversationYesJustDown,
    "_ZN4CPad23ConversationYesJustDownEv", (void* pad));
EXT(bool, ConversationNoJustDown, "_ZN4CPad22ConversationNoJustDownEv",
    (void* pad));
EXT(bool, IkIsLooking, "_ZN16IKChainManager_c9IsLookingEP4CPed",
    (void* man, CPed* ped));
EXT(void, IkAbortLookAt, "_ZN16IKChainManager_c11AbortLookAtEP4CPedi",
    (void* man, CPed* ped, int32 blendTime));
EXT(void, IkLookAt,
    "_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3dhfiih",
    (void* man, char* name, CPed* ped, void* entity, int32 duration,
     int32 boneTag, void* offset, uint8 keepHeadStill, float speed,
     int32 blendTime, int32 priority, uint8 force));
// Task/event construction for the hostile reply (sizes
// TERAMATI from the operator new arguments: sequence 0x70,
// stand-still 0x28, kill-on-foot 0x50, event 0x28 on stack).
EXT(void*, TaskOperatorNew, "_ZN5CTasknwEm", (std::size_t size));
EXT(void, TaskComplexSequenceCtor, "_ZN20CTaskComplexSequenceC1Ev",
    (void* task));
EXT(void, TaskComplexSequenceAddTask,
    "_ZN20CTaskComplexSequence7AddTaskEP5CTask",
    (void* sequence, void* task));
EXT(void, TaskSimpleStandStillCtor, "_ZN21CTaskSimpleStandStillC1Eibbf",
    (void* task, int32 duration, bool, bool, float));
EXT(void, TaskComplexKillPedOnFootCtor,
    "_ZN25CTaskComplexKillPedOnFootC1EP4CPedijjji",
    (void* task, CPed* target, int32, uint32, uint32, uint32, int32));
EXT(void, EventScriptCommandCtor, "_ZN19CEventScriptCommandC1EiP5CTaskb",
    (void* event, int32 command, void* task, bool forcePriority));
EXT(void, EventScriptCommandDtor, "_ZN19CEventScriptCommandD1Ev",
    (void* event));
EXT(void, EventGroupAdd, "_ZN11CEventGroup3AddER6CEventb",
    (void* group, void* event, bool));

int32 CPedToPlayerConversations::m_State;
CPed* CPedToPlayerConversations::m_pPed;
int32 CPedToPlayerConversations::m_Topic;
uint32 CPedToPlayerConversations::m_StartTime;
uint32 CPedToPlayerConversations::m_TimeOfLastPlayerConversation;
bool CPedToPlayerConversations::m_bPositiveOpening;
bool CPedToPlayerConversations::m_bPositiveReply;

namespace {

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + off);
}
template <typename T>
const T& At(const void* base, std::size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + off);
}

// CPlaceable position: matrix translation (+0x30 in the
// matrix) when allocated, else m_transform.m_translate
// (+0x08). TERAMATI at 0x3C6EF4 / 0x3C6F38 / 0x3C70E0.
const CVector& PosOf(const void* entity) {
    const void* mat = At<void*>(entity, 0x18); // m_pMat
    return mat ? At<CVector>(mat, 0x30) : At<CVector>(entity, 0x08);
}

// Forward (matrix up column +0x10, else heading at +0x14 as
// (-sin, cos, 0)). TERAMATI at 0x3C6F00 / 0x3C6F14.
CVector ForwardOf(const void* entity) {
    if (const void* mat = At<void*>(entity, 0x18))
        return At<CVector>(mat, 0x10);
    const float heading = At<float>(entity, 0x14);
    return CVector(-std::sin(heading), std::cos(heading), 0.0f);
}

float Dot(const CVector& a, const CVector& b) {
    return std::fma(a.z, b.z, std::fma(a.x, b.x, a.y * b.y));
}

// (rand() & 0xFFFF) / 65536, the original's unit random.
float RandUnit() {
    return static_cast<float>(std::rand() & 0xFFFF) *
           (1.0f / 65536.0f);
}

void Say(CPed* ped, uint16 speech, uint8 flag) {
    PedSay(ped, speech, 0, 1.0f, flag, 0, 0);
}

// Hostile reply, inlined twice in the original (0x3C7940 and
// 0x3C7AEC): stand still 2000 ms, then kill the player,
// delivered to m_pPed as a script-command event (command 3)
// on its event group (m_pPedIntelligence +0x538, group at
// +0xC8 in it). The event owns the sequence.
void AttackPlayer(CPed* ped, CPed* player) {
    void* sequence = TaskOperatorNew(0x70);
    TaskComplexSequenceCtor(sequence);
    void* standStill = TaskOperatorNew(0x28);
    TaskSimpleStandStillCtor(standStill, 2000, false, false, 8.0f);
    TaskComplexSequenceAddTask(sequence, standStill);
    void* kill = TaskOperatorNew(0x50);
    TaskComplexKillPedOnFootCtor(kill, player, -1, 0, 0, 0, 0);
    TaskComplexSequenceAddTask(sequence, kill);
    alignas(16) char event[0x28];
    EventScriptCommandCtor(event, 3, sequence, false);
    void* intelligence = At<void*>(ped, 0x538);
    EventGroupAdd(static_cast<char*>(intelligence) + 0xC8, event,
                  false);
    EventScriptCommandDtor(event);
}

// Opening line + conversation start (0x3C7D4C..0x3C7E74
// tails). Returns false when RequestPlayerConversation
// refuses, which the original treats as a failed candidate.
bool StartConversation(CPed* ped, CPed* player, uint16 speech,
                       bool positive) {
    if (!RequestPlayerConversation(ped))
        return false;
    CPedToPlayerConversations::m_bPositiveOpening = positive;
    Say(ped, speech, 1);
    CPedToPlayerConversations::m_State = 1;
    CPedToPlayerConversations::m_pPed = ped;
    RegisterReference(ped, reinterpret_cast<void**>(
                               &CPedToPlayerConversations::m_pPed));
    const uint32 now = TimeInMilliseconds;
    CPedToPlayerConversations::m_TimeOfLastPlayerConversation = now;
    CPedToPlayerConversations::m_StartTime = now;
    DisablePedSpeech(ped, 0);
    IkLookAt(IkChainManRaw, const_cast<char*>("Ped2Pl_Conversation"),
             ped, player, 100000, 5, nullptr, 0, 0.25f, 500, 8, 0);
    IkLookAt(IkChainManRaw,
             const_cast<char*>("Ped2Pl_ConversationP"), player, ped,
             100000, 5, nullptr, 0, 0.25f, 500, 8, 0);
    return true;
}

// Player clothes desc: m_pPlayerData (+0x540) -> m_pClothes
// (+0x08). No null checks in the original.
void* PlayerClothes(CPed* player) {
    return At<void*>(At<void*>(player, 0x540), 0x08);
}

// Topic 3 quirk (0x3C7260): the low byte of RandomSeed
// (+0x30) is loaded into a SIMD byte register and converted
// as if it were an fp16 bit pattern, so the term is a
// subnormal <= 255 * 2^-24, effectively zero. Kept exact;
// the source intent is BELUM TERBUKTI.
float SeedByteAsHalf(const void* ped) {
    return static_cast<float>(At<uint8>(ped, 0x30)) *
           5.9604645e-08f; // 2^-24
}

} // namespace

// 0x3C6C40
void CPedToPlayerConversations::Clear() {
    if (m_State != 0) {
        ReleasePlayerConversation();
        m_State = 0;
    }
    m_pPed = nullptr;
    m_TimeOfLastPlayerConversation = 0;
}

// 0x3C7E78
void CPedToPlayerConversations::EndConversation() {
    CPed* player = FindPlayerPed(-1);
    m_State = 0;
    ReleasePlayerConversation();
    if (m_pPed)
        EnablePedSpeech(m_pPed);
    if (IkIsLooking(IkChainManRaw, player))
        IkAbortLookAt(IkChainManRaw, player, 250);
    if (m_pPed && IkIsLooking(IkChainManRaw, m_pPed))
        IkAbortLookAt(IkChainManRaw, m_pPed, 250);
}

// 0x3C6C88
void CPedToPlayerConversations::Update() {
    // Function-local statics (0x981270 / 0x981278).
    static void* pLastVehicle = nullptr;
    static int32 RandomPed = 0;

    CPed* player = FindPlayerPed(-1);
    if (FindPlayerVehicle(-1, false)) {
        // Quirk: queried twice; never cleared on foot.
        pLastVehicle = FindPlayerVehicle(-1, false);
        RegisterReference(pLastVehicle, &pLastVehicle);
    }

    switch (m_State) {
    case 0: {
        if (TimeInMilliseconds <=
            m_TimeOfLastPlayerConversation + 30000)
            return;
        if (FindPlayerVehicle(-1, false))
            return;
        // Wanted level field at CWanted +0x2C (name BELUM
        // TERBUKTI); any nonzero value blocks small talk.
        void* playerData = At<void*>(FindPlayerPed(-1), 0x540);
        if (At<int32>(At<void*>(playerData, 0x00), 0x2C) != 0)
            return;
        for (const auto& conv : Conversations)
            if (conv.m_Status != 0)
                return;
        if (!PedIsReadyForConversation(player, true))
            return;
        if (GangWarsActive)
            return;

        // CPool<CPed, CCopPed>: storage +0x00, flags +0x08
        // (bit 7 = free), size +0x10; stride 0x9C8.
        void* pool = PedPool;
        for (int32 tries = 0; tries < 8; tries++) {
            const int32 size = At<int32>(pool, 0x10);
            RandomPed = (RandomPed + 1 >= size) ? 0 : RandomPed + 1;
            if (At<int8>(At<uint8*>(pool, 0x08), RandomPed) < 0)
                continue;
            CPed* ped = reinterpret_cast<CPed*>(
                static_cast<char*>(At<void*>(pool, 0x00)) +
                RandomPed * 0x9C8);
            if (!ped)
                continue;
            if (At<uint8>(ped, 0x548) != 1) // CharCreatedBy
                continue;
            if (!PedIsReadyForConversation(ped, true))
                continue;
            // CPedFlags word +0x08 byte 2 bit 7 =
            // bHasAScriptBrain (0x58E & 0x80).
            if (At<uint8>(ped, 0x58E) & 0x80)
                continue;
            if (!GetIsOnScreen(ped))
                continue;
            const CVector& pedPos = PosOf(ped);
            const CVector& playerPos = PosOf(player);
            const CVector toPlayer(playerPos.x - pedPos.x,
                                   playerPos.y - pedPos.y,
                                   playerPos.z - pedPos.z);
            if (Dot(ForwardOf(ped), toPlayer) <= 0.0f)
                continue;
            const CVector toPed(-toPlayer.x, -toPlayer.y,
                                -toPlayer.z);
            if (Dot(ForwardOf(player), toPed) <= 0.0f)
                continue;
            const CVector coors = FindPlayerCoors(-1);
            const float dx = pedPos.x - coors.x;
            const float dy = pedPos.y - coors.y;
            const float dz = pedPos.z - coors.z;
            const float dist = std::sqrt(std::fma(
                dz, dz, std::fma(dx, dx, dy * dy)));
            if (dist >= 7.0f)
                continue;

            const int32 pedType = At<int32>(ped, 0x720);
            // Mask 0x1FE80 = ped types 7 and 9..16 (not 8).
            if (pedType <= 16 && ((1u << pedType) & 0x1FE80u))
                m_Topic = 8 + static_cast<int32>(RandUnit() * 2.0f);
            else
                m_Topic = static_cast<int32>(RandUnit() * 7.0f);
            if (!WillPedChatAboutTopic(
                    static_cast<char*>(static_cast<void*>(ped)) +
                        0x340,
                    static_cast<int16>(m_Topic)))
                continue;

            const uint16 seed = At<uint16>(ped, 0x30); // RandomSeed
            bool started = false;
            switch (m_Topic) {
            case 0: { // player's last vehicle
                if (!pLastVehicle)
                    break;
                const CVector& vehPos = PosOf(pLastVehicle);
                const float vx = vehPos.x - pedPos.x;
                const float vy = vehPos.y - pedPos.y;
                if (std::sqrt(vx * vx + vy * vy) >= 20.0f)
                    break;
                void* modelInfo = ModelInfoPtrs[At<int16>(
                    pLastVehicle, 0x32)]; // m_nModelIndex
                const int8 vehClass = At<int8>(modelInfo, 0x7D);
                if (vehClass > 9)
                    break;
                if ((1u << vehClass) & 0x72u)
                    started = StartConversation(ped, player, 0x30,
                                                false);
                else if (((1u << vehClass) & 0x20Cu) &&
                         At<float>(pLastVehicle, 0x634) > 800.0f)
                    started = StartConversation(ped, player, 0x39,
                                                true);
                break;
            }
            case 1: {
                const int32 v = static_cast<int32>(
                    GetStatValue(66) + (seed & 0x1FF) - 256.0f);
                if (v >= 501)
                    started = StartConversation(ped, player, 0x3A,
                                                true);
                else if (v <= 149)
                    started = StartConversation(ped, player, 0x31,
                                                false);
                break;
            }
            case 2: {
                const float stat = GetStatValue(66);
                if (!HasVisibleNewHairCut(PlayerClothes(player), 0))
                    break;
                const int32 v = static_cast<int32>(
                    stat + (seed & 0x1FF) - 256.0f);
                if (v >= 501)
                    started = StartConversation(ped, player, 0x3B,
                                                true);
                else if (v < 150 || GetStatValue(31) < 5.0f)
                    started = StartConversation(ped, player, 0x32,
                                                false);
                break;
            }
            case 3: {
                const int32 a = static_cast<int32>(
                    GetStatValue(23) + SeedByteAsHalf(ped) - 128.0f);
                const int32 b = static_cast<int32>(
                    GetStatValue(21) + SeedByteAsHalf(ped) - 128.0f);
                if (a >= 401 && b <= 249)
                    started = StartConversation(ped, player, 0x3C,
                                                true);
                else if (b >= 501 && a - b <= 199)
                    started = StartConversation(ped, player, 0x33,
                                                false);
                break;
            }
            case 4: {
                const int32 v = static_cast<int32>(
                    GetStatValue(66) + (seed & 0x3FF) - 512.0f);
                if (v >= 701)
                    started = StartConversation(ped, player, 0x3D,
                                                true);
                else if (v <= 299)
                    started = StartConversation(ped, player, 0x34,
                                                false);
                break;
            }
            case 5: {
                const int32 v = static_cast<int32>(
                    GetStatValue(25) + (seed & 0x1FF) - 256.0f);
                if (v >= 701)
                    started = StartConversation(ped, player, 0x3E,
                                                true);
                else if (v <= 299)
                    started = StartConversation(ped, player, 0x35,
                                                false);
                break;
            }
            case 6: {
                if (!HasVisibleTattoo(PlayerClothes(player)))
                    break;
                const int32 v =
                    static_cast<int32>(RandUnit() * 1000.0f);
                if (v >= 701)
                    started = StartConversation(ped, player, 0x3F,
                                                true);
                else if (v <= 299)
                    started = StartConversation(ped, player, 0x36,
                                                false);
                break;
            }
            case 7: { // unreachable from the pick above:
                // unit * 7 truncates to 0..6 and special
                // types give 8/9 (quirk, kept).
                if (WeatherWind < 0.1f) {
                    if (static_cast<uint8>(GameClockHours - 7) <= 12)
                        started = StartConversation(ped, player,
                                                    0x40, true);
                } else if (WeatherWind > 0.5f) {
                    started = StartConversation(ped, player, 0x37,
                                                false);
                }
                break;
            }
            case 8:
                started = StartConversation(ped, player, 0xFB, true);
                break;
            case 9:
                started = StartConversation(ped, player, 0xFC, true);
                break;
            default:
                break;
            }
            if (started)
                return;
            // Failed candidate: 1-in-4096 parting line
            // (Say flag 0), then the search stops.
            if ((std::rand() & 0xFFF) == 3) {
                Say(ped, 0x58, 0);
                return;
            }
        }
        return;
    }
    case 1: {
        if (!m_pPed) {
            m_State = 0;
            ReleasePlayerConversation();
            if (IkIsLooking(IkChainManRaw, player))
                IkAbortLookAt(IkChainManRaw, player, 250);
            return;
        }
        if (TimeInMilliseconds > m_StartTime + 4000) {
            m_State = 0;
            ReleasePlayerConversation();
            EnablePedSpeech(m_pPed);
            if (IkIsLooking(IkChainManRaw, player))
                IkAbortLookAt(IkChainManRaw, player, 250);
            // Quirk: the parting line only plays when the
            // ped was still IK-looking at the player.
            if (IkIsLooking(IkChainManRaw, m_pPed)) {
                IkAbortLookAt(IkChainManRaw, m_pPed, 250);
                if (m_bPositiveOpening)
                    Say(m_pPed, 0x38, 0);
            }
            return;
        }
        const int32 pedType = At<int32>(m_pPed, 0x720);
        if (ConversationYesJustDown(GetPad(0))) {
            if (m_bPositiveOpening) {
                static const uint16 kYesSpeech[10] = {
                    0x81, 0x82, 0x86, 0x89, 0x8A,
                    0x8B, 0x8C, 0xEA, 0xEC, 0x6B};
                if (m_Topic > 9) {
                    m_State = 3;
                    m_StartTime = TimeInMilliseconds;
                    return;
                }
                Say(player, kYesSpeech[m_Topic], 1);
                if (m_Topic == 8 || m_Topic == 9) {
                    if (static_cast<int32>(RandUnit() * 100.0f) <=
                        74)
                        AttackPlayer(m_pPed, player);
                    EndConversation();
                    return;
                }
            } else {
                Say(player,
                    (pedType == 0x16 || pedType == 5) ? 0x83 : 0x84,
                    1);
            }
            m_State = 3;
            m_StartTime = TimeInMilliseconds;
            return;
        }
        if (ConversationNoJustDown(GetPad(0))) {
            if (m_bPositiveOpening) {
                if (m_Topic == 9) {
                    Say(player, 0x6A, 1);
                    EndConversation();
                    return;
                }
                if (m_Topic == 8) {
                    Say(player, 0xEB, 1);
                    EndConversation();
                    return;
                }
                Say(player,
                    (pedType == 0x16 || pedType == 5) ? 0x83 : 0x84,
                    1);
                m_State = 2;
                m_StartTime = TimeInMilliseconds;
                return;
            }
            Say(player, (pedType == 0x16 || pedType == 5) ? 0x87
                                                           : 0x88,
                1);
            if (pedType != 8 &&
                static_cast<int32>(RandUnit() * 100.0f) <= 39)
                AttackPlayer(m_pPed, player);
            m_State = 3;
            m_StartTime = TimeInMilliseconds;
            return;
        }
        return;
    }
    case 2: {
        if (!m_pPed) {
            m_State = 0;
            ReleasePlayerConversation();
            if (IkIsLooking(IkChainManRaw, player))
                IkAbortLookAt(IkChainManRaw, player, 250);
            return;
        }
        if (TimeInMilliseconds <= m_StartTime + 3000)
            return;
        if (GetPedTalking(m_pPed))
            return;
        Say(m_pPed, 0x85, 1);
        m_State = 3;
        m_StartTime = TimeInMilliseconds;
        return;
    }
    case 3:
        if (TimeInMilliseconds <= m_StartTime + 2500 && m_pPed)
            return;
        EndConversation();
        return;
    default:
        return;
    }
}
