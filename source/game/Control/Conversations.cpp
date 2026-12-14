// CConversations reimplementation from the arm64 disassembly
// of the locked target build (0x3C55A8..0x3C6C40, Control/
// conversations.cpp). Status: reversed, NOT verified on
// device. Claims TERAMATI unless marked INFERENSI / BELUM
// TERBUKTI. Quirks of the original are kept and noted inline.
//
// Externals are asm-labelled declarations carrying the
// original mangled name, so placeholder classes in other repo
// headers cannot collide.

#include "Conversations.h"

#include <cstring>

#define EXT(ret, name, mangled, args) \
    extern ret name args __asm__(mangled)
#define EXTV(type, name, mangled) extern type name __asm__(mangled)

// ---- externals (original mangled names) ----
// CAudioEngine AudioEngine (0xBB65F8); only its address is used.
EXTV(uint8, AudioEngineRaw[], "AudioEngine");
EXT(void, PreloadMissionAudio,
    "_ZN12CAudioEngine19PreloadMissionAudioEhi",
    (void* self, uint8 slot, int32 speech));
EXT(void, AttachMissionAudioToPed,
    "_ZN12CAudioEngine23AttachMissionAudioToPedEhP4CPed",
    (void* self, uint8 slot, CPed* ped));
EXT(uint8, GetMissionAudioLoadingStatus,
    "_ZN12CAudioEngine28GetMissionAudioLoadingStatusEh",
    (void* self, uint8 slot));
EXT(void, PlayLoadedMissionAudio,
    "_ZN12CAudioEngine22PlayLoadedMissionAudioEh",
    (void* self, uint8 slot));
EXT(uint8, IsMissionAudioSampleFinished,
    "_ZN12CAudioEngine28IsMissionAudioSampleFinishedEh",
    (void* self, uint8 slot));
// CEntity::RegisterReference(CEntity**)
EXT(void, RegisterReference, "_ZN7CEntity17RegisterReferenceEPPS_",
    (CPed* entity, CPed** ref));
EXT(void, MakeUpperCase, "_Z13MakeUpperCasePc", (char* str));
EXTV(uint32, TimeInMilliseconds,
     "_ZN6CTimer22m_snTimeInMillisecondsE");
// Sibling classes in the same original TU, still unmapped.
EXT(void, ConversationForPedUpdate,
    "_ZN19CConversationForPed6UpdateEv", (CConversationForPed* self));
EXT(bool, ConversationForPedIsPlayerInPosition,
    "_ZN19CConversationForPed33IsPlayerInPositionForConversationEb",
    (CConversationForPed* self, bool flag));
EXT(void, ConversationNodeClearRecursively,
    "_ZN17CConversationNode16ClearRecursivelyEv",
    (CConversationNode* self));

CConversationNode CConversations::m_aNodes[50];
CTempConversationNode CConversations::m_aTempNodes[12];
CConversationForPed CConversations::m_aConversations[14];
bool CConversations::m_bSettingUpConversation;
CPed* CConversations::m_pSettingUpConversationPed;
int32 CConversations::m_SettingUpConversationNumNodes;
int32 CConversations::m_AwkwardSayStatus;

// 0x3C55A8. Quirk: m_Status/m_bEnabled/m_bSuppressSubtitles,
// node name bytes [1..7], m_aTempNodes,
// m_pSettingUpConversationPed and
// m_SettingUpConversationNumNodes are NOT cleared.
void CConversations::Clear() {
    for (auto& conv : m_aConversations) {
        conv.m_FirstNode = -1;
        conv.m_CurrentNode = -1;
        conv.m_pPed = nullptr;
        conv.m_LastChange = 0;
        conv.m_LastTimeWeWereCloseEnough = 0;
    }
    for (auto& node : m_aNodes) {
        node.m_Name[0] = '\0';
        node.m_NodeYes = -1;
        node.m_NodeNo = -1;
        node.m_Speech = 0;
        node.m_SpeechY = 0;
        node.m_SpeechN = 0;
    }
    m_bSettingUpConversation = false;
    m_AwkwardSayStatus = AWKWARDSAY_INACTIVE;
}

// 0x3C5668. Quirk: while an awkward-say sample is loading or
// playing the conversations are not updated at all; the frame
// it finishes, status drops to INACTIVE and they update.
void CConversations::Update() {
    if (m_AwkwardSayStatus == AWKWARDSAY_PLAYING) {
        if (!IsMissionAudioSampleFinished(AudioEngineRaw, 0))
            return;
        m_AwkwardSayStatus = AWKWARDSAY_INACTIVE;
    } else if (m_AwkwardSayStatus == AWKWARDSAY_LOADING) {
        if (GetMissionAudioLoadingStatus(AudioEngineRaw, 0) != 1)
            return;
        PlayLoadedMissionAudio(AudioEngineRaw, 0);
        m_AwkwardSayStatus = AWKWARDSAY_PLAYING;
        return;
    }
    for (auto& conv : m_aConversations)
        ConversationForPedUpdate(&conv);
}

// 0x3C5DD4
void CConversations::AwkwardSay(int32 speech, CPed* ped) {
    PreloadMissionAudio(AudioEngineRaw, 0, speech);
    AttachMissionAudioToPed(AudioEngineRaw, 0, ped);
    m_AwkwardSayStatus = AWKWARDSAY_LOADING;
}

// 0x3C5ECC. No null check on ped (RegisterReference on it).
void CConversations::StartSettingUpConversation(CPed* ped) {
    m_pSettingUpConversationPed = ped;
    RegisterReference(ped, &m_pSettingUpConversationPed);
    m_SettingUpConversationNumNodes = 0;
    m_bSettingUpConversation = true;
}

// 0x3C5F08. Quirks: the free conversation slot is dereferenced
// unchecked (all 14 busy = null deref in the original); with
// zero staged nodes m_aTempNodes[0].m_FinalSlot is stale; the
// name-matching inner loop has no break, so the last matching
// temp node wins; m_pSettingUpConversationPed is not cleared.
void CConversations::DoneSettingUpConversation(bool suppressSubtitles) {
    const int32 numNodes = m_SettingUpConversationNumNodes;
    if (numNodes >= 1) {
        for (int32 i = 0; i < numNodes; i++) {
            m_aTempNodes[i].m_NodeYes = -1;
            m_aTempNodes[i].m_NodeNo = -1;
            for (int32 j = 0; j < numNodes; j++) {
                if (std::strcmp(m_aTempNodes[i].m_NameNodeYes,
                                m_aTempNodes[j].m_Name) == 0)
                    m_aTempNodes[i].m_NodeYes = static_cast<int16>(j);
                if (std::strcmp(m_aTempNodes[i].m_NameNodeNo,
                                m_aTempNodes[j].m_Name) == 0)
                    m_aTempNodes[i].m_NodeNo = static_cast<int16>(j);
            }
        }
    }

    CConversationForPed* conv = FindFreeConversationSlot();

    if (numNodes >= 1) {
        for (int32 i = 0; i < numNodes; i++)
            m_aTempNodes[i].m_FinalSlot = FindFreeNodeSlot();
    }
    // Bound re-read from the member each iteration (TERAMATI).
    for (int32 i = 0; i < m_SettingUpConversationNumNodes; i++) {
        CConversationNode& node = m_aNodes[m_aTempNodes[i].m_FinalSlot];
        std::strcpy(node.m_Name, m_aTempNodes[i].m_Name);
        node.m_NodeYes = m_aTempNodes[i].m_NodeYes < 0
            ? int16(-1)
            : static_cast<int16>(
                  m_aTempNodes[m_aTempNodes[i].m_NodeYes].m_FinalSlot);
        node.m_NodeNo = m_aTempNodes[i].m_NodeNo < 0
            ? int16(-1)
            : static_cast<int16>(
                  m_aTempNodes[m_aTempNodes[i].m_NodeNo].m_FinalSlot);
        node.m_Speech = m_aTempNodes[i].m_Speech;
        node.m_SpeechY = m_aTempNodes[i].m_SpeechY;
        node.m_SpeechN = m_aTempNodes[i].m_SpeechN;
    }

    conv->m_FirstNode = m_aTempNodes[0].m_FinalSlot;
    conv->m_CurrentNode = m_aTempNodes[0].m_FinalSlot;
    conv->m_pPed = m_pSettingUpConversationPed;
    RegisterReference(conv->m_pPed, &conv->m_pPed);
    conv->m_LastTimeWeWereCloseEnough = 0;
    conv->m_Status = CConversationForPed::STATUS_INACTIVE;
    conv->m_bEnabled = true;
    conv->m_bSuppressSubtitles = suppressSubtitles;
    conv->m_LastChange = TimeInMilliseconds;
    m_SettingUpConversationNumNodes = 0;
    m_bSettingUpConversation = false;
}

// 0x3C6230
CConversationForPed* CConversations::FindFreeConversationSlot() {
    for (auto& conv : m_aConversations) {
        if (!conv.m_pPed)
            return &conv;
    }
    return nullptr;
}

// 0x3C634C. Marks the slot taken by writing "X\0" over the
// name. Quirk: no free slot returns 0, indistinguishable from
// slot 0, so the caller overwrites node 0.
int32 CConversations::FindFreeNodeSlot() {
    for (int32 i = 0; i < 50; i++) {
        if (m_aNodes[i].m_Name[0] == '\0') {
            m_aNodes[i].m_Name[0] = 'X';
            m_aNodes[i].m_Name[1] = '\0';
            return i;
        }
    }
    return 0;
}

// 0x3C6384. Quirks: names are strncpy'd with length 6 into
// char[8] (bytes [6..7] keep stale data, no NUL if the name
// is 6+ chars); a non-null yes-name is NOT uppercased while a
// non-null no-name is (and the null branches are the mirror
// image); no bounds check on the temp-node count.
void CConversations::SetUpConversationNode(char* name, char* nameNodeYes,
                                           char* nameNodeNo, int32 speech,
                                           int32 speechY, int32 speechN) {
    std::strncpy(m_aTempNodes[m_SettingUpConversationNumNodes].m_Name,
                 name, 6);
    MakeUpperCase(m_aTempNodes[m_SettingUpConversationNumNodes].m_Name);
    m_aTempNodes[m_SettingUpConversationNumNodes].m_Speech = speech;
    m_aTempNodes[m_SettingUpConversationNumNodes].m_SpeechY = speechY;
    m_aTempNodes[m_SettingUpConversationNumNodes].m_SpeechN = speechN;
    if (nameNodeYes) {
        std::strncpy(
            m_aTempNodes[m_SettingUpConversationNumNodes].m_NameNodeYes,
            nameNodeYes, 6);
    } else {
        m_aTempNodes[m_SettingUpConversationNumNodes].m_NameNodeYes[0] =
            '\0';
        MakeUpperCase(
            m_aTempNodes[m_SettingUpConversationNumNodes].m_NameNodeYes);
    }
    if (nameNodeNo) {
        std::strncpy(
            m_aTempNodes[m_SettingUpConversationNumNodes].m_NameNodeNo,
            nameNodeNo, 6);
        MakeUpperCase(
            m_aTempNodes[m_SettingUpConversationNumNodes].m_NameNodeNo);
    } else {
        m_aTempNodes[m_SettingUpConversationNumNodes].m_NameNodeNo[0] =
            '\0';
    }
    m_SettingUpConversationNumNodes++;
}

// 0x3C6480. Quirks: the conversation is dereferenced
// unchecked (ped with no conversation = null deref in the
// original); the caller's name buffer is uppercased in place.
bool CConversations::IsConversationAtNode(char* name, CPed* ped) {
    CConversationForPed* conv = FindConversationForPed(ped);
    if (conv->m_CurrentNode < 0 ||
        conv->m_Status == CConversationForPed::STATUS_PLAYER_SPEAKING)
        return false;
    MakeUpperCase(name);
    return std::strcmp(name, m_aNodes[conv->m_CurrentNode].m_Name) == 0;
}

// 0x3C6614. Note FindConversationForPed(nullptr) returns the
// first free slot.
CConversationForPed* CConversations::FindConversationForPed(CPed* ped) {
    for (auto& conv : m_aConversations) {
        if (conv.m_pPed == ped)
            return &conv;
    }
    return nullptr;
}

// 0x3C6774. Clears every slot owned by ped (no early exit).
// Quirks: m_Status/m_bEnabled/m_bSuppressSubtitles survive;
// ped == nullptr matches every free slot and calls
// ClearRecursively on m_aNodes[m_FirstNode] (typically -1).
void CConversations::RemoveConversationForPed(CPed* ped) {
    for (auto& conv : m_aConversations) {
        if (conv.m_pPed == ped) {
            ConversationNodeClearRecursively(&m_aNodes[conv.m_FirstNode]);
            conv.m_pPed = nullptr;
            conv.m_LastChange = 0;
            conv.m_LastTimeWeWereCloseEnough = 0;
            conv.m_FirstNode = -1;
            conv.m_CurrentNode = -1;
        }
    }
}

// 0x3C67F8. Quirk: a ped with no conversation forwards a null
// this to CConversationForPed.
bool CConversations::IsPlayerInPositionForConversation(CPed* ped,
                                                       bool flag) {
    return ConversationForPedIsPlayerInPosition(
        FindConversationForPed(ped), flag);
}

// 0x3C6994. Quirk (TERAMATI in the binary): the unchecked
// FindConversationForPed deref was folded by the compiler so
// a ped with no conversation writes slot 13's m_bEnabled.
void CConversations::EnableConversation(CPed* ped, bool enable) {
    CConversationForPed* conv = FindConversationForPed(ped);
    if (!conv)
        conv = &m_aConversations[13];
    conv->m_bEnabled = enable;
}

// 0x3C6AAC. Same folded-deref quirk: unknown ped reads slot
// 13's m_Status.
int32 CConversations::GetConversationStatus(CPed* ped) {
    CConversationForPed* conv = FindConversationForPed(ped);
    if (!conv)
        conv = &m_aConversations[13];
    return conv->m_Status;
}

// 0x3C6BC0
bool CConversations::IsConversationGoingOn() {
    for (auto& conv : m_aConversations) {
        if (conv.m_Status != CConversationForPed::STATUS_INACTIVE)
            return true;
    }
    return false;
}
