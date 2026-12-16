// Host tests for CConversationNode (reversed, NOT verified
// on device). The only external, CConversations::m_aNodes,
// is already reversed in Control/Conversations.cpp, so its
// stub here is weak (attribute in front of the out-of-line
// definition).
#undef NDEBUG
#include "../source/game/Peds/ConversationNode.h"

#include <cstdio>
#include <cstring>

static int failures = 0;
#define CHECK(cond)                                                    \
    do {                                                               \
        if (!(cond)) {                                                 \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); \
            failures++;                                                \
        }                                                              \
    } while (0)

#define WEAK __attribute__((weak))

WEAK CConversationNode CConversations::m_aNodes[50];

static void SetNode(CConversationNode& n, const char* name, int yes,
                    int no, int speech, int speechY, int speechN) {
    std::memset(n.m_Name, 0, sizeof(n.m_Name));
    std::strcpy(n.m_Name, name);
    n.m_NodeYes = static_cast<int16>(yes);
    n.m_NodeNo = static_cast<int16>(no);
    n.m_Speech = speech;
    n.m_SpeechY = speechY;
    n.m_SpeechN = speechN;
}

static void CheckCleared(const CConversationNode& n, const char* tail) {
    CHECK(n.m_Name[0] == '\0');
    CHECK(std::strcmp(n.m_Name + 1, tail) == 0); // quirk: stale
    CHECK(n.m_NodeYes == -1 && n.m_NodeNo == -1);
    CHECK(n.m_Speech == 0 && n.m_SpeechY == 0 && n.m_SpeechN == 0);
}

static void Reset() {
    std::memset(CConversations::m_aNodes, 0,
                sizeof(CConversations::m_aNodes));
    for (auto& n : CConversations::m_aNodes)
        SetNode(n, "UNUSED", -1, -1, 99, 98, 97);
}

int main() {
    // ---- Clear ----
    CConversationNode node;
    SetNode(node, "ABCDEFG", 3, 4, 10, 20, 30);
    ConversationNode_Clear(&node);
    CheckCleared(node, "BCDEFG");

    // ---- ClearRecursively: tree rooted in m_aNodes ----
    // 0 -yes-> 1 -yes-> 3, 1 -no-> 4; 0 -no-> 2. 5 untouched.
    Reset();
    SetNode(CConversations::m_aNodes[0], "ROOT", 1, 2, 10, 20, 30);
    SetNode(CConversations::m_aNodes[1], "YES", 3, 4, 11, 21, 31);
    SetNode(CConversations::m_aNodes[2], "NO", -1, -1, 12, 22, 32);
    SetNode(CConversations::m_aNodes[3], "YESYES", -1, -1, 13, 23, 33);
    SetNode(CConversations::m_aNodes[4], "YESNO", -1, -1, 14, 24, 34);
    ConversationNode_ClearRecursively(&CConversations::m_aNodes[0]);
    CheckCleared(CConversations::m_aNodes[0], "OOT");
    CheckCleared(CConversations::m_aNodes[1], "ES");
    CheckCleared(CConversations::m_aNodes[2], "O");
    CheckCleared(CConversations::m_aNodes[3], "ESYES");
    CheckCleared(CConversations::m_aNodes[4], "ESNO");
    CHECK(CConversations::m_aNodes[5].m_Speech == 99);
    CHECK(std::strcmp(CConversations::m_aNodes[5].m_Name, "UNUSED") == 0);

    // ---- External root pointing into m_aNodes ----
    Reset();
    SetNode(CConversations::m_aNodes[7], "CHILD", -1, -1, 1, 2, 3);
    SetNode(node, "EXTROOT", 7, -1, 10, 20, 30);
    ConversationNode_ClearRecursively(&node);
    CheckCleared(node, "XTROOT");
    CheckCleared(CConversations::m_aNodes[7], "HILD");

    // ---- Any negative index stops that branch, not just -1 ----
    Reset();
    SetNode(node, "NEG", -2, -32768, 10, 20, 30);
    ConversationNode_ClearRecursively(&node);
    CheckCleared(node, "EG");
    CHECK(CConversations::m_aNodes[0].m_Speech == 99); // untouched

    // ---- Shared child (Yes == No): visited twice, still cleared ----
    Reset();
    SetNode(CConversations::m_aNodes[1], "SHARED", 2, -1, 11, 21, 31);
    SetNode(CConversations::m_aNodes[2], "LEAF", -1, -1, 12, 22, 32);
    SetNode(CConversations::m_aNodes[0], "ROOT", 1, 1, 10, 20, 30);
    ConversationNode_ClearRecursively(&CConversations::m_aNodes[0]);
    CheckCleared(CConversations::m_aNodes[0], "OOT");
    CheckCleared(CConversations::m_aNodes[1], "HARED");
    CheckCleared(CConversations::m_aNodes[2], "EAF");

    // ---- Index 0 is a valid child; last slot 49 too ----
    Reset();
    SetNode(CConversations::m_aNodes[0], "ZERO", -1, -1, 1, 2, 3);
    SetNode(CConversations::m_aNodes[49], "LAST", -1, -1, 4, 5, 6);
    SetNode(node, "EDGE", 0, 49, 10, 20, 30);
    ConversationNode_ClearRecursively(&node);
    CheckCleared(node, "DGE");
    CheckCleared(CConversations::m_aNodes[0], "ERO");
    CheckCleared(CConversations::m_aNodes[49], "AST");

    if (failures == 0)
        std::printf("all conversation_node tests passed\n");
    return failures ? 1 : 0;
}
